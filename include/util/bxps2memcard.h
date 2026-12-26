#ifndef UTIL_BXPS2MEMCARD_H
#define UTIL_BXPS2MEMCARD_H
#pragma interface

// cPS2MemCard: the PS2 memory-card driver behind the abstract cMemCard interface (util/bxmemcard.cpp:
// cMemCard::CreateInstance cMemCard::CreateInstance = new cPS2MemCard, DeleteInstance cMemCard::DeleteInstance). It wraps libmc as an
// asynchronous state machine: the public calls store their arguments and call SetState (cPS2MemCard::enterState), which
// issues the sceMc* request; Update (vtable slot 3, cPS2MemCard::Update) polls sceMcSync and moves to the next state.
// Holders: sharedlogin_memCard (dirtysock/tagsunk.cpp creates and deletes it) and the movie player's object + 0x434
// (movie/movieplayer.cpp).
//
// Size 0x1500 [R]: cMemCard::CreateInstance cMemMan_alloc(0x1500, str_cPS2MemCard, 0x100, 0) then the ctor
// cPS2MemCard::cPS2MemCard.
// Base: cMemCard (On Tour DWARF: size 0x4, no data, so only its vptr; the dtor _$_11cPS2MemCard ends with the inline
// ~cMemCard, which stores cMemCard_vtbl back). cPS2MemCard's vtable cPS2MemCard_vtbl (76 slots; 59 slot
// functions in this unit, 17 inline accessors emitted in seg_1D3510 at 0x002D37B8-0x002D39B0). EA's source:
// d:/ssx/code/source/util/bxps2memcard.cpp (preview asserts below); On Tour has no cPS2MemCard.
// Methods: see methods.txt (in retail they sit in the util/bxps2memcard split, 0x002C3FA0-0x002C6D70).
//
// The libmc calls are identified by argument shape and address order (inferred, not symbol-backed):
//   sceMcOpen sceMcOpen, sceMcMkdir sceMcMkdir, sceMcClose sceMcClose, sceMcSeek sceMcSeek,
//   sceMcRead sceMcRead, sceMcWrite sceMcWrite, sceMcSync sceMcSync, sceMcGetInfo sceMcGetInfo,
//   sceMcGetDir sceMcGetDir, sceMcFormat sceMcFormat, sceMcDelete sceMcDelete, sceMcFlush sceMcFlush.
//
// A real polymorphic class over the empty interface cMemCard (its vptr at 0x0, the data after it). Evidence tags:
//   [R] retail's constructor cPS2MemCard::cPS2MemCard, Reset cPS2MemCard::Init (vtable slot 2, called by the ctor; it sets or
//       clears every field from 0x4 to 0x14E8), the allocation size;
//   [P] the July 2003 preview: inline accessors GetState (0x4), GetDevice (0xC), GetMaxFiles (0x10 -> retail
//       0x14), GetNumDirTable (0x4C -> retail 0x54), GetMaxDevices (2) (tools/layout_xlate.py: +0x4 from 0x10,
//       +0x8 from 0x38), and assert strings "mIconFileHandle != 0", "(file >= 0) && (file < mMaxFiles)",
//       "(int)strlen(tmp) < kMCTitleStringSize", "slot >=0 && slot<kMCMaxDevices",
//       "strlen(pszInfo) < sizeof(mSourceIconPath)", "(index >= 0) && (index < mNumDirTable)",
//       "mFileDescriptor >= 0";
//   [U] how retail code uses the field;
//   [X] refs/ssx3-rust names (guesses) for some of the methods.
// Names: [P] ones as tagged. Ours, from the [O] cMemCard methods (util/bxmemcard.h) that use them: mTitle (slots 14 /
// 45 GetTitleString / SetTitleString; [P] kMCTitleStringSize), mFileName (slot 67 HasFileName tests the slot's; slots
// 34 / 35 CreateFileSlot store the card's), mDirPattern (slot 6 GetDir's name), mFileSlots / mCurrentFileSlot (the
// records the fileSlot parameters index; [P] mMaxFiles of them), mBuffer / mTransferSize (slots 30 / 41 ReadData /
// WriteData), mDataSize (slot 19 SetDataSize), mReadFailed / mWriteFailed (slots 33 / 44), mFileInfoValid (slot 75
// IsFileInfoValid). Ours from the code's use: mFilePath (the "<name>/<name>" path for sceMcOpen / sceMcMkdir /
// sceMcDelete), mIconFilePath, mDirTable (the table [P] mNumDirTable counts), mFileDirEntry, mIconFileData /
// mIconFileSize (after [P] mIconFileHandle), mGetInfoPending / mGetInfoDevice, mScanFileSlot, mTitleOffsLF
// (sceMcIconSys offsLF), mModifyTime, mOpenMode / mSeekOffset / mSeekOrigin (the sceMcOpen / sceMcSeek arguments they
// hold). The rest stay unk_XXX.

