#ifndef SOUND_CROWDSYS_H
#define SOUND_CROWDSYS_H
#pragma interface

// cCrowdSys and cCrowdInstance: the crowd ambience / cheer system. One cCrowdInstance per viewport tracks up to 15
// crowd objects (world positions registered by the crowd managers), groups them into 3 ambient loops and plays
// one-shot cheers (TRICK / FALL / ANTICIPATE sample lists from data/config/crowd.inf, per crowd intensity).
// EA source d:/ssx/code/source/sound/crowdsys.cpp (preview assert strings: "gpCrowdSys", "mpCrowdInstances",
// "mViewPort >= 0", "mCrowdObjectsInfo[ crowdObjectHandle ].pCrowdObjectPos != NULL", "mNumCrowdAmbience", ...).
// Retail methods: sound/crowdsys unit 0x2A4BA8..0x2A77F8, plus the out-of-line inline CROWD_GetData
// (cCrowdSys_CROWD_GetData,
// sound/all_in_one_sound).
//   cCrowdSys : cMidiSys (0x0) : cBankSys, virtual cBankManager
// cCrowdSys non-virtual part 0x118 [R]: its ctor cCrowdSys_cCrowdSys (inchrg != 0) puts cSoundSys at this + 0x118 and
// cBankManager at this + 0x120 (vtables cCrowdSys_cSoundSys_vtbl / cCrowdSys_cBankManager_vtbl have deltas -0x118 / -0x120), stores vtable
// cCrowdSys_vtbl at 0xC (_vt$9cCrowdSys: slot 1 cBankSys's cBankSys_SFX_Play2D, slot 2 pure virtual) and itself in
// gpCrowdSys (EA name gpCrowdSys). In cSSXAudio the next base, cMusicSys, starts at 0x118 (sound/ssxaudio.h). The
// preview's cCrowdSys / cCrowdInstance offsets agree with retail (asserts checked at preview 0x275AF8..0x278E0C).
//
// cCrowdSys is a real C++ class (`#pragma interface`; equates after the class) over cMidiSys. Evidence tags:
//   [R] retail constructors / destructors (cCrowdSys_cCrowdSys / _$_9cCrowdSys, cCrowdInstance cCrowdInstance_cCrowdInstance /
//       cCrowdInstance::~cCrowdInstance), allocation tags, the crowd.inf keys cCrowdSys_ReadSection parses;
//   [P] the July 2003 preview: assert strings next to the field they test, CROWD_GetData's linkonce;
//   [U] how the retail methods use the field.
// On Tour has no crowd sound system: no [O] evidence. Struct names other than cCrowdSys / cCrowdInstance are ours.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "sound/midisys.h"   // the base
#include "bx/memory.h"


// One crowd sample list (0x18; our name): up to 5 loaded sample banks (kCROWDSYS_MAXVARIATIONS_PER_CATEGORY), one
// picked at random. Methods: ctor tCrowdEventData::tCrowdEventData, dtor tCrowdEventData::~tCrowdEventData, Add tCrowdEventData_LoadSample (FILE_loadz the file),
// Pick tCrowdEventData_GetRandomSample (mpData[BXrand() % mNumEventData]), Clear tCrowdEventData_FreeSamples (cMemMan_free each).

struct tCrowdEventData {
    int mNumEventData; // 0x00 [P] assert "mNumEventData < kCROWDSYS_MAXVARIATIONS_PER_CATEGORY" (Add); [R] ctor 0
    void* mpData[5];   // 0x04 [P] asserts "mpData[ mNumEventData ] == NULL", "mpData[ iCount ]"; [R] ctor zeroes 5

    // Methods bound to their retail symbols by asm labels.
    bool LoadSample(const char* name, int flags) __asm__("tCrowdEventData_LoadSample");
    void* GetRandomSample() __asm__("tCrowdEventData_GetRandomSample");
    void FreeSamples() __asm__("tCrowdEventData_FreeSamples");

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    tCrowdEventData();
    ~tCrowdEventData();
    static void operator delete(void* p) { operator_delete((int*)p); }
};

