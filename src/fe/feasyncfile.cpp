#include "vtable.h"
#include "common.h"
#include "be/beinterface.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "render/2drender.h"
#include "bx/bxstring.h"
#include "fe/festateload.h"
#include "fe/festateoptions.h"
#include "render/font.h"
#include "ealib/shape.h"
#include "online/dnasman.h"
#include "ui/uilistbox.h"
#include "online/onlineevent.h"
#include "ui/uistate.h"
#include "be/beintoption.h"
#include "online/privatemessage.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uiprogress.h"
#include "ui/uitextscroll.h"
#include "ui/uiscrollbar.h"
#include "bx/appman.h"
#include "util/menu.h"
#include "ui/uithing.h"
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
#include "fe/popupinfo.h"
#include "fe/festatestats.h"
#include "fe/festatenetlobby.h"
#include "fe/festatenetcreate.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetmessenger.h"
#include "fe/festatenet.h"
#include "fe/feasyncmanager.h"
#include "ealib/hlafile.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "render/ps2graphicsman.h"
#include "be/beintnetwork.h"
#include "online/commsystem.h"
#include "online/gamecomm.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "fe/feblankpopup.h"
#include "util/bxmemcard.h"

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_Load3PeakPic);
#ifdef SKIP_ASM
struct cFEAsyncManager;
void cFEAsyncManager_SetFileStatus(cFEAsyncManager* self, int index, int status);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char* gMap_3PeakFilename;
extern char str_pct_spct_s[];
extern char str_ssh[];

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
void cFEAsyncManager::Load3PeakPic(int slot, int useAsync)
{
    sFE3PeakPicFiles* files = (sFE3PeakPicFiles*)this;
    sprintf(files->mFiles[slot].mName, str_pct_spct_s, gMap_3PeakFilename, str_ssh);
    files->mFiles[slot].mParam = useAsync;
    SetFileStatus(slot, kFileRequested);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_Load1PeakPic);
#ifdef SKIP_ASM
struct cFEAsyncManager;
void cFEAsyncManager_SetFileStatus(cFEAsyncManager* self, int index, int status);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char* gMap_1PeakFilenames[];
extern char str_pct_spct_s[];
extern char str_ssh[];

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
void cFEAsyncManager::Load1PeakPic(int pic, int slot, int useAsync)
{
    sFEPeakPicFiles* files = (sFEPeakPicFiles*)this;
    sprintf(files->mFiles[slot].mName, str_pct_spct_s, gMap_1PeakFilenames[pic], str_ssh);
    files->mFiles[slot].mParam = useAsync;
    SetFileStatus(slot, kFileRequested);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_LoadLocationPic);
#ifdef SKIP_ASM
extern char str_pct_spct_spct_s[];
extern char str_bar[];
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cBEMissionInterface_getPictureFileName(void* self, int id);

/**
 * Requests a location's picture into an async file slot.
 *
 * The name is "|" + cBEMissionInterface_getPictureFileName() + ".ssh". A negative location ID requests nothing.
 *
 * @param id     the location ID (On Tour eBELocationID locID)
 * @param slot   index of the async file slot (On Tour pos)
 * @param useAsync  value stored with the request (On Tour useAsync)
 */
void cFEAsyncManager::LoadLocationPic(int id, int slot, int useAsync)
{
    if (id >= 0) {
        void* iface = cBE_getInterface_Fv(cBE_getBE(), 10);
        sFEPeakPicFiles* files = (sFEPeakPicFiles*)this;
        sprintf(files->mFiles[slot].mName, str_pct_spct_spct_s, str_bar, cBEMissionInterface_getPictureFileName(iface, id), str_ssh);
        files->mFiles[slot].mParam = useAsync;
        SetFileStatus(slot, kFileRequested);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_UnloadFEAsyncFile);
#ifdef SKIP_ASM
int cFEAsyncManager_GetFileStatus(cFEAsyncManager* self, int index);
void cFEAsyncManager_SetFileStatus(cFEAsyncManager* self, int index, int status);
void cMemMan_free(void* p);
extern "C" int ASYNCFILE_release(int handle, void** data, int* size);

struct sVEUnload {
    short delta;
    short index;
    int (*fn)(void*);
};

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




int cFEAsyncManager_GetFileStatus(cFEAsyncManager* self, int index);
void cFEAsyncManager_SetFileStatus(cFEAsyncManager* self, int index, int status);
extern "C" void cFEAsyncManager_LoadDataFile(cFEAsyncManager* self, int idx);
extern "C" int ASYNCFILE_release(int handle, void** data, int* size);
extern "C" int ASYNCFILE_getstatus(int handle);
void cMemMan_free(void* p);
extern char str_map[];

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
                    obj->AddTexture((const SHAPE*)(data + *(int*)(data + 0x14)), str_map, 0, 0, -1);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEAsyncManager_GetFreeAsyncFile);
#ifdef SKIP_ASM
int cFEAsyncManager_GetFileStatus(cFEAsyncManager* self, int index);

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


void cMemMan_free(void* p);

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

extern char str_FE_Async_Texture[];
// PORT: operator_new__FUi really takes (size, tag, flags, d)
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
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
    *pData = operator_new_tag(0x109A0, str_FE_Async_Texture, 0x25000000, 0);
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

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_cFEStateNetMessenger);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.

/**
 * Constructs the online messenger (buddy list) screen state.
 *
 * Runs the cFEStateNet constructor cFEStateNet_cFEStateNet with @p pEngine and @p pParentState, then stores the
 * messenger vtable cFEStateNetMessenger_vtbl and sets mHashName to 70 (0x46). The cBXString members mszFoundName,
 * mszSearchName and mszShownName start as the shared empty string (cBXString_EmptyString), miSelectedIndex is -1, and
 * mLastRefreshFrame, the mNames vector's three pointers and miScrollOffset are zeroed. Its only caller, cFEStateNet_openMessenger,
 * allocates the object with cMemMan_alloc(0x6FC, "cFEStateNetMessenger").
 *
 * @param pEngine  the UI engine (stored in mpEngine by the base constructor)
 * @param pParentState  the parent state (mpParentState)
 */
cFEStateNetMessenger::cFEStateNetMessenger(cUIEngine* pEngine, cFEStateNet* pParentState)
    : cFEStateNet(pEngine, pParentState)
{
    // An unused 16-byte local is needed to reproduce the 0x30-byte frame.
    int framePad[4];
    miSelectedIndex = -1;
    mHashName = 70;
    mLastRefreshFrame = 0;
    mNames.mpStart = 0;
    mNames.mpFinish = 0;
    mNames.mpEndOfStorage = 0;
    miScrollOffset = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_publishPresence);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_setPresence(void* self, int a1, int a2, int a3, int a4, int a5);

/**
 * Publishes the player's buddy presence as "in the messenger" (cFEStateNetMessenger's vtable entry 32).
 *
 * Overrides cFEStateNet's cFEStateNet_publishPresence, which cFEStateNet_onGainFocus calls. Takes the buddy manager
 * (BuddyMan_mBuddyMan, created with BuddyMan_createInstance when missing and reconnected with BuddyMan_reconnect when BuddyMan_isLoggedIn
 * says it is not connected; disconnects the lobby with LobbyMan_disconnect if it is still missing) and calls
 * BuddyMan_setPresence(.., 1, 10, 0, 0, 0): show state 1, LOCID 10, which other players' messengers print as
 * "kT_279PresenceMessenger" (cFEStateNet_showBuddyPresence). Declared without parameters although the vtable passes the state.
 */
extern "C" void cFEStateNetMessenger_publishPresence()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    BuddyMan_setPresence(BuddyMan_mBuddyMan, 1, 10, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", _$_20cFEStateNetMessenger);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
void cMemMan_free(void* p);
void operator_delete(int* ptr);
struct sOwner1A5450;
extern "C" void cFEStateNetMessenger_clearNames(cFEStateNetMessenger* self);

static inline void Dealloc1A3EA0(void** p, int n)
{
    if (p != 0) {
        if (n == 1) {
            operator_delete((int*)p);
        } else {
            cMemMan_free(p);
        }
    }
}

/**
 * Destroys the messenger state: tells its parent state (mpParentState, virtual slot 32) that it is going away, clears
 * and frees its name list (mNames) and destroys its shown, searched and found name strings; the cFEStateNet part does
 * the rest and frees it when asked.
 */
cFEStateNetMessenger::~cFEStateNetMessenger()
{
    cFEStateNet* parent = (cFEStateNet*)mpParentState;
    parent->publishPresence();
    clearNames();
    tFEStringPtrVector* feStringPtrVector = &(*(&mNames));
    Dealloc1A3EA0((void**)feStringPtrVector->mpStart, mNames.mpEndOfStorage - mNames.mpStart);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cFEStateNetMessenger_rebuildNameList(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_redrawList(cFEStateNetMessenger* self);
extern char str_279EAMessenger[];

/**
 * Creates the messenger's UI screen and fills it.
 *
 * Adds the screen "279EAMessenger" (GetHashValue32 of str_279EAMessenger) through cUIEngine_addScreenByHashName with
 * this state as owner and stores it in mpScreen. When it exists, plays frame 0, loads the buddy names (cFEStateNetMessenger_rebuildNameList)
 * and draws the list (cFEStateNetMessenger_redrawList).
 */
void cFEStateNetMessenger::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, ((cFEStateNet*)this), GetHashValue32(str_279EAMessenger), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
        this->rebuildNameList();
        this->redrawList();
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_onUpdate);
#ifdef SKIP_ASM
extern "C" void cFEStateNetMessenger_redrawList(cFEStateNetMessenger* self);
extern "C" void* cFEStateNet_onUpdate(cFEStateNet* self);

/**
 * Per-frame update of the messenger screen; redraws the buddy list about once a second.
 *
 * Reads the frame counter (cAppMan_TheAppMan + 0x18). When 1 to 59 frames have passed since mLastRefreshFrame it only
 * runs cFEStateNet's update (cFEStateNet_onUpdate); otherwise it stores the frame in mLastRefreshFrame, redraws the list
 * (cFEStateNetMessenger_redrawList) and then runs cFEStateNet_onUpdate.
 */
void cFEStateNetMessenger::onUpdate()
{
    int now = cAppMan_TheAppMan->TimerTick;
    int elapsed = now - mLastRefreshFrame;
    if (elapsed >= 1 && elapsed <= 59) {
        cFEStateNet_onUpdate((cFEStateNet*)this);
    } else {
        mLastRefreshFrame = now;
        this->redrawList();
        cFEStateNet_onUpdate((cFEStateNet*)this);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_BTNEAMessenger[];
extern char str_kT_HELP279BuddiesOnline[];
extern char str_kT_HELP279ReadMessages[];
extern char str_kT_HELP279StoreBuddies[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELP279SelectBuddy[];
extern char str_kT_HELP279FindUser[];
extern char str_kT_HELPCmnPrevious[];
extern char str_kT_POPUPCMNNextChallenge[];

/**
 * Fills the messenger's help popup: its title, three description lines and five button hints.
 *
 * cFEStateNetMessenger's vtable entry 25, called by cFEStateNet_onWidgetEvent (widget event 7) on the new
 * cFEStateNetHelpPopup before it is pushed. Sets 5 options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title id (muiScreenName)
 * ("kT_BTNEAMessenger"), the descriptions kT_HELP279BuddiesOnline / ReadMessages / StoreBuddies (cFEStateNetHelpPopup_setDescription__FPvii) and the
 * options (cFEStateNetHelpPopup_setOption__FPviii, text and icon): ChangeHighlight 3, SelectBuddy 0, FindUser 2, Previous 1,
 * kT_POPUPCMNNextChallenge 6.
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateNetMessenger::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 5);
    popup->muiScreenName = GetHashValue32(str_kT_BTNEAMessenger);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP279BuddiesOnline));
    cFEStateNetHelpPopup_setDescription(popup, 1, GetHashValue32(str_kT_HELP279ReadMessages));
    cFEStateNetHelpPopup_setDescription(popup, 2, GetHashValue32(str_kT_HELP279StoreBuddies));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELP279SelectBuddy), 0);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELP279FindUser), 2);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELPCmnPrevious), 1);
    cFEStateNetHelpPopup_setOption(popup, 4, GetHashValue32(str_kT_POPUPCMNNextChallenge), 6);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_onInputBegin);
#ifdef SKIP_ASM

extern "C" void cFEStateNetMessenger_selectMenuItem(cFEStateNetMessenger* self, int a1);

/**
 * Handles the start of an input on the messenger screen: L1 jumps to the buddy with something pending.
 *
 * Calls @p obj's virtual at vtable entry 27 (cFEInput_isLShift1 for a cFEInput). When it is set, selects entry
 * miSelectedIndex (set by cFEStateNetMessenger_selectPendingBuddy to the buddy whose challenge or message waits first) in the "playerMenu" menu
 * (cFEStateNetMessenger_selectMenuItem) and reports the input handled.
 *
 * @param obj  the input (On Tour: cUIInput* pInput)
 * @return 1 when L1 was pressed, otherwise 0
 */
bool cFEStateNetMessenger::onInputBegin(cUIInput* obj)
{
    int handled;
    if (obj->isLShift1() == 0) {
        handled = 0;
    } else {
        this->selectMenuItem(miSelectedIndex);
        handled = 1;
    }
    return handled;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern char str_kT_BTNEAMessenger[];
extern char str_TextTitle[];
extern char str_TextFindUser[];
extern char str_kT_231FindPlayer[];
extern char str_TextBuddyLocation[];
extern char str_TextEqGoToNext[];
extern char str_kT_279GoToNext[];
extern char str_playerMenu[];

static inline int IsHash1A41C0(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the messenger screen's widgets as the screen creates them.
 *
 * By the widget's hash name (+0x38): "TextTitle" gets the string kT_BTNEAMessenger and is shown (virtual setVisible,
 * entry 9); "TextFindUser" gets kT_231FindPlayer and is shown; "TextBuddyLocation" is shown and gets flag 0x80 in its
 * word +0x14; "TextEqGoToNext" is hidden and gets kT_279GoToNext; "playerMenu" gets flag 1 in +0x14.
 *
 * @param pWidget  the widget being created (On Tour: cUIThing* pWidget)
 */
void cFEStateNetMessenger::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    if (IsHash1A41C0(text->mHashName, str_TextTitle)) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_BTNEAMessenger));
        text->setVisible(1);
    } else if (IsHash1A41C0(text->mHashName, str_TextFindUser)) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_231FindPlayer));
        text->setVisible(1);
    } else if (IsHash1A41C0(text->mHashName, str_TextBuddyLocation)) {
        text->setVisible(1);
        text->mAttr.mWrap = true;
    } else if (IsHash1A41C0(text->mHashName, str_TextEqGoToNext)) {
        text->setVisible(0);
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_279GoToNext));
    } else if (IsHash1A41C0(text->mHashName, str_playerMenu)) {
        text->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_onWidgetMenu);
#ifdef SKIP_ASM
extern "C" void cFEStateNetMessenger_redrawList(cFEStateNetMessenger* self);

/**
 * Tracks the buddy list's scrolling: a menu scroll event stores the new top row and redraws the list.
 *
 * On @p event kSCROLLUPDATE, stores @p value in miScrollOffset, redraws the list (cFEStateNetMessenger_redrawList) and returns 0. Any
 * other event returns 257 (0x101, kDODEFAULT) and changes nothing.
 *
 * @param pMenu  the menu widget (unused)
 * @param event  the menu event
 * @param value  the event's value: the new first visible row for kSCROLLUPDATE
 * @return 0 for kSCROLLUPDATE, otherwise 257
 */
int cFEStateNetMessenger::onWidgetMenu(cUIMenu* pMenu, unsigned int event, unsigned int value)
{
    if (event == cUIMenu::kSCROLLUPDATE) {
        miScrollOffset = value;
        this->redrawList();
        return 0;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_onWidgetEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
int GetHashValue32(char* str);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_openKeyboardWithLabelID(cFEStateNet* self, void* a1, int a2, char* a3, int a4, int a5, int a6);
extern "C" void cKeyboardPopup_setIncludeKey(void* self, int i, int v, int mode);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" cUIThing* cUIScreen_getObjectByHashName_4330(void* self, int hash) __asm__("cUIScreen_getObjectByHashName");
extern char str_empty_d[];
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void* BuddyMan_getRosterEntry_4330(void* session, int idx) __asm__("BuddyMan_getRosterEntry");
extern "C" void cFEStateNet_setTargetUser_4330(void* self, void* entry) __asm__("cFEStateNet_setTargetUser");
extern "C" void* cFEStateNet_getTargetUser_4330(void* self) __asm__("cFEStateNet_getTargetUser__FPv");
extern "C" void cFEStateNet_openUserPopup_4330(void* self, void* a1, int a2) __asm__("cFEStateNet_openUserPopup");
extern "C" void cFEStateNetMessenger_handleKeyboardText_4330(void* self) __asm__("cFEStateNetMessenger_handleKeyboardText");
extern "C" void cFEStateNetMessenger_showBuddyDetails_4330(void* self, int idx) __asm__("cFEStateNetMessenger_showBuddyDetails");
extern "C" void cFEStateNetMessenger_showRowSelectIcon_4330(void* self, int idx) __asm__("cFEStateNetMessenger_showRowSelectIcon");
extern "C" void cFEStateNetMessenger_placeScrollThumb_4330(void* self, int idx, int n) __asm__("cFEStateNetMessenger_placeScrollThumb");
extern "C" void cFEStateNetMessenger_colourRow_4330(void* self, int idx, int on) __asm__("cFEStateNetMessenger_colourRow");
extern char str_kT_231FindPlayer[];
extern char str_personapct_02d[];
extern char str_ps2Xpct_02d[];





/**
 * Handles the messenger screen's widget events: the buddy rows, the find-user keyboard and going back.
 *
 * By @p msg:
 * - kONGAINFOCUS: for the row "persona%02d" i (0..14) that @p pWidget is, selects buddy i + miScrollOffset
 *   (cFEStateNetMessenger_showBuddyDetails, cFEStateNetMessenger_showRowSelectIcon, cFEStateNetMessenger_placeScrollThumb) and highlights the row (cFEStateNetMessenger_colourRow(.., i, 1)), then runs
 *   cFEStateNet's handler cFEStateNet_onWidgetEvent.
 * - kONLOSEFOCUS: hides that row's "ps2X%02d" icon, sets @p pWidget's colour (virtual setColour) to (1, 0, 0, 0) and
 *   recolours the row by the buddy's state (cFEStateNetMessenger_colourRow(.., i, 0)), then cFEStateNet_onWidgetEvent.
 * - kONNEXT (a row picked): takes the buddy at index @p pWidget's mMiscData from the BuddyMan session (created and
 *   connected on demand), makes that name the current user (cFEStateNet_setTargetUser) and opens the user popup (cFEStateNet_openUserPopup).
 * - kONPREV: reports kONSCREENPOPUPPREV to the parent state (its onPopupEvent, vtable entry 17).
 * - kONMISC: opens the keyboard popup (cFEStateNet_openKeyboardWithLabelID: title kT_231FindPlayer, id kKeyboardFindUser, at most 16
 *   characters), sets its words +0x438 and +0x58 to 1 and changes two keys (cKeyboardPopup_setIncludeKey 75 on, 53
 *   off).
 * - kONKEYBOARDEND: cFEStateNetMessenger_handleKeyboardText (find the typed user, or send to the current one).
 * - anything else: cFEStateNet_onWidgetEvent.
 *
 * @param pWidget  the widget (On Tour: cUIThing* pWidget)
 * @param msg  the widget event
 */
void cFEStateNetMessenger::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    char buf[0x20];
    switch (msg) {
    case cUIState::kONPREV: {
        cUIState* parentState = mpParentState;
        parentState->onPopupEvent((cUIState*)this, cUIState::kONSCREENPOPUPPREV);
        break;
    }
    case cUIState::kONMISC:
        this->openKeyboardWithLabelID(0, GetHashValue32(str_kT_231FindPlayer), str_empty_d, 0,
                cFEStateNetMessenger::kKeyboardFindUser, 0x10);
        mpKeyboard->mbReferEventsToParent = 1;
        mpKeyboard->mbDisableForFirst = 1;
        cKeyboardPopup_setIncludeKey(mpKeyboard, 75, 1, 2);
        cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
        break;
    case cUIState::kONNEXT: {
        int idx = pWidget->mMiscData;
        if (idx < 0) {
            break;
        }
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan_createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_reconnect(BuddyMan_mBuddyMan);
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_disconnect(LobbyMan_mLobbyMan);
        }
        void* rosterEntry = BuddyMan_getRosterEntry_4330(BuddyMan_mBuddyMan, idx);
        if (rosterEntry == 0) {
            break;
        }
        cFEStateNet_setTargetUser_4330(((char*)this), rosterEntry);
        cFEStateNet_openUserPopup_4330(((char*)this), cFEStateNet_getTargetUser_4330(((char*)this)), 0);
        break;
    }
    case cUIState::kONKEYBOARDEND:
        cFEStateNetMessenger_handleKeyboardText_4330(((char*)this));
        break;
    case cUIState::kONGAINFOCUS:
        for (int i = 0; i < 15; i++) {
            sprintf(buf, str_personapct_02d, i);
            int id = pWidget->mHashName;
            if (id == GetHashValue32(buf)) {
                cFEStateNetMessenger_showBuddyDetails_4330(((char*)this), i + miScrollOffset);
                cFEStateNetMessenger_showRowSelectIcon_4330(((char*)this), i);
                cFEStateNetMessenger_placeScrollThumb_4330(((char*)this), i + miScrollOffset,
                        mNames.mpFinish - mNames.mpStart);
                cFEStateNetMessenger_colourRow_4330(((char*)this), i, 1);
                break;
            }
        }
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    case cUIState::kONLOSEFOCUS: {
        for (int i = 0; i < 15; i++) {
            sprintf(buf, str_personapct_02d, i);
            int id = pWidget->mHashName;
            if (id == GetHashValue32(buf)) {
                sprintf(buf, str_ps2Xpct_02d, i);
                cUIThing* xIcon = cUIScreen_getObjectByHashName_4330(mpScreen, GetHashValue32(buf));
                if (xIcon != 0) {
                    xIcon->setVisible(0);
                }
                pWidget->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
                cFEStateNetMessenger_colourRow_4330(((char*)this), i, 0);
                break;
            }
        }
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_getBuddyStatus);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_isTempEntry(void* self, int a1);
extern "C" int func_00263338(void* self, int a1);

static inline void* GetSession_001A4670()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Classifies a roster entry for the buddy list's row colour: flagged, online or offline.
 *
 * Returns kBuddyFlagged when the BuddyMan roster entry has flag 0x100000 (BuddyMan_isTempEntry), kBuddyOnline when
 * func_00263338 reports it online, else kBuddyOffline. cFEStateNetMessenger_colourRow colours them light blue, grey and dark blue.
 *
 * @param idx  BuddyMan roster index
 * @return kBuddyFlagged, kBuddyOffline or kBuddyOnline as above
 */
int cFEStateNetMessenger::getBuddyStatus(int idx)
{
    if (BuddyMan_isTempEntry(GetSession_001A4670(), idx) != 0) {
        return cFEStateNetMessenger::kBuddyFlagged;
    }
    if (func_00263338(GetSession_001A4670(), idx) != 0) {
        return cFEStateNetMessenger::kBuddyOnline;
    }
    return cFEStateNetMessenger::kBuddyOffline;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_getNameIndexForRow);
#ifdef SKIP_ASM
/**
 * Returns the mNames index shown in a visible buddy-list row: miScrollOffset + @p row.
 *
 * @param row  visible row (0..14)
 * @return the list index
 */
int cFEStateNetMessenger::getNameIndexForRow(int row)
{
    return miScrollOffset + row;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_handleKeyboardText);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void cFEStateNetMessenger_startFindUser(cFEStateNetMessenger* self, void* a1);
extern "C" void BuddyMan_sendMessage(void* self, char* a1, void* a2);
char* cFEStateNet_getTargetUser(void* self);

static inline void* GetSession_001A4750()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Handles the text typed in the messenger's keyboard popup, by the keyboard's id (its miMiscData).
 *
 * kKeyboardFindUser (find user, opened by cFEStateNetMessenger_onWidgetEvent): cFEStateNetMessenger_startFindUser with the keyboard's
 * mszEditString (+0x74). kKeyboardMessage (opened by cFEStateNet_openPlayerMessages): sends the text as a private message to the current
 * user (BuddyMan_sendMessage with cFEStateNet_getTargetUser's name). Other ids are ignored.
 */
void cFEStateNetMessenger::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    switch (keyboard->miMiscData) {
    case cFEStateNetMessenger::kKeyboardFindUser:
        startFindUser(keyboard->mszEditString);
        break;
    case cFEStateNetMessenger::kKeyboardMessage:
        BuddyMan_sendMessage(GetSession_001A4750(), this->getTargetUser(), mpKeyboard->mszEditString);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_startFindUser);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int strlen(const char* s);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void LobbyMan_findPlayer(void* self, const char* str);
extern char str_kT_POPUP220PersonaNameLength[];
extern char str_kT_BTNOK[];
extern char str_kT_POPUP231SubmittingFind[];

/**
 * Starts a find-user search for a typed name, or rejects a name shorter than 3 characters.
 *
 * Short names get a one-button popup (cFEStateNet_createPopup (createPopup)): "kT_POPUP220PersonaNameLength", OK, layer 3, id
 * 2054. Otherwise it shows a button-less "kT_POPUP231SubmittingFind" popup (id 2055, mbReceivePrev 0), stores the name
 * in mszSearchName (cBXString_operatorE1) and sends the lobby's find request LobbyMan_findPlayer(LobbyMan_mLobbyMan, name);
 * the reply arrives as event 227 (cFEStateNetMessenger_showUserFoundPopup) or an error 258 (cFEStateNetMessenger_handleErrorEvent).
 *
 * @param text  the typed name (C string)
 */
void cFEStateNetMessenger::startFindUser(void* text)
{
    const char* name = (const char*)text;
    if (strlen(name) < 3) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        int three = 3;
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP220PersonaNameLength);
        popup->info.mtMessage.eType = three;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miLayerOffset = three;
        popup->info.miMiscData = 2054;
        this->showPopup(popup);
    } else {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 0;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP231SubmittingFind);
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2055;
        popup->info.miLayerOffset = 3;
        popup->info.mbReceivePrev = 0;
        this->showPopup(popup);
        cBXString_operatorE1(&mszSearchName, name);
        LobbyMan_findPlayer(LobbyMan_mLobbyMan, name);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_onFoundUserPopupEvent);
#ifdef SKIP_ASM
extern "C" int strcasecmp(const char* a, const char* b);
extern "C" void cFEStateNet_setTargetUser(cFEStateNet* self, const char* str);
char* cFEStateNet_getTargetUser(void* self);
extern "C" void cFEStateNet_openUserPopup(cFEStateNet* self, const char* a1, int a2);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

/**
 * Handles the "user found" popup (id 2057): the first option opens the user-actions popup for the found player.
 *
 * cFEStateNetMessenger's vtable entry 33 (cFEStateNetMessenger_onPopupEvent routes popup 2057 here). On
 * kONSCREENPOPUPOPTION0, unless mszFoundName is the player's own persona (strcasecmp with
 * LobbyMan_mLobbyMan->mPersona), it makes that name the current user (cFEStateNet_setTargetUser) and opens the user popup
 * cFEStateNet_openUserPopup. Other events go to cFEStateNet's popup handler cFEStateNet_onPopupEvent. kONSCREENPOPUPOPTION0 is not
 * passed to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  popup event (kONSCREENPOPUPOPTION0 + option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY closed)
 */
void cFEStateNetMessenger::onFoundUserPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        if (strcasecmp((LobbyMan_mLobbyMan->mPersona.Str), mszFoundName.Str) != 0) {
            this->setTargetUser(mszFoundName.Str);
            this->openUserPopup(cFEStateNet_getTargetUser(this), 0);
        }
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_onUserActionsPopupEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateNetMessenger_rebuildNameList(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_redrawList(cFEStateNetMessenger* self);
extern "C" void cFEStateNet_openPlayerMessages(cFEStateNet* self, const char* a1, void* a2, int a3);
extern "C" void cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABC50(void* self, char* a1, int* out) __asm__("cFEStateNet_toggleBlockPlayer");
extern "C" void cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABE58(void* self, char* a1, int* out) __asm__("cFEStateNet_toggleBuddy");
extern "C" void cFEStateNet_showMaxBuddiesPopup(void* self);
extern "C" void cFEStateNet_challengePlayer(cFEStateNet* self, const char* a1, void* a2, int a3, int a4);

/**
 * Handles the 4/5-option user-actions popup (id 2059) for the current user: challenge, message, messenger, block.
 *
 * cFEStateNetMessenger's vtable entry 34. Option events: kONSCREENPOPUPOPTION0 challenge (cFEStateNet_challengePlayer(.., 1));
 * OPTION1 closes the popup and reads or sends a message (cFEStateNet_openPlayerMessages); OPTION2 adds or removes the user from the
 * messenger (cFEStateNet_toggleBuddy: kBuddyRosterFull shows "MaxBuddiesExceeded" via cFEStateNet_showMaxBuddiesPopup, else the popup is closed),
 * then rebuilds (cFEStateNetMessenger_rebuildNameList) and redraws (cFEStateNetMessenger_redrawList) the list; OPTION3 blocks or unblocks (cFEStateNet_toggleBlockPlayer, same
 * error check), then rebuilds the list without redrawing. Anything else goes to cFEStateNet_onPopupEvent. The current
 * user is cFEStateNet_getTargetUser's name.
 *
 * @param popup  the popup that sent the event
 * @param kind  popup event
 */
void cFEStateNetMessenger::onUserActionsPopupEvent(void* popup, unsigned int kind)
{
    int buddyErr;
    int buddyErr2;
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
        this->challengePlayer(cFEStateNet_getTargetUser(this), popup, cUIState::kONSCREENPOPUPOPTION0, 1);
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION1);
        this->openPlayerMessages(cFEStateNet_getTargetUser(this), popup, cUIState::kONSCREENPOPUPOPTION1);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABE58(this, cFEStateNet_getTargetUser(this), &buddyErr);
        if (buddyErr == kBuddyRosterFull) {
            cFEStateNet_showMaxBuddiesPopup(this);
        } else {
            cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION2);
        }
        rebuildNameList();
        redrawList();
        break;
    case cUIState::kONSCREENPOPUPOPTION3:
        cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABC50(this, cFEStateNet_getTargetUser(this), &buddyErr2);
        if (buddyErr2 == kBuddyRosterFull) {
            cFEStateNet_showMaxBuddiesPopup(this);
        } else {
            cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION3);
        }
        rebuildNameList();
        break;
    default:
        cFEStateNet_onPopupEvent(this, popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_onOfflineUserActionsPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
char* cFEStateNet_getTargetUser(void* self);
extern "C" void cFEStateNetMessenger_rebuildNameList(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_redrawList(cFEStateNetMessenger* self);
extern "C" void cFEStateNet_openPlayerMessages(cFEStateNet* self, const char* a1, void* a2, int a3);
extern "C" void cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABC50(void* self, char* a1, int* out) __asm__("cFEStateNet_toggleBlockPlayer");
extern "C" void cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABE58(void* self, char* a1, int* out) __asm__("cFEStateNet_toggleBuddy");
extern "C" void cFEStateNet_showMaxBuddiesPopup(void* self);

/**
 * Handles the 3-option user-actions popup (id 2060, offline users): message, messenger add/remove, block.
 *
 * cFEStateNetMessenger's vtable entry 35. kONSCREENPOPUPOPTION0 closes the popup and reads or sends a message
 * (cFEStateNet_openPlayerMessages); OPTION1 adds or removes the messenger entry (cFEStateNet_toggleBuddy) and OPTION2 blocks or unblocks
 * (cFEStateNet_toggleBlockPlayer); both show "MaxBuddiesExceeded" (cFEStateNet_showMaxBuddiesPopup) on kBuddyRosterFull, else close the popup, then
 * rebuild and redraw the list (cFEStateNetMessenger_rebuildNameList, cFEStateNetMessenger_redrawList). Anything else goes to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param kind  popup event
 */
void cFEStateNetMessenger::onOfflineUserActionsPopupEvent(void* popup, unsigned int kind)
{
    int buddyErr;
    int buddyErr2;
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION0);
        this->openPlayerMessages(cFEStateNet_getTargetUser(this), popup, cUIState::kONSCREENPOPUPOPTION0);
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABE58(this, cFEStateNet_getTargetUser(this), &buddyErr);
        if (buddyErr == kBuddyRosterFull) {
            cFEStateNet_showMaxBuddiesPopup(this);
        } else {
            cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION1);
        }
        rebuildNameList();
        redrawList();
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABC50(this, cFEStateNet_getTargetUser(this), &buddyErr2);
        if (buddyErr2 == kBuddyRosterFull) {
            cFEStateNet_showMaxBuddiesPopup(this);
        } else {
            cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION2);
        }
        rebuildNameList();
        redrawList();
        break;
    default:
        cFEStateNet_onPopupEvent(this, popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_onPopupEvent);
#ifdef SKIP_ASM

extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

/**
 * Routes an event from one of the messenger's popups to the handler for that popup.
 *
 * Switches on the popup's miMiscData (the id its creator gave it): 2057 goes to the messenger's own
 * virtual at vtable entry 33 (cFEStateNetMessenger_onFoundUserPopupEvent), 2059 to entry 34 (cFEStateNetMessenger_onUserActionsPopupEvent) and 2060 to entry 35 (cFEStateNetMessenger_onOfflineUserActionsPopupEvent),
 * each with (@p pPopup, @p popupEvent); any other popup goes to cFEStateNet's handler cFEStateNet_onPopupEvent.
 *
 * @param pPopup  the popup (On Tour: cUIState* pPopup)
 * @param popupEvent  the popup event
 */
void cFEStateNetMessenger::onPopupEvent(cUIState* pPopup, unsigned int popupEvent)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case 2057:
        {
            onFoundUserPopupEvent(pPopup, popupEvent);
        }
        break;
    case 2059:
        {
            onUserActionsPopupEvent(pPopup, popupEvent);
        }
        break;
    case 2060:
        {
            onOfflineUserActionsPopupEvent(pPopup, popupEvent);
        }
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, popupEvent);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_showUserFoundPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cBXString_operatorE(void* self, void* other);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames(void* self, int a1, int a2);
extern char str_kT_POPUP279UserFound[];

/**
 * Shows the "user found" popup for a find-player result event (type 227).
 *
 * Copies the event's persona name (+0x8) into mszFoundName and its online flag (+0x10) into mbFoundOnline, then shows a
 * one-option popup titled "kT_POPUP279UserFound" whose option is the found name (layer 3, id 2057, handled by
 * cFEStateNetMessenger_onFoundUserPopupEvent).
 *
 * @param src  the find-player event
 */
void cFEStateNetMessenger::showUserFoundPopup(online_FindPlayerEvent* src)
{
    cBXString_operatorE(&mszFoundName, &src->mName);
    mbFoundOnline = src->mOnline;
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    int three = 3;
    cPopupInfo* sub = &popup->info;
    popup->info.meType = 1;
    popup->info.mtTitle.ui = GetHashValue32(str_kT_POPUP279UserFound);
    popup->info.mtTitle.eType = three;
    sub->setPopupOptionNames(0, mszFoundName.Str);
    popup->info.miLayerOffset = three;
    popup->info.miMiscData = 2057;
    this->showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_showLookingForSelfPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern char str_kT_279LookingForSelf[];
extern char str_kT_BTNOK[];

/**
 * Shows the "you are looking for yourself" popup ("kT_279LookingForSelf", one OK button, id 2056).
 *
 * Called by the messenger's message handler cFEStateNetMessenger_onNetEvent on event 270. The text goes in the popup's title slot
 * (mtTitle), not the message.
 */
void cFEStateNetMessenger::showLookingForSelfPopup()
{
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    popup->info.meType = 1;
    popup->info.mtTitle.ui = GetHashValue32(str_kT_279LookingForSelf);
    popup->info.mtTitle.eType = 3;
    popup->info.setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
    popup->info.miLayerOffset = 3;
    popup->info.miMiscData = 2056;
    this->showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_showFindUserError);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void sprintf1(void* str, int a1, char* buf);
extern char str_kT_POPUP220PersonaNameLength[];
extern char str_kT_BTNOK[];
extern char str_kT_POPUP279InvalidName[];
extern char str_kT_POPUP279UserNotFound[];


/**
 * Shows the popup for a failed find-user request, by the error code @p msg->mError.
 *
 * 'iper' (0x69706572): prints mszSearchName into "kT_POPUP279InvalidName" (sprintf1 into mustrMessage) and shows it as
 * a unicode message titled "kT_POPUP279UserNotFound" with OK (id 2058). 'inam' (0x696E616D): the
 * "kT_POPUP220PersonaNameLength" popup (id 2054). Other codes go to cFEStateNet's message handler cFEStateNet_onNetEvent with
 * the event's type.
 *
 * @param msg  the error event (type 258)
 */
void cFEStateNetMessenger::showFindUserError(online_ErrorEvent* msg)
{
    switch (msg->mError) {
    case kLobbyErr_iper: {
        char* buf = (char*)&mustrMessage;
        int one = 1;
        int three = 3;
        cFELocale* obj = SSXApp->FELocale;
        sVEntry<int(void*, int)>* vt = (sVEntry<int(void*, int)>*)VPTR_OF(cUILocaleInterface, obj);
        sprintf1(buf, vt[4].fn(vthis(obj, vt[4]), GetHashValue32(str_kT_POPUP279InvalidName)), mszSearchName.Str);
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = one;
        cPopupInfo* sub = &popup->info;
        int textHash = GetHashValue32(str_kT_POPUP279UserNotFound);
        popup->info.mtMessage.pustr = (const unsigned short*)buf;
        popup->info.mtMessage.eType = one;
        popup->info.mtTitle.eType = three;
        popup->info.mtTitle.ui = textHash;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miLayerOffset = three;
        popup->info.miMiscData = 2058;
        this->showPopup(popup);
        break;
    }
    case kLobbyErr_inam: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        int three = 3;
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP220PersonaNameLength);
        popup->info.mtMessage.eType = three;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miLayerOffset = three;
        popup->info.miMiscData = 2054;
        this->showPopup(popup);
        break;
    }
    default:
        cFEStateNet::onNetEvent(msg->mType, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_handleErrorEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateNetMessenger_showFindUserError(cFEStateNetMessenger* self, online_ErrorEvent* msg);

/**
 * Routes an error event to cFEStateNetMessenger_showFindUserError while the find-user popup (id 2055) is up, else to cFEStateNet's handler.
 *
 * Checks that the state shows a popup (mAttrState & 6) and that mpPopup's miMiscData is 2055; otherwise calls
 * cFEStateNet_onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 */
void cFEStateNetMessenger::handleErrorEvent(int msgId, void* data)
{
    if (mAttrState & 6) {
        if (mpPopup->miMiscData == 2055) {
            showFindUserError((online_ErrorEvent*)data);
        } else {
            cFEStateNet::onNetEvent(msgId, data);
        }
    } else {
        cFEStateNet::onNetEvent(msgId, data);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_onNetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cFEStateNetMessenger_rebuildNameList(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_appendFlaggedNames(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_selectPendingBuddy(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_redrawList(cFEStateNetMessenger* self);
char* cFEStateNet_getTargetUser(void* self);
extern "C" void cFEStateNet_refreshUserPopup(cFEStateNet* self, const char* a1, int a2);
extern "C" void cFEStateNetMessenger_showLookingForSelfPopup(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_showUserFoundPopup(cFEStateNetMessenger* self, online_FindPlayerEvent* src);
extern "C" void cFEStateNetMessenger_handleErrorEvent(cFEStateNetMessenger* self, int a1, void* a2);

/**
 * Handles the online events delivered to the messenger (cFEStateNetMessenger's vtable entry 31).
 *
 * 263 rebuilds the name list (cFEStateNetMessenger_rebuildNameList) and then, like
 * 234/236/237/239/241/kNetEvent_BuddyRosterUpdate/265/kNetEvent_BuddyAdd/kNetEvent_BuddyDelete/274/275, unless the
 * disconnect popup is up (mDisconnectPopupOpen), adds new roster names (cFEStateNetMessenger_appendFlaggedNames), re-picks the pending buddy
 * (cFEStateNetMessenger_selectPendingBuddy), redraws the list (cFEStateNetMessenger_redrawList) and refreshes the open user popup (cFEStateNet_refreshUserPopup). 270 shows
 * cFEStateNetMessenger_showLookingForSelfPopup, 227 the find result (cFEStateNetMessenger_showUserFoundPopup), kNetEvent_Error errors go to cFEStateNetMessenger_handleErrorEvent. Anything else
 * refreshes the user popup and goes to cFEStateNet's handler cFEStateNet_onNetEvent, whose result is returned.
 *
 * @param eventType  event type
 * @param eventData  the event
 * @return 0, or cFEStateNet_onNetEvent's result for unhandled events
 */
int cFEStateNetMessenger::onNetEvent(int eventType, void* eventData)
{
    switch (eventType) {
    case 263:
        rebuildNameList();
    case 234: case 236: case 237: case 239: case 241: case kNetEvent_BuddyRosterUpdate:
    case 265: case kNetEvent_BuddyAdd: case kNetEvent_BuddyDelete: case 274: case 275:
        if (mDisconnectPopupOpen != 0) {
            break;
        }
        appendFlaggedNames();
        selectPendingBuddy();
        redrawList();
        this->refreshUserPopup(this->getTargetUser(), 0);
        break;
    case 270:
        showLookingForSelfPopup();
        break;
    case 227:
        showUserFoundPopup((online_FindPlayerEvent*)((void*)eventData));
        break;
    case kNetEvent_Error:
        handleErrorEvent(eventType, eventData);
        break;
    default:
        this->refreshUserPopup(this->getTargetUser(), 0);
        return cFEStateNet::onNetEvent(eventType, eventData);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_placeScrollThumb);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern char str_ScrollVector[];
extern char str_ScrollButton[];


/**
 * Moves the buddy list's scroll thumb to show position @p pos of @p count entries.
 *
 * Needs mpScreen and 0 <= pos <= count, count > 0. Reads the track "ScrollVector" (its size through vtable entry 20,
 * getSize) and places "ScrollButton" at the track's mPosition plus x -2 and y pos * (height - 15) / (count - 1
 * when count >= 2), then makes both visible.
 *
 * @param pos  selected index
 * @param count  number of entries
 */
void cFEStateNetMessenger::placeScrollThumb(int pos, int count)
{
    if (mpScreen == 0) return;
    if (pos < 0) return;
    if (count < pos) return;
    if (count <= 0) return;
    cUIThing* track = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ScrollVector));
    cUIThing* thumb = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ScrollButton));
    if (thumb == 0) return;
    if (track == 0) return;
    t3Vector size;
    track->getSize(&size);
    t3Vector trackPos = track->mPosition;
    float fpos = (float)pos;
    if (count >= 2) count--;
    float step = (size.y + -15.0f) / (float)count;
    t3Vector np = trackPos;
    np.y += fpos * step;
    np.x += -2.0f;
    thumb->mPosition = np;
    thumb->setVisible(1);
    track->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_selectPendingBuddy);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void* BuddyMan_getChallenge(void* self, int a1);
extern "C" int BuddyMan_getNumMessages(void* self);
extern "C" void* BuddyMan_getMessage(void* self, int a1);
struct sOwner1A5800;
extern "C" int cFEStateNetMessenger_findNameIndexByString(cFEStateNetMessenger* self, char** name);


static inline int Count1A52B0(BuddyMan* s) { return s->mChallengers._M_finish - s->mChallengers._M_start; }

static inline void* GetSession_001A52B0()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}


/**
 * Sets miSelectedIndex to the list index of the first player with a pending challenge, else of the first message.
 *
 * Takes the first BuddyMan challenger (BuddyMan_getChallenge(.., 0)) when there is one, otherwise the first private message
 * (BuddyMan_getMessage) when BuddyMan_getNumMessages counts any; looks the name up in mNames (cFEStateNetMessenger_findNameIndexByString). -1 when there is neither.
 */
void cFEStateNetMessenger::selectPendingBuddy()
{
    void* name;
    if ((Count1A52B0((BuddyMan*)GetSession_001A52B0()) != 0 && (name = BuddyMan_getChallenge(GetSession_001A52B0(), 0)) != 0)
        || (BuddyMan_getNumMessages(GetSession_001A52B0()) > 0 && (name = BuddyMan_getMessage(GetSession_001A52B0(), 0)) != 0)) {
        cBXString nameStr(*(cBXString*)name);
        miSelectedIndex = findNameIndexByString(&nameStr.Str);
    } else {
        miSelectedIndex = -1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_clearNames);
#ifdef SKIP_ASM
extern "C" void* func_0041610C(void* dst, void* src, int n);



/**
 * Empties mNames: deletes every cBXString in it.
 *
 * Pops from the back until the vector is empty; the trailing func_0041610C move and size adjustment are no-ops left
 * over from an inlined erase(begin, end).
 */
void cFEStateNetMessenger::clearNames()
{
    for (;;) {
        if (mNames.mpStart == mNames.mpFinish) break;
        cBXString* nameStr = mNames.mpFinish[-1];
        mNames.mpFinish--;
        delete nameStr;
    }
    cBXString** first = mNames.mpStart;
    cBXString** last = mNames.mpFinish;
    cBXString** finish = last;
    func_0041610C(first, last, (finish - last) * sizeof(cBXString*));
    mNames.mpFinish -= last - first;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_appendFlaggedNames);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_getNumRosterEntries(void* self);
extern "C" const char* BuddyMan_getRosterEntry(void* self, int idx);
extern "C" int BuddyMan_isTempEntryByName(void* self, const char* name);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cBXString_cBXString2(void* self, const char* str);
struct sOwner1A56D0;
extern "C" bool cFEStateNetMessenger_hasName(cFEStateNetMessenger* self, const char* name);
extern "C" void tFEStringPtrVector_insertAux(void* vec, void** pos, void* const* val);
extern char str_cBXString[];

static inline BuddyMan* GetSession_001A54D8()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

struct sElem1A54D8 {
    void* v;
    sElem1A54D8(void* const& x) : v(x) {}
    void* operator new(unsigned int, void* p) throw() { return p; }
};

static inline void Construct1A54D8(sElem1A54D8* p, void* const& x) { new (p) sElem1A54D8(x); }



static inline void PushBack1A54D8(cFEStateNetMessenger* feStateNetMessenger, void* x)
{
    tFEStringPtrVector* feStringPtrVector = &(*(&feStateNetMessenger->mNames));
    if (((sElem1A54D8*)(*(&feStateNetMessenger->mNames)).mpFinish) != ((sElem1A54D8*)(*(&feStateNetMessenger->mNames)).mpEndOfStorage)) {
        Construct1A54D8(((sElem1A54D8*)feStringPtrVector->mpFinish), x);
        ++(*(sElem1A54D8**)&(*(&feStateNetMessenger->mNames)).mpFinish);
    } else {
        tFEStringPtrVector_insertAux(feStringPtrVector, (void**)((sElem1A54D8*)(*(&feStateNetMessenger->mNames)).mpFinish), &x);
    }
}

/**
 * Appends to mNames every roster name with flag 0x100000 (BuddyMan_isTempEntryByName) that is not listed yet.
 *
 * Only once the roster is complete (BuddyMan mbRosterDone, +0xE8). New names are heap cBXStrings (cMemMan_alloc(4,
 * "cBXString")); cFEStateNetMessenger_hasName skips names already present.
 */
void cFEStateNetMessenger::appendFlaggedNames()
{
    if (GetSession_001A54D8()->mbRosterDone != 0) {
        int i;
        for (i = 0; i < BuddyMan_getNumRosterEntries(GetSession_001A54D8()); i++) {
            const char* name = BuddyMan_getRosterEntry(GetSession_001A54D8(), i);
            if (name != 0 && BuddyMan_isTempEntryByName(GetSession_001A54D8(), name) != 0 && hasName(name) == 0) {
                void* nameStr = cBXString_cBXString2(cMemMan_alloc(4, str_cBXString, 0x20000000, 0), name);
                PushBack1A54D8(this, nameStr);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_hasName);
#ifdef SKIP_ASM
extern "C" int strcasecmp(const char* a, const char* b);


static inline unsigned int Count1A56D0(cFEStateNetMessenger* feStateNetMessenger)
{
    return feStateNetMessenger->mNames.mpFinish - feStateNetMessenger->mNames.mpStart;
}

/**
 * Tells whether mNames already holds @p name (case-insensitive).
 *
 * @param name  the name to look for
 * @return true when found, else false
 */
bool cFEStateNetMessenger::hasName(const char* name)
{
    unsigned int i;
    for (i = 0; i < Count1A56D0((this)); i++) {
        // through a pointer to the entry: retail adds base first (mpStart[i]->Str puts the index first)
        cBXString** entry = &mNames.mpStart[i];
        if (strcasecmp((*entry)->Str, name) == 0) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_findNameIndex);
#ifdef SKIP_ASM

static inline unsigned int Count1A5768(cFEStateNetMessenger* feStateNetMessenger)
{
    return feStateNetMessenger->mNames.mpFinish - feStateNetMessenger->mNames.mpStart;
}

/**
 * Returns the index of @p name in mNames (case-insensitive), or -1.
 *
 * @param name  the name to look for
 * @return the index, or -1 when absent
 */
int cFEStateNetMessenger::findNameIndex(const char* name)
{
    unsigned int i;
    for (i = 0; i < Count1A5768((this)); i++) {
        // through a pointer to the entry: retail adds base first (mpStart[i]->Str puts the index first)
        cBXString** entry = &mNames.mpStart[i];
        if (strcasecmp((*entry)->Str, name) == 0) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_findNameIndexByString);
#ifdef SKIP_ASM
extern "C" int strcasecmp(const char* a, const char* b);


static inline unsigned int Count1A5800(cFEStateNetMessenger* feStateNetMessenger)
{
    return feStateNetMessenger->mNames.mpFinish - feStateNetMessenger->mNames.mpStart;
}

/**
 * Returns the index in mNames of the name a cBXString holds (case-insensitive), or -1.
 *
 * Same as cFEStateNetMessenger_findNameIndex, but takes a cBXString (pointer to its char pointer).
 *
 * @param name  the cBXString to look for
 * @return the index, or -1 when absent
 */
int cFEStateNetMessenger::findNameIndexByString(char** name)
{
    unsigned int i;
    for (i = 0; i < Count1A5800((this)); i++) {
        // through a pointer to the entry: retail adds base first (mpStart[i]->Str puts the index first)
        cBXString** entry = &mNames.mpStart[i];
        if (strcasecmp((*entry)->Str, *name) == 0) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_rebuildNameList);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_getNumRosterEntries(void* self);
extern "C" const char* BuddyMan_getRosterEntry(void* self, int idx);
extern "C" void* BuddyMan_getChallenge(void* self, int a1);
extern "C" int BuddyMan_findRosterEntry(void* self, const char* name);
extern "C" int BuddyMan_isTempEntry(void* self, int a1);
extern "C" int BuddyMan_hasChallengeFrom(void* self, const char* name);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cBXString_cBXString1(void* self, void* other);
extern "C" void* cBXString_cBXString2(void* self, const char* str);
struct sOwner1A5450;
extern "C" void cFEStateNetMessenger_clearNames(cFEStateNetMessenger* self);
extern "C" void tFEStringPtrVector_insertAux(void* vec, void** pos, void* const* val);
extern "C" void cUIMenu_setScrollableMenu(void* self, unsigned char a1);
extern char str_cBXString[];
extern char str_playerMenu[];

static inline void* GetSession_001A5898()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}


static inline int Count1A5898(BuddyMan* s) { return s->mChallengers._M_finish - s->mChallengers._M_start; }

struct sElem1A5898 {
    void* v;
    sElem1A5898(void* const& x) : v(x) {}
    void* operator new(unsigned int, void* p) throw() { return p; }
};

static inline void Construct1A5898(sElem1A5898* p, void* const& x) { new (p) sElem1A5898(x); }



static inline void PushBack1A5898(cFEStateNetMessenger* feStateNetMessenger, void* x)
{
    tFEStringPtrVector* feStringPtrVector = &(*(&feStateNetMessenger->mNames));
    void* const* px = &x;
    if (((sElem1A5898*)(*(&feStateNetMessenger->mNames)).mpFinish) != ((sElem1A5898*)(*(&feStateNetMessenger->mNames)).mpEndOfStorage)) {
        Construct1A5898(((sElem1A5898*)feStringPtrVector->mpFinish), x);
        ++(*(sElem1A5898**)&(*(&feStateNetMessenger->mNames)).mpFinish);
    } else {
        tFEStringPtrVector_insertAux(feStringPtrVector, (void**)((sElem1A5898*)(*(&feStateNetMessenger->mNames)).mpFinish), px);
    }
}

/**
 * Rebuilds mNames from the BuddyMan roster in display order: challengers, online, flagged, then offline buddies.
 *
 * Only once the roster is complete (mbRosterDone). After emptying the list (cFEStateNetMessenger_clearNames) it appends copies of: each
 * pending challenger's name that is in the roster (BuddyMan_getChallenge, BuddyMan_findRosterEntry); the roster names with no challenge
 * (BuddyMan_hasChallengeFrom) and no flag 0x100000 (BuddyMan_isTempEntry) whose byte +0xA7 is non-zero; those with flag 0x100000; and the
 * rest with byte +0xA7 zero. Finally resizes "playerMenu" (cUIMenu_setScrollableMenu) when its item count (+0x96)
 * differs. Returns early when the roster is empty.
 *
 */
void cFEStateNetMessenger::rebuildNameList()
{
    cFEStateNetMessenger* self = this;
    if (((BuddyMan*)GetSession_001A5898())->mbRosterDone == 0) {
        return;
    }
    self->clearNames();
    int count = BuddyMan_getNumRosterEntries(GetSession_001A5898());
    if (count == 0) {
        return;
    }
    int j;
    for (j = 0; j < Count1A5898((BuddyMan*)GetSession_001A5898()); j++) {
        void** name = (void**)BuddyMan_getChallenge(GetSession_001A5898(), j);
        if (name != 0 && BuddyMan_findRosterEntry(GetSession_001A5898(), (const char*)*name) >= 0) {
            PushBack1A5898(self, cBXString_cBXString1(cMemMan_alloc(4, str_cBXString, 0x20000000, 0), name));
        }
    }
    int i;
    for (i = 0; i < count; i++) {
        const char* name = BuddyMan_getRosterEntry(GetSession_001A5898(), i);
        if (name != 0 && name[167] != 0 && BuddyMan_hasChallengeFrom(GetSession_001A5898(), name) == 0
            && BuddyMan_isTempEntry(GetSession_001A5898(), i) == 0) {
            PushBack1A5898(self, cBXString_cBXString2(cMemMan_alloc(4, str_cBXString, 0x20000000, 0), name));
        }
    }
    for (i = 0; i < count; i++) {
        const char* name = BuddyMan_getRosterEntry(GetSession_001A5898(), i);
        if (name != 0 && BuddyMan_isTempEntry(GetSession_001A5898(), i) != 0 && BuddyMan_hasChallengeFrom(GetSession_001A5898(), name) == 0) {
            PushBack1A5898(self, cBXString_cBXString2(cMemMan_alloc(4, str_cBXString, 0x20000000, 0), name));
        }
    }
    for (i = 0; i < count; i++) {
        const char* name = BuddyMan_getRosterEntry(GetSession_001A5898(), i);
        if (name != 0 && name[167] == 0 && BuddyMan_hasChallengeFrom(GetSession_001A5898(), name) == 0
            && BuddyMan_isTempEntry(GetSession_001A5898(), i) == 0) {
            PushBack1A5898(self, cBXString_cBXString2(cMemMan_alloc(4, str_cBXString, 0x20000000, 0), name));
        }
    }
    if (((void*)self->mpScreen) != 0) {
        cUIMenu* list = (cUIMenu*)cUIScreen_getObjectByHashName(((void*)self->mpScreen), GetHashValue32(str_playerMenu));
        int n = self->mNames.mpFinish - self->mNames.mpStart;
        if (list->mScrollItemNum != n) {
            cUIMenu_setScrollableMenu(list, n);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_showRowSelectIcon);
#ifdef SKIP_ASM

extern char str_ps2Xpct_02d[];
extern "C" int sprintf(char* buf, const char* fmt, ...);
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cFEStateNetMessenger_colourRow(cFEStateNetMessenger* self, unsigned int index, int flag);

/**
 * Shows the "ps2X%02d" button icon on the selected buddy row only and repaints all 15 rows.
 *
 * For each row 0..14 it sets the icon's visibility (vtable entry 9, setVisible) to row == @p sel and calls
 * cFEStateNetMessenger_colourRow(self, sel, row == sel). Likely bug: it passes @p sel, not the loop's row, to cFEStateNetMessenger_colourRow, so only the
 * selected row is repainted (15 times, ending highlighted only for row 14); the callers re-highlight it afterwards.
 *
 * @param sel  selected visible row, or -1 for none
 */
void cFEStateNetMessenger::showRowSelectIcon(int sel)
{
    char buf[32];
    int i;
    for (i = 0; i < 15; i++) {
        sprintf(buf, str_ps2Xpct_02d, i);
        cUIText* obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(buf));
        if (((void*)obj) != 0) {
            obj->setVisible(i == sel);
        }
        colourRow(sel, i == sel);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_showBuddyDetails);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_findRosterEntryNoCase(void* self, cBXString* name);
extern "C" const char* BuddyMan_getRosterEntry(void* self, int idx);
extern "C" int func_00263338(void* self, int a1);
extern "C" int BuddyMan_isInSameGame(void* self, int a1);
extern "C" void cFEStateNet_showBuddyPresence(cFEStateNet* self, const char* str, int a2);
extern char str_sp[];
extern char str_TextBuddyLocation[];
extern char str_TextBuddyName[];
extern char str_kT_279NoBuddies[];
extern char str_kT_CMNUpdateEAMsgr[];
extern char str_kT_279PresenceOffline[];

static inline BuddyMan* GetSession_001A6070()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Shows a buddy's name and location in "TextBuddyName" / "TextBuddyLocation".
 *
 * With an empty mNames it blanks the name and shows "kT_279NoBuddies" (roster complete) or "kT_CMNUpdateEAMsgr".
 * Otherwise it finds entry @p idx in the roster (BuddyMan_findRosterEntryNoCase), copies the name into mszShownName, shows it, and shows
 * the location (cFEStateNet_showBuddyPresence) when the buddy is online (func_00263338), else "kT_279PresenceOffline".
 *
 * @param idx  index into mNames
 * @return true when a buddy was shown, false otherwise
 */
bool cFEStateNetMessenger::showBuddyDetails(int idx)
{
    if (mpScreen == 0) {
        return false;
    }
    cUIText* name = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextBuddyName));
    cUIText* status = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextBuddyLocation));
    if (status == 0 || name == 0) {
        return false;
    }
    int n = mNames.mpFinish - mNames.mpStart;
    if (n == 0) {
        cUIText_setAsciiString(name, str_sp);
        if (GetSession_001A6070()->mbRosterDone != 0) {
            cUIText_setUnicodeStringByID(status, GetHashValue32(str_kT_279NoBuddies));
        } else {
            cUIText_setUnicodeStringByID(status, GetHashValue32(str_kT_CMNUpdateEAMsgr));
            GetSession_001A6070();
        }
        return false;
    }
    if (idx >= n) {
        return false;
    }
    // through a pointer to the entry: retail adds base first (mpStart[idx] puts the index first)
    cBXString** entry = &mNames.mpStart[idx];
    cBXString* buddyName = *entry;
    int id = BuddyMan_findRosterEntryNoCase(GetSession_001A6070(), buddyName);
    const char* str = BuddyMan_getRosterEntry(GetSession_001A6070(), id);
    if (str == 0) {
        return false;
    }
    cBXString_operatorE1(&mszShownName, str);
    cUIText_setAsciiString(name, str);
    name->setVisible(1);
    status->setVisible(1);
    if (func_00263338(GetSession_001A6070(), id) != 0) {
        this->showBuddyPresence(str, BuddyMan_isInSameGame(GetSession_001A6070(), id));
    } else {
        cUIText_setUnicodeStringByID(status, GetHashValue32(str_kT_279PresenceOffline));
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_setRowStatusIcon);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_IconMessagepct_02d[];
extern char str_IconBlockedpct_02d[];
extern char str_IconChallengepct_02d[];

/**
 * Shows one of a buddy row's status icons: kRowIconBlocked, kRowIconMessage, kRowIconChallenge; other values none.
 *
 * Toggles "IconMessage%02d", "IconBlocked%02d" and "IconChallenge%02d" for row @p index (0..14) through vtable entry 9
 * (setVisible).
 *
 * @param index  visible row
 * @param state  icon to show
 */
void cFEStateNetMessenger::setRowStatusIcon(unsigned int index, int state)
{
    char name[32];
    if (mpScreen == 0) {
        return;
    }
    if (index >= 15) {
        return;
    }
    sprintf(name, str_IconMessagepct_02d, index);
    cUIThing* messageIcon = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name));
    sprintf(name, str_IconBlockedpct_02d, index);
    cUIThing* blockedIcon = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name));
    sprintf(name, str_IconChallengepct_02d, index);
    cUIThing* challengeIcon = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name));
    switch (state) {
    case cFEStateNetMessenger::kRowIconBlocked:
        if (messageIcon) messageIcon->setVisible(0);
        if (blockedIcon) blockedIcon->setVisible(1);
        if (challengeIcon) challengeIcon->setVisible(0);
        break;
    case cFEStateNetMessenger::kRowIconMessage:
        if (messageIcon) messageIcon->setVisible(1);
        if (blockedIcon) blockedIcon->setVisible(0);
        if (challengeIcon) challengeIcon->setVisible(0);
        break;
    case cFEStateNetMessenger::kRowIconChallenge:
        if (messageIcon) messageIcon->setVisible(0);
        if (blockedIcon) blockedIcon->setVisible(0);
        if (challengeIcon) challengeIcon->setVisible(1);
        break;
    default:
        if (messageIcon) messageIcon->setVisible(0);
        if (blockedIcon) blockedIcon->setVisible(0);
        if (challengeIcon) challengeIcon->setVisible(0);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_setRowName);
#ifdef SKIP_ASM
extern "C" int sprintf(char* buf, const char* fmt, ...);
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern char str_personapct_02d[];

/**
 * Writes a name into buddy row @p index ("persona%02d") and stores @p rosterIndex in the text's miMiscData.
 *
 * cFEStateNetMessenger_onWidgetEvent reads that word back (+0x18) as the roster index when the row is picked.
 *
 * @param index  visible row (0..14)
 * @param str  the name to show
 * @param rosterIndex  roster index, or -1 for an empty row
 */
void cFEStateNetMessenger::setRowName(unsigned int index, const char* str, int rosterIndex)
{
    char buf[32];
    if (mpScreen != 0 && index < 0xF) {
        sprintf(buf, str_personapct_02d, index);
        cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(buf));
        if (text != 0) {
            cUIText_setAsciiString(text, str);
            text->mMiscData = rosterIndex;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_colourRow);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" int cFEStateNetMessenger_getBuddyStatus(cFEStateNetMessenger* self, int idx);
extern "C" int cFEStateNetMessenger_getNameIndexForRow(cFEStateNetMessenger* self, int a1);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_findRosterEntryNoCase(void* self, cBXString* name);
extern char str_personapct_02d[];
extern char str_overlaypct_02d[];

static inline void* GetSession_001A66A8()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Colours a buddy row: orange when highlighted, otherwise by the buddy's status.
 *
 * Highlighted (@p flag): "overlay%02d" (1, 0.61, 0.24, 0) and "persona%02d" white. Otherwise rows past the list get a
 * cleared overlay; listed rows get a white name and an overlay by cFEStateNetMessenger_getBuddyStatus: kBuddyOnline light blue, kBuddyFlagged
 * grey, kBuddyOffline dark blue (vtable entry 11, setColour).
 *
 * @param index  visible row (0..14)
 * @param flag  non-zero for the highlighted row
 */
void cFEStateNetMessenger::colourRow(unsigned int index, int flag)
{
    char name[32];
    if (mpScreen == 0 || index >= 15) {
        return;
    }
    sprintf(name, str_personapct_02d, index);
    cUIText* persona = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name));
    sprintf(name, str_overlaypct_02d, index);
    cUIText* overlay = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name));
    if (flag != 0) {
        overlay->setColour(tARGB(1.0f, 0.6078431606292725f, 0.24313727021217346f, 0.0f));
        persona->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        return;
    }
    unsigned int idx = getNameIndexForRow(index);
    if (idx >= (unsigned int)(mNames.mpFinish - mNames.mpStart)) {
        overlay->setColour(tARGB(0.0f, 0.0f, 0.0f, 0.0f));
        return;
    }
    persona->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    switch (getBuddyStatus(BuddyMan_findRosterEntryNoCase(GetSession_001A66A8(),
            mNames[idx]))) {
    case cFEStateNetMessenger::kBuddyOnline:
        overlay->setColour(tARGB(1.0f, 0.5372549295425415f, 0.7411764860153198f, 0.874509871006012f));
        break;
    case cFEStateNetMessenger::kBuddyFlagged:
        overlay->setColour(tARGB(1.0f, 0.501960813999176f, 0.501960813999176f, 0.501960813999176f));
        break;
    case cFEStateNetMessenger::kBuddyOffline:
    default:
        overlay->setColour(tARGB(1.0f, 0.30588236451148987f, 0.545098066329956f, 0.7019608020782471f));
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_redrawList);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cFEStateNetMessenger_showRowSelectIcon(cFEStateNetMessenger* self, int sel);
extern "C" bool cFEStateNetMessenger_showBuddyDetails(cFEStateNetMessenger* self, int sel);
extern "C" void cFEStateNetMessenger_colourRow(cFEStateNetMessenger* self, unsigned int index, int flag);
extern "C" void cFEStateNetMessenger_updatePendingHints(cFEStateNetMessenger* self);
struct sOwner1A6E70;
extern "C" void cFEStateNetMessenger_removeStaleNames(cFEStateNetMessenger* self);
extern "C" void cFEStateNetMessenger_fillRow(cFEStateNetMessenger* self, unsigned int index, const char* name, int a3);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_findRosterEntryNoCase(void* self, cBXString* name);
extern "C" const char* BuddyMan_getRosterEntry(void* self, int idx);
extern "C" void cUIMenu_setScrollableMenu(void* self, unsigned char a1);
extern char str_playerMenu[];

static inline void* GetSession_001A6978()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}



static inline unsigned int Size_001A6978(cFEStateNetMessenger* feStateNetMessenger)
{
    return feStateNetMessenger->mNames.mpFinish - feStateNetMessenger->mNames.mpStart;
}

/**
 * Redraws the buddy list: drops stale names, fills the 15 rows from miScrollOffset and updates the selection.
 *
 * Removes names that left the roster (cFEStateNetMessenger_removeStaleNames), refreshes the next-pending hints (cFEStateNetMessenger_updatePendingHints), clamps the
 * first row so the last 15 entries fill the view, fills each row (cFEStateNetMessenger_fillRow, cFEStateNetMessenger_colourRow), resizes "playerMenu"
 * (at least 1 item), shows the selected buddy's details (cFEStateNetMessenger_showBuddyDetails) and icon (cFEStateNetMessenger_showRowSelectIcon, cFEStateNetMessenger_colourRow), then
 * blanks the rows after the filled ones.
 *
 */
void cFEStateNetMessenger::redrawList()
{
    cFEStateNetMessenger* self = this;
    if (((void*)self->mpScreen) == 0) {
        return;
    }
    self->removeStaleNames();
    self->updatePendingHints();
    unsigned int n = Size_001A6978(self);
    unsigned int first = ((unsigned int)self->miScrollOffset);
    if (n >= 16) {
        if (n - first < 15) {
            int top = n - 15;
            first = top;
        }
    }
    int count = 0;
    int row = 0;
    while (row < 15 && first < Size_001A6978(self)) {
        // through a pointer to the entry: retail adds base first (mpStart[first] puts the index first)
        cBXString** entry = &self->mNames.mpStart[first];
        cBXString* name = *entry;
        int idx = BuddyMan_findRosterEntryNoCase(GetSession_001A6978(), name);
        if (idx < 0) {
            self->fillRow(row, 0, -1);
        } else {
            count++;
            self->fillRow(row, BuddyMan_getRosterEntry(GetSession_001A6978(), idx), idx);
            self->colourRow(row, 0);
        }
        row++;
        first++;
    }
    cUIMenu* menu = (cUIMenu*)cUIScreen_getObjectByHashName(((void*)self->mpScreen), GetHashValue32(str_playerMenu));
    if (((cUIText*)menu) != 0) {
        if (menu->mScrollItemNum != Size_001A6978(self)) {
            cUIMenu_setScrollableMenu(menu, Size_001A6978(self));
            if (Size_001A6978(self) == 0) {
                cUIMenu_setScrollableMenu(menu, 1);
            }
        }
        if (self->showBuddyDetails(menu->mScrollItemCurrent) != 0 && Size_001A6978(self) != 0) {
            self->showRowSelectIcon(menu->mScrollItemCurrent - menu->mScrollItemOffset);
            self->colourRow(menu->mScrollItemCurrent - menu->mScrollItemOffset, 1);
        } else {
            self->showRowSelectIcon(-1);
        }
    }
    for (row = count; row < 15; row++) {
        self->fillRow(row, 0, -1);
        self->colourRow(row, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_selectMenuItem);
#ifdef SKIP_ASM
extern char str_playerMenu[];
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);

/**
 * Selects entry @p idx of the "playerMenu" menu (cUIMenu_setSelectedByIndex) when the screen exists.
 *
 * @param idx  menu index; negative values are ignored
 */
void cFEStateNetMessenger::selectMenuItem(int idx)
{
    if (mpScreen != 0 && idx >= 0) {
        void* menu = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_playerMenu));
        if (menu != 0) {
            cUIMenu_setSelectedByIndex(menu, idx);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_updatePendingHints);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cFEStateNetMessenger_selectPendingBuddy(cFEStateNetMessenger* self);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern char str_ps2L1[];
extern char str_TextEqGoToNext[];
extern char str_IconNextChallenge[];
extern char str_IconNextMessage[];


static inline int Count1A6CA0(BuddyMan* s) { return s->mChallengers._M_finish - s->mChallengers._M_start; }

static inline void* GetSession_001A6CA0()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Updates the "next challenge / next message" hints from the first pending buddy (cFEStateNetMessenger_selectPendingBuddy).
 *
 * Shows "ps2L1" and "TextEqGoToNext" when miSelectedIndex >= 0, and then "IconNextChallenge" when BuddyMan has
 * challengers, else "IconNextMessage"; both icons are hidden when nothing is pending.
 */
void cFEStateNetMessenger::updatePendingHints()
{
    if (mpScreen == 0) {
        return;
    }
    selectPendingBuddy();
    int has = miSelectedIndex >= 0;
    cUIThing* hintObj = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2L1));
    if (hintObj != 0) {
        hintObj->setVisible(has);
    }
    hintObj = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextEqGoToNext));
    if (hintObj != 0) {
        hintObj->setVisible(has);
    }
    cUIThing* challengeIcon = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen,
            GetHashValue32(str_IconNextChallenge));
    cUIThing* messageIcon = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen,
            GetHashValue32(str_IconNextMessage));
    if (challengeIcon != 0 && messageIcon != 0) {
        if (!has) {
            challengeIcon->setVisible(0);
            messageIcon->setVisible(0);
        } else if (Count1A6CA0((BuddyMan*)GetSession_001A6CA0()) != 0) {
            challengeIcon->setVisible(has);
            messageIcon->setVisible(0);
        } else {
            messageIcon->setVisible(has);
            challengeIcon->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_removeStaleNames);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_findRosterEntryNoCase(void* self, cBXString* name);
extern "C" void* func_0041610C(void* dst, void* src, int n);

static inline void* GetSession_001A6E70()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}


static inline cBXString** Copy1A6E70(cBXString** first, cBXString** last, cBXString** result)
{
    func_0041610C(result, first, (last - first) * sizeof(cBXString*));
    return result + (last - first);
}


// mNames.erase(pos): closes the gap at pos. names is &self->mNames (retail reads the end through both). Passing pos
// to an inline function keeps retail's index-first address add.
static inline void Erase1A6E70(cFEStateNetMessenger* self, tFEStringPtrVector* names, cBXString** pos)
{
    if (pos + 1 != self->mNames.mpFinish) {
        Copy1A6E70(pos + 1, names->mpFinish, pos);
    }
    self->mNames.mpFinish--;
}


/**
 * Removes from mNames every name the BuddyMan roster no longer has (BuddyMan_findRosterEntryNoCase < 0).
 *
 * Walks backwards and closes each gap with Erase1A6E70 (Copy1A6E70). The removed cBXStrings are neither destroyed nor
 * freed (likely leak).
 */
void cFEStateNetMessenger::removeStaleNames()
{
    int i;
    for (i = (mNames.mpFinish - mNames.mpStart) - 1; i >= 0; i--) {
        tFEStringPtrVector* feStringPtrVector = &mNames;
        // through a pointer to the entry: retail adds base first (mpStart[i] puts the index first)
        cBXString** entry = &mNames.mpStart[i];
        cBXString* name = *entry;
        if (BuddyMan_findRosterEntryNoCase(GetSession_001A6E70(), name) < 0) {
            Erase1A6E70(this, feStringPtrVector, &mNames.mpStart[i]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", func_001A6F70);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_getNumRosterEntries(void* self);
extern "C" const char* BuddyMan_getRosterEntry(void* self, int idx);
extern "C" int BuddyMan_isTempEntry(void* self, int a1);
extern "C" int BuddyMan_hasChallengeFrom(void* self, const char* name);
// PORT: the unit declares BuddyMan_hasMessageFrom with an int name parameter; this caller passes a string
extern "C" int BuddyMan_hasMessageFrom(void* self, const char* a1);
extern "C" void BuddyMan_moveToRosterList(void* self, const char* a1, int a2, void* a3);

static inline void* GetSession_001A6F70()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Calls BuddyMan_moveToRosterList(name, 2) for each roster entry with flag 0x100000 that has no challenge and no message.
 *
 * Walks the BuddyMan roster (BuddyMan_getNumRosterEntries, BuddyMan_getRosterEntry); the challenge and message checks are BuddyMan_hasChallengeFrom and
 * BuddyMan_hasMessageFrom. No caller or vtable reference was found.
 */
extern "C" void func_001A6F70(void)
{
    char buf[0x10];
    int n = BuddyMan_getNumRosterEntries(GetSession_001A6F70());
    for (int i = 0; i < n; i++) {
        const char* name = BuddyMan_getRosterEntry(GetSession_001A6F70(), i);
        if (name != 0 && BuddyMan_isTempEntry(GetSession_001A6F70(), i) != 0) {
            int hasEntry = BuddyMan_hasChallengeFrom(GetSession_001A6F70(), name);
            int hasMessages = BuddyMan_hasMessageFrom(GetSession_001A6F70(), name);
            if (hasEntry == 0 && hasMessages == 0)
                BuddyMan_moveToRosterList(GetSession_001A6F70(), name, 2, buf);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateNetMessenger_fillRow);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_hasChallengeFrom(void* self, const char* name);
extern "C" int BuddyMan_isBlockedByName(void* self, const char* name);
// PORT: the unit declares BuddyMan_hasMessageFrom with an int name parameter; this caller passes a string
extern "C" int BuddyMan_hasMessageFrom(void* self, const char* a1);
extern "C" void cFEStateNetMessenger_setRowStatusIcon(cFEStateNetMessenger* self, unsigned int index, int state);
extern "C" void cFEStateNetMessenger_setRowName(cFEStateNetMessenger* self, unsigned int index, const char* str, int a3);
extern "C" void cFEStateNetMessenger_colourRow(cFEStateNetMessenger* self, unsigned int index, int flag);
extern char str_sp[];

static inline void* GetSession_001A71B0()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Fills one buddy row: status icon (cFEStateNetMessenger_setRowStatusIcon) and name (cFEStateNetMessenger_setRowName), or a blank highlighted row.
 *
 * A null @p name blanks the row (no icon, name " ", highlighted colour). Otherwise the icon is 2 for a pending
 * challenge (BuddyMan_hasChallengeFrom), 0 for a blocked user (BuddyMan_isBlockedByName), 1 for unread messages (BuddyMan_hasMessageFrom), else none.
 *
 * @param index  visible row (0..14)
 * @param name  roster entry (its name first), or 0
 * @param rosterIndex  roster index stored in the row's text
 */
void cFEStateNetMessenger::fillRow(unsigned int index, const char* name, int rosterIndex)
{
    if (index >= 15) {
        return;
    }
    if (name == 0) {
        setRowStatusIcon(index, 3);
        setRowName(index, str_sp, rosterIndex);
        colourRow(index, 1);
        return;
    }
    if (BuddyMan_hasChallengeFrom(GetSession_001A71B0(), name)) {
        setRowStatusIcon(index, 2);
    } else if (BuddyMan_isBlockedByName(GetSession_001A71B0(), name)) {
        setRowStatusIcon(index, 0);
    } else if (BuddyMan_hasMessageFrom(GetSession_001A71B0(), name)) {
        setRowStatusIcon(index, 1);
    } else {
        setRowStatusIcon(index, 3);
    }
    setRowName(index, name, rosterIndex);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_showBuddyPresence);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
int UIAsciiToUnicode_i(unsigned short* dst, const char* src) __asm__("UIAsciiToUnicode__FPUsPCc");
extern "C" const char* cDirtysock_tag_TagFieldFind(const char* record, const char* name);
extern "C" int cDirtysock_tag_TagFieldGetNumber(const char* tag, int defval);
extern "C" int cDirtysock_tag_TagFieldGetString4(const char* tag, char* buf, int size, const char* defval) __asm__("cDirtysock_tag_TagFieldGetString");
extern "C" void buildRoomDisplayName(const char* src, void* out);
extern "C" void strcpy1(void* str, int a1);
extern "C" void strcat1(void* str, unsigned short* s);
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...); the unit declares a 3-arg view
extern "C" void sprintf1_1A7390(void* str, int fmt, ...) __asm__("sprintf1");
extern "C" unsigned short* cFont_textSmartLimit1(void* f, float sx, float width, const unsigned short* str, unsigned short* dst, int max);
extern "C" char* cUIText_getFont(void* text);
extern "C" void cUIText_setUnicodeString(cUIText* text, char* str);
extern "C" void _Utf8DecodeStringToUCS2(unsigned short* dst, int n, const char* src);
extern "C" char* strcat(char*, const char*);
extern "C" char* strcpy(char* dst, const char* src);
extern char str_sp[];
extern char str_empty_d[];
extern char str_LOCID[];
extern char str_SSX3ID[];
extern char str_SZ1[];
extern char str_SZ2[];
extern char str_SZ3[];
extern char str_TextBuddyLocation[];
extern char str_TextBuddyName[];
extern char str_kT_279PresenceOffline[];
extern char str_kT_279PresenceOnline[];
extern char str_kT_279PresenceLobby[];
extern char str_kT_279PresenceNews[];
extern char str_kT_279PresenceStats[];
extern char str_kT_279PresenceMessenger[];
extern char str_kT_279PresenceSelecting[];
extern char str_kT_279PresenceRoom[];
extern char str_kT_279PresenceBeingChallenged[];
extern char str_kT_279PresenceChallenging[];
extern char str_kT_279PresenceRacing[];

struct sVEntry_001A7390 {
    short delta;
    short index;
    int (*fn)(void*, int);
};



static inline int Loc1A7390(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001A7390* vt = (sVEntry_001A7390*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}

/**
 * Shows a buddy's presence in "TextBuddyLocation" from the roster entry's LOCID/SZ1 presence tags.
 *
 * Reads LOCID, SSX3ID and SZ1..SZ3 from the entry's tag text (+0x54). With @p mode 0 it shows "name tags" wrapped over
 * the name and location texts (cFont_textSmartLimit1). Otherwise LOCID selects the text: 0 Online, 1 Offline, 2 Lobby, 3 Room
 * ("kT_279PresenceRoom" + room name from SZ1, buildRoomDisplayName), 4 News, 5 Stats, 6 Selecting, 7 Challenging %s, 8
 * BeingChallenged %s, 9 Racing %s (SZ1), 10 Messenger. Other values leave the text unchanged.
 *
 * @param name  BuddyMan roster entry (name first, tag text at +0x54)
 * @param mode  0 for the raw dump, else the localised presence (cFEStateNetMessenger_showBuddyDetails passes BuddyMan_isInSameGame's result)
 */
void cFEStateNet::showBuddyPresence(const char* name, int mode)
{
    unsigned short out[80];
    char detail1[0x20];
    char detail2[0x20];
    char detail3[0x20];
    void* screen = mpScreen;
    if (screen == 0 || name == 0) {
        return;
    }
    cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextBuddyName));
    cUIText* locationText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextBuddyLocation));
    if (locationText == 0) {
        return;
    }
    const char* tags = name + 0x54;
    unsigned int state = cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(tags, str_LOCID), -1);
    cDirtysock_tag_TagFieldGetNumber(cDirtysock_tag_TagFieldFind(tags, str_SSX3ID), -1);
    cDirtysock_tag_TagFieldGetString4(cDirtysock_tag_TagFieldFind(tags, str_SZ1), detail1, 0x20, str_empty_d);
    cDirtysock_tag_TagFieldGetString4(cDirtysock_tag_TagFieldFind(tags, str_SZ2), detail2, 0x20, str_empty_d);
    cDirtysock_tag_TagFieldGetString4(cDirtysock_tag_TagFieldFind(tags, str_SZ3), detail3, 0x20, str_empty_d);
    if (mode == 0) {
        char buf[0x60];
        unsigned short wide[0x60];
        unsigned short wrapped[0x60];
        float size[4];
        strcpy(buf, name);
        strcat(buf, str_sp);
        strcat(buf, tags);
        _Utf8DecodeStringToUCS2(wide, 0x60, buf);
        sVEntry<int(void*, float*)>* vt = (sVEntry<int(void*, float*)>*)VPTR_OF(cListNode, uiText);
        vt[20].fn(vthis(uiText, vt[20]), size);
        t3Vector scale = *(&uiText->mScale);
        unsigned short* rest = cFont_textSmartLimit1(cUIText_getFont(uiText), scale.x, size[0], wide, wrapped, 0x30);
        cUIText_setUnicodeString(uiText, (char*)wrapped);
        if (rest != 0) {
            cUIText_setUnicodeString(locationText, (char*)rest);
        } else {
            cUIText_setAsciiString(locationText, str_sp);
        }
        return;
    }
    switch (state) {
    case 1:
        cUIText_setUnicodeStringByID(locationText, GetHashValue32(str_kT_279PresenceOffline));
        break;
    case 0:
        cUIText_setUnicodeStringByID(locationText, GetHashValue32(str_kT_279PresenceOnline));
        break;
    case 2:
        cUIText_setUnicodeStringByID(locationText, GetHashValue32(str_kT_279PresenceLobby));
        break;
    case 4:
        cUIText_setUnicodeStringByID(locationText, GetHashValue32(str_kT_279PresenceNews));
        break;
    case 5:
        cUIText_setUnicodeStringByID(locationText, GetHashValue32(str_kT_279PresenceStats));
        break;
    case 10:
        cUIText_setUnicodeStringByID(locationText, GetHashValue32(str_kT_279PresenceMessenger));
        break;
    case 6:
        cUIText_setUnicodeStringByID(locationText, GetHashValue32(str_kT_279PresenceSelecting));
        break;
    case 3: {
        unsigned short w1[0x40];
        int str = Loc1A7390(str_kT_279PresenceRoom);
        char sp[] = " ";
        unsigned short wsp[8];
        UIAsciiToUnicode_i(wsp, sp);
        buildRoomDisplayName(detail1, w1);
        strcpy1(out, str);
        strcat1(out, wsp);
        strcat1(out, w1);
        cUIText_setUnicodeString(locationText, (char*)out);
        break;
    }
    case 8:
        sprintf1_1A7390(out, Loc1A7390(str_kT_279PresenceBeingChallenged), detail1);
        cUIText_setUnicodeString(locationText, (char*)out);
        break;
    case 7:
        sprintf1_1A7390(out, Loc1A7390(str_kT_279PresenceChallenging), detail1);
        cUIText_setUnicodeString(locationText, (char*)out);
        break;
    case 9:
        sprintf1_1A7390(out, Loc1A7390(str_kT_279PresenceRacing), detail1);
        cUIText_setUnicodeString(locationText, (char*)out);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_cFEStateReadMessagePopup);
#ifdef SKIP_ASM



/**
 * Constructs the private-message conversation popup for one sender.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with the engine and parent, stores cFEStateReadMessagePopup_vtbl,
 * builds mszSender from @p name, sets mbResetScroll 1, mHashName 0x49, mScrollIndex 0, empties mMessages and sets
 * mTextColour to white (1, 1, 1, 1).
 *
 * @param engine  the UI engine (On Tour cUIState's pEngine)
 * @param owner  the parent state, the messenger (On Tour pParentState)
 * @param name  the other player's name
 */
cFEStateReadMessagePopup::cFEStateReadMessagePopup(cUIEngine* engine, cFEStateNet* owner, const char* name)
    : cFEStateNet(engine, owner), mszSender(name)
{
    // An unused 16-byte local is needed to reproduce the 0x50-byte frame.
    int frameFiller[4];
    mbResetScroll = 1;
    mHashName = 73;
    mScrollIndex = 0;
    mMessages.mpStart = 0;
    mMessages.mpFinish = 0;
    mMessages.mpEndOfStorage = 0;
    tARGB white;
    white.A = 1.0f;
    white.R = 1.0f;
    white.G = 1.0f;
    white.B = 1.0f;
    mTextColour = white;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", _$_24cFEStateReadMessagePopup);
#ifdef SKIP_ASM
extern "C" void* func_0041610C(void* dst, void* src, int n);
// PORT: unit declares cFEStateNet__cFEStateNet with one arg; the body takes (self, flags)
extern "C" void cFEStateNet__cFEStateNet_dtor(void* self, int flags) __asm__("_$_11cFEStateNet");
void cMemMan_free(void* p);
void operator_delete(int* ptr);

static inline void Dealloc1A7848(cPrivateMessage** p, int n)
{
    if (p != 0) {
        if (n == 1) {
            operator_delete((int*)p);
        } else {
            cMemMan_free(p);
        }
    }
}

/**
 * Destroys the read-message popup: deletes every message in mMessages (through their virtual destructors, last first),
 * frees the vector's storage and destroys the sender string (mszSender); the cFEStateNet part does the rest and frees
 * it when asked.
 */
cFEStateReadMessagePopup::~cFEStateReadMessagePopup()
{
    for (;;) {
        if (mMessages.mpStart == mMessages.mpFinish) break;
        cPrivateMessage* message = mMessages.mpFinish[-1];
        mMessages.mpFinish--;
        delete message;
    }
    tFEPrivateMessageVector* messages = &mMessages;
    cPrivateMessage** first = mMessages.mpStart;
    cPrivateMessage** last = mMessages.mpFinish;
    func_0041610C(first, last, (messages->mpFinish - last) * sizeof(cPrivateMessage*));
    mMessages.mpFinish -= last - first;
    Dealloc1A7848(messages->mpStart, mMessages.mpEndOfStorage - mMessages.mpStart);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cUITextScroll_setInputMap(void* self, int a1);
extern char str_282ReadPrivateMessage[];
extern char str_AgreementSlider[];
extern char str_ChatUpArrow[];
extern char str_ChatDownArrow[];
extern char str_slideroutline2[];
extern char str_textScrollChat[];

/**
 * Creates the conversation screen "282ReadPrivateMessage" and wires its chat scroller.
 *
 * Adds and plays the screen, sets bit 0 of "AgreementSlider"'s attributes (+0x14) and links it to "ChatUpArrow",
 * "ChatDownArrow" and "slideroutline2" (+0x7C..+0x84, mode 2 at +0x88). "textScrollChat", when found, gets bit 0 of
 * +0x74 and bit 7 of +0x14, cUITextScroll_setInputMap(1), setVisible(1), setColour (1, 0, 0, 0), a copy of
 * mTextColour at +0xA8 and the slider at +0xB8.
 */
void cFEStateReadMessagePopup::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_282ReadPrivateMessage), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    cUIScrollBar* scrollBar = (cUIScrollBar*)cUIScreen_getObjectByHashName(mpScreen,
            GetHashValue32(str_AgreementSlider));
    scrollBar->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    void* upArrow = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ChatUpArrow));
    void* downArrow = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ChatDownArrow));
    void* sliderOutline = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_slideroutline2));
    *(void**)(float*)&scrollBar->mpUpArrow = upArrow;
    *(void**)(float*)&scrollBar->mpDownArrow = downArrow;
    *(void**)(float*)&scrollBar->mpHideOnEmpty = sliderOutline;
    scrollBar->meHideState = 2;
    cUITextScroll* textScroll = (cUITextScroll*)cUIScreen_getObjectByHashName(mpScreen,
            GetHashValue32(str_textScrollChat));
    if (((char*)textScroll) != 0) {
        textScroll->mAttrTextScroll.mMode = 1;
        cUITextScroll_setInputMap(textScroll, 1);
        textScroll->setVisible(1);
        textScroll->mAttr.mWrap = true;
        textScroll->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
        *(tARGB*)(int*)&textScroll->mSelectedColour = *(&mTextColour);
        textScroll->mpScrollBar = (cUIThing*)scrollBar;
    }
}
#endif

extern "C" void* cFEStateNet_onUpdate(cFEStateNet* self);

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the private-message popup: just the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateReadMessagePopup::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_publishPresence);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_setPresence(void* self, int a1, int a2, int a3, int a4, int a5);

/**
 * Publishes the player's buddy presence as "in the messenger" (cFEStateReadMessagePopup's vtable entry 32).
 *
 * Same body as cFEStateNetMessenger_publishPresence: takes the buddy manager (BuddyMan_mBuddyMan, created with BuddyMan_createInstance when missing and
 * reconnected with BuddyMan_reconnect when BuddyMan_isLoggedIn says it is not connected) and calls BuddyMan_setPresence(.., 1, 10, 0, 0,
 * 0).
 */
extern "C" void cFEStateReadMessagePopup_publishPresence()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    BuddyMan_setPresence(BuddyMan_mBuddyMan, 1, 10, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_onWidgetCreate__FPv);
#ifdef SKIP_ASM
/**
 * Widget-creation hook of the private-message popup: empty, the widgets are found in onCreateScreen instead.
 */
void cFEStateReadMessagePopup::onWidgetCreate(cUIThing*)
{
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_sendMessage(void* self, char* a1, void* a2);
extern "C" void cKeyboardPopup_setIncludeKey(void* self, int i, int v, int mode);
extern "C" void cKeyboardPopup_setIncludeQuickKeyRow(void* self, int v);
extern "C" void cFEStateReadMessagePopup_redrawConversation(cFEStateReadMessagePopup* self);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateReadMessagePopup_addOwnReply(cFEStateReadMessagePopup* self, const char* name);
extern "C" void cFEStateNet_openKeyboardWithAsciiLabel(cFEStateNet* self, void* a1, const char* a2, char* a3, int a4, int a5, int a6);
extern char str_empty_d[];

/**
 * Handles the private-message popup's widget events: back, reply with the keyboard, and sending the typed reply.
 *
 * kONPREV tells the parent state (slot 17, onPopupEvent) the popup was backed out of (kONSCREENPOPUPPREV). kONNEXT
 * opens the
 * keyboard (cFEStateNet_openKeyboardWithAsciiLabel) titled with mszSender, empty, at most 63 characters, as a regular keyboard (meType 0) with
 * key 0x4B included and mbReferEventsToParent set. kONKEYBOARDEND (the keyboard finished) adds the typed text to the
 * conversation (cFEStateReadMessagePopup_addOwnReply), makes sure BuddyMan exists and is connected, sends the text to mszSender
 * (BuddyMan_sendMessage) and refreshes the list (cFEStateReadMessagePopup_redrawConversation). kONOPTION is ignored; the rest go to the cFEStateNet handler
 * (cFEStateNet_onWidgetEvent).
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateReadMessagePopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONPREV:
        mpParentState->onPopupEvent(this, cUIState::kONSCREENPOPUPPREV);
        break;
    case cUIState::kONNEXT:
        this->openKeyboardWithAsciiLabel(0, mszSender.Str, str_empty_d, 0, 0, 0x3F);
        mpKeyboard->meType = 0;
        cKeyboardPopup_setIncludeKey(mpKeyboard, 75, 1, 2);
        cKeyboardPopup_setIncludeQuickKeyRow(mpKeyboard, 1);
        mpKeyboard->mbReferEventsToParent = 1;
        break;
    case cUIState::kONOPTION:
        break;
    case cUIState::kONKEYBOARDEND:
        this->addOwnReply(mpKeyboard->mszEditString);
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan_createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_reconnect(BuddyMan_mBuddyMan);
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_disconnect(LobbyMan_mLobbyMan);
        }
        BuddyMan_sendMessage(BuddyMan_mBuddyMan, mszSender.Str, mpKeyboard->mszEditString);
        this->redrawConversation();
        break;
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_onWidgetMenu);
#ifdef SKIP_ASM
extern "C" void cFEStateReadMessagePopup_redrawConversation(cFEStateReadMessagePopup* self);

/**
 * Handles menu events on the private-message popup: kSCROLLUPDATE (the text scroller moved) stores the index and
 * refreshes.
 *
 * The index goes to mScrollIndex and cFEStateReadMessagePopup_redrawConversation rebuilds the conversation.
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (On Tour Event)
 * @param index  the new index (On Tour index)
 * @return 0 for kSCROLLUPDATE, else 0x101
 */
int cFEStateReadMessagePopup::onWidgetMenu(cUIMenu*pMenu, unsigned int Event, unsigned int index)
{
    if (Event == cUIMenu::kSCROLLUPDATE) {
        mScrollIndex = index;
        this->redrawConversation();
        return 0;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_onNetEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateReadMessagePopup_collectSenderMessages(cFEStateReadMessagePopup* self);
extern "C" void cFEStateReadMessagePopup_redrawConversation(cFEStateReadMessagePopup* self);
/**
 * Handles online events in the read-message popup (cFEStateReadMessagePopup's vtable entry 31).
 *
 * Event 265 (new private messages) moves the sender's messages in (cFEStateReadMessagePopup_collectSenderMessages) and redraws the conversation
 * (cFEStateReadMessagePopup_redrawConversation); others go to cFEStateNet::onNetEvent.
 *
 * @param msg   event type
 * @param data  the event's data, passed on to cFEStateNet::onNetEvent
 * @return 0 for 265, else cFEStateNet::onNetEvent's result
 */
int cFEStateReadMessagePopup::onNetEvent(int msg, void* data)
{
    if (msg == 265) {
        collectSenderMessages();
        redrawConversation();
        return 0;
    }
    return cFEStateNet::onNetEvent(msg, data);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_onGainTransition);
#ifdef SKIP_ASM

extern "C" void cFEStateReadMessagePopup_collectSenderMessages(cFEStateReadMessagePopup* self);
extern "C" void cFEStateReadMessagePopup_redrawConversation(cFEStateReadMessagePopup* self);

/**
 * Prepares the private-message popup as it opens: refreshes BuddyMan, takes the sender's messages and lists them.
 *
 * Calls its slot 32 (cFEStateReadMessagePopup_publishPresence: BuddyMan get-or-create, reconnect, then BuddyMan_setPresence(1, 10)), moves BuddyMan's
 * messages from mszSender into mMessages (cFEStateReadMessagePopup_collectSenderMessages) and refreshes the list (cFEStateReadMessagePopup_redrawConversation).
 *
 * @return 1 (the transition is done)
 */
bool cFEStateReadMessagePopup::onGainTransition(int)
{
    publishPresence();
    this->collectSenderMessages();
    this->redrawConversation();
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_addMessage);
#ifdef SKIP_ASM
extern "C" void* func_0041610C(void* dst, void* src, int n);




extern "C" void tFEPrivateMessageVector_insertAux(tFEPrivateMessageVector* vec, cPrivateMessage** pos, cPrivateMessage* const* x);

static inline cPrivateMessage** Copy1A7DD8(cPrivateMessage** first, cPrivateMessage** last, cPrivateMessage** result)
{
    func_0041610C(result, first, (last - first) * sizeof(cPrivateMessage*));
    return result + (last - first);
}


/**
 * Appends a cPrivateMessage to mMessages, first deleting the oldest messages while 31 or more are kept.
 *
 * The oldest ones are deleted through their vtable entry 1 (destructor, flags 3). Grows the vector with tFEPrivateMessageVector_insertAux
 * when it is full.
 *
 * @param item  the cPrivateMessage to add
 */
void cFEStateReadMessagePopup::addMessage(void* item)
{
    cFEStateReadMessagePopup* self = this;
    cPrivateMessage* x = (cPrivateMessage*)item;
    for (;;) {
        if ((unsigned int)(self->mMessages.mpFinish - self->mMessages.mpStart) < 31) break;
        tFEPrivateMessageVector* messages = &self->mMessages;
        cPrivateMessage** pos = self->mMessages.mpStart;
        cPrivateMessage* oldest = *pos;
        if (oldest) {
            if (pos + 1 != self->mMessages.mpFinish) {
                Copy1A7DD8(pos + 1, messages->mpFinish, pos);
            }
            self->mMessages.mpFinish--;
            delete oldest;
        }
    }
    tFEPrivateMessageVector* messageVec = &self->mMessages;
    if (self->mMessages.mpFinish != self->mMessages.mpEndOfStorage) {
        cPrivateMessage** slot = messageVec->mpFinish;
        if (slot) *slot = x;
        self->mMessages.mpFinish++;
    } else {
        tFEPrivateMessageVector_insertAux(messageVec, self->mMessages.mpFinish, &x);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_addOwnReply);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateReadMessagePopup_addMessage(cFEStateReadMessagePopup* self, void* item);
extern char str_cPrivateMessage[];
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern char str_empty_d[];

/**
 * Adds the player's own reply to the conversation: a new cPrivateMessage (own persona, @p name, "").
 *
 * Allocates it (cMemMan_alloc(0x10, "cPrivateMessage")) from LobbyMan_mLobbyMan->mPersona, the text and an empty
 * string, and appends it with cFEStateReadMessagePopup_addMessage.
 *
 * @param name  the message text the player typed (the keyboard's mszEditString), not a name
 */
void cFEStateReadMessagePopup::addOwnReply(const char* name)
{
    addMessage(new (str_cPrivateMessage, 0x20000000, 0)
                   cPrivateMessage(LobbyMan_mLobbyMan->mPersona.Str, name, str_empty_d));
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_collectSenderMessages);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateReadMessagePopup_addMessage(cFEStateReadMessagePopup* self, void* item);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_createInstance();
extern "C" void BuddyMan_reconnect(void* self);
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" int BuddyMan_getNumMessages(void* self);
extern "C" void BuddyMan_removeMessageAt(void* self, int idx);
extern "C" void* BuddyMan_getMessage(void* self, int a1);
extern "C" int strcasecmp(const char* a, const char* b);
extern char str_cPrivateMessage[];
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
static inline void* GetSession_001A7F78()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Moves BuddyMan's received messages from mszSender into the conversation.
 *
 * Copies each matching message (sender compared case-insensitively) into a new cPrivateMessage appended with
 * cFEStateReadMessagePopup_addMessage, then erases those messages from BuddyMan (BuddyMan_removeMessageAt), last first.
 */
void cFEStateReadMessagePopup::collectSenderMessages()
{
    for (int i = 0; i < BuddyMan_getNumMessages(GetSession_001A7F78()); i++) {
        cPrivateMessage* item = (cPrivateMessage*)BuddyMan_getMessage(GetSession_001A7F78(), i);
        if (item != 0 && strcasecmp(item->mSender.Str, mszSender.Str) == 0) {
            addMessage(new (str_cPrivateMessage, 0x20000000, 0) cPrivateMessage(*item));
        }
    }
    for (int i = BuddyMan_getNumMessages(GetSession_001A7F78()) - 1; i >= 0; i--) {
        cPrivateMessage* item = (cPrivateMessage*)BuddyMan_getMessage(GetSession_001A7F78(), i);
        if (item != 0 && strcasecmp(item->mSender.Str, mszSender.Str) == 0) {
            BuddyMan_removeMessageAt(GetSession_001A7F78(), i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateReadMessagePopup_redrawConversation);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
struct sList1A83D8;
extern "C" void trimAndRestoreTextScroll(cUITextScroll* list, int keep, unsigned int sel, int a3, int pos, int a5, int a6, int trim);
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...); the unit declares a 3-arg view
extern "C" void sprintf1_1A81F0(void* str, int fmt, ...) __asm__("sprintf1");
extern "C" void cUIText_setUnicodeString(cUIText* text, char* str);
extern "C" void cUITextScroll_clearBuffer(void* list);
extern "C" void cUITextScroll_addAsciiString(cUITextScroll* text, char* str);
extern "C" char* strcat(char*, const char*);
extern "C" char* strcpy(char* dst, const char* src);
extern char str_TextFromX[];
extern char str_kT_POPUP242PlayerID[];
extern char str_textScrollChat[];
extern char str_empty_d[];
extern char str_colon_sp[];

struct sVEntry_001A81F0 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc1A81F0(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001A81F0* vt = (sVEntry_001A81F0*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}



static inline unsigned int Count1A81F0(cFEStateReadMessagePopup* feStateReadMessagePopup)
{
    return feStateReadMessagePopup->mMessages.mpFinish - feStateReadMessagePopup->mMessages.mpStart;
}

/**
 * Redraws the conversation: the "TextFromX" header and one "sender: text" line per message in "textScrollChat".
 *
 * The header is "kT_POPUP242PlayerID" formatted with mszSender and the first message's third string. The scroller is
 * cleared and refilled, then trimAndRestoreTextScroll restores its scroll (keep 40 lines, 8 visible) and mbResetScroll is cleared.
 */
void cFEStateReadMessagePopup::redrawConversation()
{
    char buf[0x100];
    if (mpScreen == 0) {
        return;
    }
    cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextFromX));
    if (text != 0 && Count1A81F0(this) != 0) {
        cPrivateMessage* msgEntry = mMessages.mpStart[0];
        char* who = mszSender.Str;
        sprintf1_1A81F0(buf, Loc1A81F0(str_kT_POPUP242PlayerID), who, msgEntry->mDate.Str, str_empty_d);
        cUIText_setUnicodeString(text, buf);
        text->setVisible(1);
    }
    cUITextScroll* list = (cUITextScroll*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_textScrollChat));
    if (((cUIText*)list) == 0) {
        return;
    }
    unsigned short count = list->mLineSize;
    unsigned short top = list->mSelectedIndex;
    unsigned short sel = list->mLinesOffset;
    cUITextScroll_clearBuffer(list);
    unsigned int i;
    for (i = 0; i < Count1A81F0(this); i++) {
        // through a pointer to the entry: retail adds base first (mpStart[i] puts the index first)
        cPrivateMessage** entry = &mMessages.mpStart[i];
        cPrivateMessage* msgEntry = *entry;
        strcpy(buf, msgEntry->mSender.Str);
        strcat(buf, str_colon_sp);
        strcat(buf, msgEntry->mText.Str);
        cUITextScroll_addAsciiString(list, buf);
    }
    trimAndRestoreTextScroll(list, 40, 8, count, top, sel, mbResetScroll, 0);
    mbResetScroll = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", trimAndRestoreTextScroll);
#ifdef SKIP_ASM
extern "C" void cUITextScroll_deleteLineByIndex(void* list, int a1);


/**
 * Trims a text scroller and restores its scroll position after it was refilled.
 *
 * With @p trim it deletes lines from the top until @p keep remain. It then scrolls to the end when the previous
 * position was the last line (total == pos + 1) or @p scrollToEnd is set (sel = count - @p sel, top = last line), to
 * the top when pos was 0, else back to the old pos/selIndex minus the removed lines.
 *
 * @param list  the cUITextScroll
 * @param keep  lines to keep
 * @param sel  visible line count
 * @param total  line count before the refill
 * @param pos  top line before the refill
 * @param selIndex  selected line before the refill
 * @param scrollToEnd  non-zero to jump to the end
 * @param trim  non-zero to delete surplus lines
 */
extern "C" void trimAndRestoreTextScroll(cUITextScroll* list, int keep, unsigned int sel, int total, int pos, int selIndex, int scrollToEnd, int trim)
{
    if (list == 0) return;
    int toEnd = 0;
    if (total == pos + 1 || scrollToEnd != 0) toEnd = 1;
    int n = list->mLineSize - keep;
    int atStart = pos == 0;
    int removed = 0;
    if (n > 0 && trim != 0) {
        for (removed = 0; removed < n; removed++) {
            cUITextScroll_deleteLineByIndex(list, 0);
        }
    }
    if (toEnd) {
        unsigned short lineCount = list->mLineSize;
        if (sel >= lineCount) {
            list->mLinesOffset = 0;
        } else {
            list->mLinesOffset = lineCount - sel;
        }
        list->mSelectedIndex = list->mLineSize - 1;
    } else if (atStart) {
        list->mLinesOffset = 0;
        list->mSelectedIndex = 0;
    } else {
        int newTop = pos - removed;
        if (newTop <= 0) {
            list->mSelectedIndex = 0;
            list->mLinesOffset = 0;
        } else {
            int newSel = selIndex - removed;
            if (newSel <= 0) {
                list->mLinesOffset = 0;
            } else {
                list->mLinesOffset = newSel;
            }
            list->mSelectedIndex = newTop;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_cFEStateNet);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern char str_sp[];
extern char str_StlBlock[];

/**
 * Constructs the cFEStateNet part of an online front-end state.
 *
 * Runs the cUIState constructor cUIState_cUIState1(engine, owner), zeroes mHasFocus..mBlockInput, mpKeyboard,
 * mpPopup, mpKeyboardText, mDisconnectPopupOpen..mpPopupTextBuf and mUserPopupOpen, sets mNeedsLobby to 1 and
 * mPopupResult to 2, stores the vtable cFEStateNet_vtbl, builds mszTargetUser as cBXString " ", allocates mMsgList's
 * sentinel node (cMemMan_alloc(0xC, "StlBlock")) linked to itself and sets mUserNum to 0. An unused 16-byte local keeps
 * the retail stack frame.
 *
 * @param engine  the UI engine (mpEngine)
 * @param owner   the parent state (mpParentState)
 */
cFEStateNet::cFEStateNet(cUIEngine* engine, cUIState* owner)
    : cUIState(engine, owner), mHasFocus(0), mLastPollFrame(0), mMessageHintFrame(0), mChallengeHintFrame(0),
      mBlockInput(0), mpKeyboard(0), mpPopup(0), mpKeyboardText(0), mNeedsLobby(1), mDisconnectPopupOpen(0),
      mLeavingOnline(0), mEventPending(0), mpPopupTextBuf(0), mPopupResult(2), mszTargetUser(str_sp), mUserPopupOpen(0)
{
    // An unused 16-byte local is needed to reproduce the 0x40-byte frame.
    int framePad[4];
    sEventList* msgList = &mMsgList;
    mMsgList.mpHead = (tEventListNode*)cMemMan_alloc(0xC, str_StlBlock, 0x20000000, 0);
    msgList->mpHead->_M_next = mMsgList.mpHead;
    msgList->mpHead->_M_prev = mMsgList.mpHead;
    mUserNum = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", _$_11cFEStateNet);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cUIState__cUIState(void* self, int flags) __asm__("_$_8cUIState");
void operator_delete(int*);

extern void* cFEStateNet_vtbl[];
extern "C" void f_1A85D0(cFEStateNet* self, int flags) __asm__("_$_11cFEStateNet");
/**
 * Destroys the cFEStateNet part of an online front-end state.
 *
 * Restores the vtable cFEStateNet_vtbl, deletes every queued event in mMsgList (each through its virtual destructor),
 * frees the mpPopupTextBuf text buffer, clears the list (tLobbyEventList_clear) and frees its sentinel, destroys the
 * mszTargetUser string and runs the cUIState destructor cUIState__cUIState with @p flags.
 *
 * @param flags  g++ destructor flags, passed on to cUIState__cUIState (bit 0 frees the object)
 */
extern "C" void f_1A85D0(cFEStateNet* self, int flags)
{
    VPTR_OF(cListNode, self) = (void**)cFEStateNet_vtbl;
    while (self->mMsgList.first() != self->mMsgList.mpHead) {
        online_Event* queuedEvent = self->mMsgList.front();
        self->mMsgList.pop_front();
        if (queuedEvent) {
            delete queuedEvent;
        }
    }
    if (self->mpPopupTextBuf) {
        cMemMan_free(self->mpPopupTextBuf);
        self->mpPopupTextBuf = 0;
    }
    sEventList* msgList = &self->mMsgList;
    msgList->clear();
    operator_delete((int*)msgList->mpHead);
    self->mszTargetUser.~cBXString();
    cUIState__cUIState(self, flags);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_setFEPath);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern int cFEStateNet_fePath;

/**
 * Sets the "front-end path is online" flag cFEStateNet_fePath; leaving the online path logs out of the buddy server.
 *
 * When @p on is 0 and BuddyMan_mBuddyMan exists and is connected (BuddyMan_isLoggedIn), it disconnects it (BuddyMan_disconnect,
 * after the usual create-or-reconnect guard). The preview reads this global through
 * cFEStateNet::fePathIsOnline/getFEPath (fe/festatenet.h).
 *
 * @param on  non-zero when the front end enters the online path
 */
extern "C" void cFEStateNet_setFEPath(int on)
{
    cFEStateNet_fePath = on;
    if (on == 0 && BuddyMan_mBuddyMan != 0 && BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) != 0) {
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan_createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_reconnect(BuddyMan_mBuddyMan);
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_disconnect(LobbyMan_mLobbyMan);
        }
        BuddyMan_disconnect(BuddyMan_mBuddyMan);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onCreateScreen__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: cFEStateNet's onCreateScreen (vtable entry 4), which subclasses call before creating their screen.
 */
void cFEStateNet::onCreateScreen()
{
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onUpdate);
#ifdef SKIP_ASM

extern "C" void cUIState_onUpdate(void*);
extern "C" void* cFEStateNet_handleEvent(void* self, int size, int a2);

/**
 * Per-frame update shared by the online front-end states: polls the buddy session, blinks the hint icons, updates the
 * screens and delivers pending net events.
 *
 * Calls the state's own virtuals at vtable entries 27 (cFEStateNet_pollPendingMessages: polls the session for new messages and challenges
 * at most once per 60 frames) and 28 (cFEStateNet_blinkPendingHints: blinks "IconMessageHint" / "TextMessageCount" /
 * "IconChallengeHint"), then cUIState_onUpdate, and returns handleEvent cFEStateNet_handleEvent(this, 276, 0).
 */
void cFEStateNet::onUpdate()
{
    pollPendingMessages();
    blinkPendingHints();
    cUIState_onUpdate(this);
    cFEStateNet_handleEvent(this, 276, 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onGainFocus);
#ifdef SKIP_ASM

extern "C" void cUIState_onGainFocus(void* self, cUIState* pPrevState);

/**
 * Runs when an online front-end state gets the focus: refreshes the buddy presence and enables event processing.
 *
 * Calls the state's own virtual at vtable entry 32 (cFEStateNet's cFEStateNet_publishPresence unless overridden, which sets the
 * player's buddy presence through BuddyMan_setPresence), then cUIState_onGainFocus with @p pPrevState, and sets mHasFocus to 1
 * (cFEStateNet_isProcessingEvents reports the state as processing events only while it is set).
 *
 * @param pPrevState  the state that had the focus (On Tour: cUIState* pPrevState)
 */
void cFEStateNet::onGainFocus(cUIState* pPrevState)
{
    publishPresence();
    cUIState_onGainFocus(this, pPrevState);
    mHasFocus = 1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onGainTransition__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the onGainTransition (vtable entry 7) of cFEStateNet and most online states, which plays no transition.
 *
 * @return 0
 */
bool cFEStateNet::onGainTransition(int)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_publishPresence);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_setPresence(void* self, int a1, int a2, int a3, int a4, int a5);


static inline void* GetSession_001A8830()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Publishes the player's buddy presence: online when the state's vtable entry 29 says so, else offline.
 *
 * cFEStateNet's vtable entry 32, called by cFEStateNet_onGainFocus. Calls BuddyMan_setPresence on the buddy manager
 * (BuddyMan_mBuddyMan, created with BuddyMan_createInstance when missing and reconnected with BuddyMan_reconnect when BuddyMan_isLoggedIn
 * says it is not connected) with show 1 and LOCID 0 ("Online") when entry 29 (func_001DE870, returns 1 by default) is
 * non-zero, else show 0 and LOCID 1 ("Offline").
 */
void cFEStateNet::publishPresence()
{
    if (isOnlineState() != 0) {
        BuddyMan_setPresence(GetSession_001A8830(), 1, 0, 0, 0, 0);
    } else {
        BuddyMan_setPresence(GetSession_001A8830(), 0, 1, 0, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onWidgetEvent);
#ifdef SKIP_ASM

extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateNetHelpPopup_cFEStateNetHelpPopup(void* mem, void* a1, void* owner);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cFEStateNetHelpPopup[];

/**
 * Default widget-event handling for the online front-end states: kONOPTION opens the help popup.
 *
 * When @p pWidget is set and @p msg is kONOPTION, allocates a cFEStateNetHelpPopup (cMemMan_alloc(320,
 * "cFEStateNetHelpPopup"), constructed by cFEStateNetHelpPopup_cFEStateNetHelpPopup with mpEngine and this state as
 * parent), sets its mbReferEventsToParent, lets the state fill it through its own virtual at vtable entry 25 (the
 * messenger's is cFEStateNetMessenger_fillHelpPopup) and pushes it on the engine's state stack (cUIStateStack_pushPopup on mpEngine + 0x18).
 * Other events are ignored.
 *
 * @param pWidget  the widget (On Tour: cUIThing* pWidget)
 * @param msg  the widget event
 */
void cFEStateNet::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (pWidget != 0 && msg == cUIState::kONOPTION) {
        cFEStateNetHelpPopup* helpPopup = (cFEStateNetHelpPopup*)cFEStateNetHelpPopup_cFEStateNetHelpPopup(
                cMemMan_alloc(320, str_cFEStateNetHelpPopup, 0x100, 0), mpEngine, this);
        helpPopup->mbReferEventsToParent = 1;
        fillHelpPopup(helpPopup);
        cUIStateStack_pushPopup(&mpEngine->mStateStack, helpPopup);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_validatePushState);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_showDisconnectPopup(cFEStateNet* self);

/**
 * Vets a state about to be pushed: while offline it deletes it and shows the disconnect popup instead.
 *
 * cFEStateNet's vtable entry 26, called by cFEStateNet_pushState. When mNeedsLobby is set (the state needs the lobby),
 * LobbyMan_mLobbyMan->mState is 0 (disconnected) and the new state's mHashName is not one of the offline screens
 * 49 (cFEStateNetConfig), 51 (cFEStateLogin), 77 or 78 (account creation steps 1 and 2), the new state is deleted and
 * cFEStateNet_showDisconnectPopup opens the disconnect popup.
 *
 * @param msg  the state to be pushed
 * @return @p msg, or 0 when it was deleted
 */
void* cFEStateNet::validatePushState(cUIState* msg)
{
    int kind = msg->mHashName;
    if (mNeedsLobby != 0 && kind != 49 && kind != 51 && kind != 77 && kind != 78
        && LobbyMan_mLobbyMan->mState == 0) {
        delete msg;
        showDisconnectPopup();
        return 0;
    }
    return msg;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_pushState);
#ifdef SKIP_ASM

int GetHashValue32(char* str);
extern char str_TransitionOut[];
struct cUIScreen;
unsigned short cUIScreen_getFrameByLabel(cUIScreen* self, int label);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cUIStateStack_pushCheck(void* list, void* item);

/**
 * Pushes a new front-end state from the root of this state's parent chain, after a TransitionOut.
 *
 * Recurses through mpParentState to the topmost state, which vets @p pState with validatePushState() (its vtable
 * entry 26); if the state survives, plays the root screen's "TransitionOut" frame (when it exists) and pushes the state
 * with cUIStateStack_pushCheck(&mpEngine->mStateStack, ..).
 *
 * @param pState  the new state
 * @return true when the state was pushed, false when it was refused
 */
bool cFEStateNet::pushState(cUIState* pState)
{
    cFEStateNet* parent = (cFEStateNet*)mpParentState;
    if (parent != 0) {
        return parent->pushState(pState);
    }
    void* item = validatePushState(pState);
    if (item != 0) {
        int frame = cUIScreen_getFrameByLabel(mpScreen, GetHashValue32(str_TransitionOut));
        if (frame != cUIScreen::kNoFrame) {
            cUIScreen_playFrame(mpScreen, frame, 1);
        }
        cUIStateStack_pushCheck(&mpEngine->mStateStack, item);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_queueEvent);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is probably the game's overloaded operator new(size, tag, flags, align). Calling it as
// operator new gives gcc's malloc-like (REG_NOALIAS) aliasing that the target shows. On PC use a real operator new.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern char str_StlBlock[];

// The std::list<online::Event*>::insert(pos, x) that queueEvent inlines (SGI STL's code as g++ 2.95 ships it; the
// name is ours, as in bx/bxstringctor; the node and iterator: online/eventlist.h).
static inline tEventListIter EventList_insert(tEventListIter pos, online_Event* const& x)
{
    tEventListNode* tmp = (tEventListNode*)operator new(0xC, str_StlBlock, 0x20000000, 0);
    online_Event** data = &tmp->_M_data;
    if (data != 0) {
        *data = x;
    }
    tmp->_M_next = pos.node;
    tmp->_M_prev = pos.node->_M_prev;
    ((tEventListNode*)pos.node->_M_prev)->_M_next = tmp;
    pos.node->_M_prev = tmp;
    return tmp;
}

/**
 * Queues a copy of an online event in mMsgList (the event's vtable entry 2, clone, makes the copy).
 *
 * Ignores a null event or a null copy; the copy is inserted before the list's sentinel (at the back).
 *
 * @param obj  the online::Event to copy
 */
void cFEStateNet::queueEvent(online_Event* obj)
{
    if (obj != 0) {
        online_Event* item = obj->clone();
        if (item != 0) {
            EventList_insert(mMsgList.mpHead, item);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_handleEvent);
#ifdef SKIP_ASM
void BuddyMan_clearConnectSettings(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_MenuSound(void* p, int id);
void operator_delete(int* ptr);

/**
 * Receives an event for an online state: delivers network-error events at once and queues the others until the state
 * can process them.
 *
 * Events outside 200..278 go straight to the state's message handler (vtable entry 31). The network
 * errors kNetEvent_ConnectionMsg/kNetEvent_NetError are delivered at once when the state processes events (entry 30,
 * isProcessingEvents); kNetEvent_ConnectionMsg first resets and disconnects BuddyMan (BuddyMan_clearConnectSettings, BuddyMan_disconnect).
 * When the state cannot take it yet, mEventPending is set and the next online event re-delivers it as
 * (kNetEvent_ConnectionMsg, 0) instead of being handled; these paths return 1. Other online events except 276
 * (onUpdate's poll) are cloned into mMsgList (cFEStateNet_queueEvent). Then, unless the state is not processing events or its
 * popup defers events (mpPopup's mbDeferEventsFlag), it pops each queued event, passes it to entry 31, refreshes the
 * hints (entry 27) after 236/237/239/241/265/274/275 (menu sounds 7 for 236 and 8 for 265) and deletes it.
 *
 * @param msg  event type
 * @param pParam  the online::Event (or the poll's 0)
 * @return 1 for a network-error event, otherwise 0
 */
int cFEStateNet::handleEvent(int msg, void* pParam)
{
    online_Event* data = (online_Event*)pParam;
    if ((unsigned int)(msg - 200) < 79) {
        if ((unsigned int)(msg - 277) < 2 || mEventPending != 0) {
            if (msg == kNetEvent_ConnectionMsg && BuddyMan_mBuddyMan != 0) {
                BuddyMan_clearConnectSettings(BuddyMan_mBuddyMan);
                BuddyMan_disconnect(BuddyMan_mBuddyMan);
            }
            if (isProcessingEvents() != 0) {
                if ((unsigned int)(msg - 277) < 2) {
                    onNetEvent(data->mType, data);
                } else {
                    onNetEvent(277, 0);
                }
                mEventPending = 0;
            } else {
                mEventPending = 1;
            }
            return 1;
        }
        if (msg != 276) {
            queueEvent(data);
        }
        sEventList* first = &mMsgList;
        if (first->mpHead->_M_next != mMsgList.mpHead) {
            if (isProcessingEvents() == 0) {
                return 0;
            }
            if (mAttrState & 6) {
                cScreenPopup* popup = mpPopup;
                if (((char*)popup) != 0 && (char*)&popup->info != 0 && popup->info.mbDeferEventsFlag != 0) {
                    return 0;
                }
            }
            sEventList* list = &mMsgList;
            if (list->mpHead->_M_next == mMsgList.mpHead) {
                return 0;
            }
            do {
                online_Event* item = list->front();
                list->pop_front();
                onNetEvent(item->mType, item);
                switch (item->mType) {
                case 236:
                    cSSXAudio_MenuSound(cAudioInterface_bxAudio(), 7);
                case 237:
                case 239:
                case 241:
                case 274:
                case 275:
                    pollPendingMessages();
                    break;
                case 265:
                    cSSXAudio_MenuSound(cAudioInterface_bxAudio(), 8);
                    pollPendingMessages();
                    break;
                }
                delete item;
            } while (list->mpHead->_M_next != mMsgList.mpHead);
        }
        return 0;
    }
    onNetEvent(msg, data);
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onNetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cFEStateNet_showDisconnectPopup(cFEStateNet* self);
extern "C" int LobbyMan_getRoomName(void* self);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateLobbyMenu_cFEStateLobbyMenu_v(void* mem,
        cUIEngine* a1) __asm__("cFEStateLobbyMenu_cFEStateLobbyMenu");
extern "C" void* cFEStateOnlineMainMenu_cFEStateOnlineMainMenu(cFEStateNet* mem, cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_showNetInterruptedAndLogOut(cFEStateNet* self);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_buildErrorPopup(cFEStateNet* self, void** popup, void* owner, online_ErrorEvent* data);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern char str_cFEStateLobbyMenu[];
extern const char str_cFEStateOnlineMainMenu[];

/**
 * Default handler for online events delivered to a cFEStateNet (vtable entry 31).
 *
 * kNetEvent_ConnectionMsg/kNetEvent_NetError (network errors) open the disconnect popup (cFEStateNet_showDisconnectPopup).
 * kNetEvent_RoomSelected pushes a new cFEStateLobbyMenu (2948 bytes) unless the player is in a room (LobbyMan_getRoomName);
 * 239 pushes cFEStateOnlineMainMenu. kNetEvent_Error (an error event) with code 'time' shows cFEStateNet_showNetInterruptedAndLogOut, any other
 * code the error popup built by cFEStateNet_buildErrorPopup. 221, kNetEvent_Chat, 224 and kNetEvent_RankListUpdate are passed to
 * mpParentState's handleEvent (its vtable entry 24); the `//` comment above calls that state the child. Pushes go
 * through cFEStateNet_pushState.
 *
 * @param msg  event type
 * @param data  the event
 * @return 0
 */
int cFEStateNet::onNetEvent(int msg, void* data)
{
    cFEStateNet* obj = (cFEStateNet*)this;
    switch (msg) {
    case kNetEvent_ConnectionMsg:
    case kNetEvent_NetError:
        ((cFEStateNet*)this)->showDisconnectPopup();
        break;
    case kNetEvent_RoomSelected:
        if (LobbyMan_getRoomName(LobbyMan_mLobbyMan) == 0) {
            cFEStateNet_pushState(this, cFEStateLobbyMenu_cFEStateLobbyMenu_v(cMemMan_alloc(2948, str_cFEStateLobbyMenu, 0, 0),
                    obj->mpEngine));
        }
        break;
    case 239:
        cFEStateNet_pushState(this, cFEStateOnlineMainMenu_cFEStateOnlineMainMenu((cFEStateNet*)cMemMan_alloc(1744,
                str_cFEStateOnlineMainMenu, 0, 0), obj->mpEngine));
        break;
    case kNetEvent_Error:
        if (((online_ErrorEvent*)data)->mError == kLobbyErr_time) {
            ((cFEStateNet*)this)->showNetInterruptedAndLogOut();
        } else {
            void* popup = ((cFEStateNet*)this)->createPopup();
            ((cFEStateNet*)this)->buildErrorPopup(&popup, this, (online_ErrorEvent*)data);
            ((cFEStateNet*)this)->showPopup((cScreenPopup*)popup);
        }
        break;
    case 221:
    case kNetEvent_Chat:
    case 224:
    case kNetEvent_RankListUpdate: {
        cUIState* child = obj->mpParentState;
        if (child != 0) {
            child->handleEvent(msg, data);
        }
        break;
    }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_showNetInterruptedAndLogOut);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern "C" int* lobbyman_getConnMan();
extern "C" void cConnMan_disconnect(void* p, int a1);
extern char str_kT_BTNOK[];
extern char str_kT_POPUPCMNNetInterrupted[];

static inline void* GetSession_001A8F98()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Shows the "network interrupted" popup and logs out of every online service.
 *
 * One OK button, message "kT_POPUPCMNNetInterrupted", layer 6, id 2110 (closing it opens cFEStateNetConfig,
 * cFEStateNet_onNetInterruptedPopupEvent); then disconnects BuddyMan (BuddyMan_disconnect) and the lobby (LobbyMan_disconnect, LobbyMan_mLobbyMan) and shuts
 * the online session down (cConnMan_disconnect(lobbyman_getConnMan(), 0)).
 */
void cFEStateNet::showNetInterruptedAndLogOut()
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    popup->info.meType = 1;
    popup->info.setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
    int textHash = GetHashValue32(str_kT_POPUPCMNNetInterrupted);
    popup->info.mtMessage.ui = textHash;
    popup->info.mtMessage.eType = 3;
    popup->info.miMiscData = 2110;
    popup->info.miLayerOffset = 6;
    showPopup(popup);
    BuddyMan_disconnect(GetSession_001A8F98());
    LobbyMan_disconnect(LobbyMan_mLobbyMan);
    cConnMan_disconnect(lobbyman_getConnMan(), 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_openKeyboardWithAsciiLabel);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_createKeyboard(cFEStateNet* self, void* a1, int a2, int a3, int a4);
extern "C" void cKeyboardPopup_setStatic2(void* p, const char* a);
extern "C" void cKeyboardPopup_setInputText(void* p, char* a);

/**
 * Opens the keyboard popup with an ASCII static label and an initial text.
 *
 * cFEStateNet_createKeyboard creates and pushes it; cKeyboardPopup_setStatic2 sets the static label from @p staticLabel, cKeyboardPopup_setInputText the
 * edit text.
 *
 * @param textObj  the text widget the keyboard edits (stored in mpKeyboardText), or 0
 * @param staticLabel  static label (ASCII string)
 * @param inputText  initial text
 * @param password  non-zero to mask the input
 * @param popupId  id stored in the keyboard's miMiscData
 * @param maxChars  length limit
 */
void cFEStateNet::openKeyboardWithAsciiLabel(void* textObj, const char* staticLabel, char* inputText, int password,
                                             int popupId, int maxChars)
{
    createKeyboard(textObj, password, popupId, maxChars);
    cKeyboardPopup_setStatic2(mpKeyboard, staticLabel);
    cKeyboardPopup_setInputText(mpKeyboard, inputText);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_openKeyboardWithUnicodeLabel);
#ifdef SKIP_ASM
extern "C" void cKeyboardPopup_setStatic(void* popup, int a);
extern "C" void cFEStateNet_createKeyboard(cFEStateNet* self, void* a1, int a2, int a3, int a4);
extern "C" void cKeyboardPopup_setInputText(void* p, char* a);

/**
 * Opens the keyboard popup with a unicode static label and an initial text.
 *
 * Like cFEStateNet_openKeyboardWithAsciiLabel, with cKeyboardPopup_setStatic for the label.
 *
 * @param textObj  the text widget the keyboard edits, or 0
 * @param staticText  static label (unicode string)
 * @param inputText  initial text
 * @param password  non-zero to mask the input
 * @param popupId  id stored in the keyboard's miMiscData
 * @param maxChars  length limit
 */
void cFEStateNet::openKeyboardWithUnicodeLabel(void* textObj, int staticText, char* inputText, int password,
                                               int popupId, int maxChars)
{
    createKeyboard(textObj, password, popupId, maxChars);
    cKeyboardPopup_setStatic(mpKeyboard, staticText);
    cKeyboardPopup_setInputText(mpKeyboard, inputText);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_openKeyboardWithLabelID);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_createKeyboard(cFEStateNet* self, void* a1, int a2, int a3, int a4);
extern "C" void cKeyboardPopup_setStatic1(void* p, int a);
extern "C" void cKeyboardPopup_setInputText(void* p, char* a);

/**
 * Opens the keyboard popup with a localised static label and an initial text.
 *
 * Like cFEStateNet_openKeyboardWithAsciiLabel, with cKeyboardPopup_setStatic1 (string id) for the label.
 *
 * @param textObj  the text widget the keyboard edits, or 0
 * @param staticText  static label (string id hash)
 * @param inputText  initial text
 * @param password  non-zero to mask the input
 * @param popupId  id stored in the keyboard's miMiscData
 * @param maxChars  length limit
 */
void cFEStateNet::openKeyboardWithLabelID(void* textObj, int staticText, char* inputText, int password, int popupId,
                                          int maxChars)
{
    createKeyboard(textObj, password, popupId, maxChars);
    cKeyboardPopup_setStatic1(mpKeyboard, staticText);
    cKeyboardPopup_setInputText(mpKeyboard, inputText);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_createKeyboard);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cKeyboardPopup_cKeyboardPopup(void* mem, void* engine, void* owner, int a3, unsigned char a4);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void cKeyboardPopup_setMaxCharacters(void* self, int v);
extern char str_cKeyboardPopup[];

/**
 * Creates and pushes the keyboard popup (mpKeyboard) for this state.
 *
 * Allocates a cKeyboardPopup (cMemMan_alloc(1092, "cKeyboardPopup")) with controller bits 0xF, pushes it as a popup on
 * the state stack of mpScreen's engine, stores @p popupId in its miMiscData, limits it to @p maxChars
 * (cKeyboardPopup_setMaxCharacters) and remembers @p textObj in mpKeyboardText.
 *
 * @param textObj  the text widget the keyboard edits, or 0
 * @param password  non-zero to mask the input
 * @param popupId  id reported with the keyboard's events
 * @param maxChars  length limit
 */
void cFEStateNet::createKeyboard(void* textObj, int password, int popupId, int maxChars)
{
    void* keyboard = cKeyboardPopup_cKeyboardPopup(cMemMan_alloc(1092, str_cKeyboardPopup, 0x100, 0), mpEngine, this, password, 0xF);
    mpKeyboard = (cKeyboardPopup*)keyboard;
    cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, keyboard);
    mpKeyboard->miMiscData = popupId;
    cKeyboardPopup_setMaxCharacters(mpKeyboard, maxChars);
    mpKeyboardText = (cUIText*)textObj;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onMessengerPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// cFEStateNet_handleDefaultPopupEvent really takes (self, a1, a2); the unit declares it with a 4th arg
void cFEStateNet_handleDefaultPopupEvent_3(void* self, cUIState* a1, int a2) __asm__("cFEStateNet_handleDefaultPopupEvent");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect(cFEStateOnlineCharacterSelect* self,
        cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern const char str_cFEStateOnlineCharacterSelect[];

/**
 * Handles popup id 2099 (the messenger pushed by cFEStateNet_openMessenger): kONSCREENPOPUPOPTION0 opens the online rider select.
 *
 * On kONSCREENPOPUPOPTION0 it runs the default handler cFEStateNet_handleDefaultPopupEvent and pushes a new cFEStateOnlineCharacterSelect
 * (1764 bytes) through cFEStateNet_pushState; other events only get the default handler.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onMessengerPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, cUIState::kONSCREENPOPUPOPTION0);
        cFEStateNet_pushState(this,
                cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect((cFEStateOnlineCharacterSelect*)cMemMan_alloc(1764, str_cFEStateOnlineCharacterSelect, 0x100, 0), mpEngine));
    } else {
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onNestedChallengePopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// cFEStateNet_handleDefaultPopupEvent really takes (self, a1, a2); the unit declares it with a 4th arg
void cFEStateNet_handleDefaultPopupEvent_3(void* self, cUIState* a1, int a2) __asm__("cFEStateNet_handleDefaultPopupEvent");



/**
 * Handles popup id 2100 (challenge popups opened from another popup): tells the parent when it closes without a reply.
 *
 * kONPOPUPCREATE sets mPopupResult to 2 and kONSCREENPOPUPOPTION0 sets it to 0. On kONPOPUPDESTROY it refreshes the
 * presence (vtable entry 32) and, when mPopupResult is 0, reports kONSCREENPOPUPOPTION0 to mpParentState's onPopupEvent
 * (entry 17). Every event then goes to cFEStateNet_handleDefaultPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onNestedChallengePopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case cUIState::kONPOPUPCREATE:
        mPopupResult = 2;
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, cUIState::kONPOPUPCREATE);
        break;
    case cUIState::kONSCREENPOPUPOPTION0:
        mPopupResult = 0;
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, cUIState::kONSCREENPOPUPOPTION0);
        break;
    case cUIState::kONPOPUPDESTROY: {
        publishPresence();
        if (mPopupResult == 0) {
            cUIState* obj = mpParentState;
            obj->onPopupEvent(this, cUIState::kONSCREENPOPUPOPTION0);
        }
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, cUIState::kONPOPUPDESTROY);
        break;
    }
    default:
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_handleDefaultPopupEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cUIStateStack_pop(void* self, int a1);

// PORT: the unit declares this with a 4th arg; defined under an asm label with its real type
extern "C" void cFEStateNet_handleDefaultPopupEvent_impl(void* self, int id, int event) __asm__("cFEStateNet_handleDefaultPopupEvent");
/**
 * Default popup-event handling of an online state: pops the popup on a choice and forgets mpPopup when it is gone.
 *
 * Options 0-3 (kONSCREENPOPUPOPTION0..3) and kONSCREENPOPUPPREV mark the top state of the engine's stack for removal
 * (cUIStateStack_pop(mpEngine + 0x18, 1)); kONPOPUPDESTROY clears mpPopup when it is @p popup;
 * kONSCREENPOPUPOPTION4 and kONPOPUPCREATE are ignored.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::handleDefaultPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0: case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPOPTION2: case cUIState::kONSCREENPOPUPOPTION3: case cUIState::kONSCREENPOPUPPREV:
        cUIStateStack_pop(&mpEngine->mStateStack, 1);
        break;
    case cUIState::kONPOPUPDESTROY:
        if (popup == mpPopup) {
            mpPopup = 0;
        }
        break;
    case cUIState::kONSCREENPOPUPOPTION4:
    case cUIState::kONPOPUPCREATE:
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onAccountMemPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.

// cFEStateNet_handleDefaultPopupEvent really takes (self, a1, a2); the unit declares it with a 4th arg
void cFEStateNet_handleDefaultPopupEvent_3(void* self, cUIState* a1, int a2) __asm__("cFEStateNet_handleDefaultPopupEvent");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateLogin_cFEStateLogin(cFEStateLogin* mem, cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern const char str_cFEStateLogin_MemoryCard[];

/**
 * Handles popup id 2098: when it is gone, refreshes the presence and opens the login screen.
 *
 * On kONPOPUPDESTROY calls vtable entry 32 and pushes a new cFEStateLogin (allocation tag "cFEStateLogin_MemoryCard")
 * through cFEStateNet_pushState; every event also gets cFEStateNet_handleDefaultPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onAccountMemPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONPOPUPDESTROY) {
        publishPresence();
        cFEStateNet_pushState(this, cFEStateLogin_cFEStateLogin((cFEStateLogin*)cMemMan_alloc(1748,
                str_cFEStateLogin_MemoryCard, 0, 0), mpEngine));
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, cUIState::kONPOPUPDESTROY);
    } else {
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", func_001A94D8__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the handler cFEStateOnlineCharacterSelect_onPopupEvent and cFEStateBraggingRights_onCancelChallengePopupEvent use for popup 2101 events.
 *
 * Popup 2101 is cFEStateNet_showChallengeErrorPopup's error popup; with this empty body those states never pop it through cFEStateNet_handleDefaultPopupEvent.
 */
void func_001A94D8(void* self)
{
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onKeyboardPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// cFEStateNet_handleDefaultPopupEvent really takes (self, a1, a2); the unit declares it with a 4th arg
void cFEStateNet_handleDefaultPopupEvent_3(void* self, cUIState* a1, int a2) __asm__("cFEStateNet_handleDefaultPopupEvent");

/**
 * Handles events from this state's keyboard popup: forgets mpKeyboard once it is gone.
 *
 * On kONPOPUPDESTROY it refreshes the presence (vtable entry 32) and clears mpKeyboard; every event also goes to
 * cFEStateNet_handleDefaultPopupEvent (which ignores kONPOPUPCREATE).
 *
 * @param popup  the keyboard popup
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onKeyboardPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONPOPUPCREATE:
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, cUIState::kONPOPUPCREATE);
        break;
    case cUIState::kONPOPUPDESTROY:
        {
            publishPresence();
        }
        mpKeyboard = 0;
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, cUIState::kONPOPUPDESTROY);
        break;
    default:
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onChallengeLostPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// cFEStateNet_handleDefaultPopupEvent really takes (self, a1, a2); the unit declares it with a 4th arg
void cFEStateNet_handleDefaultPopupEvent_3(void* self, cUIState* a1, int a2) __asm__("cFEStateNet_handleDefaultPopupEvent");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
struct sFEObj_001B1F88; // defined with cFEStateChatRoom_cFEStateChatRoom (its ctor)
extern "C" cFEStateChatRoom* cFEStateChatRoom_cFEStateChatRoom(cFEStateChatRoom* mem, cUIEngine* a1);
extern "C" void* cFEStateOnlineMainMenu_cFEStateOnlineMainMenu(cFEStateNet* mem, cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" int LobbyMan_getRoomName(void* self);
extern int cFEStateChallengePopup_raceSetup;
extern const char str_cFEStateChatRoom[];
extern const char str_cFEStateOnlineMainMenu[];

/**
 * Handles popup id 2103 (cFEStateNet_showChallengeLostPopup's errors): on OK or back returns to the chat room or the online main menu.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV, after cFEStateNet_handleDefaultPopupEvent, pushes a new cFEStateChatRoom when the player is
 * in a room (LobbyMan_getRoomName) and cFEStateChallengePopup_raceSetup is 0, else a new cFEStateOnlineMainMenu, through cFEStateNet_pushState.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onChallengeLostPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, event);
        void* obj;
        if (LobbyMan_getRoomName(LobbyMan_mLobbyMan) != 0 && cFEStateChallengePopup_raceSetup == 0) {
            obj = cFEStateChatRoom_cFEStateChatRoom((cFEStateChatRoom*)cMemMan_alloc(1852, str_cFEStateChatRoom, 0, 0),
                    mpEngine);
        } else {
            obj = cFEStateOnlineMainMenu_cFEStateOnlineMainMenu((cFEStateNet*)cMemMan_alloc(1744,
                    str_cFEStateOnlineMainMenu, 0, 0), mpEngine);
        }
        cFEStateNet_pushState(this, obj);
    } else {
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onWaitPlayerPopupEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_handleDefaultPopupEvent(void* self, int a1, int a2, int a3);

/**
 * Handles popup id 2102 (the "waiting for player" popup): ignores OK and back, passes other events on.
 *
 * kONSCREENPOPUPOPTION0 and kONSCREENPOPUPPREV are dropped so the player cannot dismiss it; others go to cFEStateNet_handleDefaultPopupEvent
 * (the extra @p extra rides along).
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 * @param extra  unused, passed on
 */
void cFEStateNet::onWaitPlayerPopupEvent(int popup, int event, int extra)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0:
        break;
    case cUIState::kONSCREENPOPUPPREV:
        break;
    default:
        cFEStateNet_handleDefaultPopupEvent(this, popup, event, extra);
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onDisconnectedPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// cFEStateNet_handleDefaultPopupEvent really takes (self, a1, a2); the unit declares it with a 4th arg
void cFEStateNet_handleDefaultPopupEvent_3(void* self, cUIState* a1, int a2) __asm__("cFEStateNet_handleDefaultPopupEvent");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateLogin_cFEStateLogin(cFEStateLogin* mem, cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" int cUIStateStack_popToState(void* p);
extern "C" void* cUIStateStack_getCurrentState(void* stack);
extern const char str_cFEStateLogin[];

/**
 * Handles popup id 2109 (disconnected, account errors): on OK or back closes every popup and opens the login screen.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV: cFEStateNet_handleDefaultPopupEvent, closes the stack's popups (cUIStateStack_popToState),
 * sets mBlockInput (the onInputBegin override then swallows input), sets bit 0x80 of the current state's mAttrState,
 * pushes a new cFEStateLogin (cFEStateNet_pushState) and clears mDisconnectPopupOpen. Also used by
 * cFEStateRelogin_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onDisconnectedPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, event);
        cUIStateStack_popToState(&mpEngine->mStateStack);
        mBlockInput = 1;
        cUIState* st = (cUIState*)cUIStateStack_getCurrentState(&mpEngine->mStateStack);
        st->mAttrState |= 0x80;
        cFEStateNet_pushState(this, cFEStateLogin_cFEStateLogin((cFEStateLogin*)cMemMan_alloc(1748, str_cFEStateLogin, 0, 0),
                mpEngine));
        mDisconnectPopupOpen = 0;
    } else {
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onNetInterruptedPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// cFEStateNet_handleDefaultPopupEvent really takes (self, a1, a2); the unit declares it with a 4th arg
void cFEStateNet_handleDefaultPopupEvent_3(void* self, cUIState* a1, int a2) __asm__("cFEStateNet_handleDefaultPopupEvent");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateNetConfig_cFEStateNetConfig(cFEStateNetConfig* mem, cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" int cUIStateStack_popToState(void* p);
extern "C" void* cUIStateStack_getCurrentState(void* stack);
extern const char str_cFEStateNetConfig[];

/**
 * Handles popup id 2110 (network interrupted): on OK or back closes every popup and opens the network configuration
 * screen.
 *
 * Same steps as cFEStateNet_onDisconnectedPopupEvent, but pushes a new cFEStateNetConfig (2332 bytes).
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onNetInterruptedPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, event);
        cUIStateStack_popToState(&mpEngine->mStateStack);
        mBlockInput = 1;
        cUIState* st = (cUIState*)cUIStateStack_getCurrentState(&mpEngine->mStateStack);
        st->mAttrState |= 0x80;
        cFEStateNet_pushState(this, cFEStateNetConfig_cFEStateNetConfig((cFEStateNetConfig*)cMemMan_alloc(2332,
                str_cFEStateNetConfig, 0, 0), mpEngine));
        mDisconnectPopupOpen = 0;
    } else {
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_onPopupEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cFEStateNet_onKeyboardPopupEvent(cFEStateNet* self, cUIState* a1, int a2);
extern "C" void cFEStateNet_onAccountMemPopupEvent(cFEStateNet* self, cUIState* a1, int a2);
extern "C" void cFEStateNet_onMessengerPopupEvent(cFEStateNet* self, cUIState* a1, int a2);
extern "C" void cFEStateNet_onNestedChallengePopupEvent(cFEStateNet* self, cUIState* a1, unsigned int kind);
extern "C" void cFEStateNet_onChallengeLostPopupEvent(cFEStateNet* self, cUIState* a1, int a2);
// PORT: cFEStateNet_onWaitPlayerPopupEvent takes a 4th arg; this caller leaves $a3 untouched.
void cFEStateNet_onWaitPlayerPopupEvent_3(void* self, cUIState* a1, int a2) __asm__("cFEStateNet_onWaitPlayerPopupEvent");
extern "C" void cFEStateNet_onDisconnectedPopupEvent(cFEStateNet* self, cUIState* a1, int a2);
extern "C" void cFEStateNet_onNetInterruptedPopupEvent(cFEStateNet* self, cUIState* a1, int a2);
void cFEStateNet_handleDefaultPopupEvent_3(void* self, cUIState* a1, int a2) __asm__("cFEStateNet_handleDefaultPopupEvent");

/**
 * Routes a popup event to the handler for that popup: the keyboard, or by the popup's id (miMiscData).
 *
 * mpKeyboard goes to cFEStateNet_onKeyboardPopupEvent; ids 2098 cFEStateNet_onAccountMemPopupEvent, 2099 cFEStateNet_onMessengerPopupEvent, 2100 cFEStateNet_onNestedChallengePopupEvent, 2102 cFEStateNet_onWaitPlayerPopupEvent,
 * 2103 cFEStateNet_onChallengeLostPopupEvent, 2109 cFEStateNet_onDisconnectedPopupEvent, 2110 cFEStateNet_onNetInterruptedPopupEvent; any other id to cFEStateNet_handleDefaultPopupEvent. Entry 17 of
 * _vt$11cFEStateNet; the subclasses' onPopupEvent overrides fall back to it.
 *
 * @param popup  the popup state that sent the event
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPCREATE
 *               shown, kONPOPUPDESTROY gone)
 */
void cFEStateNet::onPopupEvent(cUIState* popup, unsigned int event)
{
    if (popup == mpKeyboard) {
        this->onKeyboardPopupEvent(popup, event);
        return;
    }
    switch (popup->miMiscData) {
    case 2098:
        this->onAccountMemPopupEvent(popup, event);
        break;
    case 2099:
        this->onMessengerPopupEvent(popup, event);
        break;
    case 2100:
        this->onNestedChallengePopupEvent(popup, event);
        break;
    case 2103:
        this->onChallengeLostPopupEvent(popup, event);
        break;
    case 2102:
        cFEStateNet_onWaitPlayerPopupEvent_3(this, popup, event);
        break;
    case 2109:
        this->onDisconnectedPopupEvent(popup, event);
        break;
    case 2110:
        this->onNetInterruptedPopupEvent(popup, event);
        break;
    default:
        cFEStateNet_handleDefaultPopupEvent_3(this, popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_setTargetUser);
#ifdef SKIP_ASM
extern "C" void* cBXString_operatorE1(void* self, const char* str);

/**
 * Sets the target user name mszTargetUser (cBXString_operatorE1 on the member).
 *
 * @param str  the user name
 */
void cFEStateNet::setTargetUser(const char* str)
{
    cBXString_operatorE1(&mszTargetUser, str);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_getTargetUser__FPv);
#ifdef SKIP_ASM
/**
 * Returns the target user name: the text pointer of the mszTargetUser cBXString.
 *
 * @return the name
 */
char* cFEStateNet::getTargetUser()
{
    return mszTargetUser.Str;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_setMaskedText);
#ifdef SKIP_ASM
extern "C" int strlen(const char* s);


/**
 * Fills mszMaskedText with one '*' per character of @p str (at most 63), or " " for an empty string.
 *
 * Likely bug: for strings longer than 63 characters the terminator is written at index strlen(str), past the 0x40-byte
 * buffer.
 *
 * @param str  the password to mask
 */
void cFEStateNet::setMaskedText(const char* str)
{
    cFEStateNet* feStateNet = this;
    int len = strlen(str);
    int i;
    for (i = 0; i < len && i < 0x3F; i++) {
        feStateNet->mszMaskedText[i] = '*';
    }
    if (len == 0) {
        feStateNet->mszMaskedText[0] = ' ';
        len = 1;
    }
    feStateNet->mszMaskedText[len] = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_showDisconnectPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" int* lobbyman_getConnMan();
extern "C" int cUIStateStack_popToState(void* p);
extern char str_kT_BTNOK[];
extern char str_kT_POPUPCMNNetInterrupted[];
extern char str_kT_POPUPCMNDisconnected[];

/**
 * Shows the "disconnected" or "network interrupted" popup once, closing all other popups.
 *
 * Only while mDisconnectPopupOpen is clear; sets it, closes the stack's popups (cUIStateStack_popToState) and shows a
 * one-OK popup (mbDeferEventsFlag 1, mbReceivePrev 0, layer 6): "kT_POPUPCMNNetInterrupted" with id 2110 when the word
 * at lobbyman_getConnMan() is 0, else "kT_POPUPCMNDisconnected" with id 2109.
 */
void cFEStateNet::showDisconnectPopup()
{
    if (mDisconnectPopupOpen == 0) {
        int one = 1;
        mDisconnectPopupOpen = one;
        cUIStateStack_popToState(&mpEngine->mStateStack);
        cScreenPopup* popup = (cScreenPopup*)createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = one;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.mbDeferEventsFlag = one;
        popup->info.mbReceivePrev = 0;
        popup->info.miLayerOffset = 6;
        if (*lobbyman_getConnMan() == 0) {
            popup->info.miMiscData = 2110;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUPCMNNetInterrupted);
            popup->info.mtMessage.eType = 3;
        } else {
            popup->info.miMiscData = 2109;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUPCMNDisconnected);
            popup->info.mtMessage.eType = 3;
        }
        showPopup(popup);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_fillYesNoListBox);
#ifdef SKIP_ASM

int GetHashValue32(char* str);
extern "C" int cUIListBox_addEntryByStringID(void* box, int id, int a2);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];

/**
 * Fills a list box with Yes (1) and No (0) and selects the entry for @p value.
 *
 * Clears bit 0 (mOrientation) and sets bit 0x80 (mWrap) of the box's mAttr, adds "kT_CMNYes"/"kT_CMNNo", selects index
 * 0 for a non-zero value, 1 otherwise, and shows the box.
 *
 * @param box  the cUIListBox
 * @param value  the current setting
 */
void cFEStateNet::fillYesNoListBox(cUIListBox* box, int value)
{
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNYes), 1);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNNo), 0);
    cUIListBox_setCurrentEntryByIndex(box, value == 0);
    box->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_fillOnOffListBox);
#ifdef SKIP_ASM

int GetHashValue32(char* str);
extern "C" int cUIListBox_addEntryByStringID(void* box, int id, int a2);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_kT_CMNOn[];
extern char str_kT_CMNOff[];

/**
 * Fills a list box with On (1) and Off (0) and selects the entry for @p value.
 *
 * Same as cFEStateNet_fillYesNoListBox with "kT_CMNOn"/"kT_CMNOff".
 *
 * @param box  the cUIListBox
 * @param value  the current setting
 */
void cFEStateNet::fillOnOffListBox(cUIListBox* box, int value)
{
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNOn), 1);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNOff), 0);
    cUIListBox_setCurrentEntryByIndex(box, value == 0);
    box->setVisible(1);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_openMessenger);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateNetMessenger_cFEStateNetMessenger(cFEStateNetMessenger* mem, cUIEngine* engine, cFEStateNet* owner);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern const char str_cFEStateNetMessenger[];

/**
 * Opens the messenger (cFEStateNetMessenger) as a popup over this state, with popup id 2099.
 *
 * cMemMan_alloc(1788, "cFEStateNetMessenger") + cFEStateNetMessenger_cFEStateNetMessenger(mem, mpEngine, self), pushed
 * on mpScreen's engine stack; its events come back through cFEStateNet_onMessengerPopupEvent.
 */
void cFEStateNet::openMessenger()
{
    cFEStateNetMessenger* messenger = (cFEStateNetMessenger*)cFEStateNetMessenger_cFEStateNetMessenger((cFEStateNetMessenger*)cMemMan_alloc(1788, str_cFEStateNetMessenger, 0x100, 0), mpEngine, this);
    messenger->miMiscData = 2099;
    cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, messenger);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_showPopup);
#ifdef SKIP_ASM
extern "C" void* cUIStateStack_getTopState(void* list);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void cScreenPopup_redrawPopup(void* self);

/**
 * Shows a popup: pushes it when it is not on the stack yet, or redraws it when it is already shown.
 *
 * When the popup's mbShowing (+0x2B8) is 0 it is pushed unless it is already the top state; otherwise its mAttrState
 * mode bits (0x3F00) are set to 5 and mpPopup is redrawn (cScreenPopup_redrawPopup).
 *
 * @param popup  the cScreenPopup, normally mpPopup
 */
void cFEStateNet::showPopup(cScreenPopup* popup)
{
    void* top = cUIStateStack_getTopState(&mpScreen->mpState->mpEngine->mStateStack);
    if (popup->mbShowing == 0) {
        if (((void*)popup) != top) {
            cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, popup);
        }
    } else {
        popup->mAttrState = (popup->mAttrState & ~0x3F00) | 0x500;
        cScreenPopup_redrawPopup(mpPopup);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_createPopup);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cScreenPopup_cScreenPopup(void* mem, void* engine, void* owner);
extern "C" void cPopupInfo_clear(cPopupInfo* self);
extern const char str_createPopup[];

/**
 * Returns this state's popup (mpPopup) ready to be filled: creates it the first time, else clears its info.
 *
 * A new one is cMemMan_alloc(864, "createPopup") + cScreenPopup_cScreenPopup(mem, mpEngine, self); an existing one gets
 * cPopupInfo_clear. Either way info.mbCenterText (+0x178) is set to 0.
 *
 * @return mpPopup
 */
void* cFEStateNet::createPopup()
{
    cScreenPopup* popup;
    cScreenPopup* cur = mpPopup;
    if (cur == 0) {
        popup = (cScreenPopup*)cScreenPopup_cScreenPopup(cMemMan_alloc(864, str_createPopup, 0x100, 0), mpEngine, this);
        mpPopup = popup;
        popup->info.mbCenterText = 0;
    } else {
        cur->info.clear();
        mpPopup->info.mbCenterText = 0;
    }
    return mpPopup;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_buildErrorPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cBXString;
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" int USTR_length(void* s);
extern "C" int strlen(const char* s);
void cMemMan_free(void* p);
// PORT: operator_new__FUi really takes (size, tag, flags, d)
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
// PORT: sprintf2 is a printf-style formatter; the unit declares it with four args
extern "C" void sprintf2_1A9CC0(void* dst, const char* fmt, void* a, const char* b, const char* c) __asm__("sprintf2");
int cBXString_find(cBXString* self, char ch, int len);
extern "C" void cCommSystem_netConnDisconnect(void* self);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int* lobbyman_getConnMan();
extern "C" void cConnMan_disconnect(void* p, int a1);
extern char str_kT_BTNOK[];
extern char str_kT_POPUPCMNNetInterrupted[];
extern char str_kT_POPUPTITLEInvalidAccount[];
extern char str_kT_POPUPCMNUserInvalid[];
extern char str_kT_POPUPCMNPasswordInvalid[];
extern char str_kT_POPUPCMNDatabaseError[];
extern char str_kT_POPUPCMNMissingParameter[];
extern char str_kT_POPUPCMNInvalidParameters[];
extern char str_kT_POPUPCMNDuplicate[];
extern char str_kT_POPUPCMNMaxPersona[];
extern char str_kT_POPUPCMNDefaultPersona[];
extern char str_kT_POPUPCMNMasterAuth[];
extern char str_kT_POPUPCMNPersonaAuth[];
extern char str_kT_POPUPCMNUnknownRoom[];
extern char str_kT_POPUPCMNUnknownRankingList[];
extern char str_kT_POPUPCMNUnknownUser[];
extern char str_kT_POPUPCMNUnknownGame[];
extern char str_kT_POPUPCMNUnknownMachine[];
extern char str_kT_POPUPCMNInvalidRange[];
extern char str_kT_POPUPCMNInvalidStartPoint[];
extern char str_kT_POPUPCMNUserDetention[];
extern char str_kT_POPUPCMNKicked[];
extern char str_kT_POPUPCMNHostNotExist[];
extern char str_kT_POPUPCMNUserInGame[];
extern char str_kT_POPUPCMNSelf[];
extern char str_kT_POPUPCMNRejectPrivate[];
extern char str_kT_POPUPCMNNoRoom[];
extern char str_kT_POPUPCMNNoGame[];
extern char str_kT_POPUPCMNInRoom[];
extern char str_kT_POPUPCMNPrivileges[];
extern char str_kT_POPUPCMNNewsStartIndex[];
extern char str_kT_POPUPCMNPersonaSet[];
extern char str_kT_POPUPCMNNotOwner[];
extern char str_kT_POPUPCMNAlreadyLoggedIn[];
extern char str_kT_POPUPCMNProfanity[];
extern char str_pct_s_pct_S_pct_S[];
extern char str_kT_POPUPCMNLocked[];
extern char str_EC_LOCKED[];
extern char str_kT_POPUPCMNReserved[];
extern char str_kT_POPUPCMNTOSA[];
extern char str_kT_POPUPCMNSameHost[];
extern char str_kT_POPUPCMNIgnore[];
extern char str_kT_POPUPCMNAlreadyChallenge[];
extern char str_kT_POPUPCMNNoGameParams[];
extern char str_kT_POPUPCMNNoSpace[];
extern char str_kT_POPUPCMNDisabled[];
extern char str_kT_POPUPCMNWolf[];
extern char str_kT_POPUPCMNKickHost[];
extern char str_kT_POPUPCMNNotRanked[];
extern char str_kT_POPUPCMNBogus[];
extern char str_kT_POPUPCMNGameQuit[];
extern char str_kT_POPUPCMNGameFinishedEarly[];
extern char str_kT_POPUPCMNTimeout[];
extern char str_kT_POPUPCMNOverflow[];
extern char str_kT_POPUPCMNBadCommandLine[];
extern char str_kT_POPUPCMNUserOnline[];
extern char str_kT_POPUPCMNUserUnranked[];
extern char str_kT_POPUPCMNUserNotKicked[];
extern char str_kT_POPUPCMNBlackListed[];
extern char str_kT_POPUPCMNInvalidEmail[];
extern char str_kT_POPUP211InvalidParentalEmail[];
extern char str_kT_POPUPCMNInvalidBirthdate[];
extern char str_kT_POPUPCMNInvalidGender[];
extern char str_kT_POPUPCMNInvalidSpam[];
extern char str_kT_POPUPCMNRoomAuth[];
extern char str_kT_POPUPCMNNoEmail[];
extern char str_kT_POPUPCMNTooMany[];
extern char str_kT_POPUPCMNClientNotConnected[];
extern char str_kT_POPUPCMNInvalidGame[];
extern char str_kT_POPUPCMNInvalidIPAddress[];
extern char str_kT_POPUPCMNNotPlayer[];
extern char str_kT_POPUPCMNCheating[];
extern char str_kT_POPUPCMNTooYoung[];
extern char str_kT_POPUPCMNNoServer[];
extern char str_kT_POPUP210AccountNameLength[];
extern char str_kT_POPUP210EmailLength[];
extern char str_kT_POPUPCMNInvalidTournamentLength[];
extern char str_kT_POPUPCMNNotJoined[];
extern char str_kT_POPUPCMNAlreadyJoined[];
extern char str_kT_POPUPCMNNotFound[];
extern char str_kT_POPUPCMNAlreadyExists[];
extern char str_kT_POPUPCMNInvalidTeam[];
extern char str_kT_POPUPCMNMaxTourn[];
extern char str_kT_POPUPCMNTournStarted[];
extern char str_kT_POPUPCMNInvalidNewPass[];
extern char str_kT_POPUPCMNCheatDevice[];
extern char str_kT_POPUP200Maintenance2[];
extern char str_kT_POPUPCMNUnknownServerError[];


// Popup message line: type 3 = string id.
static inline void SetMsg_1A9CC0(char* vvmsg, char* id)
{
    cPopupInfo* vmsg = (cPopupInfo*)vvmsg;
    cPopupInfo* msg = (cPopupInfo*)vmsg;
    msg->mtMessage.ui = GetHashValue32(id);
    msg->mtMessage.eType = 3;
}

static inline void SetText_1A9CC0(char* vvpopup, char* id)
{
    cScreenPopup* vpopup = (cScreenPopup*)vvpopup;
    cScreenPopup* popup = (cScreenPopup*)vpopup;
    popup->info.mtMessage.ui = GetHashValue32(id);
    popup->info.mtMessage.eType = 3;
}

static inline void* GetSession_1A9CC0()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Fills mpPopup with the message for an online error event (its four-character code @p data->mError).
 *
 * One OK button, id 258, and a message chosen from about 100 codes ('imst' invalid account, 'pass', 'dupl', 'kick',
 * 'full', 'cdev' cheat device, ...; unknown codes "kT_POPUPCMNUnknownServerError"). 'lock' builds "kT_POPUPCMNLocked"
 * with the event's two strings (online_AcctLockedEvent mIntro, mDate) into a new mpPopupTextBuf buffer (tag
 * "EC_LOCKED"); 'down' shows the server's text (newlines turned into spaces, double ones into "\r\r") titled
 * "kT_POPUP200Maintenance2". 'maut' only changes the id to 2109. Unknown codes and 'dnsf' also reset cCommSystem
 * (cCommSystem_netConnDisconnect) and get id 2110, 'cdev' id 2109; for these three cases it then disconnects BuddyMan
 * (BuddyMan_disconnect) and the lobby (LobbyMan_disconnect, LobbyMan_mLobbyMan) and shuts the online session down
 * (cConnMan_disconnect(lobbyman_getConnMan(), 0)). Quirk: 'ipas' (invalid password) and 'inam' both show
 * "kT_POPUP210AccountNameLength".
 *
 * @param popup  receives mpPopup
 * @param owner  unused
 * @param data  the error event (type 258)
 */
void cFEStateNet::buildErrorPopup(void** popup, void* owner, online_ErrorEvent* data)
{
    int resetNetwork = 0;
    int flag = 0;
    cScreenPopup* newPopup = (cScreenPopup*)createPopup();
    *popup = ((char*)newPopup);
    cPopupInfo* sub = &newPopup->info;
    newPopup->info.meType = 1;
    sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
    newPopup->info.miMiscData = 258;
    switch (data->mError) {
    case kLobbyErr_imst: // 'imst'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPTITLEInvalidAccount);
        break;
    case kLobbyErr_iper: // 'iper'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNUserInvalid);
        break;
    case kLobbyErr_pass: // 'pass'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNPasswordInvalid);
        break;
    case kLobbyErr_dber: // 'dber'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNDatabaseError);
        break;
    case kLobbyErr_miss: // 'miss'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNMissingParameter);
        break;
    case kLobbyErr_invp: // 'invp'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNInvalidParameters);
        break;
    case kLobbyErr_dupl: // 'dupl'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNDuplicate);
        break;
    case kLobbyErr_maxp: // 'maxp'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNMaxPersona);
        break;
    case kLobbyErr_defp: // 'defp'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNDefaultPersona);
        break;
    case kLobbyErr_maut: // 'maut'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNMasterAuth);
        newPopup->info.miMiscData = 2109;
        break;
    case kLobbyErr_paut: // 'paut'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNPersonaAuth);
        break;
    case kLobbyErr_urom: // 'urom'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNUnknownRoom);
        break;
    case kLobbyErr_ulst: // 'ulst'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNUnknownRankingList);
        break;
    case kLobbyErr_uusr: // 'uusr'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNUnknownUser);
        break;
    case kLobbyErr_ugam: // 'ugam'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNUnknownGame);
        break;
    case kLobbyErr_umac: // 'umac'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNUnknownMachine);
        break;
    case kLobbyErr_rang: // 'rang'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNInvalidRange);
        break;
    case kLobbyErr_strt: // 'strt'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNInvalidStartPoint);
        break;
    case kLobbyErr_dete: // 'dete'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNUserDetention);
        break;
    case kLobbyErr_kick: // 'kick'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNKicked);
        break;
    case kLobbyErr_host: // 'host'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNHostNotExist);
        break;
    case kLobbyErr_ingm: // 'ingm'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNUserInGame);
        break;
    case kLobbyErr_self: // 'this'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNSelf);
        break;
    case kLobbyErr_npri: // 'npri'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNRejectPrivate);
        break;
    case kLobbyErr_nrom: // 'nrom'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNNoRoom);
        break;
    case kLobbyErr_ngam: // 'ngam'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNNoGame);
        break;
    case kLobbyErr_room: // 'room'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNInRoom);
        break;
    case kLobbyErr_auth: // 'auth'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNPrivileges);
        break;
    case kLobbyErr_new0: // 'new0'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNNewsStartIndex);
        break;
    case kLobbyErr_pset: // 'pset'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNPersonaSet);
        break;
    case kLobbyErr_nown: // 'nown'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNNotOwner);
        break;
    case kLobbyErr_logn: // 'logn'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNAlreadyLoggedIn);
        break;
    case kLobbyErr_filt: // 'filt'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNProfanity);
        break;
    case kLobbyErr_lock: // 'lock'
        {
            const char* fmt = str_pct_s_pct_S_pct_S;
            const char* intro = ((online_AcctLockedEvent*)data)->mIntro.Str;
            cFELocale* obj = SSXApp->FELocale;
            const char* date = ((online_AcctLockedEvent*)data)->mDate.Str;
            sVEntry<void*(void*, int)>* vt = (sVEntry<void*(void*, int)>*)VPTR_OF(cUILocaleInterface, obj);
            void* text = vt[4].fn(vthis(obj, vt[4]), GetHashValue32(str_kT_POPUPCMNLocked));
            int len = USTR_length(text) + strlen(intro) + strlen(date) + 7;
            if (mpPopupTextBuf != 0) {
                cMemMan_free(mpPopupTextBuf);
                mpPopupTextBuf = 0;
            }
            void* buf = operator_new_tag(len * 2, str_EC_LOCKED, 0, 0);
            mpPopupTextBuf = buf;
            sprintf2_1A9CC0(buf, fmt, text, intro, date);
            sub->mtMessage.pustr = (const unsigned short*)mpPopupTextBuf;
            sub->mtMessage.eType = 1;
        }
        break;
    case kLobbyErr_rsrv: // 'rsrv'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNReserved);
        break;
    case kLobbyErr_tosa: // 'tosa'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNTOSA);
        break;
    case kLobbyErr_same: // 'same'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNSameHost);
        break;
    case kLobbyErr_igno: // 'igno'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNIgnore);
        break;
    case kLobbyErr_chal: // 'chal'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNAlreadyChallenge);
        break;
    case kLobbyErr_gpar: // 'gpar'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNNoGameParams);
        break;
    case kLobbyErr_full: // 'full'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNNoSpace);
        break;
    case kLobbyErr_disa: // 'disa'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNDisabled);
        break;
    case kLobbyErr_wolf: // 'wolf'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNWolf);
        break;
    case kLobbyErr_kikh: // 'kikh'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNKickHost);
        break;
    case kLobbyErr_rank: // 'rank'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNNotRanked);
        break;
    case kLobbyErr_bogu: // 'bogu'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNBogus);
        break;
    case kLobbyErr_quit: // 'quit'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNGameQuit);
        break;
    case kLobbyErr_soon: // 'soon'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNGameFinishedEarly);
        break;
    case kLobbyErr_time: // 'time'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNTimeout);
        break;
    case kLobbyErr_over: // 'over'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNOverflow);
        break;
    case kLobbyErr_badc: // 'badc'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNBadCommandLine);
        break;
    case kLobbyErr_onln: // 'onln'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNUserOnline);
        break;
    case kLobbyErr_aunr: // 'aunr'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNUserUnranked);
        break;
    case kLobbyErr_nkik: // 'nkik'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNUserNotKicked);
        break;
    case kLobbyErr_blak: // 'blak'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNBlackListed);
        break;
    case kLobbyErr_mail: // 'mail'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNInvalidEmail);
        break;
    case kLobbyErr_pmal: // 'pmal'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUP211InvalidParentalEmail);
        break;
    case kLobbyErr_born: // 'born'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNInvalidBirthdate);
        break;
    case kLobbyErr_gend: // 'gend'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNInvalidGender);
        break;
    case kLobbyErr_spam: // 'spam'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNInvalidSpam);
        break;
    case kLobbyErr_raut: // 'raut'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNRoomAuth);
        break;
    case kLobbyErr_neml: // 'neml'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNNoEmail);
        break;
    case kLobbyErr_many: // 'many'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNTooMany);
        break;
    case kLobbyErr_econ: // 'econ'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNClientNotConnected);
        break;
    case kLobbyErr_igam: // 'igam'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNInvalidGame);
        break;
    case kLobbyErr_iadr: // 'iadr'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNInvalidIPAddress);
        break;
    case kLobbyErr_npla: // 'npla'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNNotPlayer);
        break;
    case kLobbyErr_chet: // 'chet'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNCheating);
        break;
    case kLobbyErr_tooy: // 'tooy'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNTooYoung);
        break;
    case kLobbyErr_nsrv: // 'nsrv'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNNoServer);
        break;
    case kLobbyErr_ipas: // 'ipas'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUP210AccountNameLength);
        break;
    case kLobbyErr_inam: // 'inam'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUP210AccountNameLength);
        break;
    case kLobbyErr_elen: // 'elen'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUP210EmailLength);
        break;
    case kLobbyErr_itrn: // 'itrn'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNInvalidTournamentLength);
        break;
    case kLobbyErr_join: // 'join'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNNotJoined);
        break;
    case kLobbyErr_ajoi: // 'ajoi'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNAlreadyJoined);
        break;
    case kLobbyErr_nspc: // 'nspc'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNNoSpace);
        break;
    case kLobbyErr_nfnd: // 'nfnd'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNNotFound);
        break;
    case kLobbyErr_xist: // 'xist'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNAlreadyExists);
        break;
    case kLobbyErr_team: // 'team'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNInvalidTeam);
        break;
    case kLobbyErr_maxt: // 'maxt'
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNMaxTourn);
        break;
    case kLobbyErr_tsta: // 'tsta'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNTournStarted);
        break;
    case kLobbyErr_inps: // 'inps'
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNInvalidNewPass);
        break;
    case kLobbyErr_cdev: // 'cdev'
        flag = 1;
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNCheatDevice);
        break;
    case kLobbyErr_down: // 'down'
        {
            cBXString str(*(cBXString*)((char*)data + 0xC));
            int pos;
            while ((pos = str.find('\n', 0)) != -1) {
                int next = pos + 1;
                if (str.Str[next] == '\n') {
                    str.setAt(pos, '\r');
                    str.setAt(next, '\r');
                } else {
                    str.setAt(pos, ' ');
                }
            }
            sub->mtMessage.pustr = (const unsigned short*)str.Str;
            sub->mtMessage.eType = 2;
            sub->mtTitle.ui = GetHashValue32(str_kT_POPUP200Maintenance2);
            sub->mtTitle.eType = 3;
        }
        break;
    case kLobbyErr_dnsf: // 'dnsf'
        resetNetwork = 1;
        SetText_1A9CC0(((char*)newPopup), str_kT_POPUPCMNNetInterrupted);
        break;
    default:
        resetNetwork = 1;
        SetMsg_1A9CC0(((char*)sub), str_kT_POPUPCMNUnknownServerError);
        break;
    }
    if (!resetNetwork) {
        if (!flag) {
            return;
        }
        sub->miMiscData = 2109;
    } else {
        cCommSystem_netConnDisconnect(cCommSystem_mCommSystem);
        sub->miMiscData = 2110;
    }
    BuddyMan_disconnect(GetSession_1A9CC0());
    LobbyMan_disconnect(LobbyMan_mLobbyMan);
    cConnMan_disconnect(lobbyman_getConnMan(), 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_blinkPendingHints);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern char str_IconChallengeHint[];
extern char str_TextMessageCount[];
extern char str_IconMessageHint[];

/**
 * Blinks the challenge and message hint widgets while something is pending (cFEStateNet's vtable entry 28).
 *
 * "IconChallengeHint" is visible while (frame - mChallengeHintFrame) % 60 > 30, "IconMessageHint" and
 * "TextMessageCount" likewise with mMessageHintFrame; a zero frame hides them. The frame counter is cAppMan_TheAppMan +
 * 0x18.
 */
void cFEStateNet::blinkPendingHints()
{
    unsigned int now = (unsigned int)cAppMan_TheAppMan->TimerTick;
    cUIThing* hintIcon = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen,
            GetHashValue32(str_IconChallengeHint));
    if (hintIcon != 0) {
        if (mChallengeHintFrame != 0) {
            hintIcon->setVisible((now - mChallengeHintFrame) % 60 > 30);
        } else {
            hintIcon->setVisible(0);
        }
    }
    cUIThing* countText = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen,
            GetHashValue32(str_TextMessageCount));
    hintIcon = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_IconMessageHint));
    if (hintIcon != 0) {
        if (mMessageHintFrame != 0) {
            hintIcon->setVisible((now - mMessageHintFrame) % 60 > 30);
            if (countText != 0) {
                countText->setVisible((now - mMessageHintFrame) % 60 > 30);
            }
        } else {
            hintIcon->setVisible(0);
            if (countText != 0) {
                countText->setVisible(0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_pollPendingMessages);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_getNumMessages(void* self);
extern char str_TextMessageCount[];
extern char str_pct_d_b[];
extern char str_sp[];


static inline int Count1AAB68(BuddyMan* s) { return s->mChallengers._M_finish - s->mChallengers._M_start; }

static inline void* GetSession_001AAB68()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}


/**
 * Polls BuddyMan for messages and challenges at most once a second (cFEStateNet's vtable entry 27).
 *
 * Only with a screen and when vtable entry 29 is non-zero. When 1..59 frames have passed since mLastPollFrame it
 * returns; otherwise it stores the frame, starts or stops mMessageHintFrame from the message count (BuddyMan_getNumMessages) and
 * mChallengeHintFrame from the challenger list, and shows the count in "TextMessageCount" (" " and hidden when there
 * are none).
 */
void cFEStateNet::pollPendingMessages()
{
    char buf[16];
    if (mpScreen == 0) {
        return;
    }
    if (isOnlineState() == 0) {
        return;
    }
    unsigned int now = (unsigned int)cAppMan_TheAppMan->TimerTick;
    unsigned int elapsed = now - mLastPollFrame;
    if (elapsed > 0 && elapsed < 60) {
        return;
    }
    mLastPollFrame = now;
    int n = BuddyMan_getNumMessages(GetSession_001AAB68());
    if (mMessageHintFrame != 0) {
        if (n <= 0) {
            mMessageHintFrame = 0;
        }
    } else {
        if (n > 0) {
            mMessageHintFrame = now;
        }
    }
    int has = Count1AAB68((BuddyMan*)GetSession_001AAB68()) != 0;
    if (mChallengeHintFrame != 0) {
        if (!has) {
            mChallengeHintFrame = 0;
        }
    } else {
        if (has) {
            mChallengeHintFrame = now;
        }
    }
    cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextMessageCount));
    if (text == 0) {
        return;
    }
    if (n > 0) {
        text->setVisible(1);
        sprintf(buf, str_pct_d_b, n);
        cUIText_setAsciiString(text, buf);
    } else {
        text->setVisible(0);
        cUIText_setAsciiString(text, str_sp);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", showQualityMeter);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_qualitypct_dpct_c[];

/**
 * Shows a connection-quality meter: 1 to 5 coloured bars "quality<slot+1><a..e>" chosen from a ping time.
 *
 * Up to 200 ms (and outside the ranges below): 5 green bars; 200-300: 4 green; 300-400: 3 yellow; 400-500: 2 yellow;
 * over 500: 1 red. The ranges are exclusive, so exactly 300, 400 or 500 shows 5 green bars. Likely bug: a missing
 * widget leaves its slot of the local pointer array uninitialised, which is then used.
 *
 * @param screen  the cUIScreen holding the bars
 * @param slot  meter number (0-based)
 * @param ping  ping time in ms
 */
extern "C" void showQualityMeter(void* screen, int slot, int ping)
{
    if (screen == 0) {
        return;
    }
    tARGB col(1.0f, 0.2199999988079071f, 0.5400000214576721f, 0.10000000149011612f);
    int bars = 5;
    char name[32];
    cUIText* objs[5];
    unsigned char i;
    for (i = 0; i < 5; i++) {
        sprintf(name, str_qualitypct_dpct_c, slot + 1, i + 'a');
        cUIText* barObj = cUIScreen_getObjectByHashName(screen, GetHashValue32(name));
        if (barObj != 0) {
            objs[i] = barObj;
        }
    }
    if (ping > 200 && ping < 300) {
        col = tARGB(1.0f, 0.2199999988079071f, 0.5400000214576721f, 0.10000000149011612f);
        bars = 4;
    } else if (ping > 300 && ping < 400) {
        col = tARGB(1.0f, 0.949999988079071f, 0.8199999928474426f, 0.20000000298023224f);
        bars = 3;
    } else if (ping > 400 && ping < 500) {
        col = tARGB(1.0f, 0.949999988079071f, 0.8199999928474426f, 0.20000000298023224f);
        bars = 2;
    } else if (ping > 500) {
        col = tARGB(1.0f, 0.800000011920929f, 0.1599999964237213f, 0.019999999552965164f);
        bars = 1;
    }
    int j;
    for (j = 0; j < 5; j++) {
        cUIText* barObj = objs[j];
        if (j < bars) {
            barObj->setVisible(1);
            barObj->setColour(col);
        } else {
            barObj->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_getNetErrorText);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_kT_POPUP200DifferentPS2[];
extern char str_kT_POPUP200Locate[];
extern char str_kT_POPUP200NetConfig[];
extern char str_kT_POPUP200HardwareInit[];
extern char str_kT_POPUP200Dialtone[];
extern char str_kT_POPUP200Busy[];
extern char str_kT_POPUP200Connect[];
extern char str_kT_POPUP200ISPFail[];
extern char str_kT_POPUP200PPP[];

/**
 * Returns the localised text for a network-connection error code (a '-xxx' code at @p msg +0x8).
 *
 * '-dif' DifferentPS2, '-dev' Locate, '-cfg' NetConfig, '-ini' HardwareInit, '-ton' Dialtone, '-bsy' Busy, '-con'
 * Connect, '-ath' PPP, and '-???', '-dns', 'time' ISPFail (kT_POPUP200*), looked up through SSXApp->FELocale's vtable
 * entry 4.
 *
 * @param msg  the error event
 * @return the unicode text, or 0 for an unknown code
 */
unsigned short* cFEStateNet::getNetErrorText(online_NetErrorEvent* msg)
{
    int textId;
    switch ((unsigned int)msg->mError) {
    case kNetErr_dif:
        textId = GetHashValue32(str_kT_POPUP200DifferentPS2);
        break;
    case kNetErr_dev:
        textId = GetHashValue32(str_kT_POPUP200Locate);
        break;
    case kNetErr_cfg:
        textId = GetHashValue32(str_kT_POPUP200NetConfig);
        break;
    case kNetErr_ini:
        textId = GetHashValue32(str_kT_POPUP200HardwareInit);
        break;
    case kNetErr_ton:
        textId = GetHashValue32(str_kT_POPUP200Dialtone);
        break;
    case kNetErr_bsy:
        textId = GetHashValue32(str_kT_POPUP200Busy);
        break;
    case kNetErr_con:
        textId = GetHashValue32(str_kT_POPUP200Connect);
        break;
    case kNetErr_unknown:
        textId = GetHashValue32(str_kT_POPUP200ISPFail);
        break;
    case kNetErr_ath:
        textId = GetHashValue32(str_kT_POPUP200PPP);
        break;
    case kNetErr_dns:
        textId = GetHashValue32(str_kT_POPUP200ISPFail);
        break;
    case kLobbyErr_time:
        textId = GetHashValue32(str_kT_POPUP200ISPFail);
        break;
    default:
        return 0;
    }
    return SSXApp->FELocale->getStringByHash(textId);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_showWaitPlayerPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern char str_kT_OVRCMNWaitPlayer[];

/**
 * Shows the button-less "kT_OVRCMNWaitPlayer" popup (id 2102, layer 6, no back).
 *
 * Its events go to cFEStateNet_onWaitPlayerPopupEvent, which ignores OK and back.
 */
void cFEStateNet::showWaitPlayerPopup()
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    popup->info.meType = 0;
    popup->info.mbDeferEventsFlag = 0;
    popup->info.miMiscData = 2102;
    popup->info.miLayerOffset = 6;
    popup->info.mtMessage.ui = GetHashValue32(str_kT_OVRCMNWaitPlayer);
    popup->info.mtMessage.eType = 3;
    popup->info.mbReceivePrev = 0;
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_showChallengeErrorPopup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern char str_kT_POPUPCMNBadVersion[];
extern char str_kT_POPUPCMNConnectionLost[];
extern char str_kT_POPUPCMNNotEstablish[];
extern char str_kT_POPUPCMNIgnore[];
extern char str_kT_POPUP241DeclineChallenge[];
extern char str_kT_POPUPCMNExitedChallenge[];
/**
 * Shows a one-OK popup (id 2101) for a challenge or connection error event.
 *
 * 242 BadVersion; 241, 268, 275 ConnectionLost; 274 NotEstablish; 240 Ignore; 237 kT_POPUP241DeclineChallenge; 238
 * ExitedChallenge. Other codes leave the message empty.
 *
 * @param err  the event type
 */
void cFEStateNet::showChallengeErrorPopup(int err)
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    cPopupInfo* sub = &popup->info;
    popup->info.meType = 1;
    sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
    popup->info.miMiscData = 2101;
    popup->info.miLayerOffset = 6;
    popup->info.mbDeferEventsFlag = 0;
    switch (err) {
    case 242:
        sub->mtMessage.ui = GetHashValue32(str_kT_POPUPCMNBadVersion);
        sub->mtMessage.eType = 3;
        break;
    case 241: case 268: case 275:
        sub->mtMessage.ui = GetHashValue32(str_kT_POPUPCMNConnectionLost);
        sub->mtMessage.eType = 3;
        break;
    case 274:
        sub->mtMessage.ui = GetHashValue32(str_kT_POPUPCMNNotEstablish);
        sub->mtMessage.eType = 3;
        break;
    case 0xF0:
        sub->mtMessage.ui = GetHashValue32(str_kT_POPUPCMNIgnore);
        sub->mtMessage.eType = 3;
        break;
    case 237:
        sub->mtMessage.ui = GetHashValue32(str_kT_POPUP241DeclineChallenge);
        sub->mtMessage.eType = 3;
        break;
    case 238:
        sub->mtMessage.ui = GetHashValue32(str_kT_POPUPCMNExitedChallenge);
        sub->mtMessage.eType = 3;
        break;
    }
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_showChallengeLostPopup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int GetHashValue32(char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern char str_kT_BTNOK[];
extern char str_kT_POPUPCMNConnectionLost[];
extern char str_kT_POPUPCMNNotEstablish[];
extern char str_kT_POPUPCMNExitedChallenge[];
/**
 * Shows a one-OK popup (id 2103) for a lost challenge connection; closing it leaves for the room or main menu.
 *
 * 241, 250, 268, 275 ConnectionLost; 274 NotEstablish; 238, 248 ExitedChallenge; other codes leave the message empty.
 * Its events go to cFEStateNet_onChallengeLostPopupEvent.
 *
 * @param err  the event type
 */
void cFEStateNet::showChallengeLostPopup(int err)
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    cPopupInfo* sub = &popup->info;
    popup->info.meType = 1;
    sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
    popup->info.miMiscData = 2103;
    popup->info.miLayerOffset = 6;
    popup->info.mbDeferEventsFlag = 0;
    switch (err) {
    case 241: case 250: case 268: case 275:
        sub->mtMessage.ui = GetHashValue32(str_kT_POPUPCMNConnectionLost);
        sub->mtMessage.eType = 3;
        break;
    case 274:
        sub->mtMessage.ui = GetHashValue32(str_kT_POPUPCMNNotEstablish);
        sub->mtMessage.eType = 3;
        break;
    case 238: case 0xF8:
        sub->mtMessage.ui = GetHashValue32(str_kT_POPUPCMNExitedChallenge);
        sub->mtMessage.eType = 3;
        break;
    }
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_openUserPopup);
#ifdef SKIP_ASM
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_fillUserPopup(cFEStateNet* self, cScreenPopup* popup, const char* a1, int a2, int a3);

/**
 * Opens the user-actions popup for a player (challenge, message, messenger, block) and marks it open (mUserPopupOpen).
 *
 * Fills mpPopup with cFEStateNet_fillUserPopup(self, popup, name, @p fiveOptions, 0).
 *
 * @param playerName  the player's name
 * @param fiveOptions  non-zero for the 5-option version
 */
void cFEStateNet::openUserPopup(const char* playerName, int fiveOptions)
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    mUserPopupOpen = 1;
    fillUserPopup(popup, playerName, fiveOptions, 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_refreshUserPopup);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_fillUserPopup(cFEStateNet* self, cScreenPopup* popup, const char* a1, int a2, int a3);
extern "C" int cScreenPopup_getCurrentlySelected(void* popup);

/**
 * Rebuilds the open user-actions popup (id 2059/2060) so it reflects the player's new status.
 *
 * Only while the state shows a popup, mpPopup and mUserPopupOpen are set and the popup's mode is below 6; keeps the
 * selected option (cScreenPopup_getCurrentlySelected).
 *
 * @param playerName  the player's name
 * @param fiveOptions  non-zero for the 5-option version
 */
void cFEStateNet::refreshUserPopup(const char* playerName, int fiveOptions)
{
    if ((mAttrState & 6) != 0) {
        cScreenPopup* popup = mpPopup;
        if (popup != 0 && mUserPopupOpen != 0) {
            int id = popup->miMiscData;
            if (id != 2059) {
                if (id != 2060) {
                    return;
                }
            }
            if ((*(unsigned char*)((char*)popup + 0x1D) & 0x3F) < 6) {
                fillUserPopup(mpPopup, playerName, fiveOptions, cScreenPopup_getCurrentlySelected(popup));
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_fillUserPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_isInSameGameByName(void* self, const char* name);
extern "C" int func_002633C8(void* self, const char* name);
extern "C" int BuddyMan_hasChallengeFrom(void* self, const char* name);
extern "C" int BuddyMan_hasMessageFrom(void* self, const char* a1);
extern "C" int BuddyMan_isBuddyByName(void* self, const char* name);
extern "C" int BuddyMan_isBlockedByName(void* self, const char* name);
extern "C" void* cBXString_operatorE(void* self, void* other);
extern "C" void cPopupInfo_clearPopupConfirmation(cPopupInfo* self, int a1);
extern "C" void cPopupInfo_setPopupConfirmation1(cPopupInfo* self, int a1, const unsigned short* a2, int a3);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void sprintf1(void* str, int a1, char* buf);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern char str_kT_TITLEChallengeReceived[];
extern char str_kT_TITLEChallenge[];
extern char str_kT_POPUP235ReadMessage[];
extern char str_kT_POPUP235SendMessage[];
extern char str_kT_POPUP279ConfirmRemoveMessenger[];
extern char str_kT_POPUP235RemoveMessenger[];
extern char str_kT_POPUP279ConfirmAddMessenger[];
extern char str_kT_POPUP235AddMessenger[];
extern char str_kT_POPUP235RemoveBlockConfirm[];
extern char str_kT_POPUP235UnblockUser[];
extern char str_kT_POPUP235BlockAllConfirm[];
extern char str_kT_POPUP235BlockUser[];
extern char str_kT_235ReportAbuse[];

struct sVEntry_001AB478 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline void* GetSession_001AB478()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

static inline int Text_001AB478(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001AB478* vt = (sVEntry_001AB478*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}

/**
 * Fills a user-actions popup for a player: challenge, read/send message, messenger add/remove, block/unblock.
 *
 * Stores the name in LobbyMan_mLobbyMan->mOpponent and as the ASCII title (layer 3). With @p fiveOptions: 5 options, id
 * 2059, the last being "kT_235ReportAbuse". Else a player online (func_002633C8) who is in SSX 3 (BuddyMan_isInSameGameByName) or has
 * challenged gets 4 options, id 2059; anyone else 3 options, id 2060 (no challenge). The challenge option reads
 * ChallengeReceived when a challenge is pending (BuddyMan_hasChallengeFrom); the message option Read or Send (BuddyMan_hasMessageFrom); the
 * messenger and block options carry confirmation texts built in mustrStatusLine1 / mustrStatusLine2 (BuddyMan_isBuddyByName and
 * BuddyMan_isBlockedByName pick Remove/Unblock). Sets miDefaultOption to @p selectedOption and mbCenterOptions, then shows the
 * popup (cFEStateNet_showPopup).
 *
 * @param popup  the popup to fill
 * @param namePtr  the player's name
 * @param fiveOptions  non-zero for the 5-option version
 * @param selectedOption  option to select
 */
// Fills the popup message for one file: a status header, then one line per check.
void cFEStateNet::fillUserPopup(cScreenPopup* popup, const char* namePtr, int fiveOptions, int selectedOption)
{
    if (((void*)popup) == 0) {
        return;
    }
    const char* name = namePtr;
    cScreenPopup* popupData = (cScreenPopup*)popup;
    int stateA = BuddyMan_isInSameGameByName(GetSession_001AB478(), name);
    int stateB = func_002633C8(GetSession_001AB478(), name);
    int n = 0;
    cPopupInfo* sub = (cPopupInfo*)(&popupData->info);
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    {
        cBXString nameStr(name);
        cBXString_operatorE(&lobbyMan->mOpponent, &nameStr);
    }
    popupData->info.mtTitle.eType = 2;
    popupData->info.miLayerOffset = 3;
    popupData->info.mtTitle.psz = name;
    if (fiveOptions) {
        popupData->info.meType = 5;
        popupData->info.miMiscData = 2059;
        sub->clearPopupConfirmation(n);
        if (BuddyMan_hasChallengeFrom(GetSession_001AB478(), name)) {
            sub->setPopupOptionNames2(n, GetHashValue32(str_kT_TITLEChallengeReceived));
        } else {
            sub->setPopupOptionNames2(n, GetHashValue32(str_kT_TITLEChallenge));
        }
        n++;
    } else if (stateB != 0 && (stateA != 0 || BuddyMan_hasChallengeFrom(GetSession_001AB478(), name))) {
        *(int*)sub = 4;
        sub->clearPopupConfirmation(n);
        if (BuddyMan_hasChallengeFrom(GetSession_001AB478(), name)) {
            sub->setPopupOptionNames2(n, GetHashValue32(str_kT_TITLEChallengeReceived));
        } else {
            sub->setPopupOptionNames2(n, GetHashValue32(str_kT_TITLEChallenge));
        }
        n++;
        sub->miMiscData = 2059;
    } else {
        *(int*)sub = 3;
        sub->miMiscData = 2060;
    }
    if (BuddyMan_hasMessageFrom(GetSession_001AB478(), namePtr)) {
        sub->clearPopupConfirmation(n);
        sub->setPopupOptionNames2(n++, GetHashValue32(str_kT_POPUP235ReadMessage));
    } else {
        sub->clearPopupConfirmation(n);
        sub->setPopupOptionNames2(n++, GetHashValue32(str_kT_POPUP235SendMessage));
    }
    if (BuddyMan_isBuddyByName(GetSession_001AB478(), name)) {
        unsigned short* buf = mustrStatusLine1;
        sprintf1(buf, Text_001AB478(str_kT_POPUP279ConfirmRemoveMessenger), (char*)name);
        sub->setPopupConfirmation1(n, buf, 0);
        sub->setPopupOptionNames2(n, GetHashValue32(str_kT_POPUP235RemoveMessenger));
        n++;
    } else {
        unsigned short* buf = mustrStatusLine1;
        sprintf1(buf, Text_001AB478(str_kT_POPUP279ConfirmAddMessenger), (char*)name);
        sub->setPopupConfirmation1(n, buf, 0);
        sub->setPopupOptionNames2(n, GetHashValue32(str_kT_POPUP235AddMessenger));
        n++;
    }
    if (BuddyMan_isBlockedByName(GetSession_001AB478(), name)) {
        unsigned short* buf = mustrStatusLine2;
        sprintf1(buf, Text_001AB478(str_kT_POPUP235RemoveBlockConfirm), (char*)name);
        sub->setPopupConfirmation1(n, buf, 0);
        sub->setPopupOptionNames2(n, GetHashValue32(str_kT_POPUP235UnblockUser));
        n++;
    } else {
        unsigned short* buf = mustrStatusLine2;
        sprintf1(buf, Text_001AB478(str_kT_POPUP235BlockAllConfirm), (char*)name);
        sub->setPopupConfirmation1(n, buf, 0);
        sub->setPopupOptionNames2(n, GetHashValue32(str_kT_POPUP235BlockUser));
        n++;
    }
    if (fiveOptions) {
        sub->clearPopupConfirmation(n);
        sub->setPopupOptionNames2(n, GetHashValue32(str_kT_235ReportAbuse));
    }
    sub->miDefaultOption = selectedOption;
    sub->mbCenterOptions = 1;
    showPopup((cScreenPopup*)popupData);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_openPlayerMessages);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_hasMessageFrom(void* self, const char* a1);
extern "C" void* cFEStateReadMessagePopup_cFEStateReadMessagePopup(void* mem, cUIEngine* a1, void* owner,
    const char* a3);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void cKeyboardPopup_setIncludeKey(void* self, int i, int v, int mode);
extern "C" void cKeyboardPopup_setIncludeQuickKeyRow(void* self, int v);
extern char str_empty_d[];
extern char str_cFEStateReadMessagePopup[];


/**
 * Reads or writes private messages with a player: opens the conversation popup or the reply keyboard.
 *
 * Clears mUserPopupOpen. When BuddyMan has messages from @p playerName (BuddyMan_hasMessageFrom) it pushes a new
 * cFEStateReadMessagePopup (1788 bytes) for that sender; otherwise it opens the keyboard (cFEStateNet_openKeyboardWithAsciiLabel, labelled with
 * the name, id 2, up to 63 characters), enables key 75, sets keys 0..13 (cKeyboardPopup_setIncludeQuickKeyRow) and
 * mbReferEventsToParent; cFEStateNetMessenger_handleKeyboardText sends the typed text.
 *
 * @param playerName  the player's name
 * @param popup  unused (the popup)
 * @param event  unused (the popup event)
 */
void cFEStateNet::openPlayerMessages(const char* playerName, void* popup, int event)
{
    cFEStateNet* self = this;
    self->mUserPopupOpen = 0;
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    if (BuddyMan_hasMessageFrom(BuddyMan_mBuddyMan, playerName) != 0) {
        void* obj = cFEStateReadMessagePopup_cFEStateReadMessagePopup(cMemMan_alloc(1788, str_cFEStateReadMessagePopup,
                0x100, 0), (self->mpEngine), self, playerName);
        cUIStateStack_pushPopup(&self->mpScreen->mpState->mpEngine->mStateStack, obj);
    } else {
        self->openKeyboardWithAsciiLabel(0, playerName, str_empty_d, 0, 2, 0x3F);
        self->mpKeyboard->meType = 0;
        cKeyboardPopup_setIncludeKey(((char*)self->mpKeyboard), 75, 1, 2);
        cKeyboardPopup_setIncludeQuickKeyRow(((char*)self->mpKeyboard), 1);
        self->mpKeyboard->mbReferEventsToParent = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_toggleBlockPlayer);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_moveToRosterList(void* self, const char* a1, int a2, void* a3);

struct sFEObj_001ABC50 {
    char pad[0x6C4];
    int f6C4;
};

/**
 * Blocks or unblocks a player through BuddyMan (BuddyMan_moveToRosterList with kind 1).
 *
 * Clears mUserPopupOpen and takes the buddy manager (BuddyMan_mBuddyMan, created with BuddyMan_createInstance when missing and
 * reconnected with BuddyMan_reconnect when BuddyMan_isLoggedIn says it is not connected).
 *
 * @param playerName  the player's name
 * @param outError  int* receiving BuddyMan's error code
 */
void cFEStateNet::toggleBlockPlayer(const char* playerName, int* outError)
{
    mUserPopupOpen = 0;
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    BuddyMan_moveToRosterList(BuddyMan_mBuddyMan, playerName, 1, outError);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_challengePlayer);
#ifdef SKIP_ASM
// PORT: the unit declares cFEStateNet_onPopupEvent as returning int; this call site ignores the result
extern "C" void cFEStateNet_onPopupEvent_v(void* self, void* a1, int a2) __asm__("cFEStateNet_onPopupEvent");
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int BuddyMan_hasChallengeFrom(void* self, const char* name);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateChallengeReceivedPopup_cFEStateChallengeReceivedPopup(cFEStateChallengeReceivedPopup* self,
        cUIEngine* a1, cFEStateNet* a2, const char* name);
extern void* cFEStateChallengePopup_cFEStateChallengePopup_BCD0(void* self, cUIEngine* a1,
        cFEStateNet* a2) __asm__("cFEStateChallengePopup_cFEStateChallengePopup");
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void MEM_fill(void* dst, int c, int n);
extern "C" void* cBXString_operatorE(void* self, void* other);
extern int cFEStateChallengePopup_raceSetup_v[2] __asm__("cFEStateChallengePopup_raceSetup");
extern char str_cFEStateChallengeReceivedPopup[];
extern char str_cFEStateChallengePopup[];

/**
 * Challenges a player: answers a pending challenge from him, or opens the challenge setup popup.
 *
 * Clears mUserPopupOpen and closes the popup (cFEStateNet_onPopupEvent). With a pending challenge from @p playerName
 * (BuddyMan_hasChallengeFrom) it pushes a cFEStateChallengeReceivedPopup for him; otherwise it clears cBERules_mRules (0x20 bytes),
 * sets cFEStateChallengePopup_raceSetup[1] to 4, stores the name in LobbyMan_mLobbyMan->mOpponent and pushes a cFEStateChallengePopup. The
 * pushed popup's id is 2100 when @p a4 is set, else 2049 (received) or 2048 (setup).
 *
 * @param playerName  the player's name
 * @param popup  the popup that was used
 * @param event  its popup event
 * @param fromPopup  non-zero to give the new popup id 2100 (handled by cFEStateNet_onNestedChallengePopupEvent)
 */
void cFEStateNet::challengePlayer(const char* playerName, void* popup, int event, int fromPopup)
{
    mUserPopupOpen = 0;
    cFEStateNet_onPopupEvent_v(this, popup, event);
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    if (BuddyMan_hasChallengeFrom(BuddyMan_mBuddyMan, playerName)) {
        cUIState* newPopup = (cUIState*)cFEStateChallengeReceivedPopup_cFEStateChallengeReceivedPopup(
                (cFEStateChallengeReceivedPopup*)cMemMan_alloc(1752, str_cFEStateChallengeReceivedPopup, 0x100, 0),
                mpEngine, this, playerName);
        if (fromPopup) {
            newPopup->miMiscData = 2100;
        } else {
            newPopup->miMiscData = 2049;
        }
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, newPopup);
    } else {
        MEM_fill(((char*)&cBERules_mRules), 0, 0x20);
        LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
        cFEStateChallengePopup_raceSetup_v[1] = 4;
        {
            cBXString opponentName(playerName);
            cBXString_operatorE(&lobbyMan->mOpponent, &opponentName);
        }
        cUIState* newPopup = (cUIState*)cFEStateChallengePopup_cFEStateChallengePopup_BCD0(
                cMemMan_alloc(1776, str_cFEStateChallengePopup, 0x100, 0), mpEngine, this);
        if (fromPopup) {
            newPopup->miMiscData = 2100;
        } else {
            newPopup->miMiscData = 0x800;
        }
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, newPopup);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_toggleBuddy);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_moveToRosterList(void* self, const char* a1, int a2, void* a3);

struct sFEObj_001ABE58 {
    char pad[0x6C4];
    int f6C4;
};

/**
 * Adds a player to or removes him from the messenger through BuddyMan (BuddyMan_moveToRosterList with kind 0).
 *
 * Clears mUserPopupOpen and takes the buddy manager (BuddyMan_mBuddyMan, created with BuddyMan_createInstance when missing and
 * reconnected with BuddyMan_reconnect when BuddyMan_isLoggedIn says it is not connected). Callers show cFEStateNet_showMaxBuddiesPopup when the
 * error is 1.
 *
 * @param playerName  the player's name
 * @param outError  int* receiving BuddyMan's error code
 */
void cFEStateNet::toggleBuddy(const char* playerName, int* outError)
{
    mUserPopupOpen = 0;
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    BuddyMan_moveToRosterList(BuddyMan_mBuddyMan, playerName, 0, outError);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_showMaxBuddiesPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern char str_kT_BTNOK[];
extern char str_kT_POPUP235MaxBuddiesExceeded[];

/**
 * Shows the "kT_POPUP235MaxBuddiesExceeded" popup (one OK, id 2117, layer 6).
 */
void cFEStateNet::showMaxBuddiesPopup()
{
    cScreenPopup* popup = (cScreenPopup*)((cFEStateNet*)this)->createPopup();
    popup->info.meType = 1;
    popup->info.setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
    int textHash = GetHashValue32(str_kT_POPUP235MaxBuddiesExceeded);
    //S
    popup->info.mtMessage.ui = textHash;
    popup->info.mtMessage.eType = 3;
    popup->info.miMiscData = 2117;
    popup->info.miLayerOffset = 6;
    //E
    ((cFEStateNet*)this)->showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEBlankPopup_cFEBlankPopup);
#ifdef SKIP_ASM
/**
 * Constructs a blank popup state: the cFEStateNet constructor, then cFEBlankPopup_vtbl.
 *
 * @param pEngine  the UI engine
 * @param owner  the parent state (mpParentState)
 */
cFEBlankPopup::cFEBlankPopup(cUIEngine* pEngine, cUIState* owner) : cFEStateNet(pEngine, owner)
{
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEBlankPopup_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_Blank[];
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);

/**
 * Creates the popup's screen: adds the "Blank" screen (cUIEngine_addScreenByHashName with its hash) to mpEngine, stores
 * it in mpScreen and plays it from frame 0 (cUIScreen_playFrame).
 */
void cFEBlankPopup::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_Blank), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_cFEUseExistingAccount);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the "use existing account" screen state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with no parent, stores cFEUseExistingAccount_vtbl and
 * mHashName 0x35, starts mszEmail as the empty string (cBXString_EmptyString), and clears unk_6D0, mpTextForgotPassword
 * and mNeedsLobby (so net messages are not filtered on this screen).
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEUseExistingAccount::cFEUseExistingAccount(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 53;
    unk_6D0 = 0;
    mpTextForgotPassword = 0;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", _$_21cFEUseExistingAccount);
#ifdef SKIP_ASM
// PORT: unit declares cFEStateNet__cFEStateNet with one arg; the body takes (self, flags)
extern "C" void cFEStateNet__cFEStateNet_dtor(void* self, int flags) __asm__("_$_11cFEStateNet");

/**
 * Destroys the "use existing account" state: destroys its e-mail string (mszEmail); the cFEStateNet part does the rest
 * and frees it when asked.
 */
cFEUseExistingAccount::~cFEUseExistingAccount()
{
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
void cFEStateNet_onCreateScreen(void* self);
extern char str_204use_existing_account[];
extern char str_empty_d[];

/**
 * Creates the "204use_existing_account" screen and clears LobbyMan's two login strings (+0x48 and +0x4C).
 *
 * Adds and plays the screen, assigns "" to both LobbyMan strings and runs the cFEStateNet hook (cFEStateNet_onCreateScreen).
 */
void cFEUseExistingAccount::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, ((cFEStateNet*)this),
            GetHashValue32(str_204use_existing_account), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, str_empty_d);
    cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, str_empty_d);
    this->cFEStateNet::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the "use existing account" state: just the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEUseExistingAccount::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
extern char str_PairAccountName[];
extern char str_PairPassword[];
extern char str_TextForgotPassword[];
extern char str_TextForgotAccount[];
extern char str_EnterAccountName[];
extern char str_EnterPassword[];
extern char str_TextOK[];
extern char str_empty_d[];

static inline int IsHash_001AC170(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Numbers the "use existing account" widgets as the screen creates them.
 *
 * Widget ids (mMiscData, +0x18): "PairAccountName" 0, "PairPassword" 1, "TextForgotPassword" 2 (also kept in
 * mpTextForgotPassword, then setUseStaticColour(1) and setStatic(1)), "TextForgotAccount" 3, "TextOK" 4.
 * "EnterAccountName" and "EnterPassword" start empty.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEUseExistingAccount::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    if (IsHash_001AC170(text->mHashName, str_PairAccountName)) {
        text->mMiscData = 0;
    } else if (IsHash_001AC170(text->mHashName, str_PairPassword)) {
        text->mMiscData = 1;
    } else if (IsHash_001AC170(text->mHashName, str_TextForgotPassword)) {
        mpTextForgotPassword = text;
        text->mMiscData = 2;
        mpTextForgotPassword->setUseStaticColour(1);
        mpTextForgotPassword->setStatic(1);
    } else if (IsHash_001AC170(text->mHashName, str_TextForgotAccount)) {
        text->mMiscData = 3;
    } else if (IsHash_001AC170(text->mHashName, str_EnterAccountName) || IsHash_001AC170(text->mHashName, str_EnterPassword)) {
        cUIText_setAsciiString(text, str_empty_d);
    } else if (IsHash_001AC170(text->mHashName, str_TextOK)) {
        text->mMiscData = 4;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_checkPasswordEntered);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int strlen(const char* s);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern char str_kT_POPUP210PasswordMissing[];
extern char str_kT_BTNOK[];

/**
 * Checks that a password was entered; if not, shows "kT_POPUP210PasswordMissing" (one OK, id 2061).
 *
 * Tests LobbyMan_mLobbyMan->mPassword.
 *
 * @return true when a password is set, false when the popup was shown
 */
bool cFEUseExistingAccount::checkPasswordEntered()
{
    if (strlen((LobbyMan_mLobbyMan->mPassword.Str)) == 0) {
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    cPopupInfo* sub = &popup->info;
    popup->info.meType = 1;
    popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210PasswordMissing);
    popup->info.mtMessage.eType = 3;
    sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
    popup->info.miMiscData = 2061;
    this->showPopup(popup);
    return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_checkAccountNameEntered);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int strlen(const char* s);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern char str_kT_POPUP210AccountNameMissing[];
extern char str_kT_BTNOK[];

/**
 * Checks that an account name was entered; if not, shows "kT_POPUP210AccountNameMissing" (one OK, id 2061).
 *
 * Tests LobbyMan_mLobbyMan->mUserName.
 *
 * @return true when a name is set, false when the popup was shown
 */
bool cFEUseExistingAccount::checkAccountNameEntered()
{
    if (strlen((LobbyMan_mLobbyMan->mUserName.Str)) == 0) {
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    cPopupInfo* sub = &popup->info;
    popup->info.meType = 1;
    popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210AccountNameMissing);
    popup->info.mtMessage.eType = 3;
    sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
    popup->info.miMiscData = 2061;
    this->showPopup(popup);
    return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_checkLoginFields);
#ifdef SKIP_ASM
extern "C" bool cFEUseExistingAccount_checkAccountNameEntered(cFEUseExistingAccount* self);
extern "C" bool cFEUseExistingAccount_checkPasswordEntered(cFEUseExistingAccount* self);

/**
 * Checks the login form: account name first (cFEUseExistingAccount_checkAccountNameEntered), then password (cFEUseExistingAccount_checkPasswordEntered).
 *
 * Stops at the first missing field, so only one popup is shown.
 *
 * @return 1 when both are set, else 0
 */
int cFEUseExistingAccount::checkLoginFields()
{
    bool ok = true;
    ok = ok && checkAccountNameEntered();
    ok = ok && checkPasswordEntered();
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_checkEmailEntered);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern char str_kT_POPUP210EmailMissing[];
extern char str_kT_BTNOK[];

/**
 * Checks that mszEmail is not empty; if it is, shows "kT_POPUP210EmailMissing" (one OK, id 2061).
 *
 * Reads the cBXString's length from its header (getData()->DataLength).
 *
 * @return true when an address is set, false when the popup was shown
 */
bool cFEUseExistingAccount::checkEmailEntered()
{
    if (mszEmail.getData()->DataLength == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210EmailMissing);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP204UseAnotherAccount[];
extern char str_kT_HELP204UseAnotherAccountMessage[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnSelectHighlight[];
extern char str_kT_HELPCmnPrevious[];

/**
 * Fills the help popup of the "use existing account" screen (cFEUseExistingAccount's vtable entry 25).
 *
 * 3 options; title "kT_HELP204UseAnotherAccount", one description line, options ChangeHighlight (3), SelectHighlight
 * (0) and Previous (1).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEUseExistingAccount::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 3);
    popup->muiScreenName = GetHashValue32(str_kT_HELP204UseAnotherAccount);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP204UseAnotherAccountMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnSelectHighlight), 0);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELPCmnPrevious), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Menu events on the "use existing account" screen: reports kONMISC as handled (0x100), any other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (On Tour Event)
 * @return 0x100 for kONMISC, else 0x101
 */
int cFEUseExistingAccount::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    return Event != cUIMenu::kONMISC ? 257 : 0x100;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_onWidgetEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
int GetHashValue32(char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_openKeyboardWithLabelID(cFEStateNet* self, void* a1, int a2, char* a3, int a4, int a5, int a6);
extern "C" void cKeyboardPopup_setIncludeKey(void* self, int i, int v, int mode);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
extern char str_kT_BTNOK[];
extern char str_kT_BTNCancel[];
extern char str_cFEStateNetAccountMem[];
extern "C" cUIThing* cUIScreen_getObjectByHashName_C5C0(void* self, int hash) __asm__("cUIScreen_getObjectByHashName");
extern "C" int cFEUseExistingAccount_checkLoginFields_C5C0(void* self) __asm__("cFEUseExistingAccount_checkLoginFields");
extern "C" bool cFEUseExistingAccount_checkAccountNameEntered_C5C0(void* self) __asm__("cFEUseExistingAccount_checkAccountNameEntered");
extern "C" void cFEUseExistingAccount_handleKeyboardText_C5C0(void* self) __asm__("cFEUseExistingAccount_handleKeyboardText");
extern "C" void LobbyMan_connect_C5C0(void* self, int a1) __asm__("LobbyMan_connect");
extern char str_EnterAccountName[];
extern char str_EnterPassword[];
extern char str_kT_POPUP201Verify[];
extern char str_kT_POPUP204RequestPassword[];
extern char str_kT_POPUP204CheckAccount[];
extern char str_kT_210EmailAddress[];
extern char str_kT_204AccountName[];
extern char str_kT_210Password[];


/**
 * Handles the "use existing account" widgets: name and password entry, verify, forgotten password or account, back.
 *
 * kONNEXT by widget id: 4 ("TextOK", once cFEUseExistingAccount_checkLoginFields accepts) shows a "kT_POPUP201Verify" popup with a cancel
 * option (id 0x80E), sets miRequest 4 and connects LobbyMan (LobbyMan_connect); 2 (forgot password, once cFEUseExistingAccount_checkAccountNameEntered
 * accepts) shows "kT_POPUP204RequestPassword" (id 0x812), sets miRequest 2 and connects; 3 (forgot account) shows an
 * e-mail entry popup "kT_POPUP204CheckAccount" ("kT_210EmailAddress", at most 50 characters, OK; id 0x80F); 0 and 1
 * open the keyboard (cFEStateNet_openKeyboardWithLabelID) on "EnterAccountName" / "EnterPassword" with LobbyMan's mUserName / mPassword, at
 * most 16 characters. kONPREV pushes a cFEStateNetAccountMem popup (miMiscData 0x832); kONKEYBOARDEND (keyboard done)
 * calls cFEUseExistingAccount_handleKeyboardText; the rest go to the cFEStateNet handler. The comment above it ("the network-config menu") is
 * stale.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEUseExistingAccount::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONNEXT:
        switch ((unsigned int)pWidget->mMiscData) {
        case 4: {
            if (!cFEUseExistingAccount_checkLoginFields_C5C0(((char*)this))) {
                break;
            }
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            cPopupInfo* sub = &popup->info;
            popup->info.meType = 1;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP201Verify);
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNCancel));
            popup->info.miMiscData = 2062;
            this->showPopup(popup);
            miRequest = 4;
            LobbyMan_connect_C5C0(LobbyMan_mLobbyMan, 0);
            break;
        }
        case 2: {
            if (!cFEUseExistingAccount_checkAccountNameEntered_C5C0(((char*)this))) {
                break;
            }
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 0;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP204RequestPassword);
            popup->info.mtMessage.eType = 3;
            popup->info.mbReceivePrev = 0;
            popup->info.miMiscData = 2066;
            this->showPopup(popup);
            miRequest = 2;
            LobbyMan_connect_C5C0(LobbyMan_mLobbyMan, 0);
            break;
        }
        case 3: {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = -1;
            popup->info.miMaxChars = 50;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP204CheckAccount);
            popup->info.mtMessage.eType = 3;
            popup->info.mtEntryBoxTitle.ui = GetHashValue32(str_kT_210EmailAddress);
            popup->info.mtEntryBoxTitle.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
            popup->info.miMiscData = 2063;
            this->showPopup(popup);
            break;
        }
        case 0: {
            void* obj = cUIScreen_getObjectByHashName_C5C0(mpScreen, GetHashValue32(str_EnterAccountName));
            if (obj == 0) {
                break;
            }
            char* inputText = LobbyMan_mLobbyMan->mUserName.Str;
            this->openKeyboardWithLabelID(obj, GetHashValue32(str_kT_204AccountName), inputText, 0, 6, 0x10);
            mpKeyboard->mbDisableForFirst = 1;
            cKeyboardPopup_setIncludeKey(mpKeyboard, 75, 1, 2);
            cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
            break;
        }
        case 1: {
            void* obj = cUIScreen_getObjectByHashName_C5C0(mpScreen, GetHashValue32(str_EnterPassword));
            if (obj == 0) {
                break;
            }
            char* inputText = LobbyMan_mLobbyMan->mPassword.Str;
            this->openKeyboardWithLabelID(obj, GetHashValue32(str_kT_210Password), inputText, 1, 7, 0x10);
            cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
            break;
        }
        }
        break;
    case cUIState::kONPREV: {
        cScreenPopup* popup = (cScreenPopup*)cFEStateNetAccountMem_cFEStateNetAccountMem((cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine, ((char*)this), 0, 0, 0);
        popup->miMiscData = 2098;
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, popup);
        break;
    }
    case cUIState::kONKEYBOARDEND:
        cFEUseExistingAccount_handleKeyboardText_C5C0(((char*)this));
        break;
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_onPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEUseExistingAccount_onEmailEntryPopupEvent(cFEUseExistingAccount* self, cScreenPopup* a1, int a2);
extern "C" void cFEUseExistingAccount_onVerifyingPopupEvent(cFEUseExistingAccount* self, cUIState* a1, int a2);
extern "C" void cFEUseExistingAccount_onAccountMemPopupEvent(cFEUseExistingAccount* self, cUIState* a1, int a2);
extern "C" void cFEUseExistingAccount_onSaveAccountPopupEvent(cFEUseExistingAccount* self, cUIState* a1, int a2);

/**
 * Hands a popup's event on the "use existing account" screen to the handler for that popup's id.
 *
 * By the popup's miMiscData (+0x18): 0x80E (verify) cFEUseExistingAccount_onVerifyingPopupEvent, 0x80F (forgot account) cFEUseExistingAccount_onEmailEntryPopupEvent, 0x82C (the
 * account memory-card popup) cFEUseExistingAccount_onAccountMemPopupEvent, 0x81E (save account) cFEUseExistingAccount_onSaveAccountPopupEvent, any other the cFEStateNet handler
 * (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEUseExistingAccount::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case 2062:
        this->onVerifyingPopupEvent(pPopup, Event);
        break;
    case 2063:
        this->onEmailEntryPopupEvent((cScreenPopup*)pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    case 2078:
        this->onSaveAccountPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_onEmailEntryPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" bool cFEUseExistingAccount_checkEmailEntered(cFEUseExistingAccount* self);
extern "C" void LobbyMan_connect(void* self, int a1);
extern char str_kT_POPUP204RequestAccount[];

/**
 * Handles the "check account" e-mail entry popup (id 2063): OK asks the server to mail the account name.
 *
 * On kONSCREENPOPUPOPTION0 it closes the popup, copies the typed address (the popup's mszInputText, +0x2B0) into
 * mszEmail, shows the button-less "kT_POPUP204RequestAccount" popup (id 2064, no back) and, when the address is not
 * empty (cFEUseExistingAccount_checkEmailEntered, which otherwise replaces that popup), sets miRequest to 3 and connects to the lobby
 * (LobbyMan_connect(.., 0)); cFEUseExistingAccount_onNetEvent sends the request once connected. Other events go to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEUseExistingAccount::onEmailEntryPopupEvent(cScreenPopup* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        int three = 3;
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION0);
        cBXString_operatorE1(&mszEmail, popup->mszInputText.Str);
        cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
        newPopup->info.meType = 0;
        newPopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP204RequestAccount);
        newPopup->info.mtMessage.eType = three;
        newPopup->info.mbReceivePrev = 0;
        newPopup->info.miMiscData = 2064;
        this->showPopup((cScreenPopup*)newPopup);
        if (checkEmailEntered() != 0) {
            miRequest = three;
            LobbyMan_connect(LobbyMan_mLobbyMan, 0);
        }
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_onVerifyingPopupEvent);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

static inline void* GetSession_001ACA88()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Handles the "verifying" popup (id 2062): Cancel or back disconnects from the buddy and lobby servers.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it calls BuddyMan_disconnect on BuddyMan (created or reconnected on demand)
 * and LobbyMan_disconnect on LobbyMan_mLobbyMan; every event then goes to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEUseExistingAccount::onVerifyingPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        BuddyMan_disconnect(GetSession_001ACA88());
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
        cFEStateNet_onPopupEvent(this, popup, event);
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_onAccountMemPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void* cFEStateSelectPersona_cFEStateSelectPersona(cFEStateSelectPersona* self, cUIEngine* a1);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern const char str_cFEStateSelectPersona[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];
extern char str_kT_POPUP204SaveAccount[];

/**
 * Handles the account memory-card popup (id 2092): continue to persona select, or ask to save the account.
 *
 * Options 0 and 1 (kONSCREENPOPUPOPTION0/1) clear mbAskSave, close the popup and push a new cFEStateSelectPersona
 * (cFEStateNet_pushState). kONSCREENPOPUPOPTION2 sets mbAskSave. On kONPOPUPDESTROY, when mbAskSave is set, shows the
 * "kT_POPUP204SaveAccount" Yes/No popup (id 2078, default option 0, no back); mbAskSave is then cleared. Everything
 * also reaches cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEUseExistingAccount::onAccountMemPopupEvent(cUIState* popup, int kind)
{
    switch ((unsigned int)kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
    case cUIState::kONSCREENPOPUPOPTION1:
        mbAskSave = 0;
        cFEStateNet_onPopupEvent(this, popup, kind);
        cFEStateNet_pushState(this, cFEStateSelectPersona_cFEStateSelectPersona((cFEStateSelectPersona*)cMemMan_alloc(1752,
                str_cFEStateSelectPersona, 0, 0), mpEngine));
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        mbAskSave = 1;
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION2);
        break;
    case cUIState::kONPOPUPDESTROY:
        if (mbAskSave != 0) {
            cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
            newPopup->info.meType = 2;
            char* sub = (char*)&newPopup->info;
            cPopupInfo_setPopupOptionNames2(sub, 0, GetHashValue32(str_kT_CMNYes));
            cPopupInfo_setPopupOptionNames2(sub, 1, GetHashValue32(str_kT_CMNNo));
            newPopup->info.miMiscData = 2078;
            newPopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP204SaveAccount);
            newPopup->info.mtMessage.eType = 3;
            newPopup->info.miDefaultOption = 0;
            newPopup->info.mbReceivePrev = 0;
            this->showPopup((cScreenPopup*)newPopup);
        }
        mbAskSave = 0;
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONPOPUPDESTROY);
        break;
    default:
        cFEStateNet_onPopupEvent(this, popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_onSaveAccountPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void* cFEStateSelectPersona_cFEStateSelectPersona(cFEStateSelectPersona* self, cUIEngine* a1);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cFEStateNetAccountMem[];
extern const char str_cFEStateSelectPersona[];

/**
 * Handles the "save account?" popup (id 2078): Yes opens the memory-card save, No or back goes to persona select.
 *
 * Yes (kONSCREENPOPUPOPTION0) closes it and pushes a cFEStateNetAccountMem popup (mode 1, LobbyMan's mUserName and
 * mPassword) with id 2092 (handled by cFEUseExistingAccount_onAccountMemPopupEvent). No (kONSCREENPOPUPOPTION1) or back (kONSCREENPOPUPPREV)
 * pushes a new cFEStateSelectPersona through cFEStateNet_pushState without
 * closing the popup here. Other events go to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEUseExistingAccount::onSaveAccountPopupEvent(cUIState* popup, int kind)
{
    switch ((unsigned int)kind) {
    case cUIState::kONSCREENPOPUPOPTION0: {
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, cUIState::kONSCREENPOPUPOPTION0);
        cFEStateNetAccountMem* accountMem = (cFEStateNetAccountMem*)cFEStateNetAccountMem_cFEStateNetAccountMem((cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine, ((cFEStateNet*)this), 1,
                                (LobbyMan_mLobbyMan->mUserName.Str), (LobbyMan_mLobbyMan->mPassword.Str));
        accountMem->miMiscData = 2092;
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, accountMem);
        break;
    }
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV:
        cFEStateNet_pushState(((cFEStateNet*)this),
                cFEStateSelectPersona_cFEStateSelectPersona((cFEStateSelectPersona*)cMemMan_alloc(1752,
                str_cFEStateSelectPersona, 0, 0), mpEngine));
        break;
    default:
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_handleKeyboardText);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" int strlen(const char* s);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" void cFEStateNet_setMaskedText(cFEStateNet* self, const char* str);
extern char str_EnterAccountName[];
extern char str_EnterPassword[];

/**
 * Takes the text typed in the login keyboard: the account name (keyboard id 6) or the password (id 7).
 *
 * 6: shows it in "EnterAccountName", makes "TextForgotPassword" selectable only once a name is entered (its vtable
 * entry 8, setStatic, with 0 / 1) and stores it in LobbyMan_mLobbyMan->mUserName. 7: when "EnterPassword" exists, masks
 * it (cFEStateNet_setMaskedText) into mpKeyboardText, and stores it in mPassword. Both stores construct over the old cBXString
 * (cBXString_operatorE1).
 */
void cFEUseExistingAccount::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    switch (keyboard->miMiscData) {
    case 6: {
        const char* name = keyboard->mszEditString;
        cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EnterAccountName));
        if (text != 0) {
            cUIText_setAsciiString(text, name);
        }
        if (strlen(name) != 0) {
            mpTextForgotPassword->setStatic(0);
        } else {
            mpTextForgotPassword->setStatic(1);
        }
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, name);
        break;
    }
    case 7: {
        const char* name = keyboard->mszEditString;
        if (cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EnterPassword)) != 0) {
            this->setMaskedText(name);
            cUIText_setAsciiString(mpKeyboardText, (char*)&mszMaskedText);
        }
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, name);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEUseExistingAccount_onNetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void LobbyMan_requestLostAccount(void* self, char* a1);
extern "C" void LobbyMan_requestLostPassword(void* self, char* a1);
extern "C" void LobbyMan_authenticate(void* self);
extern char str_kT_POPUP204MailAccount[];
extern char str_kT_POPUP204MailPassword[];
extern char str_kT_POPUP204SaveAccount[];
extern char str_kT_BTNOK[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];

/**
 * Handles online events on the "use existing account" screen (cFEUseExistingAccount's vtable entry 31).
 *
 * kNetEvent_LobbyConnect (connected to the lobby) sends the pending miRequest: 2 lost password for mUserName
 * (LobbyMan_requestLostPassword), 3 lost account name for mszEmail (LobbyMan_requestLostAccount), 4 the login (LobbyMan_authenticate).
 * kNetEvent_LostAccountRequestSent and kNetEvent_LostPasswordRequestSent show the "kT_POPUP204MailAccount" (id 2065) /
 * "MailPassword" (2067) OK popups. kNetEvent_Authentication (authenticated) asks "kT_POPUP204SaveAccount" Yes/No (id
 * 2078, default 0, no back). Others go to cFEStateNet_onNetEvent.
 *
 * @param id  event type
 * @param data  the event
 * @return 0, or cFEStateNet_onNetEvent's result
 */
int cFEUseExistingAccount::onNetEvent(int id, void* data)
{
    switch (id) {
    case kNetEvent_LobbyConnect:
        switch (miRequest) {
        case 2:
            LobbyMan_requestLostPassword(LobbyMan_mLobbyMan, (LobbyMan_mLobbyMan->mUserName.Str));
            break;
        case 3:
            LobbyMan_requestLostAccount(LobbyMan_mLobbyMan, mszEmail.Str);
            break;
        case 4:
            LobbyMan_authenticate(LobbyMan_mLobbyMan);
            break;
        }
        break;
    case kNetEvent_LostAccountRequestSent: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP204MailAccount);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2065;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_LostPasswordRequestSent: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP204MailPassword);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2067;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_Authentication: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 2;
        cPopupInfo* sub = &popup->info;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_CMNYes));
        sub->setPopupOptionNames2(1, GetHashValue32(str_kT_CMNNo));
        popup->info.miMiscData = 2078;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP204SaveAccount);
        popup->info.mtMessage.eType = 3;
        popup->info.miDefaultOption = 0;
        popup->info.mbReceivePrev = 0;
        this->showPopup(popup);
        break;
    }
    default:
        return cFEStateNet::onNetEvent(id, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_cFEStateSelectPersona);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the persona-select screen state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with no parent, stores mHashName 0x38 and
 * cFEStateSelectPersona_vtbl, and clears mbExistingPersona.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateSelectPersona::cFEStateSelectPersona(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 0x38;
    mbExistingPersona = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
void cFEStateNet_onCreateScreen(void* self);
extern char str_220select_persona[];

/**
 * Creates and plays the "220select_persona" screen, then runs the cFEStateNet hook (cFEStateNet_onCreateScreen).
 */
void cFEStateSelectPersona::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, ((cFEStateNet*)this), GetHashValue32(str_220select_persona),
            0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    this->cFEStateNet::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the persona-select state: just the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateSelectPersona::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_createPersona);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int strlen(const char* s);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void LobbyMan_createPersona(void* self, const char* str);
extern char str_kT_POPUP220PersonaNameLength[];
extern char str_kT_BTNOK[];
extern char str_kT_POPUP220SubmittingPersona[];

/**
 * Creates a persona with a typed name, or rejects a name shorter than 3 characters.
 *
 * Short names: "kT_POPUP220PersonaNameLength" with OK (id 2068). Otherwise the button-less
 * "kT_POPUP220SubmittingPersona" popup (id 2069, no back) and LobbyMan's create-persona request LobbyMan_createPersona.
 *
 * @param name  the typed persona name
 */
void cFEStateSelectPersona::createPersona(const char* name)
{
    if (strlen(name) < 3) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP220PersonaNameLength);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2068;
        this->showPopup(popup);
    } else {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 0;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP220SubmittingPersona);
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2069;
        popup->info.mbReceivePrev = 0;
        this->showPopup(popup);
        LobbyMan_createPersona(LobbyMan_mLobbyMan, name);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" void cFEStateSelectPersona_fillPersonaMenu(cFEStateSelectPersona* self, cUIText* text);
extern char str_PersonaMenu[];
extern char str_EditAccount[];
extern char str_TextAccountName[];
extern char str_TextESRBNotice[];
extern char str_kT_220ESRBNotice[];

static inline int IsHash1AD308(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the persona-select widgets as the screen creates them.
 *
 * "PersonaMenu" is filled by cFEStateSelectPersona_fillPersonaMenu, "EditAccount" gets id -1, "TextAccountName" shows LobbyMan's mUserName
 * and "TextESRBNotice" the "kT_220ESRBNotice" text.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateSelectPersona::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    if (IsHash1AD308(text->mHashName, str_PersonaMenu)) {
        this->fillPersonaMenu(text);
    } else if (IsHash1AD308(text->mHashName, str_EditAccount)) {
        text->mMiscData = -1;
    } else if (IsHash1AD308(text->mHashName, str_TextAccountName)) {
        cUIText_setAsciiString(text, (lobbyMan->mUserName.Str));
    } else if (IsHash1AD308(text->mHashName, str_TextESRBNotice)) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_220ESRBNotice));
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_fillPersonaMenu);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" cUIText* cList_getByIndex(void* list, int i);
extern char str_kT_220CreateNewPersona[];

struct sFEGlobals1AD3E8 {
    char pad[0x6C];
    int count;
    const char* names[4];
};

/**
 * Fills the persona menu's 4 rows: the account's personas, then "kT_220CreateNewPersona" in the free rows.
 *
 * Uses LobbyMan_mLobbyMan's mNumPersonas / mPersonas; each row (cList_getByIndex on the menu's list at +0x74) gets its
 * index in miMiscData and is made visible.
 *
 * @param text  the persona menu ("PersonaMenu")
 */
void cFEStateSelectPersona::fillPersonaMenu(cUIText* text)
{
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    int i = 0;
    for (; i < lobbyMan->mNumPersonas; i++) {
        cUIText* item = cList_getByIndex((char*)&text->mAttrText, i);
        item->mMiscData = i;
        cUIText_setAsciiString(item, lobbyMan->mPersonas[i].Str);
        ((cUIThing*)item)->setVisible(1);
    }
    for (; i < 4; i++) {
        cUIText* item = cList_getByIndex((char*)&text->mAttrText, i);
        item->mMiscData = i;
        cUIText_setUnicodeStringByID(item, GetHashValue32(str_kT_220CreateNewPersona));
        ((cUIThing*)item)->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP220Persona[];
extern char str_kT_HELP220CreateName[];
extern char str_kT_HELP220SelectName[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELP220DeleteName[];
extern char str_kT_HELPCmnSelectHighlight[];
extern char str_kT_HELPCmnPrevious[];

/**
 * Fills the persona screen's help popup (cFEStateSelectPersona's vtable entry 25).
 *
 * 4 options; title "kT_HELP220Persona", descriptions CreateName / SelectName, options ChangeHighlight (3), DeleteName
 * (2), SelectHighlight (0), Previous (1).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateSelectPersona::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 4);
    popup->muiScreenName = GetHashValue32(str_kT_HELP220Persona);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP220CreateName));
    cFEStateNetHelpPopup_setDescription(popup, 1, GetHashValue32(str_kT_HELP220SelectName));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELP220DeleteName), 2);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELPCmnSelectHighlight), 0);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELPCmnPrevious), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_onWidgetEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern char str_kT_BTNCancel[];
extern "C" void* cFEStateCreateStep1_cFEStateCreateStep1_D5E8(void* mem, cUIEngine* a1,
        int a2) __asm__("cFEStateCreateStep1_cFEStateCreateStep1");
extern "C" void cFEStateSelectPersona_createPersona_D5E8(void* self, const char* name) __asm__("cFEStateSelectPersona_createPersona");
extern "C" void cPopupInfo_setPopupConfirmation2_D5E8(void* self, int a1, int a2, int a3) __asm__("cPopupInfo_setPopupConfirmation2");
void LobbyMan_selectPersonaAt(void* self, int a1);
extern char str_cFEStateCreateStep1[];
extern char str_kT_220CreateNewPersona[];
extern char str_kT_POPUP220DeleteInitial[];
extern char str_kT_BTNDelete[];
extern char str_kT_POPUP220DeleteFinal[];

/**
 * Handles the persona-select widgets: choose, create or delete a persona, and back.
 *
 * kONNEXT by the row's id: -1 ("EditAccount") switches to a new cFEStateCreateStep1 (cFEStateNet_pushState); a row past
 * LobbyMan's mNumPersonas opens the keyboard titled "kT_220CreateNewPersona" (at most 12 characters) and clears
 * mbExistingPersona; an existing row selects that persona (LobbyMan_selectPersonaAt) and sets mbExistingPersona. kONPREV
 * disconnects BuddyMan (BuddyMan_disconnect) and LobbyMan (LobbyMan_disconnect) and pushes a cFEStateNetAccountMem popup (0x832).
 * kONMISC on an existing row stores it in miDeletePersona and asks "kT_POPUP220DeleteInitial" (Delete / Cancel,
 * Delete confirmed by "kT_POPUP220DeleteFinal"; id 0x816). kONKEYBOARDEND (keyboard done) creates the persona from the
 * typed name (cFEStateSelectPersona_createPersona); kONKEYBOARDCANCEL is ignored; the rest go to the cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param Event  the widget event (On Tour Event)
 */
void cFEStateSelectPersona::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    switch (Event) {
    case cUIState::kONNEXT: {
        int idx = pWidget->mMiscData;
        if (idx == -1) {
            cFEStateNet_pushState(((char*)this), cFEStateCreateStep1_cFEStateCreateStep1_D5E8(cMemMan_alloc(1780,
                    str_cFEStateCreateStep1, 0, 0), mpEngine, 0));
            break;
        }
        if (idx >= LobbyMan_mLobbyMan->mNumPersonas) {
            this->openKeyboardWithLabelID(pWidget, GetHashValue32(str_kT_220CreateNewPersona),
                          str_empty_d, 0, -1, 0xC);
            mpKeyboard->mbDisableForFirst = 1;
            cKeyboardPopup_setIncludeKey(mpKeyboard, 75, 1, 2);
            cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
            mbExistingPersona = 0;
        } else {
            LobbyMan_selectPersonaAt(LobbyMan_mLobbyMan, idx);
            mbExistingPersona = 1;
        }
        break;
    }
    case cUIState::kONPREV: {
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan_createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_reconnect(BuddyMan_mBuddyMan);
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_disconnect(LobbyMan_mLobbyMan);
        }
        BuddyMan_disconnect(BuddyMan_mBuddyMan);
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
        cScreenPopup* popup = (cScreenPopup*)cFEStateNetAccountMem_cFEStateNetAccountMem(
            (cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0),
            mpEngine, ((char*)this), 0, 0, 0);
        popup->miMiscData = 2098;
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, popup);
        break;
    }
    case cUIState::kONMISC: {
        int idx = pWidget->mMiscData;
        if (idx < 0) {
            break;
        }
        if (idx < LobbyMan_mLobbyMan->mNumPersonas) {
            miDeletePersona = idx;
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            cPopupInfo* sub = &popup->info;
            popup->info.meType = 2;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP220DeleteInitial);
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNDelete));
            sub->setPopupOptionNames2(1, GetHashValue32(str_kT_BTNCancel));
            cPopupInfo_setPopupConfirmation2_D5E8(sub, 0, GetHashValue32(str_kT_POPUP220DeleteFinal), 1);
            popup->info.miDefaultOption = 1;
            popup->info.miMiscData = 2070;
            this->showPopup(popup);
        }
        break;
    }
    case cUIState::kONKEYBOARDEND:
        cFEStateSelectPersona_createPersona_D5E8(((char*)this), mpKeyboard->mszEditString);
        break;
    case cUIState::kONKEYBOARDCANCEL:
        break;
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_onPopupEvent);
#ifdef SKIP_ASM

extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateSelectPersona_onMessengerErrorPopupEvent(cFEStateSelectPersona* self, void* a1, int a2);

/**
 * Hands a popup's event on the persona-select screen to the handler for that popup's id.
 *
 * By the popup's miMiscData (+0x18): 0x816 (delete persona) goes to its slot 33 (cFEStateSelectPersona_onDeletePersonaPopupEvent), 0x819 to
 * cFEStateSelectPersona_onMessengerErrorPopupEvent, any other to the cFEStateNet handler (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateSelectPersona::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2070:
        {
            onDeletePersonaPopupEvent(pPopup, Event);
        }
        break;
    case 2073:
        this->onMessengerErrorPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_onMessengerErrorPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cFEStateNetAccountMem[];

/**
 * Handles the EA Messenger error popup (id 2073): OK opens the account memory-card popup.
 *
 * On kONSCREENPOPUPOPTION0 it closes the popup and pushes a cFEStateNetAccountMem popup (mode 0) with id 2098, whose
 * closing opens the login screen (cFEStateNet_onAccountMemPopupEvent). Other events go to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateSelectPersona::onMessengerErrorPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, cUIState::kONSCREENPOPUPOPTION0);
        cFEStateNetAccountMem* accountMem = (cFEStateNetAccountMem*)cFEStateNetAccountMem_cFEStateNetAccountMem((cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine, ((cFEStateNet*)this), 0, 0, 0);
        accountMem->miMiscData = 2098;
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, accountMem);
    } else {
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_onDeletePersonaPopupEvent);
#ifdef SKIP_ASM
extern "C" void LobbyMan_deletePersona(void* self, int a1);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

/**
 * Handles the delete-persona confirmation (id 2070): OK deletes persona miDeletePersona.
 *
 * cFEStateSelectPersona's vtable entry 33. On kONSCREENPOPUPOPTION0 it sends LobbyMan_deletePersona(LobbyMan_mLobbyMan,
 * miDeletePersona) (read as a pointer) before closing; every event goes to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateSelectPersona::onDeletePersonaPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        LobbyMan_deletePersona(LobbyMan_mLobbyMan, miDeletePersona);
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION0);
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_onNetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void* cFEStateOnlineMainMenu_cFEStateOnlineMainMenu(cFEStateNet* mem, cUIEngine* a1);
extern "C" void cUIStateStack_pop(void* self, int a1);
extern "C" void cFEStateSelectPersona_handlePersonaError(cFEStateSelectPersona* self, void* a2);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern const char str_cFEStateOnlineMainMenu[];
extern char str_kT_BTNOK[];
extern char str_PersonaMenu[];
extern char str_kT_POPUP220SelectingPersona[];
extern char str_kT_POPUPCMNErrorEAMessenger[];


/**
 * Handles online events on the persona screen (cFEStateSelectPersona's vtable entry 31).
 *
 * 217 shows the button-less "kT_POPUP220SelectingPersona" popup (id 2071). kNetEvent_BuddyConnect disconnects BuddyMan
 * and the lobby and shows "kT_POPUPCMNErrorEAMessenger" (OK, id 2073), then falls through (likely missing break) into
 * kNetEvent_PersonaCreated, which pops the top state (cUIStateStack_pop), and kNetEvent_PersonaDeleted, which re-runs
 * onWidgetCreate (vtable entry 18) on "PersonaMenu". kNetEvent_Error errors go to cFEStateSelectPersona_handlePersonaError, 273 pushes
 * cFEStateOnlineMainMenu, kNetEvent_RankListUpdate is ignored; anything else goes to cFEStateNet_onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 * @return -1 when handled here, else cFEStateNet_onNetEvent's result
 */
int cFEStateSelectPersona::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    case 217: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 0;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP220SelectingPersona);
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2071;
        popup->info.mbReceivePrev = 0;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_BuddyConnect: {
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan_createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_reconnect(BuddyMan_mBuddyMan);
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_disconnect(LobbyMan_mLobbyMan);
        }
        BuddyMan_disconnect(BuddyMan_mBuddyMan);
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUPCMNErrorEAMessenger);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = 2073;
        this->showPopup(popup);
    }
    case kNetEvent_PersonaCreated:
        cUIStateStack_pop(&mpEngine->mStateStack, 1);
    case kNetEvent_PersonaDeleted:
        {
            sVEntry<void(void*, cUIText*)>* vt = (sVEntry<void(void*, cUIText*)>*)VPTR_OF(cListNode, this);
            vt[18].fn(vthis(this, vt[18]), cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_PersonaMenu)));
        }
        break;
    case kNetEvent_Error:
        handlePersonaError(data);
        break;
    case 273:
        cFEStateNet_pushState(((cFEStateNet*)this),
                cFEStateOnlineMainMenu_cFEStateOnlineMainMenu((cFEStateNet*)cMemMan_alloc(1744,
                str_cFEStateOnlineMainMenu, 0, 0), mpEngine));
        break;
    default:
        return cFEStateNet::onNetEvent(msgId, data);
    case kNetEvent_RankListUpdate:
        break;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateSelectPersona_handlePersonaError);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void* cFEStateCreateDuplicate_cFEStateCreateDuplicate(cFEStateCreateDuplicate* self, cUIEngine* a1, int a2);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern char str_kT_POPUP220PersonaNameLength[];
extern char str_kT_BTNOK[];
extern char str_kT_POPUPCMNProfanity[];
extern char str_cFEStateCreateDuplicate[];
extern char str_kT_POPUPCMNProfanityPersona[];

/**
 * Handles a persona error event: name taken, bad length or profanity.
 *
 * 'dupl' pushes a cFEStateCreateDuplicate (third argument 0); 'inam' shows "kT_POPUP220PersonaNameLength" (id 2072);
 * 'filt' shows "kT_POPUPCMNProfanityPersona" (id 2072) for a new persona or "kT_POPUPCMNProfanity" (id 2109, back to
 * the login screen) when mbExistingPersona is set. Other codes go to cFEStateNet_onNetEvent.
 *
 * @param msgPtr  the error event (code at +0x8)
 */
void cFEStateSelectPersona::handlePersonaError(void* msgPtr)
{
    online_ErrorEvent* msg = (online_ErrorEvent*)((void*)msgPtr);
    switch ((unsigned int)msg->mError) {
    case kLobbyErr_dupl:
        cFEStateNet_pushState(this,
                cFEStateCreateDuplicate_cFEStateCreateDuplicate((cFEStateCreateDuplicate*)cMemMan_alloc(1760,
                str_cFEStateCreateDuplicate, 0, 0), mpEngine, 0));
        break;
    case kLobbyErr_inam:
        {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP220PersonaNameLength);
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
            popup->info.miMiscData = 2072;
            this->showPopup(popup);
        }
        break;
    case kLobbyErr_filt:
        {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            if (mbExistingPersona == 0) {
                popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUPCMNProfanityPersona);
                popup->info.mtMessage.eType = 3;
                popup->info.miMiscData = 2072;
            } else {
                popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUPCMNProfanity);
                popup->info.mtMessage.eType = 3;
                popup->info.miMiscData = 2109;
            }
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
            this->showPopup(popup);
        }
        break;
    default:
        cFEStateNet::onNetEvent(msg->mType, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_cFEStateChallengePopup);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBENewRaceInterface_setGameMode_DDD0(void* iface, int mode) __asm__("cBENewRaceInterface_setGameMode");
extern "C" int cBENewRaceInterface_setGameEvent_DDD0(void* iface, int ev) __asm__("cBENewRaceInterface_setGameEvent");
extern int cFEStateChallengePopup_raceSetup;
extern int cBENewRaceInterface_bIsBamLocation;
extern char cFEStateChallengePopup_defaultEventOptions[];

class cRace_DDD0 {
public:
    int pad[3];
    virtual int reset();
};

/**
 * Constructs the "send a challenge" popup state and resets the new-race interface for it.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with @p engine and @p owner, stores cFEStateChallengePopup_vtbl,
 * points mpEventOptions at cFEStateChallengePopup_defaultEventOptions, sets mHashName 0x3F, clears mbChallengeSent, mpLBRankedGame and cFEStateChallengePopup_raceSetup. On
 * the new-race interface (cBE interface 0) it sets cBENewRaceInterface_bIsBamLocation to 1, clears cBENewRaceInterface_newRace.iLocationIdx, sets game mode 0 and event
 * 0 and resets it; finally sets mbFirstCreate.
 *
 * @param engine  the UI engine (On Tour cUIState's pEngine)
 * @param owner  the parent state (On Tour pParentState)
 */
cFEStateChallengePopup::cFEStateChallengePopup(cUIEngine* engine, cUIState* owner) : cFEStateNet(engine, owner)
{
    mpEventOptions = (int*)cFEStateChallengePopup_defaultEventOptions;
    mHashName = 0x3F;
    mbChallengeSent = 0;
    mpLBRankedGame = 0;
    cFEStateChallengePopup_raceSetup = 0;
    cRace_DDD0* race = (cRace_DDD0*)cBE_getInterface_Fv(cBE_getBE(), 0);
    cBENewRaceInterface_bIsBamLocation = 1;
    cBENewRaceInterface_newRace.iLocationIdx = 0;
    cBENewRaceInterface_setGameMode_DDD0(race, 0);
    cBENewRaceInterface_setGameEvent_DDD0(race, 0);
    race->reset();
    mbFirstCreate = 1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBENewRaceInterface_setNumberAI(void* iface, int n);
extern "C" void cFEStateChallengePopup_fillRaceTexts(cFEStateChallengePopup* self, cBENewRaceInterface* iface, cUIScreen* screen);
extern "C" void cFEStateChallengePopup_clearChallengeSent(cFEStateChallengePopup* self);
extern "C" void clearOpponentStats(cUIScreen* screen);
extern "C" void LobbyMan_findPlayer(void* self, const char* str);
extern "C" void cFEStateNet_showDisconnectPopup(cFEStateNet* self);
// cFEStateChallengePopup_raceSetup is 8 bytes (config/symbol_addrs.txt); its second word was the separate symbol D_004A4E8C.
extern int cFEStateChallengePopup_raceSetup_w[2] __asm__("cFEStateChallengePopup_raceSetup");
extern char str_240challenge_popup[];
extern char str_MenuChallenge[];



/**
 * Creates the "240challenge_popup" screen and fills it from the current race setup.
 *
 * Calls its slot 32 (cFEStateChallengePopup_publishPresence) first. When the screen is created: plays it, sets the new-race interface's AI
 * count to cFEStateChallengePopup_raceSetup's second word and calls that interface's slot 1, fills the race texts (cFEStateChallengePopup_fillRaceTexts), resets
 * the challenge state (cFEStateChallengePopup_clearChallengeSent), asks LobbyMan about mOpponent (LobbyMan_findPlayer) and runs clearOpponentStats on the
 * screen. Re-selects "MenuChallenge" row 6 except on the first creation (mbFirstCreate, then cleared). Opens the
 * disconnected popup (cFEStateNet_showDisconnectPopup) when LobbyMan's mState is 0.
 */
void cFEStateChallengePopup::onCreateScreen()
{
    publishPresence();
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_240challenge_popup), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
        cBENewRaceInterface* iface = (cBENewRaceInterface*)((char*)cBE_getInterface_Fv(cBE_getBE(), 0));
        cBENewRaceInterface_setNumberAI(iface, cFEStateChallengePopup_raceSetup_w[1]);
        sVEntry<int(void*)>* ivt = (sVEntry<int (void*)>*)VPTR_OF(cBEInterface, iface);
        ivt[1].fn(vthis(iface, ivt[1]));
        this->fillRaceTexts(iface, mpScreen);
        this->clearChallengeSent();
        LobbyMan_findPlayer(LobbyMan_mLobbyMan, (LobbyMan_mLobbyMan->mOpponent.Str));
        clearOpponentStats(mpScreen);
        if (mbFirstCreate == 0) {
            cUIMenu_setSelectedByIndex(cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_MenuChallenge)), 6);
        } else {
            mbFirstCreate = 0;
        }
    }
    if (LobbyMan_mLobbyMan->mState == 0) {
        this->showDisconnectPopup();
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_onGainTransition);
#ifdef SKIP_ASM

/**
 * Prepares the challenge popup as it opens: calls its slot 32 (cFEStateChallengePopup_publishPresence).
 *
 * @return 1 (the transition is done)
 */
bool cFEStateChallengePopup::onGainTransition(int)
{
    publishPresence();
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_onGainFocus);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern "C" void cFEStateChallengePopup_setOptionListBoxes(cFEStateChallengePopup* self, int a1);
extern "C" void cFEStateChallengePopup_setOptionsLocked(cFEStateChallengePopup* self, int a1);
extern char cFEStateChallengePopup_defaultEventOptions[];
extern char D_00441278[];
extern char D_00441288[];
extern char D_00441298[];
extern char D_004412A8[];
extern char D_004412B8[];

/**
 * Refreshes the challenge options when the popup regains focus.
 *
 * Runs the cFEStateNet onGainFocus (cFEStateNet_onGainFocus), shows the network interface's bIsRankedGame in
 * "ListBoxRankedGame" (row ranked ^ 1), picks the event's allowed-options table for mpEventOptions by the event kind
 * newRace.cGameEvent (1 D_00441278, 2 D_00441298, 3 D_00441288, 4 D_004412B8, 5 D_004412A8, else cFEStateChallengePopup_defaultEventOptions), then updates
 * the option widgets for ranked play (cFEStateChallengePopup_setOptionListBoxes) and locks them while mbChallengeSent (cFEStateChallengePopup_setOptionsLocked). The
 * comment above it ("picks the mode title") does not match the code.
 *
 * @param pPrevState  the state that had focus before (On Tour pPrevState)
 */
void cFEStateChallengePopup::onGainFocus(cUIState* pPrevState)
{
    cFEStateNet::onGainFocus(pPrevState);
    cBE_getInterface_Fv(SSXApp->BE, 7);
    cUIListBox_setCurrentEntryByIndex(mpLBRankedGame, cBENetworkInterface_networkOpt.bIsRankedGame ^ 1);
    cBE_getInterface_Fv(cBE_getBE(), 0);
    switch (cBENewRaceInterface_newRace.cGameEvent) {
    case kGAMEEVENT_BIGAIR:
        mpEventOptions = (int*)D_00441288;
        break;
    case kGAMEEVENT_SLOPESTYLE:
        mpEventOptions = (int*)D_00441278;
        break;
    case kGAMEEVENT_SUPERPIPE:
        mpEventOptions = (int*)D_00441298;
        break;
    case kGAMEEVENT_RIVALPOINTS:
        mpEventOptions = (int*)D_004412A8;
        break;
    case kGAMEEVENT_RIVALTIME:
        mpEventOptions = (int*)D_004412B8;
        break;
    case kGAMEEVENT_RACE:
    default:
        mpEventOptions = (int*)cFEStateChallengePopup_defaultEventOptions;
        break;
    }
    setOptionListBoxes(cBENetworkInterface_networkOpt.bIsRankedGame);
    setOptionsLocked(mbChallengeSent);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the challenge popup: just the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateChallengePopup::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Menu events on the challenge popup: reports kONOPTION and kONMISC as handled (0x100), every other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param key  the menu event (On Tour Event)
 * @return 0x100 for kONOPTION and kONMISC, else 0x101
 */
int cFEStateChallengePopup::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 8) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_onWidgetCreate);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" int cUIListBox_addEntryByStringID(void* box, int id, int a2);
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* self, const char* text, int data);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern unsigned char cFEStateChallengePopup_raceSetup_E128[8] __asm__("cFEStateChallengePopup_raceSetup");
extern char str_TextTitle[];
extern char str_TextPlayerName[];
extern char str_TextSelectPeakEvent[];
extern char str_Textselectevent[];
extern char str_PeakLabel[];
extern char str_kT_OVRCMNPeakColon[];
extern char str_CourseLabel[];
extern char str_kT_OVRCMNCourseColon[];
extern char str_EventLabel[];
extern char str_kT_OVRCMNEventColon[];
extern char str_TextRankedGame[];
extern char str_TextSubmit[];
extern char str_kT_CMNSubmit[];
extern char str_TextCancel[];
extern char str_kT_BTNCancel[];
extern char str_ListBoxRankedGame[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];
extern char str_ListBoxCPURiders[];
extern char str_kT_CMNHUDNone[];
extern char str_1_c[];
extern char str_2[];
extern char str_3[];
extern char str_4[];
extern char str_ListBoxPowerUps[];
extern char str_ListBoxMultipliers[];
extern char str_ListBoxPointicons[];
extern char str_MenuChallenge[];

static inline int IsHash1AE128(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the challenge popup's widgets as the screen creates them.
 *
 * "TextTitle", "TextSelectPeakEvent" and "TextRankedGame" are made visible (slot 9, setVisible); "TextPlayerName"
 * shows LobbyMan's mOpponent; "Textselectevent" gets id 7 (setUseStaticColour(1)); the peak, course and event labels
 * get their "kT_OVRCMN..." texts. "TextSubmit" ("kT_CMNSubmit") gets id 9 and "TextCancel" ("kT_BTNCancel") id 10.
 * The list boxes are filled and kept: "ListBoxRankedGame" (yes 1 / no 0) mpLBRankedGame, "ListBoxCPURiders" (none,
 * 1-4, set to cFEStateChallengePopup_raceSetup's fifth byte) mpLBCPURiders, "ListBoxPowerUps", "ListBoxMultipliers" and "ListBoxPointicons"
 * (yes 0 / no 1) in their members. "MenuChallenge" gets attribute bit 7.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateChallengePopup::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* item = (cUIText*)pWidget;
    if (IsHash1AE128(item->mHashName, str_TextTitle)) {
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, str_TextPlayerName)) {
        cUIText_setAsciiString(item, (LobbyMan_mLobbyMan->mOpponent.Str));
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, str_TextSelectPeakEvent)) {
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, str_Textselectevent)) {
        item->mMiscData = 7;
        item->setUseStaticColour(1);
    } else if (IsHash1AE128(item->mHashName, str_PeakLabel)) {
        cUIText_setUnicodeStringByID(item, GetHashValue32(str_kT_OVRCMNPeakColon));
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, str_CourseLabel)) {
        cUIText_setUnicodeStringByID(item, GetHashValue32(str_kT_OVRCMNCourseColon));
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, str_EventLabel)) {
        cUIText_setUnicodeStringByID(item, GetHashValue32(str_kT_OVRCMNEventColon));
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, str_TextRankedGame)) {
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, str_TextSubmit)) {
        cUIText_setUnicodeStringByID(item, GetHashValue32(str_kT_CMNSubmit));
        item->mMiscData = 9;
        item->setUseStaticColour(1);
        item->setVisible(1);
        item->setUseStaticColour(1);
    } else if (IsHash1AE128(item->mHashName, str_TextCancel)) {
        cUIText_setUnicodeStringByID(item, GetHashValue32(str_kT_BTNCancel));
        item->mMiscData = 10;
        item->setVisible(1);
    } else if (IsHash1AE128(item->mHashName, str_ListBoxRankedGame)) {
        cUIListBox_addEntryByStringID(item, GetHashValue32(str_kT_CMNYes), 1);
        cUIListBox_addEntryByStringID(item, GetHashValue32(str_kT_CMNNo), 0);
        item->setVisible(1);
        ((cUIListBox*)item)->setUseStaticColour(1);
        mpLBRankedGame = (cUIListBox*)item;
    } else if (IsHash1AE128(item->mHashName, str_ListBoxCPURiders)) {
        cUIListBox_addEntryByStringID(item, GetHashValue32(str_kT_CMNHUDNone), 0);
        cUIListBox_addEntryByAsciiString(item, str_1_c, 1);
        cUIListBox_addEntryByAsciiString(item, str_2, 2);
        cUIListBox_addEntryByAsciiString(item, str_3, 3);
        cUIListBox_addEntryByAsciiString(item, str_4, 4);
        item->setVisible(1);
        ((cUIListBox*)item)->setUseStaticColour(1);
        mpLBCPURiders = (cUIListBox*)item;
        cUIListBox_setCurrentEntryByIndex(item, cFEStateChallengePopup_raceSetup_E128[4]);
    } else if (IsHash1AE128(item->mHashName, str_ListBoxPowerUps)) {
        cUIListBox_addEntryByStringID(item, GetHashValue32(str_kT_CMNYes), 0);
        cUIListBox_addEntryByStringID(item, GetHashValue32(str_kT_CMNNo), 1);
        item->setVisible(1);
        ((cUIListBox*)item)->setUseStaticColour(1);
        mpLBPowerUps = (cUIListBox*)item;
    } else if (IsHash1AE128(item->mHashName, str_ListBoxMultipliers)) {
        cUIListBox_addEntryByStringID(item, GetHashValue32(str_kT_CMNYes), 0);
        cUIListBox_addEntryByStringID(item, GetHashValue32(str_kT_CMNNo), 1);
        item->setVisible(1);
        ((cUIListBox*)item)->setUseStaticColour(1);
        mpLBMultipliers = (cUIListBox*)item;
    } else if (IsHash1AE128(item->mHashName, str_ListBoxPointicons)) {
        cUIListBox_addEntryByStringID(item, GetHashValue32(str_kT_CMNYes), 0);
        cUIListBox_addEntryByStringID(item, GetHashValue32(str_kT_CMNNo), 1);
        item->setVisible(1);
        ((cUIListBox*)item)->setUseStaticColour(1);
        mpLBPointIcons = (cUIListBox*)item;
    } else if (IsHash1AE128(item->mHashName, str_MenuChallenge)) {
        item->mAttr.mWrap = true;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_applyRaceOptions);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBENewRaceInterface_setNumberAI(void* iface, int n);
extern "C" int cUIListBox_getCurrentEntryData(void* a);



// The race-option word 6 of cBERules_mRules: bits 6-8 are the challenge's "no icon" rules (the popup's yes/no lists
// store 0 for yes). Names ours, after On Tour's cBERules accessors [O] getNoIconMultiplier / getNoIconPoints /
// getNoIconPowerUp.
/**
 * Copies the challenge popup's option list boxes into the race setup.
 *
 * Only with a screen. mpLBRankedGame's value (non-zero) goes to the network interface's ranked flag (cBENetworkInterface_networkOpt.bIsRankedGame,
 * bIsRankedGame), followed by that interface's vtable entry 1. mpLBMultipliers, mpLBPointIcons and mpLBPowerUps go to
 * bits 6, 7 and 8 of the race-option word at cBERules_mRules + 0x18; mpLBCPURiders becomes the new-race interface's AI count
 * (cBENewRaceInterface_setNumberAI), followed by its vtable entry 1. Called from cFEStateChallengePopup_onWidgetEvent.
 */
void cFEStateChallengePopup::applyRaceOptions()
{
    if (mpScreen != 0) {
        cBEInterface* iface = cBE_getInterface_Fv(SSXApp->BE, 7);
        cBENetworkInterface_networkOpt.bIsRankedGame = cUIListBox_getCurrentEntryData(mpLBRankedGame) != 0;
        iface->submit();
        int multipliers = cUIListBox_getCurrentEntryData(mpLBMultipliers);
        tBERuleOptionDB* rules = &cBERules_mRules;
        rules->MyRules.NoIconMultiplier = multipliers;
        rules->MyRules.NoIconPowerUp = cUIListBox_getCurrentEntryData(mpLBPowerUps);
        rules->MyRules.NoIconPoints = cUIListBox_getCurrentEntryData(mpLBPointIcons);
        cBEInterface* nr = cBE_getInterface_Fv(cBE_getBE(), 0);
        cBENewRaceInterface_setNumberAI(nr, cUIListBox_getCurrentEntryData(mpLBCPURiders));
        sVEntry<int(void*)>* nvt = (sVEntry<int(void*)>*)VPTR_OF(cBEInterface, nr);
        nvt[1].fn(vthis(nr, nvt[1]));
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_onWidgetEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int cBENewRaceInterface_setNumberAI_E7A0(void* iface, int n) __asm__("cBENewRaceInterface_setNumberAI");
extern "C" void cFEStateChallengePopup_applyRaceOptions_E7A0(void* self) __asm__("cFEStateChallengePopup_applyRaceOptions");
extern "C" void cFEStateChallengePopup_setChallengeSent_E7A0(void* self) __asm__("cFEStateChallengePopup_setChallengeSent");
extern "C" int cUIListBox_getCurrentEntryData_E7A0(void* item) __asm__("cUIListBox_getCurrentEntryData");
extern "C" void LobbyMan_challengePlayer_E7A0(void* self, char* a1, int a2) __asm__("LobbyMan_challengePlayer");
extern "C" void LobbyMan_cancelChallenge_E7A0(void* self, int a1, int a2) __asm__("LobbyMan_cancelChallenge");
extern "C" void cUIStateStack_popToFloor_E7A0(void* list) __asm__("cUIStateStack_popToFloor");
extern "C" void* cFEStateEventSelect_cFEStateEventSelect1_E7A0(void* mem, cUIEngine* a1,
        int a2) __asm__("cFEStateEventSelect_cFEStateEventSelect1");
extern "C" void cUIStateStack_pushSpecial_E7A0(void* stack, void* state, int a2, int a3) __asm__("cUIStateStack_pushSpecial");
extern "C" void cFEStateChallengePopup_setOptionListBoxes_E7A0(void* self, int on) __asm__("cFEStateChallengePopup_setOptionListBoxes");
extern "C" void cFEStateChallengePopup_setOptionsLocked_E7A0(void* self, int v) __asm__("cFEStateChallengePopup_setOptionsLocked");
extern "C" void cFEStateChallengePopup_showListBoxArrows_E7A0(void* self, void* item, int on) __asm__("cFEStateChallengePopup_showListBoxArrows");
extern int cUITemplate_MAP_mPeak;
extern int cUITemplate_MAP_mMapStyle;
extern int cUITemplate_MAP_mMapFEStart;
extern char str_cFEStateEventSelect[];




/**
 * Handles the challenge popup's widgets: event selection, sending or cancelling the challenge and the option boxes.
 *
 * A null widget is ignored. kONNEXT by id: 7 saves the options (cFEStateChallengePopup_applyRaceOptions), sets cUITemplate_MAP_mPeak, clears
 * cUITemplate_MAP_mMapStyle / cUITemplate_MAP_mMapFEStart and pushes a cFEStateEventSelect (mode 1); 9 (submit), unless mbChallengeSent, saves the
 * options, marks the challenge sent (cFEStateChallengePopup_setChallengeSent), stores the ranked flag in the network options, sets the race
 * options (all on with no AI riders when ranked, else from the multiplier, power-up, point-icon and CPU-rider boxes)
 * and sends the challenge to mOpponent (LobbyMan_challengePlayer); 10 cancels a sent challenge (LobbyMan_cancelChallenge(0, 1)) and pops
 * the popup (cUIStateStack_popToFloor). kONPREV cancels (LobbyMan_cancelChallenge(0, mbChallengeSent)) and pops. kONCHANGE (a list
 * box changed) applies that box's value at once; kONGAINFOCUS and kONLOSEFOCUS call cFEStateChallengePopup_showListBoxArrows with 1 / 0; kONOPTION
 * is ignored; the rest go to the cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateChallengePopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (((void*)pWidget) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
        switch (pWidget->mMiscData) {
        case 7: {
            cFEStateChallengePopup_applyRaceOptions_E7A0((this));
            cUITemplate_MAP_mPeak = 1;
            cUITemplate_MAP_mMapStyle = 0;
            cUITemplate_MAP_mMapFEStart = 0;
            cFEStateEventSelect* popup = (cFEStateEventSelect*)cFEStateEventSelect_cFEStateEventSelect1_E7A0(
                    cMemMan_alloc(828, str_cFEStateEventSelect, 0x100, 0), mpEngine, 1);
            popup->mAttrState = (popup->mAttrState & ~0x3F00) | 0x100;
            cUIStateStack_pushSpecial_E7A0(&mpEngine->mStateStack, popup, 0, 0);
            break;
        }
        case 9: {
            if (mbChallengeSent) {
                break;
            }
            cFEStateChallengePopup_applyRaceOptions_E7A0((this));
            cFEStateChallengePopup_setChallengeSent_E7A0((this));
            cBEInterface* opts = cBE_getInterface_Fv(SSXApp->BE, 7);
            cBENetworkInterface_networkOpt.bIsRankedGame = cUIListBox_getCurrentEntryData_E7A0(mpLBRankedGame) != 0;
            opts->submit();
            if (cUIListBox_getCurrentEntryData_E7A0(mpLBRankedGame)) {
                cBERules_mRules.MyRules.NoIconMultiplier = 1;
                cBERules_mRules.MyRules.NoIconPoints = 1;
                cBERules_mRules.MyRules.NoIconPowerUp = 1;
                cBEInterface* race = cBE_getInterface_Fv(cBE_getBE(), 0);
                cBENewRaceInterface_setNumberAI_E7A0(race, 0);
                race->submit();
            } else {
                cBERules_mRules.MyRules.NoIconMultiplier = cUIListBox_getCurrentEntryData_E7A0(mpLBMultipliers);
                cBERules_mRules.MyRules.NoIconPowerUp = cUIListBox_getCurrentEntryData_E7A0(mpLBPowerUps);
                cBERules_mRules.MyRules.NoIconPoints = cUIListBox_getCurrentEntryData_E7A0(mpLBPointIcons);
                cBEInterface* race = cBE_getInterface_Fv(cBE_getBE(), 0);
                cBENewRaceInterface_setNumberAI_E7A0(race, cUIListBox_getCurrentEntryData_E7A0(mpLBCPURiders));
                race->submit();
            }
            LobbyMan_challengePlayer_E7A0(LobbyMan_mLobbyMan, (LobbyMan_mLobbyMan->mOpponent.Str), mCurrentCtrl);
            break;
        }
        case 10:
            if (mbChallengeSent) {
                LobbyMan_cancelChallenge_E7A0(LobbyMan_mLobbyMan, 0, 1);
            }
            cUIStateStack_popToFloor_E7A0(&mpEngine->mStateStack);
            break;
        }
        break;
    case cUIState::kONPREV:
        LobbyMan_cancelChallenge_E7A0(LobbyMan_mLobbyMan, 0, mbChallengeSent);
        cUIStateStack_popToFloor_E7A0(&mpEngine->mStateStack);
        break;
    case cUIState::kONCHANGE:
        if (((void*)pWidget) == (void*)mpLBRankedGame) {
            cBEInterface* opts = cBE_getInterface_Fv(SSXApp->BE, 7);
            cBENetworkInterface_networkOpt.bIsRankedGame = cUIListBox_getCurrentEntryData_E7A0(mpLBRankedGame) != 0;
            opts->submit();
            cFEStateChallengePopup_setOptionListBoxes_E7A0((this), cUIListBox_getCurrentEntryData_E7A0(mpLBRankedGame) != 0);
            cFEStateChallengePopup_setOptionsLocked_E7A0((this), mbChallengeSent);
        } else if (((void*)pWidget) == (void*)mpLBMultipliers) {
            cBERules_mRules.MyRules.NoIconMultiplier = cUIListBox_getCurrentEntryData_E7A0(pWidget);
        } else if (((void*)pWidget) == (void*)mpLBPowerUps) {
            cBERules_mRules.MyRules.NoIconPowerUp = cUIListBox_getCurrentEntryData_E7A0(pWidget);
        } else if (((void*)pWidget) == (void*)mpLBPointIcons) {
            cBERules_mRules.MyRules.NoIconPoints = cUIListBox_getCurrentEntryData_E7A0(pWidget);
        } else if (((void*)pWidget) == (void*)mpLBCPURiders) {
            cBEInterface* race = cBE_getInterface_Fv(cBE_getBE(), 0);
            cBENewRaceInterface_setNumberAI_E7A0(race, cUIListBox_getCurrentEntryData_E7A0(mpLBCPURiders));
            cFEStateChallengePopup_raceSetup_w[1] = cUIListBox_getCurrentEntryData_E7A0(mpLBCPURiders);
            race->submit();
        }
        break;
    case cUIState::kONGAINFOCUS:
        cFEStateChallengePopup_showListBoxArrows_E7A0((this), pWidget, 1);
        break;
    case cUIState::kONLOSEFOCUS:
        cFEStateChallengePopup_showListBoxArrows_E7A0((this), pWidget, 0);
        break;
    case cUIState::kONOPTION:
        break;
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_publishPresence);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_setPresence(void* self, int a1, int a2, int a3, int a4, int a5);

/**
 * Sets the player's EA Messenger presence to "Challenging" LobbyMan's mOpponent.
 *
 * cFEStateChallengePopup's vtable entry 32 (cFEStateNet's presence refresh). Gets BuddyMan (created or reconnected on
 * demand) and calls BuddyMan_setPresence(BuddyMan, 1, 7, mOpponent, 0, 0).
 */
extern "C" void cFEStateChallengePopup_publishPresence()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    BuddyMan_mBuddyMan->setPresence(1, 7, LobbyMan_mLobbyMan->mOpponent.Str, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_setOptionsLocked);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern char str_PairRankedGame[];
extern char str_PairNumCPURiders[];
extern char str_PairPowerUps[];
extern char str_PairMultipliers[];
extern char str_PairPointIcons[];
extern char str_Textselectevent[];



/**
 * Locks or unlocks the challenge option widgets (vtable entry 8, setStatic) while a challenge is pending.
 *
 * Only with a screen. Sets the static flag to @p on for "PairRankedGame", mpLBRankedGame, "Textselectevent" and each
 * option's pair and list box ("PairNumCPURiders"/mpLBCPURiders, "PairPowerUps"/mpLBPowerUps,
 * "PairMultipliers"/mpLBMultipliers, "PairPointIcons"/mpLBPointIcons). When unlocking, an option the event does not
 * allow (mpEventOptions [0] CPU riders, [1] power-ups, [3] multipliers, [2] point icons is 0), or any of them in a
 * ranked game (cBENetworkInterface_networkOpt.bIsRankedGame), is set static again right away.
 *
 * @param on  1 to lock (challenge sent), 0 to unlock
 */
void cFEStateChallengePopup::setOptionsLocked(int on)
{
    if (mpScreen == 0) {
        return;
    }
    cBE_getInterface_Fv(SSXApp->BE, 7);
    int locked = cBENetworkInterface_networkOpt.bIsRankedGame;
    cUIThing* widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_PairRankedGame));
    if (widget != 0) {
        widget->setStatic(on);
    }
    widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_PairNumCPURiders));
    if (widget != 0) {
        mpLBCPURiders->setStatic(on);
        widget->setStatic(on);
        if (on == 0) {
            {
            sVEntry<void(void*, int)>* vt = (sVEntry<void(void*, int)>*)VPTR_OF(cListNode, widget);
            void (**pf)(void*, int) = &vt[8].fn;
            (*pf)(vthis(widget, vt[8]), mpEventOptions[0] == 0 || locked != 0);
        }
            {
            sVEntry<void(void*, int)>* vt = (sVEntry<void(void*, int)>*)VPTR_OF(cListNode, mpLBCPURiders);
            void (**pf)(void*, int) = &vt[8].fn;
            (*pf)(vthis(mpLBCPURiders, vt[8]), mpEventOptions[0] == 0 || locked != 0);
        }
        }
    }
    widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_PairPowerUps));
    if (widget != 0) {
        widget->setStatic(on);
        mpLBPowerUps->setStatic(on);
        if (on == 0) {
            {
            sVEntry<void(void*, int)>* vt = (sVEntry<void(void*, int)>*)VPTR_OF(cListNode, mpLBPowerUps);
            void (**pf)(void*, int) = &vt[8].fn;
            (*pf)(vthis(mpLBPowerUps, vt[8]), mpEventOptions[1] == 0 || locked != 0);
        }
            {
            sVEntry<void(void*, int)>* vt = (sVEntry<void(void*, int)>*)VPTR_OF(cListNode, widget);
            void (**pf)(void*, int) = &vt[8].fn;
            (*pf)(vthis(widget, vt[8]), mpEventOptions[1] == 0 || locked != 0);
        }
        }
    }
    widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_PairMultipliers));
    if (widget != 0) {
        widget->setStatic(on);
        mpLBMultipliers->setStatic(on);
        if (on == 0) {
            {
            sVEntry<void(void*, int)>* vt = (sVEntry<void(void*, int)>*)VPTR_OF(cListNode, mpLBMultipliers);
            void (**pf)(void*, int) = &vt[8].fn;
            (*pf)(vthis(mpLBMultipliers, vt[8]), mpEventOptions[3] == 0 || locked != 0);
        }
            {
            sVEntry<void(void*, int)>* vt = (sVEntry<void(void*, int)>*)VPTR_OF(cListNode, widget);
            void (**pf)(void*, int) = &vt[8].fn;
            (*pf)(vthis(widget, vt[8]), mpEventOptions[3] == 0 || locked != 0);
        }
        }
    }
    widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_PairPointIcons));
    if (widget != 0) {
        widget->setStatic(on);
        mpLBPointIcons->setStatic(on);
        if (on == 0) {
            {
            sVEntry<void(void*, int)>* vt = (sVEntry<void(void*, int)>*)VPTR_OF(cListNode, mpLBPointIcons);
            void (**pf)(void*, int) = &vt[8].fn;
            (*pf)(vthis(mpLBPointIcons, vt[8]), mpEventOptions[2] == 0 || locked != 0);
        }
            {
            sVEntry<void(void*, int)>* vt = (sVEntry<void(void*, int)>*)VPTR_OF(cListNode, widget);
            void (**pf)(void*, int) = &vt[8].fn;
            (*pf)(vthis(widget, vt[8]), mpEventOptions[2] == 0 || locked != 0);
        }
        }
    }
    widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Textselectevent));
    if (widget != 0) {
        widget->setStatic(on);
    }
    mpLBRankedGame->setStatic(on);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_setOptionListBoxes);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// cFEStateChallengePopup_raceSetup is 8 bytes; the byte read is its second word's low byte (+4).
extern unsigned char cFEStateChallengePopup_raceSetup_AF098[8] __asm__("cFEStateChallengePopup_raceSetup");
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);

/**
 * Sets the challenge option list boxes from the current race options, or to their defaults.
 *
 * With @p all: power-ups, multipliers and point icons to entry 1 and CPU riders to entry 0. Otherwise each of
 * power-ups, multipliers and point icons shows its bit (8, 6, 7) of the race-option word D_005308D0 when mpEventOptions
 * allows it ([1], [3], [2]), else entry 1. CPU riders: when an event is set (newRace.cGameEvent) the new-race AI
 * count is set to 0 (then the interface's vtable entry 1) and the list shows 0; otherwise it shows the count saved in
 * cFEStateChallengePopup_raceSetup's second word (its low byte).
 *
 * @param all  non-zero to reset to the defaults
 */
void cFEStateChallengePopup::setOptionListBoxes(int all)
{
    cBEInterface* iface = cBE_getInterface_Fv(cBE_getBE(), 0);
    if (all) {
        cUIListBox_setCurrentEntryByIndex(mpLBPowerUps, 1);
        cUIListBox_setCurrentEntryByIndex(mpLBMultipliers, 1);
        cUIListBox_setCurrentEntryByIndex(mpLBPointIcons, 1);
        cUIListBox_setCurrentEntryByIndex(mpLBCPURiders, 0);
        return;
    }
    if (mpEventOptions[1] != 0) {
        cUIListBox_setCurrentEntryByIndex(mpLBPowerUps, (cBERules_mRules.MyRules.Flags >> 8) & 1);
    } else {
        cUIListBox_setCurrentEntryByIndex(mpLBPowerUps, 1);
    }
    if (mpEventOptions[3] != 0) {
        cUIListBox_setCurrentEntryByIndex(mpLBMultipliers, (cBERules_mRules.MyRules.Flags >> 6) & 1);
    } else {
        cUIListBox_setCurrentEntryByIndex(mpLBMultipliers, 1);
    }
    if (mpEventOptions[2] != 0) {
        int pointIconsBits = cBERules_mRules.MyRules.Flags >> 7;
        cUIListBox_setCurrentEntryByIndex(mpLBPointIcons, pointIconsBits & 1);
    } else {
        cUIListBox_setCurrentEntryByIndex(mpLBPointIcons, 1);
    }
    if (cBENewRaceInterface_newRace.cGameEvent != 0) {
        cBENewRaceInterface_setNumberAI(iface, 0);
        sVEntry<int(void*)>* ivt = (sVEntry<int(void*)>*)VPTR_OF(cBEInterface, iface);
        ivt[1].fn(vthis(iface, ivt[1]));
        cUIListBox_setCurrentEntryByIndex(mpLBCPURiders, 0);
    } else {
        cUIListBox_setCurrentEntryByIndex(mpLBCPURiders, cFEStateChallengePopup_raceSetup_AF098[4]);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_showListBoxArrows);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern char str_ListBoxRankedGame[];
extern char str_ListBoxCPURiders[];
extern char str_ListBoxPowerUps[];
extern char str_ListBoxMultipliers[];
extern char str_ListBoxPointicons[];
extern char str_InformRight1[];
extern char str_InformLeft1[];
extern char str_InformRight2[];
extern char str_InformLeft2[];
extern char str_InformRight3[];
extern char str_InformLeft3[];
extern char str_InformRight4[];
extern char str_InformLeft4[];
extern char str_InformRight5[];
extern char str_InformLeft5[];

static inline int IsHash1AF208(int id, char* name) { return id == GetHashValue32(name); }

static inline cUIThing* Get1AF208(cUIState* self, char* name)
{
    return (cUIThing*)cUIScreen_getObjectByHashName(self->mpScreen, GetHashValue32(name));
}

/**
 * Shows or hides the left/right arrows ("InformLeftN" / "InformRightN") beside a challenge option list box.
 *
 * Picks N from the list box's hash name: ListBoxRankedGame 1, ListBoxCPURiders 2, ListBoxPowerUps 3, ListBoxMultipliers
 * 4, ListBoxPointicons 5; other widgets do nothing. Uses vtable entry 9 (setVisible) on each arrow found.
 *
 * @param item  the list box (null is ignored)
 * @param on  1 to show, 0 to hide
 */
void cFEStateChallengePopup::showListBoxArrows(cUIText* item, int on)
{
    if (item == 0) {
        return;
    }
    cUIThing* rightArrow = 0;
    cUIThing* leftArrow = 0;
    if (IsHash1AF208(item->mHashName, str_ListBoxRankedGame)) {
        rightArrow = Get1AF208(this, str_InformRight1);
        leftArrow = Get1AF208(this, str_InformLeft1);
    } else if (IsHash1AF208(item->mHashName, str_ListBoxCPURiders)) {
        rightArrow = Get1AF208(this, str_InformRight2);
        leftArrow = Get1AF208(this, str_InformLeft2);
    } else if (IsHash1AF208(item->mHashName, str_ListBoxPowerUps)) {
        rightArrow = Get1AF208(this, str_InformRight3);
        leftArrow = Get1AF208(this, str_InformLeft3);
    } else if (IsHash1AF208(item->mHashName, str_ListBoxMultipliers)) {
        rightArrow = Get1AF208(this, str_InformRight4);
        leftArrow = Get1AF208(this, str_InformLeft4);
    } else if (IsHash1AF208(item->mHashName, str_ListBoxPointicons)) {
        rightArrow = Get1AF208(this, str_InformRight5);
        leftArrow = Get1AF208(this, str_InformLeft5);
    }
    if (rightArrow != 0) {
        rightArrow->setVisible(on);
    }
    if (leftArrow != 0) {
        leftArrow->setVisible(on);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_onErrorPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" int cUIStateStack_popToState(void* p);

/**
 * Handles the challenge popup's error popup (id 2101): OK or back closes every popup on the state stack.
 *
 * cFEStateChallengePopup's own virtual, slot 33 (cFEStateChallengePopup_onPopupEvent sends it popup 2101,
 * cFEStateNet_showChallengeErrorPopup's error popup). On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it calls
 * cUIStateStack_popToState on the engine's state stack, which marks the stack's popups for removal (this state
 * included); other events go to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateChallengePopup::onErrorPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cUIStateStack_popToState(&mpEngine->mStateStack);
        return;
    }
    cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, event);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_onPopupEvent);
#ifdef SKIP_ASM

extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

/**
 * Hands a popup's event on the challenge popup to its slot 33 (cFEStateChallengePopup_onErrorPopupEvent) for popup id 0x835.
 *
 * Any other popup goes to the cFEStateNet handler (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateChallengePopup::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    if (pPopup->miMiscData == 2101) {
        onErrorPopupEvent(pPopup, Event);
    } else {
        cFEStateNet_onPopupEvent(this, pPopup, Event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_onNetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect(cFEStateOnlineCharacterSelect* self,
        cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateChallengePopup_clearChallengeSent(cFEStateChallengePopup* self);
extern "C" void cFEStateNet_showChallengeErrorPopup(cFEStateNet* self, int err);
extern "C" void cFEStateNet_showWaitPlayerPopup(cFEStateNet* self);
extern "C" void showOpponentStats(cUIScreen* screen, online_FindPlayerEvent* msg);
extern "C" void showOpponentConnection(cUIScreen* self, online_PingEvent* a1);
extern const char str_cFEStateOnlineCharacterSelect[];

/**
 * Handles online events on the challenge popup (cFEStateChallengePopup's vtable entry 31).
 *
 * 243 (challenge accepted) pushes a new cFEStateOnlineCharacterSelect. 237, 238, 240, 241, 242, 268, 274 and 275 unlock
 * the options (cFEStateChallengePopup_clearChallengeSent) and show the error popup cFEStateNet_showChallengeErrorPopup. 272 shows the wait-for-player popup
 * (cFEStateNet_showWaitPlayerPopup). 227 fills the opponent's stats (showOpponentStats) and kNetEvent_Ping the connection meter
 * (showOpponentConnection). 239 is ignored; anything else goes to cFEStateNet_onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 * @return 0, or cFEStateNet_onNetEvent's result
 */
int cFEStateChallengePopup::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    case 243:
        cFEStateNet_pushState(((cFEStateNet*)this),
                cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect((cFEStateOnlineCharacterSelect*)cMemMan_alloc(1764, str_cFEStateOnlineCharacterSelect, 0x100, 0), mpEngine));
        break;
    case 237: case 238: case 0xF0: case 241: case 242: case 268: case 274: case 275:
        clearChallengeSent();
        this->showChallengeErrorPopup(msgId);
        break;
    case 272:
        this->showWaitPlayerPopup();
        break;
    case 227:
        showOpponentStats(mpScreen, (online_FindPlayerEvent*)data);
        break;
    case kNetEvent_Ping:
        showOpponentConnection(mpScreen, (online_PingEvent*)((void*)data));
        break;
    default:
        return cFEStateNet::onNetEvent(msgId, data);
    case 239:
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_setChallengeSent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);
extern "C" void cFEStateChallengePopup_setOptionsLocked(cFEStateChallengePopup* self, int a1);
extern "C" void sprintf1(void* str, int a1, char* buf);
extern "C" void cUIText_setUnicodeString(cUIText* text, char* str);
extern char str_staticTextSetchallenge[];
extern char str_kT_240WaitingChallenge[];
extern char str_TextSubmit[];
extern char str_MenuChallenge[];



/**
 * Marks the challenge as sent: sets mbChallengeSent, shows "waiting for <opponent>" and locks the options.
 *
 * When "staticTextSetchallenge" exists: formats "kT_240WaitingChallenge" (looked up through SSXApp->FELocale's vtable
 * entry 4) with LobbyMan_mLobbyMan->mOpponent into it, sets "TextSubmit" static (not null-checked), selects row 7 of
 * "MenuChallenge" and locks the options (setOptionsLocked(1)).
 */
void cFEStateChallengePopup::setChallengeSent()
{
    char buf[0x400];
    mbChallengeSent = 1;
    cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_staticTextSetchallenge));
    if (text != 0) {
        char* name = LobbyMan_mLobbyMan->mOpponent.Str;
        cFELocale* locale = SSXApp->FELocale;
        sVEntry<int(void* self, int hash)>* vt = (sVEntry<int(void* self, int hash)>*)VPTR_OF(cUILocaleInterface, locale);
        void* obj = vthis(locale, vt[4]);
        sprintf1(buf, vt[4].fn(obj, GetHashValue32(str_kT_240WaitingChallenge)), name);
        cUIText_setUnicodeString(text, buf);
        cUIText* submitText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextSubmit));
        submitText->setStatic(1);
        cUIMenu_setSelectedByIndex(cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_MenuChallenge)), 7);
        setOptionsLocked(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_clearChallengeSent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" void cFEStateChallengePopup_setOptionsLocked(cFEStateChallengePopup* self, int a1);
extern char str_staticTextSetchallenge[];
extern char str_kT_241SetChallengeOptions[];
extern char str_TextSubmit[];

/**
 * Resets the challenge to not sent: clears mbChallengeSent, restores the prompt and unlocks the options.
 *
 * When "staticTextSetchallenge" exists: shows "kT_241SetChallengeOptions" in it, clears "TextSubmit"'s static flag (not
 * null-checked) and unlocks the options (cFEStateChallengePopup_setOptionsLocked(self, 0)).
 */
void cFEStateChallengePopup::clearChallengeSent()
{
    mbChallengeSent = 0;
    cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_staticTextSetchallenge));
    if (text != 0) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_241SetChallengeOptions));
        ((cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextSubmit)))->setStatic(0);
        setOptionsLocked(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengePopup_fillRaceTexts);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBENewRaceInterface_setNumberAI(void* iface, int n);
extern "C" int cBENewRaceInterface_getLocationPeak1(void* track);
extern "C" const char* cBENewRaceInterface_getEventName(void* track);
extern "C" const char* cBENewRaceInterface_getLocationName1(void* track);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_TextPeak[];
extern char str_TextEvent[];
extern char str_TextCourse[];
extern char str_sp[];
extern char str_1_c[];
extern char str_2[];
extern char str_3[];

class cRaceIface_001AF728 {
public:
    int f0;
    int f4;
    int f8;
    // vptr at 0xC
    virtual int submit();
};

/**
 * Fills the challenge popup's race texts: peak number, event name and course name.
 *
 * Each is " " when @p iface is null. "TextPeak" shows "1".."3" from cBENewRaceInterface_getLocationPeak1 (the course's location record);
 * "TextEvent" shows cBENewRaceInterface_getEventName (the cGameEvent record), and when an event is set it first forces the AI count to 0
 * (setNumberAI, vtable entry 1), selects entry 0 of mpLBCPURiders and makes it static; "TextCourse" shows
 * cBENewRaceInterface_getLocationName1. The three callees ignore their argument and read the new-race interface's globals. The widgets are not
 * null-checked.
 *
 * @param iface  the new-race interface (only tested for null)
 * @param screen  the screen to fill (null: nothing)
 */
void cFEStateChallengePopup::fillRaceTexts(cBENewRaceInterface* iface, cUIScreen* screen)
{
    if (((void*)screen) == 0) {
        return;
    }
    cUIText* uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextPeak));
    if (((void*)iface) == 0) {
        cUIText_setAsciiString(uiText, str_sp);
    } else {
        switch (cBENewRaceInterface_getLocationPeak1(iface)) {
        case kPEAK_1:
            cUIText_setAsciiString(uiText, str_1_c);
            break;
        case kPEAK_2:
            cUIText_setAsciiString(uiText, str_2);
            break;
        case kPEAK_3:
            cUIText_setAsciiString(uiText, str_3);
            break;
        }
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextEvent));
    if (((void*)iface) == 0) {
        cUIText_setAsciiString(uiText, str_sp);
    } else {
        if (cBENewRaceInterface_newRace.cGameEvent != 0) {
            cRaceIface_001AF728* iface = (cRaceIface_001AF728*)cBE_getInterface_Fv(cBE_getBE(), 0);
            cBENewRaceInterface_setNumberAI(iface, 0);
            iface->submit();
            cUIListBox_setCurrentEntryByIndex(mpLBCPURiders, 0);
            ((cUIThing*)mpLBCPURiders)->setStatic(1);
        }
        cUIText_setAsciiString(uiText, cBENewRaceInterface_getEventName(iface));
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextCourse));
    if (((void*)iface) == 0) {
        cUIText_setAsciiString(uiText, str_sp);
    } else {
        cUIText_setAsciiString(uiText, cBENewRaceInterface_getLocationName1(iface));
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", clearOpponentStats);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern char str_sp[];
extern char str_TextPlayerName[];
extern char str_TextPlayerRank[];
extern char str_TextNumGames[];
extern char str_TextPlayerWinsRatio[];
extern char str_TextPlayerDisconnects[];
extern char str_TextPlayerConQuality[];

static inline void Clear1AF930(void* screen, char* name)
{
    cUIText* uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(name));
    if (uiText != 0) {
        cUIText_setAsciiString(uiText, str_sp);
    }
}

/**
 * Blanks the opponent stats texts on a challenge screen.
 *
 * Sets "TextPlayerName", "TextPlayerRank", "TextNumGames", "TextPlayerWinsRatio", "TextPlayerDisconnects" and
 * "TextPlayerConQuality" to " " (those that exist).
 *
 * @param screen  the screen (null: nothing)
 */
extern "C" void clearOpponentStats(cUIScreen* screen)
{
    if (((void*)screen) != 0) {
        Clear1AF930(screen, str_TextPlayerName);
        Clear1AF930(screen, str_TextPlayerRank);
        Clear1AF930(screen, str_TextNumGames);
        Clear1AF930(screen, str_TextPlayerWinsRatio);
        Clear1AF930(screen, str_TextPlayerDisconnects);
        Clear1AF930(screen, str_TextPlayerConQuality);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", showOpponentStats);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
// PORT: usprintf is a varargs formatter (buf, fmt, ...); the unit declares a 3-arg view
extern "C" void usprintf_1AFA60(char* buf, const char* fmt, ...) __asm__("usprintf");
extern "C" void cUIText_setUnicodeString(cUIText* text, char* str);
// PORT: SN soft-float float->double helper called by name
extern "C" double fptodp(float f);
extern "C" void LobbyMan_pingPlayer(void* self, const char* str, int a2);
extern char str_TextPlayerName[];
extern char str_TextPlayerRank[];
extern char str_TextNumGames[];
extern char str_TextPlayerWinsRatio[];
extern char str_TextPlayerDisconnects[];
extern char str_kT_OVRCMNRanking[];
extern char str_kT_CMNGamesPlayed[];
extern char str_kT_CMNWinRatio[];
extern char str_pct_s_pct_d_pct_d_pct_02_2fpct_pct[];
extern char str_kT_CMNDisconnects[];
extern char str_pct_s_pct_d_b[];

struct sVEntry_001AFA60 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc1AFA60(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001AFA60* vt = (sVEntry_001AFA60*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}



/**
 * Shows the opponent's stats from a find-player event (type 227) and pings the opponent.
 *
 * Copies the event's 20-byte stats record (+0x18) into LobbyMan_mLobbyMan->mOpponentStats and calls LobbyMan_pingPlayer with
 * LobbyMan's mOpponent and the event's address (+0x14). Then fills "TextPlayerName" (mOpponent, not the event's name),
 * "TextPlayerRank" ("kT_OVRCMNRanking" + rank, +0x18), "TextNumGames" ("kT_CMNGamesPlayed" + games, +0x20),
 * "TextPlayerWinsRatio" ("kT_CMNWinRatio" "%d / %d %02.2f%%": wins (+0x1C), games and wins / games * 100, 100 when wins
 * are not below games and non-zero) and "TextPlayerDisconnects" ("kT_CMNDisconnects" + the count, +0x24).
 *
 * @param screen  the screen to fill
 * @param msg  the find-player event
 */
extern "C" void showOpponentStats(cUIScreen* screen, online_FindPlayerEvent* msg)
{
    cBXString nameStr(LobbyMan_mLobbyMan->mOpponent);
    char buf[0x100];
    tLobbyStats* st = (tLobbyStats*)(&msg->mStats);
    (*(&LobbyMan_mLobbyMan->mOpponentStats)) = msg->mStats;
    LobbyMan_pingPlayer(LobbyMan_mLobbyMan, nameStr.Str, msg->mAddr);
    cUIText* uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextPlayerName));
    if (uiText != 0) {
        cUIText_setAsciiString(uiText, nameStr.Str);
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextPlayerRank));
    if (uiText != 0) {
        int name = Loc1AFA60(str_kT_OVRCMNRanking);
        usprintf_1AFA60(buf, str_pct_s_pct_d_b, name, msg->mStats.mRank);
        cUIText_setUnicodeString(uiText, buf);
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextNumGames));
    if (uiText != 0) {
        int name = Loc1AFA60(str_kT_CMNGamesPlayed);
        usprintf_1AFA60(buf, str_pct_s_pct_d_b, name, msg->mStats.mGamesPlayed);
        cUIText_setUnicodeString(uiText, buf);
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextPlayerWinsRatio));
    if (uiText != 0) {
        int gamesPlayed = msg->mStats.mGamesPlayed;
        int wins = msg->mStats.mWins;
        float pct = 0.0f;
        if (wins < gamesPlayed) {
            pct = (float)wins / (float)gamesPlayed * 100.0f;
        } else if (wins != 0) {
            pct = 100.0f;
        }
        int name = Loc1AFA60(str_kT_CMNWinRatio);
        usprintf_1AFA60(buf, str_pct_s_pct_d_pct_d_pct_02_2fpct_pct, name, st->mWins, st->mGamesPlayed, fptodp(pct));
        cUIText_setUnicodeString(uiText, buf);
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextPlayerDisconnects));
    if (uiText != 0) {
        int name = Loc1AFA60(str_kT_CMNDisconnects);
        usprintf_1AFA60(buf, str_pct_s_pct_d_b, name, st->mDisconnects);
        cUIText_setUnicodeString(uiText, buf);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", showOpponentConnection);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(char* str);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" void showQualityMeter(void* self, int a1, int a2);
extern char str_TextPlayerConQuality[];
extern char str_kT_CMNConnection[];

/**
 * Shows the opponent's connection quality from a ping event (type 229).
 *
 * Its first parameter, self, is the screen. When "TextPlayerConQuality" exists: sets it to "kT_CMNConnection" and draws
 * meter 0 from the event's ping (+0xC) with showQualityMeter.
 *
 * @param msg  the ping event
 */
extern "C" void showOpponentConnection(cUIScreen* self, online_PingEvent* msg)
{
    cUIText* text = cUIScreen_getObjectByHashName(self, GetHashValue32(str_TextPlayerConQuality));
    if (text != 0) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_CMNConnection));
        showQualityMeter(self, 0, msg->mPing);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
extern int cFEStateChallengePopup_raceSetup;
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the "challenge received" popup state for one challenger.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with the engine and parent, stores
 * cFEStateChallengeReceivedPopup_vtbl, builds mszChallenger from @p name, clears mbAccepted, sets mHashName 0x40 and
 * clears cFEStateChallengePopup_raceSetup.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param pParentState  the parent state (On Tour pParentState)
 * @param name  the challenger's name
 */
cFEStateChallengeReceivedPopup::cFEStateChallengeReceivedPopup(cUIEngine* pEngine, cFEStateNet* pParentState,
    const char* name)
    : cFEStateNet(pEngine, pParentState), mszChallenger(name)
{
    mbAccepted = 0;
    mHashName = 0x40;
    cFEStateChallengePopup_raceSetup = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv_FE68(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" char* BuddyMan_getChallengeFrom(void* self, char* id);
extern "C" void* cBXString_operatorE(void* self, void* other);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void MEM_fill(void* dst, int c, int n);
extern "C" int cBENewRaceInterface_setGameMode_FE68(void* iface, int mode) __asm__("cBENewRaceInterface_setGameMode");
extern "C" int cBENewRaceInterface_setGameEvent_FE68(void* iface, int ev) __asm__("cBENewRaceInterface_setGameEvent");
extern "C" void cBENewRaceInterface_setNumberAI(void* iface, int n);
extern "C" void cFEStateChallengeReceivedPopup_fillRaceTexts(cFEStateChallengeReceivedPopup* self, void* iface, cUIScreen* screen);
extern "C" void LobbyMan_findPlayer(void* self, const char* str);
extern "C" void clearOpponentStats(cUIScreen* screen);
extern int cBENewRaceInterface_bIsBamLocation;
extern char str_241challenge_received_popup[];


// The new-race interface's submit (slot 1) called through an int-returning slot type: as the real void virtual call
// g++ swaps the two registers it loads the slot into ($2 / $3), so this one call stays written out.
static inline void submit_FE68(cBEInterface* iface)
{
    sVEntry<int(void*)>* vt = (sVEntry<int(void*)>*)VPTR_OF(cBEInterface, iface);
    vt[1].fn(vthis(iface, vt[1]));
}

/**
 * Creates the "241challenge_received_popup" screen and loads the received challenge's race settings.
 *
 * Calls publishPresence() (its slot 32), adds and plays the screen (returns if none), makes sure BuddyMan exists and is
 * connected and looks the challenge up by mszChallenger (BuddyMan_getChallengeFrom). Copies the name to LobbyMan
 * (+0x98) and the record's stats to LobbyMan's mOpponentStats before checking the record for null, so a missing
 * challenge is read through a null pointer. Then copies the record's name to LobbyMan (+0x8C), rebuilds the race-option
 * bits (cBERules_mRules, cleared first), the race flag cBENewRaceInterface_newRace.iLocationIdx, game mode, event and
 * AI count on the new-race interface and the ranked flag on the network interface (committing both), and fills the
 * screen (cFEStateChallengeReceivedPopup_fillRaceTexts, LobbyMan_findPlayer, clearOpponentStats). The comment above it
 * ("race-setup screen") is loose.
 */
void cFEStateChallengeReceivedPopup::onCreateScreen()
{
    publishPresence();
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, ((char*)this),
            GetHashValue32(str_241challenge_received_popup), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen == 0)
        return;
    cUIScreen_playFrame(screen, 0, 0);
    if (BuddyMan_mBuddyMan == 0)
        BuddyMan_createInstance();
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0)
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    if (BuddyMan_mBuddyMan == 0)
        LobbyMan_disconnect((char*)LobbyMan_mLobbyMan);
    cBXString* name = &mszChallenger;
    cChallenger* challenge = (cChallenger*)BuddyMan_getChallengeFrom(BuddyMan_mBuddyMan, mszChallenger.Str);
    cBXString_operatorE(&LobbyMan_mLobbyMan->mOpponent, name);
    LobbyMan_mLobbyMan->mOpponentStats = challenge->mStats;
    if (challenge == 0)
        return;
    cBXString_operatorE1(&LobbyMan_mLobbyMan->mMatch.mChallengeMessage, challenge->mMessage.Str);
    MEM_fill(&cBERules_mRules, 0, 0x20);
    cBERules_mRules.MyRules.NoIconMultiplier = challenge->mbMultipliers;
    cBERules_mRules.MyRules.NoIconPoints = challenge->mbPointIcons;
    cBERules_mRules.MyRules.NoIconPowerUp = challenge->mbPowerUps;
    cBEInterface* be = cBE_getInterface_Fv_FE68(cBE_getBE(), 0);
    cBENewRaceInterface_newRace.iLocationIdx = challenge->miLocation;
    cBENewRaceInterface_bIsBamLocation = 1;
    cBENewRaceInterface_setGameMode_FE68(be, challenge->miGameMode);
    cBENewRaceInterface_setGameEvent_FE68(be, challenge->miGameEvent);
    cBENewRaceInterface_setNumberAI(be, challenge->miNumberAI);
    submit_FE68(be);
    cBEInterface* net = cBE_getInterface_Fv_FE68(SSXApp->BE, 7);
    cBENetworkInterface_networkOpt.bIsRankedGame = challenge->mbRanked;
    net->submit();
    this->fillRaceTexts(be, mpScreen);
    LobbyMan_findPlayer((char*)LobbyMan_mLobbyMan, LobbyMan_mLobbyMan->mOpponent.Str);
    clearOpponentStats(mpScreen);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_publishPresence);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_setPresence(void* self, int a1, int a2, int a3, int a4, int a5);

/**
 * Sets the player's EA Messenger presence to "Being challenged" by mszChallenger.
 *
 * cFEStateChallengeReceivedPopup's vtable entry 32 (cFEStateNet's presence refresh). Gets BuddyMan (created or
 * reconnected on demand) and calls BuddyMan_setPresence(BuddyMan, 1, 8, mszChallenger, 0, 0).
 */
void cFEStateChallengeReceivedPopup::publishPresence()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    BuddyMan_mBuddyMan->setPresence(1, 8, mszChallenger.Str, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the challenge-received popup: just the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateChallengeReceivedPopup::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_onWidgetCreate);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern char str_pct_d_b[];
extern char str_True[];
extern char str_TextTitle[];
extern char str_TextAccept[];
extern char str_kT_BTNAccept[];
extern char str_TextDecline[];
extern char str_TextPlayerName[];
extern char str_TextSelectPeakEvent[];
extern char str_PeakLabel[];
extern char str_kT_OVRCMNPeakColon[];
extern char str_CourseLabel[];
extern char str_kT_OVRCMNCourseColon[];
extern char str_EventLabel[];
extern char str_kT_OVRCMNEventColon[];
extern char str_TextRankedGame[];
extern char str_TextRankedGameResult[];
extern char str_TextCPURidersResult[];
extern char str_kT_CMNHUDNone[];
extern char str_TextPowerUpsResult[];
extern char str_TextMultipliersResult[];
extern char str_TextPointiconsResult[];
extern char str_TextEventResult[];
extern char str_TextCourseResult[];
extern char str_MenuChallenge[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];

static inline int IsHash_001B0150(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the challenge-received widgets as the screen creates them.
 *
 * "TextAccept" ("kT_BTNAccept") gets id 0xB, "TextDecline" id 0xC, "TextSelectPeakEvent" id 7; "TextPlayerName" shows
 * mOpponent; the peak, course and event labels get their texts. The result texts: "TextRankedGameResult" always shows
 * "True"; "TextCPURidersResult" the AI count (newRace.iNumberAI, "%d" or "kT_CMNHUDNone"); "TextMultipliers Result" and
 * "TextPointiconsResult" No / Yes from bits 6 / 7 of D_005308D0. "TextPowerUpsResult" gets No / Yes from bit 8 and is
 * then overwritten with "True". The last branches for "TextRankedGameResult" and "TextCPURidersResult" can never run
 * (they are matched earlier). "MenuChallenge" gets attribute bit 7.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateChallengeReceivedPopup::onWidgetCreate(cUIThing* obj)
{
    char buf[16];
    cUIThing* widget = (cUIThing*)obj;
    cUIText* uiText = (cUIText*)obj;
    if (IsHash_001B0150(widget->mHashName, str_TextTitle)) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_TextAccept)) {
        cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_BTNAccept));
        widget->mMiscData = 11;
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_TextDecline)) {
        widget->mMiscData = 0xC;
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_TextPlayerName)) {
        cUIText_setAsciiString(uiText, (LobbyMan_mLobbyMan->mOpponent.Str));
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_TextSelectPeakEvent)) {
        widget->mMiscData = 7;
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_PeakLabel)) {
        cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_OVRCMNPeakColon));
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_CourseLabel)) {
        cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_OVRCMNCourseColon));
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_EventLabel)) {
        cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_OVRCMNEventColon));
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_TextRankedGame)) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_TextRankedGameResult)) {
        cUIText_setAsciiString(uiText, str_True);
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_TextCPURidersResult)) {
        cBE_getInterface_Fv(cBE_getBE(), 0);
        int n = cBENewRaceInterface_newRace.iNumberAI;
        if (n == 0) {
            cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNHUDNone));
        } else {
            sprintf(buf, str_pct_d_b, n);
            cUIText_setAsciiString(uiText, buf);
        }
    } else if (IsHash_001B0150(widget->mHashName, str_TextPowerUpsResult)) {
        if ((cBERules_mRules.MyRules.Flags >> 8) & 1) {
            cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNNo));
        } else {
            cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNYes));
        }
        cUIText_setAsciiString(uiText, str_True);
    } else if (IsHash_001B0150(widget->mHashName, str_TextMultipliersResult)) {
        if ((cBERules_mRules.MyRules.Flags >> 6) & 1) {
            cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNNo));
        } else {
            cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNYes));
        }
    } else if (IsHash_001B0150(widget->mHashName, str_TextPointiconsResult)) {
        int pointIconsBit = cBERules_mRules.MyRules.Flags >> 7;
        if (pointIconsBit & 1) {
            cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNNo));
        } else {
            cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNYes));
        }
    } else if (IsHash_001B0150(widget->mHashName, str_TextEventResult)) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_TextCourseResult)) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_TextRankedGameResult)) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_TextCPURidersResult)) {
        obj->setVisible(1);
    } else if (IsHash_001B0150(widget->mHashName, str_MenuChallenge)) {
        widget->mAttr.mWrap = true;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateChallengeReceivedPopup_setAccepted(cFEStateChallengeReceivedPopup* self);
extern "C" void cFEStateChallengeReceivedPopup_declineChallenge(cFEStateChallengeReceivedPopup* self);
extern "C" void LobbyMan_lockChallenge(void* self, char* a1, int a2);

/**
 * Handles the challenge-received widgets: accept or decline the challenge.
 *
 * A null widget is ignored. kONNEXT on id 0xB, while mbAccepted is 0, accepts (cFEStateChallengeReceivedPopup_setAccepted) and tells LobbyMan
 * (LobbyMan_lockChallenge with mOpponent and mCurrentCtrl); on id 0xC declines (cFEStateChallengeReceivedPopup_declineChallenge). kONOPTION is ignored; the rest
 * go to the cFEStateNet handler.
 *
 * @param obj  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateChallengeReceivedPopup::onWidgetEvent(cUIThing* obj, unsigned int msg)
{
    if (((void*)obj) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
        switch (obj->mMiscData) {
        case 11:
            if (mbAccepted == 0) {
                this->setAccepted();
                LobbyMan_lockChallenge(LobbyMan_mLobbyMan, (LobbyMan_mLobbyMan->mOpponent.Str), mCurrentCtrl);
            }
            break;
        case 0xC:
            this->declineChallenge();
            break;
        }
        break;
    case cUIState::kONOPTION:
        break;
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, obj, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_onPopupEvent);
#ifdef SKIP_ASM

extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

/**
 * Hands a popup's event on the challenge-received popup to its slot 33 for popup id 0x835.
 *
 * Any other popup goes to the cFEStateNet handler (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateChallengeReceivedPopup::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    if (pPopup->miMiscData == 2101) {
        onErrorPopupEvent(pPopup, Event);
    } else {
        cFEStateNet_onPopupEvent(this, pPopup, Event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_onErrorPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" int cUIStateStack_popToState(void* p);

/**
 * Handles the received-challenge popup's error popup (id 2101): OK or back closes every popup on the stack.
 *
 * cFEStateChallengeReceivedPopup's own virtual, slot 33, the same body as cFEStateChallengePopup_onErrorPopupEvent:
 * on kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it calls cUIStateStack_popToState on the engine's state stack,
 * otherwise cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateChallengeReceivedPopup::onErrorPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cUIStateStack_popToState(&mpEngine->mStateStack);
        return;
    }
    cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, event);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_onGainTransition);
#ifdef SKIP_ASM

extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cFEStateChallengeReceivedPopup_fillRaceTexts(cFEStateChallengeReceivedPopup* self, void* iface, cUIScreen* screen);

/**
 * Prepares the challenge-received popup as it opens: calls its slot 32 and, the first time, fills the screen.
 *
 * The fill is cFEStateChallengeReceivedPopup_fillRaceTexts with the new-race interface and mpScreen.
 *
 * @param bFirstTime  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 1 (the transition is done)
 */
bool cFEStateChallengeReceivedPopup::onGainTransition(int bFirstTime)
{
    publishPresence();
    if (bFirstTime != 0) {
        this->fillRaceTexts(cBE_getInterface_Fv(cBE_getBE(), 0), mpScreen);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Menu events on the challenge-received popup: reports kONOPTION and kONMISC as handled (0x100), every other as not
 * (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param key  the menu event (On Tour Event)
 * @return 0x100 for kONOPTION and kONMISC, else 0x101
 */
int cFEStateChallengeReceivedPopup::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 8) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_onNetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect(cFEStateOnlineCharacterSelect* self,
        cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateChallengeReceivedPopup_setAccepted(cFEStateChallengeReceivedPopup* self);
extern "C" void cFEStateNet_showChallengeErrorPopup(cFEStateNet* self, int err);
extern "C" void cFEStateNet_showWaitPlayerPopup(cFEStateNet* self);
extern "C" void showOpponentStats(cUIScreen* screen, online_FindPlayerEvent* msg);
extern "C" void showOpponentConnection(cUIScreen* self, online_PingEvent* a1);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_declineChallenge(void* self, void* a1);
extern const char str_cFEStateOnlineCharacterSelect[];

/**
 * Handles online events on the received-challenge popup (cFEStateChallengeReceivedPopup's vtable entry 31).
 *
 * 239 removes mszChallenger's challenge from BuddyMan (BuddyMan_declineChallenge). 272 shows the wait-for-player popup
 * (cFEStateNet_showWaitPlayerPopup). 243 pushes a new cFEStateOnlineCharacterSelect. 227 / kNetEvent_Ping fill the challenger's stats
 * (showOpponentStats) and connection meter (showOpponentConnection). 237, 238, 240, 241, 268, 274 and 275 call cFEStateChallengeReceivedPopup_setAccepted, which
 * puts the screen in the accepted / waiting state (where the challenge popup's handler resets with cFEStateChallengePopup_clearChallengeSent), and
 * show the error popup cFEStateNet_showChallengeErrorPopup. Anything else goes to cFEStateNet_onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 * @return 0, or cFEStateNet_onNetEvent's result
 */
int cFEStateChallengeReceivedPopup::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    case 239:
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan_createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_reconnect(BuddyMan_mBuddyMan);
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_disconnect(LobbyMan_mLobbyMan);
        }
        BuddyMan_declineChallenge(BuddyMan_mBuddyMan, mszChallenger.Str);
        break;
    case 272:
        this->showWaitPlayerPopup();
        break;
    case 237: case 238: case 0xF0: case 241: case 268: case 274: case 275:
        setAccepted();
        this->showChallengeErrorPopup(msgId);
        break;
    case 243:
        cFEStateNet_pushState(this,
                cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect((cFEStateOnlineCharacterSelect*)cMemMan_alloc(1764, str_cFEStateOnlineCharacterSelect, 0x100, 0), mpEngine));
        break;
    case 227:
        showOpponentStats(mpScreen, (online_FindPlayerEvent*)data);
        break;
    case kNetEvent_Ping:
        showOpponentConnection(mpScreen, (online_PingEvent*)((void*)data));
        break;
    default:
        return cFEStateNet::onNetEvent(msgId, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_fillRaceTexts);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" const char* cBENewRaceInterface_getEventName(void* track);
extern "C" const char* cBENewRaceInterface_getLocationName1(void* track);
extern char str_sp[];
extern char str_pct_d_b[];
extern char str_TextEventResult[];
extern char str_TextCourseResult[];
extern char str_TextRankedGameResult[];
extern char str_TextPowerupsResult[];
extern char str_TextMultipliersResult[];
extern char str_TextPointiconsResult[];
extern char str_TextCPURidersResult[];
extern char str_kT_CMNHUDNone[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];

/**
 * Fills the received-challenge screen's option texts from the race setup.
 *
 * Each is " " when @p iface is null. "TextEventResult" cBENewRaceInterface_getEventName, "TextCourseResult" cBENewRaceInterface_getLocationName1,
 * "TextRankedGameResult" Yes/No from cBENetworkInterface_networkOpt.bIsRankedGame; "TextPowerupsResult", "TextMultipliersResult" and
 * "TextPointiconsResult" show "kT_CMNNo" when bit 8, 6 or 7 of D_005308D0 is set, else "kT_CMNYes";
 * "TextCPURidersResult" shows the AI count (newRace.iNumberAI) or "kT_CMNHUDNone" when it is 0 or less.
 *
 * @param iface  the new-race interface (only tested for null)
 * @param screen  the screen (null: nothing)
 */
void cFEStateChallengeReceivedPopup::fillRaceTexts(void* iface, cUIScreen* screen)
{
    char buf[16];
    if (((void*)screen) == 0) {
        return;
    }
    cUIText* uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextEventResult));
    if (uiText != 0) {
        if (iface == 0) {
            cUIText_setAsciiString(uiText, str_sp);
        } else {
            cUIText_setAsciiString(uiText, cBENewRaceInterface_getEventName(iface));
        }
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextCourseResult));
    if (uiText != 0) {
        if (iface == 0) {
            cUIText_setAsciiString(uiText, str_sp);
        } else {
            cUIText_setAsciiString(uiText, cBENewRaceInterface_getLocationName1(iface));
        }
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextRankedGameResult));
    if (uiText != 0) {
        if (iface == 0) {
            cUIText_setAsciiString(uiText, str_sp);
        } else {
            cBE_getInterface_Fv(SSXApp->BE, 7);
            if (cBENetworkInterface_networkOpt.bIsRankedGame != 0) {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNYes));
            } else {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNNo));
            }
        }
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextPowerupsResult));
    if (uiText != 0) {
        if (iface == 0) {
            cUIText_setAsciiString(uiText, str_sp);
        } else {
            if ((cBERules_mRules.MyRules.Flags >> 8) & 1) {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNNo));
            } else {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNYes));
            }
        }
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextMultipliersResult));
    if (uiText != 0) {
        if (iface == 0) {
            cUIText_setAsciiString(uiText, str_sp);
        } else {
            if ((cBERules_mRules.MyRules.Flags >> 6) & 1) {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNNo));
            } else {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNYes));
            }
        }
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextPointiconsResult));
    if (uiText != 0) {
        if (iface == 0) {
            cUIText_setAsciiString(uiText, str_sp);
        } else {
            int pointIconsBits = cBERules_mRules.MyRules.Flags >> 7;
            if (pointIconsBits & 1) {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNNo));
            } else {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNYes));
            }
        }
    }
    uiText = cUIScreen_getObjectByHashName(screen, GetHashValue32(str_TextCPURidersResult));
    if (uiText != 0) {
        if (iface == 0) {
            cUIText_setAsciiString(uiText, str_sp);
        } else {
            cBE_getInterface_Fv(cBE_getBE(), 0);
            int n = cBENewRaceInterface_newRace.iNumberAI;
            if (n <= 0) {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_CMNHUDNone));
            } else {
                sprintf(buf, str_pct_d_b, n);
                cUIText_setAsciiString(uiText, buf);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_setAccepted);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern char str_TextDecline[];
extern char str_MenuChallenge[];
extern char str_staticTextSetchallenge[];
extern char str_kT_OVRCMNWaitPlayer[];
extern char str_TextAccept[];

/**
 * Puts the received-challenge screen in the accepted state: sets mbAccepted and shows "kT_OVRCMNWaitPlayer".
 *
 * With a screen: focuses "TextDecline" (vtable entry 7), selects row 1 of "MenuChallenge", makes
 * "staticTextSetchallenge" visible with "kT_OVRCMNWaitPlayer" and sets "TextAccept" static.
 */
void cFEStateChallengeReceivedPopup::setAccepted()
{
    mbAccepted = 1;
    if (mpScreen != 0) {
        cUIThing* widget = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextDecline));
        if (widget != 0) {
            widget->setFocus(1);
        }
        cUIMenu* menu = (cUIMenu*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_MenuChallenge));
        if (((cUIText*)menu) != 0) {
            cUIMenu_setSelectedByIndex(menu, 1);
        }
        widget = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_staticTextSetchallenge));
        if (widget != 0) {
            widget->setVisible(1);
            cUIText_setUnicodeStringByID((cUIText*)widget, GetHashValue32(str_kT_OVRCMNWaitPlayer));
        }
        widget = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextAccept));
        if (widget != 0) {
            widget->setStatic(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_clearAccepted);
#ifdef SKIP_ASM
extern char str_kT_BTNDecline[];

/**
 * Puts the received-challenge screen back in the undecided state: clears mbAccepted.
 *
 * With a screen: clears "TextAccept"'s static flag, hides "staticTextSetchallenge" and sets "TextDecline" to
 * "kT_BTNDecline". Nothing in retail calls it (no call or pointer to it).
 */
void cFEStateChallengeReceivedPopup::clearAccepted()
{
    mbAccepted = 0;
    if (mpScreen != 0) {
        cUIThing* widget = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextAccept));
        if (widget != 0) {
            widget->setStatic(0);
        }
        widget = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_staticTextSetchallenge));
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextDecline));
        if (widget != 0) {
            cUIText_setUnicodeStringByID((cUIText*)widget, GetHashValue32(str_kT_BTNDecline));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChallengeReceivedPopup_declineChallenge);
#ifdef SKIP_ASM
extern "C" void cFEStateChallengeReceivedPopup_setAccepted(cFEStateChallengeReceivedPopup* self);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void LobbyMan_leaveGame(void* self, int a1);
extern "C" void BuddyMan_declineChallenge(void* self, void* a1);
extern "C" void* lobbyman_getGameConnMan();
extern "C" void cGameConnMan_shutdown(void* p, int a1);

static inline void* GetSession_001B0E10()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}


/**
 * Declines (or withdraws from) the received challenge and tells the parent state the popup is done (event 20).
 *
 * Calls cFEStateChallengeReceivedPopup_setAccepted first, which sets mbAccepted, so the test that follows is always true (likely bug; the else
 * branch is dead): it cancels the accepted game (LobbyMan_leaveGame(LobbyMan, 0)), removes LobbyMan's mOpponent's challenge
 * from BuddyMan (BuddyMan_declineChallenge) and calls cGameConnMan_shutdown(lobbyman_getGameConnMan(), 2). Then calls mpParentState's onPopupEvent
 * (vtable entry 17) with this state and 20.
 */
void cFEStateChallengeReceivedPopup::declineChallenge()
{
    setAccepted();
    if (mbAccepted != 0) {
        LobbyMan_leaveGame(LobbyMan_mLobbyMan, 0);
        BuddyMan_declineChallenge(GetSession_001B0E10(), LobbyMan_mLobbyMan->mOpponent.Str);
        cGameConnMan_shutdown(lobbyman_getGameConnMan(), 2);
    } else {
        BuddyMan_declineChallenge(GetSession_001B0E10(), LobbyMan_mLobbyMan->mOpponent.Str);
    }
    cUIState* obj = mpParentState;
    obj->onPopupEvent((cUIState*)this, 20);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", findOnlineCharacterRow);
#ifdef SKIP_ASM
extern signed char cFEStateCharSelect_characterOrder[];

/**
 * Returns the row of a character id in the online rider list (the 10-entry table cFEStateCharSelect_characterOrder).
 *
 * cFEStateCharSelect_characterOrder holds the character ids in list order: 4, 0, 8, 5, 9, 6, 7, 3, 2, 1.
 * cFEStateOnlineCharacterSelect_onWidgetCreate uses it to select the player's rider in "LBChallengerSelect".
 *
 * @param characterId  the character id
 * @return the row, or -1 when the id is not in the table
 */
extern "C" int findOnlineCharacterRow(int characterId)
{
    int i;
    for (i = 0; i < 10; i++) {
        if (characterId == cFEStateCharSelect_characterOrder[i]) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the online rider-select state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with no parent, stores cFEStateOnlineCharacterSelect_vtbl, sets
 * mbConfirmed (input blocked until the screen opens), mHashName 0x41 and clears miConfirmCtrl.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mbConfirmed = 1;
    mHashName = 65;
    miConfirmCtrl = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cFEStateOnlineCharacterSelect_setRiderStatsPanel(cFEStateOnlineCharacterSelect* self, int index, int a2, int a3);
extern char str_245online_char_select[];

/**
 * Creates the "245online_char_select" screen: clears miCharID, adds and plays the screen and resets all 30 rows.
 *
 * Each row i is reset with cFEStateOnlineCharacterSelect_setRiderStatsPanel(self, i, 1, 0).
 */
void cFEStateOnlineCharacterSelect::onCreateScreen()
{
    int i;
    miCharID = 0;
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_245online_char_select), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    for (i = 0; i < 30; i++) {
        this->setRiderStatsPanel(i, 1, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the online rider-select state: just the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateOnlineCharacterSelect::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_onGainTransition);
#ifdef SKIP_ASM
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cUIListBox_getCurrentEntryData(void* a);
extern "C" void cFEStateOnlineCharacterSelect_showOnlyRiderStats(cFEStateOnlineCharacterSelect* self, int sel, int flag);
extern "C" void cFEStateOnlineCharacterSelect_showOpponentRiderName(cFEStateOnlineCharacterSelect* self, int index);
extern "C" void cFEStateOnlineCharacterSelect_showPlayerNamesAndRanks(cFEStateOnlineCharacterSelect* self);

/**
 * Prepares the rider-select screen the first time it opens: shows the current pick and unlocks input.
 *
 * Shows the rider picked in "LBChallengerSelect" (cFEStateOnlineCharacterSelect_showOnlyRiderStats(.., 0)); when the network options' word at +0x32C is
 * not negative, also applies and shows that rider (cFEStateOnlineCharacterSelect_showOpponentRiderName, cFEStateOnlineCharacterSelect_showOnlyRiderStats(.., 1)); then cFEStateOnlineCharacterSelect_showPlayerNamesAndRanks and
 * clears mbConfirmed.
 *
 * @param bFirstTime  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 0
 */
bool cFEStateOnlineCharacterSelect::onGainTransition(int bFirstTime)
{
    if (bFirstTime != 0) {
        this->showOnlyRiderStats(cUIListBox_getCurrentEntryData(mpLBChallengerSelect), 0);
        cBE_getInterface_Fv(SSXApp->BE, 7);
        tBENetworkDB* net = &cBENetworkInterface_networkOpt;
        if (net->OpponentCharacterID >= 0) {
            this->showOpponentRiderName(net->OpponentCharacterID);
            this->showOnlyRiderStats(net->OpponentCharacterID, 1);
        }
        this->showPlayerNamesAndRanks();
        mbConfirmed = 0;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" void* cBE_getBE();
int cBENewPlayerInterface_getPlayerCharID(void* self, int index);
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* self, const char* text, int data);
extern "C" void* cBECharacterInterface_getShortNameByCharacter(void* self, int player, int index);
extern "C" int findOnlineCharacterRow(int c);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern signed char cFEStateCharSelect_characterOrder[];
extern char str_LBChallengerSelect[];
extern char str_TextOpponentSelect[];
extern char str_sp[];

static inline int IsHash_001B10F8(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the rider-select widgets as the screen creates them.
 *
 * "LBChallengerSelect" loses attribute bit 0, gets the ten riders' names (cBECharacterInterface_getShortNameByCharacter on the character interface
 * for each id in cFEStateCharSelect_characterOrder), becomes visible, is preset to the player's current rider (stored in miCharID) and is
 * kept in mpLBChallengerSelect (then slot 24 with 1). "TextOpponentSelect" gets the str_sp text and colour (1, 0,
 * 0, 0).
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateOnlineCharacterSelect::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    cUIListBox* box = (cUIListBox*)text;
    if (IsHash_001B10F8(text->mHashName, str_LBChallengerSelect)) {
        text->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        int i;
        for (i = 0; i < 10; i++) {
            cUIListBox_addEntryByAsciiString(text, (const char*)cBECharacterInterface_getShortNameByCharacter(cBE_getInterface_Fv(cBE_getBE(), 2), cFEStateCharSelect_characterOrder[i], 0), cFEStateCharSelect_characterOrder[i]);
        }
        text->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        box->setVisible(1);
        int id = cBENewPlayerInterface_getPlayerCharID(cBE_getInterface_Fv(SSXApp->BE, 1), 0);
        miCharID = id;
        cUIListBox_setCurrentEntryByIndex(text, (unsigned char)findOnlineCharacterRow(id));
        mpLBChallengerSelect = box;
        box->setUseStaticColour(1);
    } else if (IsHash_001B10F8(text->mHashName, str_TextOpponentSelect)) {
        cUIText_setAsciiString(text, str_sp);
        text->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBENewPlayerInterface_setPlayerCheatCharID(void* iface, int a1, int a2);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateOnlineCharacterSelect_moveFrameLayer(cFEStateOnlineCharacterSelect* self, int on, int a2);
extern "C" void cFEStateOnlineCharacterSelect_showOnlyRiderStats(cFEStateOnlineCharacterSelect* self, int sel, int flag);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void cSetupMan_highlightCharacter(void* self, int a1);
extern "C" void cSetupMan_confirmCharacter(void* self, int a1);
extern "C" void cSetupMan_unconfirmCharacter(void* self);
extern "C" int cUIListBox_getCurrentEntryData(void* a);
extern void* cSetupMan_mSetupMan;
extern char str_LBChallengerSelect[];
extern char str_kT_POPUPCMNCancelChallenge[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];


static inline int IsHash1B1280(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Handles the rider-select widgets: confirm the pick, back out or cancel, and preview a changed pick.
 *
 * A null widget is ignored. kONNEXT, unless already confirmed or without the online game cSetupMan_mSetupMan: resets
 * the player interface (cBENewPlayerInterface_setPlayerCheatCharID, then its slot 1) when the pick differs from
 * miCharID, sends the pick (cSetupMan_confirmCharacter), records mCurrentCtrl in miConfirmCtrl, makes the widget static, locks the
 * screen (cFEStateOnlineCharacterSelect_moveFrameLayer(1, 0)) and sets mbConfirmed. kONPREV asks "kT_POPUPCMNCancelChallenge" (yes / no, id 0x838)
 * before a pick is confirmed, else withdraws it (cSetupMan_unconfirmCharacter), unlocks and clears mbConfirmed. kONCHANGE on
 * "LBChallengerSelect" previews the pick (cSetupMan_highlightCharacter, cFEStateOnlineCharacterSelect_showOnlyRiderStats) and then also falls through to the cFEStateNet
 * handler like every other event.
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateOnlineCharacterSelect::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* obj = pWidget;
    if (obj == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
        if (mbConfirmed != 0) {
            return;
        }
        if (cSetupMan_mSetupMan == 0) {
            return;
        }
        if (miCharID != cUIListBox_getCurrentEntryData(mpLBChallengerSelect)) {
            cBEInterface* iface = cBE_getInterface_Fv(SSXApp->BE, 1);
            cBENewPlayerInterface_setPlayerCheatCharID(iface, 0, 0);
            iface->submit();
        }
        {
            void* mgr = cSetupMan_mSetupMan;
            cSetupMan_confirmCharacter(mgr, cUIListBox_getCurrentEntryData(mpLBChallengerSelect));
        }
        miConfirmCtrl = mCurrentCtrl;
        obj->setStatic(1);
        this->moveFrameLayer(1, 0);
        mbConfirmed = 1;
        break;
    case cUIState::kONPREV:
        if (mbConfirmed == 0) {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 2;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUPCMNCancelChallenge);
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_CMNYes));
            sub->setPopupOptionNames2(1, GetHashValue32(str_kT_CMNNo));
            popup->info.miMiscData = 2104;
            popup->info.miDefaultOption = 1;
            this->showPopup(popup);
        } else {
            cSetupMan_unconfirmCharacter(cSetupMan_mSetupMan);
            obj->setStatic(0);
            this->moveFrameLayer(0, 0);
            mbConfirmed = 0;
        }
        break;
    case cUIState::kONCHANGE:
        if (IsHash1B1280(obj->mHashName, str_LBChallengerSelect)) {
            void* mgr = cSetupMan_mSetupMan;
            cSetupMan_highlightCharacter(mgr, cUIListBox_getCurrentEntryData(mpLBChallengerSelect));
            this->showOnlyRiderStats(cUIListBox_getCurrentEntryData(mpLBChallengerSelect), 0);
        }
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP245SelectCharacter[];
extern char str_kT_HELP245SelectCharacterMessage[];
extern char str_kT_HELP245ChangeCharacter[];
extern char str_kT_HELP245SelectCharacterButton[];
extern char str_kT_HELPCmnPrevious[];

/**
 * Fills the online rider-select screen's help popup (cFEStateOnlineCharacterSelect's vtable entry 25).
 *
 * 3 options; title "kT_HELP245SelectCharacter", one description line, options ChangeCharacter (4),
 * SelectCharacterButton (0) and Previous (1).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateOnlineCharacterSelect::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 3);
    popup->muiScreenName = GetHashValue32(str_kT_HELP245SelectCharacter);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP245SelectCharacterMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELP245ChangeCharacter), 4);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELP245SelectCharacterButton), 0);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELPCmnPrevious), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_onInputBegin);
#ifdef SKIP_ASM
extern void* cSetupMan_mSetupMan;

/**
 * Filters input on the rider-select screen: once the pick is confirmed (or with no online game) only "previous"
 * passes.
 *
 * @param obj  the input (On Tour cUIInput* pInput)
 * @return 1 to swallow the input (confirmed or no cSetupMan_mSetupMan, and not isPrevious, slot 6), else 0
 */
bool cFEStateOnlineCharacterSelect::onInputBegin(cUIInput* obj)
{
    if (mbConfirmed != 0 || cSetupMan_mSetupMan == 0) {
        return !obj->isPrevious();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_onNetEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
struct sFEObj_001B1F88;
extern "C" cFEStateChatRoom* cFEStateChatRoom_cFEStateChatRoom(cFEStateChatRoom* mem, cUIEngine* a1);
extern "C" void* cFEStateOnlineMainMenu_cFEStateOnlineMainMenu(cFEStateNet* mem, cUIEngine* a1);
extern "C" void* cFEStateBraggingRights_cFEStateBraggingRights(void* mem, cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" int LobbyMan_getRoomName(void* self);
extern "C" void cFEStateOnlineCharacterSelect_showOpponentRiderName(cFEStateOnlineCharacterSelect* self, int index);
extern "C" void cFEStateOnlineCharacterSelect_showOnlyRiderStats(cFEStateOnlineCharacterSelect* self, int sel, int flag);
extern "C" void cFEStateOnlineCharacterSelect_moveFrameLayer(cFEStateOnlineCharacterSelect* self, int on, int a2);
extern "C" void cFEStateNet_showChallengeLostPopup(cFEStateNet* self, int err);
extern int cFEStateChallengePopup_raceSetup;
extern const char str_cFEStateChatRoom[];
extern const char str_cFEStateOnlineMainMenu[];
extern const char str_cFEStateBraggingRights[];

/**
 * Handles online events on the rider-select screen (cFEStateOnlineCharacterSelect's vtable entry 31).
 *
 * 243: when the opponent's rider is known (cBENetworkInterface_networkOpt.OpponentCharacterID >= 0) shows its name
 * (cFEStateOnlineCharacterSelect_showOpponentRiderName) and stats panel (cFEStateOnlineCharacterSelect_showOnlyRiderStats(.., 1)). 245 raises and 247 lowers the challenger's frame
 * (cFEStateOnlineCharacterSelect_moveFrameLayer(.., 1 / 0, 1)). 238, 241, 248, 250, 274 and 275 show cFEStateNet_showChallengeLostPopup's error popup. 246 pushes a new
 * cFEStateBraggingRights (cFEStateBraggingRights_cFEStateBraggingRights). 268 pushes a new cFEStateChatRoom when in a room (LobbyMan_getRoomName) and
 * cFEStateChallengePopup_raceSetup is 0, else a cFEStateOnlineMainMenu. 224 is ignored; anything else goes to cFEStateNet_onNetEvent. The existing
 * comment's "profile list" does not match the body.
 *
 * @param eventType  event type
 * @param eventData  the event
 * @return 0, or cFEStateNet_onNetEvent's result
 */
int cFEStateOnlineCharacterSelect::onNetEvent(int eventType, void* eventData)
{
    void* obj;
    switch (eventType) {
    case 243:
        cBE_getInterface_Fv(SSXApp->BE, 7);
        if (cBENetworkInterface_networkOpt.OpponentCharacterID >= 0) {
            showOpponentRiderName(cBENetworkInterface_networkOpt.OpponentCharacterID);
            showOnlyRiderStats(cBENetworkInterface_networkOpt.OpponentCharacterID, 1);
        }
        break;
    case 245:
        moveFrameLayer(1, 1);
        break;
    case 247:
        moveFrameLayer(0, 1);
        break;
    case 238: case 241: case 0xF8: case 250: case 274: case 275:
        this->showChallengeLostPopup(eventType);
        break;
    case 246:
        cFEStateNet_pushState(((cFEStateNet*)this), cFEStateBraggingRights_cFEStateBraggingRights(cMemMan_alloc(1852,
                str_cFEStateBraggingRights, 0, 0), mpEngine));
        break;
    case 268:
        if (LobbyMan_getRoomName(LobbyMan_mLobbyMan) != 0 && cFEStateChallengePopup_raceSetup == 0) {
            obj = cFEStateChatRoom_cFEStateChatRoom((cFEStateChatRoom*)cMemMan_alloc(1852, str_cFEStateChatRoom, 0, 0),
                    mpEngine);
        } else {
            obj = cFEStateOnlineMainMenu_cFEStateOnlineMainMenu((cFEStateNet*)cMemMan_alloc(1744,
                    str_cFEStateOnlineMainMenu, 0, 0), mpEngine);
        }
        cFEStateNet_pushState(((cFEStateNet*)this), obj);
        break;
    default:
        return cFEStateNet::onNetEvent(eventType, eventData);
    case 0xE0:
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_showOpponentRiderName);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cBECharacterInterface_getShortNameByCharacter(void* self, int player, int index);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern char str_TextOpponentSelect[];

/**
 * Shows the opponent's rider name in "TextOpponentSelect".
 *
 * Only with a screen. Makes the text visible (not null-checked) and sets it to the name cBECharacterInterface_getShortNameByCharacter returns for the
 * character id (back-end interface 2).
 *
 * @param player  the opponent's character id
 */
void cFEStateOnlineCharacterSelect::showOpponentRiderName(int player)
{
    if (mpScreen != 0) {
        const char* str = (const char*)cBECharacterInterface_getShortNameByCharacter(cBE_getInterface_Fv(cBE_getBE(), 2), player, 0);
        cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextOpponentSelect));
        ((cUIThing*)text)->setVisible(1);
        cUIText_setAsciiString(text, str);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_showPlayerNamesAndRanks);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
// PORT: usprintf is a varargs formatter (buf, fmt, ...); the unit declares a 3-arg view
extern "C" void usprintf_1B1808(char* buf, const char* fmt, ...) __asm__("usprintf");
extern "C" void cUIText_setUnicodeString(cUIText* text, char* str);
extern char str_TextPlayerName[];
extern char str_TextChallengerName[];
extern char str_TextPlayerRank[];
extern char str_TextChallengerRank[];
extern char str_kT_OVRCMNRanking[];
extern char str_pct_s_pct_d_b[];

struct sVEntry_001B1808 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc1B1808(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001B1808* vt = (sVEntry_001B1808*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}

/**
 * Shows both players' names and rankings on the rider-select screen.
 *
 * Only with a screen. "TextPlayerName" gets LobbyMan_mLobbyMan->mPersona, "TextChallengerName" mOpponent,
 * "TextPlayerRank" and "TextChallengerRank" "kT_OVRCMNRanking %d" with mStats.mRank and mOpponentStats.mRank; each text
 * found is made visible.
 */
void cFEStateOnlineCharacterSelect::showPlayerNamesAndRanks()
{
    char buf[0x100];
    if (mpScreen == 0) {
        return;
    }
    cUIThing* textObj = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextPlayerName));
    if (textObj != 0) {
        cUIText_setAsciiString((cUIText*)textObj, (LobbyMan_mLobbyMan->mPersona.Str));
        textObj->setVisible(1);
    }
    textObj = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextChallengerName));
    if (textObj != 0) {
        cUIText_setAsciiString((cUIText*)textObj, (LobbyMan_mLobbyMan->mOpponent.Str));
        textObj->setVisible(1);
    }
    textObj = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextPlayerRank));
    if (textObj != 0) {
        LobbyMan* mgr = LobbyMan_mLobbyMan;
        int name = Loc1B1808(str_kT_OVRCMNRanking);
        usprintf_1B1808(buf, str_pct_s_pct_d_b, name, mgr->mStats.mRank);
        cUIText_setUnicodeString((cUIText*)textObj, buf);
        textObj->setVisible(1);
    }
    textObj = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextChallengerRank));
    if (textObj != 0) {
        LobbyMan* mgr = LobbyMan_mLobbyMan;
        int name = Loc1B1808(str_kT_OVRCMNRanking);
        usprintf_1B1808(buf, str_pct_s_pct_d_b, name, mgr->mOpponentStats.mRank);
        cUIText_setUnicodeString((cUIText*)textObj, buf);
        textObj->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_moveFrameLayer);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern char str_frameChallenger[];
extern char str_framePlayer[];
extern char str_TextOpponentSelect[];

/**
 * Moves the player's or the challenger's frame two draw layers up or down.
 *
 * Picks "frameChallenger" when @p highlight is set (and then also sets "TextOpponentSelect"'s colour, vtable entry 11,
 * without a null check) or "framePlayer" otherwise, and adds or subtracts 2 from its draw layer (mLayer, bits 8-12 of
 * mAttr, through getDrawLayer / setDrawLayer; wraps within the 5 bits).
 *
 * @param up  non-zero to move up, 0 to move down
 * @param highlight  non-zero for the challenger's frame
 */
void cFEStateOnlineCharacterSelect::moveFrameLayer(int up, int highlight)
{
    if (mpScreen != 0) {
        cUIText* frame;
        if (highlight != 0) {
            frame = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_frameChallenger));
            cUIText* opponentText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextOpponentSelect));
            opponentText->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
        } else {
            frame = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_framePlayer));
        }
        // Step the frame's draw layer (5 bits) up or down by 2 (wraps within the field).
        if (frame != 0) {
            int oldLayer = frame->getDrawLayer();
            if (up != 0) {
                frame->setDrawLayer(oldLayer + 2);
            } else {
                frame->setDrawLayer(oldLayer - 2);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_showOnlyRiderStats);
#ifdef SKIP_ASM
extern "C" void cFEStateOnlineCharacterSelect_showOpponentRiderName(cFEStateOnlineCharacterSelect* self, int index);
extern "C" void cFEStateOnlineCharacterSelect_setRiderStatsPanel(cFEStateOnlineCharacterSelect* self, int index, int a2, int a3);

/**
 * Shows the stats panel of one rider on one side and hides the other 29 riders' panels there.
 *
 * Calls cFEStateOnlineCharacterSelect_setRiderStatsPanel for rider ids 0..29 with "visible" only for @p sel; with @p flag (the opponent's side) it also
 * shows that rider's name (cFEStateOnlineCharacterSelect_showOpponentRiderName).
 *
 * @param sel  the rider id to show
 * @param flag  1 for the opponent's (right) side, 0 for the player's (left)
 */
void cFEStateOnlineCharacterSelect::showOnlyRiderStats(int sel, int flag)
{
    int i;
    for (i = 0; i < 30; i++) {
        if (i == sel && flag) {
            showOpponentRiderName(i);
        }
        setRiderStatsPanel(i, flag, i == sel);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_setRiderStatsPanel);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBEStatInterface_getHumanAccel(void* iface, int a1, int idx);
extern "C" int cBEStatInterface_getHumanEdging(void* iface, int a1, int idx);
extern "C" int cBEStatInterface_getHumanSpeed(void* iface, int a1, int idx);
extern "C" int cBEStatInterface_getHumanSpin(void* iface, int a1, int idx);
extern "C" int cBEStatInterface_getHumanStability(void* iface, int a1, int idx);
extern "C" int cBEStatInterface_getHumanToughness(void* iface, int a1, int idx);
extern "C" int cBEStatInterface_getHumanTrick(void* iface, int a1, int idx);
extern "C" void cUIProgress_setValue(void* self, int v);
extern char* D_004412C8[];
extern char str_pct_spct_s[];
extern char D_004A1B18[];
extern char D_004A1B20[];
extern char str_pct_d_b[];
extern char str_0LeftValue[];
extern char str_0RightValue[];
extern char str_0LeftAttribute[];
extern char str_0RightAttribute[];

/**
 * Shows or hides one rider's stats panel and, when showing, fills its 7 attribute values and bars.
 *
 * Returns for ids of 31 or more (the name table D_004412C8 has 30 names, so id 30 would format a null pointer). The
 * panel is the widget named after the rider plus "R" or "L" ("mobyR"); it gets setVisible (@p show). When shown, the
 * right side reads the opponent's 7 attributes (oppCharacterAttributes, cBENetworkInterface_networkOpt.oppCharacterAttributes); the left side uses 40 for each in
 * a ranked game (cBENetworkInterface_networkOpt.bIsRankedGame), else player 0's attributes for this rider (cBEStatInterface_getHumanSpeed .. cBEStatInterface_getHumanStability). Attribute i
 * goes to "<i>RightValue" / "<i>LeftValue" as value / 5 (made visible) and to the progress bar "<i>RightAttribute" /
 * "<i>LeftAttribute" (mNumValues 55, cUIProgress_setValue). The widget names are built by writing the digit into those
 * shared string globals.
 *
 * @param index  the rider id (0-29)
 * @param opponentSide  non-zero for the opponent's (right) side
 * @param show  non-zero to show the panel and fill it
 */
void cFEStateOnlineCharacterSelect::setRiderStatsPanel(int index, int opponentSide, int show)
{
    char buf[0x30];
    int stats[7];
    char num[0x10];
    char* name1;
    char* name2;
    if ((unsigned int)index >= 31) {
        return;
    }
    if (opponentSide != 0) {
        sprintf(buf, str_pct_spct_s, D_004412C8[index], D_004A1B18);
    } else {
        sprintf(buf, str_pct_spct_s, D_004412C8[index], D_004A1B20);
    }
    cUIThing* panel = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(buf));
    if (panel != 0) {
        panel->setVisible(show);
    }
    if (show == 0) {
        return;
    }
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 3);
    cBE_getInterface_Fv(SSXApp->BE, 7);
    if (opponentSide != 0) {
        name1 = str_0RightValue;
        name2 = str_0RightAttribute;
        unsigned char* src = cBENetworkInterface_networkOpt.oppCharacterAttributes;
        for (int j = 0; j < 7; j++) {
            stats[j] = src[j];
        }
    } else {
        name1 = str_0LeftValue;
        name2 = str_0LeftAttribute;
        if (cBENetworkInterface_networkOpt.bIsRankedGame != 0) {
            int attrValue = 40;
            for (int j = 6; j >= 0; j--) {
                stats[j] = attrValue;
            }
        } else {
            stats[0] = cBEStatInterface_getHumanAccel(iface, 0, index);
            stats[1] = cBEStatInterface_getHumanEdging(iface, 0, index);
            stats[2] = cBEStatInterface_getHumanSpeed(iface, 0, index);
            stats[3] = cBEStatInterface_getHumanSpin(iface, 0, index);
            stats[4] = cBEStatInterface_getHumanStability(iface, 0, index);
            stats[5] = cBEStatInterface_getHumanToughness(iface, 0, index);
            stats[6] = cBEStatInterface_getHumanTrick(iface, 0, index);
        }
    }
    for (int i = 0; i < 7; i++) {
        name1[0] = '0' + i;
        cUIThing* valueText = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name1));
        name2[0] = '0' + i;
        cUIProgress* attrBar = (cUIProgress*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name2));
        if (valueText != 0 && ((void*)attrBar) != 0) {
            int attrValue = stats[i];
            int displayValue = attrValue / 5;
            sprintf(num, str_pct_d_b, displayValue);
            valueText->setVisible(1);
            cUIText_setAsciiString((cUIText*)valueText, num);
            *(int*)(float*)&attrBar->mNumValues = 55;
            cUIProgress_setValue(attrBar, attrValue);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_onPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateOnlineCharacterSelect_onCancelChallengePopupEvent(cFEStateOnlineCharacterSelect* self, cUIState* a1, int a2);

/**
 * Hands a popup's event on the rider-select screen to the handler for that popup's id.
 *
 * 0x838 (cancel challenge) goes to cFEStateOnlineCharacterSelect_onCancelChallengePopupEvent, 0x835 to func_001A94D8, any other to the cFEStateNet handler
 * (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateOnlineCharacterSelect::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2104:
        this->onCancelChallengePopupEvent(pPopup, Event);
        break;
    case 2101:
        func_001A94D8(this);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineCharacterSelect_onCancelChallengePopupEvent);
#ifdef SKIP_ASM
extern void* cSetupMan_mSetupMan;
extern "C" void cSetupMan_cancelSetup(void* self, int a1);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

/**
 * Handles the "kT_POPUPCMNCancelChallenge" popup (id 2104): Yes quits the online game.
 *
 * On kONSCREENPOPUPOPTION0 tells the online game object cSetupMan_mSetupMan (when there is one) to quit with
 * cSetupMan_cancelSetup(.., 249), which posts event 268 to LobbyMan; every event then goes to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateOnlineCharacterSelect::onCancelChallengePopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        if (cSetupMan_mSetupMan != 0) {
            cSetupMan_cancelSetup(cSetupMan_mSetupMan, 249);
        }
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION0);
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_cFEStateChatRoom);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg
extern "C" char* strcpy(char* dst, const char* src);



/**
 * Constructs the chat-room state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with no parent, stores cFEStateChatRoom_vtbl and mHashName 0x3D,
 * clears mbExiting, both mpMenu and miMenuScroll entries, mpSlider1, mpTextScrollChat and mpSlider2, sets mChatColour
 * to white and copies LobbyMan's mPersona into mszPlayerName.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateChatRoom::cFEStateChatRoom(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 61;
    mbExiting = 0;
    for (int i = 0; i < 2; i++) {
        mpMenu[i] = 0;
        miMenuScroll[i] = 0;
    }
    mpSlider1 = 0;
    mpTextScrollChat = 0;
    mpSlider2 = 0;
    tARGB colour;
    colour.A = 1.0f;
    colour.R = 1.0f;
    colour.G = 1.0f;
    colour.B = 1.0f;
    *(&mChatColour) = colour;
    strcpy(mszPlayerName, (LobbyMan_mLobbyMan->mPersona.Str));
}
#endif

extern void* cFEStateChatRoom_vtbl[];
extern "C" void* cFEStateNet__cFEStateNet(void*) __asm__("_$_11cFEStateNet");

//100%
INCLUDE_ASM("fe/feasyncfile", _$_16cFEStateChatRoom);
#ifdef SKIP_ASM
/**
 * Destroys the online chat room state; it owns nothing of its own, so its cFEStateNet part does the work and frees it
 * when asked.
 */
cFEStateChatRoom::~cFEStateChatRoom()
{
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cFEStateChatRoom_refreshPlayerList(cFEStateChatRoom* self, int a1);
extern "C" void cFEStateChatRoom_selectPlayerByName(cFEStateChatRoom* self, void* a1);
extern "C" void cUITextScroll_setInputMap(void* self, int a1);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strlen(const char* s);
extern char str_235chat_room[];
extern char str_ChatUpArrow[];
extern char str_ChatDownArrow[];
extern char str_slideroutline2[];
extern char str_hlu2[];
extern char str_hld2[];
extern char str_UpArrow[];
extern char str_DownArrow[];
extern char str_slideroutline1[];

struct sBlk1B2070 {
    int v[4];
};

/**
 * Creates the "235chat_room" screen, fills the player list and wires the two scroll bars.
 *
 * Returns when the screen cannot be added. Otherwise plays it, fills the player list (cFEStateChatRoom_refreshPlayerList(this, 1)), shows
 * the player's own info (cFEStateChatRoom_selectPlayerByName with LobbyMan's mPersona), and gives mpTextScrollChat bit 0 of +0x74,
 * cUITextScroll_setInputMap(1), mChatColour (+0xA8) and mpSlider2 (+0xB8). mpSlider2 gets "ChatUpArrow", "ChatDownArrow",
 * "slideroutline2", the highlight names "hlu2" / "hld2" (+0x8C / +0xA5, copied when at most 24 characters) and mode
 * 2; mpSlider1 gets "UpArrow", "DownArrow", "slideroutline1" and mode 2.
 */
void cFEStateChatRoom::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_235chat_room), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen == 0) {
        return;
    }
    cUIScreen_playFrame(screen, 0, 0);
    refreshPlayerList(1);
    selectPlayerByName(LobbyMan_mLobbyMan->mPersona.Str);
    mpTextScrollChat->mAttrTextScroll.mMode = 1;
    cUITextScroll_setInputMap(mpTextScrollChat, 1);
    mpTextScrollChat->mSelectedColour = mChatColour;
    mpTextScrollChat->mpScrollBar = (cUIThing*)mpSlider2;
    cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ChatUpArrow));
    cUIText* downArrow = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ChatDownArrow));
    cUIText* hideOnEmpty = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_slideroutline2));
    mpSlider2->mpUpArrow = (cUIThing*)uiText;
    mpSlider2->mpDownArrow = (cUIThing*)downArrow;
    {
        cUIScrollBar* slider2 = mpSlider2;
        if ((unsigned int)strlen(str_hlu2) > 24) {
            slider2->mszUpAnimation[0] = 0;
        } else {
            strcpy(slider2->mszUpAnimation, str_hlu2);
        }
    }
    {
        cUIScrollBar* slider2 = mpSlider2;
        if ((unsigned int)strlen(str_hld2) > 24) {
            slider2->mszDownAnimation[0] = 0;
        } else {
            strcpy(slider2->mszDownAnimation, str_hld2);
        }
    }
    int two = 2;
    mpSlider2->mpHideOnEmpty = (cUIThing*)hideOnEmpty;
    mpSlider2->meHideState = two;
    cUIText* upArrow1 = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_UpArrow));
    cUIText* downArrow1 = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_DownArrow));
    cUIText* outline1 = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_slideroutline1));
    mpSlider1->mpUpArrow = (cUIThing*)upArrow1;
    mpSlider1->mpDownArrow = (cUIThing*)downArrow1;
    mpSlider1->mpHideOnEmpty = (cUIThing*)outline1;
    mpSlider1->meHideState = two;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_publishPresence);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" int LobbyMan_getRoomName(void* self);
extern "C" void BuddyMan_setPresence(void* self, int a1, int a2, int a3, int a4, int a5);

static inline void* GetSession_001B22A0()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Sets the player's EA Messenger presence to "in room <name>" (the current lobby room).
 *
 * cFEStateChatRoom's vtable entry 32 (cFEStateNet's presence refresh): BuddyMan_setPresence(BuddyMan, 1, 3, the room name from
 * LobbyMan_getRoomName, 0, 0), with BuddyMan created or reconnected on demand.
 */
extern "C" void cFEStateChatRoom_publishPresence()
{
    BuddyMan_setPresence(GetSession_001B22A0(), 1, 3, LobbyMan_getRoomName(LobbyMan_mLobbyMan), 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onUpdate);
#ifdef SKIP_ASM
extern "C" void cFEStateChatRoom_updateQualityIcons(cFEStateChatRoom* self);
extern "C" void* cFEStateNet_onUpdate(cFEStateNet* self);

/**
 * Updates the chat room: refreshes the players' connection-quality icons (cFEStateChatRoom_updateQualityIcons) every 10000th frame.
 *
 * The frame counter is cAppMan_TheAppMan's word at +0x18; then the cFEStateNet update (cFEStateNet_onUpdate) runs.
 */
void cFEStateChatRoom::onUpdate()
{
    if (cAppMan_TheAppMan->TimerTick % 10000 == 0) {
        updateQualityIcons();
    }
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_refreshPlayerList);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateChatRoom_selectPlayerByName(cFEStateChatRoom* self, void* a1);
extern "C" void cFEStateChatRoom_updateQualityIcons(cFEStateChatRoom* self);
extern "C" void cFEStateChatRoom_highlightRow(cFEStateChatRoom* self, int idx, int on);
extern "C" void buildRoomDisplayName(const char* src, void* out);
extern "C" int LobbyMan_getNumUsers(void* self);
extern "C" const char* LobbyMan_getRoomName_s(void* self) __asm__("LobbyMan_getRoomName");
extern "C" int LobbyMan_getRoomName(void* self);
extern "C" const char* LobbyMan_getUserName_p(void* self, int idx, int* flag) __asm__("LobbyMan_getUserName");
extern "C" void cUIMenu_setScrollableMenu(void* self, unsigned char a1);
extern "C" void cUIText_setUnicodeString(cUIText* text, char* str);
extern "C" cFEStateLobbyMenu* cFEStateLobbyMenu_cFEStateLobbyMenu(cFEStateLobbyMenu* self, cUIEngine* a1);
extern char str_PlayerListMenu[];
extern char str_PlayerListItempct_02d[];
extern char str_cFEStateLobbyMenu[];
extern char str_sp[];

/**
 * Refreshes the chat room's player list: 6 visible rows from the room's player list, plus the room name.
 *
 * Only with a screen. Takes the player count (LobbyMan_getNumUsers), resets the stats panel (cFEStateChatRoom_highlightRow(.., -1, 0)),
 * re-sizes "PlayerListMenu" (cUIMenu_setScrollableMenu) when the count changed and clears miMenuScroll[0] below 7
 * players. Each row "PlayerListItem%02d" gets its colour reset, the player's name (LobbyMan_getUserName) or " ", and the
 * player index in miMiscData. A row whose player has the user-list flag (bit 21) set also writes the room's display
 * name (buildRoomDisplayName) to mpTextRoomName. When not in a room (LobbyMan_getRoomName is 0) it also pushes a cFEStateLobbyMenu,
 * and buildRoomDisplayName, given a null name, leaves the buffer unset, which is still shown (likely bug). With @p reselect
 * re-selects mszPlayerName (cFEStateChatRoom_selectPlayerByName); then updates the quality icons (cFEStateChatRoom_updateQualityIcons). Each row constructs a new
 * cBXString over the last one, and only the final one is destroyed (likely leak).
 *
 * @param reselect  non-zero to re-select the previously selected player
 */
void cFEStateChatRoom::refreshPlayerList(int reselect)
{
    if (mpScreen == 0) {
        return;
    }
    int n = LobbyMan_getNumUsers(LobbyMan_mLobbyMan);
    highlightRow(-1, 0);
    cUIMenu* menu = (cUIMenu*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_PlayerListMenu));
    if (menu->mScrollItemNum != n) {
        cUIMenu_setScrollableMenu(menu, n);
    }
    if (n < 7) {
        miMenuScroll[0] = 0;
    }
    char name[] = "PlayerListItem00";
    cBXString rowText;
    int flag = 0;
    for (int i = 5; i >= 0; i--) {
        int idx = miMenuScroll[0] + i;
        sprintf(name, str_PlayerListItempct_02d, i);
        cUIText* rowItem = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name));
        rowItem->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
        if (idx < n) {
            rowText = LobbyMan_getUserName_p(LobbyMan_mLobbyMan, idx, &flag);
            if (flag != 0) {
                char buf[256];
                buildRoomDisplayName(LobbyMan_getRoomName_s(LobbyMan_mLobbyMan), buf);
                if (LobbyMan_getRoomName(LobbyMan_mLobbyMan) == 0) {
                    cFEStateNet_pushState(((char*)this),
                                  cFEStateLobbyMenu_cFEStateLobbyMenu(
                                      (cFEStateLobbyMenu*)cMemMan_alloc(2948, str_cFEStateLobbyMenu, 0, 0),
                                      mpEngine));
                }
                cUIText_setUnicodeString(mpTextRoomName, buf);
            }
        } else {
            rowText = str_sp;
        }
        cUIText_setAsciiString(rowItem, rowText.Str);
        rowItem->mMiscData = idx;
    }
    if (reselect != 0) {
        selectPlayerByName(mszPlayerName);
    }
    updateQualityIcons();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", buildRoomDisplayName);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void UIAsciiToUnicode(unsigned short* dst, const char* src);
extern "C" void strcpy1(void* str, int a1);
extern "C" void strcpy3(void* str, const char* s);
extern "C" void strcat1(void* str, unsigned short* s);
extern "C" int strcmp(const char* a, const char* b);
extern const char* cFEStateLobbyMenu_eliteChannelName;
extern const char* cFEStateLobbyMenu_advancedChannelName;
extern const char* cFEStateLobbyMenu_intermediateChannelName;
extern const char* cFEStateLobbyMenu_beginnerChannelName;
extern char str_kT_POPUP232Elite[];
extern char str_kT_POPUP232Advanced[];
extern char str_kT_POPUP232Voice[];
extern char str_kT_POPUP232Beginner[];

struct sVEntry_001B25E0 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc1B25E0(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001B25E0* vt = (sVEntry_001B25E0*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}

/**
 * Builds a room's display name: its localised skill level for a known prefix, then the rest of the name.
 *
 * Splits @p src at the first '.' (at most 127 characters before it). A prefix of "Elite", "Advanced", "Intermediate" or
 * "Beginner" becomes "kT_POPUP232Elite", "Advanced", "Voice" (for "Intermediate") or "Beginner"; any other prefix is
 * copied as is. Then " " plus the text after the dot is appended. A null @p src leaves @p out untouched.
 *
 * @param src  the room name ("Prefix.rest")
 * @param out  16-bit-character output buffer
 */
extern "C" void buildRoomDisplayName(const char* src, void* out)
{
    char name[128];
    char ext[128];
    unsigned short wext[128];
    if (src == 0) {
        return;
    }
    int i;
    for (i = 0; src[i] != '.' && i < 127; i++) {
        name[i] = src[i];
    }
    name[i] = 0;
    i++;
    ext[0] = ' ';
    int j;
    for (j = 1; src[i] != 0 && j < 128; i++, j++) {
        ext[j] = src[i];
    }
    ext[j] = 0;
    if (strcmp(name, cFEStateLobbyMenu_eliteChannelName) == 0) {
        strcpy1(out, Loc1B25E0(str_kT_POPUP232Elite));
    } else if (strcmp(name, cFEStateLobbyMenu_advancedChannelName) == 0) {
        strcpy1(out, Loc1B25E0(str_kT_POPUP232Advanced));
    } else if (strcmp(name, cFEStateLobbyMenu_intermediateChannelName) == 0) {
        strcpy1(out, Loc1B25E0(str_kT_POPUP232Voice));
    } else if (strcmp(name, cFEStateLobbyMenu_beginnerChannelName) == 0) {
        strcpy1(out, Loc1B25E0(str_kT_POPUP232Beginner));
    } else {
        strcpy3(out, name);
    }
    UIAsciiToUnicode(wext, ext);
    strcat1(out, wext);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_showSelectedPlayer);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int LobbyMan_getNumUsers(void* self);
extern "C" void LobbyMan_getUserInfo(void* self, int idx, void* info);
// PORT: sprintf2 is a varargs formatter (buf, fmt, ...); the unit declares a 4-arg view later
extern "C" int sprintf2_v(char* buf, const char* fmt, ...) __asm__("sprintf2");
extern "C" void cUIText_setUnicodeString(cUIText* text, char* str);
// PORT: SN soft-float float->double helper called by name
extern "C" double fptodp(float f);
extern const char* D_004A1B30;
extern const char* D_004A1B34;
extern const char* D_004A1B38;
extern const char* D_004A1B3C;
extern const char* D_004A1B40;
extern char str_sp[];
extern char str_empty_d[];
extern char str_ps2X[];
extern char str_TextPlayerName[];
extern char str_kT_CMNGamesPlayed[];
extern char str_kT_CMNWinRatio[];
extern char str_kT_CMNDisconnects[];
extern char str_Txt_Select[];
extern char str_TextRanking[];
extern char str_kT_CMNRaceRanking[];
extern char str_TextGamesPlayed[];
extern char str_TextWinRatio[];
extern char str_TextDisconnects[];
extern char str_TextOverallRanking[];
extern char str_kT_235OverallRanking[];


/**
 * Shows the chat room's selected player: name, stats and whether the select button applies.
 *
 * Copies player @p idx's name (LobbyMan_getUserName) into mszPlayerName (strcpy). With a screen: "Txt_Select" and "ps2X" are
 * hidden when the player's user-list flag (bit 21) is set, else shown; "TextPlayerName" gets the name when @p idx is a
 * valid row and the name is not empty, else " ". Then reads the player's record (LobbyMan_getUserInfo) into "TextRanking"
 * ("kT_CMNRaceRanking"), "TextGamesPlayed", "TextWinRatio" (wins / games and the percentage, as in showOpponentStats),
 * "TextDisconnects" and "TextOverallRanking" ("kT_235OverallRanking"); the two ranking texts show the same word of the
 * record. Invalid rows get empty texts.
 *
 * @param idx  the player's index in the room list
 */
void cFEStateChatRoom::showSelectedPlayer(int idx)
{
    int flag = 0;
    cBXString playerName(LobbyMan_getUserName_p(LobbyMan_mLobbyMan, idx, &flag));
    char buf[0x400];
    tLobbyStats info;
    strcpy(mszPlayerName, playerName.Str);
    if (mpScreen == 0) {
        return;
    }
    int valid = 0;
    if (LobbyMan_getNumUsers(LobbyMan_mLobbyMan) > 0) {
        valid = idx < LobbyMan_getNumUsers(LobbyMan_mLobbyMan);
    }
    cUIText* title = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextPlayerName));
    if (title != 0) {
        cUIText* selectText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Txt_Select));
        cUIText* selectIcon = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2X));
        if (selectText != 0 && selectIcon != 0) {
            if (flag != 0) {
                selectIcon->setVisible(0);
                selectText->setVisible(0);
            } else {
                selectIcon->setVisible(1);
                selectText->setVisible(1);
            }
        }
        if (valid && playerName.getData()->DataLength > 0) {
            cUIText_setAsciiString(title, playerName.Str);
        } else {
            cUIText_setAsciiString(title, str_sp);
        }
    }
    LobbyMan_getUserInfo(LobbyMan_mLobbyMan, idx, &info);
    cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextRanking));
    if (uiText != 0) {
        if (valid) {
            sprintf2_v(buf, D_004A1B30, Loc1B25E0(str_kT_CMNRaceRanking), info.mRank);
            cUIText_setUnicodeString(uiText, buf);
        } else {
            cUIText_setAsciiString(uiText, str_empty_d);
        }
    }
    uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextGamesPlayed));
    if (uiText != 0) {
        if (valid) {
            sprintf2_v(buf, D_004A1B34, Loc1B25E0(str_kT_CMNGamesPlayed), info.mGamesPlayed);
            cUIText_setUnicodeString(uiText, buf);
        } else {
            cUIText_setAsciiString(uiText, str_empty_d);
        }
    }
    uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextWinRatio));
    if (uiText != 0) {
        if (valid) {
            int done = info.mWins;
            int total = info.mGamesPlayed;
            float pct = 0.0f;
            if (done < total) {
                pct = (float)done / (float)total * 100.0f;
            } else if (done != 0) {
                pct = 100.0f;
            }
            sprintf2_v(buf, D_004A1B38, Loc1B25E0(str_kT_CMNWinRatio), info.mWins, info.mGamesPlayed, fptodp(pct));
            cUIText_setUnicodeString(uiText, buf);
        } else {
            cUIText_setAsciiString(uiText, str_empty_d);
        }
    }
    uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextDisconnects));
    if (uiText != 0) {
        if (valid) {
            sprintf2_v(buf, D_004A1B3C, Loc1B25E0(str_kT_CMNDisconnects), info.mDisconnects);
            cUIText_setUnicodeString(uiText, buf);
        } else {
            cUIText_setAsciiString(uiText, str_empty_d);
        }
    }
    uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextOverallRanking));
    if (uiText != 0) {
        if (valid) {
            sprintf2_v(buf, D_004A1B40, Loc1B25E0(str_kT_235OverallRanking), info.mRank);
            cUIText_setUnicodeString(uiText, buf);
        } else {
            cUIText_setAsciiString(uiText, str_empty_d);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_addChatLine);
#ifdef SKIP_ASM
struct cUIText;
struct sList1A83D8;
extern "C" void trimAndRestoreTextScroll(cUITextScroll* list, int keep, unsigned int sel, int a3, int pos, int a5, int a6, int trim);
extern "C" void cUITextScroll_addAsciiString(cUITextScroll* text, char* str);
extern char str_colon_sp[];
struct cBXString;
extern "C" void* cBXString_Concat(void* self, const char* str);
extern "C" cBXString* cBXString_operatorPlusE1(cBXString* self, char** other);



/**
 * Appends a chat message ("name: text") to the chat history mpTextScrollChat.
 *
 * Only with a screen and the text box. Joins the event's mSender and mText with ": ", adds it
 * (cUITextScroll_addAsciiString) and keeps the last 64 lines with 6 visible (trimAndRestoreTextScroll), scrolling to the end when
 * the box was empty.
 *
 * @param info  the chat event
 */
// Shows the item's name and value text in the list and refreshes it.
void cFEStateChatRoom::addChatLine(online_ChatEvent* info)
{
    if (mpScreen == 0) {
        return;
    }
    cUITextScroll* list = mpTextScrollChat;
    if (list == 0) {
        return;
    }
    int lineCount = list->mLineSize;
    int first = lineCount == 0;
    int pos = list->mSelectedIndex;
    int lineOffset = list->mLinesOffset;
    cBXString text(info->mSender);
    text.Concat(str_colon_sp);
    text.operatorPlusE1(&info->mText);
    cUITextScroll_addAsciiString(mpTextScrollChat, text.Str);
    trimAndRestoreTextScroll(mpTextScrollChat, 0x40, 6, lineCount, pos, lineOffset, first, 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP235ChatRoom[];
extern char str_kT_HELP235InitiateChallenge[];
extern char str_kT_HELP235ChangePlayer[];
extern char str_kT_HELP235PlayerOptions[];
extern char str_kT_HELP235TypeMessages[];
extern char str_kT_BTNEAMessenger[];
extern char str_kT_HELPCmnPrevious[];
extern char str_kT_HELP235ScrollChat[];

/**
 * Fills the chat room's help popup (cFEStateChatRoom's vtable entry 25).
 *
 * 6 options; title "kT_HELP235ChatRoom", description InitiateChallenge, options ChangePlayer (3), PlayerOptions (0),
 * TypeMessages (6), "kT_BTNEAMessenger" (2), Previous (1) and ScrollChat (8).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateChatRoom::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 6);
    popup->muiScreenName = GetHashValue32(str_kT_HELP235ChatRoom);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP235InitiateChallenge));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELP235ChangePlayer), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELP235PlayerOptions), 0);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELP235TypeMessages), 6);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_BTNEAMessenger), 2);
    cFEStateNetHelpPopup_setOption(popup, 4, GetHashValue32(str_kT_HELPCmnPrevious), 1);
    cFEStateNetHelpPopup_setOption(popup, 5, GetHashValue32(str_kT_HELP235ScrollChat), 8);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" int LobbyMan_getNumUsers(void* self);
extern "C" void cUIMenu_setScrollableMenu(void* self, unsigned char a1);
extern char str_empty_d[];
extern char str_TextPlayerName[];
extern char str_PlayerListMenu[];
extern char str_Txt_Select[];
extern char str_TextRoomName[];
extern char str_TextChatWindowTitle[];
extern char str_kT_235MessageHistory[];
extern char str_TextAvailablePlayersTitle[];
extern char str_kT_235AvailablePlayers[];
extern char str_MenuChat[];
extern char str_kT_BTNSelect[];
extern char str_Txt_Options[];
extern char str_kT_BTNOptions[];
extern char str_Txt_Previous[];
extern char str_kT_BTNPrevious[];
extern char str_Txt_Buddies[];
extern char str_kT_BTNBuddies[];
extern char str_TextScrollChat[];
extern char str_qualitypct_d[];
extern char str_slider1[];
extern char str_slider2[];

/**
 * Binds the chat-room widgets as the screen creates them.
 *
 * "TextRoomName" becomes mpTextRoomName; the chat-window and available-players titles get "kT_235MessageHistory" and
 * "kT_235AvailablePlayers"; "TextPlayerName" starts empty; "PlayerListMenu" (bit 7, focus, scrollable by the LobbyMan
 * player count or 6) and "MenuChat" (focus) become mpMenu[0] and [1]; the button labels get "kT_BTNSelect",
 * "kT_BTNOptions", "kT_BTNPrevious" and "kT_BTNBuddies"; "slider1" and "slider2" (attribute bit 0) become mpSlider1 /
 * mpSlider2 and "TextScrollChat" mpTextScrollChat. Every widget is also checked against "quality1".."quality6" and
 * stored in mpQualityIcon.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateChatRoom::onWidgetCreate(cUIThing* obj)
{
    char buf[32];
    int id = obj->mHashName;
    if (id == GetHashValue32(str_TextRoomName)) {
        mpTextRoomName = (cUIText*)obj;
        obj->setVisible(1);
    } else if (id == GetHashValue32(str_TextChatWindowTitle)) {
        cUIText_setUnicodeStringByID((cUIText*)obj, GetHashValue32(str_kT_235MessageHistory));
        obj->setVisible(1);
    } else if (id == GetHashValue32(str_TextPlayerName)) {
        obj->setVisible(1);
        cUIText_setAsciiString((cUIText*)obj, str_empty_d);
    } else if (id == GetHashValue32(str_TextAvailablePlayersTitle)) {
        obj->setVisible(1);
        cUIText_setUnicodeStringByID((cUIText*)obj, GetHashValue32(str_kT_235AvailablePlayers));
    } else if (id == GetHashValue32(str_PlayerListMenu)) {
        obj->mAttr.mWrap = true;
        obj->setFocus(1);
        int n = LobbyMan_getNumUsers(LobbyMan_mLobbyMan);
        if (n <= 0) {
            cUIMenu_setScrollableMenu(obj, 6);
        } else {
            cUIMenu_setScrollableMenu(obj, n);
        }
        mpMenu[0] = (cUIMenu*)obj;
    } else if (id == GetHashValue32(str_MenuChat)) {
        obj->setFocus(1);
        mpMenu[1] = (cUIMenu*)obj;
    } else if (id == GetHashValue32(str_Txt_Select)) {
        cUIText_setUnicodeStringByID((cUIText*)obj, GetHashValue32(str_kT_BTNSelect));
    } else if (id == GetHashValue32(str_Txt_Options)) {
        cUIText_setUnicodeStringByID((cUIText*)obj, GetHashValue32(str_kT_BTNOptions));
    } else if (id == GetHashValue32(str_Txt_Previous)) {
        cUIText_setUnicodeStringByID((cUIText*)obj, GetHashValue32(str_kT_BTNPrevious));
    } else if (id == GetHashValue32(str_Txt_Buddies)) {
        cUIText_setUnicodeStringByID((cUIText*)obj, GetHashValue32(str_kT_BTNBuddies));
    } else if (id == GetHashValue32(str_slider1)) {
        mpSlider1 = (cUIScrollBar*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    } else if (id == GetHashValue32(str_TextScrollChat)) {
        mpTextScrollChat = (cUITextScroll*)obj;
    } else if (id == GetHashValue32(str_slider2)) {
        mpSlider2 = (cUIScrollBar*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    }
    for (int i = 0; i < 6; i++) {
        sprintf(buf, str_qualitypct_d, i + 1);
        if (id == GetHashValue32(buf)) {
            mpQualityIcon[i] = obj;
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onWidgetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int LobbyMan_getUserFlag(void* self, int idx);
extern "C" void LobbyMan_joinRoomAt(void* a, int b, const char* c);
extern "C" void cFEStateNet_openMessenger(cFEStateNet* self);
extern "C" void cFEStateChatRoom_handleKeyboardText(cFEStateChatRoom* self);
extern char str_PlayerListItempct_02d[];
extern char str_kT_POPUP231ExitingRoom[];

/**
 * Handles the chat-room widgets: picking a player, scrolling the list, leaving the room and sending chat.
 *
 * kONNEXT on a player row (id = the row's player) does nothing for LobbyMan_getUserFlag's players; otherwise makes that
 * player's name the selected user (cFEStateNet_setTargetUser) and opens their options (cFEStateNet_openUserPopup(.., 1)). kONGAINFOCUS /
 * kONLOSEFOCUS on a "PlayerListItem%02d" row scroll the list (cFEStateChatRoom_highlightRow with 1 / 0). kONPREV sets mbExiting, shows
 * "kT_POPUP231ExitingRoom" (no buttons, id 0x802) and leaves the room (LobbyMan_joinRoomAt(-1, 0)). kONMISC calls
 * cFEStateNet_openMessenger unless mAttrState bits 1-2 are set; kONKEYBOARDEND (keyboard done) sends the typed chat
 * (cFEStateChatRoom_handleKeyboardText); the rest go to the cFEStateNet handler. The parameter names are off: @p msg is the widget and @p ev
 * the event.
 *
 * @param msg  the widget (On Tour pWidget)
 * @param ev  the widget event (On Tour Event)
 */
void cFEStateChatRoom::onWidgetEvent(cUIThing* msg, unsigned int ev)
{
    char buf[32];
    int i;
    switch (ev) {
    case cUIState::kONNEXT: {
        int id = msg->mMiscData;
        if (LobbyMan_getUserFlag(LobbyMan_mLobbyMan, id) != 0) {
            return;
        }
        this->setTargetUser(LobbyMan_getUserName_p(LobbyMan_mLobbyMan, id, 0));
        this->openUserPopup(cFEStateNet_getTargetUser(((char*)this)), 1);
        return;
    }
    case cUIState::kONGAINFOCUS:
        for (i = 0; i < 6; i++) {
            sprintf(buf, str_PlayerListItempct_02d, i);
            int hash = msg->mHashName;
            if (hash == GetHashValue32(buf)) {
                this->highlightRow(i, 1);
                return;
            }
        }
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, msg, ev);
        return;
    case cUIState::kONLOSEFOCUS:
        for (i = 0; i < 6; i++) {
            sprintf(buf, str_PlayerListItempct_02d, i);
            int hash = msg->mHashName;
            if (hash == GetHashValue32(buf)) {
                this->highlightRow(i, 0);
                return;
            }
        }
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, msg, ev);
        return;
    case cUIState::kONPREV: {
        mbExiting = 1;
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 0;
        int hash = GetHashValue32(str_kT_POPUP231ExitingRoom);
        popup->info.mbReceivePrev = 0;
        popup->info.mtMessage.ui = hash;
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2050;
        this->showPopup((cScreenPopup*)popup);
        LobbyMan_joinRoomAt(LobbyMan_mLobbyMan, -1, 0);
        return;
    }
    case cUIState::kONMISC:
        if ((mAttrState & 6) == 0) {
            this->openMessenger();
        }
        return;
    case cUIState::kONKEYBOARDEND:
        this->handleKeyboardText();
        return;
    }
    cFEStateNet_onWidgetEvent((cFEStateNet*)this, msg, ev);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_handleKeyboardText);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void LobbyMan_sendChatMessage(void* self, void* a1);
extern "C" void BuddyMan_sendMessage(void* self, char* a1, void* a2);
char* cFEStateNet_getTargetUser(void* self);

static inline void* GetSession_001B33D8()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Sends what was typed in the chat room's keyboard: a chat line (keyboard id 4) or a private message (id 2).
 *
 * 4: LobbyMan_sendChatMessage(LobbyMan, the keyboard's mszEditString). 2: BuddyMan_sendMessage(BuddyMan, the name from cFEStateNet_getTargetUser
 * (mszTargetUser), the text), BuddyMan created or reconnected on demand.
 */
void cFEStateChatRoom::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    switch (keyboard->miMiscData) {
    case 4:
        LobbyMan_sendChatMessage(LobbyMan_mLobbyMan, keyboard->mszEditString);
        break;
    case 2:
        BuddyMan_sendMessage(GetSession_001B33D8(), this->getTargetUser(), mpKeyboard->mszEditString);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onGainTransition);
#ifdef SKIP_ASM
extern "C" void cUIScrollBar_setScrollVisibile(void* a, int b);
extern "C" void cFEStateChatRoom_selectPlayerByName(cFEStateChatRoom* self, void* a1);

/**
 * Prepares the chat room the first time it opens: hides both scroll bars, focuses both menus, shows own info.
 *
 * The info is cFEStateChatRoom_selectPlayerByName with LobbyMan's mPersona.
 *
 * @param bFirstTime  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 0
 */
bool cFEStateChatRoom::onGainTransition(int bFirstTime)
{
    if (bFirstTime != 0) {
        int i;
        cUIScrollBar_setScrollVisibile(mpSlider1, 0);
        cUIScrollBar_setScrollVisibile(mpSlider2, 0);
        for (i = 0; i < 2; i++) {
            if (mpMenu[i] != 0) {
                mpMenu[i]->setFocus(1);
            }
        }
        this->selectPlayerByName(LobbyMan_mLobbyMan->mPersona.Str);
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onGainFocus);
#ifdef SKIP_ASM
extern "C" void cFEStateChatRoom_updateQualityIcons(cFEStateChatRoom* self);

/**
 * Refreshes the connection-quality icons (cFEStateChatRoom_updateQualityIcons), then runs the cFEStateNet onGainFocus (cFEStateNet_onGainFocus).
 *
 * @param pPrevState  the state that had focus before (On Tour pPrevState)
 */
void cFEStateChatRoom::onGainFocus(cUIState* pPrevState)
{
    updateQualityIcons();
    cFEStateNet::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onWidgetMenu);
#ifdef SKIP_ASM
extern "C" void cFEStateChatRoom_refreshPlayerList(cFEStateChatRoom* self, int a1);

/**
 * Tracks the chat room's menu scrolling: kSCROLLUPDATE stores the new first row of the player list or the chat menu.
 *
 * For mpMenu[0] the value goes to miMenuScroll[0] and the player list is refilled (cFEStateChatRoom_refreshPlayerList(this, 0)); for
 * mpMenu[1] it goes to miMenuScroll[1].
 *
 * @param sender  the menu (On Tour pMenu)
 * @param event  the menu event (On Tour Event)
 * @param value  the new scroll index (On Tour index)
 * @return always 0x101
 */
int cFEStateChatRoom::onWidgetMenu(cUIMenu* sender, unsigned int event, unsigned int value)
{
    if (event == cUIMenu::kSCROLLUPDATE) {
        if (sender == (void*)mpMenu[0]) {
            miMenuScroll[0] = value;
            this->refreshPlayerList(0);
            return 257;
        }
        if (sender == (void*)mpMenu[1]) {
            miMenuScroll[1] = value;
        }
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onUserActionsPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
int GetHashValue32(char* str);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
char* cFEStateNet_getTargetUser(void* self);
extern "C" void cFEStateNet_openPlayerMessages(cFEStateNet* self, const char* a1, void* a2, int a3);
extern "C" void cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABC50(void* self, char* a1, int* out) __asm__("cFEStateNet_toggleBlockPlayer");
extern "C" void cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABE58(void* self, char* a1, int* out) __asm__("cFEStateNet_toggleBuddy");
extern "C" void cFEStateNet_showMaxBuddiesPopup(void* self);
extern "C" void cFEStateNet_challengePlayer(cFEStateNet* self, const char* a1, void* a2, int a3, int a4);
extern "C" void LobbyMan_reportAbuse(void* self, char* a1);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern char str_kT_POPUP235SubmittingAbuse[];

/**
 * Handles the chat room's 5-option user-actions popup (id 2059): challenge, message, messenger, block, report.
 *
 * The player is mszTargetUser (cFEStateNet_getTargetUser). kONSCREENPOPUPOPTION0 challenges him (cFEStateNet_challengePlayer); OPTION1 closes
 * the popup and reads or sends messages (cFEStateNet_openPlayerMessages); OPTION2 adds/removes him in the messenger (cFEStateNet_toggleBuddy)
 * and OPTION3 blocks/unblocks (cFEStateNet_toggleBlockPlayer), both showing "MaxBuddiesExceeded" (cFEStateNet_showMaxBuddiesPopup) on
 * kBuddyRosterFull, else closing the popup; OPTION4 clears mUserPopupOpen, reports him for abuse (LobbyMan_reportAbuse) and
 * shows the button-less "kT_POPUP235SubmittingAbuse" popup (id 2053, no back), then also reaches
 * cFEStateNet_onPopupEvent. The existing comment calls this a memory-card result
 * handler.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateChatRoom::onUserActionsPopupEvent(cUIState* popup, int kind)
{
    int messengerErr;
    int blockErr;
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
        this->challengePlayer(this->getTargetUser(), popup, kind, 0);
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, kind);
        this->openPlayerMessages(this->getTargetUser(), popup, kind);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABE58(
                ((cFEStateNet*)this), this->getTargetUser(), &messengerErr);
        if (messengerErr == kBuddyRosterFull) {
            this->showMaxBuddiesPopup();
        } else {
            cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, kind);
        }
        break;
    case cUIState::kONSCREENPOPUPOPTION3:
        cFEStateNetMessenger_onOfflineUserActionsPopupEvent_ABC50(((cFEStateNet*)this), this->getTargetUser(),
                                                                  &blockErr);
        if (blockErr == kBuddyRosterFull) {
            this->showMaxBuddiesPopup();
        } else {
            cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, kind);
        }
        break;
    case cUIState::kONSCREENPOPUPOPTION4: {
        mUserPopupOpen = 0;
        LobbyMan* mc = LobbyMan_mLobbyMan;
        LobbyMan_reportAbuse(mc, this->getTargetUser());
        cScreenPopup* abusePopup = (cScreenPopup*)this->createPopup();
        abusePopup->info.meType = 0;
        abusePopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP235SubmittingAbuse);
        abusePopup->info.mtMessage.eType = 3;
        abusePopup->info.miMiscData = 2053;
        abusePopup->info.mbReceivePrev = 0;
        this->showPopup((cScreenPopup*)abusePopup);
    }
    default:
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, kind);
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onChallengeSetupPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect(cFEStateOnlineCharacterSelect* self,
        cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cUIStateStack_popToFloor(void* p);
extern const char str_cFEStateOnlineCharacterSelect[];

/**
 * Handles events from the challenge setup popup (id 2048) in the chat room: kONSCREENPOPUPOPTION0 opens rider select.
 *
 * On kONSCREENPOPUPOPTION0 marks the popups on the engine's state stack for removal (cUIStateStack_popToFloor, stopping
 * at a state with bit 15 of mAttrState set) and pushes a new cFEStateOnlineCharacterSelect; other events go to
 * cFEStateNet_onPopupEvent. cFEStateChatRoom_onChallengeReceivedPopupEvent has the same body.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateChatRoom::onChallengeSetupPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cUIStateStack_popToFloor(&mpEngine->mStateStack);
        cFEStateNet_pushState(((cFEStateNet*)this),
                cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect((cFEStateOnlineCharacterSelect*)cMemMan_alloc(1764, str_cFEStateOnlineCharacterSelect, 0x100, 0), mpEngine));
    } else {
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onChallengeReceivedPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect(cFEStateOnlineCharacterSelect* self,
        cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cUIStateStack_popToFloor(void* p);
extern const char str_cFEStateOnlineCharacterSelect[];

/**
 * Handles events from the received-challenge popup (id 2049) in the chat room: kONSCREENPOPUPOPTION0 opens rider
 * select.
 *
 * Same body as cFEStateChatRoom_onChallengeSetupPopupEvent: on kONSCREENPOPUPOPTION0 cUIStateStack_popToFloor on the engine's state stack and a new
 * cFEStateOnlineCharacterSelect; other events go to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateChatRoom::onChallengeReceivedPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cUIStateStack_popToFloor(&mpEngine->mStateStack);
        cFEStateNet_pushState(((cFEStateNet*)this),
                cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect((cFEStateOnlineCharacterSelect*)cMemMan_alloc(1764, str_cFEStateOnlineCharacterSelect, 0x100, 0), mpEngine));
    } else {
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateChatRoom_onUserActionsPopupEvent(cFEStateChatRoom* self, cUIState* a1, int a2);
extern "C" void cFEStateChatRoom_onChallengeSetupPopupEvent(cFEStateChatRoom* self, cUIState* a1, int a2);
extern "C" void cFEStateChatRoom_onChallengeReceivedPopupEvent(cFEStateChatRoom* self, cUIState* a1, int a2);

/**
 * Hands a popup's event in the chat room to the handler for that popup's id.
 *
 * 0x80B cFEStateChatRoom_onUserActionsPopupEvent, 0x800 cFEStateChatRoom_onChallengeSetupPopupEvent, 0x801 cFEStateChatRoom_onChallengeReceivedPopupEvent, any other the cFEStateNet handler (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateChatRoom::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case 2059:
        this->onUserActionsPopupEvent(pPopup, Event);
        break;
    case 0x800:
        this->onChallengeSetupPopupEvent(pPopup, Event);
        break;
    case 2049:
        this->onChallengeReceivedPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onInputBegin);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void cFEStateNet_openKeyboardWithLabelID(cFEStateNet* self, void* a1, int a2, char* a3, int a4, int a5, int a6);
extern "C" void cKeyboardPopup_setIncludeKey(void* self, int i, int v, int mode);
extern "C" void cKeyboardPopup_setIncludeQuickKeyRow(void* self, int v);
extern char str_kT_POPUP235Chat[];
extern char str_empty_d[];

/**
 * Opens the chat keyboard when L1 is pressed in the chat room.
 *
 * When the input's slot 27 (isLShift1) is set, opens the keyboard (cFEStateNet_openKeyboardWithLabelID) titled "kT_POPUP235Chat", empty, at
 * most 63 characters, as a regular keyboard (meType 0) with key 0x4B included and mbReferEventsToParent set.
 *
 * @param obj  the input (On Tour cUIInput* pInput)
 * @return true when the keyboard was opened (input consumed), else false
 */
bool cFEStateChatRoom::onInputBegin(cUIInput* obj)
{
    if (obj->isLShift1() != 0) {
        this->openKeyboardWithLabelID(0, GetHashValue32(str_kT_POPUP235Chat), str_empty_d, 0, 4, 0x3F);
        mpKeyboard->meType = 0;
        cKeyboardPopup_setIncludeQuickKeyRow(mpKeyboard, 1);
        cKeyboardPopup_setIncludeKey(mpKeyboard, 75, 1, 2);
        mpKeyboard->mbReferEventsToParent = 1;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_selectPlayerByName);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);
extern "C" int LobbyMan_getNumUsers(void* self);
extern "C" const char* LobbyMan_getUserName(void* self, int idx, int a2);
extern "C" int strcmp(const char* a, const char* b);
extern char str_PlayerListMenu[];

/**
 * Selects the named player in the chat room's "PlayerListMenu".
 *
 * Only with a screen; compares @p name with each room player's name (LobbyMan_getUserName) exactly (strcmp) and does
 * nothing when none matches.
 *
 * @param name  the player name
 */
void cFEStateChatRoom::selectPlayerByName(void* name)
{
    if (mpScreen != 0) {
        int sel = -1;
        int i = 0;
        int n = LobbyMan_getNumUsers(LobbyMan_mLobbyMan);
        for (; i < n; i++) {
            if (strcmp(LobbyMan_getUserName(LobbyMan_mLobbyMan, i, 0), (const char*)name) == 0) {
                sel = i;
                break;
            }
        }
        if (sel >= 0) {
            cUIMenu_setSelectedByIndex(cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_PlayerListMenu)), sel);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_onNetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int GetHashValue32(char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" void cFEStateChatRoom_refreshPlayerList(cFEStateChatRoom* self, int a1);
extern "C" void cFEStateChatRoom_selectPlayerByName(cFEStateChatRoom* self, void* a1);
extern "C" cFEStateLobbyMenu* cFEStateLobbyMenu_cFEStateLobbyMenu(cFEStateLobbyMenu* self, cUIEngine* a1);
extern "C" void cFEStateChatRoom_addChatLine(cFEStateChatRoom* self, void* a1);
extern "C" int LobbyMan_getRoomName(void* self);
char* cFEStateNet_getTargetUser(void* self);
extern "C" void cFEStateNet_refreshUserPopup(cFEStateNet* self, const char* a1, int a2);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern char str_cFEStateLobbyMenu[];
extern char str_kT_POPUP235Abuse[];
extern char str_kT_BTNOK[];

/**
 * Handles online events in the chat room (cFEStateChatRoom's vtable entry 31).
 *
 * 224 (player list changed) and kNetEvent_RankListUpdate rebuild the player list and re-select mszPlayerName
 * (cFEStateChatRoom_refreshPlayerList(.., 1); 224 selects a saved copy again with cFEStateChatRoom_selectPlayerByName). kNetEvent_RoomSelected pushes a
 * cFEStateLobbyMenu when not in a room (LobbyMan_getRoomName), else rebuilds the list. 232 shows "kT_POPUP235Abuse" (OK, id
 * 2052). kNetEvent_Chat adds a chat line (cFEStateChatRoom_addChatLine) unless mbExiting. 234-240, kNetEvent_BuddyRosterUpdate,
 * kNetEvent_BuddyAdd and kNetEvent_BuddyDelete refresh the user-actions popup (cFEStateNet_refreshUserPopup(.., mszTargetUser, 1));
 * anything else does that and goes to cFEStateNet_onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 * @return 0, or cFEStateNet_onNetEvent's result
 */
int cFEStateChatRoom::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    case 0xE0: {
        char buf[32];
        strcpy(buf, (char*)&mszPlayerName);
        refreshPlayerList(1);
        selectPlayerByName(buf);
        break;
    }
    case kNetEvent_RoomSelected:
        if (LobbyMan_getRoomName(LobbyMan_mLobbyMan) == 0) {
            cFEStateNet_pushState(this, cFEStateLobbyMenu_cFEStateLobbyMenu(
                                    (cFEStateLobbyMenu*)cMemMan_alloc(2948, str_cFEStateLobbyMenu, 0, 0),
                                    mpEngine));
            break;
        }
        refreshPlayerList(1);
        break;
    case 232: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP235Abuse);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2052;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_Chat:
        if (mbExiting == 0) {
            addChatLine((online_ChatEvent*)data);
        }
        break;
    case kNetEvent_RankListUpdate:
        refreshPlayerList(1);
        break;
    case 234: case 235: case 236: case 237: case 238: case 239: case 0xF0:
    case kNetEvent_BuddyRosterUpdate: case kNetEvent_BuddyAdd: case kNetEvent_BuddyDelete:
        this->refreshUserPopup(cFEStateNet_getTargetUser(this), 1);
        break;
    default:
        this->refreshUserPopup(cFEStateNet_getTargetUser(this), 1);
        return cFEStateNet::onNetEvent(msgId, data);
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_updateQualityIcons);
#ifdef SKIP_ASM
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void showQualityMeter(void* self, int a1, int a2);
extern "C" int LobbyMan_getNumUsers(void* self);
extern "C" int LobbyMan_getUserFlag(void* self, int idx);
extern "C" void LobbyMan_getUserInfo(void* self, int idx, void* info);
extern char str_PlayerListItempct_02d[];

// tLobbyStats (online/lobbyman.h) with room to spare: its member names.
/**
 * Updates the chat room's 6 connection-quality icons for the visible player rows.
 *
 * Row i shows player miMenuScroll[0] + i. Its mpQualityIcon[i] is hidden past the end of the list or when the player's
 * user-list flag (bit 21, LobbyMan_getUserFlag) is set; otherwise it is shown and drawn as meter i (showQualityMeter) from the
 * player's mPing (LobbyMan_getUserInfo). The "PlayerListItem%02d" name it formats for each row is not
 * used.
 *
 */
void cFEStateChatRoom::updateQualityIcons()
{
    char buf[32];
    tLobbyStats info;
    int n = LobbyMan_getNumUsers(LobbyMan_mLobbyMan);
    int i;
    for (i = 0; i < 6; i++) {
        int idx = miMenuScroll[0] + i;
        sprintf(buf, str_PlayerListItempct_02d, i);
        if (idx < n) {
            int userListFlag = LobbyMan_getUserFlag(LobbyMan_mLobbyMan, idx);
            mpQualityIcon[i]->setVisible(1);
            if (userListFlag != 0) {
                mpQualityIcon[i]->setVisible(0);
            } else {
                LobbyMan_getUserInfo(LobbyMan_mLobbyMan, idx, &info);
                showQualityMeter(mpScreen, i, info.mPing);
            }
        } else {
            mpQualityIcon[i]->setVisible(0);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateChatRoom_highlightRow);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void cFEStateChatRoom_showSelectedPlayer(cFEStateChatRoom* self, int a1);
extern "C" int LobbyMan_getNumUsers(void* self);
extern "C" void cUIScrollBar_setValues(void* a0, int a1, int a2, int a3);
extern "C" void cUIThing_getAbsPosition(void* text, void* out);
extern char str_PlayerListItempct_02d[];
extern char str_whitebarpct_02d[];
extern char str_hl[];

static inline cUIText* Get1B3D20(cUIState* self, char* name)
{
    return cUIScreen_getObjectByHashName(self->mpScreen, GetHashValue32(name));
}

/**
 * Highlights a row of the chat room's player list and shows that player's info.
 *
 * Only with a screen. First updates the list's scroll bar (cUIScrollBar_setValues on mpSlider1 with miMenuScroll[0], 6
 * rows and the player count). Returns when row "PlayerListItem%02d" is missing for an index 0-5. Otherwise colours the
 * 6 rows black (vtable entry 11, setColour) and, when "hl" exists, hides it (@p on 0) or moves it to row
 * "whitebar%02d"'s absolute position plus (2, 3) (cUIThing_getAbsPosition), shows it, shows the row's player (cFEStateChatRoom_showSelectedPlayer with
 * the row's miMiscData) and colours the row white.
 *
 * @param idx  the visible row (0-5; -1 for none)
 * @param on  non-zero to show the highlight
 */
void cFEStateChatRoom::highlightRow(int idx, int on)
{
    char name[32];
    if (mpScreen == 0) {
        return;
    }
    sprintf(name, str_PlayerListItempct_02d, idx);
    cUIText* sel = Get1B3D20(this, name);
    cUIScrollBar_setValues(mpSlider1, miMenuScroll[0], 6, LobbyMan_getNumUsers(LobbyMan_mLobbyMan));
    if (sel == 0) {
        if (idx >= 0) {
            if (idx < 6) {
                return;
            }
        }
    }
    int i;
    for (i = 0; i < 6; i++) {
        sprintf(name, str_PlayerListItempct_02d, i);
        Get1B3D20(this, name)->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    }
    cUIText* hl = Get1B3D20(this, str_hl);
    if (hl == 0) {
        return;
    }
    if (on == 0) {
        hl->setVisible(0);
        return;
    }
    sprintf(name, str_whitebarpct_02d, idx);
    cUIText* whiteBar = Get1B3D20(this, name);
    if (whiteBar == 0) {
        return;
    }
    t3Vector pos;
    whiteBar->getAbsPosition(&pos);
    pos.x += 2.0f;
    pos.y += 3.0f;
    hl->mPosition = pos;
    hl->setVisible(1);
    showSelectedPlayer(sel->mMiscData);
    sel->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_cFEStateNetConfig);
#ifdef SKIP_ASM
extern cMemCard* cFEStateNetConfig_memCard;

/**
 * Constructs the network-configuration screen state ("200net_config") and creates the network configuration object.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet, no parent state), zeroes the selection, setting count, list
 * boxes, menu, widgets, popup text, auth-error texts and state, clears mNeedsLobby, stores cFEStateNetConfig_vtbl and
 * mHashName 0x31, then stores cMemCard::CreateInstance()'s card in cFEStateNetConfig_memCard (the card the connect
 * state machine drives; cMemCard::DeleteInstance deletes it) and initialises it (Init). miWaitFrames starts at -1.
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine), passed to the cFEStateNet constructor
 */
cFEStateNetConfig::cFEStateNetConfig(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    miSelectedSetting = 0;
    miNumSettings = 0;
    mbCancelled = 0;
    mpLBAdapters = 0;
    mpLBSettings = 0;
    mpMenuConfig = 0;
    mpConfigRectangle = 0;
    mpNoConfiguration = 0;
    mbAuthFailed = 0;
    mpustrPopupText = 0;
    miState = 0;
    mpustrAuthError[0] = 0;
    mpustrAuthError[1] = 0;
    mpustrAuthError[2] = 0;
    mNeedsLobby = 0;
    mHashName = 49;
    cMemCard* memCard = cMemCard::CreateInstance();
    cFEStateNetConfig_memCard = memCard;
    memCard->Init();
    miWaitFrames = -1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", _$_17cFEStateNetConfig);
#ifdef SKIP_ASM
void cMemMan_free(void* p);
// PORT: unit declares cFEStateNet__cFEStateNet with one arg; the body takes (self, flags)
extern "C" void cFEStateNet__cFEStateNet_dtor(void* self, int flags) __asm__("_$_11cFEStateNet");
// cFEStateNetConfig_memCard is declared earlier in the unit (a cMemCard*, see cFEStateNetConfig_cFEStateNetConfig)

/**
 * Destroys the network configuration state: frees its three authentication error texts and its popup text, and deletes
 * the shared memory-card instance (cFEStateNetConfig_memCard); the cFEStateNet part does the rest and frees it when
 * asked.
 */
cFEStateNetConfig::~cFEStateNetConfig()
{
    if (mpustrAuthError[0] != 0) {
        cMemMan_free(mpustrAuthError[0]);
        mpustrAuthError[0] = 0;
    }
    if (mpustrAuthError[1] != 0) {
        cMemMan_free(mpustrAuthError[1]);
        mpustrAuthError[1] = 0;
    }
    if (mpustrAuthError[2] != 0) {
        cMemMan_free(mpustrAuthError[2]);
        mpustrAuthError[2] = 0;
    }
    if (mpustrPopupText != 0) {
        cMemMan_free(mpustrPopupText);
        mpustrPopupText = 0;
    }
    if (cFEStateNetConfig_memCard != 0) {
        cMemCard::DeleteInstance(cFEStateNetConfig_memCard);
        cFEStateNetConfig_memCard = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cGameComm_destroy();
extern "C" void cFEStateNetConfig_rescanConfigs(cFEStateNetConfig* self, int a1);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
void cSSXAudio_StopSong(void* self);
extern char str_200net_config[];

/**
 * Opens the "200net_config" screen, shuts down any game comm session and resets the configuration menu.
 *
 * Adds the screen by hash (cUIEngine_addScreenByHashName) into mpScreen and plays its frame 0; calls cGameComm_destroy
 * (cGameComm destroy) when cGameComm_mGameComm is set; cFEStateNetConfig_rescanConfigs selects menu row 0, clears cFEStateNetConfig_cardDevice and
 * calls cSSXAudio_PlayCharSelSong(gSSXAudio); finally cSSXAudio_StopSong(gSSXAudio).
 */
void cFEStateNetConfig::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, ((cFEStateNet*)this), GetHashValue32(str_200net_config), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    if (cGameComm_mGameComm != 0) {
        cGameComm_destroy();
    }
    this->rescanConfigs(0);
    cSSXAudio_StopSong(cAudioInterface_bxAudio());
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onDestroyScreen);
#ifdef SKIP_ASM
void* cUIState_onDestroyScreen(void* self);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_PlayCharSelSong(void*);

/**
 * Closes the network-configuration screen: the cUIState handler, then cSSXAudio_PlayCharSelSong(gSSXAudio) (an audio bank
 * call).
 */
void cFEStateNetConfig::onDestroyScreen()
{
    cUIState_onDestroyScreen(this);
    cSSXAudio_PlayCharSelSong(cAudioInterface_bxAudio());
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_startConnect__FPv);
#ifdef SKIP_ASM
/**
 * Starts the connect sequence of the network-configuration screen: sets miState to 6.
 *
 * cFEStateNetConfig_onUpdate then re-checks the memory card (states 6-8) and connects in cFEStateNetConfig_connectWithSelectedConfig.
 */
void cFEStateNetConfig::startConnect()
{
    miState = 6;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onUpdate);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cFEStateNet_onUpdate(cFEStateNet* self);
extern "C" void cFEStateNetConfig_showCardErrorPopup(cFEStateNetConfig* self, int a1, int a2, int a3);
extern "C" void cFEStateNetConfig_showConfigLists(cFEStateNetConfig* self, int a1);
extern "C" void cFEStateNetConfig_checkCardAndLoadConfigs(cFEStateNetConfig* self);
extern "C" void cFEStateNetConfig_checkCardSlot(cFEStateNetConfig* self);
extern "C" void cFEStateNetConfig_connectWithSelectedConfig(cFEStateNetConfig* self);
extern "C" int cUIStateStack_popToState(void* p);
void cPS2MemCard_selectDevice(void* self, int a1);
extern int cFEStateNetConfig_cardDevice;



/**
 * Runs one frame of the network-configuration state: updates the network object and steps the connect state
 * machine.
 *
 * Updates the memory card cFEStateNetConfig_memCard (cMemCard::Update) each frame, then by miState: 1 -> 2; 2 (card
 * not busy, cMemCard::IsBusy) cPS2MemCard_selectDevice(card, cFEStateNetConfig_cardDevice), -> 3; 3 (idle)
 * cFEStateNetConfig_checkCardSlot; 4 cFEStateNetConfig_checkCardAndLoadConfigs; 5 counts miWaitFrames down and, when it
 * runs out, either reports error popup 0x842 (no card, IsAvailable1: cFEStateNetConfig_showConfigLists(self, -1),
 * cFEStateNetConfig_showCardErrorPopup(self, 0x842, 0x18, cFEStateNetConfig_cardDevice)) or
 * pops the state stack (cUIStateStack_popToState on mpEngine + 0x18), then returns to 0; while still waiting it falls through
 * to state 0, which (idle) checks the device cFEStateNetConfig_cardDevice (CheckDevice). States 6 -> 7, 7 (idle)
 * cPS2MemCard_selectDevice, -> 8,
 * 8 (idle) cFEStateNetConfig_connectWithSelectedConfig (connect with the chosen setting). Ends with the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateNetConfig::onUpdate()
{
    if (cFEStateNetConfig_memCard != 0) {
        cFEStateNetConfig_memCard->Update();
    }
    switch (miState) {
    case 1:
        miState = 2;
        break;
    case 2:
        if (cFEStateNetConfig_memCard->IsBusy() == 0) {
            cPS2MemCard_selectDevice(cFEStateNetConfig_memCard, cFEStateNetConfig_cardDevice);
            miState = 3;
        }
        break;
    case 3:
        if (cFEStateNetConfig_memCard->IsBusy() == 0) {
            this->checkCardSlot();
        }
        break;
    case 4:
        this->checkCardAndLoadConfigs();
        break;
    case 5:
        if ((miWaitFrames)-- < 0) {
            if (cFEStateNetConfig_memCard->IsAvailable1() == 0) {
                this->showConfigLists(-1);
                this->showCardErrorPopup(2114, 0x18, cFEStateNetConfig_cardDevice);
            } else {
                cUIStateStack_popToState(&mpEngine->mStateStack);
            }
            miState = 0;
            break;
        }
    case 0:
        if (cFEStateNetConfig_memCard->IsBusy() == 0) {
            cFEStateNetConfig_memCard->CheckDevice(cFEStateNetConfig_cardDevice);
        }
        break;
    case 6:
        miState = 7;
        break;
    case 7:
        if (cFEStateNetConfig_memCard->IsBusy() == 0) {
            cPS2MemCard_selectDevice(cFEStateNetConfig_memCard, cFEStateNetConfig_cardDevice);
            miState = 8;
        }
        break;
    case 8:
        if (cFEStateNetConfig_memCard->IsBusy() == 0) {
            this->connectWithSelectedConfig();
        }
        break;
    }
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_checkCardAndLoadConfigs);
#ifdef SKIP_ASM
// cFEStateNetConfig_memCard is declared earlier in the unit (a cMemCard*, see cFEStateNetConfig_cFEStateNetConfig)
extern "C" void cFEStateNetConfig_showCardErrorPopup(cFEStateNetConfig* self, int a1, int a2, int a3);
extern "C" void cFEStateNetConfig_loadConfigs(cFEStateNetConfig* self);
extern "C" void cFEStateNetConfig_showConfigLists(cFEStateNetConfig* self, int a1);


/**
 * Runs miState 4 of the network-configuration screen: loads the configurations once the card is ready.
 *
 * Asks the memory card cFEStateNetConfig_memCard (cMemCard::CreateInstance) whether the card is formatted (IsFormatted)
 * and available (IsAvailable1). Unformatted: miState 0, the no-configuration view
 * (cFEStateNetConfig_showConfigLists(.., -1))
 * and popup 2112 "not formatted" (cFEStateNetConfig_showCardErrorPopup with error 20 and slot -1, so the text shows slot "0"; likely bug).
 * Available: loads the configurations (cFEStateNetConfig_loadConfigs). Otherwise miState 0, the no-configuration view and popup 2112
 * "not detected" (error 2).
 */
void cFEStateNetConfig::checkCardAndLoadConfigs()
{
    int cardAvailable = cFEStateNetConfig_memCard->IsAvailable1();
    if (cFEStateNetConfig_memCard->IsFormatted() == 0) {
        miState = 0;
        showConfigLists(-1);
        showCardErrorPopup(2112, 20, -1);
    } else if (cardAvailable != 0) {
        loadConfigs();
    } else {
        miState = 0;
        showConfigLists(-1);
        showCardErrorPopup(2112, 2, -1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_checkCardSlot);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern int cFEStateNetConfig_cardDevice;

extern "C" void cFEStateNetConfig_showCheckingCardPopup_4470(void* self, int a1) __asm__("cFEStateNetConfig_showCheckingCardPopup");

extern cMemCard* cFEStateNetConfig_memCard;

extern "C" void cFEStateNetConfig_reportLoadResult_4470(void* self, int err) __asm__("cFEStateNetConfig_reportLoadResult");

/**
 * Runs miState 3 of the network-configuration screen: checks the card in the current slot, trying slot 2 next.
 *
 * cFEStateNetConfig_cardDevice is the memory-card slot (0 or 1). When the card (the memory card object cFEStateNetConfig_memCard (cMemCard_CreateInstance,
 * cMemCard::CreateInstance)) is not available or not formatted on slot 1 the check moves to slot 2 (cFEStateNetConfig_cardDevice = 1, the
 * "checking" popup cFEStateNetConfig_showCheckingCardPopup(.., 2), miState 2; an unformatted card also sets miResult to -200). When slot 2 fails
 * as well miState becomes 0 and, unless miResult is 1, the slot goes back to 0 and cFEStateNetConfig_reportLoadResult reports miResult; with
 * miResult 1 it shows popup 2112 "not detected" (missing card) or 2113 "not formatted" for slot 2. A usable card sets
 * miState 4.
 *
 */
void cFEStateNetConfig::checkCardSlot()
{
    int k;
    int result;
    if (cFEStateNetConfig_memCard->IsAvailable1() == 0) {
        k = cFEStateNetConfig_cardDevice;
        if (k == 0) {
            cFEStateNetConfig_cardDevice = 1;
            cFEStateNetConfig_showCheckingCardPopup_4470(((char*)this), 2);
            miState = 2;
        } else {
            result = miResult;
            miState = 0;
            if (result != 1) {
                cFEStateNetConfig_cardDevice = (k + 1) % 2;
                cFEStateNetConfig_reportLoadResult_4470(((char*)this), result);
            } else {
                showConfigLists(-1);
                showCardErrorPopup(2112, 2, -1);
            }
        }
    } else {
        if (cFEStateNetConfig_memCard->IsFormatted() == 0) {
            k = cFEStateNetConfig_cardDevice;
                if (k == 0) {
                miResult = -200;
                cFEStateNetConfig_cardDevice = 1;
                cFEStateNetConfig_showCheckingCardPopup_4470(((char*)this), 2);
                miState = 2;
            } else {
                result = miResult;
                miState = 0;
                if (result != 1) {
                    cFEStateNetConfig_cardDevice = (k + 1) % 2;
                    cFEStateNetConfig_reportLoadResult_4470(((char*)this), result);
                } else {
                    showCardErrorPopup(2113, 20, 1);
                }
                showConfigLists(-1);
            }
        } else {
            miState = 4;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_connectWithSelectedConfig);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNetConfig_showConfigLists(cFEStateNetConfig* self, int a1);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" int* lobbyman_getConnMan();
extern "C" void cConnMan_connect(void* self, int a1);
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...); the unit declares a 3-arg view
extern "C" void sprintf1_1B45E8(void* str, int fmt, ...) __asm__("sprintf1");
extern cMemCard* cFEStateNetConfig_memCard;
extern int cFEStateNetConfig_cardDevice;
extern char str_kT_POPUPCMNYourNetwork[];
extern char str_kT_MEMFENotDetectedFile[];
extern char str_kT_POPUP200ConnectingISP[];
extern char str_kT_CMNContinue[];
extern char str_kT_BTNCancel[];

struct sVEntry_001B45E8 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc1B45E8(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001B45E8* vt = (sVEntry_001B45E8*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}


/**
 * Runs miState 8 of the network-configuration screen: connects with the chosen configuration, or reports a missing
 * card.
 *
 * No card available (the memory card cFEStateNetConfig_memCard's IsAvailable1, cMemCard::CreateInstance's card):
 * miState 0, the no-configuration view (cFEStateNetConfig_showConfigLists(.., -1)) and a one-option popup ("kT_CMNContinue", id 2115, no
 * back) with "kT_MEMFENotDetectedFile" for slot cFEStateNetConfig_cardDevice + 1. Otherwise shows "kT_POPUP200ConnectingISP" with Cancel
 * (id 2062), starts the connection with configuration miSelectedSetting (cConnMan_connect on lobbyman_getConnMan()) and sets
 * miState 0.
 */
void cFEStateNetConfig::connectWithSelectedConfig()
{
    if (cFEStateNetConfig_memCard->IsAvailable1() == 0) {
        miState = 0;
        showConfigLists(-1);
        char* buf = (char*)&mustrPopupText[0];
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        int name = Loc1B45E8(str_kT_POPUPCMNYourNetwork);
        sprintf1_1B45E8(buf, Loc1B45E8(str_kT_MEMFENotDetectedFile), cFEStateNetConfig_cardDevice + 1, name);
        popup->info.mtMessage.pustr = (const unsigned short*)buf;
        popup->info.mtMessage.eType = 1;
        popup->info.meType = 1;
        popup->info.setPopupOptionNames2(0, GetHashValue32(str_kT_CMNContinue));
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = 2115;
        this->showPopup(popup);
    } else {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP200ConnectingISP);
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2062;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNCancel));
        this->showPopup(popup);
        cConnMan_connect(lobbyman_getConnMan(), miSelectedSetting);
        miState = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_showCheckingCardPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void usprintf(char* buf, const char* fmt, int a2);
extern "C" void sprintf1(void* str, int a1, char* buf);
extern char str_pct_d_b[];
extern char str_kT_MEMFECheckingCardPS2[];


/**
 * Shows the button-less "kT_MEMFECheckingCardPS2" popup for a memory-card slot (id 2111).
 *
 * Formats the localised text with the slot number into mustrPopupText; the popup has mbPassUpdate set, no back and
 * default option 0.
 *
 * @param cardSlot  slot number shown (1 or 2)
 */
void cFEStateNetConfig::showCheckingCardPopup(int cardSlot)
{
    char buf[32];
    char* str = (char*)&mustrPopupText;
    usprintf(buf, str_pct_d_b, cardSlot);
    cFELocale* locale = SSXApp->FELocale;
    sVEntry<int(void* self, int hash)>* vt = (sVEntry<int(void* self, int hash)>*)VPTR_OF(cUILocaleInterface, locale);
    void* obj = vthis(locale, vt[4]);
    sprintf1(str, vt[4].fn(obj, GetHashValue32(str_kT_MEMFECheckingCardPS2)), buf);
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    // stores
    popup->info.meType = 0;
    popup->info.mtMessage.pustr = (const unsigned short*)str;
    popup->info.mtMessage.eType = 1;
    popup->info.mbPassUpdate = 1;
    popup->info.miMiscData = 2111;
    popup->info.mbReceivePrev = 0;
    popup->info.miDefaultOption = 0;
    // end
    showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_showCardErrorPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
// PORT: sprintf1 / usprintf are varargs formatters (dst, fmt, ...); the unit declares 3-arg views
extern "C" void sprintf1_1B4888(void* str, int fmt, ...) __asm__("sprintf1");
extern "C" void usprintf_1B4888(char* buf, const char* fmt, ...) __asm__("usprintf");
extern char str_pct_d_b[];
extern char str_kT_MEMOVNotFormattedPS2[];
extern char str_kT_MEMOVRetry[];
extern char str_kT_POPUPCMNYourNetwork[];
extern char str_kT_MEMFENotDetectedFile[];
extern char str_kT_MEMFECorruptPS2[];
extern char str_kT_POPUP200DifferentPS2[];
extern char str_kT_CMNContinue[];
extern char str_kT_BTNCancel[];

struct sVEntry_001B4888 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc1B4888(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001B4888* vt = (sVEntry_001B4888*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}

/**
 * Shows a two-option memory-card error popup on the network-configuration screen: Retry, then Continue or Cancel.
 *
 * The text goes to mustrPopupText. @p cardError 2: "kT_MEMFENotDetectedFile" ("kT_POPUPCMNYourNetwork", slot @p
 * cardSlot + 1, or 1 when it is -1; a given slot makes the second option Cancel); 20 "kT_MEMOVNotFormattedPS2" (slot +
 * 1); 24 "kT_MEMFECorruptPS2"; 6 "kT_POPUP200DifferentPS2". Other codes leave the message unset. No back; the events go
 * to cFEStateNetConfig_onCardErrorPopupEvent (ids 2112-2114).
 *
 * @param popupId  popup id (2112-2114)
 * @param cardError  error kind (2, 6, 20 or 24)
 * @param cardSlot  0-based slot, or -1
 */
void cFEStateNetConfig::showCardErrorPopup(int popupId, int cardError, int cardSlot)
{
    char buf[0x20];
    int flag = 0;
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    cPopupInfo* sub = &popup->info;
    switch (cardError) {
    case 2:
        if (cardSlot == -1) {
            char* dst = (char*)&mustrPopupText;
            cardSlot = 1;
            int name = Loc1B4888(str_kT_POPUPCMNYourNetwork);
            sprintf1_1B4888(dst, Loc1B4888(str_kT_MEMFENotDetectedFile), cardSlot, name);
            popup->info.mtMessage.pustr = (const unsigned short*)dst;
            popup->info.mtMessage.eType = cardSlot;
        } else {
            char* dst = (char*)&mustrPopupText;
            int name = Loc1B4888(str_kT_POPUPCMNYourNetwork);
            sprintf1_1B4888(dst, Loc1B4888(str_kT_MEMFENotDetectedFile), cardSlot + 1, name);
            popup->info.mtMessage.pustr = (const unsigned short*)dst;
            popup->info.mtMessage.eType = 1;
            flag = 1;
        }
        break;
    case 20: {
        usprintf_1B4888(buf, str_pct_d_b, cardSlot + 1);
        char* dst = (char*)&mustrPopupText;
        sprintf1_1B4888(dst, Loc1B4888(str_kT_MEMOVNotFormattedPS2), buf);
        popup->info.mtMessage.pustr = (const unsigned short*)dst;
        popup->info.mtMessage.eType = 1;
        break;
    }
    case 0x18: {
        usprintf_1B4888(buf, str_pct_d_b, cardSlot + 1);
        char* dst = (char*)&mustrPopupText;
        int name = Loc1B4888(str_kT_POPUPCMNYourNetwork);
        sprintf1_1B4888(dst, Loc1B4888(str_kT_MEMFECorruptPS2), name, buf);
        popup->info.mtMessage.pustr = (const unsigned short*)dst;
        popup->info.mtMessage.eType = 1;
        break;
    }
    case 6:
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP200DifferentPS2);
        popup->info.mtMessage.eType = 3;
        break;
    }
    *(int*)sub = 2;
    sub->setPopupOptionNames2(0, GetHashValue32(str_kT_MEMOVRetry));
    if (flag == 0) {
        sub->setPopupOptionNames2(1, GetHashValue32(str_kT_CMNContinue));
    } else {
        sub->setPopupOptionNames2(1, GetHashValue32(str_kT_BTNCancel));
    }
    sub->miMiscData = popupId;
    sub->mbReceivePrev = 0;
    this->showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onNoConfigPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
/**
 * Handles the "no network configuration" popup (id 2115): passes every event to cFEStateNet_onPopupEvent.
 *
 * Its OK/back test leads to the same call as the other branch.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 * @return the value left by cFEStateNet_onPopupEvent, which returns nothing
 */
int cFEStateNetConfig::onNoConfigPopupEvent(cUIState* popup, int event)
{
    int result;
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        result = cFEStateNet_onPopupEvent(this, popup, event);
    } else {
        result = cFEStateNet_onPopupEvent(this, popup, event);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onCardErrorPopupEvent);
#ifdef SKIP_ASM
extern int cFEStateNetConfig_cardDevice;
extern "C" void cFEStateNetConfig_showCheckingCardPopup(cFEStateNetConfig* self, int a1);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

/**
 * Handles the memory-card error popups (ids 2112-2114): Retry restarts the card check from slot 1.
 *
 * On kONSCREENPOPUPOPTION0 sets cFEStateNetConfig_cardDevice to 0 and miResult to 1, shows the "checking" popup for slot 1
 * (cFEStateNetConfig_showCheckingCardPopup) and sets miState 1. Other events, including Continue / Cancel (kONSCREENPOPUPOPTION1) and back, go to
 * cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onCardErrorPopupEvent(cUIState* popup, unsigned int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0:
        cFEStateNetConfig_cardDevice = 0;
        miResult = 1;
        this->showCheckingCardPopup(1);
        miState = 1;
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV:
        cFEStateNet_onPopupEvent(this, popup, event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_loadConfigs);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void UIAsciiToUnicode(unsigned short* dst, const char* src);
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* self, const char* text, int data);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void cFEStateNetConfig_showCheckingCardPopup(cFEStateNetConfig* self, int a1);
extern "C" void cFEStateNetConfig_reportLoadResult(cFEStateNetConfig* self, int err);
extern "C" void cFEStateNetConfig_showConfigLists(cFEStateNetConfig* self, int a1);
extern "C" int cCommSystem_netConnQuery(void* self, int a1);
extern "C" float cFont_textExtent(void* self, const char* str, void* out, int n, float sx, float sy);
extern "C" void* cUIListBox_getFont(void* box);
extern "C" void cUIListBox_addEntryByUnicodeString(void* box, unsigned short* str, int id);
extern "C" void _Utf8DecodeStringToUCS2(unsigned short* dst, int n, const char* src);
extern "C" int strcmp(const char* a, const char* b);
extern int cFEStateNetConfig_cardDevice;
extern int D_004A1B90[2];
extern int cCommSystem_mNumNetConn;
extern char* D_004A1B7C;
extern char str_LBSettings[];
extern char str_pct_d_c[];
// the 'netw'/'list' reply buffer filled by cCommSystem_netConnQuery (10 entries of 0x100 bytes, count in cCommSystem_mNumNetConn)
struct sNetEntry_4CD8 { int f0; char name4[0x3E]; char name42[0xBE]; };
extern sNetEntry_4CD8 cCommSystem_mNetConns[10];



/**
 * Loads the network configurations from the memory card in the current slot and lists them.
 *
 * Reads "mc0:" or "mc1:" (D_004A1B90[cFEStateNetConfig_cardDevice]) with cCommSystem_netConnQuery into cCommSystem_mNetConns; miNumSettings is the
 * count, at most 4. None or an error on slot 1: tries slot 2 ("checking" popup, miState 1, miResult = the count). On
 * slot 2 an error goes to cFEStateNetConfig_reportLoadResult (miState 0), or, when slot 1 found none (miResult 0), the slot is reset to 0.
 * With configurations each one gets a row in mpLBSettings ("%d: " plus its name fitted to the box width when there are
 * 2 or more; data 20 + i) and its device name in mpLBAdapters (data 30 + i; both branches of the "SCE/Ethernet (Network
 * Adaptor)" test add it the same way), then cFEStateNetConfig_showConfigLists shows the lists. Ends in miState 5 with miWaitFrames 15.
 */
void cFEStateNetConfig::loadConfigs()
{
    char buf[64];
    unsigned short name[64];
    unsigned short line[64];
    tRect size;
    t3Vector scale;
    tRect pos;
    cCommSystem_netConnQuery(cCommSystem_mCommSystem, D_004A1B90[cFEStateNetConfig_cardDevice]);
    miNumSettings = cCommSystem_mNumNetConn;
    if (miNumSettings > 4) {
        miNumSettings = 4;
    }
    if (miNumSettings <= 0) {
        if (cFEStateNetConfig_cardDevice == 0) {
            cFEStateNetConfig_cardDevice = 1;
            this->showCheckingCardPopup(2);
            miState = 1;
            miResult = miNumSettings;
            return;
        }
        if (miNumSettings != 0) {
            if (miResult == 0) {
                cFEStateNetConfig_cardDevice = 0;
                miState = 5;
                miWaitFrames = 15;
                return;
            }
            reportLoadResult(miNumSettings);
            miState = 0;
            return;
        }
    } else {
        ((cUIThing*)cUIScreen_getObjectByHashName(mpScreen,
                GetHashValue32(str_LBSettings)))->getSize((t3Vector*)&pos);
        scale = *(&mpLBSettings->mScale);
        if (miNumSettings > 4) {
            miNumSettings = 4;
        }
        for (int i = 0; i < miNumSettings; i++) {
            char* nm = cCommSystem_mNetConns[i].name42;
            float w;
            int len;
            if (miNumSettings >= 2) {
                len = sprintf(buf, str_pct_d_c, i + 1);
                w = pos.X - cFont_textExtent(cUIListBox_getFont(mpLBSettings), buf, &size, 1, scale.x, scale.y);
            } else {
                w = pos.X;
                len = 0;
                buf[0] = 0;
            }
            char* rec = cCommSystem_mNetConns[i].name4;
            _Utf8DecodeStringToUCS2(name, 0x40, nm);
            UIAsciiToUnicode(line, buf);
            cFont_textSmartLimit1(cUIListBox_getFont(mpLBSettings), scale.x, w, name, line + len, 0x40 - len);
            cUIListBox_addEntryByUnicodeString(mpLBSettings, line, i + 20);
            if (strcmp(D_004A1B7C, rec) == 0) {
                cUIListBox_addEntryByAsciiString(mpLBAdapters, rec, i + 0x1E);
            } else {
                cUIListBox_addEntryByAsciiString(mpLBAdapters, rec, i + 0x1E);
            }
        }
        showConfigLists(miNumSettings);
    }
    miState = 5;
    miWaitFrames = 15;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_reportLoadResult);
#ifdef SKIP_ASM
extern "C" void cFEStateNetConfig_showCardErrorPopup(cFEStateNetConfig* self, int a1, int a2, int a3);
extern "C" void cFEStateNetConfig_showConfigLists(cFEStateNetConfig* self, int a1);
extern "C" int cUIStateStack_popToState(void* p);
extern int cFEStateNetConfig_cardDevice;

/**
 * Reports the result of loading the network configurations, then shows the no-configuration view.
 *
 * 0 closes the popups on the state stack (cUIStateStack_popToState); -21..-16 and -14..-1 show popup 2114 "corrupt" (error 24) for
 * slot cFEStateNetConfig_cardDevice; -15 popup 2113 "different PS2" (error 6); -200 popup 2113 "not formatted" (error 20, slot 1). Always
 * ends with cFEStateNetConfig_showConfigLists(.., -1).
 *
 * @param err  the load result
 */
void cFEStateNetConfig::reportLoadResult(int err)
{
    switch (err) {
    case 0:
        cUIStateStack_popToState(&mpEngine->mStateStack);
        break;
    // PORT: GNU case ranges
    case -21 ... -16:
    case -14 ... -1:
        showCardErrorPopup(2114, 0x18, cFEStateNetConfig_cardDevice);
        break;
    case -15:
        showCardErrorPopup(2113, 6, -1);
        break;
    case -200:
        showCardErrorPopup(2113, 20, 0);
        break;
    }
    showConfigLists(-1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_showConfigLists);
#ifdef SKIP_ASM
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);
extern "C" void cUIListBox_deleteAllEntries(void* self);

extern tARGB gStaticColour;

/**
 * Switches the network-configuration screen between the configuration lists and "NoConfiguration".
 *
 * @p configCount <= 0: clears both list boxes (cUIListBox_deleteAllEntries), makes mpLBSettings, mpLBAdapters and mpPairSettings static, hides
 * the lists and mpConfigRectangle, shows mpNoConfiguration (colour gStaticColour) and selects row 0 of mpMenuConfig.
 * Otherwise the reverse, selecting row 1.
 *
 * @param configCount  number of configurations
 */
void cFEStateNetConfig::showConfigLists(int configCount)
{
    if (configCount <= 0) {
        cUIListBox_deleteAllEntries(mpLBAdapters);
        cUIListBox_deleteAllEntries(mpLBSettings);
        mpLBSettings->setStatic(1);
        mpLBAdapters->setStatic(1);
        mpPairSettings->setStatic(1);
        mpLBSettings->setVisible(0);
        mpLBAdapters->setVisible(0);
        mpConfigRectangle->setVisible(0);
        mpNoConfiguration->setVisible(1);
        mpNoConfiguration->setColour(gStaticColour);
        cUIMenu_setSelectedByIndex(mpMenuConfig, 0);
    } else {
        mpPairSettings->setStatic(0);
        mpLBSettings->setStatic(0);
        mpLBAdapters->setStatic(0);
        mpLBSettings->setVisible(1);
        mpLBAdapters->setVisible(1);
        mpConfigRectangle->setVisible(1);
        mpNoConfiguration->setVisible(0);
        cUIMenu_setSelectedByIndex(mpMenuConfig, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_rescanConfigs);
#ifdef SKIP_ASM
extern int cFEStateNetConfig_cardDevice;
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);
extern "C" void cUIListBox_deleteAllEntries(void* self);
extern "C" void cFEStateNetConfig_showCheckingCardPopup(cFEStateNetConfig* self, int a1);


/**
 * Restarts the network-configuration scan: clears the lists and checks the card in slot 1 again.
 *
 * Selects row 0 of mpMenuConfig, sets cFEStateNetConfig_cardDevice to 0 and miResult to 1, clears mpLBAdapters and mpLBSettings
 * (cUIListBox_deleteAllEntries), shows the "checking" popup for slot 1 (cFEStateNetConfig_showCheckingCardPopup) and sets miState 1.
 *
 * @param ignored  unused
 */
void cFEStateNetConfig::rescanConfigs(int ignored)
{
    cFEStateNetConfig* self = this;
    cUIMenu_setSelectedByIndex(((void*)self->mpMenuConfig), 0);
    cFEStateNetConfig_cardDevice = 0;
    self->miResult = 1;
    cUIListBox_deleteAllEntries(((void*)self->mpLBAdapters));
    cUIListBox_deleteAllEntries(((void*)self->mpLBSettings));
    this->showCheckingCardPopup(1);
    self->miState = 1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern char str_TextCreateConfig[];
extern char str_TextTitle[];
extern char str_TextSettings[];
extern char str_TextInstructions[];
extern char str_LBSettings[];
extern char str_configrectangle1[];
extern char str_NoConfiguration[];
extern char str_LBAdapters[];
extern char str_MenuConfig[];
extern char str_PairSettings[];

static inline int IsHash1B52C8(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Binds the network-configuration screen's widgets as the screen creates them.
 *
 * By hash name: "TextCreateConfig" gets id 1 (setVisible and setEnabled with 1), "TextTitle", "TextSettings" and
 * "TextInstructions" id -1; "LBSettings" (id 100) is mpLBSettings and "LBAdapters" (id 101) mpLBAdapters, both with
 * setUseStaticColour(1); "configrectangle1" is mpConfigRectangle, "NoConfiguration" mpNoConfiguration, "MenuConfig"
 * mpMenuConfig (id -1, attribute bit 0x80) and "PairSettings" mpPairSettings. The id is the widget's mMiscData
 * (+0x18).
 *
 * @param item  the widget being created (On Tour pWidget)
 */
void cFEStateNetConfig::onWidgetCreate(cUIThing* item)
{
    if (IsHash1B52C8(item->mHashName, str_TextCreateConfig)) {
        item->mMiscData = 1;
        item->setVisible(1);
        item->setEnabled(1);
    } else if (IsHash1B52C8(item->mHashName, str_TextTitle)) {
        item->mMiscData = -1;
        item->setVisible(1);
        item->setEnabled(0);
    } else if (IsHash1B52C8(item->mHashName, str_TextSettings)) {
        item->mMiscData = -1;
        item->setVisible(0);
        item->setEnabled(0);
    } else if (IsHash1B52C8(item->mHashName, str_TextInstructions)) {
        item->mMiscData = -1;
        item->setVisible(1);
        item->setEnabled(0);
    } else if (IsHash1B52C8(item->mHashName, str_LBSettings)) {
        item->mMiscData = 100;
        cUIListBox* list = (cUIListBox*)item;
        mpLBSettings = list;
        list->setUseStaticColour(1);
    } else if (IsHash1B52C8(item->mHashName, str_configrectangle1)) {
        mpConfigRectangle = item;
    } else if (IsHash1B52C8(item->mHashName, str_NoConfiguration)) {
        mpNoConfiguration = item;
    } else if (IsHash1B52C8(item->mHashName, str_LBAdapters)) {
        item->mMiscData = 101;
        cUIListBox* list = (cUIListBox*)item;
        mpLBAdapters = list;
        list->setUseStaticColour(1);
    } else if (IsHash1B52C8(item->mHashName, str_MenuConfig)) {
        mpMenuConfig = (cUIMenu*)item;
        item->mMiscData = -1;
        item->mAttr.mWrap = true;
    } else if (IsHash1B52C8(item->mHashName, str_PairSettings)) {
        mpPairSettings = item;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP200NetworkConfig[];
extern char str_kT_HELP200NetworkConfigMessage[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnToggleHighlight[];
extern char str_kT_HELPCmnSelectHighlight[];
extern char str_kT_HELP200Refresh[];
extern char str_kT_HELPCmnPrevious[];

/**
 * Fills the network-configuration screen's help popup (cFEStateNetConfig's vtable entry 25).
 *
 * 5 options; title "kT_HELP200NetworkConfig", one description line, options ChangeHighlight (3), ToggleHighlight (4),
 * SelectHighlight (0), "kT_HELP200Refresh" (2) and Previous (1).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateNetConfig::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 5);
    popup->muiScreenName = GetHashValue32(str_kT_HELP200NetworkConfig);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP200NetworkConfigMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnToggleHighlight), 4);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELPCmnSelectHighlight), 0);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELP200Refresh), 2);
    cFEStateNetHelpPopup_setOption(popup, 4, GetHashValue32(str_kT_HELPCmnPrevious), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onConnectingPopupEvent);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern "C" int* lobbyman_getConnMan();
extern "C" void cConnMan_disconnect(void* p, int a1);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
struct sFEObj_001B6288;
extern "C" cFEStateAuthDNAS* cFEStateAuthDNAS_cFEStateAuthDNAS(cFEStateAuthDNAS* self, cUIEngine* a1, cFEStateNet* a2);
extern char str_NetConfigAuthPopup[];

static inline void* GetSession_001B55B0()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Handles the "connecting to ISP" popup (id 2062): Cancel disconnects; otherwise starts DNAS authentication.
 *
 * kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV: sets mbCancelled, clears mpPairSettings' static flag, disconnects
 * BuddyMan (BuddyMan_disconnect), the lobby (LobbyMan_disconnect) and the whole online session (cConnMan_disconnect(lobbyman_getConnMan(), 0))
 * and closes the popup. kONPOPUPDESTROY: unless it was cancelled (mbCancelled), pushes a cFEStateAuthDNAS popup (tag
 * "NetConfigAuthPopup", id 2074) on the screen's state stack; then clears mbCancelled. Every other event goes to
 * cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onConnectingPopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
    case cUIState::kONSCREENPOPUPPREV: {
        cUIThing* pairSettings = mpPairSettings;
        mbCancelled = 1;
        pairSettings->setStatic(0);
        BuddyMan_disconnect(GetSession_001B55B0());
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
        cConnMan_disconnect(lobbyman_getConnMan(), 0);
        cFEStateNet_onPopupEvent(this, popup, kind);
        break;
    }
    case cUIState::kONPOPUPDESTROY:
        if (mbCancelled == 0) {
            cFEStateAuthDNAS* authPopup = cFEStateAuthDNAS_cFEStateAuthDNAS((cFEStateAuthDNAS*)((cFEStateAuthDNAS*)cMemMan_alloc(0x700, str_NetConfigAuthPopup, 0, 0)), mpEngine, this);
            authPopup->miMiscData = 2074;
            cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, authPopup);
        }
        mbCancelled = 0;
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONPOPUPDESTROY);
        break;
    default:
        cFEStateNet_onPopupEvent(this, popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onDNASErrorPopupEvent);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" int* lobbyman_getConnMan();
extern "C" void cConnMan_disconnect(void* p, int a1);

static inline void* GetSession_001B5740()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Handles the DNAS error popup (id 2075): OK or back disconnects everything.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV disconnects BuddyMan (BuddyMan_disconnect), the lobby (LobbyMan_disconnect) and
 * the whole online session (cConnMan_disconnect(lobbyman_getConnMan(), 0)) and clears mpPairSettings' static flag; every event goes
 * to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onDNASErrorPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        BuddyMan_disconnect(GetSession_001B5740());
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
        cConnMan_disconnect(lobbyman_getConnMan(), 0);
        mpPairSettings->setStatic(0);
        cFEStateNet_onPopupEvent(this, popup, event);
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onDNASAuthPopupEvent);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
// cFEStateNet_onPopupEvent returns void (its asm never sets $2); the unit declares it int
extern "C" void cFEStateNet_onPopupEvent_v(void* self, void* a1, int a2) __asm__("cFEStateNet_onPopupEvent");
// PORT: cFEStateAuthDNASError_cFEStateAuthDNASError is declared later in the unit with an int owner parameter
extern "C" void* cFEStateAuthDNASError_cFEStateAuthDNASError(cFEStateAuthDNASError* mem, cUIEngine* a1,
        cFEStateNet* a2, unsigned short* a3, unsigned short* a4, unsigned short* a5);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
extern "C" int* lobbyman_getConnMan();
extern "C" void cConnMan_disconnect(void* p, int a1);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern char str_cFEStateAuthDNASError[];
extern char str_cFEStateNetAccountMem[];

static inline void* GetSession_001B5830()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Handles the DNAS authentication popup (id 2074): on success opens the account memory-card popup, on failure the DNAS
 * error popup.
 *
 * kONSCREENPOPUPOPTION0 clears mbAuthFailed and OPTION1 sets it (authentication failed). kONSCREENPOPUPPREV disconnects
 * BuddyMan (BuddyMan_disconnect), the lobby (LobbyMan_disconnect) and the whole online session (cConnMan_disconnect(lobbyman_getConnMan(), 0)),
 * sets mbCancelled and clears mpPairSettings' static flag. On kONPOPUPDESTROY it pushes a cFEStateAuthDNASError
 * (mpustrAuthError [1], [2], [0]; id 2075) when mbAuthFailed is set, else, unless cancelled, a cFEStateNetAccountMem
 * popup (mode 0, id 2092); both flags are then cleared. Every event also goes to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onDNASAuthPopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
        cFEStateNet_onPopupEvent_v(this, popup, cUIState::kONSCREENPOPUPOPTION0);
        mbAuthFailed = 0;
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        mbAuthFailed = 1;
        cFEStateNet_onPopupEvent_v(this, popup, cUIState::kONSCREENPOPUPOPTION1);
        break;
    case cUIState::kONSCREENPOPUPPREV:
        BuddyMan_disconnect(GetSession_001B5830());
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
        cConnMan_disconnect(lobbyman_getConnMan(), 0);
        mbCancelled = 1;
        mpPairSettings->setStatic(0);
        cFEStateNet_onPopupEvent_v(this, popup, cUIState::kONSCREENPOPUPPREV);
        break;
    case cUIState::kONPOPUPDESTROY:
        cFEStateNet_onPopupEvent_v(this, popup, cUIState::kONPOPUPDESTROY);
        if (mbAuthFailed != 0) {
            cUIState* nextPopup = (cUIState*)cFEStateAuthDNASError_cFEStateAuthDNASError(
                    (cFEStateAuthDNASError*)cMemMan_alloc(1768, str_cFEStateAuthDNASError, 0, 0), mpEngine,
                    this, mpustrAuthError[1], mpustrAuthError[2],
                    mpustrAuthError[0]);
            nextPopup->miMiscData = 2075;
            cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, nextPopup);
        } else if (mbCancelled == 0) {
            cUIState* nextPopup = (cUIState*)cFEStateNetAccountMem_cFEStateNetAccountMem(
                    (cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine,
                    this, 0, 0, 0);
            nextPopup->miMiscData = 2092;
            cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, nextPopup);
        }
        mbAuthFailed = 0;
        mbCancelled = 0;
        break;
    default:
        cFEStateNet_onPopupEvent_v(this, popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onAccountMemPopupEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
// PORT: the unit declares cFEStateNet_onPopupEvent as returning int; this caller ignores the result.
extern "C" void cFEStateNet_onPopupEvent_v(void* self, void* a1, int a2) __asm__("cFEStateNet_onPopupEvent");
extern "C" void* cFEStateLogin_cFEStateLogin(cFEStateLogin* mem, cUIEngine* a1);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern "C" int* lobbyman_getConnMan();
extern "C" void cConnMan_disconnect(void* p, int a1);
extern const char str_cFEStateLogin[];


/**
 * Handles the account memory-card popup (id 2092) on the network-configuration screen: continue to login, or
 * disconnect.
 *
 * kONSCREENPOPUPOPTION0 sets mbPushLogin and kONPOPUPCREATE clears it. OPTION1 or kONSCREENPOPUPPREV disconnect
 * BuddyMan (BuddyMan_disconnect), the lobby (LobbyMan_disconnect) and the whole online session (cConnMan_disconnect(lobbyman_getConnMan(), 0))
 * and clear mpPairSettings' static flag. On kONPOPUPDESTROY, when mbPushLogin is set, pushes a new cFEStateLogin. Every
 * event also goes to cFEStateNet_onPopupEvent. The existing comment ("restarts the memory-card task") does not match
 * the body.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONPOPUPCREATE:
        mbPushLogin = 0;
        cFEStateNet_onPopupEvent_v(this, popup, event);
        break;
    case cUIState::kONSCREENPOPUPOPTION0:
        cFEStateNet_onPopupEvent_v(this, popup, event);
        mbPushLogin = 1;
        break;
    case cUIState::kONSCREENPOPUPOPTION1: case cUIState::kONSCREENPOPUPPREV: {
        cFEStateNet_onPopupEvent_v(this, popup, event);
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan_createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_reconnect(BuddyMan_mBuddyMan);
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_disconnect(LobbyMan_mLobbyMan);
        }
        BuddyMan_disconnect(BuddyMan_mBuddyMan);
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
        cConnMan_disconnect(lobbyman_getConnMan(), 0);
        cUIThing* obj = mpPairSettings;
        obj->setStatic(0);
        break;
    }
    case cUIState::kONPOPUPDESTROY:
        if (mbPushLogin != 0) {
            cFEStateNet_pushState(this, cFEStateLogin_cFEStateLogin((cFEStateLogin*)cMemMan_alloc(1748, str_cFEStateLogin, 0,
                    0), mpEngine));
        }
        cFEStateNet_onPopupEvent_v(this, popup, event);
        break;
    default:
        cFEStateNet_onPopupEvent_v(this, popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onCreateConfigPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_FrontEndPurge(void* p);
extern "C" void netConfig_launchGui();
extern char str_TextCreateConfig[];

/**
 * Handles the "create configuration" popup (id 2116): Yes launches the network configuration program.
 *
 * On kONSCREENPOPUPOPTION0 closes the popup, purges the front end's audio (cSSXAudio_FrontEndPurge), runs netConfig_launchGui
 * (cdrom0:\NETGUI\NTGUI.ELF), disables "TextCreateConfig" (vtable entry 6) and greys it, and sets its own state-stack
 * mode (bits 8-13 of mAttrState) to 7, as cUIStateStack_popToState does to the popups it closes. Other events go to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onCreateConfigPopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0: {
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, cUIState::kONSCREENPOPUPOPTION0);
        cSSXAudio_FrontEndPurge(cAudioInterface_bxAudio());
        netConfig_launchGui();
        cUIText* createConfigText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextCreateConfig));
        if (createConfigText != 0) {
            createConfigText->setEnabled(0);
            createConfigText->setColour(tARGB(1.0f, 0.5f, 0.5f, 0.5f));
        }
        mAttrState = (mAttrState & ~0x3F00) | (kLOSEFOCUS << 8); // tAttrState::mMode (bits 8-13)
        break;
    }
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV:
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, kind);
        break;
    default:
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onConnectionWarningPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

/**
 * Handles the connection-warning popup (id 2076): once it is gone, re-enables "PairSettings".
 *
 * Every event goes to cFEStateNet_onPopupEvent; on kONPOPUPDESTROY it then clears mpPairSettings' static flag (vtable
 * entry 8).
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateNetConfig::onConnectionWarningPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONPOPUPDESTROY) {
        cFEStateNet_onPopupEvent(this, popup, event);
        mpPairSettings->setStatic(0);
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onPopupEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cFEStateNetConfig_onAccountMemPopupEvent(cFEStateNetConfig* self, cUIState* a1, int a2);
/**
 * Hands a popup's event to the handler for that popup's message id, else to the cFEStateNet handler.
 *
 * The id is the popup's miMiscData (+0x18): 0x81C cFEStateNetConfig_onConnectionWarningPopupEvent, 0x80E cFEStateNetConfig_onConnectingPopupEvent, 0x81B cFEStateNetConfig_onDNASErrorPopupEvent, 0x81A
 * cFEStateNetConfig_onDNASAuthPopupEvent, 0x82C cFEStateNetConfig_onAccountMemPopupEvent, 0x840-0x842 (the connect error popups) cFEStateNetConfig_onCardErrorPopupEvent, 0x843 cFEStateNetConfig_onNoConfigPopupEvent,
 * 0x844 (the create/edit question) cFEStateNetConfig_onCreateConfigPopupEvent; any other cFEStateNet_onPopupEvent.
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event; 0xF + i option i chosen, 0x14 back, 0x16 closed)
 */
void cFEStateNetConfig::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2076:
        this->onConnectionWarningPopupEvent(pPopup, Event);
        break;
    case 2062:
        this->onConnectingPopupEvent(pPopup, Event);
        break;
    case 2075:
        this->onDNASErrorPopupEvent(pPopup, Event);
        break;
    case 2074:
        this->onDNASAuthPopupEvent(pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    case 2112: case 2113: case 2114:
        this->onCardErrorPopupEvent(pPopup, Event);
        break;
    case 2115:
        this->onNoConfigPopupEvent(pPopup, Event);
        break;
    case 2116:
        this->onCreateConfigPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onNetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void USTR_copy(void* dst, void* src);
extern "C" int USTR_length(void* s);
void cMemMan_free(void* p);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" int cFEStateNet_getNetErrorText(cFEStateNet* self, online_NetErrorEvent* msg);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void strcpy1(void* dst, int src);
extern "C" void cUIStateStack_pop(void* self, int a1);
// PORT: operator_new__FUi really takes (size, tag, flags, d)
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern char str_kT_POPUP200WarningCommProblem[];
extern char str_kT_POPUP200WarningProblemISP[];
extern char str_disconnected_from_serverErrorString[];
extern char str_kT_BTNOK[];

struct sVEntry_001B5E28 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc1B5E28(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001B5E28* vt = (sVEntry_001B5E28*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}

/**
 * Handles online events on the network-configuration screen (cFEStateNetConfig's vtable entry 31).
 *
 * 261 pops the top state (cUIStateStack_pop(mpEngine + 0x18, 1)) when bit 1 or 2 of mAttrState is set. 277 and 278
 * (connection errors) with a non-zero code (+0x8) show an OK popup (id 2076) whose text is a new heap copy in
 * mpustrPopupText (the old one is freed): cFEStateNet_getNetErrorText's text for the code, or, when it has none,
 * "kT_POPUP200WarningProblemISP". The "kT_POPUP200WarningCommProblem" chosen for '-dev', '-ath', '-cfg', '-ini', '-dif'
 * and '-ton' is never shown, since cFEStateNet_getNetErrorText knows all of those codes. Other events go to cFEStateNet_onNetEvent.
 *
 * @param id  event type
 * @param msgPtr  the event
 * @return 0, or cFEStateNet_onNetEvent's result
 */
int cFEStateNetConfig::onNetEvent(int id, void* msgPtr)
{
    online_NetErrorEvent* msg = (online_NetErrorEvent*)((char*)msgPtr);
    if (id == 261) {
        if (mAttrState & 6) {
            cUIStateStack_pop(&mpEngine->mStateStack, 1);
        }
    } else {
        if (id >= 261) {
            if (id < 279) {
                if (id >= 277) {
                    int type = msg->mError;
                    if (type != 0) {
                        int str;
                        switch (type) {
                        case kNetErr_dev:
                        case kNetErr_ath:
                        case kNetErr_cfg:
                        case kNetErr_ini:
                        case kNetErr_dif:
                        case kNetErr_ton:
                            str = Loc1B5E28(str_kT_POPUP200WarningCommProblem);
                            break;
                        default:
                            str = Loc1B5E28(str_kT_POPUP200WarningProblemISP);
                            break;
                        }
                        if (mpustrPopupText != 0) {
                            cMemMan_free(mpustrPopupText);
                            mpustrPopupText = 0;
                        }
                        unsigned short* errText = this->getNetErrorText(msg);
                        if (errText != 0) {
                            mpustrPopupText = (unsigned short*)operator_new_tag((USTR_length(errText) + 1) * 2, str_disconnected_from_serverErrorString, 0x100, 0);
                            USTR_copy(mpustrPopupText, errText);
                        } else {
                            mpustrPopupText = (unsigned short*)operator_new_tag((USTR_length((void*)str) + 1) * 2, str_disconnected_from_serverErrorString, 0x100, 0);
                            strcpy1(mpustrPopupText, str);
                        }
                        int one = 1;
                        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
                        popup->info.meType = one;
                        cPopupInfo* sub = &popup->info;
                        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
                        popup->info.mtMessage.pustr = (const unsigned short*)((void*)mpustrPopupText);
                        popup->info.miMiscData = 2076;
                        popup->info.mtMessage.eType = one;
                        this->showPopup(popup);
                    }
                    return 0;
                }
            }
        }
        return cFEStateNet::onNetEvent(id, msgPtr);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onWidgetPair__FPv);
#ifdef SKIP_ASM
/**
 * Answers a pair widget's event on the network-configuration screen: always 0x101 (the default result).
 *
 * @return always 0x101
 */
int cFEStateNetConfig::onWidgetPair(cUIPair*, unsigned int)
{
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onWidgetListBox);
#ifdef SKIP_ASM
/**
 * Answers a list box event on the network-configuration screen: blocks scrolling with fewer than 2 settings.
 *
 * @param pListBox  the list box (On Tour pListBox); not used
 * @param key  the list box event; 0 and 1 (scrolling) are refused when miNumSettings <= 1
 * @return 0 for a refused scroll, otherwise 0x101
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int cFEStateNetConfig::onWidgetListBox(cUIListBox* pListBox, unsigned int key)
{
    int result = 257;
    if (key < 2) {
        if (miNumSettings > 1) {
            result = 257;
        } else {
            return 0;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetConfig_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateMainMenu_cFEStateMainMenu1(void* mem, cUIEngine* a1);
extern "C" void cFEStateNet_setFEPath(int on);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cFEStateNetConfig_startConnect(void* self);
extern "C" void cFEStateNetConfig_rescanConfigs(cFEStateNetConfig* self, int a1);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];
extern char str_kT_POPUP200CreateEdit[];
extern char str_LBSettings[];
extern const char str_cFEStateMainMenu[];

static inline int IsHash1B60A8(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Handles a widget event on the network-configuration screen: connect, create/edit, pick a setting, refresh or
 * back.
 *
 * kONNEXT (pressed) by widget id (+0x18): 0 enables mpPairSettings (slot 8) and starts the connect (cFEStateNetConfig_startConnect,
 * miState 6); 1 ("TextCreateConfig") opens a Yes/No popup "kT_POPUP200CreateEdit" (id 0x844, default option 1).
 * kONCHANGE on "LBSettings" stores its row (mCurrentEntry) in miSelectedSetting and selects it in mpLBAdapters; kONMISC
 * calls cFEStateNetConfig_rescanConfigs (menu row 0); kONPREV sets the FE path offline (cFEStateNet_setFEPath(0)) and switches to a new
 * cFEStateMainMenu (cFEStateMainMenu_cFEStateMainMenu1). Others go to the cFEStateNet handler (cFEStateNet_onWidgetEvent). A null widget is ignored.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateNetConfig::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* obj = pWidget;
    if (((char*)obj) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT: {
        int miscData = obj->mMiscData;
        switch (miscData) {
        case 0:
            mpPairSettings->setStatic(1);
            this->startConnect();
            break;
        case 1: {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 2;
            cPopupInfo* sub = &popup->info;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_CMNYes));
            sub->setPopupOptionNames2(1, GetHashValue32(str_kT_CMNNo));
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP200CreateEdit);
            popup->info.mtMessage.eType = 3;
            popup->info.miMiscData = 2116;
            popup->info.miDefaultOption = 1;
            this->showPopup(popup);
            break;
        }
        }
        break;
    }
    case cUIState::kONCHANGE:
        if (IsHash1B60A8(obj->mHashName, str_LBSettings)) {
            miSelectedSetting = ((cUIListBox*)obj)->mCurrentEntry;
            cUIListBox_setCurrentEntryByIndex(mpLBAdapters, (unsigned char)miSelectedSetting);
        }
        break;
    case cUIState::kONMISC:
        this->rescanConfigs(0);
        break;
    case cUIState::kONPREV:
        cFEStateNet_setFEPath(0);
        cFEStateNet_pushState(this, cFEStateMainMenu_cFEStateMainMenu1(cMemMan_alloc(88, str_cFEStateMainMenu, 0, 0),
                mpEngine));
        break;
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNAS_cFEStateAuthDNAS);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cMemMan_free(void* p);
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern "C" int USTR_length(void* s);
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg
extern char str_kT_205Authenticating[];
extern char str_cFEStateAuthDNAS[];



/**
 * Constructs the DNAS authentication state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with the engine and parent, sets unk_6F4 2, unk_6F8 0x1E,
 * cFEStateAuthDNAS_vtbl and mHashName 0x44, clears mpAuth, mpTextAuth, miState and mpustrText, then allocates
 * mpustrText (tag "cFEStateAuthDNAS") with room for the localised "kT_205Authenticating" text plus 5 characters, and
 * clears mNeedsLobby (net messages are not filtered here).
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param pParentState  the parent state that receives the result (On Tour pParentState)
 */
cFEStateAuthDNAS::cFEStateAuthDNAS(cUIEngine* pEngine, cFEStateNet* pParentState) : cFEStateNet(pEngine, pParentState)
{
    unk_6F4 = 2;
    unk_6F8 = 0x1E;
    mHashName = 68;
    mpAuth = 0;
    mpTextAuth = 0;
    miState = 0;
    mpustrText = 0;
    cFELocale* locale = SSXApp->FELocale;
    sVEntry<void*(void* self, int hash)>* vt = (sVEntry<void*(void*, int)>*)VPTR_OF(cUILocaleInterface, locale);
    int n = USTR_length(vt[4].fn(vthis(locale, vt[4]), GetHashValue32(str_kT_205Authenticating)));
    if (mpustrText != 0) {
        cMemMan_free(mpustrText);
        mpustrText = 0;
    }
    mpustrText = (unsigned short*)operator_new_tag((n + 5) * 2, str_cFEStateAuthDNAS, 0x100, 0);
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", _$_16cFEStateAuthDNAS);
#ifdef SKIP_ASM
void cMemMan_free(void* p);
extern "C" void DNASMan_freeBuffers(void* p);
extern "C" void DNASMan__DNASMan(void* p, int flags);
// PORT: unit declares cFEStateNet__cFEStateNet with one arg; the body takes (self, flags)
extern "C" void cFEStateNet__cFEStateNet_dtor(void* self, int flags) __asm__("_$_11cFEStateNet");

/**
 * Destroys the DNAS authentication state: frees its DNAS buffers and deletes the DNAS manager (mpAuth) when it has one,
 * and frees its text (mpustrText); the cFEStateNet part does the rest and frees it when asked.
 */
cFEStateAuthDNAS::~cFEStateAuthDNAS()
{
    if (mpAuth != 0) {
        DNASMan_freeBuffers(mpAuth);
        if (mpAuth != 0) {
            DNASMan__DNASMan(mpAuth, 3);
        }
    }
    if (mpustrText != 0) {
        cMemMan_free(mpustrText);
        mpustrText = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNAS_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void* DNASMan_DNASMan(void* mem);
extern "C" void DNASMan_start(void* self, int mode);
extern char str_205AuthenticatingDNAS[];
extern char str_dnasGroup[];
extern char str_cFEStateAuthDNASCreate[];

extern tBEOptionDB cBEOptionInterface_mOption; // [O] cBEOptionInterface::mOption (be/beintoption.h)

// The option block by value, as cBEOptionInterface's getOptions copies it (be/beintoption.h: its accessors work on the
// static mOption, not on the interface object).
static inline tBEOptionDB GetOptions() { return cBEOptionInterface_mOption; }

/**
 * Creates the "205AuthenticatingDNAS" screen and starts the DNAS authentication object.
 *
 * Hides "dnasGroup", creates mpAuth (DNASMan_DNASMan on a 0xA50-byte "cFEStateAuthDNASCreate" block), sets miState 1
 * and starts it (DNASMan_start) in the mode given by the options' iLanguage (bits 22-24 of cBEOptionInterface_mOption,
 * read from a copy of the block; 0-3, other values use 0).
 */
void cFEStateAuthDNAS::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_205AuthenticatingDNAS), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
        cUIThing* widget = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_dnasGroup));
        if (widget != 0) {
            widget->setVisible(0);
        }
    }
    mpAuth = (DNASMan*)DNASMan_DNASMan(cMemMan_alloc(2640, str_cFEStateAuthDNASCreate, 0x100, 0));
    miState = 1;
    cBE_getInterface_Fv(cBE_getBE(), 4);
    int mode = 0;
    switch (GetOptions().iLanguage) {
    case kOPTLANG_English:
        mode = 0;
        break;
    case kOPTLANG_French:
        mode = 1;
        break;
    case kOPTLANG_German:
        mode = 2;
        break;
    case kOPTLANG_Spanish:
        mode = 3;
        break;
    }
    DNASMan_start(mpAuth, mode);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNAS_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern char str_TextCancel[];
extern char str_TextAuth[];
extern char str_kT_ovrcmnloading[];
extern char str_XButton[];
extern char str_submitrect[];

static inline int IsHash1B65C0(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Binds the DNAS screen's widgets: "TextCancel", "XButton" and "submitrect" are kept and hidden.
 *
 * "TextAuth" becomes mpTextAuth and shows "kT_ovrcmnloading" until authentication starts.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateAuthDNAS::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    if (IsHash1B65C0(text->mHashName, str_TextCancel)) {
        mpTextCancel = text;
        text->setVisible(0);
    } else if (IsHash1B65C0(text->mHashName, str_TextAuth)) {
        mpTextAuth = text;
        cUIText_setUnicodeStringByID(mpTextAuth, GetHashValue32(str_kT_ovrcmnloading));
    } else if (IsHash1B65C0(text->mHashName, str_XButton)) {
        mpXButton = (cUIThing*)text;
        text->setVisible(0);
    } else if (IsHash1B65C0(text->mHashName, str_submitrect)) {
        mpSubmitRect = (cUIThing*)text;
        text->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNAS_onInputBegin);
#ifdef SKIP_ASM

/**
 * Swallows all input on the DNAS screen; while authenticating (miState 2), "next" or "previous" cancels.
 *
 * A cancel sets the DNAS object's CancelRequest and miState 4.
 *
 * @param obj  the input (On Tour cUIInput* pInput); slots 5 (isNext) and 6 (isPrevious) are read
 * @return always 1
 */
bool cFEStateAuthDNAS::onInputBegin(cUIInput* obj)
{
    if (miState == 2) {
        if (obj->isNext() || obj->isPrevious()) {
            mpAuth->CancelRequest = 1;
            miState = 4;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNAS_handleEvent);
#ifdef SKIP_ASM
class cFEStateAuthDNAS_handleEvent_cObj {
public:
    char pad[0x8];
    virtual int v01(int, int);
    virtual int v02(int, int);
    virtual int v03(int, int);
    virtual int v04(int, int);
    virtual int v05(int, int);
    virtual int v06(int, int);
    virtual int v07(int, int);
    virtual int v08(int, int);
    virtual int v09(int, int);
    virtual int v10(int, int);
    virtual int v11(int, int);
    virtual int v12(int, int);
    virtual int v13(int, int);
    virtual int v14(int, int);
    virtual int v15(int, int);
    virtual int v16(int, int);
    virtual int v17(int, int);
    virtual int v18(int, int);
    virtual int v19(int, int);
    virtual int v20(int, int);
    virtual int v21(int, int);
    virtual int v22(int, int);
    virtual int v23(int, int);
    virtual int handleEvent(int, void*);
};

/**
 * Passes an event on to the DNAS popup's parent state instead of handling it.
 *
 * Calls handleEvent (vtable slot 24) on mpParentState, the cFEStateNetConfig that pushed the popup (cFEStateNetConfig_onConnectingPopupEvent),
 * with both arguments unchanged, the same body as cScreenPopup_handleEvent. The cFEStateNet handler cFEStateNet_handleEvent,
 * which the other online states keep in this slot, never runs for the popup.
 *
 * @param msg  event message (On Tour: msg)
 * @param pParam  event parameter (On Tour: pParam)
 * @return the parent state's handleEvent result
 */
int cFEStateAuthDNAS::handleEvent(int msg, void* pParam)
{
    return ((cFEStateAuthDNAS_handleEvent_cObj*)mpParentState)->handleEvent(msg, pParam);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNAS_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);

/**
 * Passes the DNAS screen's widget events to the cFEStateNet handler, except kONKEYBOARDEND, which is ignored.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateAuthDNAS::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (msg != cUIState::kONKEYBOARDEND) {
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNAS_onUpdate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" void USTR_copy(void* dst, void* src);
extern "C" int USTR_length(void* s);
void cMemMan_free(void* p);
extern "C" void* cFEStateNet_onUpdate(cFEStateNet* self);
extern "C" void DNASMan_startCheck(void* self);
extern "C" void DNASMan_update(void* self);
// PORT: operator_new__FUi really takes (size, tag, flags, d)
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern char str_kT_205Authenticating[];
extern char str_cFEStateAuthDNAS[];
extern char str_dnasGroup[];

static inline int IsReady_001B6798(DNASMan* d) { return d->State >= 3; }
static inline int IsDone_001B6798(DNASMan* d) { return d->State == 5; }

/**
 * Steps the DNAS authentication and reports the result to the parent state.
 *
 * miState 1: once the DNAS object is ready, shows the cancel text, X button, submit rect and "dnasGroup", changes the
 * text to "kT_205Authenticating", starts the check (DNASMan_startCheck) and moves to 2. 2: once done, moves to 3. 3: on an
 * error (AuthError) copies the object's three error texts (ErrorText1, ErrorText2, ErrorText3) into fresh buffers in
 * the parent cFEStateNetConfig's mpustrAuthError[0..2] and sends the parent event 0x10 (slot 17), else 0xF; the state
 * is not advanced, so this repeats each frame until the parent removes the popup. 4 (cancelled): once done, sends 0x14.
 * Every frame then updates the DNAS object (DNASMan_update) and runs the cFEStateNet update.
 */
void cFEStateAuthDNAS::onUpdate()
{
    switch (miState) {
    case 1:
        if (IsReady_001B6798(mpAuth)) {
            mpTextCancel->setVisible(1);
            mpXButton->setVisible(1);
            mpSubmitRect->setVisible(1);
            mpTextAuth->setVisible(1);
            cUIText_setUnicodeStringByID(mpTextAuth, GetHashValue32(str_kT_205Authenticating));
            cUIThing* widget = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_dnasGroup));
            if (widget != 0) {
                widget->setVisible(1);
            }
            miState = 2;
            DNASMan_startCheck(mpAuth);
        }
        break;
    case 2:
        if (IsDone_001B6798(mpAuth)) {
            miState = 3;
        }
        break;
    case 3: {
        DNASMan* auth = mpAuth;
        if (auth->AuthError != 0) {
            cFEStateNetConfig* parentState = (cFEStateNetConfig*)mpParentState;
            char* errorText1 = (char*)&auth->ErrorText1[0];
            char* errorText2 = (char*)&auth->ErrorText2[0];
            char* errorText3 = (char*)&auth->ErrorText3[0];
            if (parentState->mpustrAuthError[0] != 0) {
                cMemMan_free(parentState->mpustrAuthError[0]);
                parentState->mpustrAuthError[0] = 0;
            }
            parentState->mpustrAuthError[0] = (unsigned short*)operator_new_tag((USTR_length(errorText1) + 1) * 2,
                    str_cFEStateAuthDNAS, 0x100, 0);
            if (parentState->mpustrAuthError[1] != 0) {
                cMemMan_free(parentState->mpustrAuthError[1]);
                parentState->mpustrAuthError[1] = 0;
            }
            parentState->mpustrAuthError[1] = (unsigned short*)operator_new_tag((USTR_length(errorText2) + 1) * 2,
                    str_cFEStateAuthDNAS, 0x100, 0);
            if (parentState->mpustrAuthError[2] != 0) {
                cMemMan_free(parentState->mpustrAuthError[2]);
                parentState->mpustrAuthError[2] = 0;
            }
            parentState->mpustrAuthError[2] = (unsigned short*)operator_new_tag((USTR_length(errorText3) + 1) * 2,
                    str_cFEStateAuthDNAS, 0x100, 0);
            USTR_copy(parentState->mpustrAuthError[0], errorText1);
            USTR_copy(parentState->mpustrAuthError[1], errorText2);
            USTR_copy(parentState->mpustrAuthError[2], errorText3);
            mpParentState->onPopupEvent(this, 0x10);
        } else {
            mpParentState->onPopupEvent(this, 0xF);
        }
        break;
    }
    case 4:
        if (IsDone_001B6798(mpAuth)) {
            mpParentState->onPopupEvent(this, 20);
        }
        break;
    }
    DNASMan_update(mpAuth);
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNAS_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Menu events on the DNAS screen: reports kONOPTION and kONMISC as handled (0x100), every other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param key  the menu event (On Tour Event)
 * @return 0x100 for kONOPTION and kONMISC, else 0x101
 */
int cFEStateAuthDNAS::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 8) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNASError_cFEStateAuthDNASError);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the DNAS error popup with its three texts.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with the engine and parent, keeps the body, footer and title
 * strings, and stores cFEStateAuthDNASError_vtbl and mHashName 0x45.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param pParentState  the parent state (On Tour pParentState)
 * @param pustrBody  the body text (unicode), stored in mpustrBody
 * @param pustrFooter  the footer text (unicode), stored in mpustrFooter
 * @param pustrTitle  the title text (unicode), stored in mpustrTitle
 */
cFEStateAuthDNASError::cFEStateAuthDNASError(cUIEngine* pEngine, cFEStateNet* pParentState, unsigned short* pustrBody,
    unsigned short* pustrFooter, unsigned short* pustrTitle)
    : cFEStateNet(pEngine, pParentState)
{
    mpustrBody = pustrBody;
    mpustrFooter = pustrFooter;
    mpustrTitle = pustrTitle;
    mHashName = 69;
}
#endif

extern void* cFEStateAuthDNASError_vtbl[];
extern "C" void* cFEStateNet__cFEStateNet(void*) __asm__("_$_11cFEStateNet");

//100%
INCLUDE_ASM("fe/feasyncfile", _$_21cFEStateAuthDNASError);
#ifdef SKIP_ASM
/**
 * Destroys the DNAS authentication error state; it owns nothing of its own, so its cFEStateNet part does the work and
 * frees it when asked.
 */
cFEStateAuthDNASError::~cFEStateAuthDNASError()
{
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNASError_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_207DNASerror[];
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);

/**
 * Creates and plays the "207DNASerror" screen.
 */
void cFEStateAuthDNASError::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, ((cFEStateNet*)this), GetHashValue32(str_207DNASerror), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        screen = cUIScreen_playFrame(screen, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNASError_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_Footer[];
extern char str_Body[];
extern char str_Title[];
extern char str_dnasGroup[];
extern char str_MenuDNAS[];

static inline int IsHash1B6BB8(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Binds the DNAS error popup's widgets: "Footer", "Body" and "Title" are kept in mpFooter / mpBody / mpTitle.
 *
 * "dnasGroup" is made visible and "MenuDNAS" gets mAttrMenu.mDisableDirSound (bit 3).
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateAuthDNASError::onWidgetCreate(cUIThing* obj)
{
    if (IsHash1B6BB8(obj->mHashName, str_Footer)) {
        mpFooter = (cUIText*)obj;
    } else if (IsHash1B6BB8(obj->mHashName, str_Body)) {
        mpBody = (cUIText*)obj;
    } else if (IsHash1B6BB8(obj->mHashName, str_Title)) {
        mpTitle = (cUIText*)obj;
    } else if (IsHash1B6BB8(obj->mHashName, str_dnasGroup)) {
        obj->setVisible(1);
    } else if (IsHash1B6BB8(obj->mHashName, str_MenuDNAS)) {
        ((cUIMenu*)obj)->mAttrMenu.mDisableDirSound = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNASError_onGainTransition);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIScreen;
unsigned short cUIScreen_getFrameByLabel(cUIScreen* self, int label);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" int strlen1(void* p);
extern "C" void cUIText_setUnicodeStringWrap(void* text, void* str);
extern char str_short[];
extern char str_full[];
extern char str_Animation_Start[];

static inline void PlayLabel_001B6C98(void* vvself, char* label)
{
    cUIState* vself = (cUIState*)vvself;
    cUIState* self = (cUIState*)vself;
    int frame = cUIScreen_getFrameByLabel(self->mpScreen, GetHashValue32(label));
    if (frame != cUIScreen::kNoFrame) {
        cUIScreen_playFrame(self->mpScreen, frame, 1);
    }
}

/**
 * Fills the DNAS error popup the first time it opens.
 *
 * An empty footer plays the "short" layout and hides mpFooter; otherwise plays "full" and wraps the footer text in.
 * The body and title are wrapped into their widgets, or hidden when empty. Finally plays "Animation Start".
 *
 * @param on  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 1 (the transition is done)
 */
bool cFEStateAuthDNASError::onGainTransition(int on)
{
    if (on) {
        if (strlen1(mpustrFooter) == 0) {
            PlayLabel_001B6C98(this, str_short);
            mpFooter->setVisible(0);
        } else {
            PlayLabel_001B6C98(this, str_full);
            cUIText_setUnicodeStringWrap(mpFooter, mpustrFooter);
        }
        if (strlen1(mpustrBody) == 0) {
            mpBody->setVisible(0);
        } else {
            cUIText_setUnicodeStringWrap(mpBody, mpustrBody);
        }
        if (strlen1(mpustrTitle) == 0) {
            mpTitle->setVisible(0);
        } else {
            cUIText_setUnicodeStringWrap(mpTitle, mpustrTitle);
        }
        PlayLabel_001B6C98(this, str_Animation_Start);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNASError_handleEvent);
#ifdef SKIP_ASM
class cFEStateAuthDNASError_handleEvent_cObj {
public:
    char pad[0x8];
    virtual int v01(int, int);
    virtual int v02(int, int);
    virtual int v03(int, int);
    virtual int v04(int, int);
    virtual int v05(int, int);
    virtual int v06(int, int);
    virtual int v07(int, int);
    virtual int v08(int, int);
    virtual int v09(int, int);
    virtual int v10(int, int);
    virtual int v11(int, int);
    virtual int v12(int, int);
    virtual int v13(int, int);
    virtual int v14(int, int);
    virtual int v15(int, int);
    virtual int v16(int, int);
    virtual int v17(int, int);
    virtual int v18(int, int);
    virtual int v19(int, int);
    virtual int v20(int, int);
    virtual int v21(int, int);
    virtual int v22(int, int);
    virtual int v23(int, int);
    virtual int handleEvent(int, void*);
};

/**
 * Passes an event on to the DNAS error popup's parent state instead of handling it.
 *
 * Calls handleEvent (vtable slot 24) on mpParentState, the cFEStateNetConfig that pushed the popup when
 * authentication failed (cFEStateNetConfig_onDNASAuthPopupEvent), with both arguments unchanged, the same body as cScreenPopup_handleEvent and
 * cFEStateAuthDNAS_handleEvent; the cFEStateNet handler cFEStateNet_handleEvent never runs for the popup.
 *
 * @param msg  event message (On Tour: msg)
 * @param pParam  event parameter (On Tour: pParam)
 * @return the parent state's handleEvent result
 */
int cFEStateAuthDNASError::handleEvent(int msg, void* pParam)
{
    return ((cFEStateAuthDNASError_handleEvent_cObj*)mpParentState)->handleEvent(msg, pParam);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNASError_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);

/**
 * Closes the DNAS error popup on select or back: tells the parent state (slot 17, onPopupEvent) kONSCREENPOPUPOPTION0.
 *
 * kONOPTION and kONMISC are ignored; the rest go to the cFEStateNet handler (cFEStateNet_onWidgetEvent).
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateAuthDNASError::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONNEXT:
    case cUIState::kONPREV:
        mpParentState->onPopupEvent(this, 0xF);
        break;
    case cUIState::kONOPTION:
    case cUIState::kONMISC:
        break;
    default:
        cFEStateNet_onWidgetEvent(((cFEStateNet*)this), pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateAuthDNASError_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Menu events on the DNAS error popup: reports kONOPTION and kONMISC as handled (0x100), every other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param key  the menu event (On Tour Event)
 * @return 0x100 for kONOPTION and kONMISC, else 0x101
 */
int cFEStateAuthDNASError::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 8) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_cFEStateNetAccountMem);
#ifdef SKIP_ASM
extern "C" void cSharedLoginMan_createInstance();
extern "C" char* strcpy(char* dst, const char* src);
extern char AccountData[];

static inline void SetNames_001B6ED0(char* buf1, char* buf2, const char* a, const char* b)
{
    if (a) {
        strcpy(buf1, a);
    }
    if (b) {
        strcpy(buf2, b);
    }
}

/**
 * Constructs the online-account memory-card popup state and picks its first card step from the mode.
 *
 * Runs the cFEBlankPopup constructor, stores cFEStateNetAccountMem_vtbl, clears the name, password, errors and flags,
 * copies @p name and @p name2 into mszUserName / mszPassword, and starts cFEStateNetAccountMem_setStep at the
 * mode's step: 0 -> 0, 1 -> 5, 2 -> 0xB, 3 -> 0x13 (mode 3 copies the names from AccountData instead), stored in
 * miStartState. Finally creates the card object SharedLoginMan (cSharedLoginMan_createInstance).
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine), for the base constructor
 * @param owner  the parent state told of the result (mpParentState), for the base constructor
 * @param mode  which card operation to run (0, 1, 2 or 3; see above)
 * @param name  the account name (LobbyMan mUserName / tLobbyAccount mName at the call sites)
 * @param name2  the account password
 */
cFEStateNetAccountMem::cFEStateNetAccountMem(cUIEngine* pEngine, cUIState* owner, int mode, const char* name,
        const char* name2) : cFEBlankPopup(pEngine, owner)
{
    char* buf1 = mszUserName;
    char* buf2 = mszPassword;
    mszUserName[0] = 0;
    mszPassword[0] = 0;
    miError = 0;
    mbCardError = 0;
    mbCardBusy = 0;
    mbAccountMismatch = 0;
    SetNames_001B6ED0(buf1, buf2, name, name2);
    switch (mode) {
    case 0:
        setStep(0);
        miStartState = 0;
        break;
    case 1:
        setStep(5);
        miStartState = 5;
        break;
    case 2:
        setStep(11);
        miStartState = 11;
        break;
    case 3:
        SetNames_001B6ED0(buf1, buf2, AccountData, AccountData + 0x11);
        setStep(19);
        miStartState = 19;
        break;
    }
    cSharedLoginMan_createInstance();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem__cFEStateNetAccountMem);
#ifdef SKIP_ASM
extern void* cFEStateNetAccountMem_vtbl[];
extern void* cFEBlankPopup_vtbl[];
extern "C" void cSharedLoginMan_destroyInstance();
// PORT: unit declares cFEStateNet__cFEStateNet with one arg; the body takes (self, flags)
extern "C" void cFEStateNet__cFEStateNet_dtor(void* self, int flags) __asm__("_$_11cFEStateNet");

/**
 * Destroys the online-account memory-card popup: deletes the card object, then runs the base destructors.
 *
 * Restores cFEStateNetAccountMem_vtbl, deletes SharedLoginMan (cSharedLoginMan_destroyInstance), stores cFEBlankPopup's vtable cFEBlankPopup_vtbl
 * and runs the cFEStateNet destructor (cFEStateNet__cFEStateNet) with @p flags.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory (handled by the base destructor)
 */
extern "C" void cFEStateNetAccountMem__cFEStateNetAccountMem(cFEStateNetAccountMem* self, int flags)
{
    VPTR_OF(cListNode, self) = cFEStateNetAccountMem_vtbl;
    cSharedLoginMan_destroyInstance();
    VPTR_OF(cListNode, self) = cFEBlankPopup_vtbl;
    cFEStateNet__cFEStateNet_dtor(((cFEStateNet*)self), flags);
}
#endif

extern "C" void* cFEBlankPopup_onCreateScreen(cFEStateNet* self);

//99.29%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_onCreateScreen__FPv);
#ifdef SKIP_ASM
/**
 * Creates the account popup's screen: the cFEBlankPopup handler (cFEBlankPopup_onCreateScreen) adds and plays its blank screen.
 */
void cFEStateNetAccountMem::onCreateScreen()
{
    cFEBlankPopup_onCreateScreen((cFEStateNet*)this);
}
#endif

extern "C" void* cFEStateNetAccountMem_copyToAccountData(cFEStateNetAccountMem*);

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_clearAccount__FPv);
#ifdef SKIP_ASM
/**
 * Clears mszUserName and mszPassword and copies the empty names into the saved-account buffer.
 *
 * Runs after the account was deleted from the card (cFEStateNetAccountMem_updateDeleteStep); the copy is cFEStateNetAccountMem_copyToAccountData.
 *
 * @return the value left by cFEStateNetAccountMem_copyToAccountData
 */
void* cFEStateNetAccountMem::clearAccount()
{
    int zero = 0;
    mszUserName[0] = (signed char)zero;
    mszPassword[0] = (signed char)zero;
    return copyToAccountData();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_setStep);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
// PORT: the unit declares cFEStateNetAccountMem_copyToAccountData as returning void*; the result is unused here
extern "C" void cFEStateNetAccountMem_copyToAccountData_v(void* self) __asm__("cFEStateNetAccountMem_copyToAccountData");
extern "C" void cFEStateNetAccountMem_showErrorPopup(char* self, unsigned int msg);
extern "C" int cSharedLoginMan_getCardFreeSpace(void* p);
extern "C" void cSharedLoginMan_clearCardChanged(void* p);
void cSharedLoginMan_requestReadAccount(void* p);
void cSharedLoginMan_requestSaveAccount(void* p);
void cSharedLoginMan_requestCreateAccount(void* p);
void func_00265E20(void* p);
void cSharedLoginMan_requestFormat(void* p);
extern "C" void strcpy1(void* str, int a1);
// PORT: sprintf1 is a varargs formatter (dst, fmt, ...); the unit declares a 3-arg view
extern "C" void sprintf1_1B70D0(void* str, int fmt, ...) __asm__("sprintf1");
extern "C" void usprintf(char* buf, const char* fmt, int a2);
extern "C" void cUIStateStack_pop(void* self, int a1);
extern int* SharedLoginMan;
extern char str_pct_d_b[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];
extern char str_kT_MEMFECheckingCardPS2[];
extern char str_kT_POPUPCMNEABigLogin[];
extern char str_kT_MEMOVOverWriteFile[];
extern char str_kT_MEMOVSaveSavingPS2NGC[];
extern char str_kT_MEMFormatCardPS2[];
extern char str_kT_MEMFormattingPS2[];
extern char str_kT_POPUPTITLEDeleteAccount[];
extern char str_kT_MEMDeletingPS2[];
extern char str_kT_MEMOVDamagedDataPS2[];

struct sVEntry_001B70D0 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc1B70D0(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001B70D0* vt = (sVEntry_001B70D0*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}


// PORT: the unit declares cFEStateNetAccountMem_setStep as returning void*; it returns nothing useful
extern "C" void cFEStateNetAccountMem_setStep_v(void* self, int state) __asm__("cFEStateNetAccountMem_setStep");

/**
 * Moves the account memory-card popup to a new step (miState) and starts that step's card request and popup.
 *
 * Card requests go to the shared-login manager SharedLoginMan (its state word, driven by cSharedLoginMan_update); texts are
 * formatted into mustrText and shown with cFEStateNetAccountMem_showPopup (slot "1"). 1, 6, 12, 20: "kT_MEMFECheckingCardPS2" and a read
 * (cSharedLoginMan_requestReadAccount). 7: "kT_MEMOVOverWriteFile" Yes/No (popup id 8). 8: copies the names (cFEStateNetAccountMem_copyToAccountData) and saves
 * (cSharedLoginMan_requestSaveAccount, "kT_MEMOVSaveSavingPS2NGC"). 13: "kT_MEMFormatCardPS2" Yes/No (id 14). 14: formats (cSharedLoginMan_requestFormat).
 * 16: below 17 KB free (cSharedLoginMan_getCardFreeSpace) sets miError 3 and goes to 17, else creates the save (cSharedLoginMan_requestCreateAccount). 21:
 * "kT_POPUPTITLEDeleteAccount" Yes/No (id 22). 22: deletes (func_00265E20, "kT_MEMDeletingPS2"). 25:
 * "kT_MEMOVDamagedDataPS2" Yes/No (id 26). 26: func_00265E20 with the saving text. 27: like 16 without the space check.
 * 3, 9, 15, 17, 23 (after copying the names) and 28 show the result popup cFEStateNetAccountMem_showErrorPopup for miError. 4, 10, 18, 24, 29
 * pop this popup (cUIStateStack_pop). 8, 22 and 26 jump to 9, 23 and 28 when mbCardError is set; mbCardBusy is 1 while
 * a request runs. 0, 5, 11 and 19 clear mbCardError and mbCardBusy, 2 only mbCardBusy. The Yes/No popups' ids are the
 * next step (default option 1).
 *
 * @param state  the new step
 */
void cFEStateNetAccountMem::setStep(int state)
{
    char buf[0x20];
    miState = state;
    int str = Loc1B70D0(str_kT_POPUPCMNEABigLogin);
    usprintf(buf, str_pct_d_b, 1);
    switch ((unsigned int)state) {
    case 1: {
        unsigned short* text = mustrText;
        cSharedLoginMan_clearCardChanged(SharedLoginMan);
        cSharedLoginMan_requestReadAccount(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMFECheckingCardPS2), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 6: {
        unsigned short* text = mustrText;
        cSharedLoginMan_clearCardChanged(SharedLoginMan);
        cSharedLoginMan_requestReadAccount(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMFECheckingCardPS2), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 7: {
        unsigned short* text = mustrText;
        mbCardError = 0;
        mbCardBusy = 0;
        cSharedLoginMan_clearCardChanged(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMOVOverWriteFile), str);
        int yesId = GetHashValue32(str_kT_CMNYes);
        int noId = GetHashValue32(str_kT_CMNNo);
        showPopup(8, 1, yesId, noId, 0, text);
        break;
    }
    case 8: {
        cFEStateNetAccountMem_copyToAccountData_v(this);
        mbCardBusy = 1;
        if (mbCardError != 0) {
            setStep(9);
            break;
        }
        unsigned short* text = mustrText;
        cSharedLoginMan_requestSaveAccount(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMOVSaveSavingPS2NGC), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 12: {
        unsigned short* text = mustrText;
        cSharedLoginMan_clearCardChanged(SharedLoginMan);
        cSharedLoginMan_requestReadAccount(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMFECheckingCardPS2), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 13: {
        unsigned short* text = mustrText;
        mbCardBusy = 0;
        mbCardError = 0;
        cSharedLoginMan_clearCardChanged(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMFormatCardPS2), buf);
        int yesId = GetHashValue32(str_kT_CMNYes);
        int noId = GetHashValue32(str_kT_CMNNo);
        showPopup(0xE, 1, yesId, noId, 0, text);
        break;
    }
    case 14: {
        mbCardBusy = 1;
        unsigned short* text = mustrText;
        cSharedLoginMan_requestFormat(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMFormattingPS2), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 16: {
        mbCardBusy = 0;
        if (cSharedLoginMan_getCardFreeSpace(SharedLoginMan) < 17) {
            miError = 3;
            setStep(17);
            break;
        }
        mbCardBusy = 1;
        unsigned short* text = mustrText;
        cFEStateNetAccountMem_copyToAccountData_v(this);
        cSharedLoginMan_requestCreateAccount(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMOVSaveSavingPS2NGC), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 0:
    case 5:
    case 11:
    case 19:
        mbCardError = 0;
    case 2:
        mbCardBusy = 0;
        break;
    case 20: {
        unsigned short* text = mustrText;
        cSharedLoginMan_clearCardChanged(SharedLoginMan);
        cSharedLoginMan_requestReadAccount(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMFECheckingCardPS2), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 21: {
        unsigned short* text = mustrText;
        mbCardBusy = 0;
        mbCardError = 0;
        cSharedLoginMan_clearCardChanged(SharedLoginMan);
        strcpy1(text, Loc1B70D0(str_kT_POPUPTITLEDeleteAccount));
        int yesId = GetHashValue32(str_kT_CMNYes);
        int noId = GetHashValue32(str_kT_CMNNo);
        showPopup(22, 1, yesId, noId, 0, text);
        break;
    }
    case 22: {
        mbCardBusy = 1;
        if (mbCardError != 0) {
            setStep(23);
            break;
        }
        unsigned short* text = mustrText;
        func_00265E20(SharedLoginMan);
        strcpy1(text, Loc1B70D0(str_kT_MEMDeletingPS2));
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 23:
        cFEStateNetAccountMem_copyToAccountData_v(this);
    case 3:
    case 9:
    case 15:
    case 17:
        cFEStateNetAccountMem_showErrorPopup((char*)this, miError);
        break;
    case 25: {
        unsigned short* text = mustrText;
        mbCardBusy = 0;
        mbCardError = 0;
        cSharedLoginMan_clearCardChanged(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMOVDamagedDataPS2), buf);
        int yesId = GetHashValue32(str_kT_CMNYes);
        int noId = GetHashValue32(str_kT_CMNNo);
        showPopup(26, 1, yesId, noId, 0, text);
        break;
    }
    case 26: {
        mbCardBusy = 1;
        if (mbCardError != 0) {
            setStep(0x1C);
            break;
        }
        unsigned short* text = mustrText;
        func_00265E20(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMOVSaveSavingPS2NGC), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 27: {
        mbCardBusy = 1;
        unsigned short* text = mustrText;
        cFEStateNetAccountMem_copyToAccountData_v(this);
        cSharedLoginMan_requestCreateAccount(SharedLoginMan);
        sprintf1_1B70D0(text, Loc1B70D0(str_kT_MEMOVSaveSavingPS2NGC), buf);
        showPopup(0, 0, 0, 0, 0, text);
        break;
    }
    case 4:
    case 10:
    case 18:
    case 24:
    case 29:
        cUIStateStack_pop(&mpEngine->mStateStack, 1);
        break;
    case 28:
        cFEStateNetAccountMem_showErrorPopup((char*)this, miError);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_showPopup);
#ifdef SKIP_ASM
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);

/**
 * Shows a popup for the account memory-card popup: 0, 1 or 2 buttons, optional title and unicode body text.
 *
 * Two buttons get @p defaultSel as miDefaultOption, one button option 0; with none it is button-less. The title and
 * body are stored as unicode string pointers (type 1). Sets miMiscData to @p popupId, mbPassUpdate, and clears
 * mbReceivePrev (no back) in every case.
 *
 * @param popupId  popup id (the step to go to on Yes)
 * @param defaultSel  default option with two buttons
 * @param firstButton  hash of the first option text, or 0 for none
 * @param secondButton  hash of the second option text, or 0
 * @param titleText  unicode title, or 0
 * @param bodyText  unicode message, or 0
 */
void cFEStateNetAccountMem::showPopup(int popupId, int defaultSel, int firstButton, int secondButton,
        const unsigned short* titleText, const unsigned short* bodyText)
{
    cScreenPopup* popup = (cScreenPopup*)createPopup();
    cPopupInfo* sub = &popup->info;
    if (firstButton != 0) {
        if (secondButton != 0) {
            popup->info.meType = 2;
            sub->setPopupOptionNames2(0, firstButton);
            sub->setPopupOptionNames2(1, secondButton);
            popup->info.miDefaultOption = defaultSel;
        } else {
            popup->info.meType = 1;
            sub->setPopupOptionNames2(0, firstButton);
            popup->info.miDefaultOption = 0;
        }
    } else {
        popup->info.meType = 0;
        popup->info.mbReceivePrev = 0;
        popup->info.miDefaultOption = 0;
    }
    if (titleText != 0) {
        sub->mtTitle.pustr = titleText;
        sub->mtTitle.eType = 1;
    }
    if (bodyText != 0) {
        sub->mtMessage.pustr = bodyText;
        sub->mtMessage.eType = 1;
    }
    sub->miMiscData = popupId;
    sub->mbReceivePrev = 0;
    sub->mbPassUpdate = 1;
    cFEStateNet::showPopup(popup);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_copyToAccountData);
#ifdef SKIP_ASM
extern "C" void sharedlogin_setAccountName(void*);
extern "C" void* sharedlogin_setAccountPassword(void*);

/**
 * Copies mszUserName and mszPassword into the saved-account buffer AccountData (sharedlogin_setAccountName, sharedlogin_setAccountPassword).
 *
 * @return the value left by sharedlogin_setAccountPassword, which returns nothing (strcpy's result there: the password field)
 */
void* cFEStateNetAccountMem::copyToAccountData()
{
    sharedlogin_setAccountName((char*)&mszUserName);
    return sharedlogin_setAccountPassword((char*)&mszPassword);
}
#endif

extern "C" void* cFEStateNetAccountMem_setStep(void*, int);

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_updateCheckCardStep__FPv);
#ifdef SKIP_ASM
/**
 * Moves the account memory-card popup to step 2 (wait for the card read): cFEStateNetAccountMem_setStep(self, 2).
 *
 * @return the value left by cFEStateNetAccountMem_setStep, which returns nothing
 */
void* cFEStateNetAccountMem::updateCheckCardStep()
{
    return cFEStateNetAccountMem_setStep(this, 2);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_updateLoadReadStep);
#ifdef SKIP_ASM
extern int* SharedLoginMan;
extern "C" void* cFEStateNetAccountMem_setStep(void*, int);

static inline bool IsMode_001B77C8(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 2 of the account memory-card popup (load): finishes when the read is done.
 *
 * Read succeeded (manager state 4): step 4 (close). Read failed (state 5): step 4 for miError 1, else step 3 (the error
 * popup).
 */
void cFEStateNetAccountMem::updateLoadReadStep()
{
    if (IsMode_001B77C8(4)) {
        cFEStateNetAccountMem_setStep(this, 4);
    } else if (IsMode_001B77C8(5)) {
        if (miError == 1) {
            cFEStateNetAccountMem_setStep(this, 4);
        } else {
            cFEStateNetAccountMem_setStep(this, 3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_updateSaveReadStep);
#ifdef SKIP_ASM
extern int* SharedLoginMan;
extern "C" void* cFEStateNetAccountMem_setStep(void*, int);
extern "C" int cSharedLoginMan_isCardUnformatted(void* p);

static inline bool IsMode_001B7820(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 6 of the account memory-card popup (save): picks the next step from the card read.
 *
 * Read succeeded (manager state 4): step 7 (ask to overwrite). Failed (5): miError 2 on an available, unformatted card
 * (cSharedLoginMan_isCardUnformatted) goes to 13 (ask to format), 1 to 16 (create the save), 5 or 6 to 25 (damaged data), anything else to
 * 9 (error popup).
 */
void cFEStateNetAccountMem::updateSaveReadStep()
{
    if (IsMode_001B7820(4)) {
        cFEStateNetAccountMem_setStep(this, 7);
    } else if (IsMode_001B7820(5)) {
        if (miError == 2 && cSharedLoginMan_isCardUnformatted(SharedLoginMan) != 0) {
            cFEStateNetAccountMem_setStep(this, 13);
        } else if (miError == 1) {
            cFEStateNetAccountMem_setStep(this, 0x10);
        } else if (miError == 5) {
            cFEStateNetAccountMem_setStep(this, 25);
        } else if (miError == 6) {
            cFEStateNetAccountMem_setStep(this, 25);
        } else {
            cFEStateNetAccountMem_setStep(this, 9);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_updateSaveStep);
#ifdef SKIP_ASM
extern int* SharedLoginMan;
extern "C" void* cFEStateNetAccountMem_setStep(void*, int);

static inline bool IsMode_001B78F0(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 8 of the account memory-card popup: the save finished (manager state 8, step 10) or failed (9, step 9).
 */
void cFEStateNetAccountMem::updateSaveStep()
{
    if (IsMode_001B78F0(8)) {
        cFEStateNetAccountMem_setStep(this, 10);
    } else if (IsMode_001B78F0(9)) {
        cFEStateNetAccountMem_setStep(this, 9);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_updateMode2ReadStep);
#ifdef SKIP_ASM
extern int* SharedLoginMan;
extern "C" void* cFEStateNetAccountMem_setStep(void*, int);
extern "C" int cSharedLoginMan_isCardUnformatted(void* p);

static inline bool IsMode_001B7938(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 12 of the account memory-card popup: picks the next step from the card read, like cFEStateNetAccountMem_updateSaveReadStep.
 *
 * Read succeeded: step 7. Failed: miError 2 on an available, unformatted card goes to 13, 1 to 16, 5 or 6 to 25,
 * anything else to 17 (where cFEStateNetAccountMem_updateSaveReadStep uses 9).
 */
void cFEStateNetAccountMem::updateMode2ReadStep()
{
    if (IsMode_001B7938(4)) {
        cFEStateNetAccountMem_setStep(this, 7);
    } else if (IsMode_001B7938(5)) {
        if (miError == 2 && cSharedLoginMan_isCardUnformatted(SharedLoginMan) != 0) {
            cFEStateNetAccountMem_setStep(this, 13);
        } else if (miError == 1) {
            cFEStateNetAccountMem_setStep(this, 0x10);
        } else if (miError == 5) {
            cFEStateNetAccountMem_setStep(this, 25);
        } else if (miError == 6) {
            cFEStateNetAccountMem_setStep(this, 25);
        } else {
            cFEStateNetAccountMem_setStep(this, 17);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_updateFormatStep);
#ifdef SKIP_ASM
extern int* SharedLoginMan;
extern "C" void* cFEStateNetAccountMem_setStep(void*, int);

static inline bool IsMode_001B7A08(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 14 of the account memory-card popup: format done (manager state 21, step 16: create the save) or failed
 * (22, step 15).
 */
void cFEStateNetAccountMem::updateFormatStep()
{
    if (IsMode_001B7A08(21)) {
        cFEStateNetAccountMem_setStep(this, 0x10);
    } else if (IsMode_001B7A08(22)) {
        cFEStateNetAccountMem_setStep(this, 0xF);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_updateCreateSaveStep);
#ifdef SKIP_ASM
extern int* SharedLoginMan;
extern "C" void* cFEStateNetAccountMem_setStep(void*, int);

static inline bool IsMode_001B7A50(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 16 of the account memory-card popup: the save was created (manager state 12, step 18) or not (13, step 17).
 */
void cFEStateNetAccountMem::updateCreateSaveStep()
{
    if (IsMode_001B7A50(0xC)) {
        cFEStateNetAccountMem_setStep(this, 18);
    } else if (IsMode_001B7A50(13)) {
        cFEStateNetAccountMem_setStep(this, 17);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_updateDeleteReadStep);
#ifdef SKIP_ASM
extern "C" void* cFEStateNetAccountMem_setStep(void*, int);
extern "C" int cSharedLoginMan_isCardUnformatted(void* p);
extern "C" int strcmp(const char* a, const char* b);
extern int* SharedLoginMan;
extern char AccountData[];

static inline bool IsMode_001B7A98(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 20 of the account memory-card popup (delete): checks the saved account before asking to delete it.
 *
 * Read succeeded: when the card's account (AccountData name / AccountData + 0x11 password) differs from mszUserName /
 * mszPassword it sets miError 24, mbAccountMismatch and mbCardError and goes to 23 (error popup), else to 21 (ask to
 * delete). Read failed: miError 1 is treated like a mismatch; 5 or 6 go to 21; 2 sets miError 24 and mbAccountMismatch
 * when the card is available but unformatted, then calls cFEStateNetAccountMem_setStep(self, 23) twice (the branch falls into the
 * default one; likely bug); anything else goes to 23.
 */
void cFEStateNetAccountMem::updateDeleteReadStep()
{
    if (IsMode_001B7A98(4)) {
        if (strcmp(AccountData, (char*)&mszUserName) != 0 || strcmp(AccountData + 0x11, (char*)&mszPassword) != 0) {
            miError = 0x18;
            mbAccountMismatch = 1;
            mbCardError = 1;
            cFEStateNetAccountMem_setStep(this, 23);
        } else {
            cFEStateNetAccountMem_setStep(this, 21);
        }
    } else if (IsMode_001B7A98(5)) {
        int error = miError;
        if (error == 1) {
            mbAccountMismatch = 1;
            mbCardError = 1;
            miError = 0x18;
            cFEStateNetAccountMem_setStep(this, 23);
        } else if (error == 5) {
            cFEStateNetAccountMem_setStep(this, 21);
        } else if (error == 6) {
            cFEStateNetAccountMem_setStep(this, 21);
        } else if (error == 2) {
            if (cSharedLoginMan_isCardUnformatted(SharedLoginMan) != 0) {
                mbAccountMismatch = 1;
                miError = 0x18;
            }
            cFEStateNetAccountMem_setStep(this, 23);
            goto dflt;
        } else {
        dflt:
            cFEStateNetAccountMem_setStep(this, 23);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_updateDeleteStep);
#ifdef SKIP_ASM
extern int* SharedLoginMan;
extern "C" void* cFEStateNetAccountMem_setStep(void*, int);
void* cFEStateNetAccountMem_clearAccount(void* self);

static inline bool IsMode_001B7BC0(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 22 of the account memory-card popup: after the delete clears the names (cFEStateNetAccountMem_clearAccount) and goes to 24, or
 * to 23 on failure.
 *
 * Manager state 16 is success, 17 failure.
 */
void cFEStateNetAccountMem::updateDeleteStep()
{
    if (IsMode_001B7BC0(0x10)) {
        clearAccount();
        cFEStateNetAccountMem_setStep(this, 0x18);
    } else if (IsMode_001B7BC0(17)) {
        cFEStateNetAccountMem_setStep(this, 23);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_updateRemoveDamagedStep);
#ifdef SKIP_ASM
extern int* SharedLoginMan;
extern "C" void* cFEStateNetAccountMem_setStep(void*, int);

static inline bool IsMode_001B7C28(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 26 of the account memory-card popup: after removing damaged data goes to 27 (create the save), or to 28 on
 * failure.
 *
 * Manager state 16 is success, 17 failure.
 */
void cFEStateNetAccountMem::updateRemoveDamagedStep()
{
    if (IsMode_001B7C28(0x10)) {
        cFEStateNetAccountMem_setStep(this, 27);
    } else if (IsMode_001B7C28(17)) {
        cFEStateNetAccountMem_setStep(this, 0x1C);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_updateRecreateSaveStep);
#ifdef SKIP_ASM
extern int* SharedLoginMan;
extern "C" void* cFEStateNetAccountMem_setStep(void*, int);

static inline bool IsMode_001B7C70(int m)
{
    return *SharedLoginMan == m;
}

/**
 * Runs step 27 of the account memory-card popup: the save was created (manager state 12, step 29) or not (13, step 28).
 */
void cFEStateNetAccountMem::updateRecreateSaveStep()
{
    if (IsMode_001B7C70(0xC)) {
        cFEStateNetAccountMem_setStep(this, 29);
    } else if (IsMode_001B7C70(13)) {
        cFEStateNetAccountMem_setStep(this, 0x1C);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_onUpdate);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int* SharedLoginMan;
extern "C" void cSharedLoginMan_update(void* self);
extern "C" int cSharedLoginMan_hasCardChanged(void* self);
extern "C" void cSharedLoginMan_recheckCard(void* self);
extern "C" void* cFEStateNetAccountMem_setStep(void*, int);
void* cFEStateNetAccountMem_updateCheckCardStep(void* self);
extern "C" void cFEStateNetAccountMem_updateLoadReadStep(cFEStateNetAccountMem* self);
extern "C" void cFEStateNetAccountMem_updateSaveReadStep(cFEStateNetAccountMem* self);
extern "C" void cFEStateNetAccountMem_updateSaveStep(cFEStateNetAccountMem* self);
extern "C" void cFEStateNetAccountMem_updateMode2ReadStep(cFEStateNetAccountMem* self);
extern "C" void cFEStateNetAccountMem_updateFormatStep(cFEStateNetAccountMem* self);
extern "C" void cFEStateNetAccountMem_updateCreateSaveStep(cFEStateNetAccountMem* self);
extern "C" void cFEStateNetAccountMem_updateDeleteReadStep(cFEStateNetAccountMem* self);
extern "C" void cFEStateNetAccountMem_updateDeleteStep(cFEStateNetAccountMem* self);
extern "C" void cFEStateNetAccountMem_updateRemoveDamagedStep(cFEStateNetAccountMem* self);
extern "C" void cFEStateNetAccountMem_updateRecreateSaveStep(cFEStateNetAccountMem* self);

/**
 * Runs one frame of the account memory-card popup: polls the card and steps the current card state.
 *
 * Updates the card object SharedLoginMan (cSharedLoginMan_update) and copies its status word into miError; when cSharedLoginMan_hasCardChanged
 * reports a card change it sets mbCardError (and error 2 if none). Then by miState: the start steps 0, 5, 11 and 19
 * advance to 1, 6, 12 and 20 with cFEStateNetAccountMem_setStep; 1, 2, 6, 8, 12, 14, 16, 20, 22, 26 and 27 run their step helpers
 * (cFEStateNetAccountMem_updateCheckCardStep .. cFEStateNetAccountMem_updateRecreateSaveStep); the popup-wait states 7, 13, 21 and 25 call cSharedLoginMan_recheckCard on the card; 28 and
 * 29 do nothing.
 */
void cFEStateNetAccountMem::onUpdate()
{
    cSharedLoginMan_update(SharedLoginMan);
    int* mc = SharedLoginMan;
    miError = mc[1];
    if (cSharedLoginMan_hasCardChanged(mc) != 0) {
        mbCardError = 1;
        if (miError == 0) {
            miError = 2;
        }
    }
    switch (miState) {
    case 0: cFEStateNetAccountMem_setStep(this, 1); break;
    case 1: this->updateCheckCardStep(); break;
    case 2: this->updateLoadReadStep(); break;
    case 5: cFEStateNetAccountMem_setStep(this, 6); break;
    case 6: this->updateSaveReadStep(); break;
    case 8: this->updateSaveStep(); break;
    case 11: cFEStateNetAccountMem_setStep(this, 0xC); break;
    case 12: this->updateMode2ReadStep(); break;
    case 14: this->updateFormatStep(); break;
    case 16: this->updateCreateSaveStep(); break;
    case 19: cFEStateNetAccountMem_setStep(this, 20); break;
    case 20: this->updateDeleteReadStep(); break;
    case 22: this->updateDeleteStep(); break;
    case 7: case 13: case 21: case 25: cSharedLoginMan_recheckCard(SharedLoginMan); break;
    case 26: this->updateRemoveDamagedStep(); break;
    case 27: this->updateRecreateSaveStep(); break;
    case 28: case 29: break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_showErrorPopup);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).

int GetHashValue32(char* str);

extern char str_kT_BTNOK[];


extern char str_pct_d_b[];

extern char str_kT_CMNContinue[];

extern char str_kT_MEMOVNotFormattedPS2[];

extern char str_kT_MEMOVRetry[];

extern int* SharedLoginMan;

extern char str_kT_POPUPCMNEABigLogin[];

extern "C" int cSharedLoginMan_isCardUnformatted(void* p);

extern "C" int cSharedLoginMan_isCardMissing(void* p);

extern char str_kT_MEMOVNotDetectedPS2[];

extern char str_kT_MEMFEFormatFailed[];

// sprintf1 is a varargs formatter (dst, fmt, ...); the plain declaration above is a 3-arg view.
extern "C" void sprintf1_v(void* dst, int fmt, ...) __asm__("sprintf1");

// usprintf is a varargs formatter (buf, fmt, ...); the plain declaration above is a 3-arg view.
extern "C" void usprintf_v(char* buf, const char* fmt, ...) __asm__("usprintf");

extern "C" void cFEStateNetAccountMem_formatNotDetectedText_7E40(char* self) __asm__("cFEStateNetAccountMem_formatNotDetectedText");
extern "C" void cFEStateNetAccountMem_formatFailedText_7E40(char* self) __asm__("cFEStateNetAccountMem_formatFailedText");
extern char str_kT_MEMOnlineTooBigPS2[];
extern char str_kT_MEMOnlineCorruptPS2[];
extern char str_kT_POPUPCMNCardRemoved[];

static inline int Loc_B7E40(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry<int(void*, int)>* vt = (sVEntry<int(void*, int)>*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}

static inline bool IsMode_001B7E40(int m)
{
    return *SharedLoginMan == m;
}


extern "C" void cFEStateNetAccountMem_showErrorPopup_s(cFEStateNetAccountMem* self, unsigned int mode) __asm__("cFEStateNetAccountMem_showErrorPopup");

/**
 * Shows the result popup of a failed account memory-card step, chosen by the card error.
 *
 * Default: one OK option and no text. 2: when no card request ran (mbCardBusy 0) "kT_MEMOVNotFormattedPS2" for an
 * available, unformatted card (cSharedLoginMan_isCardUnformatted), else cFEStateNetAccountMem_formatNotDetectedText's not-detected text; when one ran, cFEStateNetAccountMem_formatFailedText's
 * failure text. 3: "kT_MEMOnlineTooBigPS2" (17 KB needed). 5: in step 3 "kT_MEMOnlineCorruptPS2", else cFEStateNetAccountMem_formatFailedText.
 * 1, 4 and 6-24: cFEStateNetAccountMem_formatFailedText. 0: only when the format failed (manager state 22): "kT_MEMOVNotDetectedPS2" with no
 * card (cSharedLoginMan_isCardMissing), else "kT_MEMFEFormatFailed". Those get Retry / Continue. Except for 2, 3 and 5-in-step-3,
 * mbCardError replaces the text with "kT_POPUPCMNCardRemoved" (Retry / Continue). In step 23 the options
 * become a single Continue. Shown with cFEStateNetAccountMem_showPopup (id -1 with two options, 0 with one; slot "1").
 *
 * @param mode  the card error (miError)
 */
void cFEStateNetAccountMem::showErrorPopup(unsigned int mode)
{
    char buf[0x20];
    unsigned short* cur = 0;
    int secondOption = 0;
    int flag = 1;
    int firstOption = GetHashValue32(str_kT_BTNOK);
    usprintf_v(buf, str_pct_d_b, 1);
    switch (mode) {
    case 2:
        if (mbCardBusy == 0) {
            if (cSharedLoginMan_isCardUnformatted(SharedLoginMan)) {
                sprintf1_v(mustrText, Loc_B7E40(str_kT_MEMOVNotFormattedPS2), buf);
            } else {
                cFEStateNetAccountMem_formatNotDetectedText_7E40((char*)this);
            }
        } else {
            cFEStateNetAccountMem_formatFailedText_7E40((char*)this);
        }
        flag = 0;
        firstOption = GetHashValue32(str_kT_MEMOVRetry);
        secondOption = GetHashValue32(str_kT_CMNContinue);
        cur = mustrText;
        break;
    case 3:
        sprintf1_v(mustrText, Loc_B7E40(str_kT_MEMOnlineTooBigPS2), buf, 17);
        flag = 0;
        firstOption = GetHashValue32(str_kT_MEMOVRetry);
        secondOption = GetHashValue32(str_kT_CMNContinue);
        cur = mustrText;
        break;
    case 5:
        if (miState == 3) {
            flag = 0;
            int loginText = Loc_B7E40(str_kT_POPUPCMNEABigLogin);
            int corruptFormat = Loc_B7E40(str_kT_MEMOnlineCorruptPS2);
            sprintf1_v(mustrText, corruptFormat, loginText, buf);
        } else {
            cFEStateNetAccountMem_formatFailedText_7E40((char*)this);
        }
        firstOption = GetHashValue32(str_kT_MEMOVRetry);
        secondOption = GetHashValue32(str_kT_CMNContinue);
        cur = mustrText;
        break;
    case 1:
    case 4:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
        cFEStateNetAccountMem_formatFailedText_7E40((char*)this);
        firstOption = GetHashValue32(str_kT_MEMOVRetry);
        secondOption = GetHashValue32(str_kT_CMNContinue);
        cur = mustrText;
        break;
    case 0:
        if (IsMode_001B7E40(22)) {
            if (cSharedLoginMan_isCardMissing(SharedLoginMan)) {
                sprintf1_v(mustrText, Loc_B7E40(str_kT_MEMOVNotDetectedPS2), buf);
            } else {
                sprintf1_v(mustrText, Loc_B7E40(str_kT_MEMFEFormatFailed), buf);
            }
            firstOption = GetHashValue32(str_kT_MEMOVRetry);
            secondOption = GetHashValue32(str_kT_CMNContinue);
            cur = mustrText;
        }
        break;
    }
    if (flag && mbCardError != 0) {
        sprintf1_v(mustrText, Loc_B7E40(str_kT_POPUPCMNCardRemoved), buf);
        firstOption = GetHashValue32(str_kT_MEMOVRetry);
        secondOption = GetHashValue32(str_kT_CMNContinue);
        cur = mustrText;
    }
    int popupId = -1;
    if (secondOption == 0)
        popupId = 0;
    if (miState == 23) {
        secondOption = 0;
        firstOption = GetHashValue32(str_kT_CMNContinue);
    }
    showPopup(popupId, 0, firstOption, secondOption, 0, cur);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_formatNotDetectedText);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: usprintf/sprintf1 are varargs formatters; the unit declares fixed-arg views
extern "C" void usprintf_1B8238(char* buf, const char* fmt, ...) __asm__("usprintf");
extern "C" void sprintf1_1B8238(void* dst, int fmt, ...) __asm__("sprintf1");
extern char str_pct_d_b[];
struct sVEntry_001B8238 {
    short delta;
    short index;
    int (*fn)(void*, int);
};
static inline int Loc_001B8238(char* key)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001B8238* vt = (sVEntry_001B8238*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(key));
}
extern char str_kT_POPUPCMNEABigLogin[];
extern char str_kT_MEMFENotDetectedFile[];
extern char str_kT_MEMFENotDetectedSize[];
extern char str_kT_MEMOVNotDetectedPS2[];

/**
 * Writes the "not detected" text for the current account memory-card step into mustrText.
 *
 * Steps 3 and 23: "kT_MEMFENotDetectedFile" (slot 1, "kT_POPUPCMNEABigLogin"); 9, 15 and 17: "kT_MEMFENotDetectedSize"
 * (slot 1, 17 KB); 28: "kT_MEMOVNotDetectedPS2". Other steps leave it unchanged.
 */
void cFEStateNetAccountMem::formatNotDetectedText()
{
    char buf[32];
    usprintf_1B8238(buf, str_pct_d_b, 1);
    switch (miState) {
    case 3:
    case 23: {
        int name = Loc_001B8238(str_kT_POPUPCMNEABigLogin);
        int str = Loc_001B8238(str_kT_MEMFENotDetectedFile);
        sprintf1_1B8238(&mustrText[0], str, 1, name);
        break;
    }
    case 9:
    case 15:
    case 17: {
        int str = Loc_001B8238(str_kT_MEMFENotDetectedSize);
        sprintf1_1B8238(&mustrText[0], str, 1, 17);
        break;
    }
    case 28: {
        int str = Loc_001B8238(str_kT_MEMOVNotDetectedPS2);
        sprintf1_1B8238(&mustrText[0], str, buf);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_formatFailedText);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void usprintf_1B83C0(char* buf, const char* fmt, ...) __asm__("usprintf");
extern "C" void sprintf1_1B83C0(void* dst, int fmt, ...) __asm__("sprintf1");
extern char str_pct_d_b[];
extern char str_kT_MEMOVLoadFailedPS2NGC[];
extern char str_kT_MEMOVSaveFailed[];
extern char str_kT_MEMOVDeleteFailedError[];
extern char str_kT_MEMFEFormatFailed[];

struct sVEntry_001B83C0 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc_001B83C0(char* key)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001B83C0* vt = (sVEntry_001B83C0*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(key));
}

// Formats the localized string for key into the dialog's text buffer (mustrText).
static inline void SetText_001B83C0(cFEStateNetAccountMem* self, char* key, char* buf)
{
    int str = Loc_001B83C0(key);
    sprintf1_1B83C0(self->mustrText, str, buf);
}

/**
 * Writes the "failed" text for the current account memory-card step into mustrText.
 *
 * Step 3: "kT_MEMOVLoadFailedPS2NGC"; 9, 17 and 28: "kT_MEMOVSaveFailed"; 23: "kT_MEMOVDeleteFailedError"; 15:
 * "kT_MEMFEFormatFailed" (slot "1"). Other steps leave it unchanged.
 */
void cFEStateNetAccountMem::formatFailedText()
{
    char buf[32];
    usprintf_1B83C0(buf, str_pct_d_b, 1);
    switch (miState) {
    case 3:
        SetText_001B83C0(this, str_kT_MEMOVLoadFailedPS2NGC, buf);
        break;
    case 9:
    case 17:
    case 28:
        SetText_001B83C0(this, str_kT_MEMOVSaveFailed, buf);
        break;
    case 23:
        SetText_001B83C0(this, str_kT_MEMOVDeleteFailedError, buf);
        break;
    case 15:
        SetText_001B83C0(this, str_kT_MEMFEFormatFailed, buf);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_onPopupEvent);
#ifdef SKIP_ASM
// PORT: the unit declares cFEStateNet_onPopupEvent as returning int; the result is unused here.
extern "C" void cFEStateNet_onPopupEvent_v(void* self, void* a1, int a2) __asm__("cFEStateNet_onPopupEvent");
extern "C" int cFEStateNetAccountMem_getErrorStep(cFEStateNetAccountMem* self, int state);
extern "C" int cSharedLoginMan_isCardMissing(void* p);
extern int* SharedLoginMan;


/**
 * Handles the account popup's events per card state and tells the parent state the result when it closes.
 *
 * Results are reported to mpParentState's slot 17 on kONPOPUPDESTROY (closed); a result is itself a popup event (0xF
 * option 0, 0x10 option 1, 0x11 option 2). States 7/13/21/25 (card prompts): kONSCREENPOPUPOPTION0 goes to
 * cFEStateNetAccountMem_getErrorStep's follow-up step for the state when the card changed (cSharedLoginMan_isCardMissing; error 2) or mbCardError is set
 * (error 6), else to the popup's next state (+0x18) when nonzero; kONSCREENPOPUPOPTION1 / kONSCREENPOPUPPREV set
 * miResult 0x11 (in 7/13/25) or 0x10; kONPOPUPDESTROY reports miResult. State 3: OPTION0 restarts from miStartState
 * when miMiscData is set (else result 0x10), OPTION1 / PREV result 0xF. States 9/15/17/28: OPTION0 result 0x11,
 * OPTION1 / PREV result 0xF. State 23: OPTION0 restarts from step 0 when mbAccountMismatch is set, else result 0x10.
 * States 4/10/18/24/29 report 0xF on close. Every event also goes to the cFEStateNet handler
 * (cFEStateNet_onPopupEvent).
 *
 * @param w  the popup state that sent the event (On Tour pPopup); its miMiscData names the next state
 * @param msg  the popup event (On Tour Event; kONSCREENPOPUPOPTION0 + i option i, kONSCREENPOPUPPREV back,
 *             kONPOPUPDESTROY closed)
 */
void cFEStateNetAccountMem::onPopupEvent(cUIState* w, unsigned int msg)
{
    int result;
    switch (miState) {
    case 7:
    case 13:
    case 21:
    case 25:
        switch (msg) {
        case cUIState::kONSCREENPOPUPOPTION0:
            cFEStateNet_onPopupEvent_v(this, w, cUIState::kONSCREENPOPUPOPTION0);
            if (cSharedLoginMan_isCardMissing(SharedLoginMan) != 0) {
                miError = 2;
                cFEStateNetAccountMem_setStep(this, this->getErrorStep(miState));
            } else if (mbCardError != 0) {
                miError = 6;
                cFEStateNetAccountMem_setStep(this, this->getErrorStep(miState));
            } else {
                int x = w->miMiscData;
                if (x != 0) {
                    cFEStateNetAccountMem_setStep(this, x);
                }
            }
            break;
        case cUIState::kONSCREENPOPUPOPTION1:
        case cUIState::kONSCREENPOPUPPREV: {
            cFEStateNet_onPopupEvent_v(this, w, msg);
            int st = miState;
            if (st == 25 || st == 13 || st == 7) {
                miResult = cUIState::kONSCREENPOPUPOPTION2;
            } else {
                miResult = cUIState::kONSCREENPOPUPOPTION1;
            }
            break;
        }
        case cUIState::kONPOPUPDESTROY:
            cFEStateNet_onPopupEvent_v(this, w, cUIState::kONPOPUPDESTROY);
            mpParentState->onPopupEvent(this, miResult);
            break;
        default:
            cFEStateNet_onPopupEvent_v(this, w, msg);
            break;
        }
        break;
    case 3:
        switch (msg) {
        case cUIState::kONSCREENPOPUPOPTION0:
            cFEStateNet_onPopupEvent_v(this, w, cUIState::kONSCREENPOPUPOPTION0);
            if (miMiscData != 0) {
                miResult = 0;
                miError = 0;
                mbCardError = 0;
                cFEStateNetAccountMem_setStep(this, miStartState);
            } else {
                miResult = cUIState::kONSCREENPOPUPOPTION1;
            }
            break;
        case cUIState::kONSCREENPOPUPOPTION1:
        case cUIState::kONSCREENPOPUPPREV:
            cFEStateNet_onPopupEvent_v(this, w, msg);
            miResult = cUIState::kONSCREENPOPUPOPTION0;
            break;
        case cUIState::kONPOPUPDESTROY:
            cFEStateNet_onPopupEvent_v(this, w, cUIState::kONPOPUPDESTROY);
            result = miResult;
            if (result != 0) {
                mpParentState->onPopupEvent(this, result);
            }
            break;
        default:
            cFEStateNet_onPopupEvent_v(this, w, msg);
            break;
        }
        break;
    case 9:
    case 15:
    case 17:
    case 28:
        switch (msg) {
        case cUIState::kONSCREENPOPUPOPTION0:
            cFEStateNet_onPopupEvent_v(this, w, cUIState::kONSCREENPOPUPOPTION0);
            miResult = cUIState::kONSCREENPOPUPOPTION2;
            break;
        case cUIState::kONSCREENPOPUPOPTION1:
        case cUIState::kONSCREENPOPUPPREV:
            cFEStateNet_onPopupEvent_v(this, w, msg);
            miResult = cUIState::kONSCREENPOPUPOPTION0;
            break;
        case cUIState::kONPOPUPDESTROY:
            cFEStateNet_onPopupEvent_v(this, w, cUIState::kONPOPUPDESTROY);
            result = miResult;
            if (result != 0) {
                mpParentState->onPopupEvent(this, result);
            }
            break;
        default:
            cFEStateNet_onPopupEvent_v(this, w, msg);
            break;
        }
        break;
    case 23:
        switch (msg) {
        case cUIState::kONSCREENPOPUPOPTION0:
            cFEStateNet_onPopupEvent_v(this, w, cUIState::kONSCREENPOPUPOPTION0);
            if (mbAccountMismatch == 0) {
                miResult = cUIState::kONSCREENPOPUPOPTION1;
            } else {
                miResult = 0;
                miError = 0;
                mbCardError = 0;
                mbAccountMismatch = 0;
                miStartState = 0;
                cFEStateNetAccountMem_setStep(this, 0);
            }
            break;
        case cUIState::kONPOPUPDESTROY:
            cFEStateNet_onPopupEvent_v(this, w, cUIState::kONPOPUPDESTROY);
            result = miResult;
            if (result != 0) {
                mpParentState->onPopupEvent(this, result);
            }
            break;
        default:
            cFEStateNet_onPopupEvent_v(this, w, msg);
            break;
        }
        break;
    case 4:
    case 10:
    case 18:
    case 24:
    case 29:
        if (msg == cUIState::kONPOPUPDESTROY) {
            cFEStateNet_onPopupEvent_v(this, w, cUIState::kONPOPUPDESTROY);
            mpParentState->onPopupEvent(this, cUIState::kONSCREENPOPUPOPTION0);
        } else {
            cFEStateNet_onPopupEvent_v(this, w, msg);
        }
        break;
    default:
        cFEStateNet_onPopupEvent_v(this, w, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_handleEvent);
#ifdef SKIP_ASM
class cFEStateNetAccountMem_handleEvent_cObj {
public:
    char pad[0x8];
    virtual int v01(int, int);
    virtual int v02(int, int);
    virtual int v03(int, int);
    virtual int v04(int, int);
    virtual int v05(int, int);
    virtual int v06(int, int);
    virtual int v07(int, int);
    virtual int v08(int, int);
    virtual int v09(int, int);
    virtual int v10(int, int);
    virtual int v11(int, int);
    virtual int v12(int, int);
    virtual int v13(int, int);
    virtual int v14(int, int);
    virtual int v15(int, int);
    virtual int v16(int, int);
    virtual int v17(int, int);
    virtual int v18(int, int);
    virtual int v19(int, int);
    virtual int v20(int, int);
    virtual int v21(int, int);
    virtual int v22(int, int);
    virtual int v23(int, int);
    virtual int handleEvent(int, void*);
};

/**
 * Passes an event on to the account memory-card popup's parent state instead of handling it.
 *
 * Calls handleEvent (vtable slot 24) on mpParentState, the state that pushed the popup (cFEStateLogin,
 * cFEStateNetConfig, cFEStateCreateStep1 ...), with both arguments unchanged, the same body as
 * cScreenPopup_handleEvent; the cFEStateNet handler cFEStateNet_handleEvent never runs for the popup.
 *
 * @param msg  event message (On Tour: msg)
 * @param pParam  event parameter (On Tour: pParam)
 * @return the parent state's handleEvent result
 */
int cFEStateNetAccountMem::handleEvent(int msg, void* pParam)
{
    return ((cFEStateNetAccountMem_handleEvent_cObj*)mpParentState)->handleEvent(msg, pParam);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetAccountMem_getErrorStep);
#ifdef SKIP_ASM
/**
 * Returns the error step for a question step of the account memory-card popup.
 *
 * Used by cFEStateNetAccountMem_onPopupEvent when Yes is chosen but the card is gone or reported an error: 7
 * (overwrite) -> 9, 13 (format) -> 15, 21 (delete) -> 23, 25 (damaged data) and anything else -> 28.
 *
 * @param id  the question step (miState)
 * @return the step to go to
 */
int cFEStateNetAccountMem::getErrorStep(int id)
{
    switch (id) {
    case 25:
        return 28;
    case 13:
        return 15;
    case 21:
        return 23;
    case 7:
        return 9;
    }
    return 28;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_cFEStateCreateStep1);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs step 1 of the online account creation (or editing) screen.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet, no parent), stores cFEStateCreateStep1_vtbl, clears
 * mpStaticContinue and mNeedsLobby, points the saved password, confirmation and mail texts at cBXString_EmptyString (an
 * empty string), stores @p bNewAccount in mbEditAccount and mHashName 0x4D when it is set, else 0x50. Despite the
 * field's name a nonzero flag means a new account: the callers pass 1 from "create account"
 * (cFEStateLogin_onWidgetEvent, cFEStateOnlineAgreement id 0x14, Step2's back) and the screen then uses LobbyMan's
 * mNewAccount form.
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine)
 * @param bNewAccount  nonzero to create a new account, 0 to edit the logged-in one (stored in mbEditAccount)
 */
cFEStateCreateStep1::cFEStateCreateStep1(cUIEngine* pEngine, int bNewAccount) : cFEStateNet(pEngine, 0)
{
    mpStaticContinue = 0;
    if (bNewAccount != 0) {
        mHashName = 77;
    } else {
        mHashName = 80;
    }
    mbEditAccount = bNewAccount;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
void cFEStateNet_onCreateScreen(void* self);
extern char str_210create_step1[];

/**
 * Opens the "210create_step1" screen on the account being edited or created.
 *
 * Points mpAccount at LobbyMan's mNewAccount form (+0x260) when mbEditAccount is set, else at the logged-in
 * mAccount (+0x2B0): a nonzero flag means creating (fe/festatenetcreate.h's note on mpAccount says the reverse).
 * Adds the screen by hash into mpScreen, plays its frame 0 and calls cFEStateNet_onCreateScreen (an empty cFEStateNet hook).
 */
void cFEStateCreateStep1::onCreateScreen()
{
    if (mbEditAccount != 0) {
        mpAccount = (tLobbyAccount*)(&LobbyMan_mLobbyMan->mNewAccount);
    } else {
        mpAccount = (tLobbyAccount*)(&LobbyMan_mLobbyMan->mAccount);
    }
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_210create_step1), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    cFEStateNet_onCreateScreen(this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Runs one frame of account creation step 1: only the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateCreateStep1::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_onGainTransition);
#ifdef SKIP_ASM

extern "C" bool cFEStateCreateStep1_isFormFilled(cFEStateCreateStep1* self);
extern "C" void cFEStateCreateStep1_showAccountName(cFEStateCreateStep1* self);
extern "C" void cFEStateCreateStep1_showPassword(cFEStateCreateStep1* self);
extern "C" void cFEStateCreateStep1_showConfirmPassword(cFEStateCreateStep1* self);
extern "C" void cFEStateCreateStep1_showEmail(cFEStateCreateStep1* self);
extern "C" void cFEStateCreateStep1_selectInformOption(cFEStateCreateStep1* self);
extern "C" void cFEStateCreateStep1_selectShareInfoOption(cFEStateCreateStep1* self);
extern "C" void cFEStateCreateStep1_saveAccountFields(cFEStateCreateStep1* self);

/**
 * Fills account creation step 1's boxes the first time it gains focus and enables Continue when the form is
 * complete.
 *
 * On the first time it fills the name, password, confirmation, e-mail and the two yes/no boxes (cFEStateCreateStep1_showAccountName ..
 * cFEStateCreateStep1_selectInformOption), saves the account's fields (cFEStateCreateStep1_saveAccountFields) and sets mpStaticContinue's slot 8 with
 * !cFEStateCreateStep1_isFormFilled(self) (the "all four strings set" check).
 *
 * @param bFirstTime  nonzero on the first transition (On Tour bFirstTime)
 * @return always 0
 */
bool cFEStateCreateStep1::onGainTransition(int bFirstTime)
{
    if (bFirstTime != 0) {
        this->showAccountName();
        this->showPassword();
        this->showConfirmPassword();
        this->showEmail();
        this->selectShareInfoOption();
        this->selectInformOption();
        this->saveAccountFields();
        cUIText* obj = mpStaticContinue;
        if (obj != 0) {
            sVEntry<void(void*, int)>* vt = (sVEntry<void(void*, int)>*)VPTR_OF(cListNode, obj);
            void* target = vthis(obj, vt[8]);
            vt[8].fn(target, !this->isFormFilled());
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern char str_TextTitle[];
extern char str_EnterAccountName[];
extern char str_kT_CMNSubmit[];
extern char str_kT_TITLEEditAccount[];
extern char str_StaticAccountName[];
extern char str_LBInformYesNo[];
extern char str_LBShareInfoYesNo[];
extern char str_StaticContinue[];

static inline int IsHash1B8AA0(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up account creation step 1's widgets as the screen creates them.
 *
 * When mbEditAccount is 0 (editing, see below) "TextTitle" shows "kT_TITLEEditAccount" and "StaticAccountName" /
 * "EnterAccountName" are locked (slots 25 and 8 with 1), so the name cannot change. "LBInformYesNo" and
 * "LBShareInfoYesNo" become yes/no lists (cFEStateNet_fillYesNoListBox). "StaticContinue" is stored in mpStaticContinue: locked
 * the same way when mbEditAccount is set, else labelled "kT_CMNSubmit". The code thus treats a nonzero
 * mbEditAccount as creating a new account, the opposite of its name.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateCreateStep1::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    if (IsHash1B8AA0(text->mHashName, str_TextTitle)) {
        if (mbEditAccount == 0) {
            cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_TITLEEditAccount));
        }
    } else if (IsHash1B8AA0(text->mHashName, str_StaticAccountName) || IsHash1B8AA0(text->mHashName, str_EnterAccountName)) {
        if (mbEditAccount == 0) {
            text->setUseStaticColour(1);
            text->setStatic(1);
        }
    } else if (IsHash1B8AA0(text->mHashName, str_LBInformYesNo) || IsHash1B8AA0(text->mHashName, str_LBShareInfoYesNo)) {
        this->fillYesNoListBox((cUIListBox*)text, 1);
    } else if (IsHash1B8AA0(text->mHashName, str_StaticContinue)) {
        if (mbEditAccount != 0) {
            text->setUseStaticColour(1);
            text->setStatic(1);
        } else {
            cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_CMNSubmit));
        }
        mpStaticContinue = text;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_openKeyboardWithLabelID(cFEStateNet* self, void* a1, int a2, char* a3, int a4, int a5, int a6);
extern "C" void* cFEStateSelectPersona_cFEStateSelectPersona(cFEStateSelectPersona* self, cUIEngine* a1);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
extern "C" bool cFEStateCreateStep1_isFormFilled(cFEStateCreateStep1* self);
extern "C" void cFEStateCreateStep1_handleKeyboardText(cFEStateCreateStep1* self);
extern "C" int cFEStateCreateStep1_checkForm(cFEStateCreateStep1* self);
extern "C" void cFEStateCreateStep1_restoreAccountFields(cFEStateCreateStep1* self);
extern "C" void cFEStateCreateStep1_submitAccountEdit(cFEStateCreateStep1* self);
extern "C" void* cFEStateCreateStep2_cFEStateCreateStep2(cFEStateCreateStep2* self, cUIEngine* a1);
extern "C" void* cFEStateOnlineAgreement_cFEStateOnlineAgreement(cFEStateOnlineAgreement* self, cUIEngine* a1);
extern "C" void cKeyboardPopup_setIncludeKey(void* self, int i, int v, int mode);
extern "C" int cUIListBox_getCurrentEntryData(void* a);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_LBInformYesNo[];
extern char str_LBShareInfoYesNo[];
extern char str_StaticAccountName[];
extern char str_EnterAccountName[];
extern char str_kT_210AccountName[];
extern char str_StaticPassword[];
extern char str_EnterPassword[];
extern char str_kT_210Password[];
extern char str_StaticConfirmPassword[];
extern char str_EnterConfirmPassword[];
extern char str_kT_210ConfirmPassword[];
extern char str_StaticEmail[];
extern char str_EnterEmail[];
extern char str_kT_210EmailAddress[];
extern char str_StaticContinue[];
extern char str_cFEStateCreateStep2[];
extern char str_cFEStateNetAccountMem[];
extern const char str_cFEStateSelectPersona[];
extern char str_cFEStateOnlineAgreement[];

static inline int NameHash1B8C38(cUIThing* w)
{
    return w->mHashName;
}


/**
 * Handles account creation step 1's widget events: the text-entry keyboards, the yes/no boxes, continue and back.
 *
 * kONCHANGE: "LBInformYesNo" / "LBShareInfoYesNo" store (selected id == 1) in mpAccount->mSpam[0] / [1]. kONNEXT opens
 * the keyboard (cFEStateNet_openKeyboardWithLabelID) on the matching entry box: "StaticAccountName" -> "EnterAccountName" (mName, 16 chars,
 * keyboard +0x58 = 1, keys 0x4B and 0x35 included), "StaticPassword" (mPassword, masked), "StaticConfirmPassword"
 * (mConfirmPassword, masked), "StaticEmail" (mMail, 50 chars); "StaticContinue", once cFEStateCreateStep1_checkForm accepts the form,
 * goes on to a new cFEStateCreateStep2 when mbEditAccount is set, else submits with cFEStateCreateStep1_submitAccountEdit. kONPREV (back)
 * pushes a cFEStateNetAccountMem popup (id 0x832) when mbEditAccount is set, else restores the saved fields
 * (cFEStateCreateStep1_restoreAccountFields) and returns to cFEStateSelectPersona. kONKEYBOARDEND re-reads the boxes (cFEStateCreateStep1_handleKeyboardText) and updates
 * Continue; kONMISC opens cFEStateOnlineAgreement (miMiscData 0x14 or 0x15); kONKEYBOARDCANCEL is ignored; the rest go
 * to the cFEStateNet handler.
 *
 * @param w  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateCreateStep1::onWidgetEvent(cUIThing* w, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONCHANGE:
        if (NameHash1B8C38(w) == GetHashValue32(str_LBInformYesNo) && w != 0) {
            mpAccount->mSpam[0] = cUIListBox_getCurrentEntryData(w) == 1;
        }
        if (NameHash1B8C38(w) == GetHashValue32(str_LBShareInfoYesNo) && w != 0) {
            mpAccount->mSpam[1] = cUIListBox_getCurrentEntryData(w) == 1;
        }
        break;
    case cUIState::kONNEXT:
        if (NameHash1B8C38(w) == GetHashValue32(str_StaticAccountName)) {
            cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EnterAccountName));
            if (uiText != 0) {
                this->openKeyboardWithLabelID(uiText, GetHashValue32(str_kT_210AccountName),
                        mpAccount->mName.Str, 0, 10, 0x10);
                mpKeyboard->mbDisableForFirst = 1;
                cKeyboardPopup_setIncludeKey(mpKeyboard, 75, 1, 2);
                cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
            }
        } else if (NameHash1B8C38(w) == GetHashValue32(str_StaticPassword)) {
            cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EnterPassword));
            if (uiText != 0) {
                this->openKeyboardWithLabelID(uiText, GetHashValue32(str_kT_210Password),
                        mpAccount->mPassword.Str, 1, 11, 0x10);
                cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
            }
        } else if (NameHash1B8C38(w) == GetHashValue32(str_StaticConfirmPassword)) {
            cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EnterConfirmPassword));
            if (uiText != 0) {
                this->openKeyboardWithLabelID(uiText, GetHashValue32(str_kT_210ConfirmPassword),
                        mpAccount->mConfirmPassword.Str, 1, 12, 0x10);
                cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
            }
        } else if (NameHash1B8C38(w) == GetHashValue32(str_StaticEmail)) {
            cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EnterEmail));
            if (uiText != 0) {
                this->openKeyboardWithLabelID(uiText, GetHashValue32(str_kT_210EmailAddress),
                        mpAccount->mMail.Str, 0, 13, 50);
                cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
            }
        } else if (NameHash1B8C38(w) == GetHashValue32(str_StaticContinue)) {
            if (this->checkForm() != 0) {
                if (mbEditAccount != 0) {
                    cFEStateNet_pushState(((char*)this), cFEStateCreateStep2_cFEStateCreateStep2(
                            (cFEStateCreateStep2*)((cFEStateNet*)cMemMan_alloc(1760, str_cFEStateCreateStep2, 0, 0)),
                            mpEngine));
                } else {
                    this->submitAccountEdit();
                }
            }
        }
        break;
    case cUIState::kONPREV:
        if (mbEditAccount != 0) {
            cUIState* newState = (cUIState*)cFEStateNetAccountMem_cFEStateNetAccountMem(
                    (cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0),
                    mpEngine, ((char*)this), 0, 0, 0);
            newState->miMiscData = 2098;
            cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, newState);
        } else {
            this->restoreAccountFields();
            cFEStateNet_pushState(((char*)this),
                    cFEStateSelectPersona_cFEStateSelectPersona((cFEStateSelectPersona*)cMemMan_alloc(1752,
                    str_cFEStateSelectPersona, 0, 0), mpEngine));
        }
        break;
    case cUIState::kONKEYBOARDEND: {
        this->handleKeyboardText();
        cUIText* staticContinue = mpStaticContinue;
        if (((char*)staticContinue) != 0) {
            sVEntry<void(void*, int)>* vt = (sVEntry<void(void*, int)>*)VPTR_OF(cListNode, staticContinue);
            vt[8].fn(vthis(staticContinue, vt[8]), !this->isFormFilled());
        }
        break;
    }
    case cUIState::kONMISC: {
        cUIState* newState = (cUIState*)cFEStateOnlineAgreement_cFEStateOnlineAgreement((cFEStateOnlineAgreement*)cMemMan_alloc(1756, str_cFEStateOnlineAgreement, 0x100, 0), mpEngine);
        if (mbEditAccount != 0) {
            newState->miMiscData = 20;
        } else {
            newState->miMiscData = 21;
        }
        cFEStateNet_pushState(((char*)this), newState);
        break;
    }
    case cUIState::kONKEYBOARDCANCEL:
        break;
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, w, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP211CreateNewAccount[];
extern char str_kT_HELP211UniqueName[];
extern char str_kT_HELP211Password[];
extern char str_kT_HELP211ValidEmail[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnToggleHighlight[];
extern char str_kT_HELPCmnSelectHighlight[];
extern char str_kT_HELPCmnPrevious[];
extern char str_kT_HELPCmnMembershipAgreement[];
extern char str_kT_HELP211Note[];

/**
 * Fills the help popup of account-creation step 1 (cFEStateCreateStep1's vtable entry 25).
 *
 * 5 options; title "kT_HELP211CreateNewAccount", descriptions UniqueName, Password and ValidEmail, options
 * ChangeHighlight (3), ToggleHighlight (4), SelectHighlight (0), Previous (1) and MembershipAgreement (2), and the note
 * "kT_HELP211Note" (muiBottomText).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateCreateStep1::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 5);
    popup->muiScreenName = GetHashValue32(str_kT_HELP211CreateNewAccount);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP211UniqueName));
    cFEStateNetHelpPopup_setDescription(popup, 1, GetHashValue32(str_kT_HELP211Password));
    cFEStateNetHelpPopup_setDescription(popup, 2, GetHashValue32(str_kT_HELP211ValidEmail));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnToggleHighlight), 4);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELPCmnSelectHighlight), 0);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELPCmnPrevious), 1);
    cFEStateNetHelpPopup_setOption(popup, 4, GetHashValue32(str_kT_HELPCmnMembershipAgreement), 2);
    popup->muiBottomText = GetHashValue32(str_kT_HELP211Note);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_onSaveAccountPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void* cFEStateSelectPersona_cFEStateSelectPersona(cFEStateSelectPersona* self, cUIEngine* a1);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cFEStateNetAccountMem[];
extern const char str_cFEStateSelectPersona[];

/**
 * Handles the "save account?" popup (id 2078) on account-creation step 1: Yes saves to the card, No goes to persona
 * select.
 *
 * Yes (kONSCREENPOPUPOPTION0) closes it and pushes a cFEStateNetAccountMem popup (mode 1, mpAccount's mName and
 * mPassword, id 2092) on the screen's state stack. No (OPTION1) or back (kONSCREENPOPUPPREV) pushes a new
 * cFEStateSelectPersona through cFEStateNet_pushState without closing the popup here. Other events go to
 * cFEStateNet_onPopupEvent. Same flow as cFEUseExistingAccount_onSaveAccountPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateCreateStep1::onSaveAccountPopupEvent(cUIState* popup, int kind)
{
    switch ((unsigned int)kind) {
    case cUIState::kONSCREENPOPUPOPTION0: {
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION0);
        cUIState* accountMem = (cUIState*)cFEStateNetAccountMem_cFEStateNetAccountMem(
                (cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine, this,
                1, mpAccount->mName.Str, mpAccount->mPassword.Str);
        accountMem->miMiscData = 2092;
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, accountMem);
        break;
    }
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV:
        cFEStateNet_pushState(this, cFEStateSelectPersona_cFEStateSelectPersona((cFEStateSelectPersona*)cMemMan_alloc(1752,
                str_cFEStateSelectPersona, 0, 0), mpEngine));
        break;
    default:
        cFEStateNet_onPopupEvent(this, popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_onAccountMemPopupEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int GetHashValue32(char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void* cFEStateSelectPersona_cFEStateSelectPersona(cFEStateSelectPersona* mem, cUIEngine* a1);
extern const char str_cFEStateSelectPersona[];
extern char str_kT_POPUP204SaveAccount[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];

/**
 * Handles the account memory-card popup (id 2092) on account-creation step 1: continue to persona select, or ask to
 * save again.
 *
 * Options 0 and 1 and kONSCREENPOPUPPREV clear mbSaveAccount and OPTION2 sets it (each also reaching
 * cFEStateNet_onPopupEvent). On kONPOPUPDESTROY, when mbSaveAccount is set, closes it and shows the
 * "kT_POPUP204SaveAccount" Yes/No popup (id 2078, default 0, no back); otherwise pushes a new cFEStateSelectPersona
 * without passing kONPOPUPDESTROY on. mbSaveAccount is then cleared.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateCreateStep1::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0: case cUIState::kONSCREENPOPUPOPTION1: case cUIState::kONSCREENPOPUPPREV:
        mbSaveAccount = 0;
        cFEStateNet_onPopupEvent(this, popup, event);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        mbSaveAccount = 1;
        cFEStateNet_onPopupEvent(this, popup, event);
        break;
    case cUIState::kONPOPUPDESTROY:
        if (mbSaveAccount != 0) {
            cFEStateNet_onPopupEvent(this, popup, event);
            cScreenPopup* savePopup = (cScreenPopup*)this->createPopup();
            char* sub = (char*)&savePopup->info;
            savePopup->info.meType = 2;
            savePopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP204SaveAccount);
            savePopup->info.mtMessage.eType = 3;
            cPopupInfo_setPopupOptionNames2(sub, 0, GetHashValue32(str_kT_CMNYes));
            cPopupInfo_setPopupOptionNames2(sub, 1, GetHashValue32(str_kT_CMNNo));
            savePopup->info.miMiscData = 2078;
            savePopup->info.miDefaultOption = 0;
            savePopup->info.mbReceivePrev = 0;
            this->showPopup((cScreenPopup*)savePopup);
        } else {
            cFEStateNet_pushState(this, cFEStateSelectPersona_cFEStateSelectPersona((cFEStateSelectPersona*)cMemMan_alloc(1752,
                    str_cFEStateSelectPersona, 0, 0), mpEngine));
        }
        mbSaveAccount = 0;
        break;
    default:
        cFEStateNet_onPopupEvent(this, popup, event);
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_onPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateCreateStep1_onSaveAccountPopupEvent(cFEStateCreateStep1* self, cUIState* a1, int a2);
extern "C" void cFEStateCreateStep1_onAccountMemPopupEvent(cFEStateCreateStep1* self, cUIState* a1, int a2);

/**
 * Hands a popup's event on account creation step 1 to the handler for that popup's message id.
 *
 * The id is the popup's miMiscData (+0x18): 0x81E cFEStateCreateStep1_onSaveAccountPopupEvent, 0x82C (the save-account question) cFEStateCreateStep1_onAccountMemPopupEvent;
 * any other the cFEStateNet handler (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateCreateStep1::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2078:
        this->onSaveAccountPopupEvent(pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_onNetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern char str_kT_POPUP204SaveAccount[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];

/**
 * Handles online events on account-creation step 1 (cFEStateCreateStep1's vtable entry 31).
 *
 * kNetEvent_AccountEdited (account edited) shows the "kT_POPUP204SaveAccount" Yes/No popup (id 2078, default 0, no
 * back); anything else goes to cFEStateNet_onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 * @return -1 for kNetEvent_AccountEdited, else cFEStateNet_onNetEvent's result
 */
int cFEStateCreateStep1::onNetEvent(int msgId, void* data)
{
    if (msgId == kNetEvent_AccountEdited) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 2;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP204SaveAccount);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_CMNYes));
        sub->setPopupOptionNames2(1, GetHashValue32(str_kT_CMNNo));
        popup->info.miDefaultOption = 0;
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = 2078;
        this->showPopup(popup);
        return -1;
    }
    return cFEStateNet::onNetEvent(msgId, data);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_isFormFilled);
#ifdef SKIP_ASM
// The cBXString's length is non-zero.
static inline bool has_9558(char*& s)
{
    return ((cBXString*)&s)->getData()->DataLength != 0;
}

/**
 * Tells whether the account form's name, password, confirmation and e-mail are all filled in.
 *
 * Tests the cBXString lengths of mpAccount's mName, mPassword, mConfirmPassword and mMail in that order.
 *
 * @return true when none is empty
 */
bool cFEStateCreateStep1::isFormFilled()
{
    tLobbyAccount* account = mpAccount;
    bool ok = true;
    ok = ok && has_9558(account->mName.Str);
    ok = ok && has_9558(account->mPassword.Str);
    ok = ok && has_9558(account->mConfirmPassword.Str);
    ok = ok && has_9558(account->mMail.Str);
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_showAccountName);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_EnterAccountName[];
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);

/**
 * Shows the form's account name (mpAccount->mName) in "EnterAccountName".
 */
void cFEStateCreateStep1::showAccountName()
{
    cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EnterAccountName));
    if (text != 0) {
        cUIText_setAsciiString(text, *(const char**)mpAccount);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_showPassword);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_EnterPassword[];
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cFEStateNet_setMaskedText(cFEStateNet* self, const char* str);

/**
 * Shows the form's password masked with '*' (cFEStateNet_setMaskedText into mszMaskedText) in "EnterPassword".
 */
void cFEStateCreateStep1::showPassword()
{
    cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EnterPassword));
    if (text != 0) {
        this->setMaskedText(mpAccount->mPassword.Str);
        cUIText_setAsciiString(text, (char*)&mszMaskedText);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_showConfirmPassword);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_EnterConfirmPassword[];
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cFEStateNet_setMaskedText(cFEStateNet* self, const char* str);

/**
 * Shows the form's password confirmation (mpAccount->mConfirmPassword) masked with '*' in "EnterConfirmPassword".
 */
void cFEStateCreateStep1::showConfirmPassword()
{
    cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EnterConfirmPassword));
    if (text != 0) {
        this->setMaskedText(mpAccount->mConfirmPassword.Str);
        cUIText_setAsciiString(text, (char*)&mszMaskedText);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_showEmail);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_EnterEmail[];
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cFEStateCreateStep1_setFittedText(cFEStateCreateStep1* self, cUIText* text, char* str);

/**
 * Shows the form's e-mail address in "EnterEmail", shortened to fit (cFEStateCreateStep1_setFittedText), when it is not empty.
 */
void cFEStateCreateStep1::showEmail()
{
    cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EnterEmail));
    if (text != 0) {
        char* email = mpAccount->mMail.Str;
        if (mpAccount->mMail.getData()->DataLength != 0) {
            setFittedText(text, email);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_selectInformOption);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(char* str);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_LBInformYesNo[];

/**
 * Selects the "LBInformYesNo" entry matching mpAccount->mSpam[0] (data 1 when set, 0 when not).
 */
void cFEStateCreateStep1::selectInformOption()
{
    cUIText* box = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_LBInformYesNo));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mSpam[0] != 0, &out);
        cUIListBox_setCurrentEntryByIndex(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_selectShareInfoOption);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(char* str);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_LBShareInfoYesNo[];

/**
 * Selects the "LBShareInfoYesNo" entry matching mpAccount->mSpam[1] (data 1 when set, 0 when not).
 */
void cFEStateCreateStep1::selectShareInfoOption()
{
    cUIText* box = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_LBShareInfoYesNo));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mSpam[1] != 0, &out);
        cUIListBox_setCurrentEntryByIndex(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_handleKeyboardText);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void* cBXString_operatorE1(void* self, const char* str);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" void cFEStateNet_setMaskedText(cFEStateNet* self, const char* str);
extern "C" void cFEStateCreateStep1_setFittedText(cFEStateCreateStep1* self, cUIText* text, char* str);

/**
 * Takes the text typed in an account-creation keyboard into the account form.
 *
 * By keyboard id: 10 the name (mName, shown in mpKeyboardText), 11 the password (mPassword) and 12 the confirmation
 * (mConfirmPassword), both shown masked (cFEStateNet_setMaskedText), and 13 the e-mail (mMail), shown shortened (cFEStateCreateStep1_setFittedText)
 * when not empty and without a mpKeyboardText null check. The stores construct over the old cBXString
 * (cBXString_operatorE1).
 */
void cFEStateCreateStep1::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    switch ((unsigned int)keyboard->miMiscData) {
    case 11:
        if (mpKeyboardText != 0) {
            this->setMaskedText(keyboard->mszEditString);
            cUIText_setAsciiString(mpKeyboardText, (char*)&mszMaskedText);
        }
        cBXString_operatorE1(&mpAccount->mPassword, mpKeyboard->mszEditString);
        break;
    case 12:
        if (mpKeyboardText != 0) {
            this->setMaskedText(keyboard->mszEditString);
            cUIText_setAsciiString(mpKeyboardText, (char*)&mszMaskedText);
        }
        cBXString_operatorE1(&mpAccount->mConfirmPassword, mpKeyboard->mszEditString);
        break;
    case 10:
        if (mpKeyboardText != 0) {
            cUIText_setAsciiString(mpKeyboardText, keyboard->mszEditString);
        }
        cBXString_operatorE1((char*)mpAccount, mpKeyboard->mszEditString);
        break;
    case 13: {
        cBXString_operatorE1(&mpAccount->mMail, keyboard->mszEditString);
        char* email = mpAccount->mMail.Str;
        if (mpAccount->mMail.getData()->DataLength != 0) {
            setFittedText(mpKeyboardText, email);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_setFittedText);
#ifdef SKIP_ASM
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strlen(const char* s);
extern "C" float cFont_textExtent(void* self, const char* str, void* out, int n, float sx, float sy);
extern "C" char* cUIText_getFont(void* text);
extern "C" char* strcat(char*, const char*);
extern char str_dot_dot_dot[];



static inline void Measure1B9950(cUIText* text, const char* s, tRect* out)
{
    cFont* f = (cFont*)cUIText_getFont(text);
    cFont_textExtent(f, s, out, 0, f->Scale.x, f->Scale.y);
}

/**
 * Sets a text widget to a string, cut down and ended with "..." when it is wider than the widget.
 *
 * Scales the widget's font by the text's scale (+0x50) and drops characters from the end until the width fits the
 * widget's width (vtable entry 20, getSize) minus the width of "...". Copies the string into an 80-byte buffer with
 * strcpy (no length check).
 *
 * @param text  the text widget
 * @param str  the ASCII string
 */
void cFEStateCreateStep1::setFittedText(cUIText* text, char* str)
{
    int cut = 0;
    t3Vector scale = *(&text->mScale);
    tRect box;
    ((cUIThing*)text)->getSize((t3Vector*)&box);
    cFont* font = (cFont*)cUIText_getFont(text);
    float sx = scale.x;
    float sy = scale.y;
    font->Scale.x = font->BaseScale.x * sx;
    font->Scale.y = font->BaseScale.y * sy;
    int i = strlen(str) - 1;
    char buf[80];
    strcpy(buf, str);
    const char* ell = str_dot_dot_dot;
    tRect sz;
    tRect dots;
    Measure1B9950(text, ell, &dots);
    Measure1B9950(text, buf, &sz);
    while (box.X - dots.W < sz.W) {
        cut = 1;
        buf[i--] = 0;
        Measure1B9950(text, buf, &sz);
    }
    if (cut) {
        strcat(buf, ell);
        cUIText_setAsciiString(text, buf);
    } else {
        cUIText_setAsciiString(text, str);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_checkEmail);
#ifdef SKIP_ASM

int GetHashValue32(char* str);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" bool cFEStateCreateStep1_isEmailAddress(cFEStateCreateStep1* self, const char* str);
extern "C" int strlen(const char* s);
extern char str_kT_POPUP210EmailMissing[];
extern char str_kT_POPUP210EmailLength[];
extern char str_kT_POPUP210EmailInvalid[];
extern char str_kT_BTNOK[];

/**
 * Checks the account form's e-mail address and shows an OK popup (id 2061) for each problem found.
 *
 * Empty: "kT_POPUP210EmailMissing"; shorter than 7: "kT_POPUP210EmailLength" (also for an empty address, so that case
 * opens two popups; likely missing else); otherwise an address cFEStateCreateStep1_isEmailAddress rejects gets "kT_POPUP210EmailInvalid". A
 * local cPopupInfo is constructed and destroyed without being used.
 *
 * @return 1 when the address passes, else 0
 */
int cFEStateCreateStep1::checkEmail()
{
    int ok = 1;
    cPopupInfo popupInfo;
    int len = strlen(mpAccount->mMail.Str);
    if (len == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210EmailMissing);
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    }
    if (len < 7) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210EmailLength);
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    } else if (!isEmailAddress(mpAccount->mMail.Str)) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210EmailInvalid);
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_isEmailAddress);
#ifdef SKIP_ASM
extern "C" int strlen(const char* s);

/**
 * Returns whether a string looks like an e-mail address: 1 when it contains at least one '@' and at least one '.'.
 *
 * Positions are not checked (a '.' before the '@' passes). Only caller: the e-mail check cFEStateCreateStep1_checkEmail, on
 * mpAccount->mMail.
 *
 * @param str  the NUL-terminated text to scan
 * @return true when both characters occur, else false
 */
bool cFEStateCreateStep1::isEmailAddress(const char* str)
{
    bool hasAt = false;
    bool hasDot = false;
    int len = strlen(str);
    int i;
    for (i = 0; i < len; i++) {
        if (str[i] == '@') {
            hasAt = true;
        } else if (str[i] == '.') {
            hasDot = true;
        }
    }
    return hasAt && hasDot;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_checkAccountName);
#ifdef SKIP_ASM

int GetHashValue32(char* str);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" bool cFEStateCreateStep1_isCharInRange(cFEStateCreateStep1* self, signed char val, signed char lo, signed char hi);
extern "C" int strlen(const char* s);
extern char str_kT_POPUP210AccountNameMissing[];
extern char str_kT_POPUP210AccountNameLength[];
extern char str_kT_POPUP210AccountNameInvalid[];
extern char str_kT_BTNOK[];

/**
 * Validates the account name of the create/edit account form, showing an error popup when it is not acceptable.
 *
 * Checks mpAccount->mName: empty shows "kT_POPUP210AccountNameMissing"; shorter than 4 or longer than 16 characters
 * shows "kT_POPUP210AccountNameLength"; a first character strictly between '0' and '9' (so '0' and '9' themselves pass:
 * likely bug, the test was probably meant to be inclusive), or any character that is not a space and not in 0-9, a-z or
 * A-Z (cFEStateCreateStep1_isCharInRange), shows "kT_POPUP210AccountNameInvalid". Each popup comes from cFEStateNet_createPopup (one option
 * "kT_BTNOK", message by hash id, miMiscData 0x80D) and is shown with cFEStateNet_showPopup. A local cPopupInfo is built and
 * destroyed around the checks but never used.
 *
 * @return 1 when the name is valid, 0 after showing an error popup
 */
int cFEStateCreateStep1::checkAccountName()
{
    int ok = 1;
    cPopupInfo popupInfo;
    int len = strlen(*(const char**)mpAccount);
    if (len == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210AccountNameMissing);
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    } else if (len < 4 || len > 16) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210AccountNameLength);
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    } else {
        signed char firstChar = (*(signed char**)mpAccount)[0];
        if (firstChar > '0') {
            if (firstChar < '9') {
                cScreenPopup* popup = (cScreenPopup*)this->createPopup();
                popup->info.meType = 1;
                cPopupInfo* sub = &popup->info;
                popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210AccountNameInvalid);
                ok = 0;
                popup->info.mtMessage.eType = 3;
                sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
                popup->info.miMiscData = 2061;
                this->showPopup(popup);
                goto done;
            }
        }
        int i;
        for (i = 0; i < len; i++) {
            signed char chr = (*(signed char**)mpAccount)[i];
            if (chr != ' ' && !isCharInRange(chr, '0', '9') && !isCharInRange(chr, 'a', 'z')
                && !isCharInRange(chr, 'A', 'Z')) {
                ok = 0;
                cScreenPopup* popup = (cScreenPopup*)this->createPopup();
                popup->info.meType = 1;
                cPopupInfo* sub = &popup->info;
                popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210AccountNameInvalid);
                popup->info.mtMessage.eType = 3;
                sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
                popup->info.miMiscData = 2061;
                this->showPopup(popup);
                break;
            }
        }
    }
done:
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_isCharInRange);
#ifdef SKIP_ASM
/**
 * Returns whether a character lies in an inclusive range.
 *
 * @param val  the character to test
 * @param lo  the lowest accepted character
 * @param hi  the highest accepted character
 * @return true when lo <= val <= hi, else false
 */
bool cFEStateCreateStep1::isCharInRange(signed char val, signed char lo, signed char hi)
{
    if (val <= hi && val >= lo) {
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_checkPassword);
#ifdef SKIP_ASM

int GetHashValue32(char* str);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int strlen(const char* s);
extern char str_kT_POPUP210PasswordMissing[];
extern char str_kT_POPUP210PasswordLength[];
extern char str_kT_POPUP210PasswordMatch[];
extern char str_kT_BTNOK[];

/**
 * Validates the password and its confirmation in the create/edit account form, showing an error popup when they fail.
 *
 * Checks mpAccount->mPassword: empty shows "kT_POPUP210PasswordMissing"; a length outside 4..16 (one unsigned compare,
 * len - 4 > 12) shows "kT_POPUP210PasswordLength"; a password different from mpAccount->mConfirmPassword (the
 * confirmation box; strcmp compares the strings) shows "kT_POPUP210PasswordMatch". The popups are built like
 * cFEStateCreateStep1_checkAccountName's (one "kT_BTNOK" option, miMiscData 0x80D, shown with cFEStateNet_showPopup); the local cPopupInfo is unused.
 *
 * @return 1 when the password is accepted, 0 after showing an error popup
 */
int cFEStateCreateStep1::checkPassword()
{
    int ok = 1;
    cPopupInfo popupInfo;
    unsigned int len = strlen(mpAccount->mPassword.Str);
    if (len == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210PasswordMissing);
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    } else if (len - 4 > 12) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210PasswordLength);
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    } else if (strcmp(mpAccount->mPassword.Str, mpAccount->mConfirmPassword.Str)) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210PasswordMatch);
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_checkForm);
#ifdef SKIP_ASM
/**
 * Runs the three checks of the account form in order and stops at the first failure.
 *
 * Name (cFEStateCreateStep1_checkAccountName), then password (cFEStateCreateStep1_checkPassword), then e-mail (cFEStateCreateStep1_checkEmail); each shows its own error popup.
 * cFEStateCreateStep1_onWidgetEvent continues to the next step only when this passes.
 *
 * @return 1 when every check passed, else 0
 */
int cFEStateCreateStep1::checkForm()
{
    bool ok = true;
    ok = ok && checkAccountName();
    ok = ok && checkPassword();
    ok = ok && checkEmail();
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_saveAccountFields);
#ifdef SKIP_ASM
extern "C" void* cBXString_operatorE(void* self, void* other);
extern "C" void cBXString_Reset(void* self);

/**
 * Saves the account's editable fields so the edit can be undone, and clears the account's change flags.
 *
 * When mbEditAccount is 0 it copies mpAccount->mPassword, mConfirmPassword and mMail into mszSavedPassword,
 * mszSavedConfirm and mszSavedMail (cBXString_operatorE) and mSpam[0..1] into miSavedSpam; otherwise it empties the
 * three saved strings (cBXString_Reset). Either way mChangeMail, mChangePassword and mChangeSpam are set to 0. Called
 * from cFEStateCreateStep1_onGainTransition. Note the header describes the saving as happening when editing; the code
 * saves when mbEditAccount is 0.
 */
void cFEStateCreateStep1::saveAccountFields()
{
    if (mbEditAccount == 0) {
        cBXString_operatorE(&mszSavedPassword, &mpAccount->mPassword);
        cBXString_operatorE(&mszSavedConfirm, &mpAccount->mConfirmPassword);
        cBXString_operatorE(&mszSavedMail, &mpAccount->mMail);
        tLobbyAccount* account = mpAccount;
        miSavedSpam[0] = account->mSpam[0];
        miSavedSpam[1] = account->mSpam[1];
    } else {
        cBXString_Reset(&mszSavedPassword);
        cBXString_Reset(&mszSavedConfirm);
        cBXString_Reset(&mszSavedMail);
    }
    mpAccount->mChangeMail = 0;
    mpAccount->mChangePassword = 0;
    mpAccount->mChangeSpam = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_restoreAccountFields);
#ifdef SKIP_ASM
extern "C" void* cBXString_operatorE(void* self, void* other);

/**
 * Restores the account fields saved by cFEStateCreateStep1_saveAccountFields, undoing the user's edits.
 *
 * Copies mszSavedPassword, mszSavedConfirm and mszSavedMail back into mpAccount->mPassword, mConfirmPassword and mMail
 * (cBXString_operatorE) and miSavedSpam into mpAccount->mSpam[0..1]. Called when cFEStateCreateStep1_onWidgetEvent
 * leaves the screen with "back".
 */
void cFEStateCreateStep1::restoreAccountFields()
{
    cBXString_operatorE(&mpAccount->mPassword, &mszSavedPassword);
    cBXString_operatorE(&mpAccount->mConfirmPassword, &mszSavedConfirm);
    cBXString_operatorE(&mpAccount->mMail, &mszSavedMail);
    mpAccount->mSpam[0] = miSavedSpam[0];
    mpAccount->mSpam[1] = miSavedSpam[1];
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_submitAccountEdit);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateSelectPersona_cFEStateSelectPersona(cFEStateSelectPersona* self, cUIEngine* a1);
extern "C" void cFEStateCreateStep1_markChangedFields(cFEStateCreateStep1* self);
extern "C" void LobbyMan_editAccount(void* self, void* a1);
extern const char str_cFEStateSelectPersona[];
extern char str_kT_POPUP210EditingAccount[];

/**
 * Submits an edited account: marks what changed, then either goes straight back to persona selection or sends the edit.
 *
 * Calls cFEStateCreateStep1_markChangedFields to set the change flags. When none of mChangeMail, mChangePassword and mChangeSpam is set it
 * switches to a new cFEStateSelectPersona (cMemMan_alloc(0x6D8) + its constructor, handed to cFEStateNet_pushState). Otherwise
 * it shows a buttonless popup "kT_POPUP210EditingAccount" (miMiscData 0x81D, mbReceivePrev 0) and sends the account to
 * the lobby server with LobbyMan_editAccount (the "edit" request).
 */
void cFEStateCreateStep1::submitAccountEdit()
{
    markChangedFields();
    tLobbyAccount* account = mpAccount;
    if (account->mChangeMail == 0 && account->mChangePassword == 0 && account->mChangeSpam == 0) {
        cFEStateNet_pushState(this, cFEStateSelectPersona_cFEStateSelectPersona((cFEStateSelectPersona*)cMemMan_alloc(1752,
                str_cFEStateSelectPersona, 0, 0), mpEngine));
    } else {
        cScreenPopup* pp = (cScreenPopup*)this->createPopup();
        pp->info.meType = 0;
        pp->info.mtMessage.ui = GetHashValue32(str_kT_POPUP210EditingAccount);
        pp->info.mtMessage.eType = 3;
        pp->info.miMiscData = 2077;
        pp->info.mbReceivePrev = 0;
        this->showPopup((cScreenPopup*)pp);
        LobbyMan_editAccount(LobbyMan_mLobbyMan, mpAccount);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep1_markChangedFields);
#ifdef SKIP_ASM
extern "C" int strcmp(const char* a, const char* b);

/**
 * Sets the account's change flags for every field that differs from the copy saved by cFEStateCreateStep1_saveAccountFields.
 *
 * mChangePassword when mpAccount->mPassword differs from mszSavedPassword, mChangeMail when mMail differs from
 * mszSavedMail (both compared with strcmp), mChangeSpam when either mSpam entry differs from miSavedSpam. Flags
 * are only ever set here, never cleared.
 */
void cFEStateCreateStep1::markChangedFields()
{
    if (strcmp(mpAccount->mPassword.Str, mszSavedPassword.Str) != 0) {
        mpAccount->mChangePassword = 1;
    }
    if (strcmp(mpAccount->mMail.Str, mszSavedMail.Str) != 0) {
        mpAccount->mChangeMail = 1;
    }
    tLobbyAccount* account = mpAccount;
    if (account->mSpam[0] != miSavedSpam[0] || account->mSpam[1] != miSavedSpam[1]) {
        account->mChangeSpam = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_cFEStateCreateStep2);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs step 2 of online account creation ("211create_step2": birth date, gender, legal box).
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet, no parent), stores mHashName 0x4E and cFEStateCreateStep2_vtbl
 * and clears mNeedsLobby.
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine)
 */
cFEStateCreateStep2::cFEStateCreateStep2(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 78;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
void cFEStateNet_onCreateScreen(void* self);
extern "C" void cFEStateCreateStep2_selectBornMonth(cFEStateCreateStep2* self);
extern "C" void cFEStateCreateStep2_selectBornDay(cFEStateCreateStep2* self);
extern "C" void cFEStateCreateStep2_selectBornYear(cFEStateCreateStep2* self);
extern "C" void cFEStateCreateStep2_selectGender(cFEStateCreateStep2* self);
extern "C" void cFEStateCreateStep2_selectLegalAccepted(cFEStateCreateStep2* self);
extern char str_211create_step2[];


/**
 * Opens the "211create_step2" screen on LobbyMan's new-account form and fills its boxes.
 *
 * Clears mbScreenReady, points mpAccount at LobbyMan's mNewAccount (+0x260), adds and plays the screen, clears the
 * form's mLegalAccepted and unk_6DC, fills the boxes (cFEStateCreateStep2_selectBornMonth .. cFEStateCreateStep2_selectLegalAccepted), runs the empty hook
 * cFEStateNet_onCreateScreen and sets mbScreenReady.
 */
void cFEStateCreateStep2::onCreateScreen()
{
    mbScreenReady = 0;
    mpAccount = (tLobbyAccount*)(&LobbyMan_mLobbyMan->mNewAccount);
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, (this), GetHashValue32(str_211create_step2), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    mpAccount->mLegalAccepted = 0;
    unk_6DC = 0;
    this->selectBornMonth();
    this->selectBornDay();
    this->selectBornYear();
    this->selectGender();
    this->selectLegalAccepted();
    cFEStateNet_onCreateScreen((this));
    mbScreenReady = 1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Runs one frame of account creation step 2: only the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateCreateStep2::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void cFEStateCreateStep2_fillGenderListBox(cFEStateCreateStep2* self, cUIListBox* box, int flag);
extern "C" void cFEStateCreateStep2_fillMonthListBox(cFEStateCreateStep2* self, cUIListBox* box, int a2);
extern "C" void cFEStateCreateStep2_fillYearListBox(cFEStateCreateStep2* self, cUIListBox* box, int value);
extern "C" void cFEStateCreateStep2_fillDayListBox(cFEStateCreateStep2* self, cUIText* box, int a2, int a3, int a4);
extern char str_LBLegalYesNo[];
extern char str_LBMonth[];
extern char str_LBDay[];
extern char str_LBYear[];
extern char str_LBGender[];

static inline int IsHash1BA500(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Fills account creation step 2's list boxes as the screen creates them.
 *
 * "LBLegalYesNo" becomes a yes/no list (cFEStateNet_fillYesNoListBox, default 0), "LBMonth" the months (cFEStateCreateStep2_fillMonthListBox), "LBDay"
 * the days of month 1 of 1985 (cFEStateCreateStep2_fillDayListBox), "LBYear" the years from 1985 (cFEStateCreateStep2_fillYearListBox) and "LBGender" the
 * genders (cFEStateCreateStep2_fillGenderListBox).
 *
 * @param box  the widget being created (On Tour pWidget)
 */
void cFEStateCreateStep2::onWidgetCreate(cUIThing* box)
{
    if (IsHash1BA500(box->mHashName, str_LBLegalYesNo)) {
        this->fillYesNoListBox((cUIListBox*)box, 0);
    } else if (IsHash1BA500(box->mHashName, str_LBMonth)) {
        this->fillMonthListBox((cUIListBox*)box, 1);
    } else if (IsHash1BA500(box->mHashName, str_LBDay)) {
        this->fillDayListBox((cUIText*)box, 1, 1985, 1);
    } else if (IsHash1BA500(box->mHashName, str_LBYear)) {
        this->fillYearListBox((cUIListBox*)box, 1985);
    } else if (IsHash1BA500(box->mHashName, str_LBGender)) {
        this->fillGenderListBox((cUIListBox*)box, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void cBXString_Reset(void* self);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cUIListBox_setEntryByAsciiString(void* box, int index, const char* str, int a3);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void* cFEStateCreateStep1_cFEStateCreateStep1(cFEStateCreateStep1* self, cUIEngine* a1, int a2);
extern "C" void cFEStateCreateStep2_submitAccount(cFEStateCreateStep2* self, int a1);
extern "C" void cFEStateCreateStep2_fillDayListBox(cFEStateCreateStep2* self, cUIText* box, int a2, int a3, int a4);
bool cFEStateCreateStep2_canSubmit(void* self);
extern "C" void* cFEStateOnlineAgreement_cFEStateOnlineAgreement(cFEStateOnlineAgreement* self, cUIEngine* a1);
extern "C" int cUIListBox_getCurrentEntryData(void* a);
extern char str_LBMonth[];
extern char str_LBDay[];
extern char str_LBYear[];
extern char str_pct_d_b[];
extern char str_LBLegalYesNo[];
extern char str_LBGender[];
extern char str_StaticSubmit[];
extern char str_cFEStateCreateStep1[];
extern char str_cFEStateOnlineAgreement[];

static inline int IsHash_001BA618(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Handles account creation step 2's widget events: the birth-date, gender and legal boxes, submit and back.
 *
 * kONCHANGE (only once mbScreenReady is set) copies the box's selected id into the form: "LBMonth" mBornMonth, "LBYear"
 * mBornYear (row + 1900, shown with "%d" in row 0; also resets mParentMail), both refilling "LBDay" for the month and
 * year (cFEStateCreateStep2_fillDayListBox); "LBDay" mBornDay, "LBGender" mGender and "LBLegalYesNo" mLegalAccepted (id == 1). kONNEXT on
 * "StaticSubmit" submits (cFEStateCreateStep2_submitAccount(self, 1)) once cFEStateCreateStep2_canSubmit accepts the form. kONPREV returns to a new
 * cFEStateCreateStep1 (flag 1); kONMISC opens cFEStateOnlineAgreement with miMiscData 0x16; the rest go to the
 * cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateCreateStep2::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* obj = pWidget;
    switch (msg) {
    case cUIState::kONCHANGE:
        if (mbScreenReady != 0) {
            if (IsHash_001BA618(obj->mHashName, str_LBMonth)) {
                mpAccount->mBornMonth = cUIListBox_getCurrentEntryData(obj);
                cUIText* box = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_LBDay));
                if (box != 0) {
                    tLobbyAccount* account = mpAccount;
                    this->fillDayListBox(box, account->mBornMonth, account->mBornYear, account->mBornDay);
                }
            }
            if (IsHash_001BA618(obj->mHashName, str_LBYear)) {
                char buf[16];
                mpAccount->mBornYear = ((cUIListBox*)obj)->mCurrentEntry + 1900;
                sprintf(buf, str_pct_d_b, mpAccount->mBornYear);
                cUIListBox_setEntryByAsciiString(obj, 0, buf, 0);
                cBXString_Reset(&mpAccount->mParentMail);
                cUIText* box = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_LBDay));
                if (box != 0) {
                    tLobbyAccount* account = mpAccount;
                    this->fillDayListBox(box, account->mBornMonth, account->mBornYear, account->mBornDay);
                }
            }
            if (IsHash_001BA618(obj->mHashName, str_LBDay)) {
                mpAccount->mBornDay = cUIListBox_getCurrentEntryData(obj);
            }
            if (IsHash_001BA618(obj->mHashName, str_LBGender)) {
                mpAccount->mGender = cUIListBox_getCurrentEntryData(obj);
            }
            if (IsHash_001BA618(obj->mHashName, str_LBLegalYesNo)) {
                mpAccount->mLegalAccepted = cUIListBox_getCurrentEntryData(obj) == 1;
            }
        }
        break;
    case cUIState::kONNEXT:
        if (IsHash_001BA618(obj->mHashName, str_StaticSubmit)) {
            if (this->canSubmit()) {
                this->submitAccount(1);
            }
        }
        break;
    case cUIState::kONPREV:
        cFEStateNet_pushState(this, cFEStateCreateStep1_cFEStateCreateStep1((cFEStateCreateStep1*)cMemMan_alloc(1780,
                str_cFEStateCreateStep1, 0, 0), mpEngine, 1));
        break;
    case cUIState::kONMISC: {
        cUIState* agreement = (cUIState*)cFEStateOnlineAgreement_cFEStateOnlineAgreement(
                (cFEStateOnlineAgreement*)cMemMan_alloc(1756, str_cFEStateOnlineAgreement, 0x100, 0),
                mpEngine);
        agreement->miMiscData = 22;
        cFEStateNet_pushState(this, agreement);
        break;
    }
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP211CreateNewAccount[];
extern char str_kT_HELP211UniqueName[];
extern char str_kT_HELP211Password[];
extern char str_kT_HELP211ValidEmail[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnToggleHighlight[];
extern char str_kT_HELPCmnSelectHighlight[];
extern char str_kT_HELPCmnPrevious[];
extern char str_kT_HELPCmnMembershipAgreement[];
extern char str_kT_HELP211Note[];

/**
 * Fills the help popup for the account-creation screen (vtable slot 25 of cFEStateCreateStep2_vtbl).
 *
 * Sets 5 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP211CreateNewAccount" (muiScreenName), three description lines
 * ("kT_HELP211UniqueName", "kT_HELP211Password", "kT_HELP211ValidEmail", cFEStateNetHelpPopup_setDescription__FPvii), the options "Change", "Toggle"
 * and "Select highlight", "Previous" and "Membership agreement" with icons 3, 4, 0, 1, 2 (cFEStateNetHelpPopup_setOption__FPviii), and the note
 * "kT_HELP211Note" (muiBottomText). All texts are localisation hash ids (GetHashValue32).
 *
 * @param popup  the help popup to fill
 */
void cFEStateCreateStep2::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 5);
    popup->muiScreenName = GetHashValue32(str_kT_HELP211CreateNewAccount);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP211UniqueName));
    cFEStateNetHelpPopup_setDescription(popup, 1, GetHashValue32(str_kT_HELP211Password));
    cFEStateNetHelpPopup_setDescription(popup, 2, GetHashValue32(str_kT_HELP211ValidEmail));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnToggleHighlight), 4);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELPCmnSelectHighlight), 0);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELPCmnPrevious), 1);
    cFEStateNetHelpPopup_setOption(popup, 4, GetHashValue32(str_kT_HELPCmnMembershipAgreement), 2);
    popup->muiBottomText = GetHashValue32(str_kT_HELP211Note);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_submitAccount);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void LobbyMan_connect(void* self, int a1);
extern "C" void LobbyMan_createAccount(void* self, void* a1);
extern char str_kT_POPUP211Submitting[];

/**
 * Shows the "submitting" popup and starts sending the new account to the lobby server.
 *
 * The buttonless popup says "kT_POPUP211Submitting" (miMiscData 0x820, mbReceivePrev 0). With @p connectFirst set it connects to
 * the lobby first (LobbyMan_connect(LobbyMan_mLobbyMan, 0)); otherwise it sends the account form at LobbyMan + 0x260
 * directly (LobbyMan_createAccount, the create-account request). cFEStateCreateStep2_onWidgetEvent passes 1, cFEStateCreateStep2_onParentEmailPopupEvent 0.
 *
 * @param connectFirst  nonzero to connect first; 0 to send the account now
 */
void cFEStateCreateStep2::submitAccount(int connectFirst)
{
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    popup->info.meType = 0;
    popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP211Submitting);
    popup->info.mtMessage.eType = 3;
    popup->info.mbReceivePrev = 0;
    popup->info.miMiscData = 2080;
    this->showPopup(popup);
    if (connectFirst != 0) {
        LobbyMan_connect(LobbyMan_mLobbyMan, 0);
    } else {
        LobbyMan_createAccount(LobbyMan_mLobbyMan, &LobbyMan_mLobbyMan->mNewAccount);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_onPopupEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cFEStateCreateStep2_onSaveAccountPopupEvent(cFEStateCreateStep2* self, cUIState* a1, unsigned int a2);
extern "C" void cFEStateCreateStep2_onParentEmailPopupEvent(cFEStateCreateStep2* self, cScreenPopup* a1, int a2);
extern "C" void cFEStateCreateStep2_onInvalidParentEmailPopupEvent(cFEStateCreateStep2* self, cUIState* a1, int a2);
extern "C" void cFEStateCreateStep2_onVerifyPopupEvent(cFEStateCreateStep2* self, cUIState* a1, int a2);
extern "C" void cFEStateCreateStep2_onAccountMemPopupEvent(cFEStateCreateStep2* self, cUIState* a1, int a2);
/**
 * Hands a popup's event on account creation step 2 to the handler for that popup's message id.
 *
 * The id is the popup's miMiscData (+0x18): 0x81F cFEStateCreateStep2_onSaveAccountPopupEvent, 0x821 cFEStateCreateStep2_onParentEmailPopupEvent, 0x822 cFEStateCreateStep2_onInvalidParentEmailPopupEvent, 0x80E
 * cFEStateCreateStep2_onVerifyPopupEvent, 0x82C (save account) cFEStateCreateStep2_onAccountMemPopupEvent; any other the cFEStateNet handler (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateCreateStep2::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2079:
        this->onSaveAccountPopupEvent(pPopup, Event);
        break;
    case 2081:
        this->onParentEmailPopupEvent((cScreenPopup*)pPopup, Event);
        break;
    case 2082:
        this->onInvalidParentEmailPopupEvent(pPopup, Event);
        break;
    case 2062:
        this->onVerifyPopupEvent(pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_onNetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void* cFEStateSelectPersona_cFEStateSelectPersona(cFEStateSelectPersona* self, cUIEngine* a1);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void LobbyMan_createAccount(void* self, void* a1);
extern "C" void LobbyMan_resetNewAccount(void* self);
extern "C" void cFEStateCreateStep2_handleAccountError(cFEStateCreateStep2* self, online_ErrorEvent* msg);
extern const char str_cFEStateSelectPersona[];
extern char str_kT_POPUP211Congratulations2[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];

/**
 * Handles the lobby events cFEStateCreateStep2 cares about (its vtable slot 31), passing the rest to cFEStateNet's.
 *
 * kNetEvent_LobbyConnect (lobby connected) sends the new-account form at LobbyMan + 0x260 (LobbyMan_createAccount, the
 * create-account request); kNetEvent_AccountCreated (account created) shows the yes/no popup
 * "kT_POPUP211Congratulations2" (miMiscData 0x81F, mbReceivePrev 0); kNetEvent_Authentication (logged in) resets the
 * new-account form (LobbyMan_resetNewAccount) and switches to a new cFEStateSelectPersona (cMemMan_alloc 0x6D8, handed to
 * cFEStateNet_pushState); kNetEvent_Error (a lobby error reply) goes to cFEStateCreateStep2_handleAccountError with @p data. Any other id goes to
 * cFEStateNet_onNetEvent and its result is returned.
 *
 * @param id  the net event id
 * @param data  the event's message (for kNetEvent_Error: the error reply, its status code at +8)
 * @return -1 for the handled ids, else cFEStateNet_onNetEvent's result
 */
int cFEStateCreateStep2::onNetEvent(int id, void* data)
{
    switch (id) {
    case kNetEvent_LobbyConnect:
        LobbyMan_createAccount(LobbyMan_mLobbyMan, &LobbyMan_mLobbyMan->mNewAccount);
        break;
    case kNetEvent_AccountCreated: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 2;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP211Congratulations2);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_CMNYes));
        sub->setPopupOptionNames2(1, GetHashValue32(str_kT_CMNNo));
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = 2079;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_Authentication:
        LobbyMan_resetNewAccount(LobbyMan_mLobbyMan);
        cFEStateNet_pushState(((cFEStateNet*)this),
                cFEStateSelectPersona_cFEStateSelectPersona((cFEStateSelectPersona*)cMemMan_alloc(1752,
                str_cFEStateSelectPersona, 0, 0), mpEngine));
        break;
    case kNetEvent_Error:
        handleAccountError((online_ErrorEvent*)((void*)data));
        break;
    default:
        return cFEStateNet::onNetEvent(id, data);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_handleAccountError);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void cFEStateCreateStep2_checkAge(void* self, int state);
extern "C" void* cFEStateCreateDuplicate_cFEStateCreateDuplicate(cFEStateCreateDuplicate* self, cUIEngine* a1, int a2);
extern char str_cFEStateCreateDuplicate[];
extern char str_kT_POPUP211InvalidParentalEmail[];
extern char str_kT_BTNOK[];

/**
 * Reacts to the lobby server refusing the new account, by the reply's status code.
 *
 * 'dupl' (0x6475706C, name taken) switches to a new cFEStateCreateDuplicate (cMemMan_alloc 0x6E0, constructed with mode
 * 1). 'tooy' (0x746F6F79, too young) calls cFEStateCreateStep2_checkAge with the age from the reply (online_AcctTooYoungEvent mAge).
 * 'pmal' (0x706D616C, parental e-mail) shows "kT_POPUP211InvalidParentalEmail" (one "kT_BTNOK" option, miMiscData
 * 0x822) when mpAccount->mParentMail is not empty (its cBXString length, getData()->DataLength), else calls
 * cFEStateCreateStep2_checkAge(self, 17). Other codes go to the generic handler cFEStateNet_onNetEvent with the message's id.
 *
 * @param msg  the lobby error event (type 258; for 'tooy' an online_AcctTooYoungEvent)
 */
void cFEStateCreateStep2::handleAccountError(online_ErrorEvent* msg)
{
    switch ((unsigned int)msg->mError) {
    case kLobbyErr_dupl:
        cFEStateNet_pushState(this,
                cFEStateCreateDuplicate_cFEStateCreateDuplicate((cFEStateCreateDuplicate*)cMemMan_alloc(1760,
                str_cFEStateCreateDuplicate, 0, 0), mpEngine, 1));
        break;
    case kLobbyErr_tooy:
        cFEStateCreateStep2_checkAge(this, ((online_AcctTooYoungEvent*)msg)->mAge);
        break;
    case kLobbyErr_pmal:
        if (mpAccount->mParentMail.getData()->DataLength != 0) {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP211InvalidParentalEmail);
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
            popup->info.miMiscData = 2082;
            this->showPopup(popup);
        } else {
            cFEStateCreateStep2_checkAge(this, 17);
        }
        break;
    default:
        cFEStateNet::onNetEvent(msg->mType, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_onVerifyPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
// cFEStateNet_onPopupEvent returns void (its asm never sets $2); the unit declares it int
extern "C" void cFEStateNet_onPopupEvent_v(void* self, void* a1, int a2) __asm__("cFEStateNet_onPopupEvent");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cFEStateNetAccountMem[];

static inline void* GetSession_001BADE8()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Popup handler for the 0x80E popup ("kT_POPUP201Verify", the login wait with its Cancel option): on Cancel or back it
 * logs out and opens the account memory-card popup.
 *
 * On kONSCREENPOPUPOPTION0 (first option) or kONSCREENPOPUPPREV (back) it runs the default handler
 * (cFEStateNet_onPopupEvent), creates BuddyMan when needed (BuddyMan_createInstance, then BuddyMan_reconnect if BuddyMan_isLoggedIn says it
 * is not running), logs it out (BuddyMan_disconnect), disconnects the lobby (LobbyMan_disconnect) and pushes a new
 * cFEStateNetAccountMem (mode 0, no name or password; miMiscData 0x832) as a popup (cUIStateStack_pushPopup on the
 * state stack reached through mpScreen). Any other event only runs cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event (kONSCREENPOPUPOPTION0 + option index, kONSCREENPOPUPPREV back, kONPOPUPDESTROY closed)
 */
void cFEStateCreateStep2::onVerifyPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cFEStateNet_onPopupEvent_v(((cFEStateNet*)this), popup, event);
        BuddyMan_disconnect(GetSession_001BADE8());
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
        cFEStateNetAccountMem* accountMem = (cFEStateNetAccountMem*)cFEStateNetAccountMem_cFEStateNetAccountMem((cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine, ((cFEStateNet*)this), 0, 0, 0);
        accountMem->miMiscData = 2098;
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, accountMem);
    } else {
        cFEStateNet_onPopupEvent_v(((cFEStateNet*)this), popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_onAccountMemPopupEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int GetHashValue32(char* str);
// PORT: the unit declares cFEStateNet_onPopupEvent as returning int; this caller ignores the result.
extern "C" void cFEStateNet_onPopupEvent_v(void* self, void* a1, int a2) __asm__("cFEStateNet_onPopupEvent");
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void LobbyMan_authenticate(void* net);
extern char str_kT_POPUP204SaveAccount[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];
extern char str_kT_POPUP201Verify[];
extern char str_kT_BTNCancel[];

/**
 * Popup handler for the 0x82C popup of the account-creation screen: remembers whether option 2 was picked, then on
 * close either asks to save the account or logs in with it.
 *
 * Options 0 and 1 and kONSCREENPOPUPPREV clear mbSaveAccount, OPTION2 sets it; each also runs the default handler
 * cFEStateNet_onPopupEvent. On kONPOPUPDESTROY (closed) it runs cFEStateNet_onPopupEvent and then, with mbSaveAccount
 * set, shows the yes/no popup "kT_POPUP204SaveAccount" (miMiscData 0x81F); otherwise it shows "kT_POPUP201Verify" with
 * a "kT_BTNCancel" option (miMiscData 0x80E), copies mpAccount->mName and mPassword into LobbyMan's user name and
 * password (LobbyMan + 0x48 / 0x4C) and sends the login request LobbyMan_authenticate. mbSaveAccount is cleared afterwards.
 * Other events only run cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateCreateStep2::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0: case cUIState::kONSCREENPOPUPOPTION1: case cUIState::kONSCREENPOPUPPREV:
        mbSaveAccount = 0;
        cFEStateNet_onPopupEvent_v(this, popup, event);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        mbSaveAccount = 1;
        cFEStateNet_onPopupEvent_v(this, popup, event);
        break;
    case cUIState::kONPOPUPDESTROY:
        cFEStateNet_onPopupEvent_v(this, popup, event);
        if (mbSaveAccount != 0) {
            cScreenPopup* nextPopup = (cScreenPopup*)this->createPopup();
            char* sub = (char*)&nextPopup->info;
            nextPopup->info.meType = 2;
            nextPopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP204SaveAccount);
            nextPopup->info.mtMessage.eType = 3;
            cPopupInfo_setPopupOptionNames2(sub, 0, GetHashValue32(str_kT_CMNYes));
            cPopupInfo_setPopupOptionNames2(sub, 1, GetHashValue32(str_kT_CMNNo));
            nextPopup->info.mbReceivePrev = 0;
            nextPopup->info.miMiscData = 2079;
            this->showPopup((cScreenPopup*)nextPopup);
        } else {
            cScreenPopup* nextPopup = (cScreenPopup*)this->createPopup();
            char* sub = (char*)&nextPopup->info;
            nextPopup->info.meType = 1;
            nextPopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP201Verify);
            nextPopup->info.mtMessage.eType = 3;
            cPopupInfo_setPopupOptionNames2(sub, 0, GetHashValue32(str_kT_BTNCancel));
            nextPopup->info.miMiscData = 2062;
            this->showPopup((cScreenPopup*)nextPopup);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, *(char**)mpAccount);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, mpAccount->mPassword.Str);
            LobbyMan_authenticate(LobbyMan_mLobbyMan);
        }
        mbSaveAccount = 0;
        break;
    default:
        cFEStateNet_onPopupEvent_v(this, popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_onInvalidParentEmailPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateCreateStep2_checkAge(void* self, int state);

/**
 * Popup handler for the 0x822 (invalid parental e-mail) popup: once it closes, asks for the parental e-mail again.
 *
 * Always runs the default handler cFEStateNet_onPopupEvent; on kONPOPUPDESTROY (closed) it then calls
 * cFEStateCreateStep2_checkAge(self, 17).
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateCreateStep2::onInvalidParentEmailPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONPOPUPDESTROY) {
        cFEStateNet_onPopupEvent(this, popup, event);
        cFEStateCreateStep2_checkAge(this, 17);
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_onParentEmailPopupEvent);
#ifdef SKIP_ASM
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateCreateStep2_submitAccount(cFEStateCreateStep2* self, int a1);

/**
 * Popup handler for the 0x821 popup (parental e-mail entry): on OK stores the typed address and resubmits the account.
 *
 * On kONSCREENPOPUPOPTION0 it runs cFEStateNet_onPopupEvent, copies the popup's entry text (popup + 0x2B0) into
 * mpAccount->mParentMail (cBXString_operatorE1) and calls cFEStateCreateStep2_submitAccount(self, 0) to send the form again; other events
 * only run cFEStateNet_onPopupEvent.
 *
 * @param popup  the entry popup (its text at +0x2B0)
 * @param event  the popup event
 */
void cFEStateCreateStep2::onParentEmailPopupEvent(cScreenPopup* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION0);
        cBXString_operatorE1(&mpAccount->mParentMail, popup->mszInputText.Str);
        submitAccount(0);
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_onSaveAccountPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void LobbyMan_authenticate(void* self);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cFEStateNetAccountMem[];
extern char str_kT_POPUP201Verify[];
extern char str_kT_BTNCancel[];

/**
 * Popup handler for the 0x81F popup (the yes/no after "account created" / "save account"): yes saves the account to the
 * memory card, no logs in straight away.
 *
 * kONSCREENPOPUPOPTION0 (yes) runs cFEStateNet_onPopupEvent and pushes a new cFEStateNetAccountMem in mode 1 with
 * mpAccount's mName and mPassword (miMiscData 0x82C) as a popup (cUIStateStack_pushPopup). OPTION1 (no) and
 * kONSCREENPOPUPPREV (back) run cFEStateNet_onPopupEvent, show "kT_POPUP201Verify" with a "kT_BTNCancel" option
 * (miMiscData 0x80E), copy the name and password into LobbyMan + 0x48 / 0x4C and send the login request LobbyMan_authenticate.
 * Other events only run cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param kind  the popup event
 */
void cFEStateCreateStep2::onSaveAccountPopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0: {
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION0);
        cScreenPopup* newPopup = (cScreenPopup*)cFEStateNetAccountMem_cFEStateNetAccountMem((cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine, this, 1,
                                mpAccount->mName.Str, mpAccount->mPassword.Str);
        newPopup->miMiscData = 2092;
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, newPopup);
        break;
    }
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV: {
        cFEStateNet_onPopupEvent(this, popup, kind);
        cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
        newPopup->info.meType = 1;
        char* sub = (char*)&newPopup->info;
        newPopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP201Verify);
        newPopup->info.mtMessage.eType = 3;
        cPopupInfo_setPopupOptionNames2(sub, 0, GetHashValue32(str_kT_BTNCancel));
        newPopup->info.miMiscData = 2062;
        this->showPopup((cScreenPopup*)newPopup);
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, *(const char**)mpAccount);
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, mpAccount->mPassword.Str);
        LobbyMan_authenticate(LobbyMan_mLobbyMan);
        break;
    }
    default:
        cFEStateNet_onPopupEvent(this, popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_selectBornMonth);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(char* str);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_LBMonth[];

/**
 * Selects mpAccount->mBornMonth in the screen's "LBMonth" list box.
 *
 * Looks the box up by hash name and, when found, finds the entry whose data equals the month
 * (cUIListBox_getEntryByData) and makes it current. Called from cFEStateCreateStep2_onCreateScreen.
 */
void cFEStateCreateStep2::selectBornMonth()
{
    cUIText* box = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_LBMonth));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mBornMonth, &out);
        cUIListBox_setCurrentEntryByIndex(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_selectBornDay);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(char* str);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_LBDay[];

/**
 * Selects mpAccount->mBornDay in the screen's "LBDay" list box.
 *
 * Same as cFEStateCreateStep2_selectBornMonth but for the day box. Called from cFEStateCreateStep2_onCreateScreen.
 */
void cFEStateCreateStep2::selectBornDay()
{
    cUIText* box = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_LBDay));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mBornDay, &out);
        cUIListBox_setCurrentEntryByIndex(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_selectBornYear);
#ifdef SKIP_ASM
extern "C" int sprintf(char* buf, const char* fmt, ...);
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cUIListBox_setEntryByAsciiString(void* box, int index, const char* str, int a3);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_LBYear[];
extern char str_pct_d_b[];

/**
 * Shows mpAccount->mBornYear in the screen's "LBYear" list box.
 *
 * When the box exists it overwrites entry 0's text with the year printed by "%d" and makes entry (unsigned char)(year -
 * 108) current, which is year - 1900 modulo 256 (1900 = 7 * 256 + 108). Called from cFEStateCreateStep2_onCreateScreen.
 */
void cFEStateCreateStep2::selectBornYear()
{
    char buf[16];
    cUIText* box = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_LBYear));
    if (box != 0) {
        sprintf(buf, str_pct_d_b, mpAccount->mBornYear);
        cUIListBox_setEntryByAsciiString(box, 0, buf, 0);
        cUIListBox_setCurrentEntryByIndex(box, (unsigned char)(mpAccount->mBornYear - 108));
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_selectGender);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(char* str);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_LBGender[];

/**
 * Selects mpAccount->mGender in the screen's "LBGender" list box.
 *
 * Same as cFEStateCreateStep2_selectBornMonth but for the gender box. Called from cFEStateCreateStep2_onCreateScreen.
 */
void cFEStateCreateStep2::selectGender()
{
    cUIText* box = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_LBGender));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mGender, &out);
        cUIListBox_setCurrentEntryByIndex(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_selectLegalAccepted);
#ifdef SKIP_ASM
struct cUIText;
int GetHashValue32(char* str);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_LBLegalYesNo[];

/**
 * Selects the "LBLegalYesNo" list box entry that matches mpAccount->mLegalAccepted (the legal agreement flag).
 *
 * Looks the box up by hash name and, when found, makes current the entry whose data is (mLegalAccepted != 0). Called
 * from cFEStateCreateStep2_onCreateScreen.
 */
void cFEStateCreateStep2::selectLegalAccepted()
{
    cUIText* box = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_LBLegalYesNo));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mLegalAccepted != 0, &out);
        cUIListBox_setCurrentEntryByIndex(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_fillGenderListBox);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int cUIListBox_addEntryByStringID(void* box, int id, int a2);
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_kT_CMNMale[];
extern char str_kT_CMNFemale[];

/**
 * Fills the gender list box with "kT_CMNMale" (data 0) and "kT_CMNFemale" (data 1) and selects one.
 *
 * Clears bit 0 and sets 0x80 in the box's flags word (+0x14), adds the two entries by string id, selects the entry
 * whose data is (flag == 0) and calls the box's virtual slot 9 with 1. cFEStateCreateStep2_onWidgetCreate passes 1, so
 * Male is selected.
 *
 * @param box  the "LBGender" list box
 * @param flag  0 selects Female, nonzero selects Male
 */
void cFEStateCreateStep2::fillGenderListBox(cUIListBox* box, int flag)
{
    unsigned char out = 0;
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNMale), 0);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNFemale), 1);
    cUIListBox_getEntryByData(box, flag == 0, &out);
    cUIListBox_setCurrentEntryByIndex(box, out);
    ((cUIThing*)box)->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_fillMonthListBox);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int cUIListBox_addEntryByStringID(void* box, int id, int a2);
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_kT_CMNJanuary[];
extern char str_kT_CMNFebruary[];
extern char str_kT_CMNMarch[];
extern char str_kT_CMNApril[];
extern char str_kT_CMNMay[];
extern char str_kT_CMNJune[];
extern char str_kT_CMNJuly[];
extern char str_kT_CMNAugust[];
extern char str_kT_CMNSeptember[];
extern char str_kT_CMNOctober[];
extern char str_kT_CMNNovember[];
extern char str_kT_CMNDecember[];

/**
 * Fills the month list box with "kT_CMNJanuary" .. "kT_CMNDecember" (data 1..12).
 *
 * Clears bit 0 and sets 0x80 in the box's flags word (+0x14) and adds the twelve entries by string id. It then selects
 * the entry with data 1 and right after that sets the current index to 1 directly, which wins (index 1 is the second
 * entry); finally it calls the box's virtual slot 9 with 1. @p ignored is not used.
 *
 * @param box  the "LBMonth" list box
 * @param ignored  unused (cFEStateCreateStep2_onWidgetCreate passes 1)
 */
void cFEStateCreateStep2::fillMonthListBox(cUIListBox* box, int ignored)
{
    unsigned char out = 0;
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNJanuary), 1);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNFebruary), 2);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNMarch), 3);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNApril), 4);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNMay), 5);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNJune), 6);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNJuly), 7);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNAugust), 8);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNSeptember), 9);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNOctober), 10);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNNovember), 11);
    cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNDecember), 12);
    cUIListBox_getEntryByData(box, 1, &out);
    cUIListBox_setCurrentEntryByIndex(box, out);
    cUIListBox_setCurrentEntryByIndex(box, 1);
    ((cUIThing*)box)->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_fillYearListBox);
#ifdef SKIP_ASM
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void cUIListBox_setEntryByAsciiString(void* box, int index, const char* str, int a3);
extern "C" void cUIListBox_deleteAllEntries(void* self);
extern "C" void cUIListBox_setCallbackListBox(void* self, int count);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_pct_d_b[];

/**
 * Sets up the year list box as a callback list of 103 entries and selects a year.
 *
 * Resets the box (cUIListBox_deleteAllEntries), clears bit 0 and sets 0x80 in its flags word (+0x14), makes it a callback list box of
 * 103 entries (cUIListBox_setCallbackListBox), writes @p value printed by "%d" into entry 0 and makes entry (unsigned
 * char)(value - 108) current, which is value - 1900 modulo 256. Then calls the box's virtual slot 9 with 1.
 *
 * @param box  the "LBYear" list box
 * @param value  the year to select (cFEStateCreateStep2_onWidgetCreate passes 1985)
 */
void cFEStateCreateStep2::fillYearListBox(cUIListBox* box, int value)
{
    char buf[16];
    cUIListBox_deleteAllEntries(box);
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    cUIListBox_setCallbackListBox(box, 103);
    sprintf(buf, str_pct_d_b, value);
    cUIListBox_setEntryByAsciiString(box, 0, buf, 0);
    cUIListBox_setCurrentEntryByIndex(box, (unsigned char)(value - 108));
    ((cUIThing*)box)->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_fillDayListBox);
#ifdef SKIP_ASM
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" int cFEStateCreateStep2_getDaysInMonth(cFEStateCreateStep2* self, int month, int year);
extern "C" void cUIListBox_deleteAllEntries(void* self);
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* self, const char* text, int data);
extern char str_pct_d_b[];

/**
 * Refills the day list box with the days of a month and selects one, clamping it to the month's length.
 *
 * Gets the month's length from cFEStateCreateStep2_getDaysInMonth, resets the box (cUIListBox_deleteAllEntries), clears bit 0 and sets 0x80 in its flags
 * word (+0x14) and adds entries "1".."n" with data 1..n. When @p sel is past the end it becomes n and is also stored in
 * mpAccount->mBornDay. The entry with data sel is made current and the box's virtual slot 9 is called with 1. Used on
 * creation (month 1, 1985, day 1) and when cFEStateCreateStep2_onWidgetEvent sees the month or year change.
 *
 * @param box  the "LBDay" list box
 * @param month  the month, 1..12
 * @param year  the year (for February's length)
 * @param sel  the day to select
 */
void cFEStateCreateStep2::fillDayListBox(cUIText* box, int month, int year, int sel)
{
    char buf[16];
    unsigned char idx;
    int n = getDaysInMonth(month, year);
    cUIListBox_deleteAllEntries(box);
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    int i;
    for (i = 1; i < n + 1; i++) {
        sprintf(buf, str_pct_d_b, i);
        cUIListBox_addEntryByAsciiString(box, buf, i);
    }
    if (n < sel) {
        sel = n;
        mpAccount->mBornDay = sel;
    }
    idx = 0;
    cUIListBox_getEntryByData(box, sel, &idx);
    cUIListBox_setCurrentEntryByIndex(box, idx);
    ((cUIThing*)box)->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_isLeapYear);
#ifdef SKIP_ASM
/**
 * Returns whether a year is a Gregorian leap year.
 *
 * Divisible by 4, except century years, which must be divisible by 400.
 *
 * @param year  the year
 * @return 1 for a leap year, else 0
 */
int cFEStateCreateStep2::isLeapYear(int year)
{
    int leap = 0;
    if ((year & 3) == 0) {
        leap = 1;
        if (year % 100 == 0) {
            leap = (year % 400 == 0);
        }
    }
    return leap;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_getDaysInMonth);
#ifdef SKIP_ASM
/**
 * Returns the number of days in a month.
 *
 * February gives 29 or 28 by the leap-year test cFEStateCreateStep2_isLeapYear. For the others, months from August on are shifted by one
 * so odd months have 31 days and even ones 30.
 *
 * @param month  the month, 1..12
 * @param year  the year
 * @return 28, 29, 30 or 31
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Days in a month (1-based); February uses the leap-year test.
int cFEStateCreateStep2::getDaysInMonth(int month, int year)
{
    if (month == 2) {
        if (isLeapYear(year))
            return 29;
        return 28;
    }
    if (month >= 8)
        month++;
    if (month % 2 == 1)
        return 31;
    return 30;
}

extern "C" void* cFEStateCreateStep2_checkLegalAccepted(void* self);
#endif

extern "C" void* cFEStateCreateStep2_checkLegalAccepted(void* self);

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_isEmailAddress);
#ifdef SKIP_ASM
/**
 * Returns whether an e-mail address contains both an '@' and a '.'.
 *
 * The same test as cFEStateCreateStep1_isEmailAddress (positions not checked); nothing calls this copy.
 *
 * @param email  the text to scan
 * @return true when both characters occur, else false
 */
bool cFEStateCreateStep2::isEmailAddress(const char* email)
{
    int hasDot = 0;
    int hasAt = 0;
    int n = strlen(email);
    int i;
    for (i = 0; i < n; i++) {
        if (email[i] == '@')
            hasAt = 1;
        else if (email[i] == '.')
            hasDot = 1;
    }
    if (hasAt)
        return hasDot != 0;
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_canSubmit__FPv);
#ifdef SKIP_ASM
/**
 * Returns whether the account-creation form passes its check (cFEStateCreateStep2_checkLegalAccepted), as 0 or 1.
 *
 * @return true when the form may be submitted, else false
 */
bool cFEStateCreateStep2::canSubmit()
{
    return (cFEStateCreateStep2_checkLegalAccepted(this) != 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_checkAge);
#ifdef SKIP_ASM
extern char str_kT_POPUP211UnderAge[];
extern char str_kT_POPUPParentEmail[];
extern char str_kT_POPUP211Age13to17[];

// Shows the error popup for a failed network operation; returns 1 if the code needs no popup.
// PORT: callers declare cFEStateCreateStep2_checkAge as void; defined under an asm label with its int result.
extern "C" int cFEStateCreateStep2_checkAge_impl(cFEStateCreateStep2* self, int code) __asm__("cFEStateCreateStep2_checkAge");
/**
 * Applies the age rule to an account the lobby refused: under 13 shows "too young", 13 to 17 asks for a parent's
 * e-mail.
 *
 * With @p code below 13 it shows "kT_POPUP211UnderAge" (one "kT_BTNOK" option, miMiscData 0x80D). Below 18 it shows an
 * entry-box popup (meType -1, miMaxChars 50) titled "kT_POPUPParentEmail" (also the entry box's title) with the message
 * "kT_POPUP211Age13to17", an "OK" option, mpAccount->mParentMail as the initial text and miMiscData 0x821 (handled by
 * cFEStateCreateStep2_onParentEmailPopupEvent). The local cPopupInfo is built and destroyed but never used.
 *
 * @param code  the age the server reported ('tooy' reply), or 17 to ask for the parental e-mail again
 * @return false after showing a popup, true for 18 and over
 */
bool cFEStateCreateStep2::checkAge(int code)
{
    cPopupInfo popupInfo;
    if (code < 13) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP211UnderAge);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
        return false;
    } else if (code < 18) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = -1;
        popup->info.miMaxChars = 50;
        cPopupInfo* sub = &popup->info;
        popup->info.mtTitle.ui = GetHashValue32(str_kT_POPUPParentEmail);
        popup->info.mtTitle.eType = 3;
        popup->info.mtEntryBoxTitle.ui = GetHashValue32(str_kT_POPUPParentEmail);
        popup->info.mtEntryBoxTitle.eType = 3;
        popup->info.mtEntryBoxInitial.psz = mpAccount->mParentMail.Str;
        popup->info.mtEntryBoxInitial.eType = 2;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP211Age13to17);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2081;
        this->showPopup(popup);
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateStep2_checkLegalAccepted);
#ifdef SKIP_ASM

int GetHashValue32(char* str);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern char str_kT_POPUP211AcceptLegal[];
extern char str_kT_BTNOK[];
// PORT: the unit declares cFEStateCreateStep2_checkLegalAccepted as returning void*; the body returns 0/1
extern "C" int cFEStateCreateStep2_checkLegalAccepted_r(cFEStateCreateStep2* self) __asm__("cFEStateCreateStep2_checkLegalAccepted");

/**
 * Checks that the legal agreement was accepted before the new account is submitted.
 *
 * When mpAccount->mLegalAccepted (the "LBLegalYesNo" choice) is 0 it shows "kT_POPUP211AcceptLegal" with one "kT_BTNOK"
 * option (miMiscData 0x80D). The local cPopupInfo is unused.
 *
 * @return true when accepted, false after showing the popup
 */
bool cFEStateCreateStep2::checkLegalAccepted()
{
    cPopupInfo popupInfo;
    if (mpAccount->mLegalAccepted == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP211AcceptLegal);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_cFEStateCreateDuplicate);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the "name already taken" state for an account name or a persona name.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with no parent, stores the kind in mbAccount, the vtable and
 * mHashName 0x4F, and clears mNeedsLobby.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param bAccount  nonzero for an account name, 0 for a persona name (stored in mbAccount)
 */
cFEStateCreateDuplicate::cFEStateCreateDuplicate(cUIEngine* pEngine, int bAccount) : cFEStateNet(pEngine, 0)
{
    mbAccount = bAccount;
    mHashName = 79;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
void cFEStateNet_onCreateScreen(void* self);
extern "C" void cFEStateCreateDuplicate_showNameSuggestions(cFEStateCreateDuplicate* self);
extern char str_212create_duplicate[];

/**
 * Creates the "212create_duplicate" screen and shows the suggested names.
 *
 * Points mpAccount at LobbyMan's new-account form (+0x260), adds and plays the screen, lists the suggestions
 * (cFEStateCreateDuplicate_showNameSuggestions) and runs the cFEStateNet hook (cFEStateNet_onCreateScreen).
 */
void cFEStateCreateDuplicate::onCreateScreen()
{
    mpAccount = (tLobbyAccount*)(&LobbyMan_mLobbyMan->mNewAccount);
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_212create_duplicate), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    this->showNameSuggestions();
    cFEStateNet_onCreateScreen(this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the duplicate-name state: just the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateCreateDuplicate::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" int sprintf(char* buf, const char* fmt, ...);
void cUIText_setAsciiString(cUIText* self, const char* str);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern char str_SelectNew[];
extern char str_TextTitle[];
extern char str_kT_TITLEDuplicateUser[];
extern char str_StaticMenuName[];
extern char str_kT_212SuggestedUser[];
extern char str_SelectNamepct_d[];

static inline int IsHash1BBE00(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Numbers the duplicate-name widgets as the screen creates them.
 *
 * "SelectNew" gets id 4. For a persona name (mbAccount 0), "TextTitle" shows "kT_TITLEDuplicateUser" and
 * "StaticMenuName" "kT_212SuggestedUser". "SelectName0".."SelectName3" get ids 0-3 and, until cFEStateCreateDuplicate_showNameSuggestions fills
 * them, their own widget name as text.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateCreateDuplicate::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    char buf[0x40];
    if (IsHash1BBE00(text->mHashName, str_SelectNew)) {
        text->mMiscData = 4;
    } else if (mbAccount == 0 && IsHash1BBE00(text->mHashName, str_TextTitle)) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_TITLEDuplicateUser));
    } else if (mbAccount == 0 && IsHash1BBE00(text->mHashName, str_StaticMenuName)) {
        cUIText_setUnicodeStringByID(text, GetHashValue32(str_kT_212SuggestedUser));
    } else {
        int i;
        for (i = 0; i < 4; i++) {
            sprintf(buf, str_SelectNamepct_d, i);
            if (IsHash1BBE00(text->mHashName, buf)) {
                cUIText_setAsciiString(text, buf);
                text->mMiscData = i;
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cBXString_operatorE(void* self, void* other);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_openKeyboardWithLabelID(cFEStateNet* self, void* a1, int a2, char* a3, int a4, int a5, int a6);
extern "C" void* cFEStateSelectPersona_cFEStateSelectPersona(cFEStateSelectPersona* self, cUIEngine* a1);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
extern "C" void cFEStateCreateDuplicate_resubmitAccount(cFEStateCreateDuplicate* self);
extern "C" void cFEStateCreateDuplicate_createPersona(cFEStateCreateDuplicate* self, const char* name);
extern "C" void cKeyboardPopup_setIncludeKey(void* self, int i, int v, int mode);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_createInstance();
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_empty_d[];
extern char str_cFEStateNetAccountMem[];
extern const char str_cFEStateSelectPersona[];
extern char str_kT_TITLEDuplicateUser[];
extern char str_kT_TITLEDuplicateAccount[];


static inline void* GetSession_001BBF18()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Handles the duplicate-name widgets: take a suggested name, type a new one, or back out.
 *
 * kONNEXT on "SelectNew" (id 4) opens the keyboard titled "kT_TITLEDuplicateAccount" (16 characters) or
 * "kT_TITLEDuplicateUser" (12); on a suggestion (id 0-3) assigns it to the account's mName and submits
 * (cFEStateCreateDuplicate_resubmitAccount), or for a persona passes the name to cFEStateCreateDuplicate_createPersona. kONPREV for an account disconnects BuddyMan and
 * LobbyMan and pushes a cFEStateNetAccountMem popup (0x832); for a persona switches back to a new
 * cFEStateSelectPersona. kONKEYBOARDEND (keyboard done) uses the typed name the same way. The rest go to the
 * cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget); reused for its id under kONNEXT
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateCreateDuplicate::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONNEXT: {
        int option = pWidget->mMiscData;
        if (option == 4) {
            if (mbAccount != 0) {
                this->openKeyboardWithLabelID(0, GetHashValue32(str_kT_TITLEDuplicateAccount), str_empty_d, 0,
                              -1, 0x10);
                mpKeyboard->mbDisableForFirst = 1;
                cKeyboardPopup_setIncludeKey(mpKeyboard, 75, 1, 2);
                cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
            } else {
                this->openKeyboardWithLabelID(0, GetHashValue32(str_kT_TITLEDuplicateUser), str_empty_d, 0, -1,
                              0xC);
                mpKeyboard->mbDisableForFirst = 1;
                cKeyboardPopup_setIncludeKey(mpKeyboard, 75, 1, 2);
                cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
            }
        } else if (mbAccount != 0) {
            tLobbyAccount* lobbyAccount = mpAccount;
            cBXString_operatorE(lobbyAccount, &lobbyAccount->mNameOptions[option]);
            this->resubmitAccount();
        } else {
            // through a pointer, not the array: retail adds the index first
            this->createPersona((&mpAccount->mNameOptions[0])[option].Str);
        }
        break;
    }
    case cUIState::kONPREV:
        if (mbAccount != 0) {
            BuddyMan_disconnect(GetSession_001BBF18());
            LobbyMan_disconnect(LobbyMan_mLobbyMan);
            cScreenPopup* popup = (cScreenPopup*)cFEStateNetAccountMem_cFEStateNetAccountMem((cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine, this, 0, 0, 0);
            popup->miMiscData = 2098;
            cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, popup);
        } else {
            cFEStateNet_pushState(this, cFEStateSelectPersona_cFEStateSelectPersona((cFEStateSelectPersona*)cMemMan_alloc(1752,
                    str_cFEStateSelectPersona, 0, 0), mpEngine));
        }
        break;
    case cUIState::kONKEYBOARDEND:
        if (mbAccount != 0) {
            cBXString_operatorE1(mpAccount, mpKeyboard->mszEditString);
            this->resubmitAccount();
        } else {
            this->createPersona(mpKeyboard->mszEditString);
        }
        break;
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP212DuplicateAccountName[];
extern char str_kT_HELP212DuplicateAccountNameMessage[];
extern char str_kT_HELP212DuplicatePersona[];
extern char str_kT_HELP212DuplicatePersonaMessage[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnSelectHighlight[];
extern char str_kT_HELPCmnPrevious[];

/**
 * Fills the help popup for the duplicate-name screen (vtable slot 25 of cFEStateCreateDuplicate_vtbl).
 *
 * Sets 3 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi). The title (muiScreenName) and the one description line are
 * "kT_HELP212DuplicateAccountName" / "...AccountNameMessage" when mbAccount is set, else "kT_HELP212DuplicatePersona" /
 * "...PersonaMessage". Options: "kT_HELPCmnChangeHighlight" (icon 3), "kT_HELPCmnSelectHighlight" (icon 0),
 * "kT_HELPCmnPrevious" (icon 1), via cFEStateNetHelpPopup_setOption__FPviii.
 *
 * @param popup  the help popup to fill
 */
void cFEStateCreateDuplicate::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 3);
    if (mbAccount != 0) {
        popup->muiScreenName = GetHashValue32(str_kT_HELP212DuplicateAccountName);
        cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP212DuplicateAccountNameMessage));
    } else {
        popup->muiScreenName = GetHashValue32(str_kT_HELP212DuplicatePersona);
        cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP212DuplicatePersonaMessage));
    }
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnSelectHighlight), 0);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELPCmnPrevious), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_resubmitAccount);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void LobbyMan_createAccount(void* self, void* a1);
extern char str_kT_POPUP211Submitting[];

/**
 * Shows the "submitting" popup and resends the new-account form after the player picked or typed another name.
 *
 * The buttonless popup says "kT_POPUP211Submitting" (miMiscData 0x820, mbReceivePrev 0); the form at LobbyMan + 0x260
 * is sent with LobbyMan_createAccount (the create-account request). Called from cFEStateCreateDuplicate_onWidgetEvent for the
 * account case.
 */
void cFEStateCreateDuplicate::resubmitAccount()
{
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    popup->info.meType = 0;
    popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP211Submitting);
    popup->info.mtMessage.eType = 3;
    popup->info.miMiscData = 2080;
    popup->info.mbReceivePrev = 0;
    this->showPopup(popup);
    LobbyMan_createAccount(LobbyMan_mLobbyMan, &LobbyMan_mLobbyMan->mNewAccount);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_createPersona);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int strlen(const char* s);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void LobbyMan_createPersona(void* self, const char* str);
extern char str_kT_POPUP220PersonaNameLength[];
extern char str_kT_BTNOK[];
extern char str_kT_POPUP220SubmittingPersona[];

/**
 * Submits a new persona name, or shows an error when it is shorter than 3 characters.
 *
 * A short name shows "kT_POPUP220PersonaNameLength" with one "kT_BTNOK" option (miMiscData 0x814). Otherwise a
 * buttonless "kT_POPUP220SubmittingPersona" popup (miMiscData 0x815, mbReceivePrev 0) is shown and the name goes to
 * LobbyMan_createPersona (the create-persona request).
 *
 * @param name  the chosen suggestion or the typed name
 */
void cFEStateCreateDuplicate::createPersona(const char* name)
{
    if (strlen(name) < 3) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP220PersonaNameLength);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2068;
        this->showPopup(popup);
    } else {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 0;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP220SubmittingPersona);
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2069;
        popup->info.mbReceivePrev = 0;
        this->showPopup(popup);
        LobbyMan_createPersona(LobbyMan_mLobbyMan, name);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_showNameSuggestions);
#ifdef SKIP_ASM

extern "C" int sprintf(char* buf, const char* fmt, ...);
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern char str_SelectNamepct_d[];
extern char str_empty_d[];

/**
 * Shows the server's suggested names in the "SelectName0".."SelectName3" texts.
 *
 * For each of the four texts found on mpScreen: when i < mpAccount->mNumNameOptions it shows mNameOptions[i] and calls
 * the text's setStatic (virtual slot 8) with 0; otherwise it shows str_empty_d and calls it with 1. Called on screen
 * creation and again when a 'dupl' reply arrives (cFEStateCreateDuplicate_onNetEvent).
 */
void cFEStateCreateDuplicate::showNameSuggestions()
{
    char buf[64];
    int i;
    for (i = 0; i < 4; i++) {
        sprintf(buf, str_SelectNamepct_d, i);
        cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(buf));
        if (text != 0) {
            tLobbyAccount* names = mpAccount;
            if (i < names->mNumNameOptions) {
                cUIText_setAsciiString(text, (&names->mNameOptions[0])[i].Str);
                text->setStatic(0);
            } else {
                cUIText_setAsciiString(text, str_empty_d);
                text->setStatic(1);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_onNetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void* cFEStateSelectPersona_cFEStateSelectPersona(cFEStateSelectPersona* self, cUIEngine* a1);
extern "C" void cFEStateCreateDuplicate_showNameSuggestions(cFEStateCreateDuplicate* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void LobbyMan_resetNewAccount(void* self);
extern "C" void cUIStateStack_pop(void* self, int a1);
extern const char str_cFEStateSelectPersona[];
extern char str_kT_POPUP211Congratulations2[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];

/**
 * Handles the lobby events of the duplicate-name screen (vtable slot 31), passing the rest to cFEStateNet's handler.
 *
 * kNetEvent_AccountCreated (account created) shows the yes/no popup "kT_POPUP211Congratulations2" (miMiscData 0x81F,
 * mbReceivePrev 0). kNetEvent_Authentication (logged in) resets the new-account form (LobbyMan_resetNewAccount) and falls through
 * to kNetEvent_PersonaCreated, which switches to a new cFEStateSelectPersona (cMemMan_alloc 0x6D8, cFEStateNet_pushState).
 * kNetEvent_Error with status 'dupl' (the name is still taken) closes the top popup (cUIStateStack_pop on the engine's
 * state stack) when the open popup is the 0x820 or 0x815 "submitting" one, then shows the new suggestions
 * (cFEStateCreateDuplicate_showNameSuggestions); other kNetEvent_Error codes go to cFEStateNet_onNetEvent. Any other id returns cFEStateNet_onNetEvent's result.
 *
 * @param id  the net event id
 * @param data  the event's message (for kNetEvent_Error an online_ErrorEvent)
 * @return -1 for the handled ids, else cFEStateNet_onNetEvent's result
 */
int cFEStateCreateDuplicate::onNetEvent(int id, void* data)
{
    switch (id) {
    case kNetEvent_AccountCreated: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 2;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP211Congratulations2);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_CMNYes));
        sub->setPopupOptionNames2(1, GetHashValue32(str_kT_CMNNo));
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = 2079;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_Authentication:
        LobbyMan_resetNewAccount(LobbyMan_mLobbyMan);
    case kNetEvent_PersonaCreated:
        cFEStateNet_pushState(((cFEStateNet*)this),
                cFEStateSelectPersona_cFEStateSelectPersona((cFEStateSelectPersona*)cMemMan_alloc(1752,
                str_cFEStateSelectPersona, 0, 0), mpEngine));
        break;
    case kNetEvent_Error:
        if (((online_ErrorEvent*)data)->mError == kLobbyErr_dupl) {
            cScreenPopup* openPopup = mpPopup;
            if (((char*)openPopup) != 0) {
                int popupId = openPopup->miMiscData;
                if (popupId == 2080 || popupId == 2069) {
                    cUIStateStack_pop(&mpEngine->mStateStack, 1);
                }
            }
            showNameSuggestions();
        } else {
            cFEStateNet::onNetEvent(id, data);
        }
        break;
    default:
        return cFEStateNet::onNetEvent(id, data);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_onPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateCreateDuplicate_onVerifyPopupEvent(cFEStateCreateDuplicate* self, cUIState* a1, int a2);
extern "C" void cFEStateCreateDuplicate_onSaveAccountPopupEvent(cFEStateCreateDuplicate* self, cUIState* a1, int a2);
extern "C" void cFEStateCreateDuplicate_onAccountMemPopupEvent(cFEStateCreateDuplicate* self, cUIState* a1, int a2);

/**
 * Hands a popup's event on the duplicate-name screen to the handler for that popup's id.
 *
 * 0x81F (save account) cFEStateCreateDuplicate_onSaveAccountPopupEvent, 0x80E (verify) cFEStateCreateDuplicate_onVerifyPopupEvent, 0x82C (account memory card) cFEStateCreateDuplicate_onAccountMemPopupEvent, any
 * other the cFEStateNet handler (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateCreateDuplicate::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case 2079:
        this->onSaveAccountPopupEvent(pPopup, Event);
        break;
    case 2062:
        this->onVerifyPopupEvent(pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_onVerifyPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
// cFEStateNet_onPopupEvent returns void (its asm never sets $2); the unit declares it int
extern "C" void cFEStateNet_onPopupEvent_v(void* self, void* a1, int a2) __asm__("cFEStateNet_onPopupEvent");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cFEStateNetAccountMem[];

static inline void* GetSession_001BC728()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Popup handler for the 0x80E popup ("kT_POPUP201Verify", the login wait) of the duplicate-name screen: on Cancel or
 * back it logs out and opens the account memory-card popup.
 *
 * Identical to cFEStateCreateStep2's cFEStateCreateStep2_onVerifyPopupEvent: on kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it runs
 * cFEStateNet_onPopupEvent, makes sure BuddyMan exists and is started (BuddyMan_createInstance, BuddyMan_isLoggedIn, BuddyMan_reconnect),
 * logs it out (BuddyMan_disconnect), disconnects the lobby (LobbyMan_disconnect) and pushes a new cFEStateNetAccountMem (mode 0,
 * miMiscData 0x832) as a popup (cUIStateStack_pushPopup). Other events only run cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event (kONSCREENPOPUPOPTION0 + option index, kONSCREENPOPUPPREV back, kONPOPUPDESTROY closed)
 */
void cFEStateCreateDuplicate::onVerifyPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cFEStateNet_onPopupEvent_v(((cFEStateNet*)this), popup, event);
        BuddyMan_disconnect(GetSession_001BC728());
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
        cFEStateNetAccountMem* accountMem = (cFEStateNetAccountMem*)cFEStateNetAccountMem_cFEStateNetAccountMem((cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine, ((cFEStateNet*)this), 0, 0, 0);
        accountMem->miMiscData = 2098;
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, accountMem);
    } else {
        cFEStateNet_onPopupEvent_v(((cFEStateNet*)this), popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_onSaveAccountPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void LobbyMan_authenticate(void* self);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cFEStateNetAccountMem[];
extern char str_kT_POPUP201Verify[];
extern char str_kT_BTNCancel[];

/**
 * Popup handler for the 0x81F yes/no popup of the duplicate-name screen: yes saves the account to the memory card, no
 * logs in straight away.
 *
 * Identical to cFEStateCreateStep2's cFEStateCreateStep2_onSaveAccountPopupEvent: kONSCREENPOPUPOPTION0 pushes a cFEStateNetAccountMem in mode 1 with
 * mpAccount's mName and mPassword (miMiscData 0x82C); OPTION1 and kONSCREENPOPUPPREV show "kT_POPUP201Verify" with
 * "kT_BTNCancel" (miMiscData 0x80E), copy the name and password into LobbyMan + 0x48 / 0x4C and send the login request
 * LobbyMan_authenticate. Every event also runs cFEStateNet_onPopupEvent first.
 *
 * @param popup  the popup that sent the event
 * @param kind  the popup event
 */
void cFEStateCreateDuplicate::onSaveAccountPopupEvent(cUIState* popup, int kind)
{
    switch ((unsigned int)kind) {
    case cUIState::kONSCREENPOPUPOPTION0: {
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION0);
        cScreenPopup* newPopup = (cScreenPopup*)cFEStateNetAccountMem_cFEStateNetAccountMem((cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine, this, 1,
                                mpAccount->mName.Str, mpAccount->mPassword.Str);
        newPopup->miMiscData = 2092;
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, newPopup);
        break;
    }
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV: {
        cFEStateNet_onPopupEvent(this, popup, kind);
        cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
        newPopup->info.meType = 1;
        char* sub = (char*)&newPopup->info;
        newPopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP201Verify);
        newPopup->info.mtMessage.eType = 3;
        cPopupInfo_setPopupOptionNames2(sub, 0, GetHashValue32(str_kT_BTNCancel));
        newPopup->info.miMiscData = 2062;
        this->showPopup((cScreenPopup*)newPopup);
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, *(const char**)mpAccount);
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, mpAccount->mPassword.Str);
        LobbyMan_authenticate(LobbyMan_mLobbyMan);
        break;
    }
    default:
        cFEStateNet_onPopupEvent(this, popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateCreateDuplicate_onAccountMemPopupEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int GetHashValue32(char* str);
// PORT: the unit declares cFEStateNet_onPopupEvent as returning int; this caller ignores the result.
extern "C" void cFEStateNet_onPopupEvent_v(void* self, void* a1, int a2) __asm__("cFEStateNet_onPopupEvent");
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void LobbyMan_authenticate(void* net);
extern char str_kT_POPUP204SaveAccount[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];
extern char str_kT_POPUP201Verify[];
extern char str_kT_BTNCancel[];

/**
 * Popup handler for the 0x82C popup (the account memory-card popup) of the duplicate-name screen: on close either asks
 * to save the account or logs in.
 *
 * Options 0 and 1 and kONSCREENPOPUPPREV clear mbAskSave, OPTION2 sets it; each runs cFEStateNet_onPopupEvent. On
 * kONPOPUPDESTROY it runs cFEStateNet_onPopupEvent and,
 * with mbAskSave set, shows the yes/no "kT_POPUP204SaveAccount" (miMiscData 0x81F, mbReceivePrev 0, miDefaultOption 0);
 * otherwise it shows "kT_POPUP201Verify" with "kT_BTNCancel" (miMiscData 0x80E), copies mpAccount->mName and mPassword
 * into LobbyMan + 0x48 / 0x4C and sends the login request LobbyMan_authenticate. mbAskSave is cleared afterwards.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateCreateDuplicate::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0: case cUIState::kONSCREENPOPUPOPTION1: case cUIState::kONSCREENPOPUPPREV:
        mbAskSave = 0;
        cFEStateNet_onPopupEvent_v(this, popup, event);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        mbAskSave = 1;
        cFEStateNet_onPopupEvent_v(this, popup, event);
        break;
    case cUIState::kONPOPUPDESTROY:
        cFEStateNet_onPopupEvent_v(this, popup, event);
        if (mbAskSave != 0) {
            cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
            char* sub = (char*)&newPopup->info;
            newPopup->info.meType = 2;
            newPopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP204SaveAccount);
            newPopup->info.mtMessage.eType = 3;
            cPopupInfo_setPopupOptionNames2(sub, 0, GetHashValue32(str_kT_CMNYes));
            cPopupInfo_setPopupOptionNames2(sub, 1, GetHashValue32(str_kT_CMNNo));
            newPopup->info.miDefaultOption = 0;
            newPopup->info.mbReceivePrev = 0;
            newPopup->info.miMiscData = 2079;
            this->showPopup((cScreenPopup*)newPopup);
        } else {
            cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
            char* sub = (char*)&newPopup->info;
            newPopup->info.meType = 1;
            newPopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP201Verify);
            newPopup->info.mtMessage.eType = 3;
            cPopupInfo_setPopupOptionNames2(sub, 0, GetHashValue32(str_kT_BTNCancel));
            newPopup->info.miMiscData = 2062;
            this->showPopup((cScreenPopup*)newPopup);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, *(char**)mpAccount);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, mpAccount->mPassword.Str);
            LobbyMan_authenticate(LobbyMan_mLobbyMan);
        }
        mbAskSave = 0;
        break;
    default:
        cFEStateNet_onPopupEvent_v(this, popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_cFEStateLobbyMenu);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the online lobby screen state ("231lobby_menu"): empty names and no widgets bound yet.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet, no parent), stores cFEStateLobbyMenu_vtbl and mHashName 0x3C,
 * points mszRoomName and mszChannelName at the empty string cBXString_EmptyString, and zeroes miFirstPlayer, both menus, the
 * ten player texts, mpText3InRoom, the four channel lists, pairs, arrows, locks and rows, and the player up / down
 * arrows.
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine)
 */
cFEStateLobbyMenu::cFEStateLobbyMenu(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 0x3C;
    miFirstPlayer = 0;
    mpMenuPlayers = 0;
    mpMenuRoomMenus = 0;
    for (int i = 9; i >= 0; i--) {
        mpTextPlayer[i] = 0;
    }
    mpText3InRoom = 0;
    for (int j = 0; j < 4; j++) {
        mpChannelList[j] = 0;
        mpChannelPair[j] = 0;
        mpChannelArrow[j] = 0;
        mpChannelLock[j] = 0;
        miChannelRow[j] = 0;
    }
    mpPlayerUp = 0;
    mpPlayerDown = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_onCreateScreen);
#ifdef SKIP_ASM

int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern char str_231lobby_menu[];

/**
 * Opens the "231lobby_menu" screen and, once it exists, calls the state's virtual slot 28.
 */
void cFEStateLobbyMenu::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_231lobby_menu), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
        blinkPendingHints();
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_publishPresence);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_setPresence(void* self, int a1, int a2, int a3, int a4, int a5);

/**
 * Makes sure BuddyMan exists and is started, then sets the player's buddy presence for the lobby.
 *
 * Creates BuddyMan when missing (BuddyMan_createInstance), starts it when BuddyMan_isLoggedIn says it is not running (BuddyMan_reconnect),
 * disconnects the lobby (LobbyMan_disconnect) if BuddyMan is still missing, and calls BuddyMan_setPresence(BuddyMan, 1, 2, 0, 0, 0)
 * (presence status 1, LOCID 2, no extra strings). cFEStateLobbyMenu's virtual slot 32, called on the first
 * onGainTransition.
 */
extern "C" void cFEStateLobbyMenu_publishPresence()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    BuddyMan_setPresence(BuddyMan_mBuddyMan, 1, 2, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_onGainTransition);
#ifdef SKIP_ASM
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);
extern "C" void cFEStateLobbyMenu_rebuildChannelLists(cFEStateLobbyMenu* self);
extern "C" void cFEStateLobbyMenu_selectChannelRoom(cFEStateLobbyMenu* self, cUIThing* id);
extern "C" void cFEStateLobbyMenu_updatePlayerScrollArrows(cFEStateLobbyMenu*);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);


/**
 * Refreshes the lobby's channel lists and player list when the screen gains focus.
 *
 * On the first time it calls virtual slot 32 (cFEStateLobbyMenu_publishPresence), clears mbRoomChanged and refreshes the channel lists
 * (cFEStateLobbyMenu_rebuildChannelLists), the player arrows (cFEStateLobbyMenu_updatePlayerScrollArrows) and channel 0's pair (cFEStateLobbyMenu_selectChannelRoom). Otherwise, after a room
 * change, it refreshes the lists, clamps miSelectedRoom to the selected channel's row count, reselects it, the
 * channel in MenuRoomMenus and its pair, and the player list (cFEStateLobbyMenu_showChannelArrow).
 *
 * @param reset  nonzero on the first transition (On Tour bFirstTime)
 * @return always 0
 */
bool cFEStateLobbyMenu::onGainTransition(int reset)
{
    if (reset != 0) {
        publishPresence();
        mbRoomChanged = 0;
        this->rebuildChannelLists();
        this->updatePlayerScrollArrows();
        this->selectChannelRoom(mpChannelPair[0]);
    } else if (mbRoomChanged != 0) {
        this->rebuildChannelLists();
        int cur = miSelectedChannel;
        if (cur < 4) {
            cUIListBox* list = mpChannelList[cur];
            int n = list->mNumEntries;
            if (miSelectedRoom >= n) {
                miSelectedRoom = n - 1;
            }
            list->setCurrentEntryByIndex((unsigned char)miSelectedRoom);
        }
        cUIMenu_setSelectedByIndex(mpMenuRoomMenus, miSelectedChannel);
        this->selectChannelRoom(mpChannelPair[miSelectedChannel]);
        this->updatePlayerScrollArrows();
        showChannelArrow(mpChannelPair[miSelectedChannel]);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Runs one frame of the lobby screen: only the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateLobbyMenu::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void cUIMenu_setInputMap(void* self, int a1);
extern "C" void cUIMenu_setScrollableMenu(void* self, unsigned char a1);
extern char str_MenuRoomMenus[];
extern char str_MenuPlayers[];
extern char str_TextVoiceChannel[];
extern char str_kT_231VoiceChannel[];
extern char str_3inroom[];
extern char str_TextCreateRoom[];
extern char str_PairBeginner[];
extern char str_PairVoice[];
extern char str_PairAdvanced[];
extern char str_PairExpert[];
extern char str_ArrowBeginner[];
extern char str_ArrowVoice[];
extern char str_ArrowAdvanced[];
extern char str_ArrowElite[];
extern char str_player_up[];
extern char str_player_down[];
extern char str_ListBoxBeginnerChannel[];
extern char str_ListBoxVoiceChannel[];
extern char str_ListBoxAdvancedChannel[];
extern char str_ListBoxExpertChannel[];
extern char str_LockBeginner[];
extern char str_LockVoice[];
extern char str_LockAdvanced[];
extern char str_LockElite[];
extern char str_TextPlayerpct_d[];

/**
 * Binds the lobby screen's widgets as the screen creates them.
 *
 * By hash name: "MenuRoomMenus", "MenuPlayers" (input map 1, scrollable, attribute bit 0x80 cleared and bit 0 set),
 * "TextVoiceChannel" (shows "kT_231VoiceChannel"), "3inroom", "TextCreateRoom" (id 4), the four channel pairs
 * ("PairBeginner" ..; ids 0-3), arrows ("ArrowBeginner" ..; only the first shown), "player up" / "player down",
 * channel list boxes ("ListBoxBeginnerChannel" ..; attribute bit 0 cleared) and locks ("LockBeginner" ..; hidden).
 * Any other widget named "TextPlayer%d" (0-9) goes to mpTextPlayer[i] with id i. The id is the widget's mMiscData
 * (+0x18).
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateLobbyMenu::onWidgetCreate(cUIThing* obj)
{
    char buf[16];
    int id = obj->mHashName;
    if (id == GetHashValue32(str_MenuRoomMenus)) {
        mpMenuRoomMenus = (cUIMenu*)obj;
    } else if (id == GetHashValue32(str_MenuPlayers)) {
        mpMenuPlayers = (cUIMenu*)obj;
        cUIMenu_setInputMap(obj, 1);
        mpMenuPlayers->setFocus(1);
        cUIMenu_setScrollableMenu(mpMenuPlayers, 1);
        mpMenuPlayers->mAttr.mWrap = false;
        mpMenuPlayers->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    } else if (id == GetHashValue32(str_TextVoiceChannel)) {
        cUIText_setUnicodeStringByID((cUIText*)obj, GetHashValue32(str_kT_231VoiceChannel));
    } else if (id == GetHashValue32(str_3inroom)) {
        mpText3InRoom = (cUIText*)obj;
    } else if (id == GetHashValue32(str_TextCreateRoom)) {
        mpTextCreateRoom = (cUIText*)obj;
        obj->mMiscData = 4;
    } else if (id == GetHashValue32(str_PairBeginner)) {
        mpChannelPair[0] = obj;
        obj->mMiscData = 0;
    } else if (id == GetHashValue32(str_PairVoice)) {
        mpChannelPair[1] = obj;
        obj->mMiscData = 1;
    } else if (id == GetHashValue32(str_PairAdvanced)) {
        mpChannelPair[2] = obj;
        obj->mMiscData = 2;
    } else if (id == GetHashValue32(str_PairExpert)) {
        mpChannelPair[3] = obj;
        obj->mMiscData = 3;
    } else if (id == GetHashValue32(str_ArrowBeginner)) {
        mpChannelArrow[0] = obj;
        obj->setVisible(1);
    } else if (id == GetHashValue32(str_ArrowVoice)) {
        mpChannelArrow[1] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32(str_ArrowAdvanced)) {
        mpChannelArrow[2] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32(str_ArrowElite)) {
        mpChannelArrow[3] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32(str_player_up)) {
        mpPlayerUp = obj;
    } else if (id == GetHashValue32(str_player_down)) {
        mpPlayerDown = obj;
    } else if (id == GetHashValue32(str_ListBoxBeginnerChannel)) {
        mpChannelList[0] = (cUIListBox*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    } else if (id == GetHashValue32(str_ListBoxVoiceChannel)) {
        mpChannelList[1] = (cUIListBox*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    } else if (id == GetHashValue32(str_ListBoxAdvancedChannel)) {
        mpChannelList[2] = (cUIListBox*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    } else if (id == GetHashValue32(str_ListBoxExpertChannel)) {
        mpChannelList[3] = (cUIListBox*)obj;
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    } else if (id == GetHashValue32(str_LockBeginner)) {
        mpChannelLock[0] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32(str_LockVoice)) {
        mpChannelLock[1] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32(str_LockAdvanced)) {
        mpChannelLock[2] = obj;
        obj->setVisible(0);
    } else if (id == GetHashValue32(str_LockElite)) {
        mpChannelLock[3] = obj;
        obj->setVisible(0);
    } else {
        void** playerTextSlot = (void**)(&mpTextPlayer[0]);
        int i;
        for (i = 0; ; playerTextSlot++, i++) {
            if (i >= 10) {
                return;
            }
            sprintf(buf, str_TextPlayerpct_d, i);
            if (id == GetHashValue32(buf)) {
                break;
            }
        }
        *playerTextSlot = obj;
        obj->mMiscData = i;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_onWidgetEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cFEStateNetCreateRoomPopup_cFEStateNetCreateRoomPopup_D1B8(void* mem, cUIEngine* a1,
        void* owner) __asm__("cFEStateNetCreateRoomPopup_cFEStateNetCreateRoomPopup");
extern "C" int cUIListBox_getCurrentEntryData_D1B8(void* item) __asm__("cUIListBox_getCurrentEntryData");
extern "C" void cFEStateLobbyMenu_joinRoomById_D1B8(void* self, int id, int a2) __asm__("cFEStateLobbyMenu_joinRoomById");
extern "C" void cFEStateLobbyMenu_handleKeyboardText_D1B8(void* self) __asm__("cFEStateLobbyMenu_handleKeyboardText");
extern "C" int LobbyMan_isRoomLocked_D1B8(void* self, int id) __asm__("LobbyMan_isRoomLocked");
extern "C" void LobbyMan_peekRoom_D1B8(void* self, int id) __asm__("LobbyMan_peekRoom");
extern char str_cFEStateNetCreateRoomPopup[];

/**
 * Handles the lobby's widget events: room selection, create room, entering a room, channel changes and back.
 *
 * kONCHANGE on channel list i stores its row in miChannelRow[i], resets miFirstPlayer, makes the row's id miRoomId,
 * shows lock i from LobbyMan_isRoomLocked(LobbyMan, id) and asks LobbyMan for the room (LobbyMan_peekRoom). kONNEXT on
 * "TextCreateRoom" pushes a cFEStateNetCreateRoomPopup (id 0x823); on channel pair i it enters that list's selected
 * room (cFEStateLobbyMenu_joinRoomById) when its id is not -1. kONPREV returns to cFEStateOnlineMainMenu; kONOPTION sets mbRoomChanged
 * with the RoomMenus channel (its selected item's mMiscData) and that channel list's row; kONMISC calls cFEStateNet_openMessenger
 * unless mAttrState bits 1-2 are set; kONKEYBOARDEND cFEStateLobbyMenu_handleKeyboardText; the rest go to the cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateLobbyMenu::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONCHANGE:
        for (int i = 0; i < 4; i++) {
            if (pWidget == mpChannelList[i]) {
                miChannelRow[i] = ((cUIListBox*)pWidget)->mCurrentEntry;
                miFirstPlayer = 0;
                int id = cUIListBox_getCurrentEntryData_D1B8(pWidget);
                miRoomId = id;
                int lockState = LobbyMan_isRoomLocked_D1B8(LobbyMan_mLobbyMan, id);
                cUIThing* lockIcon = mpChannelLock[i];
                lockIcon->setVisible(lockState);
                LobbyMan_peekRoom_D1B8(LobbyMan_mLobbyMan, miRoomId);
                return;
            }
        }
        break;
    case cUIState::kONNEXT: {
        cUIListBox* item = 0;
        if (pWidget == mpTextCreateRoom) {
            cScreenPopup* popup = (cScreenPopup*)cFEStateNetCreateRoomPopup_cFEStateNetCreateRoomPopup_D1B8(
                    cMemMan_alloc(1768, str_cFEStateNetCreateRoomPopup, 0, 0), mpEngine, this);
            popup->miMiscData = 2083;
            cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, popup);
        }
        for (int i = 0; i < 4; i++) {
            if (pWidget == mpChannelPair[i]) {
                item = mpChannelList[i];
                break;
            }
        }
        if (item == 0) {
            break;
        }
        if (cUIListBox_getCurrentEntryData_D1B8(item) == -1) {
            break;
        }
        cFEStateLobbyMenu_joinRoomById_D1B8(this, cUIListBox_getCurrentEntryData_D1B8(item), 0);
        break;
    }
    case cUIState::kONPREV:
        cFEStateNet_pushState(this, cFEStateOnlineMainMenu_cFEStateOnlineMainMenu((cFEStateNet*)cMemMan_alloc(1744,
                str_cFEStateOnlineMainMenu, 0, 0), mpEngine));
        break;
    case cUIState::kONOPTION: {
        mbRoomChanged = 1;
        int n = mpMenuRoomMenus->mpSelected->mMiscData;
        miSelectedChannel = n;
        if (n < 4) {
            miSelectedRoom = mpChannelList[n]->mCurrentEntry;
        }
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
    case cUIState::kONMISC:
        if ((mAttrState & 6) == 0) {
            this->openMessenger();
        }
        break;
    case cUIState::kONKEYBOARDEND:
        cFEStateLobbyMenu_handleKeyboardText_D1B8(this);
        break;
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_handleKeyboardText);
#ifdef SKIP_ASM
extern "C" void cFEStateLobbyMenu_joinRoomByName(cFEStateLobbyMenu* self, const char* a1, void* a2);

/**
 * Enters the pending password-protected room once the password keyboard closes.
 *
 * Acts only when the keyboard popup's miMiscData (mpKeyboard + 0x18) is 8, the id cFEStateLobbyMenu_onRoomPasswordPopupEvent opens it with: then
 * calls cFEStateLobbyMenu_joinRoomByName with mszRoomName and the typed text (mpKeyboard + 0x74). cFEStateLobbyMenu_onWidgetEvent calls it
 * on event 13 (keyboard done).
 */
void cFEStateLobbyMenu::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    if (keyboard->miMiscData == 8) {
        joinRoomByName(mszRoomName.Str, keyboard->mszEditString);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_joinRoomById);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int strlen(const char* s);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void LobbyMan_joinRoomAt(void* self, int a1, const char* a2);
extern "C" const char* LobbyMan_getRoomNameAt(void* self, int a1);
extern char str_kT_POPUP231EnteringRoom[];

struct sFEObj_001BD460 {
    char pad0[0x770];
    int f770;           // 0x770
    char pad774[0xB80 - 0x774];
    char fB80[4];       // 0xB80 (string object)
};

/**
 * Shows the "entering room" popup and asks the lobby server to join a room by id.
 *
 * The buttonless popup says "kT_POPUP231EnteringRoom" (miMiscData 0x829, mbReceivePrev 0). With no password (@p str
 * null or empty) it clears mbRoomHasPassword and calls LobbyMan_joinRoomAt(LobbyMan, roomId, 0); otherwise it sets
 * mbRoomHasPassword and passes the password. mszRoomName is then set to the room's name from LobbyMan_getRoomNameAt.
 *
 * @param roomId  the room's id in LobbyMan's room list
 * @param str  the room password, or null / empty for none
 */
void cFEStateLobbyMenu::joinRoomById(int roomId, const char* str)
{
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    popup->info.meType = 0;
    popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP231EnteringRoom);
    popup->info.mbReceivePrev = 0;
    popup->info.mtMessage.eType = 3;
    popup->info.miMiscData = 2089;
    this->showPopup(popup);
    if (str == 0 || strlen(str) == 0) {
        mbRoomHasPassword = 0;
        LobbyMan_joinRoomAt(LobbyMan_mLobbyMan, roomId, 0);
    } else {
        mbRoomHasPassword = 1;
        LobbyMan_joinRoomAt(LobbyMan_mLobbyMan, roomId, str);
    }
    cBXString* roomName = &mszRoomName;
    cBXString_operatorE1(roomName, LobbyMan_getRoomNameAt(LobbyMan_mLobbyMan, roomId));
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_joinRoomByName);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int strlen(const char* s);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void LobbyMan_joinRoom(void* self, const char* name, const char* str);
extern char str_kT_POPUP231EnteringRoom[];


/**
 * Shows the "entering room" popup and asks the lobby server to join a room by name.
 *
 * Like cFEStateLobbyMenu_joinRoomById, but the room is given by name: LobbyMan_joinRoom(LobbyMan, name, password or 0), with
 * mbRoomHasPassword set when a non-empty password is passed. mszRoomName is set to the name.
 *
 * @param roomName  the room's name
 * @param password  the room password, or null / empty for none
 */
void cFEStateLobbyMenu::joinRoomByName(const char* roomName, void* password)
{
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    popup->info.meType = 0;
    popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP231EnteringRoom);
    popup->info.mbReceivePrev = 0;
    popup->info.mtMessage.eType = 3;
    popup->info.miMiscData = 2089;
    this->showPopup(popup);
    if (password == 0 || strlen((const char*)password) == 0) {
        mbRoomHasPassword = 0;
        LobbyMan_joinRoom(LobbyMan_mLobbyMan, roomName, 0);
    } else {
        mbRoomHasPassword = 1;
        LobbyMan_joinRoom(LobbyMan_mLobbyMan, roomName, (const char*)password);
    }
    cBXString_operatorE1(&mszRoomName, roomName);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_createRoom);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int strlen(const char* s);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void LobbyMan_createRoom(void* self, char* a1, const char* a2, const char* a3);
extern char str_kT_POPUP231UniqueRoom[];
extern char str_kT_BTNOK[];
extern char str_kT_POPUP231SubmittingCreateRoom[];

/**
 * Asks the lobby server to create a room, or reports that the room name is empty.
 *
 * An empty name shows "kT_POPUP231UniqueRoom" with one "kT_BTNOK" option (miMiscData 0x824). Otherwise a buttonless
 * "kT_POPUP231SubmittingCreateRoom" popup (miMiscData 0x828, mbReceivePrev 0) is shown and LobbyMan_createRoom sends the
 * 'room' request with the channel name, the room name and the password (0 when empty). Called by cFEStateLobbyMenu_onCreateRoomPopupEvent with the
 * create-room popup's mszRoomName, mszChannelName and mszPassword.
 *
 * @param namePtr  the room name
 * @param channelName  the channel name, passed to LobbyMan_createRoom first
 * @param extraPtr  the password; empty means none
 */
void cFEStateLobbyMenu::createRoom(const char* namePtr, char* channelName, const char* extraPtr)
{
    const char* name = namePtr;
    const char* extra = extraPtr;
    if (strlen(name) == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP231UniqueRoom);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2084;
        this->showPopup(popup);
    } else {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 0;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP231SubmittingCreateRoom);
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2088;
        popup->info.mbReceivePrev = 0;
        this->showPopup(popup);
        LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
        LobbyMan_createRoom(lobbyMan, channelName, name, strlen(extra) != 0 ? extra : 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_onNetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
// PORT: cFEStateLobbyMenu_redrawPlayerList is defined as (self) in this unit, but this caller passes a second arg.
void cFEStateLobbyMenu_redrawPlayerList_BD738(void* self, int a1) __asm__("cFEStateLobbyMenu_redrawPlayerList");
extern "C" const char* cUIListBox_getCurrentAsciiText(void* a);
extern "C" void cFEStateLobbyMenu_rebuildChannelLists(cFEStateLobbyMenu* self);
struct sFEObj_001B1F88;
extern "C" cFEStateChatRoom* cFEStateChatRoom_cFEStateChatRoom(cFEStateChatRoom* mem, cUIEngine* a1);
extern "C" void cFEStateLobbyMenu_handleErrorEvent(cFEStateLobbyMenu* self, int a1, void* a2);
extern const char str_cFEStateChatRoom[];

/**
 * Handles the lobby events of the lobby menu (cFEStateLobbyMenu's vtable slot 31).
 *
 * 0xE0 calls cFEStateLobbyMenu_redrawPlayerList with miRoomId. 0xDF sets miSelectedChannel from the selected row of mpMenuRoomMenus and, for
 * a channel below 4, copies that channel list's current text into mszChannelName, then refreshes the lists
 * (cFEStateLobbyMenu_rebuildChannelLists, cFEStateLobbyMenu_restoreChannelSelections). 0xDC and 0xE4 switch to a new cFEStateChatRoom (cMemMan_alloc 0x73C, cFEStateNet_pushState).
 * kNetEvent_Error (a lobby error reply) goes to cFEStateLobbyMenu_handleErrorEvent. Any other id returns cFEStateNet_onNetEvent's result.
 *
 * @param msgId  the net event id
 * @param data  the event's message
 * @return 0 for the handled ids, else cFEStateNet_onNetEvent's result
 */
int cFEStateLobbyMenu::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    case 0xE0:
        cFEStateLobbyMenu_redrawPlayerList_BD738(((char*)this), miRoomId);
        break;
    case kNetEvent_RoomListUpdate: {
        int n = mpMenuRoomMenus->mpSelected->mMiscData;
        miSelectedChannel = n;
        if (n < 4) {
            cBXString_operatorE1(&mszChannelName, cUIListBox_getCurrentAsciiText(mpChannelList[n]));
        }
        rebuildChannelLists();
        restoreChannelSelections();
        break;
    }
    case kNetEvent_RoomSelected: case 228:
        cFEStateNet_pushState(((char*)this), cFEStateChatRoom_cFEStateChatRoom((cFEStateChatRoom*)cMemMan_alloc(1852,
                str_cFEStateChatRoom, 0, 0), mpEngine));
        break;
    case kNetEvent_Error:
        handleErrorEvent(msgId, data);
        break;
    default:
        return cFEStateNet::onNetEvent(msgId, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_handleErrorEvent);
#ifdef SKIP_ASM
extern "C" void cFEStateLobbyMenu_handleCreateRoomError(cFEStateLobbyMenu* self, void* a2);
extern "C" void cFEStateLobbyMenu_handleJoinRoomError(cFEStateLobbyMenu* self, void* a2);

/**
 * Routes a lobby error reply (event 258) by the popup that is waiting for it.
 *
 * When mAttrState has bit 1 or 2 set and the open popup's miMiscData is 0x828 (creating a room) it calls cFEStateLobbyMenu_handleCreateRoomError;
 * for 0x829 (entering a room) cFEStateLobbyMenu_handleJoinRoomError. In every other case the event goes to cFEStateNet_onNetEvent.
 *
 * @param msgId  the net event id (258)
 * @param data  the error message
 */
void cFEStateLobbyMenu::handleErrorEvent(int msgId, void* data)
{
    if (mAttrState & 6) {
        switch (mpPopup->miMiscData) {
        case 2088:
            handleCreateRoomError(data);
            break;
        case 2089:
            handleJoinRoomError(data);
            break;
        default:
            cFEStateNet::onNetEvent(msgId, data);
            break;
        }
    } else {
        cFEStateNet::onNetEvent(msgId, data);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_handleJoinRoomError);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void sprintf1(void* str, int a1, char* buf);
extern char str_kT_BTNOK[];
extern char str_kT_POPUP231InvalidRoom[];
extern char str_kT_POPUP231RoomPassword[];
extern char str_kT_POPUP231EnterPassword[];
extern char str_kT_BTNCancel[];


/**
 * Handles the lobby's refusal to let the player into a room.
 *
 * Status 'full' or 'urom' shows "kT_POPUP231InvalidRoom" with one "kT_BTNOK" option (miMiscData 0x82B). Status 'pass'
 * (a password is needed), when none was given (mbRoomHasPassword 0), formats the localised "kT_POPUP231RoomPassword"
 * with mszRoomName into mustrPopupText (sprintf1; the string comes from SSXApp->FELocale's virtual slot 4) and shows it
 * as a unicode message with the options "kT_POPUP231EnterPassword" and "kT_BTNCancel" (miMiscData 0x82A). Every other
 * case, including a wrong password, goes to cFEStateNet_onNetEvent.
 *
 * @param msgPtr  the error event (an online_ErrorEvent)
 */
void cFEStateLobbyMenu::handleJoinRoomError(void* msgPtr)
{
    online_ErrorEvent* msg = (online_ErrorEvent*)msgPtr;
    switch ((unsigned int)msg->mError) {
    case kLobbyErr_full:
    case kLobbyErr_urom: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP231InvalidRoom);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miMiscData = 2091;
        this->showPopup(popup);
        break;
    }
    case kLobbyErr_pass:
        if (mbRoomHasPassword == 0) {
            char* buf = (char*)&mustrPopupText;
            char* name = mszRoomName.Str;
            cFELocale* obj = SSXApp->FELocale;
            sVEntry<int(void*, int)>* vt = (sVEntry<int(void*, int)>*)VPTR_OF(cUILocaleInterface, obj);
            sprintf1(buf, vt[4].fn(vthis(obj, vt[4]), GetHashValue32(str_kT_POPUP231RoomPassword)), name);
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.mtMessage.pustr = (const unsigned short*)buf;
            popup->info.meType = 2;
            popup->info.mtMessage.eType = 1;
            cPopupInfo* sub = &popup->info;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_POPUP231EnterPassword));
            sub->setPopupOptionNames2(1, GetHashValue32(str_kT_BTNCancel));
            popup->info.miMiscData = 2090;
            this->showPopup(popup);
        } else {
            cFEStateNet::onNetEvent(msg->mType, msg);
        }
        break;
    default:
        cFEStateNet::onNetEvent(msg->mType, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_handleCreateRoomError);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern char str_kT_POPUP231MaxRooms[];
extern char str_kT_POPUP231AlreadyExists[];
extern char str_kT_POPUPCMNProfanityRoom[];
extern char str_kT_BTNOK[];

/**
 * Handles the lobby's refusal to create a room.
 *
 * Status 'full' shows "kT_POPUP231MaxRooms" (miMiscData 0x825), 'dupl' "kT_POPUP231AlreadyExists" (0x826) and 'filt'
 * "kT_POPUPCMNProfanityRoom" (0x827), each with one "kT_BTNOK" option. Other codes go to cFEStateNet_onNetEvent.
 *
 * @param msgPtr  the error message (status code at +8)
 */
void cFEStateLobbyMenu::handleCreateRoomError(void* msgPtr)
{
    online_ErrorEvent* msg = (online_ErrorEvent*)((void*)msgPtr);
    switch ((unsigned int)msg->mError) {
    case kLobbyErr_full:
        {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP231MaxRooms);
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
            popup->info.miMiscData = 2085;
            this->showPopup(popup);
        }
        break;
    case kLobbyErr_dupl:
        {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP231AlreadyExists);
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
            popup->info.miMiscData = 2086;
            this->showPopup(popup);
        }
        break;
    case kLobbyErr_filt:
        {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUPCMNProfanityRoom);
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
            popup->info.miMiscData = 2087;
            this->showPopup(popup);
        }
        break;
    default:
        cFEStateNet::onNetEvent(msg->mType, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_onWidgetMenu);
#ifdef SKIP_ASM
extern "C" void cFEStateLobbyMenu_selectChannelRoom(cFEStateLobbyMenu* self, cUIThing* id);
// PORT: cFEStateLobbyMenu_redrawPlayerList is defined as (self) in this unit, but this caller passes a second arg.
void cFEStateLobbyMenu_redrawPlayerList_2(void* self, int a1) __asm__("cFEStateLobbyMenu_redrawPlayerList");

/**
 * Handles the lobby's menu events: a channel change in MenuRoomMenus and scrolling in MenuPlayers.
 *
 * kSCROLLCHANGE on MenuRoomMenus refreshes the player list and pair for its selected item (+0xA0) (cFEStateLobbyMenu_showChannelArrow,
 * cFEStateLobbyMenu_selectChannelRoom); kSCROLLUPDATE on MenuPlayers stores @p index as miFirstPlayer and redraws the players of miRoomId
 * (cFEStateLobbyMenu_redrawPlayerList).
 *
 * @param obj  the menu (On Tour pMenu)
 * @param msg  the menu event (On Tour Event)
 * @param index  the menu's new index (On Tour index): the first player row shown
 * @return always 0x101
 */
int cFEStateLobbyMenu::onWidgetMenu(cUIMenu* obj, unsigned int msg, unsigned int index)
{
    if (((void*)obj) == (void*)mpMenuRoomMenus) {
        if (msg == cUIMenu::kSCROLLCHANGE) {
            showChannelArrow(obj->mpSelected);
            this->selectChannelRoom(obj->mpSelected);
            return 257;
        }
        return 257;
    }
    if (((void*)obj) == (void*)mpMenuPlayers) {
        if (msg == cUIMenu::kSCROLLUPDATE) {
            miFirstPlayer = index;
            cFEStateLobbyMenu_redrawPlayerList_2(this, miRoomId);
            return 257;
        }
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_onWidgetPair);
#ifdef SKIP_ASM
#include "fakematch.h"

struct sListBox_BDCA0 {
    char pad0[0x318];
    unsigned char f318;
};

struct sState_BDCA0 {
    char pad0[0x708];
    sListBox_BDCA0* boxes[4];   // 0x708
    int ids[4];                 // 0x718
};

/**
 * Answers a pair widget's event on the lobby screen: always 0x101.
 *
 * For event 0 it looks for @p id among mpChannelPair[4] and reads that channel list's row count (+0x318) without
 * using it (a dead read kept by the FAKEMATCH spelling).
 *
 * @param self_  the lobby screen state (this)
 * @param id  the pair widget, as an int (On Tour pPair)
 * @param msg  the pair event (On Tour Event)
 * @return always 0x101
 */
// FAKEMATCH: do-while(0) wrapper around the if/else, per-function volatile view of the dead boxes[i]->f318 read, and
// FM_BARRIER() after it (the wrapper keeps loop.c from moving the found arm out of the loop, so jump2 cross-jumps the
// msg==1 return into it); plain form 42.05%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
extern "C" int cFEStateLobbyMenu_onWidgetPair(cFEStateLobbyMenu* self_, int id, int msg)
{
    sState_BDCA0* self = (sState_BDCA0*)self_;
    do {
        if (msg != 1) {
            if (msg == 0) {
                for (int i = 0; i < 4; i++) {
                    if (id == self->ids[i]) {
                        *(volatile unsigned char*)&self->boxes[i]->f318;
                        FM_BARRIER();
                        return 257;
                    }
                }
            }
        } else {
            return 257;
        }
    } while (0);
    return 257;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_onCreateRoomPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateLobbyMenu_createRoom(cFEStateLobbyMenu* self, const char* a1, char* a2, const char* a3);

/**
 * Popup handler for the 0x823 popup (cFEStateNetCreateRoomPopup): on done, creates the room it describes.
 *
 * Always runs the default handler cFEStateNet_onPopupEvent; on kONSCREENPOPUPOPTION0 it then calls cFEStateLobbyMenu_createRoom with
 * the popup's mszRoomName, mszChannelName and mszPassword (+0x6DC, +0x6E0, +0x6E4).
 *
 * @param popup  the create-room popup
 * @param event  the popup event
 */
void cFEStateLobbyMenu::onCreateRoomPopupEvent(cFEStateNetCreateRoomPopup* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet_onPopupEvent(this, popup, event);
        createRoom(popup->mszRoomName.Str, popup->mszChannelName.Str, popup->mszPassword.Str);
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_onRoomPasswordPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateNet_openKeyboardWithLabelID(cFEStateNet* self, void* a1, int a2, char* a3, int a4, int a5, int a6);
extern "C" void cKeyboardPopup_setIncludeKey(void* self, int i, int v, int mode);
extern char str_kT_POPUP231EnterPassword[];
extern char str_empty_d[];

/**
 * Popup handler for the 0x82A popup (room needs a password): on "enter password" opens the keyboard for it.
 *
 * On kONSCREENPOPUPOPTION0 it runs cFEStateNet_onPopupEvent and opens the keyboard (cFEStateNet_openKeyboardWithLabelID) titled
 * "kT_POPUP231EnterPassword", starting empty, keyboard id 8, at most 63 characters, with key 53 excluded from both key
 * sets (cKeyboardPopup_setIncludeKey). cFEStateLobbyMenu_handleKeyboardText picks up the result. Other events only run
 * cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateLobbyMenu::onRoomPasswordPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, cUIState::kONSCREENPOPUPOPTION0);
        this->openKeyboardWithLabelID(0, GetHashValue32(str_kT_POPUP231EnterPassword), str_empty_d, 0, 8,
                      0x3F);
        cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
    } else {
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_onPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateLobbyMenu_onCreateRoomPopupEvent(cFEStateLobbyMenu* self, cFEStateNetCreateRoomPopup* a1, int a2);
extern "C" void cFEStateLobbyMenu_onRoomPasswordPopupEvent(cFEStateLobbyMenu* self, cUIState* a1, int a2);

/**
 * Hands a popup's event on the lobby screen to the handler for that popup's message id.
 *
 * The id is the popup's miMiscData (+0x18): 0x823 (the create-room popup) cFEStateLobbyMenu_onCreateRoomPopupEvent, 0x82A cFEStateLobbyMenu_onRoomPasswordPopupEvent; any
 * other the cFEStateNet handler (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateLobbyMenu::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2083:
        this->onCreateRoomPopupEvent((cFEStateNetCreateRoomPopup*)pPopup, Event);
        break;
    case 2090:
        this->onRoomPasswordPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP231MainLobby[];
extern char str_kT_HELP231LobbyMessage[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnToggleHighlight[];
extern char str_kT_HELP231ScrollUserList[];
extern char str_kT_HELP231EnterRoom[];
extern char str_kT_BTNEAMessenger[];
extern char str_kT_HELPCmnPrevious[];

/**
 * Fills the help popup for the lobby screen (cFEStateLobbyMenu's vtable slot 25).
 *
 * Sets 6 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP231MainLobby" (muiScreenName), one description line
 * "kT_HELP231LobbyMessage" (cFEStateNetHelpPopup_setDescription__FPvii) and the options "kT_HELPCmnChangeHighlight" (icon 3),
 * "kT_HELPCmnToggleHighlight" (4), "kT_HELP231ScrollUserList" (8), "kT_HELP231EnterRoom" (0), "kT_BTNEAMessenger" (2)
 * and "kT_HELPCmnPrevious" (1) via cFEStateNetHelpPopup_setOption__FPviii.
 *
 * @param popup  the help popup to fill
 */
void cFEStateLobbyMenu::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 6);
    popup->muiScreenName = GetHashValue32(str_kT_HELP231MainLobby);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP231LobbyMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnToggleHighlight), 4);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELP231ScrollUserList), 8);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELP231EnterRoom), 0);
    cFEStateNetHelpPopup_setOption(popup, 4, GetHashValue32(str_kT_BTNEAMessenger), 2);
    cFEStateNetHelpPopup_setOption(popup, 5, GetHashValue32(str_kT_HELPCmnPrevious), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_showChannelArrow);
#ifdef SKIP_ASM
extern "C" void cFEStateLobbyMenu_hideChannelArrows(cFEStateLobbyMenu* self);

/**
 * Shows the arrow of the channel whose pair widget matches @p id, after hiding all four.
 *
 * Calls cFEStateLobbyMenu_hideChannelArrows to hide the arrows, then finds @p id among the four channel pair widgets (mpChannelPair, +0x718)
 * and calls that channel's arrow (mpChannelArrow, +0x730) virtual slot 9 with 1.
 *
 * @param pair  a channel pair widget, as stored in mpChannelPair
 */
void cFEStateLobbyMenu::showChannelArrow(cUIThing* pair)
{
    hideChannelArrows();
    for (int i = 0; i < 4; i++) {
        if (pair == mpChannelPair[i]) {
            mpChannelArrow[i]->setVisible(1);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_hideChannelArrows);
#ifdef SKIP_ASM
/**
 * Hides the four channel arrows: calls setVisible (virtual slot 9) with 0 on each mpChannelArrow widget.
 */
void cFEStateLobbyMenu::hideChannelArrows()
{
    int i;
    for (i = 0; i < 4; i++) {
        mpChannelArrow[i]->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_restoreChannelSelections);
#ifdef SKIP_ASM
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);

/**
 * Re-applies each channel list's remembered selection, clamped to the list's length.
 *
 * For each of the four mpChannelList boxes, miChannelRow[i] is lowered to count - 1 when it is past the end (count is
 * the box's entry count byte at +0x318); when the box has entries, that row is made current. With an empty list the
 * unsigned row becomes 0xFFFFFFFF.
 */
void cFEStateLobbyMenu::restoreChannelSelections()
{
    for (unsigned int i = 0; i < 4; i++) {
        if (miChannelRow[i] >= mpChannelList[i]->mNumEntries) {
            miChannelRow[i] = mpChannelList[i]->mNumEntries - 1;
        }
        if (mpChannelList[i]->mNumEntries != 0) {
            cUIListBox_setCurrentEntryByIndex(mpChannelList[i], (unsigned char)miChannelRow[i]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_rebuildChannelLists);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* self, const char* text, int data);
// PORT: the data argument is an unsigned/handle value here (-1 as 0xFFFFFFFF)
extern "C" int cUIListBox_addEntryByStringID_u(void* box, int id, unsigned int a2) __asm__("cUIListBox_addEntryByStringID");
extern "C" int LobbyMan_getnumrooms(void* self);
extern "C" const char* LobbyMan_getRoomNameAt(void* self, int a1);
extern "C" int LobbyMan_isRoomLocked(void* self, int idx);
extern "C" void cUIListBox_deleteAllEntries(void* self);
extern "C" int strcmp(const char* a, const char* b);
extern const char* cFEStateLobbyMenu_eliteChannelName;
extern const char* cFEStateLobbyMenu_advancedChannelName;
extern const char* cFEStateLobbyMenu_intermediateChannelName;
extern const char* cFEStateLobbyMenu_beginnerChannelName;
extern char str_kT_231NoAvailableRooms[];

/**
 * Rebuilds the four channel room lists from LobbyMan's room list.
 *
 * Clears the four mpChannelList boxes (cUIListBox_deleteAllEntries). For each of LobbyMan's rooms (count LobbyMan_getnumrooms, name
 * LobbyMan_getRoomNameAt) the name is split at its last '.': the part before it picks the channel by comparing (strcmp)
 * with cFEStateLobbyMenu_beginnerChannelName (list 0, beginner), cFEStateLobbyMenu_intermediateChannelName (1, voice), cFEStateLobbyMenu_advancedChannelName (2, advanced) and cFEStateLobbyMenu_eliteChannelName (3, expert); rooms
 * matching none are skipped. The part after the dot is added to that list with the room index as data, and the list's
 * virtual slot 8 is called with 0. A channel with no rooms gets one "kT_231NoAvailableRooms" entry (data -1) and slot 8
 * with 1. Finally cFEStateLobbyMenu_restoreChannelSelections restores the selections. Likely bug (retail too): the per-channel counters are never
 * initialised, and the "first room of the channel" test that sets the channel's lock icon (mpChannelLock slot 9 with
 * LobbyMan_isRoomLocked's result) runs after the increment, so both it and the "no rooms" test depend on stack garbage.
 */
void cFEStateLobbyMenu::rebuildChannelLists()
{
    LobbyMan* mgr = LobbyMan_mLobbyMan;
    cUIThing** lists = (cUIThing**)(&mpChannelList[0]);
    int n = LobbyMan_getnumrooms(mgr);
    cBXString name;
    cBXString base;
    cBXString ext;
    int counts[4];
    for (int k = 0; k < 4; k++) {
        cUIListBox_deleteAllEntries(lists[k]);
    }
    for (int i = 0; i < n; i++) {
        name = LobbyMan_getRoomNameAt(mgr, i);
        int dot = name.find('.', 0);
        base = name.left(dot);
        int len = name.getData()->DataLength - 1;
        ext = name.right(len - dot);
        cUIThing* list;
        int type;
        if (strcmp(base.Str, cFEStateLobbyMenu_beginnerChannelName) == 0) {
            type = 0;
            list = (cUIThing*)mpChannelList[0];
            counts[0]++;
        } else if (strcmp(base.Str, cFEStateLobbyMenu_intermediateChannelName) == 0) {
            type = 1;
            list = (cUIThing*)mpChannelList[1];
            counts[1]++;
        } else if (strcmp(base.Str, cFEStateLobbyMenu_advancedChannelName) == 0) {
            type = 2;
            list = (cUIThing*)mpChannelList[2];
            counts[2]++;
        } else if (strcmp(base.Str, cFEStateLobbyMenu_eliteChannelName) == 0) {
            type = 3;
            list = (cUIThing*)mpChannelList[3];
            counts[3]++;
        } else {
            continue;
        }
        if (counts[type] == 0) {
            int on = LobbyMan_isRoomLocked(LobbyMan_mLobbyMan, i);
            ((cUIThing*)mpChannelLock[type])->setVisible(on);
        }
        cUIListBox_addEntryByAsciiString(list, ext.Str, i);
        list->setStatic(0);
    }
    for (int k = 0; k < 4; k++) {
        if (counts[k] == 0) {
            cUIListBox_addEntryByStringID_u(lists[k], GetHashValue32(str_kT_231NoAvailableRooms), 0xFFFFFFFF);
            lists[k]->setStatic(1);
        }
    }
    restoreChannelSelections();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_selectChannelRoom);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" int cUIListBox_getCurrentEntryData(void* a);
extern "C" int LobbyMan_isRoomLocked(void* self, int idx);
extern "C" void LobbyMan_peekRoom(void* self, int idx);
// PORT: cFEStateLobbyMenu_redrawPlayerList is defined as (self) in this unit, but this caller passes a second arg.
void cFEStateLobbyMenu_redrawPlayerList_2(void* self, int a1) __asm__("cFEStateLobbyMenu_redrawPlayerList");
extern "C" void sprintf1(void* str, int a1, char* buf);
extern "C" void cUIText_setUnicodeString(cUIText* text, char* str);
extern char str_kT_231PlayersInRoom[];

/**
 * Selects the room of the channel whose pair widget matches @p id and shows its players.
 *
 * For the matching channel with a non-empty list it reads the current entry's data (the room index), calls the
 * channel's lock icon (mpChannelLock) setVisible (slot 9) with LobbyMan_isRoomLocked for that room; every other channel's lock
 * icon gets setVisible(0). With a room found it stores it in miRoomId, zeroes miFirstPlayer, redraws the player list
 * (cFEStateLobbyMenu_redrawPlayerList) and selects the room in LobbyMan (LobbyMan_peekRoom). Without one it writes the localised
 * "kT_231PlayersInRoom" (formatted with 0) into mpText3InRoom and passes -1 to both.
 *
 * @param id  a channel pair widget, as stored in mpChannelPair
 */
void cFEStateLobbyMenu::selectChannelRoom(cUIThing* id)
{
    int sel = -1;
    int i;
    for (i = 0; i < 4; i++) {
        if (id == mpChannelPair[i]) {
            cUIListBox* box = mpChannelList[i];
            if (box->mNumEntries != 0) {
                sel = cUIListBox_getCurrentEntryData(box);
                int on = LobbyMan_isRoomLocked(LobbyMan_mLobbyMan, sel);
                mpChannelLock[i]->setVisible(on);
            }
        } else {
            mpChannelLock[i]->setVisible(0);
        }
    }
    if (sel != -1) {
        miRoomId = sel;
        miFirstPlayer = 0;
        cFEStateLobbyMenu_redrawPlayerList_2(this, sel);
        LobbyMan_peekRoom(LobbyMan_mLobbyMan, sel);
    } else {
        char buf[80];
        cFELocale* feLocale = SSXApp->FELocale;
        sVEntry<int(void* self, int hash)>* vt = (sVEntry<int(void* self, int hash)>*)VPTR_OF(cUILocaleInterface, feLocale);
        void* obj = vthis(feLocale, vt[4]);
        sprintf1(buf, vt[4].fn(obj, GetHashValue32(str_kT_231PlayersInRoom)), 0);
        cUIText_setUnicodeString(mpText3InRoom, buf);
        cFEStateLobbyMenu_redrawPlayerList_2(this, -1);
        LobbyMan_peekRoom(LobbyMan_mLobbyMan, -1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_redrawPlayerList);
#ifdef SKIP_ASM
extern "C" void cFEStateLobbyMenu_fillPlayerRows(void*);
extern "C" void cFEStateLobbyMenu_updatePlayerScrollArrows(cFEStateLobbyMenu*);

/**
 * Redraws the lobby's player list and its scroll arrows: cFEStateLobbyMenu_fillPlayerRows then cFEStateLobbyMenu_updatePlayerScrollArrows.
 *
 * Callers pass a room index as a second argument, which reaches cFEStateLobbyMenu_fillPlayerRows untouched in a1 (it takes (self, room));
 * the C declaration has only self.
 */
void cFEStateLobbyMenu::redrawPlayerList()
{
    cFEStateLobbyMenu_fillPlayerRows(this);
    updatePlayerScrollArrows();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_fillPlayerRows);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" int LobbyMan_getNumUsers(void* self);
extern "C" const char* LobbyMan_getUserName(void* self, int idx, int a2);
extern "C" void sprintf1(void* str, int a1, char* buf);
extern "C" void cUIText_setUnicodeString(cUIText* text, char* str);
extern char str_kT_231PlayersInRoom[];

struct sVEntry_001BE540 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc1BE540(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001BE540* vt = (sVEntry_001BE540*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}

// PORT: the unit declares cFEStateLobbyMenu_fillPlayerRows(void*); the body takes (self, page) (cFEStateLobbyMenu_redrawPlayerList passes its a1 through)
extern "C" void cFEStateLobbyMenu_fillPlayerRows_2(cFEStateLobbyMenu* self, int page) __asm__("cFEStateLobbyMenu_fillPlayerRows");

/**
 * Fills the ten player rows of the lobby with the players of the selected room, from miFirstPlayer on.
 *
 * The real signature is (self, page) (cFEStateLobbyMenu_redrawPlayerList passes the room index through a1). With page != -1 it stores
 * LobbyMan's player count (LobbyMan_getNumUsers) in miNumPlayers, prints the localised "kT_231PlayersInRoom" with it into
 * mpText3InRoom, stores the count in mpMenuPlayers->mScrollItemNum and, for each row i, shows player miFirstPlayer + i
 * (name from LobbyMan_getUserName, the index in the text's mMiscData, setVisible(1), setStatic(0)) or hides the row
 * (setVisible(0), setStatic(1)) past the end. With page == -1 it sets miNumPlayers to 0 and hides all ten rows.
 *
 * @param page  the room index, or -1 for none
 */
void cFEStateLobbyMenu::fillPlayerRows(int page)
{
    int i;
    if (page != -1) {
        LobbyMan* mgr = LobbyMan_mLobbyMan;
        miNumPlayers = LobbyMan_getNumUsers(mgr);
        char buf[80];
        sprintf1_v(buf, Loc1BE540(str_kT_231PlayersInRoom), miNumPlayers);
        cUIText_setUnicodeString(mpText3InRoom, buf);
        unsigned char n = miNumPlayers;
        mpMenuPlayers->mScrollItemNum = n;
        for (i = 0; i < 10; i++) {
            int idx = miFirstPlayer + i;
            if (idx < miNumPlayers) {
                cUIText_setAsciiString(mpTextPlayer[i], LobbyMan_getUserName(mgr, idx, 0));
                mpTextPlayer[i]->mMiscData = idx;
                mpTextPlayer[i]->setVisible(1);
                mpTextPlayer[i]->setStatic(0);
            } else {
                mpTextPlayer[i]->setVisible(0);
                mpTextPlayer[i]->setStatic(1);
            }
        }
    } else {
        miNumPlayers = 0;
        for (int j = 0; j < 10; j++) {
            mpTextPlayer[j]->setVisible(0);
            mpTextPlayer[j]->setStatic(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLobbyMenu_updatePlayerScrollArrows);
#ifdef SKIP_ASM
/**
 * Shows or hides the lobby player list's scroll arrows.
 *
 * mpPlayerUp is shown (virtual slot 9 with 1) when miFirstPlayer > 0; mpPlayerDown when miFirstPlayer + 10 <
 * miNumPlayers.
 */
void cFEStateLobbyMenu::updatePlayerScrollArrows()
{
    if (miFirstPlayer == 0) {
        mpPlayerUp->setVisible(0);
    } else {
        mpPlayerUp->setVisible(1);
    }
    if (miFirstPlayer + 10 >= miNumPlayers) {
        mpPlayerDown->setVisible(0);
    } else {
        mpPlayerDown->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetCreateRoomPopup_cFEStateNetCreateRoomPopup);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the create-room popup state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with the engine and parent, stores the vtable, starts mszRoomName,
 * mszChannelName and mszPassword as the empty string (cBXString_EmptyString) and sets mHashName 0x47.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param pParentState  the parent state, the lobby (On Tour pParentState)
 */
cFEStateNetCreateRoomPopup::cFEStateNetCreateRoomPopup(cUIEngine* pEngine, cFEStateNet* pParentState)
    : cFEStateNet(pEngine, pParentState)
{
    mHashName = 71;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetCreateRoomPopup_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_232CreateRoomPopup[];
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);

/**
 * Creates and plays the "232CreateRoomPopup" screen.
 */
void cFEStateNetCreateRoomPopup::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_232CreateRoomPopup), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        screen = cUIScreen_playFrame(screen, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetCreateRoomPopup_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the create-room popup: just the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateNetCreateRoomPopup::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetCreateRoomPopup_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" int cUIListBox_addEntryByStringID(void* box, int id, int a2);
extern const char* cFEStateLobbyMenu_beginnerChannelName;
extern char str_LBChannelName[];
extern char str_EnterRoomName[];
extern char str_EnterPassword[];
extern char str_PairChannelName[];
extern char str_PairRoomName[];
extern char str_PairPassword[];
extern char str_TextDone[];
extern char str_kT_POPUP232Beginner[];
extern char str_kT_POPUP232Advanced[];
extern char str_kT_POPUP232Elite[];
extern char str_kT_POPUP232Voice[];
extern char str_empty_d[];

/**
 * Sets up the create-room widgets as the screen creates them.
 *
 * "LBChannelName" gets the channel entries Beginner (id 2), Advanced (1), Elite (0) and Voice (3), mszChannelName
 * starts as "Beginner" and the box is kept in mpLBChannelName. "EnterRoomName" and "EnterPassword" start empty and
 * become mpTextRoomName / mpTextPassword. Ids: "PairChannelName" 0, "PairRoomName" 1, "PairPassword" 2, "TextDone" 3.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateNetCreateRoomPopup::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    int id = text->mHashName;
    if (id == GetHashValue32(str_LBChannelName)) {
        cUIListBox_addEntryByStringID(text, GetHashValue32(str_kT_POPUP232Beginner), 2);
        cUIListBox_addEntryByStringID(text, GetHashValue32(str_kT_POPUP232Advanced), 1);
        cUIListBox_addEntryByStringID(text, GetHashValue32(str_kT_POPUP232Elite), 0);
        cUIListBox_addEntryByStringID(text, GetHashValue32(str_kT_POPUP232Voice), 3);
        cBXString_operatorE1(&mszChannelName, cFEStateLobbyMenu_beginnerChannelName);
        mpLBChannelName = (cUIListBox*)text;
    } else if (id == GetHashValue32(str_EnterRoomName)) {
        cUIText_setAsciiString(text, str_empty_d);
        mpTextRoomName = text;
    } else if (id == GetHashValue32(str_EnterPassword)) {
        cUIText_setAsciiString(text, str_empty_d);
        mpTextPassword = text;
    } else if (id == GetHashValue32(str_PairChannelName)) {
        text->mMiscData = 0;
    } else if (id == GetHashValue32(str_PairRoomName)) {
        text->mMiscData = 1;
    } else if (id == GetHashValue32(str_PairPassword)) {
        text->mMiscData = 2;
    } else if (id == GetHashValue32(str_TextDone)) {
        text->mMiscData = 3;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetCreateRoomPopup_onWidgetPair__FPv);
#ifdef SKIP_ASM
/**
 * Pair-widget events on the create-room popup: none are handled.
 *
 * @return always 0x101
 */
int cFEStateNetCreateRoomPopup::onWidgetPair(cUIPair*, unsigned int)
{
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetCreateRoomPopup_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" void* cBXString_operatorE1(void* self, const char* str);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_openKeyboardWithLabelID(cFEStateNet* self, void* a1, int a2, char* a3, int a4, int a5, int a6);
extern "C" bool cFEStateNetCreateRoomPopup_checkRoomName(cFEStateNetCreateRoomPopup* self);
extern "C" void cKeyboardPopup_setIncludeKey(void* self, int i, int v, int mode);
extern "C" int cUIListBox_getCurrentEntryData(void* a);
extern const char* cFEStateLobbyMenu_eliteChannelName;
extern const char* cFEStateLobbyMenu_advancedChannelName;
extern const char* cFEStateLobbyMenu_intermediateChannelName;
extern const char* cFEStateLobbyMenu_beginnerChannelName;
extern char str_kT_POPUP231NewRoom[];
extern char str_kT_POPUP231AddPassword[];

/**
 * Handles the create-room widgets: name and password entry, channel choice, done and back.
 *
 * kONNEXT by id: 1 opens the keyboard on the room name ("kT_POPUP231NewRoom", keyboard id 1, 8 characters), 2 on the
 * password ("kT_POPUP231AddPassword", id 2, 8 characters), 3 (done) tells the parent 0xF (slot 17) once cFEStateNetCreateRoomPopup_checkRoomName
 * accepts the form. kONPREV tells the parent kONSCREENPOPUPPREV. kONCHANGE on mpLBChannelName sets mszChannelName from
 * the entry id: 0 "Elite", 1 "Advanced", 2 "Beginner", 3 "Intermediate" (the entry labelled Voice). kONKEYBOARDEND
 * (keyboard done) stores the typed text in mszRoomName or mszPassword by the keyboard's id and shows it, then falls
 * through to the cFEStateNet handler like the other events.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateNetCreateRoomPopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* obj = pWidget;
    switch (msg) {
    case cUIState::kONNEXT:
        switch (obj->mMiscData) {
        case 1:
            this->openKeyboardWithLabelID(mpTextRoomName, GetHashValue32(str_kT_POPUP231NewRoom),
                    mszRoomName.Str, 0, 1, 8);
            cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
            break;
        case 2:
            this->openKeyboardWithLabelID(mpTextPassword, GetHashValue32(str_kT_POPUP231AddPassword),
                    mszPassword.Str, 0, 2, 8);
            cKeyboardPopup_setIncludeKey(mpKeyboard, 53, 0, 2);
            break;
        case 3:
            if (this->checkRoomName()) {
                mpParentState->onPopupEvent(this, 0xF);
            }
            break;
        }
        break;
    case cUIState::kONPREV:
        mpParentState->onPopupEvent(this, 20);
        break;
    case cUIState::kONCHANGE:
        if (obj == mpLBChannelName) {
            switch (cUIListBox_getCurrentEntryData(obj)) {
            case 0:
                cBXString_operatorE1(&mszChannelName, cFEStateLobbyMenu_eliteChannelName);
                break;
            case 1:
                cBXString_operatorE1(&mszChannelName, cFEStateLobbyMenu_advancedChannelName);
                break;
            case 2:
                cBXString_operatorE1(&mszChannelName, cFEStateLobbyMenu_beginnerChannelName);
                break;
            case 3:
                cBXString_operatorE1(&mszChannelName, cFEStateLobbyMenu_intermediateChannelName);
                break;
            }
        }
        break;
    case cUIState::kONKEYBOARDEND: {
        cKeyboardPopup* keyboard = mpKeyboard;
        switch (keyboard->miMiscData) {
        case 1:
            cBXString_operatorE1(&mszRoomName, keyboard->mszEditString);
            cUIText_setAsciiString(mpTextRoomName, mszRoomName.Str);
            break;
        case 2:
            cBXString_operatorE1(&mszPassword, keyboard->mszEditString);
            cUIText_setAsciiString(mpTextPassword, mszPassword.Str);
            break;
        }
    }
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetCreateRoomPopup_checkRoomName);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" int strlen(const char* s);
extern char str_kT_POPUP231UniqueRoom[];
extern char str_kT_BTNOK[];

/**
 * Checks that the create-room popup has a room name, showing an error popup when it is empty.
 *
 * An empty mszRoomName shows "kT_POPUP231UniqueRoom" with one "kT_BTNOK" option, miLayerOffset 3 and miMiscData 0x847.
 *
 * @return true when a name was entered, false after showing the popup
 */
bool cFEStateNetCreateRoomPopup::checkRoomName()
{
    if (strlen(mszRoomName.Str) == 0) {
        int three = 3;
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP231UniqueRoom);
        popup->info.mtMessage.eType = three;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
        popup->info.miLayerOffset = three;
        popup->info.miMiscData = 2119;
        this->showPopup(popup);
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetCreateRoomPopup_onNetEvent);
#ifdef SKIP_ASM
/**
 * Forwards a net event to the parent state: its handleEvent (slot 24) with both arguments.
 *
 * cFEStateNetCreateRoomPopup's vtable slot 31, so the lobby menu that owns the popup handles its net events.
 *
 * @param netEvent  the net event id
 * @param eventData  the event's data
 * @return the parent's result
 */
int cFEStateNetCreateRoomPopup::onNetEvent(int netEvent, void* eventData)
{
    return mpParentState->handleEvent(netEvent, eventData);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetCreateRoomPopup_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP232CreateRoom[];
extern char str_kT_HELP232CreateRoomMessage[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnToggleHighlight[];
extern char str_kT_HELPCmnSelectHighlight[];
extern char str_kT_HELPCmnPrevious[];

/**
 * Fills the help popup for the create-room popup (cFEStateNetCreateRoomPopup's vtable slot 25).
 *
 * Sets 4 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP232CreateRoom" (popup + 0x54), the description
 * "kT_HELP232CreateRoomMessage" and the options "Change", "Toggle", "Select highlight" and "Previous" with icons 3, 4,
 * 0, 1 (cFEStateNetHelpPopup_setOption__FPviii).
 *
 * @param popup  the help popup to fill
 */
void cFEStateNetCreateRoomPopup::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 4);
    popup->muiScreenName = GetHashValue32(str_kT_HELP232CreateRoom);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP232CreateRoomMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnToggleHighlight), 4);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELPCmnSelectHighlight), 0);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELPCmnPrevious), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLogin_cFEStateLogin);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the online login-type state (use, choose, create or delete an account).
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with no parent, stores mHashName 0x33 and cFEStateLogin_vtbl,
 * clears mpustrDisconnect and mNeedsLobby (net messages are not filtered here).
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateLogin::cFEStateLogin(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 51;
    mpustrDisconnect = 0;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", _$_13cFEStateLogin);
#ifdef SKIP_ASM
void cMemMan_free(void* p);

/**
 * Destroys the online login state: frees its disconnect message (mpustrDisconnect) when it has one; the cFEStateNet
 * part does the rest and frees it when asked.
 */
cFEStateLogin::~cFEStateLogin()
{
    if (mpustrDisconnect != 0) {
        cMemMan_free(mpustrDisconnect);
        mpustrDisconnect = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateLogin_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
void cFEStateNet_onCreateScreen(void* self);
extern char str_201login_type[];

/**
 * Creates and plays the "201login_type" screen, then runs the cFEStateNet hook (cFEStateNet_onCreateScreen).
 */
void cFEStateLogin::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, ((cFEStateNet*)this), GetHashValue32(str_201login_type), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    this->cFEStateNet::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLogin_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * cFEStateLogin's onUpdate (vtable slot 12): only runs cFEStateNet_onUpdate.
 */
void cFEStateLogin::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLogin_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" void cUIText_setUnicodeString(cUIText* text, char* str);
extern "C" int strlen(const char* s);
// PORT: usprintf is a varargs formatter (buf, fmt, ...); the unit declares a 3-arg view
extern "C" void usprintf_1BEF60(unsigned short* buf, const char* fmt, ...) __asm__("usprintf");
extern char str_pct_s_pct_S[];
extern char str_TextUseAccount[];
extern char str_kT_CMNUse[];
extern char str_1rectangle[];
extern char str_4rectangle[];
extern char str_TextCreateAccount[];
extern char str_TextExistingAccount[];
extern char str_TextDelectAccount[];
extern char str_kT_BTNDelete[];
extern char AccountData[];

struct sVEntry_001BEF60 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc_001BEF60(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001BEF60* vt = (sVEntry_001BEF60*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}

static inline int IsHash_001BEF60(int id, char* name) { return id == GetHashValue32(name); }


/**
 * Sets up the login-type widgets from the account saved on the memory card (AccountData).
 *
 * Ids (+0x18): "TextUseAccount" 0, "TextExistingAccount" 1, "TextCreateAccount" 2, "TextDelectAccount" 3 (sic).
 * "TextUseAccount" and "TextDelectAccount" read "kT_CMNUse" / "kT_BTNDelete" followed by the saved account name ("%s
 * %S"); with no saved name they are greyed (setUseStaticColour, setStatic) and hidden, as are "1rectangle" and
 * "4rectangle". The create and existing-account texts are always visible.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateLogin::onWidgetCreate(cUIThing* pWidget)
{
    unsigned short buf[64];
    if (IsHash_001BEF60(pWidget->mHashName, str_TextUseAccount)) {
        pWidget->mMiscData = 0;
        int locStr = Loc_001BEF60(str_kT_CMNUse);
        usprintf_1BEF60(buf, str_pct_s_pct_S, locStr, AccountData);
        cUIText_setUnicodeString((cUIText*)pWidget, (char*)buf);
        pWidget->setVisible(1);
        if (strlen(AccountData) == 0) {
            ((cUIText*)pWidget)->setUseStaticColour(1);
            pWidget->setStatic(1);
            pWidget->setVisible(0);
        }
    } else if (IsHash_001BEF60(pWidget->mHashName, str_1rectangle)) {
        if (strlen(AccountData) == 0) {
            pWidget->setVisible(0);
        } else {
            pWidget->setVisible(1);
        }
    } else if (IsHash_001BEF60(pWidget->mHashName, str_4rectangle)) {
        if (strlen(AccountData) == 0) {
            pWidget->setVisible(0);
        } else {
            pWidget->setVisible(1);
        }
    } else if (IsHash_001BEF60(pWidget->mHashName, str_TextCreateAccount)) {
        pWidget->mMiscData = 2;
        pWidget->setVisible(1);
    } else if (IsHash_001BEF60(pWidget->mHashName, str_TextExistingAccount)) {
        pWidget->mMiscData = 1;
        pWidget->setVisible(1);
    } else if (IsHash_001BEF60(pWidget->mHashName, str_TextDelectAccount)) {
        pWidget->mMiscData = 3;
        int locStr = Loc_001BEF60(str_kT_BTNDelete);
        usprintf_1BEF60(buf, str_pct_s_pct_S, locStr, AccountData);
        cUIText_setUnicodeString((cUIText*)pWidget, (char*)buf);
        pWidget->setVisible(1);
        if (strlen(AccountData) == 0) {
            ((cUIText*)pWidget)->setUseStaticColour(1);
            pWidget->setStatic(1);
            pWidget->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLogin_onNetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void* cFEStateSelectPersona_cFEStateSelectPersona(cFEStateSelectPersona* self, cUIEngine* a1);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void LobbyMan_authenticate(void* self);
extern const char str_cFEStateSelectPersona[];
extern char str_kT_POPUP201Verify[];
extern char str_kT_BTNCancel[];
extern char AccountData[];

/**
 * Handles the lobby events of the login screen (cFEStateLogin's vtable slot 31).
 *
 * 200 shows the "kT_POPUP201Verify" popup with a "kT_BTNCancel" option (miMiscData 0x80E). kNetEvent_LobbyConnect
 * (lobby connected) copies the account loaded from the memory card (AccountData: name, then the password at +0x11) into
 * LobbyMan + 0x48 / 0x4C and sends the login request LobbyMan_authenticate. kNetEvent_Authentication (logged in) switches to a
 * new cFEStateSelectPersona (cMemMan_alloc 0x6D8, cFEStateNet_pushState). Other ids return cFEStateNet_onNetEvent's result.
 *
 * @param id  the net event id
 * @param eventData  the event's data
 * @return 0 for the handled ids, else cFEStateNet_onNetEvent's result
 */
int cFEStateLogin::onNetEvent(int id, void* eventData)
{
    switch (id) {
    case 200: {
        cScreenPopup* verifyPopup = (cScreenPopup*)this->createPopup();
        verifyPopup->info.meType = 1;
        char* sub = (char*)&verifyPopup->info;
        verifyPopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP201Verify);
        verifyPopup->info.mtMessage.eType = 3;
        cPopupInfo_setPopupOptionNames2(sub, 0, GetHashValue32(str_kT_BTNCancel));
        verifyPopup->info.miMiscData = 2062;
        this->showPopup((cScreenPopup*)verifyPopup);
        break;
    }
    case kNetEvent_LobbyConnect: {
        char* names = AccountData;
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, names);
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, names + 0x11);
        LobbyMan_authenticate(LobbyMan_mLobbyMan);
        break;
    }
    case kNetEvent_Authentication:
        cFEStateNet_pushState(((cFEStateNet*)this),
                cFEStateSelectPersona_cFEStateSelectPersona((cFEStateSelectPersona*)cMemMan_alloc(1752,
                str_cFEStateSelectPersona, 0, 0), mpEngine));
        break;
    default:
        return cFEStateNet::onNetEvent(id, eventData);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLogin_onVerifyPopupEvent);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

static inline void* GetSession_001BF378()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Popup handler for the login's "verify" popup (cFEStateLogin's vtable slot 33): Cancel or back logs out.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it makes sure BuddyMan exists and is started (BuddyMan_createInstance,
 * BuddyMan_isLoggedIn, BuddyMan_reconnect), logs it out (BuddyMan_disconnect) and disconnects the lobby (LobbyMan_disconnect) before running
 * cFEStateNet_onPopupEvent; other events only run cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateLogin::onVerifyPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        BuddyMan_disconnect(GetSession_001BF378());
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
        cFEStateNet_onPopupEvent(this, popup, event);
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLogin_onAccountMemPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);
extern char str_TextUseAccount[];
extern char str_TextDelectAccount[];
extern char str_1rectangle[];
extern char str_4rectangle[];
extern char str_Menu0000[];

/**
 * Popup handler for the 0x82C popup (account memory card) of the login screen: after OK, refreshes the login menu.
 *
 * On kONSCREENPOPUPOPTION0 it runs cFEStateNet_onPopupEvent, then re-runs the state's onWidgetCreate (virtual slot 18)
 * on the widgets "TextUseAccount", "TextDelectAccount", "1rectangle" and "4rectangle" when present, and when
 * "Menu0000"'s selected item (mpSelected) has bit 5 (mStatic) set in its mAttr selects item 1 instead. Other events
 * only run cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param kind  the popup event
 */
void cFEStateLogin::onAccountMemPopupEvent(cUIState* popup, int kind)
{
    if (kind == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, cUIState::kONSCREENPOPUPOPTION0);
        {
            cUIThing* widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextUseAccount));
            if (widget) {
                onWidgetCreate(widget);
            }
        }
        {
            cUIThing* widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextDelectAccount));
            if (widget) {
                onWidgetCreate(widget);
            }
        }
        {
            cUIThing* widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_1rectangle));
            if (widget) {
                onWidgetCreate(widget);
            }
        }
        {
            cUIThing* widget = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_4rectangle));
            if (widget) {
                onWidgetCreate(widget);
            }
        }
        cUIMenu* menu = (cUIMenu*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Menu0000));
        if (((void*)menu)) {
            cUIThing* item = menu->mpSelected;
            if (item && item->mAttr.isStatic()) {
                cUIMenu_setSelectedByIndex(menu, 1);
            }
        }
    } else {
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, kind);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLogin_onNetConfigPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void* cFEStateNetConfig_cFEStateNetConfig(cFEStateNetConfig* mem, cUIEngine* a1);
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern "C" int* lobbyman_getConnMan();
extern "C" void cConnMan_disconnect(void* p, int a1);
extern const char str_cFEStateNetConfig[];

static inline void* GetSession_001BF5A8()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Popup handler for the login screen's 0x848 popup: option 1 leaves for the network configuration screen and logs off.
 *
 * On kONSCREENPOPUPOPTION0 it sets mLeavingOnline and switches to a new cFEStateNetConfig (cMemMan_alloc 0x91C,
 * cFEStateNet_pushState); when the switch is accepted it makes sure BuddyMan exists and is started, logs it out
 * (BuddyMan_disconnect), disconnects the lobby (LobbyMan_disconnect) and calls cConnMan_disconnect(lobbyman_getConnMan(), 0).
 * cFEStateNet_onPopupEvent is not run for kONSCREENPOPUPOPTION0. Every other event only runs cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param kind  the popup event
 */
void cFEStateLogin::onNetConfigPopupEvent(cUIState* popup, int kind)
{
    switch ((unsigned int)kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
        mLeavingOnline = 1;
        if (pushState((cUIState*)cFEStateNetConfig_cFEStateNetConfig(
                (cFEStateNetConfig*)cMemMan_alloc(2332, str_cFEStateNetConfig, 0, 0), mpEngine))) {
            BuddyMan_disconnect(GetSession_001BF5A8());
            LobbyMan_disconnect(LobbyMan_mLobbyMan);
            cConnMan_disconnect(lobbyman_getConnMan(), 0);
        }
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV:
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, kind);
        break;
    default:
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, kind);
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateLogin_onPopupEvent);
#ifdef SKIP_ASM

extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateLogin_onAccountMemPopupEvent(cFEStateLogin* self, cUIState* a1, int a2);
extern "C" void cFEStateLogin_onNetConfigPopupEvent(cFEStateLogin* self, cUIState* a1, int a2);

/**
 * Hands a popup's event on the login screen to the handler for that popup's id.
 *
 * 0x80E goes to onVerifyPopupEvent (its slot 33), 0x82C (account memory card) to cFEStateLogin_onAccountMemPopupEvent, 0x848 to cFEStateLogin_onNetConfigPopupEvent, any other to the
 * cFEStateNet handler (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateLogin::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case 2062:
        onVerifyPopupEvent(pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    case 2120:
        this->onNetConfigPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLogin_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int USTR_length(void* s);
extern "C" int strlen(const char* s);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
void cMemMan_free(void* p);
// PORT: operator_new__FUi really takes (size, tag, flags, d)
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void* cFEUseExistingAccount_cFEUseExistingAccount(cFEUseExistingAccount* self, cUIEngine* a1);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
extern "C" void* cFEStateCreateStep1_cFEStateCreateStep1(cFEStateCreateStep1* self, cUIEngine* a1, int a2);
extern "C" void* cFEStateOnlineAgreement_cFEStateOnlineAgreement(cFEStateOnlineAgreement* self, cUIEngine* a1);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void LobbyMan_connect(void* self, int a1);
extern "C" void sprintf2(void* dst, const char* fmt, int a, int b);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cFEUseExistingAccount[];
extern char str_cFEStateCreateStep1[];
extern char str_cFEStateNetAccountMem[];
extern char str_cFEStateOnlineAgreement[];
extern char str_kT_POPUPCMNDisconnecting[];
extern char str_kT_POPUPCMNDisconnect[];
extern char str_pct_s_pct_s[];
extern const char str_cFEStateLogin[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];

struct sVEntry_001BF758 {
    short delta;
    short index;
    int (*fn)(void*, int);
};

static inline int Loc1BF758(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    sVEntry_001BF758* vt = (sVEntry_001BF758*)VPTR_OF(cUILocaleInterface, obj);
    return vt[4].fn(vthis(obj, vt[4]), GetHashValue32(name));
}

/**
 * Handles the online login screen: logs in with the saved account, creates or links one, manages it on the card, or
 * offers to disconnect.
 *
 * A null widget is ignored. kONNEXT by the widget's id (+0x18): 0 copies SSXApp->UserName and Password into
 * LobbyMan_mLobbyMan's strings at +0x48 / +0x4C and calls LobbyMan_connect(LobbyMan_mLobbyMan, 0); 2 switches
 * (cFEStateNet_pushState) to a new cFEStateCreateStep1 (mode 1); 1 to a new cFEUseExistingAccount; 3 pushes a
 * cFEStateNetAccountMem popup (mode 3, miMiscData 0x82C). kONPREV (back) frees mpustrDisconnect and rebuilds it as
 * "kT_POPUPCMNDisconnecting" + "kT_POPUPCMNDisconnect" ("%s%s"), then asks it with yes / no (id 0x848, default
 * no); when the allocation fails the popup shows "kT_POPUPCMNDisconnect" by id instead. kONMISC switches to a new
 * cFEStateOnlineAgreement (miMiscData 18); the rest go to the cFEStateNet handler cFEStateNet_onWidgetEvent. The subclass vtable
 * cFEStateRelogin_vtbl uses this handler too.
 *
 * @param popup  the widget (On Tour pWidget; not a popup despite the name); null is ignored
 * @param kind  the widget event (On Tour Event)
 */
void cFEStateLogin::onWidgetEvent(cUIThing* popup, unsigned int kind)
{
    if (((void*)popup) == 0) {
        return;
    }
    switch (kind) {
    case cUIState::kONNEXT:
        switch (popup->mMiscData) {
        case 0:
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, SSXApp->UserName.Str);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, SSXApp->Password.Str);
            LobbyMan_connect(LobbyMan_mLobbyMan, 0);
            break;
        case 2:
            cFEStateNet_pushState(this, cFEStateCreateStep1_cFEStateCreateStep1((cFEStateCreateStep1*)cMemMan_alloc(1780,
                    str_cFEStateCreateStep1, 0, 0), mpEngine, 1));
            break;
        case 1:
            cFEStateNet_pushState(this, cFEUseExistingAccount_cFEUseExistingAccount((cFEUseExistingAccount*)cMemMan_alloc(1764,
                    str_cFEUseExistingAccount, 0, 0), mpEngine));
            break;
        case 3: {
            cUIState* newState = (cUIState*)cFEStateNetAccountMem_cFEStateNetAccountMem((cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine, this, 3, 0, 0);
            newState->miMiscData = 2092;
            cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, newState);
            break;
        }
        }
        break;
    case cUIState::kONPREV: {
        if (mpustrDisconnect != 0) {
            cMemMan_free(mpustrDisconnect);
            mpustrDisconnect = 0;
        }
        int bodyText = Loc1BF758(str_kT_POPUPCMNDisconnecting);
        char* title = str_kT_POPUPCMNDisconnect;
        int titleText = Loc1BF758(title);
        char* sep = str_pct_s_pct_s;
        int len = USTR_length((void*)bodyText) + USTR_length((void*)titleText) + strlen(sep) + 1;
        mpustrDisconnect = (unsigned short*)operator_new_tag(len * 2, str_cFEStateLogin, 0x100, 0);
        cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &newPopup->info;
        if (mpustrDisconnect != 0) {
            sprintf2(mpustrDisconnect, sep, bodyText, titleText);
            newPopup->info.mtMessage.pustr = (const unsigned short*)((void*)mpustrDisconnect);
            newPopup->info.mtMessage.eType = 1;
        } else {
            newPopup->info.mtMessage.ui = GetHashValue32(title);
            newPopup->info.mtMessage.eType = 3;
        }
        *(int*)sub = 2;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_CMNYes));
        sub->setPopupOptionNames2(1, GetHashValue32(str_kT_CMNNo));
        sub->miDefaultOption = 1;
        sub->miMiscData = 2120;
        this->showPopup((cScreenPopup*)newPopup);
        break;
    }
    case cUIState::kONMISC: {
        cUIState* newState = (cUIState*)cFEStateOnlineAgreement_cFEStateOnlineAgreement((cFEStateOnlineAgreement*)cMemMan_alloc(1756, str_cFEStateOnlineAgreement, 0x100, 0), mpEngine);
        newState->miMiscData = 18;
        cFEStateNet_pushState(this, newState);
        break;
    }
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateLogin_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP201SelectLoginType[];
extern char str_kT_HELP201SelectLoginTypeMessage[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnSelectHighlight[];
extern char str_kT_HELPCmnPrevious[];
extern char str_kT_HELPCmnMembershipAgreement[];

/**
 * Fills the help popup for the login-type screen (cFEStateLogin's vtable slot 25; a second vtable uses it too).
 *
 * Sets 4 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP201SelectLoginType" (popup + 0x54), the description
 * "kT_HELP201SelectLoginTypeMessage" and the options "Change highlight" (icon 3), "Select highlight" (0), "Previous"
 * (1) and "Membership agreement" (2) via cFEStateNetHelpPopup_setOption__FPviii.
 *
 * @param popup  the help popup to fill
 */
void cFEStateLogin::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 4);
    popup->muiScreenName = GetHashValue32(str_kT_HELP201SelectLoginType);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP201SelectLoginTypeMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnSelectHighlight), 0);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELPCmnPrevious), 1);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELPCmnMembershipAgreement), 2);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineMainMenu_cFEStateOnlineMainMenu);
#ifdef SKIP_ASM
/**
 * Constructs the online main-menu state: the cFEStateNet constructor with no parent, mHashName 0x3B and its vtable.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateOnlineMainMenu::cFEStateOnlineMainMenu(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 59;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineMainMenu_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cFEStateNet_showDisconnectPopup(cFEStateNet* self);
extern "C" void cGameComm_destroy();
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_SetFrontEndMusicMode(void* p, int a1);
extern char str_230online_main_menu[];

/**
 * Creates the "230online_main_menu" screen and tidies up any previous online session.
 *
 * Adds and plays the screen, opens the disconnected popup (cFEStateNet_showDisconnectPopup) when LobbyMan's mState is 0, calls
 * cGameComm_destroy when a cGameComm exists, and calls cSSXAudio_SetFrontEndMusicMode(cAudioInterface_bxAudio(), 1).
 */
void cFEStateOnlineMainMenu::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_230online_main_menu), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    if (LobbyMan_mLobbyMan->mState == 0) {
        showDisconnectPopup();
    }
    if (cGameComm_mGameComm != 0) {
        cGameComm_destroy();
    }
    cSSXAudio_SetFrontEndMusicMode(cAudioInterface_bxAudio(), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineMainMenu_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the state: just the cFEStateNet update.
 */
void cFEStateOnlineMainMenu::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineMainMenu_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_TextQuickMatchup[];
extern char str_TextLobby[];
extern char str_TextStats[];
extern char str_TextSetupCharacter[];
extern char str_TextOnlineAgreement[];
extern char str_TextLogoff[];

static inline int IsHash1BFCC0(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Numbers the online main-menu items as the screen creates them.
 *
 * Ids (+0x18): "TextSetupCharacter" 0, "TextQuickMatchup" 1, "TextLobby" 2, "TextStats" 3, "TextOnlineAgreement" 4,
 * "TextLogoff" 5.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateOnlineMainMenu::onWidgetCreate(cUIThing* obj)
{
    if (IsHash1BFCC0(obj->mHashName, str_TextQuickMatchup)) {
        obj->mMiscData = 1;
    } else if (IsHash1BFCC0(obj->mHashName, str_TextLobby)) {
        obj->mMiscData = 2;
    } else if (IsHash1BFCC0(obj->mHashName, str_TextStats)) {
        obj->mMiscData = 3;
    } else if (IsHash1BFCC0(obj->mHashName, str_TextSetupCharacter)) {
        obj->mMiscData = 0;
    } else if (IsHash1BFCC0(obj->mHashName, str_TextOnlineAgreement)) {
        obj->mMiscData = 4;
    } else if (IsHash1BFCC0(obj->mHashName, str_TextLogoff)) {
        obj->mMiscData = 5;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineMainMenu_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP230OnlineMainMenu[];
extern char str_kT_HELP230OnlineMainMenuMessage[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnSelectHighlight[];
extern char str_kT_BTNEAMessenger[];
extern char str_kT_HELP230ReturnToMainMenu[];

/**
 * Fills the help popup for the online main menu (a cFEStateNet vtable's slot 25).
 *
 * Sets 4 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP230OnlineMainMenu" (popup + 0x54), the description
 * "kT_HELP230OnlineMainMenuMessage" and the options "Change highlight" (icon 3), "Select highlight" (0),
 * "kT_BTNEAMessenger" (2) and "kT_HELP230ReturnToMainMenu" (1) via cFEStateNetHelpPopup_setOption__FPviii.
 *
 * @param popup  the help popup to fill
 */
void cFEStateOnlineMainMenu::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 4);
    popup->muiScreenName = GetHashValue32(str_kT_HELP230OnlineMainMenu);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP230OnlineMainMenuMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnSelectHighlight), 0);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_BTNEAMessenger), 2);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELP230ReturnToMainMenu), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineMainMenu_onWidgetEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cFEStateNetQuickPlayPopup_cFEStateNetQuickPlayPopup_FE70(void* mem, cUIEngine* a1,
        void* owner) __asm__("cFEStateNetQuickPlayPopup_cFEStateNetQuickPlayPopup");
extern "C" void* cFEStateLobbyMenu_cFEStateLobbyMenu_FE70(void* mem,
        cUIEngine* a1) __asm__("cFEStateLobbyMenu_cFEStateLobbyMenu");
extern "C" void* cFEStateStats_cFEStateStats_FE70(void* mem, cUIEngine* a1) __asm__("cFEStateStats_cFEStateStats");
extern "C" void* cFEStateNetSSXWorld_cFEStateNetSSXWorld_FE70(void* mem,
        cUIEngine* a1) __asm__("cFEStateNetSSXWorld_cFEStateNetSSXWorld");
extern char str_cFEStateNetQuickPlayPopup[];
extern char str_cFEStateStats[];
extern const char str_cFEStateNetSSXWorld[];
extern char str_kT_POPUP230WarningLeaving[];
extern char str_kT_POPUPCMNDisconnectServer[];

/**
 * Handles the online main menu: opens the chosen online screen, or asks before logging off or disconnecting.
 *
 * A null widget is ignored. kONNEXT by id: 1 sets cFEStateChallengePopup_raceSetup and pushes a cFEStateNetQuickPlayPopup (miMiscData
 * 0x82E); 2, 3 and 4 switch (cFEStateNet_pushState) to a new cFEStateLobbyMenu, cFEStateStats or cFEStateNetSSXWorld (the
 * last from "TextOnlineAgreement"); 0 switches to the state the engine's custom interface gives as the next one
 * (getNextState with 0), when any; 5 asks
 * "kT_POPUP230WarningLeaving" (OK / Cancel, id 0x82D). kONPREV asks "kT_POPUPCMNDisconnectServer" (yes / no, id
 * 0x846). kONMISC calls cFEStateNet_openMessenger unless mAttrState bits 1-2 are set; the rest go to the cFEStateNet handler. The
 * comment above it ("memory-card async state") is stale.
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param Event  the widget event (On Tour Event)
 */
void cFEStateOnlineMainMenu::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget == 0) {
        return;
    }
    switch (Event) {
    case cUIState::kONNEXT:
        switch ((unsigned int)pWidget->mMiscData) {
        case 1: {
            cFEStateChallengePopup_raceSetup = 1;
            cScreenPopup* popup = (cScreenPopup*)cFEStateNetQuickPlayPopup_cFEStateNetQuickPlayPopup_FE70(cMemMan_alloc(1844, str_cFEStateNetQuickPlayPopup, 0, 0), mpEngine, this);
            popup->miMiscData = 2094;
            cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, popup);
            break;
        }
        case 2:
            cFEStateNet_pushState(this, cFEStateLobbyMenu_cFEStateLobbyMenu_FE70(cMemMan_alloc(2948, str_cFEStateLobbyMenu, 0,
                    0), mpEngine));
            break;
        case 3:
            cFEStateNet_pushState(this, cFEStateStats_cFEStateStats_FE70(cMemMan_alloc(1776, str_cFEStateStats, 0, 0),
                    mpEngine));
            break;
        case 0: {
            cUIState* obj = mpEngine->mpCustom->getNextState(this, 0);
            if (obj == 0) {
                break;
            }
            cFEStateNet_pushState(this, obj);
            break;
        }
        case 4:
            cFEStateNet_pushState(this, cFEStateNetSSXWorld_cFEStateNetSSXWorld_FE70(cMemMan_alloc(1744,
                    str_cFEStateNetSSXWorld, 0, 0), mpEngine));
            break;
        case 5: {
            cScreenPopup* popup = (cScreenPopup*)createPopup();
            cPopupInfo* sub = &popup->info;
            popup->info.meType = 2;
            popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP230WarningLeaving);
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_BTNOK));
            sub->setPopupOptionNames2(1, GetHashValue32(str_kT_BTNCancel));
            popup->info.miMiscData = 2093;
            showPopup(popup);
            break;
        }
        }
        break;
    case cUIState::kONPREV: {
        cScreenPopup* popup = (cScreenPopup*)createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 2;
        popup->info.mtMessage.ui = GetHashValue32(str_kT_POPUPCMNDisconnectServer);
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_CMNYes));
        sub->setPopupOptionNames2(1, GetHashValue32(str_kT_CMNNo));
        popup->info.miMiscData = 2118;
        showPopup(popup);
        break;
    }
    case cUIState::kONMISC:
        if ((mAttrState & 6) == 0) {
            openMessenger();
        }
        break;
    default:
        cFEStateNet_onWidgetEvent(this, pWidget, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineMainMenu_onLogOffPopupEvent);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
// cFEStateNet_onPopupEvent returns void (its asm never sets $2); the unit declares it int
extern "C" void cFEStateNet_onPopupEvent_v(void* self, void* a1, int a2) __asm__("cFEStateNet_onPopupEvent");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateMainMenu_cFEStateMainMenu1(void* mem, cUIEngine* a1);
extern "C" int* lobbyman_getConnMan();
extern "C" void cConnMan_disconnect(void* p, int a1);
extern const char str_cFEStateMainMenu[];

static inline void* GetSession_001C0138()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Popup handler for the online main menu's 0x82D (log off) popup: option 1 returns to the offline main menu and logs
 * off.
 *
 * On kONSCREENPOPUPOPTION0 it runs cFEStateNet_onPopupEvent, sets mLeavingOnline and switches to a new cFEStateMainMenu
 * (cMemMan_alloc(0x58) + cFEStateMainMenu_cFEStateMainMenu1, handed to cFEStateNet_pushState); when the switch is accepted it
 * makes sure BuddyMan exists and is started, logs it out (BuddyMan_disconnect), disconnects the lobby (LobbyMan_disconnect) and
 * calls cConnMan_disconnect(lobbyman_getConnMan(), 0). Other events only run cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateOnlineMainMenu::onLogOffPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet_onPopupEvent_v(this, popup, cUIState::kONSCREENPOPUPOPTION0);
        mLeavingOnline = 1;
        if (pushState((cUIState*)cFEStateMainMenu_cFEStateMainMenu1(cMemMan_alloc(88, str_cFEStateMainMenu, 0, 0),
                mpEngine))) {
            BuddyMan_disconnect(GetSession_001C0138());
            LobbyMan_disconnect(LobbyMan_mLobbyMan);
            cConnMan_disconnect(lobbyman_getConnMan(), 0);
        }
    } else {
        cFEStateNet_onPopupEvent_v(this, popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNet_swallowFirstOptionPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

/**
 * Popup handler that swallows kONSCREENPOPUPOPTION0 (first option) and passes every other event to
 * cFEStateNet_onPopupEvent.
 *
 * Nothing in the source calls it directly.
 *
 * @param popup  the popup that sent the event
 * @param kind  the popup event
 */
void cFEStateNet::swallowFirstOptionPopupEvent(void* popup, int kind)
{
    if (kind != cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet_onPopupEvent(this, popup, kind);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineMainMenu_onDisconnectPopupEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_disconnect(void* self);
extern "C" void BuddyMan_deleteMessages(void* self);
void BuddyMan_clearConnectSettings(void* self);
// cFEStateNet_onPopupEvent returns void (its asm never sets $2); the unit declares it int
extern "C" void cFEStateNet_onPopupEvent_v(void* self, void* a1, int a2) __asm__("cFEStateNet_onPopupEvent");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateNetAccountMem_cFEStateNetAccountMem(cFEStateNetAccountMem* mem, cUIEngine* a1, void* owner,
        int a3, const char* a4, const char* a5);
extern "C" void cUIStateStack_pushPopup(void* list, void* item);
extern char str_cFEStateNetAccountMem[];

/**
 * Popup handler for the online main menu's 0x846 (disconnect) popup: option 1 shuts the online services down and opens
 * the account memory-card popup.
 *
 * On kONSCREENPOPUPOPTION0 it runs cFEStateNet_onPopupEvent, logs BuddyMan out (BuddyMan_disconnect), then calls
 * BuddyMan_deleteMessages and BuddyMan_clearConnectSettings on it, disconnects the lobby (LobbyMan_disconnect) and pushes a new cFEStateNetAccountMem
 * (mode 0, miMiscData 0x832) as a popup (cUIStateStack_pushPopup). BuddyMan is used without the null check other
 * handlers do. Other events only run cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateOnlineMainMenu::onDisconnectPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet_onPopupEvent_v(this, popup, cUIState::kONSCREENPOPUPOPTION0);
        BuddyMan_disconnect(BuddyMan_mBuddyMan);
        BuddyMan_deleteMessages(BuddyMan_mBuddyMan);
        BuddyMan_clearConnectSettings(BuddyMan_mBuddyMan);
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
        cFEStateNetAccountMem* accountMem = (cFEStateNetAccountMem*)cFEStateNetAccountMem_cFEStateNetAccountMem((cFEStateNetAccountMem*)cMemMan_alloc(2832, str_cFEStateNetAccountMem, 0, 0), mpEngine, this, 0, 0, 0);
        accountMem->miMiscData = 2098;
        cUIStateStack_pushPopup(&mpScreen->mpState->mpEngine->mStateStack, accountMem);
    } else {
        cFEStateNet_onPopupEvent_v(this, popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineMainMenu_onPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateOnlineMainMenu_onLogOffPopupEvent(cFEStateNet* self, cUIState* a1, int a2);
extern "C" void cFEStateOnlineMainMenu_onDisconnectPopupEvent(cFEStateNet* self, cUIState* a1, int a2);

/**
 * Hands a popup's event on the online main menu to the handler for that popup's id.
 *
 * 0x82D (log off) cFEStateOnlineMainMenu_onLogOffPopupEvent, 0x846 (disconnect) cFEStateOnlineMainMenu_onDisconnectPopupEvent, any other the cFEStateNet handler (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateOnlineMainMenu::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2093:
        cFEStateOnlineMainMenu_onLogOffPopupEvent((cFEStateNet*)this, pPopup, Event);
        break;
    case 2118:
        cFEStateOnlineMainMenu_onDisconnectPopupEvent((cFEStateNet*)this, pPopup, Event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineMainMenu_onNetEvent);
#ifdef SKIP_ASM
// PORT: unit declares cFEStateNet_onNetEvent with one arg; the handler passes (self, a1, a2) through
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect(cFEStateOnlineCharacterSelect* self,
        cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern const char str_cFEStateOnlineCharacterSelect[];

/**
 * Handles net events for a cFEStateNet vtable (slot 31): event 243 switches to the online character select.
 *
 * 243 switches to a new cFEStateOnlineCharacterSelect (cMemMan_alloc 0x6E4, cFEStateNet_pushState); 239 is ignored; anything
 * else returns cFEStateNet_onNetEvent's result.
 *
 * @param msgId  the net event id
 * @param data  the event's data
 * @return 0 for 243 and 239, else cFEStateNet_onNetEvent's result
 */
int cFEStateOnlineMainMenu::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    default:
        return cFEStateNet::onNetEvent(msgId, data);
    case 243:
        cFEStateNet_pushState(this,
                cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect((cFEStateOnlineCharacterSelect*)cMemMan_alloc(1764, str_cFEStateOnlineCharacterSelect, 0x100, 0), mpEngine));
        break;
    case 239:
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_cFEStateOnlineAgreement1);
#ifdef SKIP_ASM
/**
 * Constructs the online agreement (terms of service) state: runs the cFEStateNet constructor with @p engine and
 * @p parent, sets mHashName to 67, installs cFEStateOnlineAgreement_vtbl and clears mpTOSLines and miNextTOSLine.
 *
 * @param engine  the UI engine, passed on to the cFEStateNet constructor
 * @param parent  the parent state, passed on to the cFEStateNet constructor
 */
cFEStateOnlineAgreement::cFEStateOnlineAgreement(cUIEngine* engine, cUIState* parent) : cFEStateNet(engine, parent)
{
    mHashName = 67;
    mpTOSLines = 0;
    miNextTOSLine = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_cFEStateOnlineAgreement);
#ifdef SKIP_ASM
/**
 * Constructs the online terms-of-service state: cFEStateNet constructor with no parent, mHashName 0x43, its vtable.
 *
 * Also clears mpTOSLines and miNextTOSLine. Where it goes afterwards is decided by the miMiscData its creator sets.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateOnlineAgreement::cFEStateOnlineAgreement(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 67;
    mpTOSLines = 0;
    miNextTOSLine = (unsigned int)0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_cFEStateOnlineAgreement2);
#ifdef SKIP_ASM
/**
 * Constructs the online agreement state without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then clears
 * mpTOSLines and miNextTOSLine and installs cFEStateOnlineAgreement_vtbl (mHashName is not set).
 */
cFEStateOnlineAgreement::cFEStateOnlineAgreement() : cFEStateNet(0, 0)
{
    mpTOSLines = 0;
    miNextTOSLine = (unsigned int)0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void cFEStateOnlineAgreement_buildTOSLines(cFEStateOnlineAgreement* self);
extern char str_259Online_Agreement[];
extern char str_AgreementMenu[];

/**
 * Creates the "259Online_Agreement" screen and builds the terms-of-service line list.
 *
 * Adds the screen and, when it exists, plays it and fills mpTOSLines (cFEStateOnlineAgreement_buildTOSLines). Then sets
 * "AgreementMenu"'s mAttrMenu.mDisableDirSound; that lookup runs on mpScreen even when the screen could not be added.
 */
void cFEStateOnlineAgreement::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, ((cFEStateNet*)this), GetHashValue32(str_259Online_Agreement),
            0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
        this->buildTOSLines();
    }
    cUIMenu* menu = (cUIMenu*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_AgreementMenu));
    if (menu != 0) {
        menu->mAttrMenu.mDisableDirSound = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_buildTOSLines);
#ifdef SKIP_ASM
void cMemMan_free(void* p);
int GetHashValue32(char* str);
// PORT: operator_new__FUi really takes (size, tag, flags, d)
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern char str_cFEStateOnlineAgreement[];
extern char str_kT_TOSpct_03d[];
extern char str_kT_TOS115a[];
extern char str_kT_TOS117a[];
extern char str_kT_TOS117b[];
extern char str_kT_TOS117c[];
extern char str_kT_TOS117d[];
extern char str_kT_TOS117e[];
extern char str_kT_TOS124a[];
extern char str_kT_TOS125[];
extern char str_kT_TOS125a[];
extern char str_kT_TOS125b[];
extern char str_kT_TOS128a[];
extern char str_kT_TOS128b[];
extern char str_kT_TOS128c[];
extern char str_kT_TOS128d[];
extern char str_kT_TOS128e[];
extern char str_kT_TOS129[];
extern char str_kT_TOS130[];
extern char str_kT_TOS130a[];
extern char str_kT_TOS130b[];
extern char str_kT_TOS130c[];
extern char str_kT_TOS130d[];
extern char str_kT_TOS153a[];
extern char str_kT_TOS153b[];

/**
 * Builds the list of localisation ids for the membership agreement's 178 lines.
 *
 * Sets miNumTOSLines to 178, frees the previous mpTOSLines (cMemMan_free) and allocates a new array of 178 hash ids
 * (operator_new tagged "cFEStateOnlineAgreement"). It fills it in reading order with "kT_TOS%03d" for 0..117, 122..130
 * and 131..153 and 158..165, interleaved with the lettered extras "kT_TOS115a", "kT_TOS117a".."117e", "kT_TOS124a",
 * "kT_TOS125"/"125a"/"125b", "kT_TOS128a".."128e", "kT_TOS129", "kT_TOS130".."130d", "kT_TOS153a"/"153b". Numbers
 * 118-121 and 154-157 are never used; "kT_TOS125", "kT_TOS129" and "kT_TOS130" are added by name instead of by the
 * loop. Called from cFEStateOnlineAgreement_onCreateScreen.
 */
void cFEStateOnlineAgreement::buildTOSLines()
{
    miNumTOSLines = 178;
    if (mpTOSLines != 0) {
        cMemMan_free(mpTOSLines);
        mpTOSLines = 0;
    }
    if (miNumTOSLines != 0) {
        char buf[32];
        int i;
        int n;
        mpTOSLines = (int*)operator_new_tag(miNumTOSLines * 4, str_cFEStateOnlineAgreement, 0x100, 0);
        n = 0;
        for (i = 0x0; i < 116; i++) {
            sprintf(buf, str_kT_TOSpct_03d, i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS115a);
        for (i = 116; i < 118; i++) {
            sprintf(buf, str_kT_TOSpct_03d, i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS117a);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS117b);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS117c);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS117d);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS117e);
        for (i = 122; i < 125; i++) {
            sprintf(buf, str_kT_TOSpct_03d, i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS124a);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS125);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS125a);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS125b);
        for (i = 0x7E; i < 129; i++) {
            sprintf(buf, str_kT_TOSpct_03d, i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS128a);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS128b);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS128c);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS128d);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS128e);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS129);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS130);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS130a);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS130b);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS130c);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS130d);
        for (i = 131; i < 154; i++) {
            sprintf(buf, str_kT_TOSpct_03d, i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS153a);
        mpTOSLines[n++] = GetHashValue32(str_kT_TOS153b);
        for (i = 158; i < 166; i++) {
            sprintf(buf, str_kT_TOSpct_03d, i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", _$_23cFEStateOnlineAgreement);
#ifdef SKIP_ASM
void cMemMan_free(void* p);

/**
 * Destroys the online terms-of-service state: frees its text lines (mpTOSLines) when it has them; the cFEStateNet part
 * does the rest and frees it when asked.
 */
cFEStateOnlineAgreement::~cFEStateOnlineAgreement()
{
    if (mpTOSLines != 0) {
        cMemMan_free(mpTOSLines);
        mpTOSLines = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_onUpdate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" void* cFEStateNet_onUpdate(cFEStateNet* self);
extern "C" void cUITextScroll_addUnicodeStringByID(cUITextScroll* text, int a1);
extern char str_AgTextScroll[];

/**
 * Adds one terms-of-service line per frame to "AgTextScroll" until all miNumTOSLines are in.
 *
 * Each frame hands mpTOSLines[miNextTOSLine++] to the text scroll (cUITextScroll_addUnicodeStringByID), then runs the cFEStateNet update.
 */
void cFEStateOnlineAgreement::onUpdate()
{
    if (miNextTOSLine < miNumTOSLines && mpTOSLines != 0) {
        cUITextScroll* text = (cUITextScroll*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_AgTextScroll));
        if (text != 0) {
            cUITextScroll_addUnicodeStringByID(text, mpTOSLines[(miNextTOSLine)++]);
        }
    }
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Menu events on the terms-of-service screen: reports kONMISC as handled (0x100), any other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (On Tour Event)
 * @return 0x100 for kONMISC, else 0x101
 */
int cFEStateOnlineAgreement::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    return Event != cUIMenu::kONMISC ? 257 : 0x100;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_onGainTransition);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strlen(const char* s);
extern "C" void cUITextScroll_setInputMap(void* self, int a1);
extern char str_AgreementSlider[];
extern char str_ChatUpArrow[];
extern char str_ChatDownArrow[];
extern char str_slideroutline2[];
extern char str_AgTextScroll[];
extern char str_top_arrow[];
extern char str_bot_arrow[];


/**
 * Wires the terms-of-service scroll bar to its text as the screen opens.
 *
 * Calls its slot 32, then gives "AgreementSlider" the arrows "ChatUpArrow" / "ChatDownArrow", the highlight names
 * "top arrow" / "bot arrow" (+0x8C / +0xA5, copied when at most 24 characters; the second is copied twice) and the
 * outline "slideroutline2"; "AgTextScroll" gets the slider (+0xB8), cUITextScroll_setInputMap(1) and focus. The slider is made
 * visible only when found, although it was already written to before that check.
 *
 * @return 1 (the transition is done)
 */
bool cFEStateOnlineAgreement::onGainTransition(int)
{
    publishPresence();
    cUIScrollBar* scrollBar = (cUIScrollBar*)cUIScreen_getObjectByHashName(mpScreen,
            GetHashValue32(str_AgreementSlider));
    cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ChatUpArrow));
    cUIText* downArrow = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ChatDownArrow));
    cUIText* sliderOutline = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_slideroutline2));
    scrollBar->mpUpArrow = (cUIThing*)uiText;
    scrollBar->mpDownArrow = (cUIThing*)downArrow;
    if ((unsigned int)strlen(str_top_arrow) > 24) {
        scrollBar->mszUpAnimation[0] = 0;
    } else {
        strcpy(scrollBar->mszUpAnimation, str_top_arrow);
    }
    if ((unsigned int)strlen(str_bot_arrow) > 24) {
        scrollBar->mszDownAnimation[0] = 0;
    } else {
        strcpy(scrollBar->mszDownAnimation, str_bot_arrow);
    }
    if ((unsigned int)strlen(str_bot_arrow) > 24) {
        scrollBar->mszDownAnimation[0] = 0;
    } else {
        strcpy(scrollBar->mszDownAnimation, str_bot_arrow);
    }
    scrollBar->mpHideOnEmpty = (cUIThing*)sliderOutline;
    cUITextScroll* x = (cUITextScroll*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_AgTextScroll));
    x->mpScrollBar = (cUIThing*)scrollBar;
    cUITextScroll_setInputMap(x, 1);
    x->setFocus(1);
    if (scrollBar) {
        scrollBar->setVisible(1);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_onWidgetCreate);
#ifdef SKIP_ASM
extern char str_AgreementSlider[];
int GetHashValue32(char* str);

/**
 * Sets attribute bit 0 of "AgreementSlider" as the screen creates it.
 *
 * @param item  the widget being created (On Tour pWidget)
 */
void cFEStateOnlineAgreement::onWidgetCreate(cUIThing* item)
{
    int hash = item->mHashName;
    if (hash == GetHashValue32(str_AgreementSlider)) {
        item->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_onWidgetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void* cFEStateLogin_cFEStateLogin(cFEStateLogin* mem, cUIEngine* a1);
extern "C" void* cFEStateCreateStep1_cFEStateCreateStep1(cFEStateCreateStep1* self, cUIEngine* a1, int a2);
extern "C" void* cFEStateCreateStep2_cFEStateCreateStep2(cFEStateCreateStep2* self, cUIEngine* a1);
extern "C" void* cFEStateNetSSXWorld_cFEStateNetSSXWorld(cFEStateNet* self, cUIEngine* a1);
extern char str_cFEStateNetLogin[];
extern char str_cFEStateCreateStep1[];
extern char str_cFEStateCreateStep2[];
extern const char str_cFEStateNetSSXWorld[];

/**
 * Leaves the terms-of-service screen on select or back, for the screen chosen by its miMiscData.
 *
 * 0x12 a new cFEStateLogin, 0x14 a cFEStateCreateStep1 (flag 1), 0x15 a cFEStateCreateStep1 (flag 0), 0x16 a
 * cFEStateCreateStep2, 0x13 or anything else a cFEStateNetSSXWorld; the switch is cFEStateNet_pushState. A null widget is
 * ignored; other events go to the cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateOnlineAgreement::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    void* obj;
    if (pWidget == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
    case cUIState::kONPREV:
        switch (miMiscData) {
        case 18:
            obj = cFEStateLogin_cFEStateLogin((cFEStateLogin*)cMemMan_alloc(1748, str_cFEStateNetLogin, 0, 0),
                    mpEngine);
            break;
        case 20:
            obj = cFEStateCreateStep1_cFEStateCreateStep1((cFEStateCreateStep1*)cMemMan_alloc(1780,
                    str_cFEStateCreateStep1, 0, 0), mpEngine, 1);
            break;
        case 21:
            obj = cFEStateCreateStep1_cFEStateCreateStep1((cFEStateCreateStep1*)cMemMan_alloc(1780,
                    str_cFEStateCreateStep1, 0, 0), mpEngine, 0);
            break;
        case 22:
            obj = cFEStateCreateStep2_cFEStateCreateStep2((cFEStateCreateStep2*)((cFEStateNet*)cMemMan_alloc(1760,
                    str_cFEStateCreateStep2, 0, 0)), mpEngine);
            break;
        case 19:
        default:
            obj = cFEStateNetSSXWorld_cFEStateNetSSXWorld((cFEStateNet*)cMemMan_alloc(1744, str_cFEStateNetSSXWorld, 0,
                    0), mpEngine);
            break;
        }
        cFEStateNet_pushState(((cFEStateNet*)this), obj);
        break;
    default:
        cFEStateNet_onWidgetEvent(((cFEStateNet*)this), pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_onNetEvent__FPv);
#ifdef SKIP_ASM
/**
 * cFEStateOnlineAgreement's net-event handler (vtable slot 31): just calls cFEStateNet::onNetEvent.
 *
 * @param msg   the net event id
 * @param data  the event's data
 * @return cFEStateNet::onNetEvent's result
 */
int cFEStateOnlineAgreement::onNetEvent(int msg, void* data)
{
    return cFEStateNet::onNetEvent(msg, data);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateOnlineAgreement_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP259MembershipAgreement[];
extern char str_kT_HELP259MembershipAgreementMessage[];
extern char str_kT_HELP259ScrollAgreement[];
extern char str_kT_HELPCmnPrevious[];

/**
 * Fills the help popup for the membership agreement screen (cFEStateOnlineAgreement's vtable slot 25).
 *
 * Sets 2 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP259MembershipAgreement" (popup + 0x54), the description
 * "kT_HELP259MembershipAgreementMessage" and the options "kT_HELP259ScrollAgreement" (icon 8) and "kT_HELPCmnPrevious"
 * (icon 1) via cFEStateNetHelpPopup_setOption__FPviii.
 *
 * @param popup  the help popup to fill
 */
void cFEStateOnlineAgreement::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 2);
    popup->muiScreenName = GetHashValue32(str_kT_HELP259MembershipAgreement);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP259MembershipAgreementMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELP259ScrollAgreement), 8);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnPrevious), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_cFEStateNetQuickPlayPopup);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the quick-match popup state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet) with the engine and parent, stores the vtable and mHashName 0x48,
 * and clears mbSearching and the pair, static and list-box widget pointers.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param pParentState  the parent state, the online main menu (On Tour pParentState)
 */
cFEStateNetQuickPlayPopup::cFEStateNetQuickPlayPopup(cUIEngine* pEngine, cFEStateNet* pParentState)
    : cFEStateNet(pEngine, pParentState)
{
    mHashName = 72;
    mbSearching = 0;
    mpRankedPair = 0;
    mpRacePair = 0;
    mpBigAirPair = 0;
    mpSuperpipePair = 0;
    mpSlopestylePair = 0;
    mpStaticRanked = 0;
    mpStaticRace = 0;
    mpStaticBigAir = 0;
    mpStaticSuperpipe = 0;
    mpStaticSlopeStyle = 0;
    mpLBRanked = 0;
    mpLBRace = 0;
    mpLBBigAir = 0;
    mpLBSuperpipe = 0;
    mpLBSlopeStyle = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void MEM_fill(void* dst, int c, int n);
extern char str_233QuickPlayPopup[];

/**
 * Creates the "233QuickPlayPopup" screen; when it exists, plays it and clears the 32 race-option bytes cBERules_mRules.
 */
void cFEStateNetQuickPlayPopup::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, ((cFEStateNet*)this), GetHashValue32(str_233QuickPlayPopup),
            0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
        MEM_fill(((char*)&cBERules_mRules), 0, 0x20);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_onUpdate);
#ifdef SKIP_ASM
extern "C" void* cFEStateNet_onUpdate(cFEStateNet* self);
/**
 * Updates the quick-match popup: while searching, counts miBlinkFrames down, reloading 30 after it reaches 0.
 */
void cFEStateNetQuickPlayPopup::onUpdate()
{
    if (mbSearching != 0) {
        int blinkFrames = (miBlinkFrames)--;
        if (blinkFrames == 0) {
            miBlinkFrames = 30;
        }
    }
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_TextOK[];
extern char str_LBRanked[];
extern char str_LBRace[];
extern char str_LBBigAir[];
extern char str_LBSuperpipe[];
extern char str_LBSlopeStyle[];
extern char str_StaticRanked[];
extern char str_StaticRace[];
extern char str_StaticBigAir[];
extern char str_StaticSuperpipe[];
extern char str_StaticSlopeStyle[];
extern char str_RankedPair[];
extern char str_RacePair[];
extern char str_BigAirPair[];
extern char str_SuperpipePair[];
extern char str_SlopestylePair[];
extern char str_TextSearching[];


/**
 * Binds the quick-match widgets as the screen creates them; every widget is made visible first.
 *
 * "TextOK" becomes mpTextOK; "LBRanked", "LBRace", "LBBigAir", "LBSuperpipe" and "LBSlopeStyle" become yes / no boxes
 * (cFEStateNet_fillOnOffListBox) kept in their mpLB members; the "Static..." labels (setUseStaticColour) and the "...Pair" widgets
 * are kept in their members; "TextSearching" becomes mpTextSearching and is hidden.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateNetQuickPlayPopup::onWidgetCreate(cUIThing* obj)
{
    int id = obj->mHashName;
    obj->setVisible(1);
    if (id == GetHashValue32(str_TextOK)) {
        mpTextOK = (cUIText*)obj;
        ((cUIText*)obj)->setUseStaticColour(1);
    } else if (id == GetHashValue32(str_LBRanked)) {
        this->fillOnOffListBox((cUIListBox*)obj, 1);
        ((cUIListBox*)obj)->setUseStaticColour(1);
        mpLBRanked = (cUIListBox*)obj;
    } else if (id == GetHashValue32(str_LBRace)) {
        this->fillOnOffListBox((cUIListBox*)obj, 1);
        ((cUIListBox*)obj)->setUseStaticColour(1);
        mpLBRace = (cUIListBox*)obj;
    } else if (id == GetHashValue32(str_LBBigAir)) {
        this->fillOnOffListBox((cUIListBox*)obj, 1);
        ((cUIListBox*)obj)->setUseStaticColour(1);
        mpLBBigAir = (cUIListBox*)obj;
    } else if (id == GetHashValue32(str_LBSuperpipe)) {
        this->fillOnOffListBox((cUIListBox*)obj, 1);
        ((cUIListBox*)obj)->setUseStaticColour(1);
        mpLBSuperpipe = (cUIListBox*)obj;
    } else if (id == GetHashValue32(str_LBSlopeStyle)) {
        this->fillOnOffListBox((cUIListBox*)obj, 1);
        ((cUIListBox*)obj)->setUseStaticColour(1);
        mpLBSlopeStyle = (cUIListBox*)obj;
    } else if (id == GetHashValue32(str_StaticRanked)) {
        ((cUIText*)obj)->setUseStaticColour(1);
        mpStaticRanked = (cUIThing*)obj;
    } else if (id == GetHashValue32(str_StaticRace)) {
        ((cUIText*)obj)->setUseStaticColour(1);
        mpStaticRace = (cUIThing*)obj;
    } else if (id == GetHashValue32(str_StaticBigAir)) {
        ((cUIText*)obj)->setUseStaticColour(1);
        mpStaticBigAir = (cUIThing*)obj;
    } else if (id == GetHashValue32(str_StaticSuperpipe)) {
        ((cUIText*)obj)->setUseStaticColour(1);
        mpStaticSuperpipe = (cUIThing*)obj;
    } else if (id == GetHashValue32(str_StaticSlopeStyle)) {
        ((cUIText*)obj)->setUseStaticColour(1);
        mpStaticSlopeStyle = (cUIThing*)obj;
    } else if (id == GetHashValue32(str_RankedPair)) {
        mpRankedPair = (cUIThing*)obj;
    } else if (id == GetHashValue32(str_RacePair)) {
        mpRacePair = (cUIThing*)obj;
    } else if (id == GetHashValue32(str_BigAirPair)) {
        mpBigAirPair = (cUIThing*)obj;
    } else if (id == GetHashValue32(str_SuperpipePair)) {
        mpSuperpipePair = (cUIThing*)obj;
    } else if (id == GetHashValue32(str_SlopestylePair)) {
        mpSlopestylePair = (cUIThing*)obj;
    } else if (id == GetHashValue32(str_TextSearching)) {
        mpTextSearching = (cUIText*)obj;
        obj->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_showOptionsHint);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern char str_Txt_Options[];
extern char str_ps2Square[];

/**
 * Shows or hides the quick-match popup's "Txt_Options" text and its "ps2Square" button icon.
 *
 * Does nothing until mpScreen exists; each widget found by hash name gets virtual slot 9 with @p show. Callers pass
 * !mbSearching, or 0 while a search runs.
 *
 * @param show  1 to show, 0 to hide
 */
void cFEStateNetQuickPlayPopup::showOptionsHint(int show)
{
    if (mpScreen != 0) {
        cUIText* text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Txt_Options));
        if (text != 0) {
            ((cUIThing*)text)->setVisible(show);
        }
        text = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ps2Square));
        if (text != 0) {
            ((cUIThing*)text)->setVisible(show);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP233QuickMatchup[];
extern char str_kT_HELP233QuickMatchupMessage[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnToggleHighlight[];
extern char str_kT_HELPCmnSelectHighlight[];
extern char str_kT_HELPCmnPrevious[];

/**
 * Fills the help popup for the quick-match popup (cFEStateNetQuickPlayPopup's vtable slot 25).
 *
 * Sets 4 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP233QuickMatchup" (popup + 0x54), the description
 * "kT_HELP233QuickMatchupMessage" and the options "Change", "Toggle" and "Select highlight" and "Previous" with icons
 * 3, 4, 0, 1 (cFEStateNetHelpPopup_setOption__FPviii).
 *
 * @param popup  the help popup to fill
 */
void cFEStateNetQuickPlayPopup::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 4);
    popup->muiScreenName = GetHashValue32(str_kT_HELP233QuickMatchup);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP233QuickMatchupMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnToggleHighlight), 4);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELPCmnSelectHighlight), 0);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELPCmnPrevious), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* self, int id);
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBENewRaceInterface_setNumberAI(void* iface, int n);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNetQuickPlayPopup_showOptionsHint(cFEStateNetQuickPlayPopup* self, int show);
extern "C" void cFEStateNetQuickPlayPopup_setOptionsLocked(cFEStateNetQuickPlayPopup* self, int a1);
extern "C" void LobbyMan_startQuickMatch(void* self, void* ids, int a2);
extern "C" void LobbyMan_cancelQuickMatch(void* self);
extern "C" int cUIListBox_getCurrentEntryData(void* a);
extern char str_kT_233AbortingQuickmatch[];
extern char str_kT_BTNCancel[];




/**
 * Handles the quick-match popup: OK starts or aborts the search, back aborts or closes.
 *
 * kONNEXT on mpTextOK: while searching, shows "kT_233AbortingQuickmatch", makes OK static and aborts (cFEStateNetQuickPlayPopup_showOptionsHint(..,
 * 0), LobbyMan_cancelQuickMatch); otherwise clears mbQuickMatchTimeout, sets mbSearching, stores the ranked choice in the network
 * options (committed), sets no AI riders, copies the five boxes into miSearchOptions and starts the search
 * (LobbyMan_startQuickMatch with mCurrentCtrl), shows "TextSearching", relabels OK "kT_BTNCancel", sets miBlinkFrames 30 and locks
 * the options (cFEStateNetQuickPlayPopup_setOptionsLocked(.., 1)). kONPREV aborts the same way while searching, else tells the parent 0x14.
 * kONOPTION reaches the cFEStateNet handler only while not searching; the rest always do.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateNetQuickPlayPopup::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONOPTION:
        if (mbSearching == 0) {
            cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, 7);
        }
        break;
    case cUIState::kONNEXT:
        if (mpTextOK == pWidget) {
            if (mbSearching != 0) {
                cUIText_setUnicodeStringByID(mpTextSearching, GetHashValue32(str_kT_233AbortingQuickmatch));
                mpTextOK->setStatic(1);
                this->showOptionsHint(mbSearching ^ 1);
                LobbyMan_cancelQuickMatch(LobbyMan_mLobbyMan);
            } else {
                mbQuickMatchTimeout = 0;
                mbSearching = 1;
                cFEStateNetQuickPlayPopup* feStateNetQuickPlayPopup = this;
                int* ids = feStateNetQuickPlayPopup->miSearchOptions;
                this->showOptionsHint(0);
                cBEInterface* iface = cBE_getInterface_Fv(SSXApp->BE, 7);
                cBENetworkInterface_networkOpt.bIsRankedGame = cUIListBox_getCurrentEntryData(mpLBRanked) != 0;
                iface->submit();
                cBENewRaceInterface_setNumberAI(cBE_getInterface_Fv(SSXApp->BE, 0), 0);
                feStateNetQuickPlayPopup->miSearchOptions[0] = cUIListBox_getCurrentEntryData(mpLBRanked);
                feStateNetQuickPlayPopup->miSearchOptions[1] = cUIListBox_getCurrentEntryData(mpLBRace);
                feStateNetQuickPlayPopup->miSearchOptions[2] = cUIListBox_getCurrentEntryData(mpLBBigAir);
                feStateNetQuickPlayPopup->miSearchOptions[3] = cUIListBox_getCurrentEntryData(mpLBSuperpipe);
                feStateNetQuickPlayPopup->miSearchOptions[4] = cUIListBox_getCurrentEntryData(mpLBSlopeStyle);
                LobbyMan_startQuickMatch(LobbyMan_mLobbyMan, ids, mCurrentCtrl);
                mpTextSearching->setVisible(1);
                cUIText_setUnicodeStringByID(mpTextOK, GetHashValue32(str_kT_BTNCancel));
                miBlinkFrames = 0x1E;
                this->setOptionsLocked(1);
            }
        }
        break;
    case cUIState::kONPREV:
        this->showOptionsHint(mbSearching ^ 1);
        if (mbSearching != 0) {
            cUIText_setUnicodeStringByID(mpTextSearching, GetHashValue32(str_kT_233AbortingQuickmatch));
            mpTextOK->setStatic(1);
            LobbyMan_cancelQuickMatch(LobbyMan_mLobbyMan);
        } else {
            mpParentState->onPopupEvent(this, 20);
        }
        break;
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_onWidgetPair__FPv);
#ifdef SKIP_ASM
/**
 * Pair-widget events on the quick-match popup: none are handled.
 *
 * @return always 0x101
 */
int cFEStateNetQuickPlayPopup::onWidgetPair(cUIPair*, unsigned int)
{
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Menu events on the quick-match popup: reports kONMISC as handled (0x100), any other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (On Tour Event)
 * @return 0x100 for kONMISC, else 0x101
 */
int cFEStateNetQuickPlayPopup::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    return Event != cUIMenu::kONMISC ? 257 : 0x100;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_setOptionsLocked);
#ifdef SKIP_ASM
/**
 * Calls virtual slot 8 with @p on on all fifteen quick-match option widgets.
 *
 * The five labels (mpStaticRanked, mpStaticRace, mpStaticBigAir, mpStaticSuperpipe, mpStaticSlopeStyle), the five list
 * boxes (mpLBRanked .. mpLBSlopeStyle) and the five pairs (mpRankedPair .. mpSlopestylePair). Called with 1 when the
 * search starts (locking the options) and 0 when it ends (cFEStateNetQuickPlayPopup_onTimeoutPopupEvent).
 *
 * @param on  the value passed to slot 8 (1 while searching)
 */
void cFEStateNetQuickPlayPopup::setOptionsLocked(int on)
{
    mpStaticRanked->setStatic(on);
    mpStaticRace->setStatic(on);
    mpStaticBigAir->setStatic(on);
    mpStaticSuperpipe->setStatic(on);
    mpStaticSlopeStyle->setStatic(on);
    ((cUIThing*)mpLBRanked)->setStatic(on);
    ((cUIThing*)mpLBRace)->setStatic(on);
    ((cUIThing*)mpLBBigAir)->setStatic(on);
    ((cUIThing*)mpLBSuperpipe)->setStatic(on);
    ((cUIThing*)mpLBSlopeStyle)->setStatic(on);
    mpRankedPair->setStatic(on);
    mpRacePair->setStatic(on);
    mpBigAirPair->setStatic(on);
    mpSuperpipePair->setStatic(on);
    mpSlopestylePair->setStatic(on);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_onNetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int GetHashValue32(char* str);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect(cFEStateOnlineCharacterSelect* self,
        cUIEngine* a1);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_showChallengeErrorPopup(cFEStateNet* self, int err);
extern "C" int cUIStateStack_popToState(void* p);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern const char str_cFEStateOnlineCharacterSelect[];
extern char str_kT_BTNOK[];
extern char str_kT_POPUP233QuickMatchTimeout[];

/**
 * Handles the lobby events of the quick-match popup (cFEStateNetQuickPlayPopup's vtable slot 31).
 *
 * 0xE6 sets mbQuickMatchTimeout. 268 and 274 close the popups on the engine's state stack (cUIStateStack_popToState)
 * and show the network error popup for that event (cFEStateNet_showChallengeErrorPopup). 0xE7 opens "kT_POPUP233QuickMatchTimeout" (one
 * "kT_BTNOK" option, miLayerOffset 6, miMiscData 0x82F) when mbQuickMatchTimeout is set, otherwise clears mbSearching
 * and reports event 0x14 to mpParentState (virtual slot 17, onPopupEvent). 243 switches to a new
 * cFEStateOnlineCharacterSelect (cMemMan_alloc 0x6E4, cFEStateNet_pushState); 239 is ignored. Anything else returns
 * cFEStateNet_onNetEvent's result.
 *
 * @param netEvent  the net event id
 * @param eventData  the event's data
 * @return 0 for the handled ids, else cFEStateNet_onNetEvent's result
 */
int cFEStateNetQuickPlayPopup::onNetEvent(int netEvent, void* eventData)
{
    switch (netEvent) {
    case 230:
        mbQuickMatchTimeout = 1;
        break;
    case 268: case 274:
        cUIStateStack_popToState(&mpEngine->mStateStack);
        this->showChallengeErrorPopup(netEvent);
        break;
    case 231:
        if (mbQuickMatchTimeout != 0) {
            cScreenPopup* timeoutPopup = (cScreenPopup*)this->createPopup();
            char* sub = (char*)&timeoutPopup->info;
            timeoutPopup->info.meType = 1;
            cPopupInfo_setPopupOptionNames2(sub, 0, GetHashValue32(str_kT_BTNOK));
            timeoutPopup->info.mtMessage.ui = GetHashValue32(str_kT_POPUP233QuickMatchTimeout);
            timeoutPopup->info.mtMessage.eType = 3;
            timeoutPopup->info.miMiscData = 2095;
            timeoutPopup->info.miLayerOffset = 6;
            this->showPopup((cScreenPopup*)timeoutPopup);
        } else {
            mbSearching = 0;
            mpParentState->onPopupEvent(this, 20);
        }
        break;
    case 243:
        cFEStateNet_pushState(this,
                cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect((cFEStateOnlineCharacterSelect*)cMemMan_alloc(1764, str_cFEStateOnlineCharacterSelect, 0x100, 0), mpEngine));
        break;
    default:
        return cFEStateNet::onNetEvent(netEvent, eventData);
    case 239:
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_onPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNetQuickPlayPopup_onTimeoutPopupEvent(cFEStateNetQuickPlayPopup* self, cFEStateNetQuickPlayPopup* a1, int a2);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);

/**
 * Hands a popup's event on the quick-match popup to cFEStateNetQuickPlayPopup_onTimeoutPopupEvent for popup id 0x82F, else to the cFEStateNet
 * handler.
 *
 * @param popup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateNetQuickPlayPopup::onPopupEvent(cUIState* popup, unsigned int Event)
{
    cFEStateNetQuickPlayPopup* pPopup = (cFEStateNetQuickPlayPopup*)popup;
    int result;
    if (pPopup->miMiscData == 2095) {
        result = onTimeoutPopupEvent(pPopup, Event);
    } else {
        result = cFEStateNet_onPopupEvent(this, pPopup, Event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickPlayPopup_onTimeoutPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateNetQuickPlayPopup_showOptionsHint(cFEStateNetQuickPlayPopup* self, int show);
extern "C" void cFEStateNetQuickPlayPopup_setOptionsLocked(cFEStateNetQuickPlayPopup* self, int a1);
extern char str_kT_BTNOK[];

/**
 * Popup handler for the quick-match popup's 0x82F popup (search timed out): on OK or back resets the popup to its idle
 * state.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it clears mbSearching, hides mpTextSearching (slot 9 with 0), shows
 * the options hint again (cFEStateNetQuickPlayPopup_showOptionsHint with 1), relabels mpTextOK "kT_BTNOK" and unlocks the options (cFEStateNetQuickPlayPopup_setOptionsLocked
 * with 0). Every event is then passed to cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 * @return cFEStateNet_onPopupEvent's result
 */
int cFEStateNetQuickPlayPopup::onTimeoutPopupEvent(cFEStateNetQuickPlayPopup* popup, int event)
{
    int result;
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        mbSearching = 0;
        ((cUIThing*)mpTextSearching)->setVisible(0);
        showOptionsHint(mbSearching ^ 1);
        cUIText_setUnicodeStringByID(mpTextOK, GetHashValue32(str_kT_BTNOK));
        setOptionsLocked(0);
        result = cFEStateNet_onPopupEvent(this, popup, event);
    } else {
        result = cFEStateNet_onPopupEvent(this, popup, event);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetSSXWorld_cFEStateNetSSXWorld);
#ifdef SKIP_ASM
/**
 * Constructs the "SSX World" online hub state: cFEStateNet constructor with no parent, mHashName 0x4A, its vtable.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateNetSSXWorld::cFEStateNetSSXWorld(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 74;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetSSXWorld_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cFEStateNet_showDisconnectPopup(cFEStateNet* self);
extern char str_234SSXWorld[];

/**
 * Creates and plays the "234SSXWorld" screen; opens the disconnected popup (cFEStateNet_showDisconnectPopup) when LobbyMan's mState is
 * 0.
 */
void cFEStateNetSSXWorld::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_234SSXWorld), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    if (LobbyMan_mLobbyMan->mState == 0) {
        showDisconnectPopup();
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetSSXWorld_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the state: just the cFEStateNet update.
 */
void cFEStateNetSSXWorld::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetSSXWorld_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP234SSXWorld[];
extern char str_kT_HELP234SSXWorldMessage[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnSelectHighlight[];
extern char str_kT_BTNEAMessenger[];
extern char str_kT_HELPCmnPrevious[];

/**
 * Fills the help popup for the SSX World screen (a cFEStateNet vtable's slot 25).
 *
 * Sets 4 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP234SSXWorld" (popup + 0x54), the description
 * "kT_HELP234SSXWorldMessage" and the options "Change highlight" (icon 3), "Select highlight" (0), "kT_BTNEAMessenger"
 * (2) and "kT_HELPCmnPrevious" (1) via cFEStateNetHelpPopup_setOption__FPviii.
 *
 * @param popup  the help popup to fill
 */
void cFEStateNetSSXWorld::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 4);
    popup->muiScreenName = GetHashValue32(str_kT_HELP234SSXWorld);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP234SSXWorldMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnSelectHighlight), 0);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_BTNEAMessenger), 2);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELPCmnPrevious), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetSSXWorld_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern char str_TextServerNews[];
extern char str_TextQuickMessages[];
extern char str_TextOnline_Agreement[];
extern char str_TextOptions[];

static inline int IsHash1C1E08(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Numbers the SSX World items as the screen creates them.
 *
 * Ids (+0x18): "TextServerNews" 0, "TextQuickMessages" 1, "TextOnline Agreement" 2, "TextOptions" 3.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateNetSSXWorld::onWidgetCreate(cUIThing* obj)
{
    if (IsHash1C1E08(obj->mHashName, str_TextServerNews)) {
        obj->mMiscData = 0;
    } else if (IsHash1C1E08(obj->mHashName, str_TextQuickMessages)) {
        obj->mMiscData = 1;
    } else if (IsHash1C1E08(obj->mHashName, str_TextOnline_Agreement)) {
        obj->mMiscData = 2;
    } else if (IsHash1C1E08(obj->mHashName, str_TextOptions)) {
        obj->mMiscData = 3;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetSSXWorld_onWidgetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cFEStateNetNews_cFEStateNetNews(cFEStateNet* self, cUIEngine* a1);
extern "C" void* cFEStateNetQuickMessages_cFEStateNetQuickMessages(cFEStateNetQuickMessages* self, cUIEngine* a1);
extern "C" void* cFEStateOptions_cFEStateOptions1(void* self, cUIEngine* engine, int reset);
extern "C" void cUIStateStack_pushSpecial(void* stack, void* st, int a2, int a3);
extern const char str_cFEStateNetNews[];
extern const char str_cFEStateNetQuickMessages[];
extern char str_cFEStateOnlineAgreement[];
extern const char str_FEOptions[];



/**
 * Handles the SSX World hub: opens news, quick messages, the agreement or options, and goes back.
 *
 * A null widget is ignored. kONNEXT by id switches (cFEStateNet_pushState) to a new cFEStateNetNews (0),
 * cFEStateNetQuickMessages (1) or cFEStateOnlineAgreement with miMiscData 0x13 (2, so it returns here), or (3, unless
 * mAttrState bits 1-2 are set) pushes the "FEOptions" state (cFEStateOptions_cFEStateOptions1). kONPREV switches back to a new
 * cFEStateOnlineMainMenu. kONGAINFOCUS / 2 recolour the widget white / (1, 0, 0, 0) through its slot 11 (setColour).
 * kONMISC calls cFEStateNet_openMessenger unless mAttrState bits 1-2 are set; the rest go to the cFEStateNet handler. The
 * parameter names are off: @p msg is the widget and @p ev the event.
 *
 * @param msg  the widget (On Tour pWidget); null is ignored
 * @param ev  the widget event (On Tour Event)
 */
void cFEStateNetSSXWorld::onWidgetEvent(cUIThing* msg, unsigned int ev)
{
    if (((char*)msg) == 0) {
        return;
    }
    switch (ev) {
    case cUIState::kONNEXT:
        switch (msg->mMiscData) {
        case 0:
            cFEStateNet_pushState(((char*)this), cFEStateNetNews_cFEStateNetNews((cFEStateNet*)cMemMan_alloc(1744,
                    str_cFEStateNetNews, 0, 0), mpEngine));
            break;
        case 1:
            cFEStateNet_pushState(((char*)this),
                    cFEStateNetQuickMessages_cFEStateNetQuickMessages((cFEStateNetQuickMessages*)((cFEStateNet*)cMemMan_alloc(1788, str_cFEStateNetQuickMessages, 0, 0)), mpEngine));
            break;
        case 2: {
            cUIState* agreement = (cUIState*)cFEStateOnlineAgreement_cFEStateOnlineAgreement(
                    (cFEStateOnlineAgreement*)cMemMan_alloc(1756, str_cFEStateOnlineAgreement, 0x100, 0),
                    mpEngine);
            agreement->miMiscData = 19;
            cFEStateNet_pushState(((char*)this), agreement);
            break;
        }
        case 3:
            if ((mAttrState & 6) == 0) {
                cFEStateOptions* optionsState = (cFEStateOptions*)cFEStateOptions_cFEStateOptions1(cMemMan_alloc(84, str_FEOptions, 0x100,
                        0), mpEngine, 0);
                optionsState->mAttrState = (optionsState->mAttrState & ~0x3F00) | 0x100;
                cUIStateStack_pushSpecial(&mpEngine->mStateStack, optionsState, 0, 0);
            }
            break;
        }
        break;
    case cUIState::kONPREV:
        cFEStateNet_pushState(((char*)this), cFEStateOnlineMainMenu_cFEStateOnlineMainMenu((cFEStateNet*)cMemMan_alloc(1744,
                str_cFEStateOnlineMainMenu, 0, 0), mpEngine));
        break;
    case cUIState::kONGAINFOCUS: {
        tARGB color;
        sVEntry<void(void*, tARGB*)>* vt = (sVEntry<void(void*, tARGB*)>*)VPTR_OF(cListNode, msg);
        void* obj = vthis(msg, vt[11]);
        color.A = 1.0f;
        color.R = 1.0f;
        color.G = 1.0f;
        color.B = 1.0f;
        vt[11].fn(obj, &color);
        break;
    }
    case cUIState::kONLOSEFOCUS: {
        tARGB color;
        sVEntry<void(void*, tARGB*)>* vt = (sVEntry<void(void*, tARGB*)>*)VPTR_OF(cListNode, msg);
        void* obj = vthis(msg, vt[11]);
        color.A = 1.0f;
        color.R = 0.0f;
        color.G = 0.0f;
        color.B = 0.0f;
        vt[11].fn(obj, &color);
        break;
    }
    case cUIState::kONMISC:
        if ((mAttrState & 6) == 0) {
            openMessenger();
        }
        break;
    default:
        cFEStateNet_onWidgetEvent(this, msg, ev);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_cFEStateNetQuickMessages);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the quick-messages editor state: cFEStateNet constructor with no parent, mHashName 0x4B, its vtable.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateNetQuickMessages::cFEStateNetQuickMessages(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 75;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern char str_206QuickMessages[];

/**
 * Creates and plays the "206QuickMessages" screen and clears mbChanged.
 */
void cFEStateNetQuickMessages::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_206QuickMessages), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
    }
    mbChanged = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the quick-messages editor: just the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateNetQuickMessages::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP206QuickMessages[];
extern char str_kT_HELP206QuickMessagesMessage[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELP206EnterMessage[];
extern char str_kT_HELPCmnPrevious[];
extern char str_kT_206ResetMessages[];

/**
 * Fills the help popup for the quick-messages screen (cFEStateNetQuickMessages's vtable slot 25).
 *
 * Sets 4 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP206QuickMessages" (popup + 0x54), the description
 * "kT_HELP206QuickMessagesMessage" and the options "kT_HELPCmnChangeHighlight" (icon 3), "kT_HELP206EnterMessage" (0),
 * "kT_HELPCmnPrevious" (1) and "kT_206ResetMessages" (7) via cFEStateNetHelpPopup_setOption__FPviii.
 *
 * @param popup  the help popup to fill
 */
void cFEStateNetQuickMessages::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 4);
    popup->muiScreenName = GetHashValue32(str_kT_HELP206QuickMessages);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP206QuickMessagesMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELP206EnterMessage), 0);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_HELPCmnPrevious), 1);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_206ResetMessages), 7);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" int sprintf(char* buf, const char* fmt, ...);
void cUIText_setAsciiString(cUIText* self, const char* str);
extern char str_username[];
extern char str_Menu[];
extern char str_messagepct_02d[];
extern char str_sp[];

static inline int IsHash1C2298(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Binds the quick-messages widgets as the screen creates them.
 *
 * "username" gets the placeholder " " (str_sp) and is made visible; "Menu" gets attribute bit 0; each of
 * "message00".."message09" gets " ", is made visible, gets id i and is kept in mpMessage[i].
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateNetQuickMessages::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    char buf[32];
    if (IsHash1C2298(text->mHashName, str_username)) {
        cUIText_setAsciiString(text, str_sp);
        text->setVisible(1);
    } else if (IsHash1C2298(text->mHashName, str_Menu)) {
        text->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    } else {
        int i;
        for (i = 0; i < 10; i++) {
            sprintf(buf, str_messagepct_02d, i);
            if (IsHash1C2298(text->mHashName, buf)) {
                cUIText_setAsciiString(text, str_sp);
                text->setVisible(1);
                text->mMiscData = i;
                mpMessage[i] = text;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_onGainTransition);
#ifdef SKIP_ASM

extern "C" void cFEStateNetQuickMessages_showAllMessageRows(cFEStateNetQuickMessages* self);

/**
 * Prepares the quick-messages editor as it opens: calls its slot 32 and, the first time, fills the messages.
 *
 * The fill is cFEStateNetQuickMessages_showAllMessageRows.
 *
 * @param bFirstTime  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 0
 */
bool cFEStateNetQuickMessages::onGainTransition(int bFirstTime)
{
    publishPresence();
    if (bFirstTime != 0) {
        this->showAllMessageRows();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_showAllMessageRows);
#ifdef SKIP_ASM
extern "C" void cFEStateNetQuickMessages_showMessageRow(cFEStateNetQuickMessages* self, int i);

/**
 * Refreshes all ten quick-message rows: cFEStateNetQuickMessages_showMessageRow for 0..9.
 */
void cFEStateNetQuickMessages::showAllMessageRows()
{
    int i;
    for (i = 0; i < 10; i++) {
        this->showMessageRow(i);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_showMessageRow);
#ifdef SKIP_ASM
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
int cBEOptionInterface_getDefaultQuickKeyMessageHashValue(void* self, int i);
extern "C" void* cBXString_Concat(void* self, const char* str);
extern "C" char* cBEOptionInterface_getQuickKeyMessage(void* self, int i);
extern "C" void USTR_strcpyW(char* dst, void* src);
extern "C" void cFEStateNetQuickMessages_setFittedText(cFEStateNetQuickMessages* self, cUIText* text, char* str);
extern char str_Qpct_d[];



/**
 * Writes quick message @p idx into its row as "Q<idx+1>" followed by the message.
 *
 * Builds a cBXString from "Q%d" with idx + 1 and appends the player's custom message from the option interface
 * (cBE_getInterface kind 4, cBEOptionInterface_getQuickKeyMessage) or, when that slot is empty, the localised default
 * (cBEOptionInterface_getDefaultQuickKeyMessageHashValue looked up through SSXApp->FELocale's slot 4, copied with
 * USTR_strcpyW). The result goes to mpMessage[idx] through cFEStateNetQuickMessages_setFittedText.
 *
 * @param idx  the message index, 0..9
 */
void cFEStateNetQuickMessages::showMessageRow(int idx)
{
    char buf[16];
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 4);
    sprintf(buf, str_Qpct_d, idx + 1);
    cBXString label(buf);
    char* msg = cBEOptionInterface_getQuickKeyMessage(iface, idx);
    if (msg == 0) {
        char wideText[0x40];
        cFELocale* locale = SSXApp->FELocale;
        sVEntry<void*(void* self, int hash)>* vt = (sVEntry<void*(void* self, int hash)>*)VPTR_OF(cUILocaleInterface, locale);
        void* obj = vthis(locale, vt[4]);
        void* str = vt[4].fn(obj, cBEOptionInterface_getDefaultQuickKeyMessageHashValue(iface, idx));
        USTR_strcpyW(wideText, str);
        cBXString_Concat(&label, wideText);
    } else {
        cBXString_Concat(&label, msg);
    }
    setFittedText((cUIText*)((void*)mpMessage[idx]), label.Str);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_setFittedText);
#ifdef SKIP_ASM
struct cUIText;
void cUIText_setAsciiString(cUIText* self, const char* str);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strlen(const char* s);
extern "C" float cFont_textExtent(void* self, const char* str, void* out, int n, float sx, float sy);
extern "C" char* cUIText_getFont(void* text);
extern "C" char* strcat(char*, const char*);
extern char str_dot_dot_dot[];



static inline void Measure1C2578(cUIText* text, const char* s, tRect* out)
{
    cFont* f = (cFont*)cUIText_getFont(text);
    cFont_textExtent(f, s, out, 0, f->Scale.x, f->Scale.y);
}

/**
 * Sets a text widget's ascii string, shortening it with an ellipsis when it does not fit.
 *
 * Takes the widget's bounds from its virtual slot 20, scales its font's current size (font + 0x38/0x3C) by the widget's
 * scale (+0x50), copies @p str into an 80-byte buffer and, while the measured width (cFont_textExtent) exceeds the
 * available width minus the width of str_dot_dot_dot (the ellipsis), drops the last character. A shortened string gets
 * str_dot_dot_dot appended; an unshortened one is set unchanged (cUIText_setAsciiString). The buffer copy has no length
 * check.
 *
 * @param vtext  the cUIText to set
 * @param str  the text to show
 */
void cFEStateNetQuickMessages::setFittedText(cUIText* vtext, char* str)
{
    cUIText* text = (cUIText*)vtext;
    int cut = 0;
    t3Vector scale = *(&text->mScale);
    tRect box;
    ((cUIThing*)text)->getSize((t3Vector*)&box);
    cFont* font = (cFont*)cUIText_getFont(text);
    float sx = scale.x;
    float sy = scale.y;
    font->Scale.x = font->BaseScale.x * sx;
    font->Scale.y = font->BaseScale.y * sy;
    int i = strlen(str) - 1;
    char buf[80];
    strcpy(buf, str);
    const char* ell = str_dot_dot_dot;
    tRect sz;
    tRect dots;
    Measure1C2578(text, ell, &dots);
    Measure1C2578(text, buf, &sz);
    while (box.X - dots.W < sz.W) {
        cut = 1;
        buf[i--] = 0;
        Measure1C2578(text, buf, &sz);
    }
    if (cut) {
        strcat(buf, ell);
        cUIText_setAsciiString(text, buf);
    } else {
        cUIText_setAsciiString(text, str);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_onWidgetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
int cBEOptionInterface_getDefaultQuickKeyMessageHashValue(void* self, int i);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" char* cBEOptionInterface_getQuickKeyMessage(void* self, int i);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_openKeyboardWithLabelID(cFEStateNet* self, void* a1, int a2, char* a3, int a4, int a5, int a6);
extern "C" void cFEStateNet_openMessenger(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void* cFEStateNetSSXWorld_cFEStateNetSSXWorld(cFEStateNet* self, cUIEngine* a1);
extern "C" void cFEStateNetQuickMessages_handleKeyboardText(cFEStateNetQuickMessages* self);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void cKeyboardPopup_setIncludeKey(void* self, int i, int v, int mode);
extern "C" void USTR_strcpyW(char* dst, void* src);
extern char str_kT_POPUP206EditQuickMessage[];
extern char str_kT_POPUP206SaveQuickMessage[];
extern char str_kT_POPUP206CheckResetMessages[];
extern char str_kT_CMNYes[];
extern char str_kT_CMNNo[];
extern const char str_cFEStateNetSSXWorld[];

/**
 * Handles the quick-messages editor: edit a message, reset them all, save on back.
 *
 * kONNEXT on message row i (< 10) opens the keyboard titled "kT_POPUP206EditQuickMessage" (keyboard id i, 63
 * characters, key 0x4B included) with the player's message i (cBEOptionInterface_getQuickKeyMessage on the option interface) or, when unset,
 * its localised default. kONPREV asks "kT_POPUP206SaveQuickMessage" (yes / no, default yes, id 0x83A) when mbChanged
 * is set, else switches back to a new cFEStateNetSSXWorld. kONSELECT asks "kT_POPUP206CheckResetMessages" (yes / no,
 * default no, id 0x83B). kONMISC calls cFEStateNet_openMessenger unless mAttrState bits 1-2 are set; kONKEYBOARDEND (keyboard done)
 * stores the edit (cFEStateNetQuickMessages_handleKeyboardText); the rest go to the cFEStateNet handler.
 *
 * @param w  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateNetQuickMessages::onWidgetEvent(cUIThing* w, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONNEXT: {
        unsigned int idx = w->mMiscData;
        if (idx < 10) {
            void* iface = cBE_getInterface_Fv(cBE_getBE(), 4);
            char* name = cBEOptionInterface_getQuickKeyMessage(iface, idx);
            if (name == 0) {
                char msgBuf[0x40];
                cFELocale* locale = SSXApp->FELocale;
                sVEntry<void*(void*, int)>* vt = (sVEntry<void*(void*, int)>*)VPTR_OF(cUILocaleInterface, locale);
                void* obj = vthis(locale, vt[4]);
                void* str = vt[4].fn(obj, cBEOptionInterface_getDefaultQuickKeyMessageHashValue(iface, idx));
                USTR_strcpyW(msgBuf, str);
                this->openKeyboardWithLabelID(0, GetHashValue32(str_kT_POPUP206EditQuickMessage), msgBuf, 0, idx,
                        0x3F);
            } else {
                this->openKeyboardWithLabelID(0, GetHashValue32(str_kT_POPUP206EditQuickMessage), name, 0, idx,
                        0x3F);
            }
            cKeyboardPopup_setIncludeKey(mpKeyboard, 75, 1, 2);
        }
        break;
    }
    case cUIState::kONPREV:
        if (mbChanged != 0) {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 2;
            cPopupInfo* sub = &popup->info;
            int hash = GetHashValue32(str_kT_POPUP206SaveQuickMessage);
            popup->info.mtMessage.eType = 3;
            popup->info.mtMessage.ui = hash;
            sub->setPopupOptionNames2(0, GetHashValue32(str_kT_CMNYes));
            sub->setPopupOptionNames2(1, GetHashValue32(str_kT_CMNNo));
            popup->info.miDefaultOption = 0;
            popup->info.miMiscData = 2106;
            this->showPopup(popup);
        } else {
            cFEStateNet_pushState(this, cFEStateNetSSXWorld_cFEStateNetSSXWorld((cFEStateNet*)cMemMan_alloc(1744,
                    str_cFEStateNetSSXWorld, 0, 0), mpEngine));
        }
        break;
    case cUIState::kONMISC:
        if (!(mAttrState & 6)) {
            this->openMessenger();
        }
        break;
    case cUIState::kONKEYBOARDEND:
        this->handleKeyboardText();
        break;
    case cUIState::kONSELECT: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 2;
        cPopupInfo* sub = &popup->info;
        int hash = GetHashValue32(str_kT_POPUP206CheckResetMessages);
        popup->info.mtMessage.eType = 3;
        popup->info.mtMessage.ui = hash;
        sub->setPopupOptionNames2(0, GetHashValue32(str_kT_CMNYes));
        sub->setPopupOptionNames2(1, GetHashValue32(str_kT_CMNNo));
        popup->info.miMiscData = 2107;
        popup->info.miDefaultOption = 1;
        this->showPopup(popup);
        break;
    }
    default:
        cFEStateNet_onWidgetEvent((cFEStateNet*)this, w, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_handleKeyboardText);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cFEStateNet_createPopup(cFEStateNet* self);
extern "C" void cFEStateNet_showPopup(cFEStateNet* self, cScreenPopup* popup);
void cPopupInfo_setPopupOptionNames2(void* self, int a1, int a2);
extern "C" void cBEOptionInterface_resetQuickKey(void* iface, int i);
extern "C" void cFEStateNetQuickMessages_showMessageRow(cFEStateNetQuickMessages* self, int i);
extern char str_kT_POPUP206EmptyMessages[];
extern char str_kT_BTNOK[];


/**
 * Stores the quick message the player just typed into the slot being edited.
 *
 * The slot is the keyboard popup's miMiscData (mpKeyboard + 0x18); slots 10 and up are ignored. An empty entry shows
 * "kT_POPUP206EmptyMessages" with one "kT_BTNOK" option (miMiscData 0x83C) and calls cBEOptionInterface_resetQuickKey
 * on the slot; otherwise the typed text (mpKeyboard + 0x74) is copied into the 64-byte slot
 * cBEOptionInterface_mOption.szQuickMessage[idx] with strcpy. Either way it sets mbChanged, calls the option
 * interface's (cBE_getInterface kind 4) virtual slot 1 through its vtable at +0xC and redraws the row
 * (cFEStateNetQuickMessages_showMessageRow).
 */
void cFEStateNetQuickMessages::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    unsigned int idx = (unsigned int)keyboard->miMiscData;
    char* name = keyboard->mszEditString;
    if (idx < 10) {
        cBEOptionInterface* iface = (cBEOptionInterface*)((char*)cBE_getInterface_Fv(cBE_getBE(), 4));
        if (strlen(name) == 0) {
            cScreenPopup* pop = (cScreenPopup*)this->createPopup();
            char* sub = (char*)&pop->info;
            pop->info.meType = 1;
            pop->info.mtMessage.ui = GetHashValue32(str_kT_POPUP206EmptyMessages);
            pop->info.mtMessage.eType = 3;
            cPopupInfo_setPopupOptionNames2(sub, 0, GetHashValue32(str_kT_BTNOK));
            pop->info.miMiscData = 2108;
            this->showPopup((cScreenPopup*)pop);
            cBEOptionInterface_resetQuickKey(iface, idx);
        } else {
            char* src = mpKeyboard->mszEditString;
            strcpy(cBEOptionInterface_mOption.szQuickMessage[idx], src);
        }
        mbChanged = 1;
        iface->submit();
        this->showMessageRow(idx);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_onPopupEvent);
#ifdef SKIP_ASM
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateNetQuickMessages_onSaveChangesPopupEvent(cFEStateNetQuickMessages* self, cUIState* a1, int a2);
extern "C" void cFEStateNetQuickMessages_onResetMessagesPopupEvent(cFEStateNetQuickMessages* self, cUIState* a1, int a2);

/**
 * Hands a popup's event in the quick-messages editor to the handler for that popup's id.
 *
 * 0x83A (save) cFEStateNetQuickMessages_onSaveChangesPopupEvent, 0x83B (reset) cFEStateNetQuickMessages_onResetMessagesPopupEvent, any other the cFEStateNet handler (cFEStateNet_onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateNetQuickMessages::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2106:
        this->onSaveChangesPopupEvent(pPopup, Event);
        break;
    case 2107:
        this->onResetMessagesPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet_onPopupEvent(this, pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_onResetMessagesPopupEvent);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBEOptionInterface_resetAllQuickKeys(void* self);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void cFEStateNetQuickMessages_showAllMessageRows(cFEStateNetQuickMessages* self);

/**
 * Popup handler for the quick-messages screen's 0x83B (reset messages) popup: yes restores the default messages.
 *
 * On kONSCREENPOPUPOPTION0 it restores the defaults in the option interface (cBEOptionInterface_resetAllQuickKeys on
 * cBE_getInterface kind 4), sets mbChanged, calls the interface's virtual slot 1, redraws all rows (cFEStateNetQuickMessages_showAllMessageRows) and
 * then runs cFEStateNet_onPopupEvent. Other events only run cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateNetQuickMessages::onResetMessagesPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cBEOptionInterface* iface = (cBEOptionInterface*)cBE_getInterface_Fv(cBE_getBE(), 4);
        cBEOptionInterface_resetAllQuickKeys(iface);
        mbChanged = 1;
        iface->submit();
        showAllMessageRows();
        cFEStateNet_onPopupEvent(this, popup, cUIState::kONSCREENPOPUPOPTION0);
    } else {
        cFEStateNet_onPopupEvent(this, popup, event);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateNetQuickMessages_onSaveChangesPopupEvent);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateOptionsDeviceSelect_cFEStateOptionsDeviceSelect1(void* mem, cUIEngine* engine, int a2, int a3,
        int a4);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" int cFEStateNet_onPopupEvent(void* self, void* a1, int a2);
extern "C" void* cFEStateNetSSXWorld_cFEStateNetSSXWorld(cFEStateNet* self, cUIEngine* a1);
extern const char str_cFEStateOptionsDeviceSelect[];
extern const char str_cFEStateNetSSXWorld[];

/**
 * Popup handler for the quick-messages screen's 0x83A (save changes?) popup: yes goes to the save screen, no back to
 * SSX World.
 *
 * kONSCREENPOPUPOPTION0 runs cFEStateNet_onPopupEvent and switches to a new cFEStateOptionsDeviceSelect (cMemMan_alloc
 * 0x23C, cFEStateOptionsDeviceSelect_cFEStateOptionsDeviceSelect1 with 2, 1, 1); kONSCREENPOPUPOPTION1 runs
 * cFEStateNet_onPopupEvent and switches to a new cFEStateNetSSXWorld (0x6D0). Both switches go through cFEStateNet_pushState.
 * Other events only run cFEStateNet_onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateNetQuickMessages::onSaveChangesPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0:
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, cUIState::kONSCREENPOPUPOPTION0);
        cFEStateNet_pushState(((cFEStateNet*)this), cFEStateOptionsDeviceSelect_cFEStateOptionsDeviceSelect1(cMemMan_alloc(572,
                str_cFEStateOptionsDeviceSelect, 0, 0), mpEngine, 2, 1, 1));
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, cUIState::kONSCREENPOPUPOPTION1);
        cFEStateNet_pushState(((cFEStateNet*)this), cFEStateNetSSXWorld_cFEStateNetSSXWorld((cFEStateNet*)cMemMan_alloc(1744,
                str_cFEStateNetSSXWorld, 0, 0), mpEngine));
        break;
    default:
        cFEStateNet_onPopupEvent(((cFEStateNet*)this), popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_cFEStateStats);
#ifdef SKIP_ASM
// PORT: cFEStateNet_cFEStateNet takes (self, a1, a2); the unit declares it with one arg


/**
 * Constructs the online stats screen state ("249Stats"): overall mode, first result 0, no menus bound yet.
 *
 * Runs the cFEStateNet constructor (cFEStateNet_cFEStateNet, no parent), stores cFEStateStats_vtbl, mbShowTime 1 and
 * mHashName 0x42, and zeroes miMode, miFocusMenu, miFirstResult and mpMenus[4].
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine)
 */
cFEStateStats::cFEStateStats(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mbShowTime = 1;
    mHashName = 66;
    cFEStateStats* feStateStats = this;
    feStateStats->miMode = 0;
    feStateStats->miFocusMenu = 0;
    feStateStats->miFirstResult = 0;
    for (int i = 3; i >= 0; i--) {
        feStateStats->mpMenus[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_cFEStateStats1);
#ifdef SKIP_ASM
/**
 * Constructs the online stats state without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then clears
 * miMode, miFocusMenu and miFirstResult and the four words at +0x6D0, and installs cFEStateStats_vtbl.
 */
cFEStateStats::cFEStateStats() : cFEStateNet(0, 0)
{
    miMode = 0;
    miFocusMenu = (unsigned int)0;
    miFirstResult = 0;
    for (int i = 0; i < 4; i++)
        mpMenus[i] = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void cFEStateStats_fillResultRows(cFEStateStats* self);
extern char str_249Stats[];

/**
 * Opens the "249Stats" screen and, once it exists, fills the result rows (cFEStateStats_fillResultRows).
 */
void cFEStateStats::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, ((cFEStateNet*)this), GetHashValue32(str_249Stats), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
        this->fillResultRows();
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_publishPresence);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_setPresence(void* self, int a1, int a2, int a3, int a4, int a5);

/**
 * Makes sure BuddyMan exists and is started, then sets the player's buddy presence for the stats screen.
 *
 * Same as cFEStateLobbyMenu_publishPresence but with LOCID 5: BuddyMan_setPresence(BuddyMan, 1, 5, 0, 0, 0). cFEStateStats's virtual slot 32,
 * called from cFEStateStats_onGainTransition.
 */
extern "C" void cFEStateStats_publishPresence()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    BuddyMan_setPresence(BuddyMan_mBuddyMan, 1, 5, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Runs one frame of the stats screen: only the cFEStateNet update (cFEStateNet_onUpdate).
 */
void cFEStateStats::onUpdate()
{
    cFEStateNet_onUpdate((cFEStateNet*)this);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_onWidgetCreate);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void cUIMenu_setInputMap(void* self, int a1);
extern "C" void cUIMenu_setScrollableMenu(void* self, unsigned char a1);
extern char str_EventList[];
extern char str_CourseList[];
extern char str_EventLeftArrow[];
extern char str_rankhl[];
extern char str_EventRightArrow[];
extern char str_CourseLeftArrow[];
extern char str_CourseRightArrow[];
extern char str_sliderbox[];
extern char str_slider[];
extern char str_Txt_Overal[];
extern char str_Txt_Race[];
extern char str_Txt_FreeStyle[];
extern char str_Title[];
extern char str_HeadingsMenu[];
extern char str_EventsMenu[];
extern char str_CoursesMenu[];
extern char str_ResultsMenu[];
extern char str_resultsItem0pct_d[];
extern char str_pointsItem0pct_d[];
extern char str_personaItem0pct_d[];

static inline int IsHash_001C2F00(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the stats screen's widgets as the screen creates them.
 *
 * "EventList" and "CourseList" lose attribute bit 0 and get the colour (1, 0, 0, 0) (setColour); the arrows, "rankhl",
 * "sliderbox", "slider" and "Title" are hidden or shown (setVisible: "rankhl", "sliderbox", "slider", "Title" shown,
 * the four arrows hidden). "Txt_Overal", "Txt_Race" and "Txt_FreeStyle" get setFocus(1). "HeadingsMenu",
 * "EventsMenu", "CoursesMenu" and "ResultsMenu" become mpMenus[0..3] (the events and courses menus with
 * mAttrMenu.mDisableDirSound (bit 3) set, the results menu scrollable by 10 rows on input map 1). Every
 * "resultsItem0%d", "pointsItem0%d" and "personaItem0%d" row (0-9) is shown.
 *
 * @param obj  the widget being created (On Tour pWidget)
 */
void cFEStateStats::onWidgetCreate(cUIThing* obj)
{
    if (IsHash_001C2F00(obj->mHashName, str_EventList) || IsHash_001C2F00(obj->mHashName, str_CourseList)) {
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        obj->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    } else if (IsHash_001C2F00(obj->mHashName, str_EventLeftArrow)) {
        obj->setVisible(0);
    } else if (IsHash_001C2F00(obj->mHashName, str_rankhl)) {
        obj->setVisible(1);
    } else if (IsHash_001C2F00(obj->mHashName, str_EventRightArrow)) {
        obj->setVisible(0);
    } else if (IsHash_001C2F00(obj->mHashName, str_CourseLeftArrow)) {
        obj->setVisible(0);
    } else if (IsHash_001C2F00(obj->mHashName, str_CourseRightArrow)) {
        obj->setVisible(0);
    } else if (IsHash_001C2F00(obj->mHashName, str_sliderbox)) {
        obj->setVisible(1);
    } else if (IsHash_001C2F00(obj->mHashName, str_slider)) {
        obj->setVisible(1);
    } else if (IsHash_001C2F00(obj->mHashName, str_Txt_Overal)) {
        obj->setFocus(1);
    } else if (IsHash_001C2F00(obj->mHashName, str_Txt_Race)) {
        obj->setFocus(1);
    } else if (IsHash_001C2F00(obj->mHashName, str_Txt_FreeStyle)) {
        obj->setFocus(1);
    } else if (IsHash_001C2F00(obj->mHashName, str_Title)) {
        obj->setVisible(1);
    } else if (IsHash_001C2F00(obj->mHashName, str_HeadingsMenu)) {
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        obj->setFocus(1);
        mpMenus[0] = (cUIMenu*)obj;
    } else if (IsHash_001C2F00(obj->mHashName, str_EventsMenu)) {
        mpMenus[1] = (cUIMenu*)obj;
        ((cUIMenu*)obj)->mAttrMenu.mDisableDirSound = 1;
    } else if (IsHash_001C2F00(obj->mHashName, str_CoursesMenu)) {
        mpMenus[2] = (cUIMenu*)obj;
        ((cUIMenu*)obj)->mAttrMenu.mDisableDirSound = 1;
    } else if (IsHash_001C2F00(obj->mHashName, str_ResultsMenu)) {
        cUIMenu_setScrollableMenu(obj, 10);
        mpMenus[3] = (cUIMenu*)obj;
        cUIMenu_setInputMap(obj, 1);
        mpMenus[3]->setFocus(1);
    } else {
        char buf[32];
        for (int i = 0; i < 10; i++) {
            sprintf(buf, str_resultsItem0pct_d, i);
            if (IsHash_001C2F00(obj->mHashName, buf)) {
                obj->setVisible(1);
                break;
            }
            sprintf(buf, str_pointsItem0pct_d, i);
            if (IsHash_001C2F00(obj->mHashName, buf)) {
                obj->setVisible(1);
                break;
            }
            sprintf(buf, str_personaItem0pct_d, i);
            if (IsHash_001C2F00(obj->mHashName, buf)) {
                obj->setVisible(1);
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_onGainTransition);
#ifdef SKIP_ASM
/**
 * Prepares the stats screen when it gains focus: virtual slot 32 (cFEStateStats_publishPresence), then mode 0 the first time.
 *
 * @param bFirstTime  nonzero on the first transition (On Tour bFirstTime); selects the overall mode (cFEStateStats_setMode(self,
 *            0))
 * @return always 1
 */
bool cFEStateStats::onGainTransition(int bFirstTime)
{
    publishPresence();
    if (bFirstTime != 0) {
        setMode(0);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_fillResultRows);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
struct cUIText;
extern "C" int LobbyMan_getNumRankRows(void* self);
extern "C" char* LobbyMan_getRankRow(void* self, int idx, int* a, int* b);
extern "C" void cFEStateStats_formatTime(cFEStateStats* self, char* buf, int v);
extern char str_personaItem0pct_i[];
extern char str_resultsItem0pct_i[];
extern char str_pointsItem0pct_i[];
extern char str_sp_s __asm__("str_sp");
extern char str_pct_3d[];

/**
 * Fills the ten rows of the high-score screen from LobbyMan's result list.
 *
 * Does nothing until mpScreen exists. Gets the result count (LobbyMan_getNumRankRows), resizes the "ResultsMenu" scroll range
 * (cUIMenu_setScrollableMenu; 1 when empty) when it changed, and starts at miFirstResult, pulled back so the last page
 * is full when there are more than 10. For each row it fills "personaItem0%i" with the name (entry + 8),
 * "resultsItem0%i" with entry + 4 printed by "%3d" and "pointsItem0%i" with the score printed as a time by
 * cFEStateStats_formatTime when mbShowTime is set, else by "%d" (entry and score from LobbyMan_getRankRow). Rows past the end get
 * str_sp in all three texts, which are then set without the null checks used for filled rows.
 *
 */
void cFEStateStats::fillResultRows()
{
    char name[32];
    char txt[64];
    int score;
    int secondStat;
    if (mpScreen != 0) {
        int n = LobbyMan_getNumRankRows(LobbyMan_mLobbyMan);
        cUIText* obj = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ResultsMenu));
        if (((char*)obj) != 0) {
            if (((cUIMenu*)obj)->mScrollItemNum != n) {
                cUIMenu_setScrollableMenu(obj, n);
                if (n == 0) {
                    cUIMenu_setScrollableMenu(obj, 1);
                }
            }
        }
        int idx = miFirstResult;
        if (n >= 11) {
            if (n - idx <= 10 - 1) {
                idx = n - 10;
            }
        }
        int i;
        int* pb;
        int* pa;
        pa = &score;
        pb = &secondStat;
        for (i = 0; i < 10; i++, idx++) {
            sprintf(name, str_personaItem0pct_i, i);
            cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name));
            sprintf(name, str_resultsItem0pct_i, i);
            cUIText* resultsText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name));
            sprintf(name, str_pointsItem0pct_i, i);
            cUIText* pointsText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(name));
            char* entry = LobbyMan_getRankRow(LobbyMan_mLobbyMan, idx, pa, pb);
            if (entry != 0 && n > 0) {
                if (pointsText != 0) {
                    if (mbShowTime != 0) {
                        formatTime(txt, score);
                    } else {
                        sprintf(txt, str_pct_d_b, score);
                    }
                    cUIText_setAsciiString(pointsText, txt);
                }
                if (uiText != 0) {
                    cUIText_setAsciiString(uiText, entry + 8);
                }
                if (resultsText != 0) {
                    sprintf(txt, str_pct_3d, *(int*)(entry + 4));
                    cUIText_setAsciiString(resultsText, txt);
                }
            } else {
                cUIText_setAsciiString(resultsText, &str_sp_s);
                cUIText_setAsciiString(pointsText, &str_sp_s);
                cUIText_setAsciiString(uiText, &str_sp_s);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP249HighScore[];
extern char str_kT_HELP249HighScoreMessages[];
extern char str_kT_HELPCmnChangeHighlight[];
extern char str_kT_HELPCmnToggleHighlight[];
extern char str_kT_BTNEAMessenger[];
extern char str_kT_HELP249ScrollScore[];
extern char str_kT_HELPCmnPrevious[];

/**
 * Fills the help popup for the high-score screen (cFEStateStats's vtable slot 25).
 *
 * Sets 5 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP249HighScore" (muiScreenName), the description
 * "kT_HELP249HighScoreMessages" and the options "Change highlight" (icon 3), "Toggle highlight" (4),
 * "kT_BTNEAMessenger" (2), "kT_HELP249ScrollScore" (8) and "kT_HELPCmnPrevious" (1) via cFEStateNetHelpPopup_setOption__FPviii.
 *
 * @param popup  the help popup to fill
 */
void cFEStateStats::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 5);
    popup->muiScreenName = GetHashValue32(str_kT_HELP249HighScore);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP249HighScoreMessages));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELPCmnChangeHighlight), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnToggleHighlight), 4);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_BTNEAMessenger), 2);
    cFEStateNetHelpPopup_setOption(popup, 3, GetHashValue32(str_kT_HELP249ScrollScore), 8);
    cFEStateNetHelpPopup_setOption(popup, 4, GetHashValue32(str_kT_HELPCmnPrevious), 1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_onWidgetEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
int GetHashValue32(char* str);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" cUIThing* cUIScreen_getObjectByHashName_3668(void* self, int hash) __asm__("cUIScreen_getObjectByHashName");
extern "C" void cFEStateNet_onWidgetEvent_3668(void* self, void* w, int msg) __asm__("cFEStateNet_onWidgetEvent");
extern "C" void cFEStateNet_pushState_3668(void* self, void* obj) __asm__("cFEStateNet_pushState");
extern "C" void* cFEStateOnlineMainMenu_cFEStateOnlineMainMenu_3668(void* mem, void* a1) __asm__("cFEStateOnlineMainMenu_cFEStateOnlineMainMenu");
extern "C" void cFEStateStats_fillCourseList_3668(void* self) __asm__("cFEStateStats_fillCourseList");
extern "C" int cUIListBox_getCurrentEntryData_3668(void* w) __asm__("cUIListBox_getCurrentEntryData");
extern "C" void cFEStateStats_requestResults_3668(void* self, int v) __asm__("cFEStateStats_requestResults");
extern "C" void cFEStateStats_fillResultRows_3668(void* self) __asm__("cFEStateStats_fillResultRows");
extern "C" void cFEStateNet_openMessenger_3668(void* self) __asm__("cFEStateNet_openMessenger");
extern "C" void cUIThing_getAbsPosition_3668(void* w, void* pos) __asm__("cUIThing_getAbsPosition");
extern "C" int LobbyMan_getNumRankRows_3668(void* p) __asm__("LobbyMan_getNumRankRows");
extern "C" void cFEStateStats_placeScrollSlider_3668(void* self, int idx, int count) __asm__("cFEStateStats_placeScrollSlider");
extern const char str_cFEStateOnlineMainMenu[];
extern char str_EventList[];
extern char str_CourseList[];
extern char str_EventLeftArrow[];
extern char str_EventRightArrow[];
extern char str_CourseLeftArrow[];
extern char str_CourseRightArrow[];
extern char str_Txt_Overal[];
extern char str_Txt_Race[];
extern char str_Txt_FreeStyle[];
extern char str_resultsItem0pct_d[];
extern char str_event_hl[];
extern char str_course_hl[];
extern char str_rankhl[];

struct cVec_3668 {
    float x, y, z, w;
    cVec_3668(float a, float b, float c, float e) { x = a; y = b; z = c; w = e; }
};


class cObj_3668 {
public:
    int pad[2];
    virtual void v01(); virtual void v02(); virtual void v03(); virtual void v04(); virtual void v05();
    virtual void v06(); virtual void v07(); virtual void v08();
    virtual void setVisible(int on);
    virtual void v10();
    virtual void setColor(const cVec_3668& v);
    virtual void v12(); virtual void v13(); virtual void v14(); virtual void v15(); virtual void v16();
    virtual void v17(); virtual void v18(); virtual void v19();
    virtual void getSize(t3Vector* out);
};

// Same slot-9 setVisible, declared with other return types so the two highlight-off arms are not cross-jumped.
class cObjB_3668 {
public:
    int pad[2];
    virtual void v01(); virtual void v02(); virtual void v03(); virtual void v04(); virtual void v05();
    virtual void v06(); virtual void v07(); virtual void v08();
    virtual float setVisible(int on);
};

class cObjC_3668 {
public:
    int pad[2];
    virtual void v01(); virtual void v02(); virtual void v03(); virtual void v04(); virtual void v05();
    virtual void v06(); virtual void v07(); virtual void v08();
    virtual double setVisible(int on);
};

static inline cObj_3668* getObj_3668(cUIState* self, char* name)
{
    return (cObj_3668*)cUIScreen_getObjectByHashName_3668(self->mpScreen, GetHashValue32(name));
}

static inline int isButton_3668(cObj_3668* w, char* name)
{
    int id = ((cUIThing*)w)->mHashName;
    return id == GetHashValue32(name);
}

/**
 * Handles the stats screen's widget events: the event and course lists, the mode headings and the result rows.
 *
 * kONPREV returns to cFEStateOnlineMainMenu. kONCHANGE on "EventList" calls cFEStateStats_fillCourseList, on "CourseList" picks the
 * course (cFEStateStats_requestResults with the selected id) and refills the rows; it then falls through into kONGAINFOCUS.
 * kONGAINFOCUS on "Txt_Overal" / "Txt_Race" / "Txt_FreeStyle" selects mode 0 / 1 / 2 (cFEStateStats_setMode); on "EventList" /
 * "CourseList" whitens the list and shows its arrows and highlight ("event_hl" / "course_hl"); on "resultsItem0%d" row
 * i moves "rankhl" next to the row (x - 40, y - height + 14), shows it and shows result i + miFirstResult
 * (cFEStateStats_placeScrollSlider). kONLOSEFOCUS restores white on the current mode's heading and, on the lists, sets colour (1, 0, 0,
 * 0) and hides the arrows and highlight. kONMISC calls cFEStateNet_openMessenger unless mAttrState bits 1-2 are set; kONNEXT is
 * ignored. Events 9, 1, 2 and any other also go to the cFEStateNet handler (cFEStateNet_onWidgetEvent).
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateStats::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cObj_3668* w = (cObj_3668*)pWidget;
    cObj_3668* shownObj;
    cObjB_3668* hiddenObj;
    if (w == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONPREV:
        cFEStateNet_pushState_3668(((char*)this), cFEStateOnlineMainMenu_cFEStateOnlineMainMenu_3668(cMemMan_alloc(1744, str_cFEStateOnlineMainMenu, 0, 0), mpEngine));
        return;
    case cUIState::kONCHANGE:
        if (isButton_3668(w, str_EventList)) {
            cFEStateStats_fillCourseList_3668(((char*)this));
        } else if (isButton_3668(w, str_CourseList)) {
            cFEStateStats_requestResults_3668(((char*)this), cUIListBox_getCurrentEntryData_3668(w));
            cFEStateStats_fillResultRows_3668(((char*)this));
        }
    case cUIState::kONGAINFOCUS:
        if (mpScreen == 0) {
            return;
        }
        if (isButton_3668(w, str_Txt_Overal)) {
            setMode(0);
        } else if (isButton_3668(w, str_Txt_FreeStyle)) {
            setMode(2);
        } else if (isButton_3668(w, str_Txt_Race)) {
            setMode(1);
        } else if (isButton_3668(w, str_EventList)) {
            w->setColor(cVec_3668(1.0f, 1.0f, 1.0f, 1.0f));
            shownObj = getObj_3668(this, str_EventRightArrow);
            shownObj->setVisible(1);
            shownObj = getObj_3668(this, str_EventLeftArrow);
            shownObj->setVisible(1);
            shownObj = getObj_3668(this, str_event_hl);
            shownObj->setVisible(1);
        } else if (isButton_3668(w, str_CourseList)) {
            w->setColor(cVec_3668(1.0f, 1.0f, 1.0f, 1.0f));
            shownObj = getObj_3668(this, str_CourseRightArrow);
            shownObj->setVisible(1);
            shownObj = getObj_3668(this, str_CourseLeftArrow);
            shownObj->setVisible(1);
            shownObj = getObj_3668(this, str_course_hl);
            shownObj->setVisible(1);
        } else {
            char buf[0x20];
            for (int i = 0; i < 10; i++) {
                sprintf(buf, str_resultsItem0pct_d, i);
                if (isButton_3668(w, buf)) {
                    t3Vector pos;
                    t3Vector size;
                    cObj_3668* rankHighlight = getObj_3668(this, str_rankhl);
                    cUIThing_getAbsPosition_3668(w, &pos);
                    w->getSize(&size);
                    pos.y = pos.y - size.y + 14.0f;
                    pos.x = pos.x + -40.0f;
                    ((cUIThing*)rankHighlight)->mPosition = pos;
                    rankHighlight->setVisible(1);
                    cFEStateStats_placeScrollSlider_3668(((char*)this), i + miFirstResult, LobbyMan_getNumRankRows_3668(LobbyMan_mLobbyMan));
                    break;
                }
            }
        }
        break;
    case cUIState::kONLOSEFOCUS:
        if (isButton_3668(w, str_Txt_Overal)) {
            if (miMode != 0) {
                break;
            }
            w->setColor(cVec_3668(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (isButton_3668(w, str_Txt_FreeStyle)) {
            if (miMode != 2) {
                break;
            }
            w->setColor(cVec_3668(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (isButton_3668(w, str_Txt_Race)) {
            if (miMode != 1) {
                break;
            }
            w->setColor(cVec_3668(1.0f, 1.0f, 1.0f, 1.0f));
        } else if (isButton_3668(w, str_EventList)) {
            w->setColor(cVec_3668(1.0f, 0.0f, 0.0f, 0.0f));
            hiddenObj = (cObjB_3668*)getObj_3668(this, str_EventRightArrow);
            hiddenObj->setVisible(0);
            hiddenObj = (cObjB_3668*)getObj_3668(this, str_EventLeftArrow);
            hiddenObj->setVisible(0);
            hiddenObj = (cObjB_3668*)getObj_3668(this, str_event_hl);
            hiddenObj->setVisible(0);
        } else if (isButton_3668(w, str_CourseList)) {
            w->setColor(cVec_3668(1.0f, 0.0f, 0.0f, 0.0f));
            hiddenObj = (cObjB_3668*)getObj_3668(this, str_CourseRightArrow);
            ((cObjC_3668*)hiddenObj)->setVisible(0);
            hiddenObj = (cObjB_3668*)getObj_3668(this, str_CourseLeftArrow);
            ((cObjC_3668*)hiddenObj)->setVisible(0);
            hiddenObj = (cObjB_3668*)getObj_3668(this, str_course_hl);
            ((cObjC_3668*)hiddenObj)->setVisible(0);
        }
        break;
    case cUIState::kONMISC:
        if ((mAttrState & 6) == 0) {
            cFEStateNet_openMessenger_3668(((char*)this));
        }
        return;
    case cUIState::kONNEXT:
        return;
    default:
        goto other;
    }
    cFEStateNet_onWidgetEvent_3668(((char*)this), w, msg);
    return;
other:
    cFEStateNet_onWidgetEvent_3668(((char*)this), w, msg);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_placeScrollSlider);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern char str_sliderbox[];
extern char str_slider[];


/**
 * Positions the high-score screen's scroll slider for row @p pos of @p count.
 *
 * Does nothing without mpScreen, when pos < 0, pos > count or count <= 0, or when "sliderbox" (the track) or "slider"
 * (the thumb) is missing. The thumb's mPosition.y becomes track y + pos * (track height - 17) / (count - 1, or 1 for a
 * single row) + 20, height taken from the track's getSize (virtual slot 20). Both widgets are then shown
 * (setVisible(1)).
 *
 * @param pos  the row the slider should point at
 * @param count  the number of rows
 */
void cFEStateStats::placeScrollSlider(int pos, int count)
{
    if (mpScreen == 0) return;
    if (pos < 0) return;
    if (count < pos) return;
    if (count <= 0) return;
    cUIThing* track = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_sliderbox));
    cUIThing* thumb = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_slider));
    if (thumb == 0) return;
    if (track == 0) return;
    t3Vector size;
    track->getSize(&size);
    t3Vector trackPos = track->mPosition;
    float fpos = (float)pos;
    if (count >= 2) count--;
    float step = (size.y + -17.0f) / (float)count;
    t3Vector np = thumb->mPosition;
    np.y = trackPos.y + fpos * step + 20.0f;
    thumb->mPosition = np;
    thumb->setVisible(1);
    track->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_setMode);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
void cUIText_setUnicodeStringByID(cUIText* self, int id);
extern "C" void cFEStateStats_showEventPickers(cFEStateStats* self, int on);
extern "C" void cFEStateStats_fillEventList(cFEStateStats* self);
extern "C" void cFEStateStats_requestResults(cFEStateStats* self, int idx);
extern char str_Txt_FreeStyle[];
extern char str_Txt_Overal[];
extern char str_Txt_Race[];
extern char str_Overal_hl[];
extern char str_Race_hl[];
extern char str_Freestyle_hl[];
extern char str_Txt_TimePoints[];
extern char str_kT_OVRCMNPoints[];
extern char str_kT_OVRCMNTime[];

static inline cUIText* Find_001C3EE8(cUIState* self, char* name)
{
    return cUIScreen_getObjectByHashName(self->mpScreen, GetHashValue32(name));
}

/**
 * Switches the high-score screen between overall (0), race (1) and freestyle (2) results.
 *
 * Stores @p mode in miMode (remembering whether it changed) and, once mpScreen exists: sets "Txt_Overal", "Txt_Race"
 * and "Txt_FreeStyle" to white (virtual slot 11; all three get the same colour in every mode), shows only the matching
 * highlight ("Overal_hl", "Race_hl", "Freestyle_hl") and sets "Txt_TimePoints" to "kT_OVRCMNTime" for race or
 * "kT_OVRCMNPoints" otherwise. mbShowTime becomes 1 for race and 0 otherwise. Race and freestyle show the event and
 * course widgets (cFEStateStats_showEventPickers with 1) and refill the event list (cFEStateStats_fillEventList) when the mode changed; overall hides
 * them and calls cFEStateStats_requestResults(self, 0).
 *
 * @param mode  0 overall, 1 race, 2 freestyle
 */
void cFEStateStats::setMode(int mode)
{
    int changed = miMode != mode;
    miMode = mode;
    if (mpScreen == 0) {
        return;
    }
    cUIText* widget;
    switch (mode) {
    case 2:
        mbShowTime = 0;
        showEventPickers(1);
        widget = Find_001C3EE8(this, str_Txt_FreeStyle);
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, str_Txt_Overal);
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, str_Txt_Race);
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, str_Overal_hl);
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = Find_001C3EE8(this, str_Race_hl);
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = Find_001C3EE8(this, str_Freestyle_hl);
        if (widget != 0) {
            widget->setVisible(1);
        }
        {
            cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Txt_TimePoints));
            if (uiText != 0) {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_OVRCMNPoints));
            }
        }
        if (changed) {
            fillEventList();
        }
        break;
    case 0:
        mbShowTime = 0;
        showEventPickers(0);
        widget = Find_001C3EE8(this, str_Txt_Overal);
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, str_Txt_FreeStyle);
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, str_Txt_Race);
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, str_Overal_hl);
        if (widget != 0) {
            widget->setVisible(1);
        }
        widget = Find_001C3EE8(this, str_Race_hl);
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = Find_001C3EE8(this, str_Freestyle_hl);
        if (widget != 0) {
            widget->setVisible(0);
        }
        {
            cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Txt_TimePoints));
            if (uiText != 0) {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_OVRCMNPoints));
            }
        }
        requestResults(0);
        break;
    case 1:
        mbShowTime = 1;
        showEventPickers(1);
        widget = Find_001C3EE8(this, str_Txt_Race);
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, str_Txt_Overal);
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, str_Txt_FreeStyle);
        if (widget != 0) {
            widget->setColour(tARGB(1.0f, 1.0f, 1.0f, 1.0f));
        }
        widget = Find_001C3EE8(this, str_Overal_hl);
        if (widget != 0) {
            widget->setVisible(0);
        }
        widget = Find_001C3EE8(this, str_Race_hl);
        if (widget != 0) {
            widget->setVisible(1);
        }
        widget = Find_001C3EE8(this, str_Freestyle_hl);
        if (widget != 0) {
            widget->setVisible(0);
        }
        {
            cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_Txt_TimePoints));
            if (uiText != 0) {
                cUIText_setUnicodeStringByID(uiText, GetHashValue32(str_kT_OVRCMNTime));
            }
        }
        if (changed) {
            fillEventList();
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_showEventPickers);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern char str_Txt_event[];
extern char str_EventsMenu[];
extern char str_EventList[];
extern char str_txt_Course[];
extern char str_CoursesMenu[];
extern char str_CourseList[];
extern char str_coursebox[];
extern char str_eventbox[];
extern char str_event_hl[];
extern char str_course_hl[];

static inline void Show_001C4538(cUIState* self, char* name, int on)
{
    cUIThing* o = (cUIThing*)cUIScreen_getObjectByHashName(self->mpScreen, GetHashValue32(name));
    if (o != 0) {
        o->setVisible(on);
    }
}

/**
 * Shows or hides the event and course pickers of the high-score screen.
 *
 * Once mpScreen exists, calls virtual slot 9 with @p on on "Txt_event", "EventsMenu", "EventList", "txt_Course",
 * "CoursesMenu", "CourseList", "coursebox" and "eventbox" when found; when hiding it also hides "event_hl" and
 * "course_hl".
 *
 * @param on  1 to show, 0 to hide
 */
void cFEStateStats::showEventPickers(int on)
{
    if (mpScreen == 0) {
        return;
    }
    Show_001C4538(this, str_Txt_event, on);
    Show_001C4538(this, str_EventsMenu, on);
    Show_001C4538(this, str_EventList, on);
    Show_001C4538(this, str_txt_Course, on);
    Show_001C4538(this, str_CoursesMenu, on);
    Show_001C4538(this, str_CourseList, on);
    Show_001C4538(this, str_coursebox, on);
    Show_001C4538(this, str_eventbox, on);
    if (on == 0) {
        Show_001C4538(this, str_event_hl, 0);
        Show_001C4538(this, str_course_hl, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_fillEventList);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* self, const char* text, int data);
extern "C" int cUIListBox_addEntryByStringID(void* box, int id, int a2);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" const char* cBENewRaceInterface_getModeName1(void* iface, int id);
extern "C" void cFEStateStats_fillCourseList(cFEStateStats* self);
extern "C" void cUIListBox_deleteAllEntries(void* self);
extern char str_EventList[];
extern char str_kT_CMNBackCountry[];
extern int D_0046DB98[];
extern int D_0046DB88[];

/**
 * Refills the high-score screen's "EventList" box with the events of the current mode.
 *
 * Does nothing when the box is missing. Mode 0 clears it (cUIListBox_deleteAllEntries) and calls slot 8 with 1. Mode 1 clears it,
 * calls slot 8 with 0 and adds the 2 event ids of D_0046DB98; mode 2 does the same with the 4 ids of D_0046DB88. Id 4
 * is added as "kT_CMNBackCountry" by string id, the others by the name cBENewRaceInterface_getModeName1 returns from cBE_getInterface kind
 * 0; each entry's data is its id. Modes 1 and 2 then call cFEStateStats_fillCourseList.
 */
void cFEStateStats::fillEventList()
{
    cUIThing* box = (cUIThing*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EventList));
    if (box == 0) {
        return;
    }
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 0);
    switch (miMode) {
    case 0:
        cUIListBox_deleteAllEntries(box);
        box->setStatic(1);
        break;
    case 1:
        cUIListBox_deleteAllEntries(box);
        box->setStatic(0);
        for (int i = 0; i < 2; i++) {
            int id = D_0046DB98[i];
            if (id == 4) {
                cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNBackCountry), 4);
            } else {
                cUIListBox_addEntryByAsciiString(box, cBENewRaceInterface_getModeName1(iface, id), id);
            }
        }
        fillCourseList();
        break;
    case 2:
        cUIListBox_deleteAllEntries(box);
        box->setStatic(0);
        for (int j = 0; j < 4; j++) {
            int id = D_0046DB88[j];
            if (id == 4) {
                cUIListBox_addEntryByStringID(box, GetHashValue32(str_kT_CMNBackCountry), 4);
            } else {
                cUIListBox_addEntryByAsciiString(box, cBENewRaceInterface_getModeName1(iface, id), id);
            }
        }
        fillCourseList();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_fillCourseList);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* self, const char* text, int data);
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" const char* cBENewRaceInterface_getLocationName(void* iface, int id);
extern "C" void cFEStateStats_fillResultRows(cFEStateStats* self);
extern "C" void cFEStateStats_requestResults(cFEStateStats* self, int idx);
extern "C" void cUIListBox_deleteAllEntries(void* self);
extern "C" int cUIListBox_getCurrentEntryData(void* a);
extern "C" void cUIListBox_setCurrentEntryByIndex(void* self, int a1);
extern char str_EventList[];
extern char str_CourseList[];
extern char str_ResultsMenu[];


/**
 * Refills the high-score screen's "CourseList" with the courses of the selected event and asks for the first one's
 * results.
 *
 * Reads the selected "EventList" entry's data (the event key), clears "CourseList" (cUIListBox_deleteAllEntries) and
 * walks the 29 entries of cFEStateStats_courseTable: each with that miEvent and miMode is added with its location name
 * (cBENewRaceInterface_getLocationName on cBE_getInterface kind 0) and its miRankSlot. When the first match's
 * miRankSlot is in 0..28 it requests those results (cFEStateStats_requestResults), selects course 0 and row 0 of
 * "ResultsMenu". Finally redraws the rows (cFEStateStats_fillResultRows). Likely bug: with no matching entry the
 * first-match copy is never written, so the range test reads an uninitialised local. Returns early when either list box
 * is missing.
 */
void cFEStateStats::fillCourseList()
{
    cUIText* box = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_EventList));
    if (box == 0) {
        return;
    }
    int key = cUIListBox_getCurrentEntryData(box);
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 0);
    box = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_CourseList));
    if (box == 0) {
        return;
    }
    cUIListBox_deleteAllEntries(box);
    int found = 0;
    sStatsCourseEntry first;
    int i;
    for (i = 0; i < 29; i++) {
        sStatsCourseEntry courseEntry = cFEStateStats_courseTable[i];
        if (courseEntry.miEvent == key && courseEntry.miMode == miMode) {
            cUIListBox_addEntryByAsciiString(box, cBENewRaceInterface_getLocationName(iface, courseEntry.miLocation),
                                             courseEntry.miRankSlot);
            if (!found) {
                first = courseEntry;
                found = 1;
            }
        }
    }
    if (first.miRankSlot >= 0) {
        if (first.miRankSlot < 29) {
            requestResults(first.miRankSlot);
            cUIListBox_setCurrentEntryByIndex(box, 0);
            cUIMenu_setSelectedByIndex(cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ResultsMenu)), 0);
        }
    }
    fillResultRows();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_requestResults);
#ifdef SKIP_ASM
extern "C" void LobbyMan_selectRankList(void* self, int slot);

/**
 * Resets the results scroll offset (miFirstResult = 0) and asks LobbyMan for the results of @p slot (LobbyMan_selectRankList).
 *
 * @param slot  the course / ranking id whose results to fetch
 */
void cFEStateStats::requestResults(int slot)
{
    miFirstResult = 0;
    LobbyMan_selectRankList(LobbyMan_mLobbyMan, slot);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_onWidgetMenu);
#ifdef SKIP_ASM
extern "C" void cFEStateStats_fillResultRows(cFEStateStats* self);

/**
 * Handles a menu event on the stats screen: scrolling the results refills the rows.
 *
 * kSCROLLUPDATE stores @p index in miFirstResult and refills the rows (cFEStateStats_fillResultRows); kONNEXT is refused.
 *
 * @param pMenu  the menu (On Tour pMenu); not used
 * @param Event  the menu event (On Tour Event)
 * @param index  the menu's new index (On Tour index): the first result row shown
 * @return 0x100 for kONNEXT, otherwise 0x101
 */
int cFEStateStats::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    switch (Event) {
    case cUIMenu::kONNEXT:
        return 0x100;
    case cUIMenu::kSCROLLUPDATE:
        miFirstResult = index;
        this->fillResultRows();
        break;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_onInputAlways);
#ifdef SKIP_ASM
// PORT: cUIState_onInputAlways__FPv is called with (self, pad) here; bind the 2-arg form to that symbol.
void cUIState_onInputAlways_2(void* self, void* pad) __asm__("cUIState_onInputAlways__FPv");
extern "C" void cFEStateStats_focusNextMenu(cFEStateStats* self);
extern "C" void cFEStateStats_focusPrevMenu(cFEStateStats* self);

struct sVE1C4BD8 {
    short delta;
    short index;
    int (*fn)(void*);
};

static inline int Pad1C4BD8(cUIInput* pad, int slot)
{
    sVE1C4BD8* vt = (sVE1C4BD8*)VPTR_OF(cUIInput, pad);
    return vt[slot].fn(vthis(pad, vt[slot]));
}

/**
 * Handles raw input on the stats screen: up and down move the focus between its menus.
 *
 * After the cUIState handler, when any of the input's slots 17-20 (isUp, isDown, isLeft, isRight in On Tour's
 * cUIInput order) is set and miFocusMenu < 3, up calls cFEStateStats_focusPrevMenu and down cFEStateStats_focusNextMenu; left and right are
 * tested but do nothing.
 *
 * @param pInput  the UI input (On Tour cUIInput* pInput)
 */
void cFEStateStats::onInputAlways(cUIInput* pInput)
{
    cUIState_onInputAlways_2(this, pInput);
    if ((Pad1C4BD8(pInput, 17) || Pad1C4BD8(pInput, 18) || Pad1C4BD8(pInput, 20) || Pad1C4BD8(pInput, 19)) &&
        miFocusMenu < 3) {
        if (Pad1C4BD8(pInput, 17)) {
            focusPrevMenu();
        } else if (Pad1C4BD8(pInput, 18)) {
            focusNextMenu();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_onNetEvent);
#ifdef SKIP_ASM
extern "C" void cUIMenu_setSelectedByIndex(void* menu, unsigned char idx);

/**
 * Handles net events for the high-score screen (cFEStateStats's vtable slot 31): 0xE1 (results arrived) redraws.
 *
 * On kNetEvent_RankListUpdate it refills the rows (cFEStateStats_fillResultRows) and selects row 0 of mpMenus[3] ("ResultsMenu");
 * anything else goes to cFEStateNet::onNetEvent.
 *
 * @param msg   the net event id
 * @param data  the event's data, passed on to cFEStateNet::onNetEvent
 * @return 0 for kNetEvent_RankListUpdate, else cFEStateNet::onNetEvent's result
 */
int cFEStateStats::onNetEvent(int msg, void* data)
{
    if (msg == kNetEvent_RankListUpdate) {
        fillResultRows();
        cUIMenu_setSelectedByIndex(mpMenus[3], 0);
        return 0;
    }
    return cFEStateNet::onNetEvent(msg, data);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_focusNextMenu);
#ifdef SKIP_ASM
extern cUISoundInterface gUISoundNull;


/**
 * Moves the high-score screen's focus to the next menu (down), skipping menus that cannot take it.
 *
 * Plays the UI sound (the engine's sound object at mpEngine + 0x14, or gUISoundNull; its virtual slot 2 with 1). Unless
 * the focus is on menu 3, the focused mpMenus entry gets virtual slot 7 with 0. miFocusMenu then steps forward,
 * wrapping 4 to 0. Menu 3 ("ResultsMenu") is given slot 7 with 1 and skipped by calling itself again; menus 0-2 take
 * the focus (slot 7 with 1) only when bit 6 of their flags word (+0x14) is set, otherwise it recurses (playing the
 * sound again). Likely bug: it never returns if no menu 0-2 has bit 6 set.
 */
void cFEStateStats::focusNextMenu()
{
    cUISoundInterface* snd = mpEngine->mpSound;
    if (snd == 0) snd = &gUISoundNull;
    if (snd != 0) {
        snd->playSound(1);
    }
    if (miFocusMenu != 3) {
        mpMenus[miFocusMenu]->setFocus(0);
    }
    miFocusMenu += 1;
    if (miFocusMenu >= 4) {
        miFocusMenu = 0;
    }
    if (miFocusMenu == 3) {
        mpMenus[3]->setFocus(1);
        focusNextMenu();
    } else {
        cUIMenu* item = mpMenus[miFocusMenu];
        if (item->mAttr.isVisible()) {
            item->setFocus(1);
        } else {
            focusNextMenu();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_focusPrevMenu);
#ifdef SKIP_ASM
extern cUISoundInterface gUISoundNull;


/**
 * Moves the high-score screen's focus to the previous menu (up), skipping menus that cannot take it.
 *
 * The mirror of cFEStateStats_focusNextMenu: miFocusMenu steps back, wrapping from 0 (unsigned underflow) to 3; menu 3 is shown and
 * skipped, menus 0-2 need bit 6 of their flags word, otherwise it recurses.
 */
void cFEStateStats::focusPrevMenu()
{
    cUISoundInterface* snd = mpEngine->mpSound;
    if (snd == 0) snd = &gUISoundNull;
    if (snd != 0) {
        snd->playSound(1);
    }
    if (miFocusMenu != 3) {
        mpMenus[miFocusMenu]->setFocus(0);
    }
    miFocusMenu -= 1;
    if (miFocusMenu >= 4) {
        miFocusMenu = 3;
    }
    if (miFocusMenu == 3) {
        mpMenus[3]->setFocus(1);
        focusPrevMenu();
    } else {
        cUIMenu* item = mpMenus[miFocusMenu];
        if (item->mAttr.isVisible()) {
            item->setFocus(1);
        } else {
            focusPrevMenu();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateStats_formatTime);
#ifdef SKIP_ASM
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern char str_pct_02d_pct_02d_pct_02d_pct_02d[];
extern char str_pct_02d_pct_02d_pct_02d[];

/**
 * Formats a frame count (60 per second) as a time.
 *
 * Seconds = frames / 60; milliseconds come from the fractional part. Prints hours, minutes, seconds and milliseconds as
 * "%02d" groups (str_pct_02d_pct_02d_pct_02d_pct_02d) when there is at least one hour, else minutes, seconds and
 * milliseconds (str_pct_02d_pct_02d_pct_02d).
 *
 * @param buf  the output text buffer
 * @param frames  the time in 1/60 s frames
 */
void cFEStateStats::formatTime(char* buf, int frames)
{
    float seconds = frames * (1.0f / 60.0f);
    int ms = (int)((seconds - (int)seconds) * 1000.0f);
    int secs = (int)seconds;
    int mins = secs / 60;
    int hours = mins / 60;
    secs -= mins * 60;
    mins -= hours * 60;
    if (hours > 0) {
        sprintf(buf, str_pct_02d_pct_02d_pct_02d_pct_02d, hours, mins, secs, ms);
    } else {
        sprintf(buf, str_pct_02d_pct_02d_pct_02d, mins, secs, ms);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetNews_cFEStateNetNews);
#ifdef SKIP_ASM
/**
 * Constructs the server-news state: cFEStateNet constructor with no parent, mHashName 0x43 and its vtable.
 *
 * 0x43 is also cFEStateOnlineAgreement's mHashName.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateNetNews::cFEStateNetNews(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 67;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetNews_cFEStateNetNews1);
#ifdef SKIP_ASM
/**
 * Constructs a cFEStateNetNews without an engine or owner: the cFEStateNet constructor with (0, 0), then its vtable.
 */
cFEStateNetNews::cFEStateNetNews() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetNews_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void LobbyMan_requestNews(void* self, int a1);
extern char str_252News[];

/**
 * Creates the "252News" screen; when it exists, plays it and asks LobbyMan for the news (LobbyMan_requestNews(.., 1)).
 */
void cFEStateNetNews::onCreateScreen()
{
    void* engine = mpEngine;
    void* screen = cUIEngine_addScreenByHashName(engine, this, GetHashValue32(str_252News), 0);
    mpScreen = (cUIScreen*)screen;
    if (screen != 0) {
        cUIScreen_playFrame(screen, 0, 0);
        LobbyMan_requestNews(LobbyMan_mLobbyMan, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetNews_publishPresence);
#ifdef SKIP_ASM
extern "C" void BuddyMan_createInstance();
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void BuddyMan_reconnect(void* self);
extern "C" void LobbyMan_disconnect(void* self);
extern "C" void BuddyMan_setPresence(void* self, int a1, int a2, int a3, int a4, int a5);

/**
 * Makes sure BuddyMan exists and is started, then sets the player's buddy presence for this screen.
 *
 * Same as cFEStateLobbyMenu_publishPresence but with LOCID 4: BuddyMan_setPresence(BuddyMan, 1, 4, 0, 0, 0). Referenced only from a vtable.
 */
extern "C" void cFEStateNetNews_publishPresence()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan_createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_reconnect(BuddyMan_mBuddyMan);
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_disconnect(LobbyMan_mLobbyMan);
    }
    BuddyMan_setPresence(BuddyMan_mBuddyMan, 1, 4, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetNews_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Updates the state: just the cFEStateNet update.
 */
void cFEStateNetNews::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetNews_onGainTransition);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strlen(const char* s);
extern char str_NewsSlider[];
extern char str_ChatUpArrow[];
extern char str_ChatDownArrow[];
extern char str_slideroutline2[];
extern char str_TextScroll_News[];
extern char str_top_arrow[];
extern char str_bot_arrow[];

/**
 * Wires the news scroll bar to its text the first time the screen opens.
 *
 * "NewsSlider" gets the arrows "ChatUpArrow" / "ChatDownArrow", the highlight names "top arrow" / "bot arrow" (+0x8C
 * / +0xA5, copied when at most 24 characters) and the outline "slideroutline2"; "TextScroll_News" gets the slider
 * (+0xB8) and focus. The slider is made visible only when found, although it was already written to before that
 * check.
 *
 * @param on  nonzero the first time the state opens (On Tour bFirstTime)
 * @return 0
 */
bool cFEStateNetNews::onGainTransition(int on)
{
    if (on) {
        cUIScrollBar* scrollBar = (cUIScrollBar*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_NewsSlider));
        cUIText* uiText = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ChatUpArrow));
        cUIText* downArrow = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_ChatDownArrow));
        cUIText* hideOnEmpty = cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_slideroutline2));
        scrollBar->mpUpArrow = (cUIThing*)uiText;
        scrollBar->mpDownArrow = (cUIThing*)downArrow;
        if ((unsigned int)strlen(str_top_arrow) > 24) {
            scrollBar->mszUpAnimation[0] = 0;
        } else {
            strcpy(scrollBar->mszUpAnimation, str_top_arrow);
        }
        if ((unsigned int)strlen(str_bot_arrow) > 24) {
            scrollBar->mszDownAnimation[0] = 0;
        } else {
            strcpy(scrollBar->mszDownAnimation, str_bot_arrow);
        }
        scrollBar->mpHideOnEmpty = (cUIThing*)hideOnEmpty;
        cUITextScroll* textScroll =
                (cUITextScroll*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextScroll_News));
        textScroll->mpScrollBar = scrollBar;
        textScroll->setFocus(1);
        if (scrollBar) {
            scrollBar->setVisible(1);
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetNews_onWidgetCreate);
#ifdef SKIP_ASM
extern char str_NewsMenu[];
int GetHashValue32(char* str);

/**
 * Gives "NewsMenu" the focus (slot 7, setFocus(1)) as the screen creates it.
 *
 * @param item  the widget being created (On Tour pWidget)
 */
void cFEStateNetNews::onWidgetCreate(cUIThing* item)
{
    int hash = item->mHashName;
    if (hash == GetHashValue32(str_NewsMenu)) {
        item->setFocus(1);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feasyncfile", cFEStateNetNews_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void cFEStateNet_onWidgetEvent(cFEStateNet* self, cUIThing* a1, int msg);
extern "C" void cFEStateNet_pushState(void* self, void* obj);
extern "C" void cFEStateNet_openMessenger(cFEStateNet* self);
extern "C" void* cFEStateNetSSXWorld_cFEStateNetSSXWorld(cFEStateNet* self, cUIEngine* a1);
extern const char str_cFEStateNetSSXWorld[];

/**
 * Handles the news screen: back returns to a new cFEStateNetSSXWorld; select (kONNEXT) is ignored.
 *
 * A null widget is ignored. kONMISC calls cFEStateNet_openMessenger unless mAttrState bits 1-2 are set; the rest go to the
 * cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateNetNews::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    if (pWidget != 0) {
        switch (msg) {
        case cUIState::kONMISC:
            if ((mAttrState & 6) == 0) {
                openMessenger();
            }
            break;
        case cUIState::kONPREV:
            cFEStateNet_pushState(this, cFEStateNetSSXWorld_cFEStateNetSSXWorld((cFEStateNet*)cMemMan_alloc(1744,
                    str_cFEStateNetSSXWorld, 0, 0), mpEngine));
            break;
        case cUIState::kONNEXT:
            break;
        default:
            cFEStateNet_onWidgetEvent(this, pWidget, msg);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetNews_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Menu events on the news screen: kSCROLLUPDATE (scrolled) returns 0, any other 0x101.
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (On Tour Event)
 * @return 0 for kSCROLLUPDATE, else 0x101
 */
int cFEStateNetNews::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    return Event == cUIMenu::kSCROLLUPDATE ? 0 : 257;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetNews_onNetEvent);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
struct cUIText;
struct cBXString;
extern "C" cUIText* cUIScreen_getObjectByHashName(void* screen, int hash);
int cBXString_find(cBXString* self, char ch, int len);
extern "C" void cBXString_setAt(cBXString* self, int idx, char ch);
extern "C" void cUITextScroll_addAsciiString(cUITextScroll* text, char* str);
// PORT: unit declares cFEStateNet_onNetEvent with one arg; the handler passes (self, a1, a2) through
extern char str_TextScroll_News[];


/**
 * Handles net events for the server-news screen: kNetEvent_News (news text arrived) adds the text to "TextScroll_News".
 *
 * For kNetEvent_News, when the "TextScroll_News" widget exists, copies the message text (online_NewsEvent mText) into a
 * cBXString and, working from the last newline back, turns each "\n\n" pair into "\r\r" and every other single '\n'
 * into a space, then appends it to the scroller (cUITextScroll_addAsciiString). Other ids go to cFEStateNet_onNetEvent.
 *
 * @param msg  the net event id
 * @param data  the event's message (an online_NewsEvent for kNetEvent_News)
 * @return 0 for kNetEvent_News, else cFEStateNet_onNetEvent's result
 */
int cFEStateNetNews::onNetEvent(int msg, void* data)
{
    if (msg == kNetEvent_News) {
        cUITextScroll* text = (cUITextScroll*)cUIScreen_getObjectByHashName(mpScreen, GetHashValue32(str_TextScroll_News));
        if (text != 0) {
            cBXString newsStr(((online_NewsEvent*)data)->mText);
            int pos;
            while ((pos = cBXString_find((cBXString*)&newsStr, '\n', 0)) != -1) {
                int next = pos + 1;
                if (newsStr.Str[next] == '\n') {
                    cBXString_setAt((cBXString*)&newsStr, pos, '\r');
                    cBXString_setAt((cBXString*)&newsStr, next, '\r');
                } else {
                    cBXString_setAt((cBXString*)&newsStr, pos, ' ');
                }
            }
            cUITextScroll_addAsciiString(text, newsStr.Str);
            return 0;
        }
    } else {
        return cFEStateNet::onNetEvent(msg, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cFEStateNetNews_fillHelpPopup);
#ifdef SKIP_ASM
int GetHashValue32(char* str);
void cFEStateNetHelpPopup_setOption(void* self, int i, int a, int b);
void cFEStateNetHelpPopup_setNumHelpOptions(void* self, int val);
void cFEStateNetHelpPopup_setDescription(void* self, int i, int value);
extern char str_kT_HELP252ServerNews[];
extern char str_kT_HELP252ServerNewsMessage[];
extern char str_kT_HELP252ScrollNews[];
extern char str_kT_HELPCmnPrevious[];
extern char str_kT_BTNEAMessenger[];

/**
 * Fills the help popup for the server-news screen (a cFEStateNet vtable's slot 25).
 *
 * Sets 3 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP252ServerNews" (popup + 0x54), the description
 * "kT_HELP252ServerNewsMessage" and the options "kT_HELP252ScrollNews" (icon 3), "kT_HELPCmnPrevious" (1) and
 * "kT_BTNEAMessenger" (2) via cFEStateNetHelpPopup_setOption__FPviii.
 *
 * @param popup  the help popup to fill
 */
void cFEStateNetNews::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    cFEStateNetHelpPopup_setNumHelpOptions(popup, 3);
    popup->muiScreenName = GetHashValue32(str_kT_HELP252ServerNews);
    cFEStateNetHelpPopup_setDescription(popup, 0, GetHashValue32(str_kT_HELP252ServerNewsMessage));
    cFEStateNetHelpPopup_setOption(popup, 0, GetHashValue32(str_kT_HELP252ScrollNews), 3);
    cFEStateNetHelpPopup_setOption(popup, 1, GetHashValue32(str_kT_HELPCmnPrevious), 1);
    cFEStateNetHelpPopup_setOption(popup, 2, GetHashValue32(str_kT_BTNEAMessenger), 2);
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_cPopupInfo);
#ifdef SKIP_ASM
/**
 * Constructs a popup description: clears every field with clear().
 */
cPopupInfo::cPopupInfo()
{
    clear();
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_clear);
#ifdef SKIP_ASM
extern "C" void* memset(void* dst, int c, int n);


extern t3Vector t3vect_Zero;

/**
 * Resets a popup description to a plain message popup with no texts, options or confirmations.
 *
 * Zeroes the message, title, entry-box title and initial text, the five option names and confirmations and the
 * post-pending text (memset); sets mbPassUpdate 0, mbReceivePrev 1, mbCenterText 1, miMiscData 0, mbCenterOptions
 * 0, mfMinSize 0, meType 0 (no buttons), miLayerOffset 0, mvOffset zero, miDefaultOption -1, meBackgroundType 0
 * (online) and mbDeferEventsFlag 0. miMaxChars is left as it was.
 */
void cPopupInfo::clear()
{
    char* confirmEntry = (char*)&mtConfirmation;
    char* optionName = (char*)&mtOptionNames;
    memset((char*)&mtMessage, 0, 8);
    memset((char*)&mtTitle, 0, 8);
    memset((char*)&mtEntryBoxTitle, 0, 8);
    memset((char*)&mtEntryBoxInitial, 0, 8);
    int i;
    for (i = 4; i >= 0; i--) {
        memset(optionName, 0, 8);
        optionName += 8;
        memset(confirmEntry, 0, 0xC);
        confirmEntry += 0xC;
    }
    memset((char*)&mtPostPending, 0, 8);
    mbPassUpdate = 0;
    mbReceivePrev = 1;
    mbCenterText = 1;
    miMiscData = 0;
    mbCenterOptions = 0;
    mfMinSize = 0.0f;
    meType = 0;
    miLayerOffset = 0;
    mvOffset = t3vect_Zero;
    miDefaultOption = -1;
    meBackgroundType = 0;
    mbDeferEventsFlag = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", _$_10cPopupInfo);
#ifdef SKIP_ASM
/**
 * Destroys a popup description: nothing of its own to release (it is freed when the destructor is called to delete
 * it).
 */
cPopupInfo::~cPopupInfo()
{
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_setPopupOptionNames__FPvii);
#ifdef SKIP_ASM
/**
 * Sets popup option @p index to an ascii string: stores @p value in mtOptionNames[index] with eType 2.
 *
 * The cPopupInfo option-name setter for char* names (fe/popupinfo.h: one of three setPopupOptionNames overloads).
 *
 * @param index  the option, 0..4
 * @param value  the ascii name
 */
void cPopupInfo::setPopupOptionNames(int index, const char* value)
{
    mtOptionNames[index].psz = value;
    mtOptionNames[index].eType = 2;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_setPopupOptionNames1__FPvii);
#ifdef SKIP_ASM
/**
 * Sets popup option @p option to a unicode string: stores @p unicodeName in mtOptionNames[a1] with eType 1.
 *
 * The cPopupInfo option-name setter for unicode names (fe/popupinfo.h).
 *
 * @param option  the option, 0..4
 * @param unicodeName  the unicode name
 */
void cPopupInfo::setPopupOptionNames1(int option, const unsigned short* unicodeName)
{
    mtOptionNames[option].pustr = unicodeName;
    mtOptionNames[option].eType = 1;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_setPopupOptionNames2__FPvii);
#ifdef SKIP_ASM
/**
 * Sets popup option @p option to a localisation id: stores @p nameId in mtOptionNames[a1] with eType 3.
 *
 * The cPopupInfo option-name setter for hash ids (fe/popupinfo.h); the online states call it with
 * GetHashValue32("kT_...") on popup + 0xBC.
 *
 * @param option  the option, 0..4
 * @param nameId  the string's hash id
 */
void cPopupInfo::setPopupOptionNames2(int option, int nameId)
{
    mtOptionNames[option].ui = nameId;
    mtOptionNames[option].eType = 3;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_setPopupOptionNames3);
#ifdef SKIP_ASM
/**
 * Sets popup option @p i from a whole element: copies the 8-byte {eType, value} at @p src into mtOptionNames[i].
 *
 * The tPopupElement overload of cPopupInfo's option-name setter (fe/popupinfo.h). Nothing in the source calls it.
 *
 * @param i  the option, 0..4
 * @param src  the tPopupElement to copy
 */
void cPopupInfo::setPopupOptionNames3(int i, const tPopupElement* src)
{
    mtOptionNames[i] = *src;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_getPopupOptionNames);
#ifdef SKIP_ASM
/**
 * Returns option @p iEntryNum's name element (mtOptionNames[i], at +0x24 + 8 * i).
 *
 * @param iEntryNum  the option index, 0-4
 * @return the option's tPopupElement
 */
tPopupElement* cPopupInfo::getPopupOptionNames(int iEntryNum)
{
    return &mtOptionNames[iEntryNum];
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_setPopupConfirmation);
#ifdef SKIP_ASM
/**
 * Asks for a confirmation on popup option @p i with an ascii prompt: mtConfirmation[i] = {2, value, extra}.
 *
 * The char* overload of cPopupInfo's setPopupConfirmation (fe/popupinfo.h); eType 2 = ascii.
 *
 * @param i  the option, 0..4
 * @param value  the prompt string
 * @param extra  the confirmation popup's default option (iDefaultOption)
 */
void cPopupInfo::setPopupConfirmation(int i, const char* value, int extra)
{
    cPopupInfo* info = (cPopupInfo*)this;
    info->mtConfirmation[i].psz = value;
    info->mtConfirmation[i].eType = 2;
    info->mtConfirmation[i].iDefaultOption = extra;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_setPopupConfirmation1);
#ifdef SKIP_ASM
struct cFEAsyncReq {
    int mState; // 0x0
    int mValue; // 0x4
    int mExtra; // 0x8
};

struct cFEAsyncReqs {
    char pad_0x00[0x54];
    cFEAsyncReq mReqs[1]; // 0x54
};

/**
 * Asks for a confirmation on popup option @p index with a unicode prompt: mtConfirmation[index] = {1, value, extra}.
 *
 * The unicode overload of cPopupInfo's setPopupConfirmation (fe/popupinfo.h); cFEStateNet_fillUserPopup uses it with its formatted
 * status lines.
 *
 * @param index  the option, 0..4
 * @param value  the unicode prompt
 * @param extra  the confirmation popup's default option (iDefaultOption)
 */
void cPopupInfo::setPopupConfirmation1(int index, const unsigned short* value, int extra)
{
    mtConfirmation[index].pustr = value;
    mtConfirmation[index].eType = 1;
    mtConfirmation[index].iDefaultOption = extra;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_clearPopupConfirmation);
#ifdef SKIP_ASM
/**
 * Removes option @p iEntryNum's confirmation question: sets mtConfirmation[i].eType to 0 (none).
 *
 * @param iEntryNum  the option index, 0-4
 */
void cPopupInfo::clearPopupConfirmation(int iEntryNum)
{
    mtConfirmation[iEntryNum].eType = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_setPopupConfirmation2);
#ifdef SKIP_ASM
/**
 * Asks for a confirmation on popup option @p index with a localised prompt: mtConfirmation[index] = {3, value, extra}.
 *
 * The hash-id overload of cPopupInfo's setPopupConfirmation (fe/popupinfo.h). Nothing in the source calls it.
 *
 * @param index  the option, 0..4
 * @param value  the prompt's hash id
 * @param extra  the confirmation popup's default option (iDefaultOption)
 */
void cPopupInfo::setPopupConfirmation2(int index, int value, int extra)
{
    cFEAsyncReqs* reqs = (cFEAsyncReqs*)this;
    reqs->mReqs[index].mValue = value;
    reqs->mReqs[index].mState = 3;
    reqs->mReqs[index].mExtra = extra;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_setPopupConfirmation3);
#ifdef SKIP_ASM
/**
 * Sets the confirmation of popup option @p i from a whole element: copies the 12-byte tConfirmElement at @p src into
 * mtConfirmation[i].
 *
 * Nothing in the source calls it.
 *
 * @param i  the option, 0..4
 * @param src  the tConfirmElement to copy
 */
void cPopupInfo::setPopupConfirmation3(int i, void* src)
{
    cFEAsyncReqs* reqs = (cFEAsyncReqs*)this;
    reqs->mReqs[i] = *(cFEAsyncReq*)src;
}
#endif

//100%
INCLUDE_ASM("fe/feasyncfile", cPopupInfo_getPopupConfirmation);
#ifdef SKIP_ASM
/**
 * Returns option @p iEntryNum's confirmation element (mtConfirmation[i], at +0x54 + 0xC * i).
 *
 * @param iEntryNum  the option index, 0-4
 * @return the option's tConfirmElement
 */
tConfirmElement* cPopupInfo::getPopupConfirmation(int iEntryNum)
{
    return &mtConfirmation[iEntryNum];
}
#endif