#include "layout.h"
#include "vtable.h"
#include "util/bxmemcard.h"
#include "bx/memman.h" /* __builtin_delete: the deleting destructor */

// One sceMcGetInfo record per memory-card port (kMCMaxDevices = 2). Names: mType / mFreeClusters / mFormat after
// libmc's sceMcGetInfo(port, slot, type, free, format); mLastError and mCardChanged after the [P] accessors that read them.
struct tPS2MemCardDevice {
    // mLastError codes the driver itself gives a meaning (names ours; the other sceMcSync results stay numbers). [U]
    // ClearCardChanged resets kMcResChangedCard to 0 and Update raises the card-changed flag for it, GetLastError
    // reports kMcResUnknown for any code it does not know, FileExistsError tests kMcResFileExists, and Update stores
    // kMcResNotPS2Card for a card whose type is not a PS2 card's (IsInvalid tests it).
    enum { kMcResChangedCard = -1, kMcResUnknown = -10, kMcResFileExists = -11, kMcResNotPS2Card = -10002 };
    // (Sony's names for its results, and ours for a read that ended early)
    enum {
        kMcResSucceed = 0, kMcResNoFormat = -2, kMcResFullDevice = -3, kMcResNoEntry = -4, kMcResDeniedPermit = -5,
        kMcResNotEmpty = -6, kMcResUpLimitHandle = -7, kMcResFailReplace = -8, kMcResShortRead = -10001
    };

    int mType;                      // 0x00 [U] Update stores sceMcGetInfo's type (cPS2MemCard_mcInfoType)
    int mFreeClusters;              // 0x04 [U] Update stores sceMcGetInfo's free clusters (cPS2MemCard_mcInfoFree);
                                    //       cPS2MemCard::GetFreeSpace1 returns it (slot 20 for the current device)
    int mLastError;                 // 0x08 [U] last sceMcSync result (cPS2MemCard_mcResult); SetState(1) stores it; GetLastError
                                    //       cPS2MemCard::GetLastError ([P] preview GetLastError reads the same word)
                                    //       and slots 9, 48, 52, 74 classify it; slot 47 resets -1 to 0
    int mFormat;                    // 0x0C [U] sceMcGetInfo's format word (cPS2MemCard_mcInfoFormat); slot 56 tests > 0
    int mCardChanged;               // 0x10 [U] card-changed flag: Update sets it, cPS2MemCard::CardChanged tests it
                                    //       ([P] preview CardChanged reads the same word), slot 47 clears it
};

CHECK_OFFSET(tPS2MemCardDevice, mType, 0x00);
CHECK_OFFSET(tPS2MemCardDevice, mFreeClusters, 0x04);
CHECK_OFFSET(tPS2MemCardDevice, mLastError, 0x08);
CHECK_OFFSET(tPS2MemCardDevice, mFormat, 0x0C);
CHECK_OFFSET(tPS2MemCardDevice, mCardChanged, 0x10);
CHECK_SIZE(tPS2MemCardDevice, 0x14);

// A memory-card date/time: libmc's sceMcStDateTime layout (field names follow it). [U] cPS2MemCard::GetLastSavedFile (slot 17)
// compares Min..Year of the file entries; Update copies the directory entry's modify time into a file entry with
// one 8-byte move (ldl/ldr at 0x488).
struct tPS2MemCardTime {
    unsigned char m_resv2;          // 0x0
    unsigned char m_sec;            // 0x1
    unsigned char m_min;            // 0x2
    unsigned char m_hour;           // 0x3
    unsigned char m_day;            // 0x4
    unsigned char m_month;          // 0x5
    unsigned short m_year;          // 0x6
};

CHECK_OFFSET(tPS2MemCardTime, m_resv2, 0x0);
CHECK_OFFSET(tPS2MemCardTime, m_sec, 0x1);
CHECK_OFFSET(tPS2MemCardTime, m_min, 0x2);
CHECK_OFFSET(tPS2MemCardTime, m_hour, 0x3);
CHECK_OFFSET(tPS2MemCardTime, m_day, 0x4);
CHECK_OFFSET(tPS2MemCardTime, m_month, 0x5);
CHECK_OFFSET(tPS2MemCardTime, m_year, 0x6);
CHECK_SIZE(tPS2MemCardTime, 0x8);