// One crowd intensity's cheer data (0x54; [P] cCrowdSys::CROWD_GetData(eCrowdIntensity) returns &mCrowdData[i]).
// The crowd.inf keys (cCrowdSys_ReadSection, "<KEY><intensity + 1>") name the members.
struct tCrowdData {
    tCrowdEventData mTrick;      // 0x00 [R] crowd.inf TRICK%d sample files
    tCrowdEventData mFall;       // 0x18 [R] crowd.inf FALL%d
    tCrowdEventData mAnticipate; // 0x30 [R] crowd.inf ANTICIPATE%d
    float mAttack;               // 0x48 [R] crowd.inf ATTACK%d (AssignFloat); [U] cheer volume ramp (cCrowdInstance_UpdateLoopPitch), start time (cCrowdInstance_PlayTrickCheer: mAttack + mDecay)
    float mDecay;                // 0x4C [R] crowd.inf DECAY%d (AssignFloat); [U] cCrowdInstance_UpdateLoopPitch
    float mMaxBend;              // 0x50 [R] crowd.inf MAXBEND%d (AssignFloat); [U] cCrowdInstance_UpdateLoopPitch scales the cheer's bend by it
};

// One crowd object of a cCrowdInstance (0xC; our struct name, EA member names from the preview's asserts).
struct tCrowdAmbientInfo;
struct tCrowdObjectInfo {
    const t4Vector* pCrowdObjectPos; // 0x0 [P] "mCrowdObjectsInfo[ crowdObjectHandle ].pCrowdObjectPos != NULL", "pCurrCrowdObjectInfo->pCrowdObjectPos"; [U] 0 = free slot
    int loudness;                       // 0x4 (name ours) [U] cCrowdInstance_AddObject takes the object's OPTS base volume;
                                        //        cCrowdSys cCrowdSys_SetObjectLoudness -> cCrowdInstance_SetObjectLoudness sets it; cCrowdInstance_Update
                                        //        weights the positions and loops by it
    tCrowdAmbientInfo* pInfo;        // 0x8 [P] "pCurrCrowdObjectInfo->pInfo" (the ambient loop the object feeds; cCrowdInstance_Update calls it pCurrAmbientInfo)
};

// One ambient loop of a cCrowdInstance (0x30; our struct name, EA member names from the preview's asserts).
struct tCrowdAmbientInfo {
    int sampleID;      // 0x00 [P] "mCrowdAmbientInfo[ iCount ].sampleID == -1" (preview lw 0xE0 + i * 0x30); [R] ctor -1
    int handle;        // 0x04 [P] "mCrowdAmbientInfo[ iCount ].handle == -1" (preview lw 0xE4 + i * 0x30); [R] ctor -1
    int numObjects;    // 0x08 [P] "pInfo->numObjects"; [R] ctor 0; [U] crowd objects feeding this loop
    char unk_0C[0x4];  // 0x0C padding (t4Vector alignment)
    t4Vector averagePos;                // 0x10 (name ours) [U] cCrowdInstance_Update: the loop's averaged object position;
                                        //        cCrowdInstance_AddObject plays the loop there
    int index;                          // 0x20 (name ours) [R] ctor stores the loop's index (0..2); [U] cCrowdInstance_Update
                                        //        indexes its per-loop sums with it
    char unk_24[0xC];  // 0x24 padding (16-byte stride)
};

// cCrowdInstance: one viewport's crowd sound (0x190 [R]: cCrowdSys::Init (cCrowdSys_Init) allocates
// operator new[](n x 0x190, "CrowdInstances"), every cCrowdSys method indexes mpCrowdInstances with stride 0x190).
// Class name from that tag and the preview's "pCrowdInstance" / "kCrowdInstanceTagBits". No vtable.
struct cBankMonitor;
struct cBankMonitorInstance;

// How keen the crowd is: 0, 1 or 2; EA's name for none (its assert has it).
enum { keCrowdIntensity_Num = 3 };
// cCrowdInstance::mCheerState (names ours): the anticipation of a trick, asked for and then playing.
enum eCheerState { kCheer_None = 0, kCheer_Requested = 1, kCheer_Playing = 2 };

