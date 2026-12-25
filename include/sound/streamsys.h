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

    void STREAM_CreateInstance(int idx, int heap, int extra);
    void STREAM_CreateInstance(int idx, int heap, char* mem, int size, int n, int maxChunks);
    void STREAM_Create(int streamIndex, float* volControl, int memType,
            int buffSpace);
    void STREAM_SetBigFile(int i, const char* val);
    void STREAM_Destroy(int i);
    void STREAM_Update();
    void STREAM_Pause();
    void STREAM_Resume();
    int STREAM_Queue(int i, int holdTime, const char* buf, int offset);
    int STREAM_Queue1(int idx, int holdTime, int element, int offset);
    int STREAM_Requests(int i);
    void STREAM_Purge(int i);
    float STREAM_TimeRemaining(int i);
    float STREAM_RequestLength(int idx);
    bool STREAM_IsBufferFilled(int idx, int minVal);
    bool STREAM_IsCurrRequestedRead(int idx);
    bool STREAM_IsRequestedDequeued(int handle);
    bool STREAM_IsRequestedPlaying(int handle);
    bool STREAM_Playing(int i);
    void STREAM_ReleaseHold(int idx);
    void STREAM_ReleaseHold1(int idx, int requestHandle);
    void STREAM_SetVolControl(int i, float* val);
    void STREAM_SetBaseVolume(int idx, int val);
    int STREAM_GetHandle(int idx);
    int STREAM_GetCurrActiveSampleHandle(int i);
    cStreamInstance* STREAM_GetInstance(int index);
    int STREAM_ReleaseHoldCallback(cMonitorInstance* monitorInst);
    int STREAM_TimeMult(int idx, int multAmount);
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