// One sceMcGetDir result: libmc's sceMcTblGetDir layout (0x40 bytes; field names follow it). [U] sceMcGetDir
// fills 0x480 (one entry) and 0x4C0 (the table); cPS2MemCard::GetDataSize (slot 18) returns 0x490 = m_fileSizeByte; Update's
// view reads the table's names at 0x4E0 + i * 0x40 and cPS2MemCard::getDirEntryName copies them (= m_entryName).
struct tPS2MemCardDirEntry {
    tPS2MemCardTime m_create;       // 0x00
    tPS2MemCardTime m_modify;       // 0x08 [U] copied into tPS2MemCardFile::mModifyTime by Update
    unsigned int m_fileSizeByte;    // 0x10 [U] slot 18; Update compares it with cPS2MemCard::mDataSize
    unsigned short m_attrFile;      // 0x14
    unsigned short m_reserve1;      // 0x16
    unsigned int m_reserve2;        // 0x18
    unsigned int m_pdaAplNo;        // 0x1C
    unsigned char m_entryName[32];  // 0x20
};

CHECK_OFFSET(tPS2MemCardDirEntry, m_create, 0x00);
CHECK_OFFSET(tPS2MemCardDirEntry, m_modify, 0x08);
CHECK_OFFSET(tPS2MemCardDirEntry, m_fileSizeByte, 0x10);
CHECK_OFFSET(tPS2MemCardDirEntry, m_attrFile, 0x14);
CHECK_OFFSET(tPS2MemCardDirEntry, m_reserve1, 0x16);
CHECK_OFFSET(tPS2MemCardDirEntry, m_reserve2, 0x18);
CHECK_OFFSET(tPS2MemCardDirEntry, m_pdaAplNo, 0x1C);
CHECK_OFFSET(tPS2MemCardDirEntry, m_entryName, 0x20);
CHECK_SIZE(tPS2MemCardDirEntry, 0x40);

// One save-file slot (mMaxFiles = 6 of them, 0x78 bytes each). Names ours, from the [O] cMemCard methods that
// read them (util/bxmemcard.h slots 40, 65-67).
struct tPS2MemCardFile {
    int mBroken;                    // 0x00 [O] slot 40 SetBrokenFile sets 1; slot 65 IsFileSlotBroken tests it (and
                                    //       mIconSysUnreadable); Update clears it
    int mIconSysUnreadable;         // 0x04 [U] cPS2MemCard::markIconSysUnreadable sets 1 when the slot's icon.sys fails to open or read
                                    //       (SetState 8 / 10); slot 65 tests it; Update clears it
    int mDisabled;                  // 0x08 [O] slot 66 IsFileSlotDisabled tests it; Update clears it
    char mFileName[0x40];           // 0x0C [U] the file (directory) name: slot 67 tests strlen > 0; SetState(7/0xB/0xC)
                                    //       and cPS2MemCard::issueGetFileInfo build "<name>/<name>" paths from it; Update copies
                                    //       cPS2MemCard::mFileName
    char mTitle[0x22];              // 0x4C [U] the save title: Update copies cPS2MemCard::mTitle into it and converts it
                                    //       (cMemCard::ShiftJISToAscii ShiftJISToAscii); cPS2MemCard::GetTitleString reads +0x52
    tPS2MemCardTime mModifyTime;    // 0x6E [U] the file's modify time (cPS2MemCard::GetLastSavedFile compares
                                    //       Min..Year)
    char pad_76[0x2];               // 0x76
};

CHECK_OFFSET(tPS2MemCardFile, mBroken, 0x00);
CHECK_OFFSET(tPS2MemCardFile, mIconSysUnreadable, 0x04);
CHECK_OFFSET(tPS2MemCardFile, mDisabled, 0x08);
CHECK_OFFSET(tPS2MemCardFile, mFileName, 0x0C);
CHECK_OFFSET(tPS2MemCardFile, mTitle, 0x4C);
CHECK_OFFSET(tPS2MemCardFile, mModifyTime, 0x6E);
CHECK_OFFSET(tPS2MemCardFile, pad_76, 0x76);
CHECK_SIZE(tPS2MemCardFile, 0x78);