struct cCrowdInstance {
    int mViewPort;                             // 0x000 [P] "mViewPort >= 0", "mViewPort == -1", "mViewPort == pOpts->OPTS_GetViewport()"; [R] ctor -1; [U] OPTS_Viewport of its sounds (cCrowdInstance_PlayTrickCheer)
    char unk_004[0xC];                         // 0x004 no access (t4Vector alignment)
    t4Vector mCrowdPos;                 // 0x010 (name ours) [R] ctor zeroes; [U] Update / AddObject (sq):
                                        //        the crowd's averaged position; cCrowdInstance_PlayTrickCheer passes &mCrowdPos as the
                                        //        cheer's OPTS_Position
    tCrowdObjectInfo mCrowdObjectsInfo[15];    // 0x020 [P] "crowdObjectHandle < kCROWDSYS_MAXCROWDOBJECTS_PER_VIEWPORT" (15: preview slti 15); [R] ctor zeroes
    int mNumCrowdObjects;                      // 0x0D4 [P] "mNumCrowdObjects > 0" (preview lw 0xD4); [R] ctor 0
    int mCrowdBank;                     // 0x0D8 (name ours) [R] ctor -1; cCrowdSys::Init sets every instance's to its
                                        //        4th argument; [U] the MIDI bank of the cheer and the ambient loops
                                        //        (cCrowdInstance_PlayTrickCheer -> MIDI_Begin(mCrowdBank, sample))
    char unk_0DC[0x4];                         // 0x0DC no access (padding)
    tCrowdAmbientInfo mCrowdAmbientInfo[3];    // 0x0E0 [P] the asserts above; [R] ctor
    int mNumCrowdAmbience;                     // 0x170 [P] "mNumCrowdAmbience" (preview lw 0x170); [R] ctor 0
    int mCheerHandle;                   // 0x174 (name ours) [R] ctor -1; [U] the cheer's voice handle (cCrowdInstance_PlayTrickCheer =
                                        //        MIDI_End(); cCrowdInstance_StopCheer BANKMONITOR_StopHandle()s it and resets -1)
    int mLoudness;                      // 0x178 (name ours) [R] ctor 0; [U] the crowd's loudness: cCrowdInstance_Update /
                                        //        cCrowdInstance_RemoveObject write it, cCrowdInstance_PlayTrickCheer plays the cheer at it (OPTS_Vol)
    float* mpVolControl;                // 0x17C (name ours) [R] ctor 0; [U] cCrowdInstance_AddObject copies the object's
                                        //        OPTS_VolControl (a float*) in; cCrowdInstance_PlayTrickCheer and the ambient loops
                                        //        play with it
    int mCheerState;                    // 0x180 (name ours) [R] ctor 0; [U] cheer state 0/1/2 (cCrowdInstance_RequestAnticipation 0 -> 1,
                                        //        cCrowdInstance_CancelAnticipation / cCrowdInstance_StopCheer -> 0, cCrowdInstance_RemoveObject 2 -> 1)
    int mAmbientCheerIntensity;                // 0x184 [P] "mAmbientCheerIntensity != keCrowdIntensity_Num" (preview lw 0x184 vs 3); [R] ctor 3 (keCrowdIntensity_Num); [U] cCrowdInstance_PlayTrickCheer / cCrowdInstance_PlayFallCheer store the intensity played
    float mCheerTimeLeft;               // 0x188 (name ours) [R] ctor 0; [U] cheer time left: cCrowdInstance_PlayTrickCheer = mAttack +
                                        //        mDecay, cCrowdInstance_UpdateLoopPitch counts it down, cCrowdInstance_StopCheer / cCrowdInstance_RemoveObject
                                        //        clamp it to 0.25
    int mCurrentCheer;                  // 0x18C (name ours) [R] ctor 0; [U] the cheer playing: cCrowdInstance_PlayTrickCheer =
                                        //        intensity + 1 (ANTICIPATE), cCrowdInstance_PlayFallCheer = ~intensity (FALL),
                                        //        cCrowdInstance_RemoveObject / cCrowdInstance_Update 0 (none); cCrowdSys cCrowdSys_GetCurrentCheer
                                        //        returns it

    // Methods bound to their retail symbols by asm labels.
    int AddObject(cBankMonitor* opts, int ambientPatch) __asm__("cCrowdInstance_AddObject");
    void RemoveObject(int idx, float fade) __asm__("cCrowdInstance_RemoveObject");
    void RemoveAllObjects(float fade) __asm__("cCrowdInstance_RemoveAllObjects");
    void SetObjectLoudness(int i, int newValue) __asm__("cCrowdInstance_SetObjectLoudness");
    void PlayTrickCheer(int intensity) __asm__("cCrowdInstance_PlayTrickCheer");
    void PlayFallCheer(int intensity) __asm__("cCrowdInstance_PlayFallCheer");
    void RequestAnticipation() __asm__("cCrowdInstance_RequestAnticipation");
    void CancelAnticipation() __asm__("cCrowdInstance_CancelAnticipation");
    void StopCheer() __asm__("cCrowdInstance_StopCheer");
    void Update() __asm__("cCrowdInstance_Update");
    void UpdateLoopPitch(cBankMonitorInstance* obj, float dt) __asm__("cCrowdInstance_UpdateLoopPitch");

