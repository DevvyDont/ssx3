#include "common.h"
#include "online/commchannel.h"
#include "online/dnasman.h"
#include "online/buddyman.h"
#include "be/beintnetwork.h"
#include "ealib/hlafile.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "util/locale.h"
#include "fe/fereal.h"
#include "ui/uiengine.h"
#include "be/beintbagt.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "dirtysock/dirtydnas.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "fe/ovstate.h"
#include "seg/dirtynet.h"

//100%
INCLUDE_ASM("online/dnasman", netConfig_launchGui);
#ifdef SKIP_ASM
extern "C" void shutdownAndLoadExec_6088(void *, int, void *) __asm__("shutdownAndLoadExec");
extern char str_cdrom0_NETGUI_NTGUI_ELF_1[];

/**
 * Starts the network configuration program "cdrom0:\NETGUI\NTGUI.ELF;1" (shutdownAndLoadExec with 1 and netConfig_launchArgs).
 *
 * cFEStateNetConfig::onCreateConfigPopupEvent and the debug menu screen call it.
 */
extern "C" void netConfig_launchGui(void) {
    shutdownAndLoadExec_6088(str_cdrom0_NETGUI_NTGUI_ELF_1, 1, &netConfig_launchArgs);
}
#endif

//100%
INCLUDE_ASM("online/dnasman", dnasDebug_runAuth);
#ifdef SKIP_ASM
extern "C" int *DNASMan_DNASMan_60B0(void *) __asm__("DNASMan_DNASMan");

static inline int ge3_60B0(int *o) { return *o >= 3; }

/**
 * Runs a DNAS authentication to the end, waiting in a loop (debug menu).
 *
 * Creates a 2640-byte "DNASMAN" object (DNASMan_DNASMan), starts it (DNASMan::start with 0) and updates it (DNASMan::update,
 * SYNCTASK_run, THREAD_yieldticks(1)) until its state reaches 3, then starts the check (DNASMan::startCheck) and updates it
 * until state 5. Then it frees the buffers (DNASMan::freeBuffers) and deletes the object. cDebugMenuScreen::update calls it.
 */
extern "C" void dnasDebug_runAuth(void) {
    int *dnasMan = DNASMan_DNASMan_60B0(cMemMan_alloc(2640, "DNASMAN", 0x20000000, 0));
    ((DNASMan*)dnasMan)->start(0);
    while (!ge3_60B0(dnasMan)) {
        ((DNASMan*)dnasMan)->update();
        SYNCTASK_run(0);
        THREAD_yieldticks(1);
    }
    ((DNASMan*)dnasMan)->startCheck();
    while ((*dnasMan ^ 5) != 0) {
        ((DNASMan*)dnasMan)->update();
        SYNCTASK_run(0);
        THREAD_yieldticks(1);
    }
    ((DNASMan*)dnasMan)->freeBuffers();
    if (dnasMan != 0) {
        DNASMan__DNASMan(dnasMan, 3);
    }
}
#endif

//100%
INCLUDE_ASM("online/dnasman", dnas_addOverlayArchive);
#ifdef SKIP_ASM
extern "C" void FILESYS_addbigsync_6188(void *, int, int, void *) __asm__("FILESYS_addbigsync");
extern char str_data_config_slusovf_big[];

/**
 * Adds the archive "data/config/slusovf.big" to the file system (FILESYS_addbigsync with 0, 100 and dnas_overlayArchiveResult).
 *
 * cSSXApp::initload calls it.
 */
extern "C" void dnas_addOverlayArchive(void) {
    FILESYS_addbigsync_6188(str_data_config_slusovf_big, 0, 100, &dnas_overlayArchiveResult);
}
#endif

//100%
INCLUDE_ASM("online/dnasman", DNASMan_DNASMan);
#ifdef SKIP_ASM
extern "C" void clear__7DNASMan(int dnasMan);

/**
 * Constructs a DNAS authentication object (DNASMan::clear clears it) and returns it.
 *
 * cFEStateAuthDNAS::onCreateScreen and dnasDebug_runAuth call it on a 2640-byte block.
 *
 * @param dnasMan  the object
 * @return @p dnasMan
 */
extern "C" int DNASMan_DNASMan(int dnasMan) {
    clear__7DNASMan(dnasMan);
    return dnasMan;
}
#endif

//100%
INCLUDE_ASM("online/dnasman", DNASMan__DNASMan);
#ifdef SKIP_ASM
extern "C" void func_00256250_61E0(int *) __asm__("func_00256250");