struct cPS2MemCard : cMemCard {
    // The two mState values the driver's accessors name (names ours, from them; the other states stay numbers). [U]
    // IsWriteWaiting tests kState_WriteWaiting and IsReadWaiting kState_ReadWaiting.
    // What the card is doing (mState; names ours). enterState starts a state's libmc call, Update waits for its end and
    // goes on. kState_Create* make a save's folder with its icon.sys and three icons, kState_Scan* look through the
    // folders found by kState_GetDir, kState_ListDir and up serve the shared login.
    enum eState {
        kState_Idle = 0, kState_Error = 1, kState_ErrorClose = 2, kState_GetInfo = 3, kState_GetInfoWait = 4,
        kState_GetDir = 5, kState_GetDirWait = 6, kState_Scan = 7, kState_ScanOpenIconSys = 8,
        kState_ScanCloseIconSys = 9, kState_ScanReadIconSys = 10, kState_ScanFile = 11, kState_ScanIcon1 = 12,
        kState_ScanIcon2 = 13, kState_ScanIcon3 = 14, kState_ScanCloseBroken = 15, kState_ScanNext = 16,
        kState_Format = 17, kState_FormatWait = 18, kState_Delete = 19, kState_Create = 20, kState_Write = 21,
        kState_WriteOpen = 22, kState_WriteData = 23, kState_WriteClose = 24, kState_WriteDone = 25, kState_Read = 27,
        kState_ReadOpen = 28, kState_ReadData = 29, kState_ReadClose = 30, kState_ReadDone = 31,
        kState_GetFileInfo = 34, kState_GetFileInfoWait = 35, kState_CreateDir = 36, kState_CreateOpenIconSys = 37,
        kState_CreateWriteIconSys = 38, kState_CreateCloseIconSys = 39, kState_CreateLoadIcon1 = 40,
        kState_CreateOpenIcon1 = 41, kState_CreateWriteIcon1 = 42, kState_CreateCloseIcon1 = 43,
        kState_CreateLoadIcon2 = 44, kState_CreateOpenIcon2 = 45, kState_CreateWriteIcon2 = 46,
        kState_CreateCloseIcon2 = 47, kState_CreateLoadIcon3 = 48, kState_CreateOpenIcon3 = 49,
        kState_CreateWriteIcon3 = 50, kState_CreateCloseIcon3 = 51, kState_WriteWaiting = 52, kState_ReadWaiting = 53,
        kState_DeleteFile = 54, kState_DeleteIcon1 = 55, kState_DeleteIcon2 = 56, kState_DeleteIcon3 = 57,
        kState_DeleteIconSys = 58, kState_DeleteDir = 59, kState_ListDir = 60, kState_ListDirWait = 61,
        kState_OpenFile = 63, kState_OpenFileWait = 64, kState_SeekFile = 65, kState_SeekFileWait = 66,
        kState_ReadFile = 67, kState_ReadFileWait = 68, kState_WriteFile = 69, kState_WriteFileWait = 70,
        kState_FlushFile = 71, kState_FlushFileWait = 72, kState_CloseFile = 73, kState_CloseFileWait = 74,
        kState_MakeDir = 75, kState_MakeDirWait = 76, kState_DeletePath = 77, kState_DeletePathWait = 78
    };