    // Constructor (defined in sound/crowdsys.cpp through the constructor's own view of the class) / destructor (g++
    // 2.95 names its symbol itself, _$_<n>cX).
    cCrowdInstance() __asm__("cCrowdInstance_cCrowdInstance");
    ~cCrowdInstance();
    static void operator delete(void* p) { operator_delete((int*)p); }
    // [R] cCrowdSys_Shutdown frees the "CrowdInstances" array (count cookie 0x10 bytes before it) with cMemMan_free.
    static void operator delete[](void* p) { cMemMan_free(p); }
};

struct cBankMonitorInstance;

struct cCrowdSys : cMidiSys {
    // 0x000 .. 0x013: cMidiSys (sound/midisys.h; the vptr at 0xC holds [R] cCrowdSys_vtbl in the cCrowdSys ctor/dtor,
    //        cSSXAudio_vtbl in cSSXAudio)
    int mNumInstances;                 // 0x014 [P] "viewport >= 0 && viewport < mNumInstances" (preview lw 0x14); [R] ctor 0; Init (cCrowdSys_Init) stores n; [U] cCrowdSys_Update / cCrowdSys_RemoveAllObjects / cCrowdSys_GetCurrentCheer loop to it
    cCrowdInstance* mpCrowdInstances;  // 0x018 [P] "mpCrowdInstances == NULL" (preview lw 0x18); [R] ctor 0; Init: operator new[](n x 0x190, "CrowdInstances"); DeInit cCrowdSys_Shutdown destroys and frees them
    tCrowdData mCrowdData[3];          // 0x01C [P] CROWD_GetData(eCrowdIntensity) returns this + 0x1C + i * 0x54; [R] ctor constructs 3 (each list by tCrowdEventData::tCrowdEventData); Init/DeInit clear them

    // The retail label on the PS2 build only (a class with virtual bases: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cCrowdSys(int count, int streams, int audioMode) __asm__("cCrowdSys_cCrowdSys");
#else
    cCrowdSys(int count, int streams, int audioMode);
#endif /* RETAIL_VTABLES */
    ~cCrowdSys();     // overrides the virtual-base dtors (cCrowdSys_cSoundSys_vtbl, cCrowdSys_cBankManager_vtbl slot 1)

    // The virtual cCrowdSys adds in its slot 2 (cCrowdSys_vtbl: pure; cSSXAudio_vtbl: cSSXAudio_GetTrickPowerLevel).
    // [U] cCrowdInstance_Update passes its view and its cheer pitch / volume scales (4.12 fixed point, 0x1000 = 1.0)
    // for the override to adjust; cSSXAudio's leaves them as they are.
    virtual int GetTrickPowerLevel(int which, int* pitchScale, int* volumeScale) = 0;   // 2

    // Methods bound to their retail symbols by asm labels.
    tCrowdData* CROWD_GetData(int i) __asm__("cCrowdSys_CROWD_GetData");
    void Update() __asm__("cCrowdSys_Update");
    void Init(const char* name, const char* key, int n, int cheerBank) __asm__("cCrowdSys_Init");
    void Shutdown() __asm__("cCrowdSys_Shutdown");
    void ReadSection(void* parser) __asm__("cCrowdSys_ReadSection");
    void UnpackHandle(int packedId, int* outInstance, int* outSlot) __asm__("cCrowdSys_UnpackHandle");
    void RemoveObject(int id, float fade) __asm__("cCrowdSys_RemoveObject");
    void SetObjectLoudness(int id, int value) __asm__("cCrowdSys_SetObjectLoudness");
    void PlayTrickCheer(int slot, int i) __asm__("cCrowdSys_PlayTrickCheer");
    void PlayFallCheer(int slot, int i) __asm__("cCrowdSys_PlayFallCheer");
    void RequestAnticipation(int i) __asm__("cCrowdSys_RequestAnticipation");
    void CancelAnticipation(int i) __asm__("cCrowdSys_CancelAnticipation");
    int AddObject(int ambientPatch) __asm__("cCrowdSys_AddObject");
    void RemoveAllObjects() __asm__("cCrowdSys_RemoveAllObjects");
    void LoopPitchCallback(cBankMonitorInstance* obj, float dt) __asm__("cCrowdSys_LoopPitchCallback");
    int GetCurrentCheer(int i) __asm__("cCrowdSys_GetCurrentCheer");
    void OpenObjectOpts() __asm__("cCrowdSys_OpenObjectOpts");
};

