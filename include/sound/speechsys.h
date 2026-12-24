#ifndef SOUND_SPEECHSYS_H
#define SOUND_SPEECHSYS_H
#pragma interface

// cSpeechSys: the speech (DJ / PA / character) streaming system: two speech instances (one per stream), the per-
// language speech .big files, and a short table of pending speech requests. EA source
// d:/ssx/code/source/sound/speechsys.cpp (preview assert strings); retail methods are in the sound/speechsys unit
// (0x2B07F8..0x2B1780) plus out-of-line inline functions in sound/all_in_one_sound (0x2BACF0..0x2BAD14).
// One instance: the cSpeechSys base of cController, i.e. gSSXAudio + 0x5560 (sound/ssxaudio.h), built by the
// cController ctor cSpeechSys_cSpeechSys(this + 0x5560, 0, ...); cSpeechSys_instance points at it.
//   cSpeechSys : virtual cStreamSys (: virtual cBankManager : cAsyncSys, cBankMonitor, virtual cSoundSys)
// Non-virtual part 0x1C0 [R]: in a complete cSpeechSys the ctor (inchrg != 0) puts cSoundSys at +0x1C0, cBankManager
// at +0x1C8 and cStreamSys at +0xC98; in cSSXAudio the cController data starts at 0x5560 + 0x1C0 = 0x5720. Vtable
// cSpeechSys_vtbl (cSpeechSys / cController), cSSXAudio_cSpeechSys_vtbl (cSSXAudio).
//
// A real C++ class with real virtual inheritance (`#pragma interface`; equates after the class). Evidence tags:
//   [R] retail constructor cSpeechSys_cSpeechSys and destructor _$_10cSpeechSys;
//   [U] how retail code uses the field.
// The preview's cSpeechSys accessors (UpdateSpeechVolume, GetSpeechVolumeIdentifier) touch no field; layout_xlate.py
// pairs only the vptr (preview 0x158 -> retail 0x1BC: retail added 0x64 bytes, the .big-file name table fits that).
// On Tour has no cSpeechSys. Names come from allocation tags where they exist, otherwise unk_.

#include "layout.h"
#include "vtable.h"
#include "sound/streamsys.h"   // the virtual base
struct cSpeechInstance;  // sound/speechinstance.h
struct cRider;           // ai/rider.h

// One pending speech request (0x20; our name). [U] cSpeechSys_AddRequest adds one (timer 180 frames; refreshes a match),
// cSpeechSys_AgeRequests counts timers down, cSpeechSys_ApplyRequest applies a matching request to its speech instance
// (mPosition / mUserInfo / mRadius / mIsHuman / mViewport), cSpeechSys_RemoveRequest drops it.
struct tSpeechRequest { // member names are ours, from use
    int used;       // 0x00 [U] cSpeechSys_AddRequest 1; cSpeechSys_ClearRequests clears all; cSpeechSys_RemoveRequest 0
    int timer;      // 0x04 [U] cSpeechSys_AddRequest 180; cSpeechSys_AgeRequests decrements, frees at 0
    int instance;   // 0x08 [U] speech instance index (0..1) the request is for (cSpeechSys_AddRequest/cSpeechSys_ApplyRequest match on it)
    int id;         // 0x0C [U] request key (matched with instance)
    cRider* object; // 0x10 [U] the rider the speech is for (every AddRequest caller passes one); ApplyRequest reads
                    //      its getPosition(), isHuman() and mViewIndex
    int userInfo;   // 0x14 (name ours) [U] cSpeechSys_AddRequest stores its identity argument; cSpeechSys_ApplyRequest
                    //      -> instance mUserInfo
    float radius;   // 0x18 (name ours) [U] cSpeechSys_AddRequest stores its request value; cSpeechSys_ApplyRequest
                    //      -> instance mRadius
    void (*callback)(int); // 0x1C [U] cSpeechSys_AddRequest stores it; cSpeechSys_ApplyRequest copies it to mCallback (0 clears mCallback / mCallbackInstance)
};

struct cMonitorInstance;