/**
 * Destroys a DNAS authentication object (func_00256250, which does nothing) and frees it when bit 0 of @p flags is set.
 *
 * @param dnasMan  the object
 * @param flags  bit 0: free the memory
 */
extern "C" void DNASMan__DNASMan(int *dnasMan, int flags) {
    func_00256250_61E0(dnasMan);
    if (flags & 1) {
        operator_delete(dnasMan);
    }
}
#endif

//100%
INCLUDE_ASM("online/dnasman", clear__7DNASMan);
#ifdef SKIP_ASM
/**
 * Clears a DNAS authentication object: state (+0) and the words +4 to +0x14 become 0, the file handle (+0x18) -1.
 *
 */
void DNASMan::clear()
{
    ElfData = 0;
    ElfSize = 0;
    AuthData = 0;
    AuthSize = 0;
    CancelRequest = 0;
    FileHandle = -1;
    State = 0;
}
#endif

/**
 * Does nothing: the body of the DNAS authentication object's destructor (DNASMan__DNASMan calls it).
 */
extern "C" void func_00256250(void) {
}

//100%
INCLUDE_ASM("online/dnasman", start__7DNASMani);
#ifdef SKIP_ASM
extern "C" int ASYNCFILE_loadat(int *, void *, int);
extern int str_OVERLAY_DAT[];

/**
 * Starts a DNAS authentication: begins loading its program file.
 *
 * Stores @p authMode at +0x20, clears +0x14 and +0x1C, sets the state (+0) to 1, allocates a 0x195000-byte "ElfData" buffer
 * (+4) and starts loading "OVERLAY.DAT" into it (ASYNCFILE_loadat; handle at +0x18). DNASMan::update continues.
 *
 * @param authMode  the mode, passed on to the authentication (+0x20)
 */
void DNASMan::start(int authMode)
{
    AuthMode = authMode;
    CancelRequest = 0;
    AuthError = 0;
    State = 1;
    void *mem = operator_new(0x195000, "ElfData", 0x04000100, 0);
    ElfData = (char*)mem;
    FileHandle = ASYNCFILE_loadat(str_OVERLAY_DAT, mem, 0x195000);
}
#endif

//100%
INCLUDE_ASM("online/dnasman", startCheck__7DNASMan);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern tDNASKey D_004A2ED8;
extern "C" void MEM_fill_62D0(void *, int, int) __asm__("MEM_fill");
extern "C" void DirtyDnas_init(void *);

/**
 * Starts the DNAS check itself once the program and data are loaded.
 *
 * Clears +0x1C and the 160-byte parameter block at +0x24, then fills it: the data buffer (+0xC) and size (+0x10), the
 * key D_004A2ED8, 8, the text from NetConnMAC, "SLUS_20772", the mode (+0x20) and 1. Sets the state (+0) to 4 and
 * starts the module (DirtyDnas_init, the DirtyDnasRelInit entry). DNASMan::update continues.
 */
void DNASMan::startCheck()
{
    AuthError = 0;
    MEM_fill_62D0(unk_024, 0, 160);
    unk_06C = AuthData;
    unk_070 = AuthSize;
    unk_090 = 0;
    unk_08C = 0;
    unk_074 = D_004A2ED8;
    unk_084 = 8;
    strcpy(unk_098, NetConnMAC());
    strcpy(unk_0A8, "SLUS_20772");
    unk_0B8 = 0;
    unk_0BC = AuthMode;
    unk_0C0 = 1;
    State = 4;
    DirtyDnas_init(unk_024);
}
#endif

//100%
INCLUDE_ASM("online/dnasman", freeBuffers__7DNASMan);
#ifdef SKIP_ASM
/**
 * Frees a DNAS authentication object's buffers: the data (+0xC) and the program (+4), clearing each pointer.
 *
 */