    // 0x0000: cMemCard's vptr ([R] the ctor stores cPS2MemCard_vtbl; the dtor ends by storing cMemCard_vtbl)
    int mState;                     // 0x0004 [P] GetState; [R] Reset 0; [U] SetState stores the new state; slots 31/42
                                    //       test 0x35/0x34
    int mTitleOffsLF;               // 0x0008 [R] Reset 0x1C; [U] the title's line-break offset: SetState(0x26) copies
                                    //       it (> 0) into the icon's offsLF (asm: lhu, a narrowing load)
    int mDevice;                    // 0x000C [P] GetDevice; [R] Reset 0; [U] the port of every sceMc* call; indexes
                                    //       mDevices; retail slot 4 cPS2MemCard::GetDevice
    int mGetInfoDevice;             // 0x0010 [R] Reset 0; [U] the port of the pending sceMcGetInfo: slot 5
                                    //       cPS2MemCard::CheckDevice and cPS2MemCard::selectDevice store it before SetState(3),
                                    //       Update files the results under mDevices[mGetInfoDevice]
    int mMaxFiles;                  // 0x0014 [P] GetMaxFiles, "(file >= 0) && (file < mMaxFiles)"; [R] Reset 6 (the
                                    //       mFileSlots count); retail slot 68 cPS2MemCard::GetMaxFiles
    int mFileDescriptor;            // 0x0018 [P] "mFileDescriptor >= 0"; [R] Reset -1; [U] sceMcOpen's result, passed
                                    //       to sceMcClose/Read/Write/Seek/Flush, -1 after close
    int mCurrentFileSlot;           // 0x001C [R] Reset -1; [U] the current file slot (slots 10/76 store it; indexes
                                    //       mFileSlots); SetState(1) sets -1
    int mTransferSize;              // 0x0020 [R] Reset 0; [U] transfer size for sceMcWrite/Read in SetState(0x17/0x1D)
                                    //       ([O] ReadData / WriteData transferSize; slots 30/36/37/41 store it);
                                    //       cPS2MemCard::startMakeDir stores it
    int mDataSize;                  // 0x0024 [R] Reset 0; [O] slot 19 SetDataSize stores it; Update compares it with
                                    //       the dir entry's m_fileSizeByte; cPS2MemCard::startReadFile/6BD0 store the
                                    //       sceMcRead/Write size
    int mScanFileSlot;              // 0x0028 [R] Reset 0; [U] the file slot that SetState(7) .. SetState(0xF) check
                                    //       (icon.sys, directory entry); state 7 loops it over 0..mMaxFiles
    int mBuffer;                    // 0x002C [R] Reset 0; [O] ReadData / WriteData buffer: the caller's buffer for
                                    //       sceMcWrite/Read (slots 30/36/37/41, cPS2MemCard::startReadFile/6BD0 store it);
                                    //       SetState(1/0x17) clears it
    void* mIconFileData;            // 0x0030 [R] Reset 0; [U] the icon file's data (ASYNCFILE_release(mIconFileHandle,
                                    //       &mIconFileData, &mIconFileSize); [O] its address out-parameter is void**),
                                    //       written with sceMcWrite, MEM_free'd; dtor frees it
    int mIconFileSize;              // 0x0034 [R] Reset 0; [U] the icon file's size (see mIconFileData)
    int mIconFileHandle;            // 0x0038 [P] "mIconFileHandle != 0"; [R] Reset -1; [U] SetState(0x28/0x2C/0x30) =
                                    //       ASYNCFILE_load(icon path, 0x100) (async open); Update polls and releases it
    bool mFileInfoValid;            // 0x003C [R] Reset 0; [U] Update sets it (operation outcome);
                                    //       cPS2MemCard::issueGetFileInfo, cPS2MemCard::startDeleteSave,
                                    //       SetState(0xB) clear it; [O] slot 75 IsFileInfoValid (bool;
                                    //       cPS2MemCard::IsFileInfoValid) returns it (a 4-byte bool: lw)
    int mGetInfoPending;            // 0x0040 [R] Reset 0; [U] whether cPS2MemCard::startGetInfo's sceMcGetInfo was accepted; slot
                                    //       11 (busy test), cPS2MemCard::startGetInfo, cPS2MemCard::CleanUp
    int mReadFailed;                // 0x0044 [R] Reset 0; [O] slot 33 SetReadFailed sets 1 (deferred: Update then
                                    //       SetState(0x1E)); SetState(0x1C) clears it
    int mWriteFailed;               // 0x0048 [R] Reset 0; [O] slot 44 SetWriteFailed sets 1 (deferred: Update then
                                    //       SetState(0x18)); SetState(0x24) clears it
    int unk_04C;                    // 0x004C [R] Reset 0; [U] cPS2MemCard::startGetInfo stores 5
    int unk_050;                    // 0x0050 [R] Reset 0; [U] cPS2MemCard::clearDirData clears it; Update stores a count and loops
                                    //       over it
    int mNumDirTable;               // 0x0054 [P] GetNumDirTable, "(index >= 0) && (index < mNumDirTable)"; [R] Reset 0;
                                    //       [U] cPS2MemCard::clearDirData / cPS2MemCard::startListDir store it; Update stores it
    char mTitle[0x21];              // 0x0058 [U] the save title ([P] kMCTitleStringSize likely 0x21): SetState(0x26)
                                    //       converts it into the icon's title (cMemCard::AsciiToShiftJIS AsciiToShiftJIS); slot 45
                                    //       cPS2MemCard::SetTitleString fills it; Update copies it into the file slot
    char mIconFilePath[0x40];       // 0x0079 [R] Reset clears it; [U] the icon file path "<name>/<icon file>" (sprintf
                                    //       target before sceMcOpen / sceMcDelete of the icon files)
    char mFileName[0x40];           // 0x00B9 [R] Reset clears it; [U] the file name (slots 34-37, cPS2MemCard::startLoadFile)
    char mFilePath[0x40];           // 0x00F9 [R] Reset clears it; [U] the file path "<name>/<name>" (sprintf
                                    //       str_pct_s_pct_s_h) for sceMcOpen/Mkdir/Delete
    char mDirPattern[0x40];         // 0x0139 [R] Reset clears it; [U] the sceMcGetDir pattern (slot 6 cPS2MemCard::GetDir)
    char pad_179[0x3];              // 0x0179
    tPS2MemCardDevice mDevices[2];  // 0x017C [R] Reset clears both; [P] kMCMaxDevices (GetMaxDevices returns 2); [U]
                                    //       indexed by mDevice
    tPS2MemCardFile mFileSlots[6];  // 0x01A4 [R] Reset clears 0x2D0 bytes; [U] indexed by mCurrentFileSlot /
                                    //       mScanFileSlot (0x78 stride), count mMaxFiles
    char pad_474[0xC];              // 0x0474 never accessed
    tPS2MemCardDirEntry mFileDirEntry; // 0x0480 [R] Reset clears it; [U] sceMcGetDir with maxent 1 (cPS2MemCard::issueGetFileInfo,
                                    //       SetState(0xB/0xC)); slot 18 returns +0x10
    tPS2MemCardDirEntry mDirTable[64]; // 0x04C0 [R] Reset clears 0x1000; [U] the directory table (cPS2MemCard::issueGetDir,
                                    //       cPS2MemCard::issueListDir sceMcGetDir; cPS2MemCard::clearDirData clears it); mNumDirTable entries
    char mSourceIconPath[0x20];     // 0x14C0 [P] "strlen(pszInfo) < sizeof(mSourceIconPath)" (0x20 fits the gap);
                                    //       [R] Reset clears it; [U] slot 39 cPS2MemCard::SetFileSlotInfo copies it; SetState(0x28/0x2C/
                                    //       0x30) builds the icon file paths from it
    int mOpenMode;                  // 0x14E0 [R] Reset 0; [U] sceMcOpen mode (cPS2MemCard::startOpenFile stores, cPS2MemCard::issueOpenFile uses)
    int mSeekOffset;                // 0x14E4 [R] Reset 0; [U] sceMcSeek offset (cPS2MemCard::startSeekFile stores, cPS2MemCard::issueSeekFile)
    int mSeekOrigin;                // 0x14E8 [R] Reset 0; [U] sceMcSeek origin (see mSeekOffset)
    char pad_14EC[0x14];            // 0x14EC never accessed (allocation size 0x1500)