struct cSpeechSys : virtual cStreamSys {
    // 0x000: g++ 2.95's virtual-base pointer to cStreamSys (= this + 0xC98 in a complete object; cSSXAudio + 0x7768);
    //        [U] methods reach cBankManager as **(this) and its cBankMonitor as **(this) + 0x1D8
    cSpeechInstance** mSpeechInstance;  // 0x004 [R] operator new[](2 x 4, "mSpeechInstance"), both 0; [U] cSpeechSys_CreateInstance
                                        //       fills slot i with cMemMan_alloc(0x904, "SpeechInstance") + ctor
                                        //       cSpeechInstance::cSpeechInstance; the dtor frees the array
    void* mpBankMem;                    // 0x008 (our name, after the "bank mem" tag) [U] SPCH_Init: MEM_alloc("bank
                                        //       mem", n, 0) (the speech bank buffer); cSpeechSys_Shutdown MEM_free()s and
                                        //       clears it
    void (*mCallback)(int);             // 0x00C (our name) [R] ctor 0; [U] cSpeechSys_PlayEvent calls it with the started
                                        //       speech's handle (result unused); cSpeechSys_TriggerSpeech stores it, cSpeechSys_ApplyRequest
                                        //       as an int
    int mCallbackInstance;              // 0x010 (our name) [R] ctor -1; [U] the speech instance index mCallback is armed for (cSpeechSys_PlayEvent compares, cSpeechSys_TriggerSpeech sets/clears)
    char unk_014[0x4];                  // 0x014 no access found
    tSpeechRequest mRequest[10];        // 0x018 [R] ctor clears every used flag (cSpeechSys_ClearRequests); [U] cSpeechSys_AddRequest/cSpeechSys_ApplyRequest/cSpeechSys_RemoveRequest/cSpeechSys_AgeRequests
    char mBigFileName[5][0x14];         // 0x158 [R] ctor copies "audio/speech.big", "audio/english.big", "audio/french.big", "audio/german.big", "audio/spanish.big"; [U] retail accessor cSpeechSys_getBigFileName returns this + 0x158 + 20 * i
    // 0x1BC: g++ 2.95's vptr ([R] cSpeechSys_vtbl in the cSpeechSys ctor/dtor, cSSXAudio_cSpeechSys_vtbl in cSSXAudio;
    //        [U] cSpeechSys_ApplyVolumeCallback calls slot 3 through it)

    // The retail label on the PS2 build only (a class with virtual bases: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cSpeechSys(int maxBanks, int maxStreams, int audioMode) __asm__("cSpeechSys_cSpeechSys");
#else
    cSpeechSys(int maxBanks, int maxStreams, int audioMode);
#endif /* RETAIL_VTABLES */
    // overrides the virtual-base dtors (cSpeechSys_cSoundSys_vtbl, cSpeechSys_cBankManager_vtbl slot 1)
    ~cSpeechSys();

    // The virtuals in cSpeechSys_vtbl's slot order (slots 1 and 4 are pure here; cSSXAudio_cSpeechSys_vtbl fills them
    // with cSSXAudio_PlayPositional and cSSXAudio_PlayPendingDJLine).
    virtual int PlayPositional(int streamIndex, const char* fileName, int fileOffset, const t4Vector* position,
                               int holdTime, int userInfo, float radius, int isHuman, int viewport) = 0;  // 1
    virtual int GetSpeechVolumeIdentifier(int instanceIndex, char* name)
        __asm__("cSpeechSys_GetSpeechVolumeIdentifier");                                                 // 2
    virtual float* UpdateSpeechVolume(int instanceIndex, int type, int charIndex)
        __asm__("cSpeechSys_UpdateSpeechVolume");                                                        // 3
    virtual void PlayPendingDJLine() = 0;                                                                // 4