CHECK_OFFSET(tCrowdEventData, mNumEventData, 0x00);
CHECK_OFFSET(tCrowdEventData, mpData, 0x04);
CHECK_SIZE(tCrowdEventData, 0x18);
CHECK_OFFSET(tCrowdData, mTrick, 0x00);
CHECK_OFFSET(tCrowdData, mFall, 0x18);
CHECK_OFFSET(tCrowdData, mAnticipate, 0x30);
CHECK_OFFSET(tCrowdData, mAttack, 0x48);
CHECK_OFFSET(tCrowdData, mDecay, 0x4C);
CHECK_OFFSET(tCrowdData, mMaxBend, 0x50);
CHECK_SIZE(tCrowdData, 0x54);
CHECK_OFFSET(tCrowdObjectInfo, pCrowdObjectPos, 0x0);
CHECK_OFFSET(tCrowdObjectInfo, loudness, 0x4);
CHECK_OFFSET(tCrowdObjectInfo, pInfo, 0x8);
CHECK_SIZE(tCrowdObjectInfo, 0xC);
CHECK_OFFSET(tCrowdAmbientInfo, sampleID, 0x00);
CHECK_OFFSET(tCrowdAmbientInfo, handle, 0x04);
CHECK_OFFSET(tCrowdAmbientInfo, numObjects, 0x08);
CHECK_OFFSET(tCrowdAmbientInfo, unk_0C, 0x0C);
CHECK_OFFSET(tCrowdAmbientInfo, averagePos, 0x10);
CHECK_OFFSET(tCrowdAmbientInfo, index, 0x20);
CHECK_OFFSET(tCrowdAmbientInfo, unk_24, 0x24);
CHECK_SIZE(tCrowdAmbientInfo, 0x30);
CHECK_OFFSET(cCrowdInstance, mViewPort, 0x000);
CHECK_OFFSET(cCrowdInstance, unk_004, 0x004);
CHECK_OFFSET(cCrowdInstance, mCrowdPos, 0x010);
CHECK_OFFSET(cCrowdInstance, mCrowdObjectsInfo, 0x020);
CHECK_OFFSET(cCrowdInstance, mNumCrowdObjects, 0x0D4);
CHECK_OFFSET(cCrowdInstance, mCrowdBank, 0x0D8);
CHECK_OFFSET(cCrowdInstance, unk_0DC, 0x0DC);
CHECK_OFFSET(cCrowdInstance, mCrowdAmbientInfo, 0x0E0);
CHECK_OFFSET(cCrowdInstance, mNumCrowdAmbience, 0x170);
CHECK_OFFSET(cCrowdInstance, mCheerHandle, 0x174);
CHECK_OFFSET(cCrowdInstance, mLoudness, 0x178);
CHECK_OFFSET(cCrowdInstance, mpVolControl, 0x17C);
CHECK_OFFSET(cCrowdInstance, mCheerState, 0x180);
CHECK_OFFSET(cCrowdInstance, mAmbientCheerIntensity, 0x184);
CHECK_OFFSET(cCrowdInstance, mCheerTimeLeft, 0x188);
CHECK_OFFSET(cCrowdInstance, mCurrentCheer, 0x18C);
CHECK_SIZE(cCrowdInstance, 0x190);
CHECK_OFFSET(cCrowdSys, mNumInstances, 0x014);
CHECK_OFFSET(cCrowdSys, mpCrowdInstances, 0x018);
CHECK_OFFSET(cCrowdSys, mCrowdData, 0x01C);
CHECK_SIZE(cCrowdSys, 0x118 + sizeof(cBankManager));
RETAIL_VTABLE_ALIAS("_vt$9cCrowdSys", "cCrowdSys_vtbl")
RETAIL_VTABLE_ALIAS("_vt$9cCrowdSys$9cSoundSys", "cCrowdSys_cSoundSys_vtbl")   // the cSoundSys-in-cCrowdSys vtable
// the cBankManager-in-cCrowdSys vtable
RETAIL_VTABLE_ALIAS("_vt$9cCrowdSys$12cBankManager", "cCrowdSys_cBankManager_vtbl")
// retail stores cBankMonitor's own table there
RETAIL_VTABLE_ALIAS("_vt$9cCrowdSys$12cBankMonitor", "cBankMonitor_vtbl")

// The crowd system: cCrowdSys_cCrowdSys stores itself here, _$_9cCrowdSys clears it. EA name gpCrowdSys (preview assert
// "gpCrowdSys" on the same gp-relative global; candidate for a symbol_addrs rename gpCrowdSys -> gpCrowdSys).
extern cCrowdSys* gpCrowdSys;       // [R] the cCrowdSys ctor cCrowdSys_cCrowdSys stores self, its dtor clears it

extern void* cCrowdSys_vtbl[];

int func_002A1BD0(void* self);

inline tCrowdData* cCrowdSys::CROWD_GetData(int i) { return &mCrowdData[i]; }

#endif /* SOUND_CROWDSYS_H */