    // The constructor, the destructor and cMemCard's virtuals in slot order, then cPS2MemCard's own slot 76, all bound
    // to their retail symbols by asm labels. Each override takes the base declaration's types (util/bxmemcard.h); the
    // slots whose retail symbol carries another overload number are noted there.
    cPS2MemCard();
    virtual ~cPS2MemCard();                                                                       // 1
    virtual void Init();                                              // 2
    virtual void Update();                                          // 3
    virtual int GetDevice();                                     // 4
    virtual void CheckDevice(int device);                      // 5
    virtual void GetDir(const char* name);                          // 6
    virtual void GetDir1(unsigned short* name);                    // 7
    virtual void Format();                                     // 8
    virtual bool DidFormatFail();                            // 9
    virtual void DeleteFileSlot(int fileSlot);        // 10
    virtual bool IsBusy();                                          // 11
    virtual void CleanUp();                                        // 12
    virtual int GetNumFiles();                                 // 13
    virtual void GetTitleString(int fileSlot, unsigned short* dst); // 14
    virtual void GetFileDate(int fileSlot, unsigned short* dst);       // 15
    virtual void GetFileTime(int fileSlot, unsigned short* dst);       // 16
    virtual int GetLastSavedFile();                       // 17
    virtual int GetDataSize();                            // 18
    virtual void SetDataSize(int size);                  // 19
    virtual int GetFreeSpace();                          // 20
    virtual int GetTotalSpace();                        // 21
    virtual int SpaceRequired(int byteSize);                 // 22
    virtual int SpaceRequired1();                           // 23
    virtual int GetBlockSize();                          // 24
    virtual int GetFreeDirEntries();                // 25
    // 26-28: cMemCard's own IsDeviceChanged / ClearDeviceChanges / SetAllDevicesChanged
    virtual void StartFileSlotRead(int fileSlot, int buffer, int transferSize);                    // 29
    virtual void ReadData(int buffer, int transferSize);   // 30
    virtual bool IsReadWaiting();                            // 31
    virtual void SetReadClose();                         // 32
    virtual void SetReadFailed();                       // 33
    virtual void CreateFileSlot(const char* name);          // 34
    virtual void CreateFileSlot1(unsigned short* name);    // 35
    // 36-38
    virtual void StartFileSlotWrite(const char* src, int writeBuffer, int writeSize);
    virtual void StartFileSlotWrite1(unsigned short* wname, int writeBuffer, int writeSize);
    virtual void StartFileSlotWrite2(int fileSlot, int writeBuffer, int writeSize);
    virtual void SetFileSlotInfo(const char* name, int flag); // 39
    virtual void SetBrokenFile(int fileSlot);                // 40
    virtual void WriteData(int buffer, int transferSize); // 41
    virtual bool IsWriteWaiting();                          // 42
    virtual void SetWriteClose();                       // 43
    virtual void SetWriteFailed();                     // 44
    virtual void SetTitleString(unsigned short* title); // 45
    virtual void SetTitleString1();                   // 46
    virtual void ClearCardChanged();                      // 47
    virtual bool IsInvalid(int device);                          // 48
    virtual bool IsInvalid1();                                  // 49
    virtual bool IsDamaged(int device);                    // 50
    virtual bool IsDamaged1();                                   // 51
    virtual bool IsAvailable(int device);                      // 52
    virtual bool IsAvailable1();                              // 53
    virtual bool IsActionable(int device);                    // 54
    virtual bool IsFormatted();                               // 55
    virtual bool IsFormatted1(int device);                     // 56
    virtual bool IsEncodingCorrect(int device);     // 57
    virtual bool IsEncodingCorrect1();             // 58
    virtual bool IsWrongDevice() __asm__("func_002D3920");                                        // 59
    virtual bool IsWrongDevice1(int device) __asm__("func_002D3928");                             // 60
    virtual bool IsRemovable(int device);                // 61
    virtual bool IsRemovable1();                               // 62
    virtual bool CardChanged();                               // 63
    virtual void GetStatus(unsigned short* outText);            // 64
    virtual bool IsFileSlotBroken(int fileSlot);          // 65
    virtual bool IsFileSlotDisabled(int fileSlot);      // 66
    virtual bool HasFileName(int fileSlot);                    // 67
    virtual int GetMaxFiles();                                 // 68
    virtual int GetMaxDevices();                             // 69
    virtual void GetDeviceName(int device, unsigned short* dst, int dstLen); // 70
    virtual void GetDeviceNameRaw(int device, unsigned short* dst, int dstLen);                    // 71
    virtual bool HasCustomDeviceName() __asm__("func_002D39A8");                                  // 72
    virtual bool DidErrorOccur();                       // 73
    virtual bool FileExistsError();                        // 74
    virtual bool IsFileInfoValid();                        // 75
    virtual void startReadFileInfo(int fileSlot); // 76 (own)

