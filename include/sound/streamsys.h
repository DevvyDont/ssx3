#ifndef SOUND_STREAMSYS_H
#define SOUND_STREAMSYS_H
#pragma interface

// cStreamSys: the streamed-audio system: a table of cStreamInstance (one per stream: music, speech ...) driven by the
// STREAM_* calls (create, queue, pause / resume, release-hold, time queries).
//   cStreamSys : virtual cBankManager (: cAsyncSys, cBankMonitor, virtual cSoundSys)
// It is itself a virtual base of cMusicSys and cSpeechSys (sound/musicsys.h, sound/speechsys.h), so the one retail
// instance is the shared cStreamSys of the cSSXAudio: gSSXAudio + 0x7768. cMusicSys / cSpeechSys reach it through
// their virtual-base pointers. EA's source is sound/streamsys.cpp (the July 2003 preview's assert strings; builds/x/v2
// segment_files); retail methods are sound/streamsys 0x002AA490 (ctor) ... 0x002AB1C8 (STREAM_TimeMult), after the
// cStreamInstance methods.
//
// Non-virtual part 0xC [R]: the ctor's in-charge branch (never taken in retail: cSSXAudio, cController, cSpeechSys
// and cMusicSys all call cStreamSys_cStreamSys(vbase, 0, ...)) puts cSoundSys at this + 0xC and cBankManager at
// this + 0x14 (sw this + 0x14 into 0x0, this + 0xC into cBankManager + 0x1D8 = 0x1EC); [U] in cSSXAudio the
// object ends at 0x7774 (then tail padding). A complete cStreamSys is 0xC + 0x8 (cSoundSys) + 0xAD0 (cBankManager) =
// 0xAE4, which is On Tour's DWARF size. cStreamSys declares no virtuals of its own (no vptr in the non-virtual part);
// its ctor / dtor store the virtual-base tables _vt$10cStreamSys$9cSoundSys (cStreamSys_cSoundSys_vtbl, at cSoundSys + 0x4),
// _vt$10cStreamSys$12cBankManager (cStreamSys_cBankManager_vtbl, at cBankManager + 0x1D4) and cBankMonitor_vtbl
// (cBankManager + 0xAB0).
//
// A real C++ class with real virtual inheritance (`#pragma interface`; equates after the class). Evidence tags:
//   [R] retail constructor cStreamSys_cStreamSys (allocation tag "StreamArray") and destructor _$_10cStreamSys;
//   [O] SSX On Tour's DWARF (class cStreamSys: mNumStreams 0x4, mStreamInstance 0x8; same offsets);
//   [U] how the retail STREAM_* methods use the field.

#include "layout.h"
#include "vtable.h"
#include "sound/bankmanager.h"   // the virtual base

struct cStreamInstance;

struct cMonitorInstance;

struct cStreamSys : virtual cBankManager {
    // 0x000: g++ 2.95's virtual-base pointer to cBankManager ([R] this + 0x14 in a complete cStreamSys; cSSXAudio +
    //        0x6C98); [U] STREAM_Create reaches the play options through it, the ctor / dtor patch the base vtables
    int mNumStreams;                    // 0x004 [O]; [R] the ctor stores its count; [U] the loop bound of
                                        //       STREAM_Update / STREAM_Pause / STREAM_Resume and of the dtor
    cStreamInstance** mStreamInstance;  // 0x008 [O]; [R] operator new[](count * 4, "StreamArray"), zeroed by the ctor;
                                        //       the dtor destroys each instance (cStreamInstance::~cStreamInstance(p,
                                        //       3))
                                        //       and frees it; [U] every STREAM_* method indexes it by stream number

    // The retail label on the PS2 build only (a class with virtual bases: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cStreamSys(int maxBanks, int count, int audioMode) __asm__("cStreamSys_cStreamSys");
#else
    cStreamSys(int maxBanks, int count, int audioMode);
#endif /* RETAIL_VTABLES */
    // overrides the virtual-base dtors (cStreamSys_cSoundSys_vtbl, cStreamSys_cBankManager_vtbl slot 1)
    ~cStreamSys();