void DNASMan::freeBuffers()
{
    char *authData = AuthData;
    if (authData != 0) {
        cMemMan_free(authData);
        AuthData = 0;
    }
    char *elfData = ElfData;
    if (elfData != 0) {
        cMemMan_free(elfData);
        ElfData = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/dnasman", update__7DNASMan);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void updateLoadProgram__7DNASMan(DNASMan* self);
extern "C" void updateLoadConfig__7DNASMan(DNASMan* self);
extern "C" void updateResult__7DNASMan(DNASMan* self);

/**
 * Advances a DNAS authentication by its state (+0).
 *
 * State 1 runs DNASMan::updateLoadProgram, 2 runs DNASMan::updateLoadConfig, 4 runs DNASMan::updateResult; states 0, 3 and 5 wait.
 */
void DNASMan::update()
{
    switch (*(int*)this) {
    case 1:
        updateLoadProgram();
        break;
    case 2:
        updateLoadConfig();
        break;
    case 4:
        updateResult();
        break;
    case 0:
    case 3:
    case 5:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("online/dnasman", updateLoadProgram__7DNASMan);
#ifdef SKIP_ASM
extern "C" int ASYNCFILE_loadat_6460(char *, void *, int) __asm__("ASYNCFILE_loadat");

/**
 * DNAS state 1: once "OVERLAY.DAT" has loaded, links it and starts loading "CONFIG.DAT".
 *
 * When the load (+0x18) is done it releases it with the size in +8 and, for a nonzero size, links the program
 * (DirtyDnas_loadModule, which resolves DirtyDnasRelInit / Updt / Exit). On success it allocates a 64 KB "AuthData" buffer
 * (+0xC), starts loading "CONFIG.DAT" into it and sets the state to 2.
 */
void DNASMan::updateLoadProgram()
{
    if (ASYNCFILE_getstatus(FileHandle) == kASYNCFILE_Done) {
        ElfSize = 0;
        ASYNCFILE_release(FileHandle, 0, &ElfSize);
        char *readBuffer = ElfData;
        if (readBuffer != 0) {
            int readSize = ElfSize;
            if (readSize > 0 && DirtyDnas_loadModule(readBuffer, readSize) >= 0) {
                void *authData = operator_new(0x10000, "AuthData", 0x04000100, 0);
                AuthData = (char*)authData;
                FileHandle = ASYNCFILE_loadat_6460("CONFIG.DAT", authData, 0x10000);
                State = 2;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/dnasman", updateLoadConfig__7DNASMan);
#ifdef SKIP_ASM
/**
 * DNAS state 2: once "CONFIG.DAT" has loaded, decodes it.
 *
 * When the load (+0x18) is done it releases it with the size in +0x10; for a nonzero size it sets the state to 3 and
 * XORs every byte of the data (+0xC) with the 4-byte key DNASMan::configKey, repeating.
 */
void DNASMan::updateLoadConfig()
{
    if (ASYNCFILE_getstatus(FileHandle) == kASYNCFILE_Done) {
        AuthSize = 0;
        ASYNCFILE_release(FileHandle, 0, &AuthSize);
        unsigned char *fileData = (unsigned char*)AuthData;
        if (fileData != 0) {
            int n = AuthSize;
            if (n > 0) {
                State = 3;
                tDNASFileKey key = DNASMan::configKey[0];
                int i;
                unsigned char *bytePtr;
                for (i = 0, bytePtr = fileData; i < AuthSize; i++, bytePtr++) {
                    *bytePtr ^= key.b[i % 4];
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/dnasman", updateResult__7DNASMan);
#ifdef SKIP_ASM
extern "C" int DirtyDnas_update_65E0(int) __asm__("DirtyDnas_update");
extern "C" void MEM_fill_65E0(void *, int, int) __asm__("MEM_fill");
extern "C" int DirtyDnas_exit_65E0(tDNASResult *) __asm__("DirtyDnas_exit");
extern "C" void USTR_copy_65E0(unsigned short *, const unsigned short *) __asm__("USTR_copy");

/**
 * DNAS state 4: once the check is finished, collects its result.
 *
 * When DirtyDnas_update (the module's update) returns 0 it clears the 908-byte result block at +0xC4, gets the result
 * (DirtyDnas_exit), copies three wide strings of it (+0xCC, +0x10C, +0x20C) to ErrorText1, ErrorText2 and ErrorText3
 * (USTR_copy), stores whether the result was 0 in AuthError and sets the state to 5.
 */
void DNASMan::updateResult()
{
    if (DirtyDnas_update_65E0(CancelRequest) == 0) {
        tDNASResult *infoBuf = &Result;
        MEM_fill_65E0(infoBuf, 0, sizeof(Result));
        unsigned short *secondText = ErrorText2;
        unsigned short *thirdText = ErrorText3;
        int result = DirtyDnas_exit_65E0(infoBuf);
        ErrorText1[0] = 0;
        secondText[0] = 0;
        thirdText[0] = 0;
        USTR_copy_65E0(ErrorText1, Result.Text1);
        USTR_copy_65E0(secondText, Result.Text2);
        USTR_copy_65E0(thirdText, Result.Text3);
        if (result == 0) {
            AuthError = 1;
        } else {
            AuthError = 0;
        }
        State = 5;
    }
}
#endif