    // Non-virtual methods bound to their retail symbols by asm labels.
    int GetLastError1();
    int GetState();
    int GetNumDirTable() const;
    int GetFreeSpace1(int device);
    bool CardChanged(int device);
    void GetStatus(int idx, unsigned short* dst);
    int GetLastError(int i);
    void issueGetDir();
    void issueGetFileInfo();
    void issueFormat();
    void startDeleteSave();
    void startLoadFile(char* src, int readBuffer, int readSize);
    void enterState(int state);
    int startGetInfo();
    void clearDeviceInfo();
    void clearDirData();
    void clearFileDirEntry();
    void getFileSlotName(int fileSlot, char* dst);
    void markIconSysUnreadable(int fileSlot);
    void updateDisabledSlots();
    bool isResultInErrorRange(unsigned int status);
    void selectDevice(int device);
    void startListDir(const char* name);
    void issueListDir();
    void getDirEntryName(int i, char* dst);
    void startOpenFile(const char* name, int openMode);
    void issueOpenFile();
    void startCloseFile();
    void issueCloseFile();
    void startSeekFile(int seekOffset, int seekOrigin);
    void issueSeekFile();
    void startFlushFile();
    void issueFlushFile();
    void startReadFile(int buffer, int ioSize);
    void issueReadFile();
    void startWriteFile(int buffer, int ioSize);
    void issueWriteFile();
    void startMakeDir(const char* name, int requestValue);
    void issueMakeDir();
    void startDeletePath(const char* name);
    void issueDeletePath();
    static int GetResult();

    static char iconAmbient[] __asm__("cPS2MemCard_iconAmbient");
    static char iconBgColor[] __asm__("cPS2MemCard_iconBgColor");
    static char iconLightColor[] __asm__("cPS2MemCard_iconLightColor");
    static char iconLightDir[] __asm__("cPS2MemCard_iconLightDir");
    static char* iconFileNames[] __asm__("cPS2MemCard_iconFileNames");
    static int mcInfoFormat __asm__("cPS2MemCard_mcInfoFormat");
    static int mcInfoFree __asm__("cPS2MemCard_mcInfoFree");
    static int mcInfoType __asm__("cPS2MemCard_mcInfoType");
    static int mcResult __asm__("cPS2MemCard_mcResult");
    static int saveFileSizeTable[] __asm__("cPS2MemCard_saveFileSizeTable");
};
RETAIL_VTABLE_ALIAS("_vt$11cPS2MemCard", "cPS2MemCard_vtbl")