    // Methods bound to their retail symbols by asm labels.
    void STREAM_CreateInstance(int idx, int heap, int extra) __asm__("cStreamSys_STREAM_CreateInstance");
    void STREAM_CreateInstance1(int idx, int heap, char* mem, int size, int n, int maxChunks)
        __asm__("cStreamSys_STREAM_CreateInstance1");
    void STREAM_Create(int streamIndex, float* volControl, int memType,
            int buffSpace) __asm__("cStreamSys_STREAM_Create");
    void STREAM_SetBigFile(int i, const char* val) __asm__("cStreamSys_STREAM_SetBigFile");
    void STREAM_Destroy(int i) __asm__("cStreamSys_STREAM_Destroy");
    void STREAM_Update() __asm__("cStreamSys_STREAM_Update");
    void STREAM_Pause() __asm__("cStreamSys_STREAM_Pause");
    void STREAM_Resume() __asm__("cStreamSys_STREAM_Resume");
    int STREAM_Queue(int i, int holdTime, const char* buf, int offset) __asm__("cStreamSys_STREAM_Queue");
    int STREAM_Queue1(int idx, int holdTime, int element, int offset) __asm__("cStreamSys_STREAM_Queue1");
    int STREAM_Requests(int i) __asm__("cStreamSys_STREAM_Requests");
    void STREAM_Purge(int i) __asm__("cStreamSys_STREAM_Purge");
    float STREAM_TimeRemaining(int i) __asm__("cStreamSys_STREAM_TimeRemaining");
    float STREAM_RequestLength(int idx) __asm__("cStreamSys_STREAM_RequestLength");
    bool STREAM_IsBufferFilled(int idx, int minVal) __asm__("cStreamSys_STREAM_IsBufferFilled");
    bool STREAM_IsCurrRequestedRead(int idx) __asm__("cStreamSys_STREAM_IsCurrRequestedRead");
    bool STREAM_IsRequestedDequeued(int handle) __asm__("cStreamSys_STREAM_IsRequestedDequeued");
    bool STREAM_IsRequestedPlaying(int handle) __asm__("cStreamSys_STREAM_IsRequestedPlaying");
    bool STREAM_Playing(int i) __asm__("cStreamSys_STREAM_Playing");
    void STREAM_ReleaseHold(int idx) __asm__("cStreamSys_STREAM_ReleaseHold");
    void STREAM_ReleaseHold1(int idx, int requestHandle) __asm__("cStreamSys_STREAM_ReleaseHold1");
    void STREAM_SetVolControl(int i, float* val) __asm__("cStreamSys_STREAM_SetVolControl");
    void STREAM_SetBaseVolume(int idx, int val) __asm__("cStreamSys_STREAM_SetBaseVolume");
    int STREAM_GetHandle(int idx) __asm__("cStreamSys_STREAM_GetHandle");
    int STREAM_GetCurrActiveSampleHandle(int i) __asm__("cStreamSys_STREAM_GetCurrActiveSampleHandle");
    cStreamInstance* STREAM_GetInstance(int index) __asm__("cStreamSys_STREAM_GetInstance__FPvi");
    int STREAM_ReleaseHoldCallback(cMonitorInstance* monitorInst) __asm__("cStreamSys_STREAM_ReleaseHoldCallback");
    int STREAM_TimeMult(int idx, int multAmount) __asm__("cStreamSys_STREAM_TimeMult");
};

CHECK_OFFSET(cStreamSys, mNumStreams, 0x004);
CHECK_OFFSET(cStreamSys, mStreamInstance, 0x008);
CHECK_SIZE(cStreamSys, 0xC + sizeof(cBankManager));
RETAIL_VTABLE_ALIAS("_vt$10cStreamSys$9cSoundSys", "cStreamSys_cSoundSys_vtbl")   // the cSoundSys-in-cStreamSys vtable
// the cBankManager-in-cStreamSys vtable
RETAIL_VTABLE_ALIAS("_vt$10cStreamSys$12cBankManager", "cStreamSys_cBankManager_vtbl")
// retail stores cBankMonitor's own table there
RETAIL_VTABLE_ALIAS("_vt$10cStreamSys$12cBankMonitor", "cBankMonitor_vtbl")

#endif /* SOUND_STREAMSYS_H */