    // Methods bound to their retail symbols by asm labels.
    char* getBigFileName(int i) __asm__("cSpeechSys_getBigFileName");
    void Update() __asm__("cSpeechSys_Update");
    void Shutdown() __asm__("cSpeechSys_Shutdown");
    int CanTakeSpeech(int i) __asm__("cSpeechSys_CanTakeSpeech");
    void CreateInstance(int i, int streamId, const char* section, float* volControl, int loadLangHead, int reserved)
        __asm__("cSpeechSys_CreateInstance");
    void ReloadInstanceConfig(int i, const char* section) __asm__("cSpeechSys_ReloadInstanceConfig");
    int PlayEvent(int playArgs) __asm__("cSpeechSys_PlayEvent");
    void SetHoldTime(int i, int holdValue) __asm__("cSpeechSys_SetHoldTime");
    void TriggerSpeech(int idx, const t4Vector* position, void (*callback)(int), int userInfo, float radius)
        __asm__("cSpeechSys_TriggerSpeech");
    void FlushChannel(int idx) __asm__("cSpeechSys_FlushChannel");
    void PurgeInstance(int i) __asm__("cSpeechSys_PurgeInstance");
    int IsPlaying(int i) __asm__("cSpeechSys_IsPlaying");
    int GetStreamId(int i) __asm__("cSpeechSys_GetStreamId");
    int ReleaseHoldCallback(cMonitorInstance* msg) __asm__("cSpeechSys_ReleaseHoldCallback");
    int ApplyVolumeCallback(cMonitorInstance* msg) __asm__("cSpeechSys_ApplyVolumeCallback");
    int PollStreamCallback(cMonitorInstance* msg) __asm__("cSpeechSys_PollStreamCallback");
    bool AddRequest(int instIndex, int requestId, cRider* object, int identity, float radius = 0.0f,
                    void (*callback)(int) = 0, int refresh = 0) __asm__("cSpeechSys_AddRequest");
    bool ApplyRequest(int id, int key) __asm__("cSpeechSys_ApplyRequest");
    void ClearRequests() __asm__("cSpeechSys_ClearRequests");
    void RemoveRequest(int idx, int key) __asm__("cSpeechSys_RemoveRequest");
    void AgeRequests() __asm__("cSpeechSys_AgeRequests");
    void StartNextSpeech(int channel) __asm__("cSpeechSys_StartNextSpeech__FPvi");
    void func_002B0FE8(int i, int value) __asm__("func_002B0FE8");

    static int flushingFlag __asm__("cSpeechSys_flushingFlag");
};

CHECK_OFFSET(tSpeechRequest, used, 0x00);
CHECK_OFFSET(tSpeechRequest, timer, 0x04);
CHECK_OFFSET(tSpeechRequest, instance, 0x08);
CHECK_OFFSET(tSpeechRequest, id, 0x0C);
CHECK_OFFSET(tSpeechRequest, object, 0x10);
CHECK_OFFSET(tSpeechRequest, userInfo, 0x14);
CHECK_OFFSET(tSpeechRequest, radius, 0x18);
CHECK_OFFSET(tSpeechRequest, callback, 0x1C);
CHECK_SIZE(tSpeechRequest, 0x20);

CHECK_OFFSET(cSpeechSys, mSpeechInstance, 0x004);
CHECK_OFFSET(cSpeechSys, mpBankMem, 0x008);
CHECK_OFFSET(cSpeechSys, mCallback, 0x00C);
CHECK_OFFSET(cSpeechSys, mCallbackInstance, 0x010);
CHECK_OFFSET(cSpeechSys, unk_014, 0x014);
CHECK_OFFSET(cSpeechSys, mRequest, 0x018);
CHECK_OFFSET(cSpeechSys, mBigFileName, 0x158);
CHECK_SIZE(cSpeechSys, 0x1C0 + sizeof(cStreamSys));
// g++'s vptr offset, for the hand vtable calls whose arguments hold a call (a real virtual call keeps &vt[k] live
// there, where retail kept vt): they read the table through VPTR_AT(speech, SPEECHSYS_VPTR).
#define SPEECHSYS_VPTR 0x1BC
RETAIL_VTABLE_ALIAS("_vt$10cSpeechSys", "cSpeechSys_vtbl")
RETAIL_VTABLE_ALIAS("_vt$10cSpeechSys$9cSoundSys", "cSpeechSys_cSoundSys_vtbl")   // the cSoundSys-in-cSpeechSys vtable
// the cBankManager-in-cSpeechSys vtable
RETAIL_VTABLE_ALIAS("_vt$10cSpeechSys$12cBankManager", "cSpeechSys_cBankManager_vtbl")
// retail stores cBankMonitor's own table there
RETAIL_VTABLE_ALIAS("_vt$10cSpeechSys$12cBankMonitor", "cBankMonitor_vtbl")

// The speech system inside the audio system (cSSXAudio::SpeechSys): its constructor stores itself here, its
// destructor clears it. EA's name for it is unknown.
extern cSpeechSys* cSpeechSys_instance;

extern void* cSpeechSys_vtbl[];

inline int cSpeechSys::GetSpeechVolumeIdentifier(int, char*) { return -1; }
inline float* cSpeechSys::UpdateSpeechVolume(int, int, int) { return 0; }

inline char* cSpeechSys::getBigFileName(int i) { return mBigFileName[i]; }

#endif /* SOUND_SPEECHSYS_H */