CHECK_OFFSET(cPS2MemCard, mState, 0x0004);
CHECK_OFFSET(cPS2MemCard, mTitleOffsLF, 0x0008);
CHECK_OFFSET(cPS2MemCard, mDevice, 0x000C);
CHECK_OFFSET(cPS2MemCard, mGetInfoDevice, 0x0010);
CHECK_OFFSET(cPS2MemCard, mMaxFiles, 0x0014);
CHECK_OFFSET(cPS2MemCard, mFileDescriptor, 0x0018);
CHECK_OFFSET(cPS2MemCard, mCurrentFileSlot, 0x001C);
CHECK_OFFSET(cPS2MemCard, mTransferSize, 0x0020);
CHECK_OFFSET(cPS2MemCard, mDataSize, 0x0024);
CHECK_OFFSET(cPS2MemCard, mScanFileSlot, 0x0028);
CHECK_OFFSET(cPS2MemCard, mBuffer, 0x002C);
CHECK_OFFSET(cPS2MemCard, mIconFileData, 0x0030);
CHECK_OFFSET(cPS2MemCard, mIconFileSize, 0x0034);
CHECK_OFFSET(cPS2MemCard, mIconFileHandle, 0x0038);
CHECK_OFFSET(cPS2MemCard, mFileInfoValid, 0x003C);
CHECK_OFFSET(cPS2MemCard, mGetInfoPending, 0x0040);
CHECK_OFFSET(cPS2MemCard, mReadFailed, 0x0044);
CHECK_OFFSET(cPS2MemCard, mWriteFailed, 0x0048);
CHECK_OFFSET(cPS2MemCard, unk_04C, 0x004C);
CHECK_OFFSET(cPS2MemCard, unk_050, 0x0050);
CHECK_OFFSET(cPS2MemCard, mNumDirTable, 0x0054);
CHECK_OFFSET(cPS2MemCard, mTitle, 0x0058);
CHECK_OFFSET(cPS2MemCard, mIconFilePath, 0x0079);
CHECK_OFFSET(cPS2MemCard, mFileName, 0x00B9);
CHECK_OFFSET(cPS2MemCard, mFilePath, 0x00F9);
CHECK_OFFSET(cPS2MemCard, mDirPattern, 0x0139);
CHECK_OFFSET(cPS2MemCard, pad_179, 0x0179);
CHECK_OFFSET(cPS2MemCard, mDevices, 0x017C);
CHECK_OFFSET(cPS2MemCard, mFileSlots, 0x01A4);
CHECK_OFFSET(cPS2MemCard, pad_474, 0x0474);
CHECK_OFFSET(cPS2MemCard, mFileDirEntry, 0x0480);
CHECK_OFFSET(cPS2MemCard, mDirTable, 0x04C0);
CHECK_OFFSET(cPS2MemCard, mSourceIconPath, 0x14C0);
CHECK_OFFSET(cPS2MemCard, mOpenMode, 0x14E0);
CHECK_OFFSET(cPS2MemCard, mSeekOffset, 0x14E4);
CHECK_OFFSET(cPS2MemCard, mSeekOrigin, 0x14E8);
CHECK_OFFSET(cPS2MemCard, pad_14EC, 0x14EC);
CHECK_SIZE(cPS2MemCard, 0x1500);

extern unsigned char sjisToAscii_punctuationTable[];
extern unsigned char sjisToAscii_rangeTable[6];
extern unsigned short asciiToSjis_punctuationTable[];

extern "C" bool istr_free(void* block);
extern "C" char* strcpy2(char* dst, const unsigned short* src);
extern "C" int istr_strlen16(unsigned short* str);
extern "C" int strlen1(unsigned short* str);
extern "C" short convertAsciiCharToShiftJis(unsigned char asciiChar);
extern "C" unsigned char convertShiftJisCharToAscii(unsigned int code);
extern "C" unsigned short* strcat1(unsigned short* dst, unsigned short* src);
extern "C" unsigned short* strcpy3(unsigned short* dst, const char* src);
extern "C" void gameLink_getTick();
extern "C" void gameLink_yield(int ms);
extern "C" void lowercaseString(char* str);
extern "C" void* istr_alloc(const char* name, int size, int zeroFlag);
extern "C" void* istr_realloc(void* block, const char* name, int size, int zeroFlag);

#endif /* UTIL_BXPS2MEMCARD_H */
