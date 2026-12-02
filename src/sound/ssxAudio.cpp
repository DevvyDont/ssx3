#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "be/beinterface.h"
#include "main/gamemode.h"
#include "world/world.h"
#include "sound/streamsys.h"
#include "sound/bankmanager.h"
#include "bx/math3d.h"
#include "bx/appman.h"
#include "sound/icepick/worldtriggermanager.h"
#include "sound/asyncsys.h"
#include "ealib/hlafile.h"
#include "sound/bankmonitor.h"
#include "worldpainter/worldpainterman.h"
#include "worldpainter/worldpainterquery.h"
#include "ai/rider.h"
#include "be/beintnewrace.h"
#include "sound/ssxaudio.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "main/gameviewman.h"
#include "camera/camera.h"
#if !RETAIL_VTABLES
// Host build: the game's tagged operator new (cMemMan_alloc) for SSXAUDIO_Init's new-expression; the PS2 build calls
// the constructor by its C name.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("sound/ssxAudio", SSXAUDIO_Init);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" char* cSSXAudio_cSSXAudio(cSSXAudio* mem, int a1, int a2, int a3, int a4);
void cMonitor_MONITOR_BeginMonitoring(void*);
extern const char str_SSXAudioSystem[];

/**
 * Creates the game's audio system (gSSXAudio) on first use, then calls cMonitor_MONITOR_BeginMonitoring (unknown) on its bank
 * monitor.
 *
 * The cSSXAudio ("SSXAudioSystem", 0x7780 bytes) is built for 28 banks and 3 streams.
 *
 * @param mode  audio mode, passed to the cSSXAudio constructor (On Tour mode, an eSOUNDDEF_MODE)
 */
extern "C" void SSXAUDIO_Init(int mode)
{
    if (gSSXAudio == 0) {
#if RETAIL_VTABLES
        gSSXAudio = (cSSXAudio*)(cSSXAudio_cSSXAudio((cSSXAudio*)cMemMan_alloc(30592, str_SSXAudioSystem, 0x80000400, 0), 1, 0x1C, 3, mode));
#else
        gSSXAudio = new (str_SSXAudioSystem, 0x80000400, 0) cSSXAudio(28, 3, mode);
#endif /* RETAIL_VTABLES */
    }
    gSSXAudio->MONITOR_BeginMonitoring();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", SSXAUDIO_DeInit);
#ifdef SKIP_ASM


/**
 * Shuts the game audio down: deletes the music system's stream system, then clears gSSXAudio.
 *
 * The stream system (MusicSys.mpVStreamSys) is deleted through its virtual destructor with flags 3. Nothing is
 * deleted when gSSXAudio is already null.
 */
extern "C" void SSXAUDIO_DeInit()
{
    delete gSSXAudio;
    gSSXAudio = 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_cSSXAudio);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cSoundSys_cSoundSys_4C68(void* self, int heap) __asm__("cSoundSys_cSoundSys");
extern "C" void* cBankManager_cBankManager(void* self, int embedded, int count, int heap);
extern "C" void* cStreamSys_cStreamSys(void* self, int inchrg, int banks, int count, int heap);
extern "C" char* cController_cController(char* self, int embedded, int a2, int a3, int heap);
extern "C" void* operator_new__FUi(unsigned int size, const char* tag, int flags, int d);
// PORT: cSSXAudio_SetCurrVolume's real parameter order is (self, int, float).
void cSSXAudio_SetCurrVolume_4C68(void*, int, float) __asm__("cSSXAudio_SetCurrVolume");
extern "C" void cSSXAudio_SetPreset(cSSXAudio* self, int mode);
extern "C" void cSSXAudio_ReadPlayListNames(cSSXAudio* self);
extern "C" void cSSXAudio_SelectPlayList(cSSXAudio* self, const char* name);
void cSSXAudio_LoadMixes_4C68(void* self) __asm__("cSSXAudio_LoadMixes");
extern "C" void cSSXAudio_InitAttachedSounds(void* self);
extern "C" void SNDSYS_adduserdataclient(void (*cb)(void*));
extern "C" void cSSXAudio_HandleUserChunk(void* msg);
extern "C" void cSSXAudio_ResetLift(void* self);
extern "C" void cSSXAudio_ResetEventResult(void* self, int flag);
extern "C" void cSSXAudio_OpenSpeechLanguage(char* self, int restart);
extern "C" void SPCH_Init(void* self);
extern "C" void* cSSXAudio_GetCurrAppliedVolumePtr(cSSXAudio* self, int a1, int a2);
extern "C" void cSpeechSys_CreateInstance(void* self, int a, int b, char* name, int c, int d, int e);
extern "C" void cSSXAudio_LoadLoadingScreenBank(void* self);
extern char str_CircFIFOBuff[];
extern char str_CHAR[];
extern void* cSSXAudio_cMusicSys_vtbl[];
extern void* cSSXAudio_vtbl[];
extern void* cSSXAudio_cSpeechSys_vtbl[];

struct sSaVEntry4C68 {
    short delta;
    short index;
    void* fn;
};
struct sSaVtbl4_4C68 {
    sSaVEntry4C68 e[4];
} __attribute__((aligned(8)));
struct sSaVtbl8_4C68 {
    sSaVEntry4C68 e[8];
} __attribute__((aligned(8)));
struct sSaVtbl7_4C68 {
    sSaVEntry4C68 e[7];
} __attribute__((aligned(8)));
extern const sSaVtbl4_4C68 cSSXAudio_cSoundSys_vtbl_4C68 __asm__("cSSXAudio_cSoundSys_vtbl");
extern const sSaVtbl8_4C68 cSSXAudio_cBankMonitor_vtbl_4C68 __asm__("cSSXAudio_cBankMonitor_vtbl");
extern const sSaVtbl7_4C68 cSSXAudio_cBankManager_vtbl_4C68 __asm__("cSSXAudio_cBankManager_vtbl");

// Member arrays whose element class has an empty constructor (only the vec_new loop counter remains;
// element counts 30 and 3 come from the binary, element sizes and offsets are unknown and only placeholders).
struct sEmpty34_4C68 {
    void* operator new[](unsigned int, void* p) { return p; }
    char pad[0x34];
    sEmpty34_4C68() {}
};
struct sEmpty4_4C68 {
    void* operator new[](unsigned int, void* p) { return p; }
    char pad[4];
    sEmpty4_4C68() {}
};

// Member arrays of cSSXAudio touched by the constructor; m5560 and m60A4 are subobjects whose real extents are unknown.
struct sAudioArrs4C68 {
    char pad0[0x5560];
    char m5560[0x579C - 0x5560];
    int m579C[23];
    char pad57F8[0x6030 - 0x57F8];
    int m6030[3];
    char pad603C[0x60A4 - 0x603C];
    char m60A4[0x6394 - 0x60A4];
    float m6394[11];
    char pad63C0[0x63E4 - 0x63C0];
    float m63E4[11];
    char pad6410[0x6C70 - 0x6410];
    int m6C70[2];
    int m6C78[2];
};
#define A_4C68 ((sAudioArrs4C68*)self)
#define S_4C68 ((char*)self)
#define BM_4C68 (**(char***)(S_4C68 + 0x118))

#if RETAIL_VTABLES
/**
 * Constructs the audio system: its sound, bank and stream bases, its mixer defaults and its speech system.
 *
 * When @p inchrg is set it also builds the virtual bases (cSoundSys at +0x6C90, cBankManager at +0x6C98,
 * cStreamSys at +0x7768). It then patches the base vtables (the g++ 2.95 this-adjust fix-ups when not in
 * charge) and sets the defaults. It allocates an 800-byte "CircFIFOBuff" and 30 attached-sound slots, sets
 * the master volume to 10/11, and loads the mixes. It also inits the attached sounds, resets the lift sounds
 * and runs SPCH_Init() on the speech system.
 *
 * @param inchrg  nonzero when this object is complete and must construct its virtual bases
 * @param maxBanks      the number of banks, passed to the bank manager and stream system (On Tour MaxBanks)
 * @param maxStreams      the number of streams, passed to the stream system (On Tour MaxStreams)
 * @param heap    the audio mode (On Tour audioMode), stored at +0x62B0
 * @return self
 */
// PORT: g++ 2.95 constructor of a class with virtual bases (stack vtable this-adjust fix-ups written out by hand).
extern "C" char* cSSXAudio_cSSXAudio(cSSXAudio* self, int inchrg, int maxBanks, int maxStreams, int heap)
{
    if (inchrg) {
        *(char**)(S_4C68 + 0x5560) = S_4C68 + 0x7768;
        *(cBankManager**)(S_4C68 + 0x7768) = (cBankManager*)(S_4C68 + 0x6C98);
        *(char**)S_4C68 = S_4C68 + 0x6C98;
        *(char**)(S_4C68 + 0x6E70) = S_4C68 + 0x6C90;
        *(char**)(S_4C68 + 0x118) = S_4C68 + 0x7768;
        cSoundSys_cSoundSys_4C68(S_4C68 + 0x6C90, heap);
        cBankManager_cBankManager(*(cBankManager**)(S_4C68 + 0x7768), 0, maxBanks, heap);
        cStreamSys_cStreamSys(*(void**)(S_4C68 + 0x5560), 0, maxBanks, maxStreams, heap);
    }
    cController_cController(S_4C68, 0, maxBanks, maxStreams, heap);
    *(const sSaVtbl4_4C68**)(*(char**)(BM_4C68 + 0x1D8) + 4) = &cSSXAudio_cSoundSys_vtbl_4C68;
    *(const sSaVtbl8_4C68**)(BM_4C68 + 0xAB0) = &cSSXAudio_cBankMonitor_vtbl_4C68;
    *(const sSaVtbl7_4C68**)(BM_4C68 + 0x1D4) = &cSSXAudio_cBankManager_vtbl_4C68;
    if (inchrg == 0) {
        sSaVtbl4_4C68 vtbl1 = cSSXAudio_cSoundSys_vtbl_4C68;
        *(sSaVtbl4_4C68**)(*(char**)(BM_4C68 + 0x1D8) + 4) = &vtbl1;
        char* base1 = *(char**)(BM_4C68 + 0x1D8) - 0x6C90;
        int delta1 = S_4C68 - base1;
        vtbl1.e[1].delta = cSSXAudio_cSoundSys_vtbl_4C68.e[1].delta + delta1;
        vtbl1.e[2].delta = cSSXAudio_cSoundSys_vtbl_4C68.e[2].delta + delta1;
        sSaVtbl8_4C68 vtbl2 = cSSXAudio_cBankMonitor_vtbl_4C68;
        *(sSaVtbl8_4C68**)(BM_4C68 + 0xAB0) = &vtbl2;
        char* base2 = BM_4C68 - 0x6C98;
        int delta2 = S_4C68 - base2;
        vtbl2.e[1].delta = cSSXAudio_cBankMonitor_vtbl_4C68.e[1].delta + delta2;
        vtbl2.e[2].delta = cSSXAudio_cBankMonitor_vtbl_4C68.e[2].delta + delta2;
        vtbl2.e[3].delta = cSSXAudio_cBankMonitor_vtbl_4C68.e[3].delta + delta2;
        vtbl2.e[5].delta = cSSXAudio_cBankMonitor_vtbl_4C68.e[5].delta + delta2;
        vtbl2.e[6].delta = cSSXAudio_cBankMonitor_vtbl_4C68.e[6].delta + delta2;
        sSaVtbl7_4C68 vtbl3 = cSSXAudio_cBankManager_vtbl_4C68;
        *(sSaVtbl7_4C68**)(BM_4C68 + 0x1D4) = &vtbl3;
        vtbl3.e[1].delta = cSSXAudio_cBankManager_vtbl_4C68.e[1].delta + delta2;
    }
    VPTR_AT(self, SSXAUDIO_MUSICSYS_VPTR) = cSSXAudio_cMusicSys_vtbl;
    VPTR_AT(self, SSXAUDIO_SPEECHSYS_VPTR) = cSSXAudio_cSpeechSys_vtbl;
    VPTR_AT(self, BANKSYS_VPTR) = cSSXAudio_vtbl;
    self->mLanguageBigFile = 0;
    self->mSpeechLanguage = -1;
    self->mFrontEndDJVolume = 1.0f;
    self->mGruntPatchCycle = 0;
    self->mPendingLine8422 = 0;
    self->mPendingPlaceLine = 0;
    self->mPendingBetweenEventsLine = 0;
    self->mPendingBetweenEventsLine2 = 0;
    self->mPendingBonusBetweenEventsLine = 0;
    self->mPendingLocationPartLine = 0;
    self->unk_5764 = -1;
    self->mPendingChoiceLine = 0;
    self->mPendingPeakLine8378 = 0;
    self->mPendingLocationLine = 0;
    self->mSongAnnouncePending = 0;
    self->mPendingLine8492 = 0;
    self->mLine8492Played = 1;
    self->mPendingPeakLine8491 = 0;
    self->mRiderRemarkPending = 0;
    self->mFirstTimeOnPeak = 0;
    self->mPeakIntroDone = 1;
    self->mChoiceLineFirstTime = 1;
    self->mQueuedBetweenEventsPick = -1;
    self->mScriptedDJLine = 0;
    self->mLastUberLevel = -1;
    self->mUberViewIndex = 0;
    self->mStopSpeechOnResume = 0;
    self->mPlayHistory.ArraySize = 200;
    self->mPlayHistory.Head = 0;
    self->mPlayHistory.Tail = 0;
    self->mPlayHistory.Array = (int*)operator_new__FUi(800, str_CircFIFOBuff, 0, 0);
    new (S_4C68 + 0x5990) sEmpty34_4C68[30];
    self->mLastPatchRID = 0xFFFFFFFF;
    self->mToneHandle = -1;
    self->mInBigChallenge = 0;
    self->mBigChallengeStarting = 0;
    self->mUberSpinHandle = -1;
    new (S_4C68 + 0x5FF4) sEmpty4_4C68[3];
    self->mAvalancheHitIndex = -1;
    self->mAvalancheInstanceCount = 0;
    self->mRadioModeID = 0;
    self->mFrontEndRadioModeID = 0;
    *(int64_t*)&self->mRadioPlayList = 0;
    self->mInTransport = 0;
    self->mRaceMusicOn = 1;
    self->mTransportTrack = 23;
    self->mReplayMusicStarted = 0;
    self->mReplaySongPlaying = 0;
    self->mLastPlaylistSong = -1;
    self->mLoadingLoopHandle = -1;
    self->mArcadeSFX = 0;
    self->mDJSpeech = 0;
    self->mDucking = 0;
    self->mDuckCurValue = 1.0f;
    self->mDuckStream = 3;
    self->mDuckScale = 1.0f;
    self->mStreamIsDucked = 0;
    self->mLastMix = -1;
    self->mAudioUpdateState = 0;
    self->mRMSDataFrameRate = 60;
    self->mValidRMSData = 0;
    self->mRMSStepFrame = 1;
    self->mPlayIntroMovieWithDJ = 1;
    self->mAudioMode = heap;
    self->mJumpCountdown = 0;
    for (int i = 0; i < 11; i++) {
        A_4C68->m6394[i] = 1.0f;
        A_4C68->m63E4[i] = 1.0f;
    }
    cSSXAudio_SetCurrVolume_4C68(self, 0, 0.9090909361839294f);
    self->mPreset = 0;
    self->SetPreset(0);
    self->ReadPlayListNames();
    self->SelectPlayList(A_4C68->m60A4);
    cSSXAudio_LoadMixes_4C68(self);
    cSSXAudio_InitAttachedSounds(self);
    SNDSYS_adduserdataclient(cSSXAudio_HandleUserChunk);
    self->mSFXPaused = 0;
    self->mAudioPaused = 0;
    for (int i = 0; i < 2; i++) {
        A_4C68->m6C70[i] = 0;
        A_4C68->m6C78[i] = -1;
    }
    self->mBoostBarPreviousValue[0] = 0;
    self->mBoostBarPreviousValue[1] = 0;
    self->mUberSecPreviousValue[0] = 0;
    self->mUberSecPreviousValue[1] = 0;
    for (int i = 0; i < 3; i++)
        A_4C68->m6030[i] = -1;
    cSSXAudio_ResetLift(self);
    for (int i = 0; i < 23; i++)
        A_4C68->m579C[i] = 0;
    cSSXAudio_ResetEventResult(self, 1);
    cSSXAudio_OpenSpeechLanguage(S_4C68, 0);
    SPCH_Init(A_4C68->m5560);
    cSpeechSys_CreateInstance(A_4C68->m5560, 0, 0, str_CHAR, (int)self->GetCurrAppliedVolumePtr(4, 0), 1, -1);
    cSSXAudio_LoadLoadingScreenBank(self);
    return S_4C68;
}
#else
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

/**
 * Constructs the audio system: its sound, bank and stream bases, its mixer defaults and its speech system.
 *
 * In a complete cSSXAudio it first constructs the shared virtual bases (cSoundSys, cBankManager, cStreamSys), then
 * the cController part, and sets the defaults. It allocates the 200-entry play history ("CircFIFOBuff"; the
 * attached-sound and avalanche-hit arrays have empty constructors), sets the master volume to 10/11 and loads the
 * mixes. It also inits the attached sounds, resets the lift sounds and runs SPCH_Init() on the speech system.
 *
 * @param maxBanks  the number of banks, passed to the bank manager and stream system (On Tour MaxBanks)
 * @param maxStreams  the number of streams, passed to the stream system (On Tour MaxStreams)
 * @param audioMode  the audio mode (On Tour audioMode), stored in mAudioMode
 */
cSSXAudio::cSSXAudio(int maxBanks, int maxStreams, int audioMode)
    : cSoundSys(audioMode), cBankManager(maxBanks, audioMode), cStreamSys(maxBanks, maxStreams, audioMode),
      cController(maxBanks, maxStreams, audioMode)
{
    mLanguageBigFile = 0;
    mSpeechLanguage = -1;
    mFrontEndDJVolume = 1.0f;
    mGruntPatchCycle = 0;
    mPendingLine8422 = 0;
    mPendingPlaceLine = 0;
    mPendingBetweenEventsLine = 0;
    mPendingBetweenEventsLine2 = 0;
    mPendingBonusBetweenEventsLine = 0;
    mPendingLocationPartLine = 0;
    unk_5764 = -1;
    mPendingChoiceLine = 0;
    mPendingPeakLine8378 = 0;
    mPendingLocationLine = 0;
    mSongAnnouncePending = 0;
    mPendingLine8492 = 0;
    mLine8492Played = 1;
    mPendingPeakLine8491 = 0;
    mRiderRemarkPending = 0;
    mFirstTimeOnPeak = 0;
    mPeakIntroDone = 1;
    mChoiceLineFirstTime = 1;
    mQueuedBetweenEventsPick = -1;
    mScriptedDJLine = 0;
    mLastUberLevel = -1;
    mUberViewIndex = 0;
    mStopSpeechOnResume = 0;
    mPlayHistory.ArraySize = 200;
    mPlayHistory.Head = 0;
    mPlayHistory.Tail = 0;
    mPlayHistory.Array = new (str_CircFIFOBuff, 0, 0) int[200];
    mLastPatchRID = 0xFFFFFFFF;
    mToneHandle = -1;
    mInBigChallenge = 0;
    mBigChallengeStarting = 0;
    mUberSpinHandle = -1;
    mAvalancheHitIndex = -1;
    mAvalancheInstanceCount = 0;
    mRadioModeID = 0;
    mFrontEndRadioModeID = 0;
    mRadioPlayList = 0;
    mInTransport = 0;
    mRaceMusicOn = 1;
    mTransportTrack = 23;
    mReplayMusicStarted = 0;
    mReplaySongPlaying = 0;
    mLastPlaylistSong = -1;
    mLoadingLoopHandle = -1;
    mArcadeSFX = 0;
    mDJSpeech = 0;
    mDucking = 0;
    mDuckCurValue = 1.0f;
    mDuckStream = 3;
    mDuckScale = 1.0f;
    mStreamIsDucked = 0;
    mLastMix = -1;
    mAudioUpdateState = 0;
    mRMSDataFrameRate = 60;
    mValidRMSData = 0;
    mRMSStepFrame = 1;
    mPlayIntroMovieWithDJ = 1;
    mAudioMode = audioMode;
    mJumpCountdown = 0;
    for (int i = 0; i < 11; i++) {
        mDuckLevel[i] = 1.0f;
        mMixLevel[i] = 1.0f;
    }
    SetCurrVolume(10.0f / 11.0f, 0);
    mPreset = 0;
    SetPreset(0);
    ReadPlayListNames();
    SelectPlayList(mPlayListName[0]);
    LoadMixes();
    InitAttachedSounds();
    SNDSYS_adduserdataclient(cSSXAudio_HandleUserChunk);
    mSFXPaused = 0;
    mAudioPaused = 0;
    for (int i = 0; i < 2; i++) {
        mTrackBankLoaded[i] = 0;
        mTrackBankLoadedSection[i] = -1;
    }
    mBoostBarPreviousValue[0] = 0;
    mBoostBarPreviousValue[1] = 0;
    mUberSecPreviousValue[0] = 0;
    mUberSecPreviousValue[1] = 0;
    for (int i = 0; i < 3; i++)
        mAvalancheHitHandles[i] = -1;
    ResetLift();
    for (int i = 0; i < 23; i++)
        mFirstTimeOnTrack[i] = 0;
    ResetEventResult(1);
    OpenSpeechLanguage(0);
    cSpeechSys* speechSys = this;
    SPCH_Init(speechSys);
    cSpeechSys_CreateInstance(speechSys, 0, 0, str_CHAR, (int)GetCurrAppliedVolumePtr(4, 0), 1, -1);
    LoadLoadingScreenBank();
}
#endif /* RETAIL_VTABLES */
#undef S_4C68
#undef BM_4C68
#undef A_4C68
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", _$_9cSSXAudio);
#ifdef SKIP_ASM
void cMemMan_free(void*);
void operator_delete(int*);
extern "C" void cSSXAudio_HandleUserChunk(void* msg);
extern "C" void cSSXAudio_UnloadLoadingScreenBank(void* self);
extern "C" void SNDSYS_removeuserdataclient(void (*cb)(void*));
extern "C" void cSpeechSys_Shutdown(void* p);
extern "C" void FILESYS_delbigsync(void* h, int a);
extern "C" void cController__cController(void* self, int flags) __asm__("_$_11cController");
extern "C" void cStreamSys__cStreamSys(void* self, int flags) __asm__("_$_10cStreamSys");
extern "C" void cBankManager__cBankManager(void* self, int flags) __asm__("_$_12cBankManager");
extern "C" void cSoundSys__cSoundSys(void* self, int flags) __asm__("_$_9cSoundSys");
extern void* cSSXAudio_cMusicSys_vtbl[];
extern void* cSSXAudio_vtbl[];
extern void* cSSXAudio_cSpeechSys_vtbl[];

struct sSaVEntry285210 {
    short delta;
    short index;
    void* fn;
};
struct sSaVtbl4_285210 {
    sSaVEntry285210 e[4];
} __attribute__((aligned(8)));
struct sSaVtbl8_285210 {
    sSaVEntry285210 e[8];
} __attribute__((aligned(8)));
struct sSaVtbl7_285210 {
    sSaVEntry285210 e[7];
} __attribute__((aligned(8)));
extern const sSaVtbl4_285210 cSSXAudio_cSoundSys_vtbl_285210 __asm__("cSSXAudio_cSoundSys_vtbl");
extern const sSaVtbl8_285210 cSSXAudio_cBankMonitor_vtbl_285210 __asm__("cSSXAudio_cBankMonitor_vtbl");
extern const sSaVtbl7_285210 cSSXAudio_cBankManager_vtbl_285210 __asm__("cSSXAudio_cBankManager_vtbl");

#define S_285210 ((char*)self)
#define BM_285210 (**(char***)(S_285210 + 0x118))

#if RETAIL_VTABLES
/**
 * Destroys the audio system: shuts down its parts, frees the "CircFIFOBuff" and runs the base destructors.
 *
 * It restores the base vtables first, then calls cSSXAudio_UnloadLoadingScreenBank, unregisters the cSSXAudio_HandleUserChunk callback and
 * calls cSpeechSys_Shutdown on the speech system. It also releases +0x5728 (FILESYS_delbigsync) and runs the base part's
 * destructor (_$_11cController). With bit 1 of @p flags it also destroys the virtual bases (stream system, bank
 * manager, cSoundSys).
 *
 * @param flags  g++ destructor flags: bit 1 destroys the virtual bases, bit 0 frees the object
 */
// PORT: hand-written g++ 2.95 virtual-base destruction: retail computes the cSpeechSys sub-object address before the
// vtable stores, which g++'s own ~cSSXAudio() does not.
extern "C" void cSSXAudio_destroy(cSSXAudio* self, int flags) __asm__("_$_9cSSXAudio");
extern "C" void cSSXAudio_destroy(cSSXAudio* self, int flags)
{
    char* speechSys = S_285210 + 0x5560;
    VPTR_AT(self, SSXAUDIO_MUSICSYS_VPTR) = cSSXAudio_cMusicSys_vtbl;
    VPTR_AT(self, SSXAUDIO_SPEECHSYS_VPTR) = cSSXAudio_cSpeechSys_vtbl;
    VPTR_AT(self, BANKSYS_VPTR) = cSSXAudio_vtbl;
    *(const sSaVtbl4_285210**)(*(char**)(BM_285210 + 0x1D8) + 4) = &cSSXAudio_cSoundSys_vtbl_285210;
    *(const sSaVtbl8_285210**)(BM_285210 + 0xAB0) = &cSSXAudio_cBankMonitor_vtbl_285210;
    *(const sSaVtbl7_285210**)(BM_285210 + 0x1D4) = &cSSXAudio_cBankManager_vtbl_285210;
    if (flags == 0) {
        // PORT: g++ 2.95 virtual-base this-adjust fix-up (copied vtables on the stack), written out by hand.
        sSaVtbl4_285210 vtbl1 = cSSXAudio_cSoundSys_vtbl_285210;
        *(sSaVtbl4_285210**)(*(char**)(BM_285210 + 0x1D8) + 4) = &vtbl1;
        char* base1 = *(char**)(BM_285210 + 0x1D8) - 0x6C90;
        int delta1 = S_285210 - base1;
        vtbl1.e[1].delta = cSSXAudio_cSoundSys_vtbl_285210.e[1].delta + delta1;
        vtbl1.e[2].delta = cSSXAudio_cSoundSys_vtbl_285210.e[2].delta + delta1;
        sSaVtbl8_285210 vtbl2 = cSSXAudio_cBankMonitor_vtbl_285210;
        *(sSaVtbl8_285210**)(BM_285210 + 0xAB0) = &vtbl2;
        char* base2 = BM_285210 - 0x6C98;
        int delta2 = S_285210 - base2;
        vtbl2.e[1].delta = cSSXAudio_cBankMonitor_vtbl_285210.e[1].delta + delta2;
        vtbl2.e[2].delta = cSSXAudio_cBankMonitor_vtbl_285210.e[2].delta + delta2;
        vtbl2.e[3].delta = cSSXAudio_cBankMonitor_vtbl_285210.e[3].delta + delta2;
        vtbl2.e[5].delta = cSSXAudio_cBankMonitor_vtbl_285210.e[5].delta + delta2;
        vtbl2.e[6].delta = cSSXAudio_cBankMonitor_vtbl_285210.e[6].delta + delta2;
        sSaVtbl7_285210 vtbl3 = cSSXAudio_cBankManager_vtbl_285210;
        *(sSaVtbl7_285210**)(BM_285210 + 0x1D4) = &vtbl3;
        vtbl3.e[1].delta = cSSXAudio_cBankManager_vtbl_285210.e[1].delta + delta2;
    }
    cSSXAudio_UnloadLoadingScreenBank(self);
    SNDSYS_removeuserdataclient(cSSXAudio_HandleUserChunk);
    cSpeechSys_Shutdown(speechSys);
    if (self->mLanguageBigFile)
        FILESYS_delbigsync(self->mLanguageBigFile, 100);
    if (self->mPlayHistory.Array)
        cMemMan_free(self->mPlayHistory.Array);
    cController__cController(self, 0);
    if (flags & 2) {
        cStreamSys__cStreamSys(*(void**)(S_285210 + 0x118), 0);
        cBankManager__cBankManager(BM_285210, 0);
        cSoundSys__cSoundSys(*(void**)(BM_285210 + 0x1D8), 0);
    }
    if (flags & 1)
        operator_delete((int*)self);
}
#else
/**
 * Destroys the audio system: unloads the loading-screen bank, unregisters the cSSXAudio_HandleUserChunk callback,
 * shuts the speech system down, closes the language big file and frees the play history ("CircFIFOBuff").
 *
 * C++ then destroys the cController part and, in a complete object, the shared virtual bases (cStreamSys,
 * cBankManager, cSoundSys).
 */
cSSXAudio::~cSSXAudio()
{
    UnloadLoadingScreenBank();
    SNDSYS_removeuserdataclient(cSSXAudio_HandleUserChunk);
    cSpeechSys::Shutdown();
    if (mLanguageBigFile)
        FILESYS_delbigsync(mLanguageBigFile, 100);
    if (mPlayHistory.Array)
        cMemMan_free(mPlayHistory.Array);
}
#endif /* RETAIL_VTABLES */
#undef S_285210
#undef BM_285210
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_SetMode);
#ifdef SKIP_ASM
// PORT: the target leaves value in $a1 for this call; bind a 2-arg form.
extern "C" int cSoundSys_SetMode_2(void* bank, int a1) __asm__("cSoundSys_SetMode");

/**
 * Switches the sound system's output mode and remembers the mode when the switch succeeds.
 *
 * The mode is stored at +0x62B0 (On Tour mAudioMode) only when the sound system returns keSOUNDMANAGER_SETMODE_SUCCESS.
 *
 * @param value  the new mode (On Tour an eSOUNDDEF_MODE)
 * @return the sound system's result (eSOUNDMANAGER_SETMODE); keSOUNDMANAGER_SETMODE_SUCCESS means the mode was taken
 */
int cSSXAudio::SetMode(int value)
{
    int retVal = cSoundSys_SetMode_2(static_cast<cSoundSys*>(this), value);
    if (retVal == keSOUNDMANAGER_SETMODE_SUCCESS) {
        mAudioMode = value;
    }
    return retVal;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_PlayPositional);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cBankMonitor_BANKMONITOR_Create(void* sub, int id, int vol, int a3);
extern "C" int cSSXAudio_GetClosestCamera(cSSXAudio* self, int id);
extern "C" int cSSXAudio_ReplayMode(cSSXAudio* self);
extern "C" void cSndPlayOpts_OPTS_Radius(void* self, float a, float b);
extern "C" int cStreamSys_STREAM_Queue(void* self, int i, int a, const char* b, int c);
int cStreamSys_STREAM_GetInstance(void* self, int a1) __asm__("cStreamSys_STREAM_GetInstance__FPvi");
extern "C" void cBankMonitorInstance_SetStream(void* self, int a, const char* name, int b);
extern "C" void* memset(void* dst, int c, int n);

// cSndPlayOpts::OPTS_Open's push, inlined (On Tour cBankSys::SFX_Begin): a new play-option level with the defaults.
static inline void pushPlayOptsLevel(cBankManager* bankMgr)
{
    cBankMonitor& playOpts = *bankMgr;
    bankMgr->mInst++;
    playOpts.mCurrent[bankMgr->mInst] = bankMgr->mDefault;
    bankMgr->mPosition[bankMgr->mInst] = 0;
    playOpts.mPosStatic[bankMgr->mInst] = 0;
    playOpts.mBaseVol[bankMgr->mInst] = playOpts.mCurrent[bankMgr->mInst].vol;
    playOpts.mVolControl[bankMgr->mInst] = 0;
    memset((char*)&playOpts + bankMgr->mInst * 8 + 0x40, 0, 8); // mCallback[mInst] (retail's add order)
    playOpts.mPtr[bankMgr->mInst] = 0;
    playOpts.mViewport[bankMgr->mInst] = 0;
    playOpts.mVanish[bankMgr->mInst] = 0.0f;
    playOpts.mRadius[bankMgr->mInst] = 0.0f;
    playOpts.mDelay[bankMgr->mInst].mCount = 0;
    playOpts.mDelay[bankMgr->mInst].mTime = 100;
    playOpts.mDelay[bankMgr->mInst].mFeedback = 90;
    playOpts.mDelay[bankMgr->mInst].mLevel = 50;
    playOpts.mExternalVol[bankMgr->mInst] = 0;
    playOpts.mTwoPlayerPan[bankMgr->mInst] = 0;
    playOpts.mTwoPlayerSide[bankMgr->mInst] = 0;
    playOpts.mMapToMaxVol[bankMgr->mInst] = 0x7F;
    playOpts.mCloseOnEnd[bankMgr->mInst] = 1;
}

/**
 * Plays a speech file from a stream at a position (or 2D) and registers the voice with the bank monitor.
 *
 * Starts stream @p streamIndex on the file @p fileName at @p fileOffset (cStreamSys_STREAM_Queue with the hold time @p holdTime); a negative handle is
 * returned as is. Then pushes a play-option level with the defaults, sets the 3D radius (cSndPlayOpts_OPTS_Radius): @p radius when
 * above 0, else 29.997713 for a human speaker and 100 otherwise, stores @p userInfo as the voice's user pointer and, with a
 * position @p position, follows it on the closest view (cSSXAudio_GetClosestCamera). In the multiplayer game path a human speaker's voice
 * is panned to its side @p viewport (two-player pan). The handle goes to cBankMonitor_BANKMONITOR_Create(.., 0x7F, type 3)
 * and cBankMonitorInstance_SetStream records the stream's slot, file and offset on the instance; the level is popped. It fills slot 1 of
 * cSSXAudio's cSpeechSys vtable (cSSXAudio_cSpeechSys_vtbl; pure virtual in cSpeechSys), which cSpeechInstance_PlayEvent calls to start a speech
 * line.
 *
 * @param streamIndex  the stream index
 * @param fileName  the file name (the speech .big path)
 * @param fileOffset  the offset of the line in the file
 * @param position  the speaker's position (t4Vector*), or 0 for none
 * @param holdTime  the stream hold time
 * @param userInfo  the user pointer stored on the voice (the request's identity)
 * @param radius  the 3D radius, or 0 for the default
 * @param isHuman  nonzero when the speaker is a human rider
 * @param viewport  the speaker's view (two-player side)
 * @return the stream voice handle, or a negative value on failure
 */
int cSSXAudio::PlayPositional(int streamIndex, const char* fileName, int fileOffset, int position, int holdTime,
                              int userInfo, float radius, int isHuman, int viewport)
{
    cSSXAudio* self = this;
    int voiceHandle = cStreamSys_STREAM_Queue(static_cast<cStreamSys*>(this), streamIndex, holdTime, fileName,
                                              fileOffset);
    if (voiceHandle < 0) {
        return voiceHandle;
    }
    pushPlayOptsLevel(static_cast<cBankManager*>(this));
    if (radius <= 0.0f) {
        if (isHuman != 0) {
            cSndPlayOpts_OPTS_Radius(static_cast<cBankMonitor*>(this), 29.997713088989258f,
                                     -1.0f);
        } else {
            cSndPlayOpts_OPTS_Radius(static_cast<cBankMonitor*>(this), 100.0f, -1.0f);
        }
    } else {
        cSndPlayOpts_OPTS_Radius(static_cast<cBankMonitor*>(this), radius, -1.0f);
    }
    mPtr[mInst] = (void*)userInfo;
    if (position != 0) {
        mPosition[mInst] = (const t4Vector*)position;
        cStreamSys& streamSys = *self;
        int closestView = cSSXAudio_GetClosestCamera(self, position);
        streamSys.mViewport[streamSys.mInst] = closestView;
    }
    if (cBE_getInterface_Fv(cBE_getBE(), 0) != 0 && cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER
        && isHuman != 0 && self->ReplayMode() == 0) {
        mTwoPlayerPan[mInst] = 1;
        mTwoPlayerSide[mInst] = viewport;
    }
    void* bm = cBankMonitor_BANKMONITOR_Create(static_cast<cBankMonitor*>(this), voiceHandle,
                                              0x7F, 3);
    if (bm != 0) {
        cBankMonitorInstance_SetStream(bm, cStreamSys_STREAM_GetInstance(static_cast<cStreamSys*>(this), streamIndex),
                                       fileName, fileOffset);
    }
    mInst--;
    return voiceHandle;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_Calc3DPos);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" cSSXApp* cAudioInterface_getApp();
extern "C" cGame* cAudioInterface_getGame();
extern "C" float func_0031C228(float);

// A t4Vector with EA's constructors (ours has none).
struct t4VectorInit : t4Vector {
    t4VectorInit() {}
    t4VectorInit(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

// PORT: PS2-only VU0 inline asm (matrix * vector).
static inline t4VectorInit vu0MtxApply_5930(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorInit out;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf8, %1\n"
        "lqc2      $vf4, 0x0(%2)\n"
        "lqc2      $vf5, 0x10(%2)\n"
        "lqc2      $vf6, 0x20(%2)\n"
        "lqc2      $vf7, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        ".set pop\n"
        : "=m"(out)
        : "m"(v), "r"(m)
        : "memory");
    return out;
#else
    t4VectorInit out;
    out.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    out.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    out.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    out.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    return out;
#endif /* EE_INLINE_ASM */
}

static inline float Atan2_5930(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707963705062866f;
        return -1.5707963705062866f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f)
            r += 3.1415927410125732f;
        else
            r -= 3.1415927410125732f;
    }
    return r;
}

/**
 * Computes a positional voice's place relative to its view's camera: pan and elevation angles and squared distance.
 *
 * Returns 1.0 outside the game (no cGame). The voice's mPosition is transformed by the CamMat of its viewport's
 * camera (cGameViewMan::PlayerCamera[mViewport]) with VU0, offset by (0, 25, -100) and scaled to metres (0.01). With
 * mAudioMode 0 the angles (azimuth, elevation) of @p outAngles are 0; otherwise the azimuth is atan2(x, z) in 1/65536
 * turns (0x4000 or 0xC000 for a two-player-panned voice, by mTwoPlayerSide) and the elevation is atan2(y, horizontal
 * distance). It fills
 * slot 6 of cSSXAudio's cBankMonitor vtable (D_00483640), pure virtual in cBankMonitor's cBankMonitor_vtbl.
 *
 * @param source  the voice's monitor instance (cBankMonitorInstance)
 * @param outAngles  the sound driver's play options (SNDPLAYOPTS) to fill
 * @return the squared distance in square metres
 */
float cSSXAudio::Calc3DPos(cBankMonitorInstance* source, SNDPLAYOPTS* outAngles)
{
    if (cAudioInterface_getApp()->Game == 0)
        return 1.0f;
    cGame* game = cAudioInterface_getGame();
    cCamera* camera = game->ViewMan->PlayerCamera[source->mViewport];
    float* src = (float*)source->mPosition;
    t3Vector relPos;
    t4VectorInit tp = vu0MtxApply_5930(&camera->CamMat, t4VectorInit(src[0], src[1], src[2], 1.0f));
    float cy;
    float cz = -100.0f;
    relPos.x = tp.x * 0.009999999776482582f;
    cy = 25.0f;
    relPos.y = (tp.y + cy) * 0.009999999776482582f;
    relPos.z = (tp.z + cz) * 0.009999999776482582f;
    if (mAudioMode == 0) {
        outAngles->azimuth = 0;
        outAngles->elevation = 0;
    } else {
        if (source->mTwoPlayerPan != 0) {
            if (source->mTwoPlayerSide != 0)
                outAngles->azimuth = 0x4000;
            else
                outAngles->azimuth = 0xC000;
        } else {
            outAngles->azimuth = (int)(Atan2_5930(relPos.x, relPos.z) * 10430.3779296875f);
        }
        float len = SqrtF(relPos.x * relPos.x + relPos.z * relPos.z);
        outAngles->elevation = (int)(Atan2_5930(relPos.y, len) * 10430.3779296875f);
    }
    return relPos.x * relPos.x + relPos.y * relPos.y + relPos.z * relPos.z;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_SetAudioUpdateState);
#ifdef SKIP_ASM
/**
 * Sets which update the audio system runs each frame (+0x6474, On Tour mAudioUpdateState).
 *
 * @param State  the update state (On Tour eUpdateState: 0 default, 1 front end, 2 music, 3 pre-game, 4 pre-race,
 *            5 pre-countdown, 6 in game)
 */
void cSSXAudio::SetAudioUpdateState(int State)
{
    int* updateState = (int*)&mAudioUpdateState;
    if (*updateState != State) {
        *updateState = State;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_Update);
#ifdef SKIP_ASM
extern int cPauseState_Flags;
extern "C" int PlayThunder();
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_PlayThunder(void* p, float f);
extern "C" void cController_Update(void* self, float dt);
extern "C" int cStreamSys_STREAM_Playing(void* p, int idx);
extern "C" void cSSXAudio_UpdateDuck(cSSXAudio* self);
extern "C" void cSSXAudio_UpdateMix(cSSXAudio* self);
extern "C" void cSSXAudio_UpdateAirTimeVolume(void* self);
extern "C" void cSSXAudio_UpdateMusicRamp(void* self);
extern "C" void cSSXAudio_PlayHistoryUpdate(void* self);
extern "C" void cSSXAudio_UpdateLift(void* self);
extern "C" void cSSXAudio_UpdateAttachedSounds(void* self);
extern "C" void cSSXAudio_HandleMusicRequest(void* self);
extern "C" void cSSXAudio_UpdateTrackBanks(void* self);
extern "C" void cSSXAudio_UpdateBoostBar(void* self);
extern "C" void cSSXAudio_UpdateLandedUber(void* self);
extern "C" void cSSXAudio_UpdateTimedEvent(void* self);
extern "C" void cSSXAudio_UpdateTone(void* self);
extern "C" void cSSXAudio_ApplyRMSData(cSSXAudio* self);
extern "C" void cSSXAudio_DuckToStream(cSSXAudio* self, int a1, float f0, float f1);
extern "C" cSSXApp* cAudioInterface_getApp();
extern "C" cGame* cAudioInterface_getGame();
extern "C" void cSSXAudio_ResetLift(void* self);
extern "C" void cSSXAudio_ResumeAudio(cSSXAudio* self);

/**
 * Updates the audio each frame: the sound system, ducking and mixing, then the in-game sound events.
 *
 * Plays thunder when the screen tint asks (PlayThunder, cSSXAudio_PlayThunder), runs cController_Update, and while a
 * stream is ducked (mDuckStream not kNoDuckStream) un-ducks it (cSSXAudio_DuckToStream(this, kNoDuckStream, 0.5, 1.0))
 * once that stream has started and stopped again. Then cSSXAudio_UpdateDuck and cSSXAudio_UpdateMix. In game:
 * cSSXAudio_UpdateAirTimeVolume and, while mAudioUpdateState is INGAME_UPDATE, cSSXAudio_UpdateMusicRamp (not paused), cSSXAudio_PlayHistoryUpdate,
 * the lift update (cSSXAudio_UpdateLift in game state kGFSM_Riding, else cSSXAudio_ResetLift),
 * cSSXAudio_UpdateAttachedSounds, cSSXAudio_HandleMusicRequest, cSSXAudio_UpdateTrackBanks, cSSXAudio_UpdateBoostBar,
 * cSSXAudio_UpdateLandedUber, cSSXAudio_UpdateTimedEvent, cSSXAudio_UpdateTone, and cSSXAudio_ResumeAudio when
 * mAudioPaused is set and cPauseState_Flags bit 1 is clear. Finally cSSXAudio_ApplyRMSData. cGame_render,
 * cRealFE_render and cGame_renderVideo call it.
 *
 * @param dt  the frame time
 */
void cSSXAudio::Update(float dt)
{
    if (::PlayThunder() != 0)
        cSSXAudio_PlayThunder(cAudioInterface_bxAudio(), 0.0f);
    cController_Update(((char*)this), dt);
    int st = mDuckStream;
    if (st != kNoDuckStream) {
        if (mDuckedStreamHasStarted == 0) {
            if (cStreamSys_STREAM_Playing(static_cast<cStreamSys*>(this), st) != 0)
                mDuckedStreamHasStarted = 1;
        } else if (cStreamSys_STREAM_Playing(static_cast<cStreamSys*>(this), st) == 0) {
            DuckToStream(kNoDuckStream, 0.5f, 1.0f);
        }
    }
    UpdateDuck();
    UpdateMix();
    if (cAudioInterface_getApp()->Game != 0) {
        cSSXAudio_UpdateAirTimeVolume(((char*)this));
        if (mAudioUpdateState == INGAME_UPDATE) {
            if (mAudioPaused == 0)
                cSSXAudio_UpdateMusicRamp(((char*)this));
            cSSXAudio_PlayHistoryUpdate(((char*)this));
            if (cAudioInterface_getGame()->mCurrentStateID == kGFSM_Riding)
                cSSXAudio_UpdateLift(((char*)this));
            else
                cSSXAudio_ResetLift(((char*)this));
            cSSXAudio_UpdateAttachedSounds(((char*)this));
            cSSXAudio_HandleMusicRequest(((char*)this));
            cSSXAudio_UpdateTrackBanks(((char*)this));
            cSSXAudio_UpdateBoostBar(((char*)this));
            cSSXAudio_UpdateLandedUber(((char*)this));
            cSSXAudio_UpdateTimedEvent(((char*)this));
            cSSXAudio_UpdateTone(((char*)this));
            if (mAudioPaused != 0 && !(cPauseState_Flags & 2))
                ResumeAudio();
        }
    }
    ApplyRMSData();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetFocusRider);
#ifdef SKIP_ASM
extern "C" int cSSXAudio_ReplayMode(cSSXAudio* self);
extern "C" char* cAudioInterface_getAI();

static inline int isLocalHuman(cRider* rider)
{
    return rider->mIsHuman && rider->mIsLocal;
}

/**
 * Returns the rider the audio should follow for a viewport.
 *
 * In replay mode (cSSXAudio_ReplayMode) it is player 0's rider (cAI Players[0] as a cRider, 0 without a player).
 * Otherwise,
 * from cAI's Riders (cAudioInterface_getAI): kFocusLeadingHuman (-1) picks, among the first NumberOfPlayersAllocated
 * riders, the local human (mIsHuman and mIsLocal) with the lowest +0xEC value (RaceRanking); kFocusFirstHuman (-2) the
 * first local human of all NumberOfRidersAllocated riders; any other value the rider whose mViewIndex equals it. Falls
 * back to Riders[0].
 *
 * @param which  viewport index (On Tour viewport), or kFocusLeadingHuman / kFocusFirstHuman as above
 * @return the rider (cRider*)
 */
cRider* cSSXAudio::GetFocusRider(int which)
{
    if (ReplayMode() != 0) {
        cPlayer* player = ((cAI*)cAudioInterface_getAI())->Players[0];
        return player;
    }
    if (which == kFocusLeadingHuman) {
        int best = 0;
        int bestPrio = 30000;
        for (int i = 0; i < ((cAI*)cAudioInterface_getAI())->NumberOfPlayersAllocated; i++) {
            cRider* curRider = ((cAI*)cAudioInterface_getAI())->Riders[i];
            if (isLocalHuman(curRider) && curRider->RaceRanking < bestPrio) {
                bestPrio = curRider->RaceRanking;
                best = i;
            }
        }
        return ((cAI*)cAudioInterface_getAI())->Riders[best];
    }
    if (which == kFocusFirstHuman) {
        for (int i = 0; i < ((cAI*)cAudioInterface_getAI())->NumberOfRidersAllocated; i++) {
            cRider* curRider = ((cAI*)cAudioInterface_getAI())->Riders[i];
            if (isLocalHuman(curRider))
                return curRider;
        }
    } else {
        for (int i = 0; i < ((cAI*)cAudioInterface_getAI())->NumberOfRidersAllocated; i++) {
            cRider* curRider = ((cAI*)cAudioInterface_getAI())->Riders[i];
            if (curRider->mViewIndex == which)
                return curRider;
        }
    }
    return ((cAI*)cAudioInterface_getAI())->Riders[0];
}

#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_BANKMONITOR_DestroyAll);
#ifdef SKIP_ASM
extern "C" void cCrowdSys_RemoveAllObjects(void*);
extern "C" void cBankMonitor_BANKMONITOR_DestroyAll(void*);

/**
 * Destroys every bank monitor instance: first the crowd voices (cCrowdSys_RemoveAllObjects), then the base cBankMonitor's
 * (cBankMonitor_BANKMONITOR_DestroyAll).
 *
 * It fills slot 2 of cSSXAudio's cBankMonitor vtable (D_00483640), where cBankMonitor has cBankMonitor_BANKMONITOR_DestroyAll.
 */
void cSSXAudio::BANKMONITOR_DestroyAll()
{
    cCrowdSys_RemoveAllObjects(this);
    cBankMonitor::BANKMONITOR_DestroyAll();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_BANKMONITOR_DestroyAll1);
#ifdef SKIP_ASM
/**
 * Destroys the bank monitor instances that use a callback: forwards to the base's
 * cBankMonitor::BANKMONITOR_DestroyAll1.
 *
 * It fills slot 3 of cSSXAudio's cBankMonitor vtable (D_00483640), where cBankMonitor has cBankMonitor_BANKMONITOR_DestroyAll1.
 *
 * @param key  the callback (pointer to member)
 */
void cSSXAudio::BANKMONITOR_DestroyAll1(tSndCallback key)
{
    cBankMonitor::BANKMONITOR_DestroyAll1(key);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_FrontEndLoad);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_InitSoundLevels(cSSXAudio* self, int a1);
extern "C" void cSSXAudio_SetAudioUpdateState(cSSXAudio* self, int a1);
// PORT: FileParser::FileParser/FileParser_AssignString return values (the unit declares them void); bound by asm label.
extern "C" void* FileParser_FileParser_r(void* self, char* name, int size) __asm__("__10FileParserPCci");
extern "C" int FileParser_FindSection(void* self, const char* section);
extern "C" int FileParser_IsEOF(void* self);
extern "C" char* FileParser_GetName(void* self);
extern "C" int FileParser_AssignString_r(void* self, const char* key, char* out) __asm__("FileParser_AssignString");
extern "C" int strcasecmp(const char* a, const char* b);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" void cBankManager_BANK_SyncLoad(void* p, int a1, char* msg, int a3);
extern "C" void cSSXAudio_DuckToStream(cSSXAudio* self, int a1, float f0, float f1);
extern "C" void* cSSXAudio_GetCurrAppliedVolumePtr(cSSXAudio* self, int a1, int a2);
extern "C" void cMusicSys_SetSongTag(void* mon, int id);
extern "C" void cSSXAudio_ResumeAudio(cSSXAudio* self);
extern "C" void _$_10FileParser(void* self, int flags);
extern char* str_H_H;
extern char str_GLOBAL[];
extern char str_FE[];
extern char str_MAIN[];
extern char str_pct_spct_spct_s_b[];
extern char str_data_b[];
extern char str_charsel[];
extern char str_BASEPATH[];

struct sIniParser5FB0 {
    int f0;
    char* start;    // 0x4
    char* cur;      // 0x8
    char pad[0x810 - 0xC];
};

struct sSaVt5FB0 { short delta; short index; void (*fn)(void*, char*, int, void*, int); };

/**
 * Loads the front-end audio: the front-end sound levels, its main bank from banks.inf and the character-select music.
 *
 * Sets sound level 0 (cSSXAudio_InitSoundLevels) and update state FE_UPDATE, reads data/config/banks.inf: BASEPATH of
 * the GLOBAL section, then section FE, whose MAIN bank is loaded synchronously into slot 0
 * (cBankManager_BANK_SyncLoad). Un-ducks (cSSXAudio_DuckToStream(self, kNoDuckStream, 0.5, 1.0)), starts the "charsel"
 * stream through the music system's vtable slot 2 with the Music volume control, sets the song state 301,
 * mFrontEndMusicMode to 10 and mFrontEndRadioModeID to mRadioModeID, and resumes the audio (cSSXAudio_ResumeAudio).
 * cRealFE_load and the sound-mode setters of the options and memory-card screens call it.
 */
void cSSXAudio::FrontEndLoad()
{
    sIniParser5FB0 parser;
    char key[0x80];
    char name[0x80];
    char val[0x60];
    char msg[0x40];
    InitSoundLevels(eGameAudioState_FE);
    SetAudioUpdateState(FE_UPDATE);
    FileParser_FileParser_r(&parser, str_H_H, 0x100);
    parser.cur = parser.start;
    if (FileParser_FindSection(&parser, str_GLOBAL)) {
        while (FileParser_IsEOF(&parser) == 0) {
            FileParser_GetName(&parser);
            FileParser_AssignString_r(&parser, str_BASEPATH, key);
        }
    }
    parser.cur = parser.start;
    if (FileParser_FindSection(&parser, str_FE)) {
        strcpy(name, key);
        while (FileParser_IsEOF(&parser) == 0) {
            char* k = FileParser_GetName(&parser);
            FileParser_AssignString_r(&parser, str_BASEPATH, name);
            if (strcasecmp(k, str_MAIN) == 0) {
                FileParser_AssignString_r(&parser, str_MAIN, val);
                sprintf(msg, str_pct_spct_spct_s_b, str_data_b, name, val);
                cBankManager_BANK_SyncLoad(static_cast<cBankManager*>(this), 0, msg, 0);
            }
        }
    }
    DuckToStream(kNoDuckStream, 0.5f, 1.0f);
    cMusicSys* mon = this;
    sSaVt5FB0* vt = (sSaVt5FB0*)VPTR_AT(this, SSXAUDIO_MUSICSYS_VPTR);
    void* thisp = vthis(mon, vt[2]);
    vt[2].fn(thisp, str_charsel, 0xC, GetCurrAppliedVolumePtr(1, 0), 1);
    cMusicSys_SetSongTag(mon, 301);
    mFrontEndMusicMode = 10;
    mFrontEndRadioModeID = mRadioModeID;
    ResumeAudio();
    _$_10FileParser(&parser, 2);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_FrontEndFadeSong);
#ifdef SKIP_ASM
/**
 * Calls the music system's vtable slot 4 (set track) with 1; the retail image has no call or data reference to it.
 */
void cSSXAudio::FrontEndFadeSong()
{
    SetMusicState(1);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_FrontEndPurge);
#ifdef SKIP_ASM
extern "C" void cMusicSys_StopSong(void*);
extern "C" void cMusicSys_FadeOut(void*, float);
extern "C" void cMonitor_MONITOR_DestroyAll(void*);
extern "C" void cBankManager_BANK_UnLoad(void*, int);

/**
 * Releases the front end's audio before leaving it: stops or fades the streams and purges bank slot 0.
 *
 * When mRadioModeID or mFrontEndRadioModeID is kRADIOMODE_MOUNTAIN it calls cMusicSys_StopSong on the stream system.
 * Otherwise it calls cMusicSys_FadeOut with 1.0 (probably a one-second fade). It then sets the update state to
 * DEFAULT_UPDATE and resets the bank monitor (cMonitor_MONITOR_DestroyAll) and the bank manager (its virtual
 * BANKMONITOR_DestroyAll).
 */
void cSSXAudio::FrontEndPurge()
{
    if (mRadioModeID == kRADIOMODE_MOUNTAIN || mFrontEndRadioModeID == kRADIOMODE_MOUNTAIN) {
        cMusicSys_StopSong((char*)static_cast<cMusicSys*>(this));
    } else {
        cMusicSys_FadeOut((char*)static_cast<cMusicSys*>(this), 1.0f);
    }
    SetAudioUpdateState(DEFAULT_UPDATE);
    cMonitor_MONITOR_DestroyAll(static_cast<cBankMonitor*>(this));
    cBankManager* bankManager = this;
    bankManager->BANKMONITOR_DestroyAll();
    cBankManager_BANK_UnLoad(*(void**)static_cast<cStreamSys*>(this), 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_InGameLoad);
#ifdef SKIP_ASM
struct cAsyncSys;
// PORT: cAsyncSys_ASYNCSYS_Init__FP9cAsyncSysUi is called with a third argument here; bound by asm label.
void cAsyncSys_Init3(cAsyncSys* self, unsigned int a1, int a2) __asm__("cAsyncSys_ASYNCSYS_Init__FP9cAsyncSysUi");
extern "C" int strcmp(const void* a, const void* b);
extern "C" char* FileParser_FindNextSection(void* self);
extern "C" void cBankManager_BANK_AllocMem(void* p, int pool, int size, int a3, int a4);
extern "C" void cCrowdSys_Init(void* self, char* name, char* ext, int mode, int a4);
extern "C" void cSSXAudio_LoadGruntBanks(void* self, int a1);
extern char* str_H;
// Default stream-group extension string (gcc inlines strcpy of the literal as an aligned block copy).
extern char str_WORLD[] __attribute__((aligned(8)));
extern char str_empty_j[];
extern char str_BOARD[];
extern char str_CROWD[];
extern char str_AUX[];
extern char str_TRICKY[];
extern char str_LAND[];
extern char str_SPUBOARD[];
extern char str_MOUNTAIN[];
extern char str_TRANSPORT[];

/**
 * Sets up the in-game audio: the mountain sound levels and the world's sound banks from
 * data/config/banks.inf.
 *
 * It reads the GLOBAL section's BASEPATH. Then, for each WORLD section (whose BASEPATH overrides the global
 * one), it registers each bank key with the bank manager (cBankManager_BANK_SyncLoad) as "data/" + path + file. The keys
 * and their slots are MAIN 0, BOARD 1, SPUBOARD 16, CROWD 5, AUX 6, TRICKY 7, MOUNTAIN 2, TRANSPORT 4 and
 * LAND 10. It reserves slots 3 (0x19000 bytes) and 12 (0x6A400), probably as reserved space. The WORLD crowd
 * sounds load from data/config/crowd.inf, with 2 or 1 by the race type (newRace +0x49). The // comment above
 * calls this front-end setup; it is the in-game load.
 */
void cSSXAudio::InGameLoad()
{
    char ext[0x40];
    char key[0x80];
    sIniParser5FB0 parser;
    char name[0x80];
    char val[0x60];
    char msg[0x70];
    __builtin_memcpy(ext, str_WORLD, 6);
    InitSoundLevels(eGameAudioState_Mountain);
    cAsyncSys_Init3((cAsyncSys*)static_cast<cBankManager*>(this), 0, 0);
    mUsedBank[0] = str_empty_j[0];
    mNextUsedBank = 0;
    FileParser_FileParser_r(&parser, str_H_H, 0x100);
    parser.cur = parser.start;
    if (FileParser_FindSection(&parser, str_GLOBAL)) {
        while (FileParser_IsEOF(&parser) == 0) {
            if (strcasecmp(FileParser_GetName(&parser), str_BASEPATH) == 0) {
                FileParser_AssignString_r(&parser, str_BASEPATH, key);
            }
        }
    }
    parser.cur = parser.start;
    char* section;
    while ((section = FileParser_FindNextSection(&parser)) != 0) {
        if (strcmp(section, ext) == 0) {
            strcpy(name, key);
            strcpy(mSwapBasePath, name);
            while (FileParser_IsEOF(&parser) == 0) {
                char* k = FileParser_GetName(&parser);
                FileParser_AssignString_r(&parser, str_BASEPATH, name);
                if (strcasecmp(k, str_MAIN) == 0) {
                    FileParser_AssignString_r(&parser, str_MAIN, val);
                    sprintf(msg, str_pct_spct_spct_s_b, str_data_b, name, val);
                    cBankManager_BANK_SyncLoad(static_cast<cBankManager*>(this), 0, msg, 0);
                } else if (strcasecmp(k, str_BOARD) == 0) {
                    FileParser_AssignString_r(&parser, str_BOARD, val);
                    sprintf(msg, str_pct_spct_spct_s_b, str_data_b, name, val);
                    cBankManager_BANK_SyncLoad(static_cast<cBankManager*>(this), 1, msg, 0);
                } else if (strcasecmp(k, str_SPUBOARD) == 0) {
                    FileParser_AssignString_r(&parser, str_SPUBOARD, val);
                    sprintf(msg, str_pct_spct_spct_s_b, str_data_b, name, val);
                    cBankManager_BANK_SyncLoad(static_cast<cBankManager*>(this), 0x10, msg, 0);
                } else if (strcasecmp(k, str_CROWD) == 0) {
                    FileParser_AssignString_r(&parser, str_CROWD, val);
                    sprintf(msg, str_pct_spct_spct_s_b, str_data_b, name, val);
                    cBankManager_BANK_SyncLoad(static_cast<cBankManager*>(this), 5, msg, 0);
                } else if (strcasecmp(k, str_AUX) == 0) {
                    FileParser_AssignString_r(&parser, str_AUX, val);
                    sprintf(msg, str_pct_spct_spct_s_b, str_data_b, name, val);
                    cBankManager_BANK_SyncLoad(static_cast<cBankManager*>(this), 6, msg, 0);
                } else if (strcasecmp(k, str_TRICKY) == 0) {
                    FileParser_AssignString_r(&parser, str_TRICKY, val);
                    sprintf(msg, str_pct_spct_spct_s_b, str_data_b, name, val);
                    cBankManager_BANK_SyncLoad(static_cast<cBankManager*>(this), 7, msg, 0);
                } else if (strcasecmp(k, str_MOUNTAIN) == 0) {
                    FileParser_AssignString_r(&parser, str_MOUNTAIN, val);
                    sprintf(msg, str_pct_spct_spct_s_b, str_data_b, name, val);
                    cBankManager_BANK_SyncLoad(static_cast<cBankManager*>(this), 2, msg, 0);
                } else if (strcasecmp(k, str_TRANSPORT) == 0) {
                    FileParser_AssignString_r(&parser, str_TRANSPORT, val);
                    sprintf(msg, str_pct_spct_spct_s_b, str_data_b, name, val);
                    cBankManager_BANK_SyncLoad(static_cast<cBankManager*>(this), 4, msg, 0);
                } else if (strcasecmp(k, str_LAND) == 0) {
                    FileParser_AssignString_r(&parser, str_LAND, val);
                    sprintf(msg, str_pct_spct_spct_s_b, str_data_b, name, val);
                    cBankManager_BANK_SyncLoad(static_cast<cBankManager*>(this), 10, msg, 0);
                }
            }
        }
    }
    cBankManager_BANK_AllocMem(static_cast<cBankManager*>(this), 3, 0x19000, 0, 0);
    cBankManager_BANK_AllocMem(static_cast<cBankManager*>(this), 12, 0x6A400, 0, 0);
    cBE_getInterface_Fv(cBE_getBE(), 0);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        cCrowdSys_Init(((char*)this), str_H, ext, 2, 5);
    } else {
        cCrowdSys_Init(((char*)this), str_H, ext, 1, 5);
    }
    cSSXAudio_LoadGruntBanks(((char*)this), 0);
    mRaceMusicOn = 1;
    _$_10FileParser(&parser, 2);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_InGameInit);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" char* cAudioInterface_getAI();
extern "C" void* cRider_getIdentity(void*);
extern "C" int cBERewardInterface_getPlayList(void* self, int a1, int a2);
extern "C" int cBERewardInterface_getRadioMode(void* self, int a1, int a2);
extern "C" void cSSXAudio_SetRadioMode(void* self, int a1);
extern "C" void cSSXAudio_SetRadioPlayList(void* self, int a1);
extern "C" int cMusicSys_GetSongTag(void*);
extern "C" void cSSXAudio_PickRandomSong(void* self);
extern "C" void cSSXAudio_StartLocationMusic(void* self, int a1, int a2, int a3, int a4);
extern "C" void cSSXAudio_ResetLift(void* self);
extern "C" void cSSXAudio_DuckToStream(cSSXAudio* self, int a1, float f0, float f1);
extern "C" int cBENewPlayerInterface_isFirstTimeOnTrack(void* self, int index, int bit);
void cSSXAudio_ResetLastMusicState_C7B0(void* p) __asm__("cSSXAudio_ResetLastMusicState__FPv");
extern "C" void cSSXAudio_StartEvent(cSSXAudio* self);
extern "C" void cSSXAudio_ScheduleDJOpening(void* self);
extern const tWorldPainterRegionType kWPR_MusicTrigger_2;
extern const tWorldPainterRegionType kWPR_Mix_2;
extern const tWorldPainterRegionType kWPR_Ambience_2;

static inline int sa_state_867E8()
{
    return cBENewRaceInterface_newRace.cGamePath;
}

class cSSXAudio_InGameInit_cObj {
public:
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual int getAIIndex();
};

/**
 * Sets up the in-game audio when a race gains focus: music playlist, radio mode, world-painter queries and levels.
 *
 * Reads the player rider's playlist and radio mode from the reward interface (cBERewardInterface_getPlayList,
 * cBERewardInterface_getRadioMode) and applies them (cSSXAudio_SetRadioMode, cSSXAudio_SetRadioPlayList). Unless the music system's song tag
 * is already kSONGTAG_PkTrans, it restarts the music (cSSXAudio_PickRandomSong, cSSXAudio_StartLocationMusic with 0 in game path
 * kGAMEPATH_WORLDCIRCUIT, else 0x24). Then it resets the lift state, creates six world-painter queries
 * (mpMusicTriggerQuery, mpAmbienceQuery, mpMixQuery) from the world's painter manager, resets the ambience bookkeeping,
 * un-ducks (cSSXAudio_DuckToStream(self, kNoDuckStream, ..)), records per-track first-time flags for the kMAX_LOCATIONS
 * locations in game path kGAMEPATH_WORLDCIRCUIT (cBENewPlayerInterface_isFirstTimeOnTrack), and finishes with
 * cSSXAudio_ResetLastMusicState, cSSXAudio_StartEvent and cSSXAudio_ScheduleDJOpening.
 */
void cSSXAudio::InGameInit()
{
    void* be = cBE_getInterface_Fv(cBE_getBE(), 13);
    cAI* ai = (cAI*)cAudioInterface_getAI();
    void* rider = cRider_getIdentity(ai->Riders[0]);
    int radioPlaylist = cBERewardInterface_getPlayList(be, 0, (int)rider);
    cSSXAudio_SetRadioMode(((char*)this), cBERewardInterface_getRadioMode(be, 0, (int)rider));
    cSSXAudio_SetRadioPlayList(((char*)this), radioPlaylist);
    cMusicSys* musicSys = this;
    if (mSongPlaying == 0 || cMusicSys_GetSongTag(musicSys) != kSONGTAG_PkTrans) {
        cSSXAudio_PickRandomSong(((char*)this));
        cBE_getInterface_Fv(cBE_getBE(), 0);
        if (sa_state_867E8() == kGAMEPATH_WORLDCIRCUIT) {
            cSSXAudio_StartLocationMusic(((char*)this), 0, 0, kPEAKBIT_FromLocation, 0);
        } else {
            cSSXAudio_StartLocationMusic(((char*)this), 36, 0, kPEAKBIT_FromLocation, 0);
        }
    }
    cSSXAudio_ResetLift(((char*)this));
    const tWorldPainterRegionType* pa = &kWPR_MusicTrigger_2;
    const tWorldPainterRegionType* pb = &kWPR_Ambience_2;
    const tWorldPainterRegionType* pc = &kWPR_Mix_2;
    cWorldPainterMan* painterMan = SSXApp->Game->World->m_pWorldPainterMan;
    mpMusicTriggerQuery[0] = painterMan->getQuery(*pa);
    mpMusicTriggerQuery[1] = painterMan->getQuery(*pa);
    mpAmbienceQuery[0] = painterMan->getQuery(*pb);
    mpAmbienceQuery[1] = painterMan->getQuery(*pb);
    mpMixQuery[0] = painterMan->getQuery(*pc);
    tWorldPainterQuery* secondMixQuery = painterMan->getQuery(*pc);
    unk_626C = 0;
    mMusicRequestPending = 0;
    mPlayingTone = 0;
    mLastMusicTriggerType = -1;
    mLastMusicTriggerValue = -1;
    mMusicTriggerReady = 1;
    *(char*)&mLastPatchRID = 50;
    mpMixQuery[1] = secondMixQuery;
    DuckToStream(kNoDuckStream, 0.5f, 1.0f);
    mMusicRampState = kMUSICRAMP_Idle;
    cBE_getInterface_Fv(cBE_getBE(), 0);
    if (sa_state_867E8() == kGAMEPATH_WORLDCIRCUIT) {
        int i = 0;
        int* firstTimeFlag = (int*)(&mFirstTimeOnTrack[0]);
        do {
            void* iface = cBE_getInterface_Fv(cBE_getBE(), 1);
            cRider* playerRider = ((cAI*)cAudioInterface_getAI())->Riders[0];
            *firstTimeFlag = cBENewPlayerInterface_isFirstTimeOnTrack(iface, ((cSSXAudio_InGameInit_cObj*)(&VPTR_AT(playerRider, sizeof(cRiderState))))->getAIIndex(), i);
            i++;
            firstTimeFlag++;
        } while (i < kMAX_LOCATIONS);
    }
    cSSXAudio_ResetLastMusicState_C7B0(((char*)this));
    StartEvent();
    cSSXAudio_ScheduleDJOpening(((char*)this));
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_InGameDeInit);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_ResumeAudio(cSSXAudio* self);
extern "C" void cSSXAudio_SetAudioUpdateState(cSSXAudio* self, int a1);
extern "C" void cMusicSys_StopSong(void*);
extern "C" void cSSXAudio_StopTone(void* self, float v);
extern "C" void cSSXAudio_ClearPendingLines(void*);
extern "C" void cSSXAudio_StopAllRiderSounds(void* self);
extern "C" void cSSXAudio_ResetAttachedSounds(void* self);
extern "C" void cSSXAudio_MixVolume(cSSXAudio* self, int id);
extern "C" void cMonitor_MONITOR_DestroyAll(void*);
extern "C" void cSpeechSys_PurgeInstance(void*, int);

// Deletes a world-painter query (its virtual destructor) and clears the pointer.
static inline void DeleteQuery(tWorldPainterQuery*& query)
{
    delete query;
    query = 0;
}

/**
 * Shuts down the in-game audio: resumes and stops everything, and deletes the per-race objects.
 *
 * It resumes the audio (cSSXAudio_ResumeAudio) and sets the update state to DEFAULT_UPDATE. It then stops the streams
 * (cMusicSys_StopSong) and the tone, and deletes the world-painter queries (mpMusicTriggerQuery, mpAmbienceQuery and
 * mpMixQuery). It resets the attached sounds, switches to mix 0, resets the bank monitor and bank manager as
 * FrontEndPurge does, and calls cSpeechSys_PurgeInstance on the speech system.
 */
void cSSXAudio::InGameDeInit()
{
    ResumeAudio();
    SetAudioUpdateState(DEFAULT_UPDATE);
    cMusicSys_StopSong((char*)static_cast<cMusicSys*>(this));
    cSSXAudio_StopTone(this, 0.0f);
    cSSXAudio_ClearPendingLines(this);
    cSSXAudio_StopAllRiderSounds(this);
    DeleteQuery(mpMusicTriggerQuery[0]);
    DeleteQuery(mpMusicTriggerQuery[1]);
    DeleteQuery(mpAmbienceQuery[0]);
    DeleteQuery(mpAmbienceQuery[1]);
    DeleteQuery(mpMixQuery[0]);
    DeleteQuery(mpMixQuery[1]);
    cSSXAudio_ResetAttachedSounds(this);
    MixVolume(0);
    cMonitor_MONITOR_DestroyAll(static_cast<cBankMonitor*>(this));
    cBankManager* bankManager = this;
    bankManager->BANKMONITOR_DestroyAll();
    cSpeechSys_PurgeInstance((char*)static_cast<cSpeechSys*>(this), 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_InGamePurge);
#ifdef SKIP_ASM
extern "C" void cCrowdSys_Shutdown(void*);
extern "C" void cAsyncSys_DoCancel(cAsyncSys*, int);
extern "C" void cBankManager_BANK_UnLoad(void*, int);
extern "C" void cBankManager_BANK_DeallocMem(void*, int);
extern "C" void cAsyncSys_ASYNCSYS_DeInit(void*);
extern "C" void cSSXAudio_UnloadGruntBanks(void*);

/**
 * Purges the in-game sound banks: every bank slot 0-16 except kLoadingLoopBank (13), then the reserved slots 3 and 12.
 *
 * Also calls cCrowdSys_Shutdown, cAsyncSys_DoCancel (on the bank manager), cAsyncSys_ASYNCSYS_DeInit and cSSXAudio_UnloadGruntBanks (all
 * unknown).
 */
void cSSXAudio::InGamePurge()
{
    int i;
    cCrowdSys_Shutdown(this);
    ((cAsyncSys*)(*(void**)static_cast<cStreamSys*>(this)))->DoCancel(1);
    for (i = 0; i < 17; i++) {
        if (i != kLoadingLoopBank) {
            cBankManager_BANK_UnLoad(*(void**)static_cast<cStreamSys*>(this), i);
        }
    }
    cBankManager_BANK_DeallocMem(*(void**)static_cast<cStreamSys*>(this), 3);
    cBankManager_BANK_DeallocMem(*(void**)static_cast<cStreamSys*>(this), 12);
    cAsyncSys_ASYNCSYS_DeInit(*(void**)static_cast<cStreamSys*>(this));
    cSSXAudio_UnloadGruntBanks(this);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_AttachAudioBank);
#ifdef SKIP_ASM
extern "C" void cBankManager_BANK_Attach(void* self, int i, int a, int b);

/**
 * Loads one of the two track sound banks from data in memory and records its section.
 *
 * The handle carries the slot (0 or 1) in bits 8 and up and the section in the low byte. With data, bank-manager slot 8
 * + slot gets it (cBankManager_BANK_Attach, 0x20000 bytes), mTrackBankLoaded[slot] is set and mTrackBankLoadedSection[slot]
 * records the section. cSSXAudio_UnAttachAudioBank undoes it.
 *
 * @param id  the handle: slot << 8 | section
 * @param on  the bank data in main memory, or 0 to do nothing
 */
void cSSXAudio::AttachAudioBank(unsigned int id, int on)
{
    unsigned int bank = id >> 8;
    if (on != 0) {
        cBankManager_BANK_Attach(static_cast<cBankManager*>(this), bank + 8, on, 0x20000);
        mTrackBankLoaded[bank] = 1;
        mTrackBankLoadedSection[bank] = id & 0xFF;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_UnAttachAudioBank);
#ifdef SKIP_ASM
extern "C" void cBankMonitor_BANKMONITOR_StopBank(void* p, int id, float v);
extern "C" void cSSXAudio_StopTone(void* self, float v);
extern "C" void cBankManager_BANK_UnAttach(void* mgr, int i);

/**
 * Unloads one of the two track sound banks, given the handle it was loaded with.
 *
 * The handle is the slot (0 or 1) in bits 8 and up and the section in the low byte. Nothing happens unless
 * that section is the one loaded in the slot (mTrackBankLoadedSection). The bank in bank-manager slot 8 + slot is
 * stopped at once if it is in use (its mBankHandle, else -1); slot 1 also stops the tone. If the slot is loaded
 * (mTrackBankLoaded), bank-manager slot 8 + slot is freed and the slot cleared.
 *
 * @param handle  the bank handle: slot << 8 | section
 */
void cSSXAudio::UnAttachAudioBank(unsigned int handle)
{
    unsigned int slot = handle >> 8;
    if ((unsigned int)mTrackBankLoadedSection[slot] != (handle & 0xFF)) return;
    if (slot == 0) {
        cBankManager* mgr = this;
        cBankInstance* cfg = mgr->mBank;
        cBankMonitor& bm = *mgr;
        int id = cfg[8].mBankStatus == USED;
        if (id) id = cfg[8].mBankHandle; else id = -1;
        bm.BANKMONITOR_StopBank(id, 0.0f);
    } else {
        cSSXAudio_StopTone(this, 0.0f);
        cBankManager* mgr = this;
        cBankInstance* cfg = mgr->mBank;
        cBankMonitor& bm = *mgr;
        int id = cfg[9].mBankStatus == USED;
        if (id) id = cfg[9].mBankHandle; else id = -1;
        bm.BANKMONITOR_StopBank(id, 0.0f);
    }
    if (mTrackBankLoaded[slot] != 0) {
        cBankManager_BANK_UnAttach(*(void**)static_cast<cStreamSys*>(this), slot + 8);
        mTrackBankLoaded[slot] = 0;
        mTrackBankLoadedSection[slot] = -1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_StartEvent);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_SetAudioUpdateState(cSSXAudio* self, int a1);
extern "C" void cSSXAudio_BeginAllRiderSound(void* self);
extern "C" cGame* cAudioInterface_getGame();
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cSSXAudio_SpeakPALine8379(void* self);

/**
 * Starts the in-game audio of an event: update state INGAME_UPDATE, world triggers reset, all rider sounds, and the
 * grunt timer.
 *
 * Sets the update state INGAME_UPDATE (cSSXAudio_SetAudioUpdateState), resets the world triggers, begins every rider's
 * sounds (cSSXAudio_BeginAllRiderSound) and stores the cAI's AITick in mGruntCycle. In the game paths
 * kGAMEPATH_SINGLEEVENT and kGAMEPATH_MULTIPLAYER (newRace.cGamePath) it also requests the PA's location line
 * cSSXAudio_SpeakPALine8379. cSSXAudio_InGameInit calls it.
 */
void cSSXAudio::StartEvent()
{
    SetAudioUpdateState(INGAME_UPDATE);
    gWorldTriggerManager->ResetStates();
    cSSXAudio_BeginAllRiderSound(this);
    mGruntCycle = cAudioInterface_getGame()->AI->AITick;
    cBE_getInterface_Fv(cBE_getBE(), 0);
    int mode = cBENewRaceInterface_newRace.cGamePath;
    if (mode == kGAMEPATH_SINGLEEVENT) {
        goto load;
    }
    if (mode == kGAMEPATH_MULTIPLAYER) {
    load:
        cSSXAudio_SpeakPALine8379(this);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_OnFinishEvent);
#ifdef SKIP_ASM
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" cRider* cSSXAudio_GetFocusRider(cSSXAudio* self, int which);
extern "C" int cSSXAudio_ReplayMode(cSSXAudio* self);
extern "C" void cCrowdSys_PlayTrickCheer(void* p, int a1, int id);
extern "C" void cSSXAudio_WipeoutSlideEnd(void* self, cRider* rider);
extern "C" void cSSXAudio_WipeoutTumbleEnd(void* self, cRider* rider);
extern "C" void cSSXAudio_EndUberSpin(void* self, cRider* rider);
extern "C" int cSSXAudio_IsMusicRadioMode(void* self);
extern "C" int cSSXAudio_IsRaceEvent(void* self);
extern "C" int cAI_isRaceFinished(void* p);
extern "C" char* cAudioInterface_getAI();
extern "C" void cSSXAudio_SpeakPARiderPlace(void* self, void* rider);
extern "C" void cSSXAudio_SpeakPAPlace(void* self, void* rider, int a2, int a3);
extern "C" void cSSXAudio_RecordHeatResult(void* self);

static inline int sa_state6EA0()
{
    return cBENewRaceInterface_newRace.cGamePath;
}

struct sSaVt6EA0 { short delta; short index; int (*fn)(void*, int); };

/**
 * Plays the finish of a rider's event for its view: crowd cheer, music, the PA's place line and the result record.
 *
 * Only for the focus rider of its view. Raises a level-2 TRICK cheer (cCrowdSys_PlayTrickCheer; view 0 when replaying), stops the
 * rider's wipeout slide and tumble (cSSXAudio_WipeoutSlideEnd, cSSXAudio_WipeoutTumbleEnd) and uber spin. In game modes
 * kGAMEMODE_BIGAIR and kGAMEMODE_HALFPIPE before the last heat the music gets track 36 (and mRaceMusicOn is cleared),
 * otherwise track 10, each when cSSXAudio_IsMusicRadioMode allows. A rider that finished (mDidNotFinish 0) gets the PA's place line:
 * cSSXAudio_SpeakPARiderPlace at the locations of cSSXAudio_IsRaceEvent; in the kGAMEPATH_MULTIPLAYER game path cSSXAudio_SpeakPARiderPlace when the race
 * is over (cAI_isRaceFinished), else cSSXAudio_SpeakPAPlace; otherwise cSSXAudio_SpeakPAPlace before heat 3 and cSSXAudio_SpeakPARiderPlace from heat
 * 3. In game path kGAMEPATH_WORLDCIRCUIT the result is recorded (cSSXAudio_RecordHeatResult). cRider_doFinishEvent calls it.
 *
 * @param rider  the rider (cRider)
 */
void cSSXAudio::OnFinishEvent(cRider* rider)
{
    if (rider != GetFocusRider(rider->mViewIndex))
        return;
    cCrowdSys_PlayTrickCheer((char*)gSSXAudio, 2, ReplayMode() ? 0 : rider->mViewIndex);
    int flag = 1;
    cSSXAudio_WipeoutSlideEnd(((char*)this), rider);
    cSSXAudio_WipeoutTumbleEnd(((char*)this), rider);
    cSSXAudio_EndUberSpin(((char*)this), rider);
    cGameModeMan* cfg = SSXApp->GameModeMan;
    int nextHeat = cfg->iNextHeat;
    int heatNum = cfg->iHeatNum;
    cBE_getInterface_Fv(cBE_getBE(), 0);
    int mode = cBENewRaceInterface_newRace.cGameMode;
    if ((mode == kGAMEMODE_BIGAIR || mode == kGAMEMODE_HALFPIPE) && heatNum < nextHeat) {
        if (cSSXAudio_IsMusicRadioMode(((char*)this))) {
            cMusicSys* mon = this;
            SetMusicState(36);
            flag = 0;
            mRaceMusicOn = 0;
        }
    }
    if (flag) {
        if (cSSXAudio_IsMusicRadioMode(((char*)this))) {
            cMusicSys* mon = this;
            SetMusicState(10);
        }
    }
    cBE_getInterface_Fv(cBE_getBE(), 0);
    if (rider->mDidNotFinish == 0) {
        if (cSSXAudio_IsRaceEvent(((char*)this)))
            cSSXAudio_SpeakPARiderPlace(((char*)this), ((char*)rider));
        else if (sa_state6EA0() == kGAMEPATH_MULTIPLAYER) {
            if (cAI_isRaceFinished(cAudioInterface_getAI()))
                cSSXAudio_SpeakPARiderPlace(((char*)this), ((char*)rider));
            else
                cSSXAudio_SpeakPAPlace(((char*)this), ((char*)rider), 0, -1);
        } else if (heatNum < 3)
            cSSXAudio_SpeakPAPlace(((char*)this), ((char*)rider), 0, -1);
        else
            cSSXAudio_SpeakPARiderPlace(((char*)this), ((char*)rider));
    }
    if (sa_state6EA0() == kGAMEPATH_WORLDCIRCUIT)
        cSSXAudio_RecordHeatResult(((char*)this));
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_RestartEvent);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_ResetAudioVariables(cSSXAudio* self);
extern "C" int cSSXAudio_IsFreeride(void* self);
extern "C" int cSSXAudio_PlayHistoryExists(void* self, int a, int b);
extern "C" void cSSXAudio_PlayHistoryAdd(void* self, int a, int b, int c, int d, int e);

/**
 * Resets the audio for a restarted event and records a (0, 0) play-history entry if none exists.
 *
 * Calls cSSXAudio_ResetAudioVariables (On Tour ResetAudioVariables). The entry is only added when cSSXAudio_IsFreeride returns 0.
 */
void cSSXAudio::RestartEvent()
{
    ResetAudioVariables();
    if (cSSXAudio_IsFreeride(this) == 0 && cSSXAudio_PlayHistoryExists(this, 0, 0) == 0) {
        cSSXAudio_PlayHistoryAdd(this, 0, 0, kPlayHistoryNoTimeout, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_PartialRestart);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_ResetAudioVariables(cSSXAudio* self);
extern "C" int cSSXAudio_IsFreeride(void* self);
extern "C" int cSSXAudio_PlayHistoryExists(void* self, int a, int b);
extern "C" void cSSXAudio_PlayHistoryAdd(void* self, int a, int b, int c, int d, int e);
extern "C" int cSSXAudio_IsBigAirEvent(void* self);
extern "C" int cSSXAudio_IsHalfpipeEvent(void* self);

/**
 * Resets the audio for a partial restart (cSSXAudio_ResetAudioVariables), and in game modes of cSSXAudio_IsBigAirEvent / cSSXAudio_IsHalfpipeEvent marks
 * play-history event 0.
 *
 * That event is added (cSSXAudio_PlayHistoryAdd(self, 0, 0, -1, 0, 0)) when the game mode is not 4, mGateDropHeat has
 * reached cGameModeMan iNextHeat and the event is not live yet. cGame_partialRestart calls it.
 */
void cSSXAudio::PartialRestart()
{
    ResetAudioVariables();
    if (cSSXAudio_IsBigAirEvent(this) != 0 || cSSXAudio_IsHalfpipeEvent(this) != 0) {
        if (cSSXAudio_IsFreeride(this) == 0
            && mGateDropHeat >= SSXApp->GameModeMan->iNextHeat
            && cSSXAudio_PlayHistoryExists(this, 0, 0) == 0) {
            cSSXAudio_PlayHistoryAdd(this, 0, 0, kPlayHistoryNoTimeout, 0, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_ResetAudioVariables);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_ResetLift(void* self);
extern "C" void cSSXAudio_EndUberSpin(void* self, cRider* rider);
extern "C" void cSSXAudio_DuckToStream(cSSXAudio* self, int a1, float f0, float f1);
extern "C" char* cAudioInterface_getAI();
extern "C" void cSSXAudio_WipeoutSlideEnd(void* self, cRider* rider);
extern "C" void cSSXAudio_WipeoutTumbleEnd(void* self, cRider* rider);
extern "C" void cBankMonitor_BANKMONITOR_StopHandle(void* p, int idx, int a2, float v);

/**
 * Resets the in-game audio state: lift, uber spin, ducking, world triggers, every rider's wipeout loops and the turbo.
 *
 * Calls cSSXAudio_ResetLift, cSSXAudio_EndUberSpin, cSSXAudio_DuckToStream(self, kNoDuckStream, 0.5, 1.0) and
 * cWorldTriggerManager_ResetStates, stops the wipeout slide and tumble of every allocated rider
 * (cSSXAudio_WipeoutSlideEnd, cSSXAudio_WipeoutTumbleEnd), clears mCurTrickPower[0..1], and while mTurboRef is above 0
 * stops mTurboHandle (mode 1, the fade read back from the just-cleared mCurTrickPower[0]) and clears mTurboRef.
 * cSSXAudio_RestartEvent, cSSXAudio_PartialRestart and cGFPreEventState_ResetGameState call it.
 */
void cSSXAudio::ResetAudioVariables()
{
    int i = 0;
    cSSXAudio_ResetLift(this);
    cSSXAudio_EndUberSpin(this, 0);
    DuckToStream(kNoDuckStream, 0.5f, 1.0f);
    gWorldTriggerManager->ResetStates();
    int n = ((cAI*)cAudioInterface_getAI())->NumberOfRidersAllocated;
    for (; i < n; i++) {
        cSSXAudio_WipeoutSlideEnd(this, ((cAI*)cAudioInterface_getAI())->Riders[i]);
        cSSXAudio_WipeoutTumbleEnd(this, ((cAI*)cAudioInterface_getAI())->Riders[i]);
    }
    mCurTrickPower[0] = 0.0f;
    mCurTrickPower[1] = 0.0f;
    if (mTurboRef > 0) {
        cBankMonitor_BANKMONITOR_StopHandle(static_cast<cBankMonitor*>(this), mTurboHandle, 1,
                                            mCurTrickPower[0]);
        mTurboRef = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_StartEventWithNoStartGate);
#ifdef SKIP_ASM
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cSSXAudio_PickRandomSong(void* self);
extern "C" void cSSXAudio_StartLocationMusic(void* self, int a1, int a2, int a3, int a4);
extern "C" void cSSXAudio_SpeakDJChoiceLine(void* self, int a1, int a2);


/**
 * Starts the music and DJ intro of an event without a start gate (the time and points challenges).
 *
 * Stores the cAI's AITick in mGruntCycle, then only in kGAMEMODE_TIMECHALLENGE and kGAMEMODE_PNTSCHALLENGE: with
 * unk_530 set the music system's vtable slot 4 gets track 0, else cSSXAudio_PickRandomSong and cSSXAudio_StartLocationMusic(self, 0, 0,
 * kPEAKBIT_FromLocation, 0). Unless play-history event 0 is live: in kGAMEEVENT_RIVALTIME and kGAMEEVENT_RIVALPOINTS it
 * queues the DJ line cSSXAudio_SpeakScriptEventType0 (mRiderRemarkPending), or in kGAMEPATH_MULTIPLAYER plays cSSXAudio_SpeakDJChoiceLine(0, 0) at
 * once, then queues the song announcement (mSongAnnouncePending, mSongAnnounceNum = cMusicSys_GetCurrentSongSedValue). The pre-event
 * overlays in fe/ovstatepause.cpp call it when they close.
 */
void cSSXAudio::StartEventWithNoStartGate()
{
    mGruntCycle = cAudioInterface_getGame()->AI->AITick;
    cBE_getInterface_Fv(cBE_getBE(), 0);
    int mode = cBENewRaceInterface_newRace.cGameMode;
    if (mode != kGAMEMODE_TIMECHALLENGE && mode != kGAMEMODE_PNTSCHALLENGE) return;
    cMusicSys* mon = this;
    if (mSongPlaying != 0) {
        SetMusicState(0);
    } else {
        cSSXAudio_PickRandomSong(this);
        cSSXAudio_StartLocationMusic(this, 0, 0, kPEAKBIT_FromLocation, 0);
    }
    if (cSSXAudio_PlayHistoryExists(this, 0, 0) != 0) return;
    int gameEvent = cBENewRaceInterface_newRace.cGameEvent;
    if (gameEvent == kGAMEEVENT_RIVALTIME || gameEvent == kGAMEEVENT_RIVALPOINTS) {
        if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_MULTIPLAYER) {
            mRiderRemarkPending = 1;
        } else {
            cSSXAudio_SpeakDJChoiceLine(this, 0, 0);
            static_cast<cSpeechSys*>(this)->StartNextSpeech(0);
        }
    }
    mSongAnnouncePending = 1;
    mSongAnnounceNum = mon->GetCurrentSongSedValue();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_Volume2Float);
#ifdef SKIP_ASM
// PORT: real arity is (self, n); the unit declares cSSXAudio_Volume2Float(void*) for its callers.
static inline float clamp_73D8(float f, float lo, float hi)
{
    if (f >= lo) {
        return MinOf(f, hi);
    }
    return lo;
}

/**
 * Converts a volume setting 0..11 to a level 0.0..1.0 (n / 11, clamped).
 *
 * @param n  the setting
 * @return the level
 */
float cSSXAudio::Volume2Float(int n)
{
    return clamp_73D8(n * 0.09090909361839294f, 0.0f, 1.0f);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_ApplyMusicVolume);
#ifdef SKIP_ASM
extern "C" float cSSXAudio_Volume2Float(void*);
// PORT: cSSXAudio_SetCurrVolume's real parameter order is (self, int, float); the unit declares (self, float, int).
void cSSXAudio_SetCurrVolume_if(void*, int, float) __asm__("cSSXAudio_SetCurrVolume");

/**
 * Applies the music volume setting (0..11, passed on in $a1 to cSSXAudio_Volume2Float) to the Music, Ambient and DJ controls.
 *
 * Sets controls 1 and 8 to the level, and control 2 too when DJ speech is on (mDJSpeech) and unk_608C is not 2. The
 * options screens, the pause options, the memory-card load and cSSXApp_initload call it. The setting is not a declared
 * parameter: it stays in $a1 for cSSXAudio_Volume2Float.
 */
void cSSXAudio::ApplyMusicVolume()
{
    float level = cSSXAudio_Volume2Float(this);
    cSSXAudio_SetCurrVolume_if(this, 1, level);
    cSSXAudio_SetCurrVolume_if(this, 8, level);
    if (mDJSpeech != 0 && mRadioModeID != kRADIOMODE_MOUNTAIN) {
        cSSXAudio_SetCurrVolume_if(this, 2, level);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_SetSFXVolume);
#ifdef SKIP_ASM
extern "C" float cSSXAudio_Volume2Float(void*);
// PORT: cSSXAudio_SetCurrVolume's real parameter order is (self, int, float); the unit declares (self, float, int).
void cSSXAudio_SetCurrVolume_if(void*, int, float) __asm__("cSSXAudio_SetCurrVolume");

/**
 * Applies the sound-effect volume setting (0..11, passed on in $a1) to the SFX, PA, Board and Collision controls.
 *
 * Sets controls 5, 3, 6 and 7 to cSSXAudio_Volume2Float's level, and with mArcadeSFX set also 9 and 10 (ArcadeSFX,
 * ArcadeSpeech). The setting is not a declared parameter: it stays in $a1 for cSSXAudio_Volume2Float.
 */
void cSSXAudio::SetSFXVolume()
{
    float level = cSSXAudio_Volume2Float(this);
    cSSXAudio_SetCurrVolume_if(this, 5, level);
    cSSXAudio_SetCurrVolume_if(this, 3, level);
    cSSXAudio_SetCurrVolume_if(this, 6, level);
    cSSXAudio_SetCurrVolume_if(this, 7, level);
    if (mArcadeSFX != 0) {
        cSSXAudio_SetCurrVolume_if(this, 9, level);
        cSSXAudio_SetCurrVolume_if(this, 10, level);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_ApplySpeechVolume);
#ifdef SKIP_ASM
extern "C" float cSSXAudio_Volume2Float(void*);
extern "C" void cSSXAudio_SetCurrVolume(cSSXAudio*, float, int);

/**
 * Applies the character speech volume setting (0..11, passed on in $a1) to control 4 (Character).
 *
 * The setting is not a declared parameter: it stays in $a1 for cSSXAudio_Volume2Float.
 */
void cSSXAudio::ApplySpeechVolume()
{
    SetCurrVolume(cSSXAudio_Volume2Float(this), 4);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_SetDJSpeech);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_SetCurrVolume(cSSXAudio*, float, int);
extern "C" float cSSXAudio_GetCurrSetVolume(cSSXAudio* self, int a1);

/**
 * Turns the DJ speech on or off.
 *
 * When @p on is set and the radio mode mRadioModeID is neither kRADIOMODE_MOUNTAIN nor kRADIOMODE_PLAYLIST, volume
 * control 2 (DJ) is set to its user level (cSSXAudio_GetCurrSetVolume(self, 1), i.e. control 1's level) and mDJSpeech
 * becomes 1; otherwise control 2 is set to 0 and mDJSpeech cleared.
 *
 * @param on  nonzero to enable the DJ speech (On Tour bOn)
 */
void cSSXAudio::SetDJSpeech(int on)
{
    if (on != 0 && mRadioModeID != kRADIOMODE_MOUNTAIN && mRadioModeID != kRADIOMODE_PLAYLIST) {
        SetCurrVolume(GetCurrSetVolume(1), 2);
        mDJSpeech = 1;
    } else {
        SetCurrVolume(0.0f, 2);
        mDJSpeech = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_SetArcadeSFX);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_SetCurrVolume(cSSXAudio*, float, int);
extern "C" float cSSXAudio_GetCurrSetVolume(cSSXAudio* self, int a1);

/**
 * Turns the arcade sound effects and speech on or off: controls 9 and 10 get the SFX level (control 5) or 0.
 *
 * Records @p on in mArcadeSFX. cSSXAudio_SetPreset calls it for every preset (on for presets 0..3, off for 4 and 5).
 *
 * @param on  nonzero to enable the arcade sounds
 */
void cSSXAudio::SetArcadeSFX(int on)
{
    if (on != 0) {
        SetCurrVolume(GetCurrSetVolume(5), 9);
        SetCurrVolume(GetCurrSetVolume(5), 10);
    } else {
        SetCurrVolume(0.0f, 9);
        SetCurrVolume(0.0f, 10);
    }
    mArcadeSFX = on;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetMusicVolumeSetting);
#ifdef SKIP_ASM
extern "C" float cSSXAudio_GetCurrSetVolume(cSSXAudio* self, int a1);

/**
 * Returns the music volume setting 0..11: the set level of control 1 (Music) times 11, truncated.
 *
 * @return the setting
 */
int cSSXAudio::GetMusicVolumeSetting()
{
    return (int)(GetCurrSetVolume(1) * 11.0f);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetSFXVolume);
#ifdef SKIP_ASM
extern "C" float cSSXAudio_GetCurrSetVolume(cSSXAudio* self, int a1);

/**
 * Returns the sound-effect volume setting 0..11: the set level of control 5 (SFX) times 11, truncated.
 *
 * @return the setting
 */
int cSSXAudio::GetSFXVolume()
{
    return (int)(GetCurrSetVolume(5) * 11.0f);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetSpeechVolumeSetting);
#ifdef SKIP_ASM
extern "C" float cSSXAudio_GetCurrSetVolume(cSSXAudio* self, int a1);

/**
 * Returns the character speech volume setting 0..11: the set level of control 4 (Character) times 11, truncated.
 *
 * @return the setting
 */
int cSSXAudio::GetSpeechVolumeSetting()
{
    return (int)(GetCurrSetVolume(4) * 11.0f);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_SetCurrVolume);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern float gSFXScaling;
extern float gMusicScaling;
extern float gCharSpchScaling;
extern float gDJSpchScaling;
extern float gPASpchScaling;
extern float gBoardScaling;
extern float gCollisionScaling;
extern float gAmbientScaling;
extern float gArcadeSFXScaling;
extern float gArcadeSpeechScaling;
extern float gMobyScaling;
extern float gKaoriScaling;
extern float gAerielScaling;
extern float gMacScaling;
extern float gZoeScaling;
extern float gGrommetScaling;
extern float gEliseScaling;
extern float gRocoScaling;
extern float gPsymonScaling;
extern float gDeiterScaling;
extern "C" void cMusicSys_UpdateSong(void* mon);
extern "C" void SNDmastervol(signed char vol);



/**
 * Sets one volume control's level and applies it.
 *
 * @p volume is clamped to 0..1 and stored as the control's user level; its base level is the level itself for control 0 and
 * the level times a per-control constant (gSFXScaling .. gArcadeSpeechScaling) for the others. The gain is base * the control's
 * volume (+0x6394) and the output gain * the current factor (+0x63E4). Control 0 then sets the library master volume
 * (SNDmastervol, out * 127), control 1 updates the music monitor (cMusicSys_UpdateSong) and control 4 rescales the ten mix
 * levels at +0x636C. Quirk: control 1 calls cMusicSys_UpdateSong twice, the first time before the new gain is computed.
 *
 * @param self_  the audio system (this)
 * @param volume      the new level, 0..1 (On Tour v)
 * @param ch     the volume control (On Tour eVolumeControl volumeControl)
 */
void cSSXAudio::SetCurrVolume(float volume, int ch)
{
    cSSXAudio* self = this;
    volume = MaxOf(MinOf(volume, 1.0f), 0.0f);
    tSoundVolume* currVolume = &((&self->mSoundVolume[0]))[ch];
    switch (ch) {
    case keVolumeControl_Master:
        currVolume->setVolume = volume;
        currVolume->curVolume = volume;
        break;
    case keVolumeControl_Music:
        currVolume->setVolume = volume;
        currVolume->curVolume = volume * gMusicScaling;
        cMusicSys_UpdateSong(static_cast<cMusicSys*>(this));
        break;
    case keVolumeControl_DJ:
        currVolume->setVolume = volume;
        currVolume->curVolume = volume * gDJSpchScaling;
        break;
    case keVolumeControl_PA:
        currVolume->setVolume = volume;
        currVolume->curVolume = volume * gPASpchScaling;
        break;
    case keVolumeControl_Character:
        currVolume->setVolume = volume;
        currVolume->curVolume = volume * gCharSpchScaling;
        break;
    case keVolumeControl_SFX:
        currVolume->setVolume = volume;
        currVolume->curVolume = volume * gSFXScaling;
        break;
    case keVolumeControl_Board:
        currVolume->setVolume = volume;
        currVolume->curVolume = volume * gBoardScaling;
        break;
    case keVolumeControl_Collision:
        currVolume->setVolume = volume;
        currVolume->curVolume = volume * gCollisionScaling;
        break;
    case keVolumeControl_Ambient:
        currVolume->setVolume = volume;
        currVolume->curVolume = volume * gAmbientScaling;
        break;
    case keVolumeControl_ArcadeSFX:
        currVolume->setVolume = volume;
        currVolume->curVolume = volume * gArcadeSFXScaling;
        break;
    case keVolumeControl_ArcadeSpeech:
        currVolume->setVolume = volume;
        currVolume->curVolume = volume * gArcadeSpeechScaling;
        break;
    }
    currVolume->duckedVolume = currVolume->curVolume * self->mDuckLevel[ch];
    currVolume->appliedVolume = currVolume->duckedVolume * self->mMixLevel[ch];
    switch (ch) {
    case keVolumeControl_Master:
        SNDmastervol((int)(currVolume->appliedVolume * 127.0f));
        break;
    case keVolumeControl_Music:
        cMusicSys_UpdateSong(static_cast<cMusicSys*>(this));
        break;
    case keVolumeControl_Character:
        self->mCharacterVolume[0] = currVolume->appliedVolume * gMobyScaling;
        self->mCharacterVolume[1] = currVolume->appliedVolume * gKaoriScaling;
        self->mCharacterVolume[2] = currVolume->appliedVolume * gAerielScaling;
        self->mCharacterVolume[3] = currVolume->appliedVolume * gMacScaling;
        self->mCharacterVolume[4] = currVolume->appliedVolume * gZoeScaling;
        self->mCharacterVolume[5] = currVolume->appliedVolume * gGrommetScaling;
        self->mCharacterVolume[6] = currVolume->appliedVolume * gEliseScaling;
        self->mCharacterVolume[7] = currVolume->appliedVolume * gRocoScaling;
        self->mCharacterVolume[8] = currVolume->appliedVolume * gPsymonScaling;
        self->mCharacterVolume[9] = currVolume->appliedVolume * gDeiterScaling;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetCurrSetVolume);
#ifdef SKIP_ASM
/**
 * Returns the set level of a volume control (mSoundVolume[i].setVolume).
 *
 * @param volumeIndex  the volume control (eVolumeControl)
 * @return the level, 0.0..1.0
 */
float cSSXAudio::GetCurrSetVolume(int volumeIndex)
{
    cSSXAudio* audio = (cSSXAudio*)this;
    return audio->mSoundVolume[volumeIndex].setVolume;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetCurrAppliedVolume);
#ifdef SKIP_ASM
/**
 * Returns the applied level of a volume control, or a character's own level for keVolumeControl_Character.
 *
 * keVolumeControl_Character with a character below 10 reads mCharacterVolume[charIndex]; others read
 * mSoundVolume[i].appliedVolume.
 *
 * @param volumeIndex  the volume control (eVolumeControl)
 * @param charIndex  the character for keVolumeControl_Character
 * @return the level
 */
float cSSXAudio::GetCurrAppliedVolume(int volumeIndex, int charIndex)
{
    if (volumeIndex != keVolumeControl_Character || charIndex >= 10) {
        return mSoundVolume[volumeIndex].appliedVolume;
    }
    return mCharacterVolume[charIndex];
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetCurrAppliedVolumePtr);
#ifdef SKIP_ASM
/**
 * Returns a pointer to the applied level of a volume control, or to a character's own level for
 * keVolumeControl_Character.
 *
 * Same choice as cSSXAudio_GetCurrAppliedVolume. The sound calls pass it as the voice's volume control (mVolControl).
 *
 * @param volumeIndex  the volume control (eVolumeControl)
 * @param charIndex  the character for keVolumeControl_Character
 * @return a pointer to the level (float)
 */
float* cSSXAudio::GetCurrAppliedVolumePtr(int volumeIndex, int charIndex)
{
    if (volumeIndex != keVolumeControl_Character || charIndex >= 10) {
        return &mSoundVolume[volumeIndex].appliedVolume;
    }
    return &mCharacterVolume[charIndex];
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetCurrSetVolumePtr);
#ifdef SKIP_ASM
/**
 * Returns a pointer to the set level of a volume control (&mSoundVolume[idx].setVolume).
 *
 * @param idx  the volume control (eVolumeControl)
 * @return a pointer to the level
 */
float* cSSXAudio::GetCurrSetVolumePtr(int idx)
{
    return &mSoundVolume[idx].setVolume;
}
#endif
//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_IncCurrVolume);
#ifdef SKIP_ASM
// PORT: cSSXAudio_SetCurrVolume's real parameter order is (self, int, float); the unit declares (self, float, int).
void cSSXAudio_SetCurrVolume_if(void*, int, float) __asm__("cSSXAudio_SetCurrVolume");

/**
 * Raises one volume control by one step (1/11) through SetCurrVolume (cSSXAudio_SetCurrVolume).
 *
 * @param idx  the volume control (On Tour eVolumeControl: 0 master, 1 music, 2 DJ, 3 PA, 4 character, 5 SFX,
 *             ...)
 */
void cSSXAudio::IncCurrVolume(int idx)
{
    cSSXAudio_SetCurrVolume_if(((char*)this), idx, mSoundVolume[idx].setVolume + 0.09090909361839294f);
}
#endif
//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_DecCurrVolume);
#ifdef SKIP_ASM
// PORT: cSSXAudio_SetCurrVolume's real parameter order is (self, int, float); the unit declares (self, float, int).
void cSSXAudio_SetCurrVolume_if(void*, int, float) __asm__("cSSXAudio_SetCurrVolume");

/**
 * Lowers one volume control by one step (1/11) through SetCurrVolume (cSSXAudio_SetCurrVolume).
 *
 * @param idx  the volume control (On Tour eVolumeControl: 0 master, 1 music, 2 DJ, 3 PA, 4 character, 5 SFX,
 *             ...)
 */
void cSSXAudio::DecCurrVolume(int idx)
{
    cSSXAudio_SetCurrVolume_if(((char*)this), idx, mSoundVolume[idx].setVolume - 0.09090909361839294f);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_DuckVolume);
#ifdef SKIP_ASM
extern float gMobyScaling;
extern float gKaoriScaling;
extern float gAerielScaling;
extern float gMacScaling;
extern float gZoeScaling;
extern float gGrommetScaling;
extern float gEliseScaling;
extern float gRocoScaling;
extern float gPsymonScaling;
extern float gDeiterScaling;

// Ducks volume control j to level v: mDuckLevel[j] = v, then its ducked and applied volumes.
static inline void duckVolumeSet(cSSXAudio* self, int j, float v)
{
    self->mDuckLevel[j] = v;
    self->mSoundVolume[j].duckedVolume = self->mSoundVolume[j].curVolume * v;
    self->mSoundVolume[j].appliedVolume = self->mSoundVolume[j].duckedVolume * self->mMixLevel[j];
}

/**
 * Ducks a set of volume controls to a level, at once or over a time.
 *
 * Mask bits pick the controls: 1 music, 2 SFX, 4 character, 8 DJ, 0x10 ambient, 0x20 board, 0x40 collision,
 * 0x80 PA, 0x100 arcade SFX and 0x200 arcade speech. Setting the character control also refreshes the ten
 * per-character mix values. With a nonzero @p time the duck fades per frame (UpdateDuck) from the current
 * level instead.
 *
 * @param mask   which volume controls to duck (On Tour duck)
 * @param finalLevel      the duck level to reach (On Tour finalLevel)
 * @param time   fade time in seconds; 0 applies the level at once
 */
void cSSXAudio::DuckVolume(int mask, float finalLevel, float time)
{
    if (time == 0.0f) {
        if (mask & 1)
            duckVolumeSet(this, 1, finalLevel);
        if (mask & 2)
            duckVolumeSet(this, 5, finalLevel);
        if (mask & 4) {
            duckVolumeSet(this, 4, finalLevel);
            float level = mSoundVolume[4].appliedVolume;
            cSSXAudio* mixOut = this;
            mixOut->mCharacterVolume[0] = level * gMobyScaling;
            mixOut->mCharacterVolume[1] = level * gKaoriScaling;
            mixOut->mCharacterVolume[2] = level * gAerielScaling;
            mixOut->mCharacterVolume[3] = level * gMacScaling;
            mixOut->mCharacterVolume[4] = level * gZoeScaling;
            mixOut->mCharacterVolume[5] = level * gGrommetScaling;
            mixOut->mCharacterVolume[6] = level * gEliseScaling;
            mixOut->mCharacterVolume[7] = level * gRocoScaling;
            mixOut->mCharacterVolume[8] = level * gPsymonScaling;
            mixOut->mCharacterVolume[9] = level * gDeiterScaling;
        }
        if (mask & 8)
            duckVolumeSet(this, 2, finalLevel);
        if (mask & 0x80)
            duckVolumeSet(this, 3, finalLevel);
        if (mask & 0x20)
            duckVolumeSet(this, 6, finalLevel);
        if (mask & 0x40)
            duckVolumeSet(this, 7, finalLevel);
        if (mask & 0x10)
            duckVolumeSet(this, 8, finalLevel);
        if (mask & 0x100)
            duckVolumeSet(this, 9, finalLevel);
        if (mask & 0x200)
            duckVolumeSet(this, 10, finalLevel);
    } else {
        mCurDuck = mask;
        mDuckFinalValue = finalLevel;
        mDuckStep = (finalLevel - mDuckCurValue) / time * 0.01666666753590107f;
        if (mDuckStep != 0.0f)
            mDucking = 1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_UpdateDuck);
#ifdef SKIP_ASM
extern float gMobyScaling;
extern float gKaoriScaling;
extern float gAerielScaling;
extern float gMacScaling;
extern float gZoeScaling;
extern float gGrommetScaling;
extern float gEliseScaling;
extern float gRocoScaling;
extern float gPsymonScaling;
extern float gDeiterScaling;

// Ducks volume control j to level v: mDuckLevel[j] = v, then its ducked and applied volumes.
static inline void updateDuckSet(cSSXAudio* self, int j, float v)
{
    self->mDuckLevel[j] = v;
    self->mSoundVolume[j].duckedVolume = self->mSoundVolume[j].curVolume * v;
    self->mSoundVolume[j].appliedVolume = self->mSoundVolume[j].duckedVolume * self->mMixLevel[j];
}

/**
 * Advances a duck fade by one frame and applies the current duck level to the controls being ducked.
 *
 * The level stops at its target, which ends the fade. The controls are those of the DuckVolume mask.
 */
void cSSXAudio::UpdateDuck()
{
    if (mDucking) {
        mDuckCurValue += mDuckStep;
        if (mDuckStep < 0.0f) {
            if (mDuckCurValue < mDuckFinalValue) {
                mDuckCurValue = mDuckFinalValue;
                mDucking = 0;
            }
        } else if (mDuckCurValue > mDuckFinalValue) {
            mDuckCurValue = mDuckFinalValue;
            mDucking = 0;
        }
        if (mCurDuck & 1)
            updateDuckSet(this, 1, mDuckCurValue);
        if (mCurDuck & 2)
            updateDuckSet(this, 5, mDuckCurValue);
        if (mCurDuck & 4) {
            updateDuckSet(this, 4, mDuckCurValue);
            float level = mSoundVolume[4].appliedVolume;
            cSSXAudio* mixOut = this;
            mixOut->mCharacterVolume[0] = level * gMobyScaling;
            mixOut->mCharacterVolume[1] = level * gKaoriScaling;
            mixOut->mCharacterVolume[2] = level * gAerielScaling;
            mixOut->mCharacterVolume[3] = level * gMacScaling;
            mixOut->mCharacterVolume[4] = level * gZoeScaling;
            mixOut->mCharacterVolume[5] = level * gGrommetScaling;
            mixOut->mCharacterVolume[6] = level * gEliseScaling;
            mixOut->mCharacterVolume[7] = level * gRocoScaling;
            mixOut->mCharacterVolume[8] = level * gPsymonScaling;
            mixOut->mCharacterVolume[9] = level * gDeiterScaling;
        }
        if (mCurDuck & 8)
            updateDuckSet(this, 2, mDuckCurValue);
        if (mCurDuck & 0x80)
            updateDuckSet(this, 3, mDuckCurValue);
        if (mCurDuck & 0x20)
            updateDuckSet(this, 6, mDuckCurValue);
        if (mCurDuck & 0x40)
            updateDuckSet(this, 7, mDuckCurValue);
        if (mCurDuck & 0x10)
            updateDuckSet(this, 8, mDuckCurValue);
        if (mCurDuck & 0x100)
            updateDuckSet(this, 9, mDuckCurValue);
        if (mCurDuck & 0x200)
            updateDuckSet(this, 10, mDuckCurValue);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_DuckToStream);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_DuckVolume(cSSXAudio* self, int a1, float a2, float a3);
extern "C" int StreamToDuckVolumeControl(int);

/**
 * Ducks the other sounds while a stream plays, or with kNoDuckStream restores them.
 *
 * kNoDuckStream while ducked (mStreamIsDucked): un-ducks the controls of mDuckStream (cSSXAudio_DuckVolume with the
 * mask StreamToDuckVolumeControl, level 1.0 over @p fadeTime), then mDuckScale = @p duckLevel, mDuckStream =
 * kNoDuckStream, mStreamIsDucked = 0. Another stream while not ducked: ducks that stream's controls to @p duckLevel
 * over @p fadeTime and records it (mDuckStream, mStreamIsDucked 1, mDuckScale, mDuckedStreamHasStarted 0).
 *
 * @param duckStream  the stream that ducks the others, or kNoDuckStream to restore
 * @param fadeTime  the fade time
 * @param duckLevel  the ducked level
 */
void cSSXAudio::DuckToStream(int duckStream, float fadeTime, float duckLevel)
{
    if (duckStream == kNoDuckStream) {
        if (mStreamIsDucked != 0) {
            DuckVolume(StreamToDuckVolumeControl(mDuckStream), 1.0f, fadeTime);
            mDuckScale = duckLevel;
            mDuckStream = duckStream;
            mStreamIsDucked = 0;
        }
    } else if (mStreamIsDucked == 0) {
        DuckVolume(StreamToDuckVolumeControl(duckStream), duckLevel, fadeTime);
        mDuckStream = duckStream;
        mStreamIsDucked = 1;
        mDuckScale = duckLevel;
        mDuckedStreamHasStarted = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_LoadMixes);
#ifdef SKIP_ASM
// PORT: FileParser::FileParser returns a value (the unit declares it void); bound by asm label.
extern "C" void* FileParser_FileParser_r(void* self, char* name, int size) __asm__("__10FileParserPCci");
extern "C" void _$_10FileParser(void* self, int flags);
extern "C" char* FileParser_FindNextSection(void* self);
extern "C" char* FileParser_GetName(void* self);
extern "C" int FileParser_IsEOF(void* self);
extern "C" int FileParser_AssignInt(void* self, const char* key, int* out);
extern "C" int strcasecmp(const char* a, const char* b);
extern char* kpAudioMixFilename;
extern char str_MUSIC[];
extern char str_DJ[];
extern char str_PA[];
extern char str_CHARACTER[];
extern char str_BOARD[];
extern char str_COLLISION[];
extern char str_AMBIENT[];
extern char str_ARCADESFX[];
extern char str_ARCADESPEECH[];
extern char str_TIME_b[];

struct sIniParser7FC8 {
    int f0;
    char* start;    // 0x4
    char* cur;      // 0x8
    char pad[0x810 - 0xC];
};



/**
 * Loads up to 25 audio mixes from "data/config/mix.inf".
 *
 * Every mix first gets 100 for each of its nine volumes and a time of 0. Then each section of the file fills
 * the next mix from its MUSIC, DJ, PA, CHARACTER, BOARD, COLLISION, AMBIENT, ARCADESFX and ARCADESPEECH values;
 * TIME is given in milliseconds and stored in seconds. The number of mixes read goes into the count.
 */
void cSSXAudio::LoadMixes()
{
    sIniParser7FC8 parser;
    int val;
    mNumAudioMixes = 0;
    FileParser_FileParser_r(&parser, kpAudioMixFilename, 0x100);
    parser.cur = parser.start;
    for (int i = 0; i < 25; i++) {
        mAudioMixes[i].musicLevel = 100;
        mAudioMixes[i].djLevel = 100;
        mAudioMixes[i].paLevel = 100;
        mAudioMixes[i].characterLevel = 100;
        mAudioMixes[i].boardLevel = 100;
        mAudioMixes[i].collisionLevel = 100;
        mAudioMixes[i].ambientLevel = 100;
        mAudioMixes[i].arcadeSFXLevel = 100;
        mAudioMixes[i].arcadeSpeechLevel = 100;
        mAudioMixes[i].time = 0.0f;
    }
    while (mNumAudioMixes < 25 && FileParser_FindNextSection(&parser) != 0) {
        while (FileParser_IsEOF(&parser) == 0) {
            char* key = FileParser_GetName(&parser);
            if (strcasecmp(key, str_MUSIC) == 0) {
                FileParser_AssignInt(&parser, str_MUSIC, &val);
                mAudioMixes[mNumAudioMixes].musicLevel = val;
            } else if (strcasecmp(key, str_DJ) == 0) {
                FileParser_AssignInt(&parser, str_DJ, &val);
                mAudioMixes[mNumAudioMixes].djLevel = val;
            } else if (strcasecmp(key, str_PA) == 0) {
                FileParser_AssignInt(&parser, str_PA, &val);
                mAudioMixes[mNumAudioMixes].paLevel = val;
            } else if (strcasecmp(key, str_CHARACTER) == 0) {
                FileParser_AssignInt(&parser, str_CHARACTER, &val);
                mAudioMixes[mNumAudioMixes].characterLevel = val;
            } else if (strcasecmp(key, str_BOARD) == 0) {
                FileParser_AssignInt(&parser, str_BOARD, &val);
                mAudioMixes[mNumAudioMixes].boardLevel = val;
            } else if (strcasecmp(key, str_COLLISION) == 0) {
                FileParser_AssignInt(&parser, str_COLLISION, &val);
                mAudioMixes[mNumAudioMixes].collisionLevel = val;
            } else if (strcasecmp(key, str_AMBIENT) == 0) {
                FileParser_AssignInt(&parser, str_AMBIENT, &val);
                mAudioMixes[mNumAudioMixes].ambientLevel = val;
            } else if (strcasecmp(key, str_ARCADESFX) == 0) {
                FileParser_AssignInt(&parser, str_ARCADESFX, &val);
                mAudioMixes[mNumAudioMixes].arcadeSFXLevel = val;
            } else if (strcasecmp(key, str_ARCADESPEECH) == 0) {
                FileParser_AssignInt(&parser, str_ARCADESPEECH, &val);
                mAudioMixes[mNumAudioMixes].arcadeSpeechLevel = val;
            } else if (strcasecmp(key, str_TIME_b) == 0) {
                FileParser_AssignInt(&parser, str_TIME_b, &val);
                mAudioMixes[mNumAudioMixes].time = (float)val * 0.0010000000474974513f;
            }
        }
        mNumAudioMixes++;
    }
    _$_10FileParser(&parser, 2);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_MixIntToFloat);
#ifdef SKIP_ASM
/**
 * Converts a mix value to a level: a percentage (0.01 * value), or for a negative value the current level of the mix
 * control (its final mix value while a mix is fading, else mMixLevel).
 *
 * @param i  the mix control
 * @param pct  the mix value (percent), or negative to keep the control's level
 * @return the level
 */
float cSSXAudio::MixIntToFloat(int i, int pct)
{
    if (pct >= 0) {
        return pct * 0.009999999776482582f;
    }
    if (mMixing != 0) {
        return mMixFinalValue[i];
    }
    return mMixLevel[i];
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_MixVolume);
#ifdef SKIP_ASM
extern "C" float cSSXAudio_MixIntToFloat(cSSXAudio* self, int i, int pct);
struct sAudioFade_87A8;
extern "C" void cSSXAudio_ChangeMixFinalAndStepValues(cSSXAudio* self, int i, int smooth, float target, float time);
extern float gMobyScaling;
extern float gKaoriScaling;
extern float gAerielScaling;
extern float gMacScaling;
extern float gZoeScaling;
extern float gGrommetScaling;
extern float gEliseScaling;
extern float gRocoScaling;
extern float gPsymonScaling;
extern float gDeiterScaling;

/**
 * Switches to one of the audio mix presets, at once or with a fade.
 *
 * Ignored when the preset is already current; a negative id counts as 0. The preset's levels for controls 1-4
 * and 6-10 go through MixIntToFloat (cSSXAudio_MixIntToFloat); SFX (5) is not part of a mix. A preset time of 0 applies
 * them at once, otherwise each control fades to its level (ChangeMixFinalAndStepValues, cSSXAudio_ChangeMixFinalAndStepValues).
 *
 * @param id     the mix preset, 0-24 (On Tour Parm)
 */
void cSSXAudio::MixVolume(int id)
{
    if (id < 0) {
        id = 0;
    }
    if (id == mLastMix) {
        return;
    }
    mLastMix = id;
    float musicVol = MixIntToFloat(1, mAudioMixes[id].musicLevel);
    float djVol = MixIntToFloat(2, mAudioMixes[id].djLevel);
    float paVol = MixIntToFloat(3, mAudioMixes[id].paLevel);
    float characterVol = MixIntToFloat(4, mAudioMixes[id].characterLevel);
    float boardVol = MixIntToFloat(6, mAudioMixes[id].boardLevel);
    float collisionVol = MixIntToFloat(7, mAudioMixes[id].collisionLevel);
    float ambientVol = MixIntToFloat(8, mAudioMixes[id].ambientLevel);
    float arcadeSfxVol = MixIntToFloat(9, mAudioMixes[id].arcadeSFXLevel);
    float arcadeSpeechVol = MixIntToFloat(10, mAudioMixes[id].arcadeSpeechLevel);
    float fadeTime = mAudioMixes[id].time;
    if (fadeTime == 0.0f) {
        mMixLevel[1] = musicVol;
        mMixLevel[2] = djVol;
        mMixLevel[3] = paVol;
        mMixLevel[4] = characterVol;
        mMixLevel[6] = boardVol;
        mMixLevel[7] = collisionVol;
        mMixLevel[8] = ambientVol;
        mMixLevel[9] = arcadeSfxVol;
        mMixLevel[10] = arcadeSpeechVol;
        for (int k = 0; k < 11; k++) {
            mSoundVolume[k].appliedVolume = mSoundVolume[k].duckedVolume * mMixLevel[k];
        }
        float characterOut = mSoundVolume[4].appliedVolume;
        cSSXAudio* mixOut = this;
        mixOut->mCharacterVolume[0] = characterOut * gMobyScaling;
        mixOut->mCharacterVolume[1] = characterOut * gKaoriScaling;
        mixOut->mCharacterVolume[2] = characterOut * gAerielScaling;
        mixOut->mCharacterVolume[3] = characterOut * gMacScaling;
        mixOut->mCharacterVolume[4] = characterOut * gZoeScaling;
        mixOut->mCharacterVolume[5] = characterOut * gGrommetScaling;
        mixOut->mCharacterVolume[6] = characterOut * gEliseScaling;
        mixOut->mCharacterVolume[7] = characterOut * gRocoScaling;
        mixOut->mCharacterVolume[8] = characterOut * gPsymonScaling;
        mixOut->mCharacterVolume[9] = characterOut * gDeiterScaling;
    } else {
        cSSXAudio* fader = this;
        fader->ChangeMixFinalAndStepValues(1, mAudioMixes[id].musicLevel != tAudioMix::kKeepLevel, musicVol, fadeTime);
        fader->ChangeMixFinalAndStepValues(2, mAudioMixes[id].djLevel != tAudioMix::kKeepLevel, djVol, fadeTime);
        fader->ChangeMixFinalAndStepValues(3, mAudioMixes[id].paLevel != tAudioMix::kKeepLevel, paVol, fadeTime);
        fader->ChangeMixFinalAndStepValues(4, mAudioMixes[id].characterLevel != tAudioMix::kKeepLevel, characterVol,
                                              fadeTime);
        fader->ChangeMixFinalAndStepValues(6, mAudioMixes[id].boardLevel != tAudioMix::kKeepLevel, boardVol, fadeTime);
        fader->ChangeMixFinalAndStepValues(7, mAudioMixes[id].collisionLevel != tAudioMix::kKeepLevel, collisionVol,
                                              fadeTime);
        fader->ChangeMixFinalAndStepValues(8, mAudioMixes[id].ambientLevel != tAudioMix::kKeepLevel, ambientVol,
                                              fadeTime);
        fader->ChangeMixFinalAndStepValues(9, mAudioMixes[id].arcadeSFXLevel != tAudioMix::kKeepLevel, arcadeSfxVol,
                                              fadeTime);
        fader->ChangeMixFinalAndStepValues(10, mAudioMixes[id].arcadeSpeechLevel != tAudioMix::kKeepLevel,
                                              arcadeSpeechVol, fadeTime);
        mMixing = 1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_ChangeMixFinalAndStepValues);
#ifdef SKIP_ASM

/**
 * Sets a mix control's final value and, when asked, its per-frame step to reach it in a given time (at 60 fps).
 *
 * A target equal to the current level clears the step.
 *
 * @param i  the mix control
 * @param smooth  nonzero to compute the step
 * @param target  the final level
 * @param time  the fade time in seconds
 */
void cSSXAudio::ChangeMixFinalAndStepValues(int i, int smooth, float target, float time)
{
    mMixFinalValue[i] = target;
    float cur = mMixLevel[i];
    if (target != cur) {
        if (smooth != 0) {
            mMixStep[i] = (target - cur) / time * 0.01666666753590107f;
        }
    } else {
        mMixStep[i] = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_UpdateMix);
#ifdef SKIP_ASM
extern float gMobyScaling;
extern float gKaoriScaling;
extern float gAerielScaling;
extern float gMacScaling;
extern float gZoeScaling;
extern float gGrommetScaling;
extern float gEliseScaling;
extern float gRocoScaling;
extern float gPsymonScaling;
extern float gDeiterScaling;

/**
 * Steps the mix levels toward their final values and re-applies the volumes, while a mix is fading.
 *
 * Only while mMixing is set (cleared first, set again while a control still moves). Each of the 11 controls with a step
 * moves mMixLevel by mMixStep, stopping at mMixFinalValue, and gets appliedVolume = duckedVolume * mMixLevel. Then the
 * ten character levels mCharacterVolume are the Character control's applied volume times the constants gMobyScaling ..
 * gDeiterScaling.
 */
void cSSXAudio::UpdateMix()
{
    if (mMixing == 0) return;
    mMixing = 0;
    for (int i = 0; i < 11; i++) {
        if (mMixStep[i] == 0.0f) continue;
        float mixValue = mMixLevel[i] + mMixStep[i];
        mMixLevel[i] = mixValue;
        if (mMixStep[i] < 0.0f) {
            if (mixValue <= mMixFinalValue[i]) {
                mMixLevel[i] = mMixFinalValue[i];
                mMixStep[i] = 0.0f;
            } else {
                mMixing = 1;
            }
        } else {
            if (mMixFinalValue[i] <= mixValue) {
                mMixLevel[i] = mMixFinalValue[i];
                mMixStep[i] = 0.0f;
            } else {
                mMixing = 1;
            }
        }
        mSoundVolume[i].appliedVolume = mSoundVolume[i].duckedVolume * mMixLevel[i];
    }
    cSSXAudio* mixOut = this;
    float charLevel = mixOut->mSoundVolume[4].appliedVolume;
    mixOut->mCharacterVolume[0] = charLevel * gMobyScaling;
    mixOut->mCharacterVolume[1] = charLevel * gKaoriScaling;
    mixOut->mCharacterVolume[2] = charLevel * gAerielScaling;
    mixOut->mCharacterVolume[3] = charLevel * gMacScaling;
    mixOut->mCharacterVolume[4] = charLevel * gZoeScaling;
    mixOut->mCharacterVolume[5] = charLevel * gGrommetScaling;
    mixOut->mCharacterVolume[6] = charLevel * gEliseScaling;
    mixOut->mCharacterVolume[7] = charLevel * gRocoScaling;
    mixOut->mCharacterVolume[8] = charLevel * gPsymonScaling;
    mixOut->mCharacterVolume[9] = charLevel * gDeiterScaling;
}
#endif

// Declared again in the block below; this first declaration gives the host the retail name.
void* cSSXAudio_GetCameraPos(void* self, int a1) __asm__("cSSXAudio_GetCameraPos__FPvi");

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetClosestCamera);
#ifdef SKIP_ASM
#include "fakematch.h"
#include "object/being.h"

extern "C" int cSSXAudio_GetNumViews();
void* cSSXAudio_GetCameraPos(void* self, int a1);

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline t4Vector audVu0Sub_8940(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    t4Vector r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component dot product).
static inline float audVu0Dot_8940(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__ __volatile__(
        "lqc2      $vf3, %2\n"
        "lqc2      $vf5, %3\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf5\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "qmfc2.ni  %1, $vf4\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(a), "m"(b));
    return r;
#else
    float r;
    r = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Returns the view (0 or 1) whose camera is nearer a position; 0 with fewer than two views.
 *
 * @param id  the position (t4Vector*)
 * @return the view index
 */
// PORT: second parameter is really an sAudV4_8940*; kept int to agree with cSSXAudio_GetClosestCamera1's declaration.
// FAKEMATCH: register pin `register int r FM_REG("$2")` (local-alloc gives v0 to the dot asm's block-local "=&r"
// temps before the global r; retail keeps r in v0); plain form 94.02% (unpositioned).
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
extern "C" int cSSXAudio_GetClosestCamera(cSSXAudio* self, int id)
{
    if (cSSXAudio_GetNumViews() < 2) {
        return 0;
    }
    t4Vector offset0 = audVu0Sub_8940(*(t4Vector*)cSSXAudio_GetCameraPos(self, 0), *(t4Vector*)id);
    t4Vector offset1 = audVu0Sub_8940(*(t4Vector*)cSSXAudio_GetCameraPos(self, 1), *(t4Vector*)id);
    register int nearest FM_REG("$2") = 0;
    if (!(audVu0Dot_8940(offset0, offset0) < audVu0Dot_8940(offset1, offset1))) {
        nearest = 1;
    }
    return nearest;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetClosestCamera1);
#ifdef SKIP_ASM
extern "C" int cAudioInterface_isInGame(void);
extern "C" int cSSXAudio_GetClosestCamera(cSSXAudio* self, int id);
// PORT: callers pass self, but cSSXAudio_GetNumViews's body takes no arguments (the unit declares it ()).
int cSSXAudio_GetNumViews_self(void* self) __asm__("cSSXAudio_GetNumViews");

/**
 * Returns the view a rider's sounds play on: its own view for a local human, else the view nearer its position.
 *
 * Outside the game 0; with one view 0; otherwise cSSXAudio_GetClosestCamera of the rider's position (cRider vtable slot 5).
 *
 * @param obj  the rider (cRider)
 * @return the view index
 */
int cSSXAudio::GetClosestCamera1(cRider* obj)
{
    if (cAudioInterface_isInGame() == 0) {
        return 0;
    }
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (ok) {
        return obj->mViewIndex;
    }
    if (cSSXAudio_GetNumViews_self(this) == 1) {
        return 0;
    }
    return cSSXAudio_GetClosestCamera(this, (int)obj->getPosition());
}
#endif

extern "C" cCamera* cAudioInterface_getGameView(int);

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetCameraPos__FPvi);
#ifdef SKIP_ASM
/**
 * Returns the camera position of one game view.
 *
 * cAudioInterface_getGameView returns the game view's camera; the position is its Pose.P.
 *
 * @param viewport  the view index (On Tour viewport)
 * @return pointer to the view's position (On Tour const t4Vector&)
 */
void* cSSXAudio::GetCameraPos(int viewport)
{
    return &cAudioInterface_getGameView(viewport)->Pose.P;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_ReplayMode);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int cAudioInterface_isInGame(void);
extern "C" cGame* cAudioInterface_getGame();

/**
 * Returns whether the game is playing back a replay.
 *
 * True when cAudioInterface_isInGame (in game) is set and the game's replay object (+0x28) exists with a non-zero state below 10.
 *
 * @return true during replay playback, else false
 */
bool cSSXAudio::ReplayMode()
{
    if (cAudioInterface_isInGame() != 0) {
        if ((int*)cAudioInterface_getGame()->Replay != 0) {
            int replayState = *(int*)cAudioInterface_getGame()->Replay;
            int busy = replayState != 0 && replayState < 10;
            if (busy) {
                return true;
            }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_CameraInRange);
#ifdef SKIP_ASM

void* cSSXAudio_GetCameraPos(void* self, int a1);

/**
 * Returns the first game view whose camera is within a distance of a position.
 *
 * The distance is scaled by 100 and compared squared against the VU0 dot product of (camera - @p pos) for each view
 * (cSSXAudio_GetNumViews views, positions from cSSXAudio_GetCameraPos__FPvi).
 *
 * @param pos  the world position (On Tour Pos)
 * @param radius  the distance, in units of 100 (On Tour Dist)
 * @return the view index, or -1 when no camera is in range
 */
int cSSXAudio::CameraInRange(t4Vector* pos, float radius)
{
    float rangeSq = radius * 100.0f;
    rangeSq = rangeSq * rangeSq;
    int i;
    for (i = 0; i < cSSXAudio_GetNumViews_self(this); i++) {
        t4Vector toCamera = Vec4SubNoClobberVolatile(*(t4Vector*)this->GetCameraPos(i), *pos);
        if (Vec4DotVolatile(toCamera, toCamera) < rangeSq) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_InCameraView);
#ifdef SKIP_ASM
void* cSSXAudio_GetCameraPos(void* self, int a1);

/**
 * Tells whether a position lies within a radius (in metres) of any view's camera and in front of it (z above 0).
 *
 * cSSXAudio_RiderCollision uses it.
 *
 * @param pos  the position
 * @param radius  the radius in metres (scaled by 100)
 * @return true when the position is in view
 */
// PORT: PS2-only VU0 inline asm (vector subtract).
// PORT: PS2-only VU0 inline asm (4-component dot product).
bool cSSXAudio::InCameraView(t4Vector* pos, float radius)
{
    float radiusSq = radius * 100.0f;
    radiusSq = radiusSq * radiusSq;
    int i;
    for (i = 0; i < cSSXAudio_GetNumViews_self(this); i++) {
        t4Vector offset = Vec4SubNoClobberVolatile(*(t4Vector*)this->GetCameraPos(i), *pos);
        if (Vec4DotVolatile(offset, offset) < radiusSq && 0.0f < offset.z) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetNumViews);
#ifdef SKIP_ASM
extern "C" cSSXApp* cAudioInterface_getApp();
extern "C" int cAudioInterface_getNumGameView();

/**
 * Returns the number of game views (viewports) the audio has to consider.
 *
 * When the app (cAudioInterface_getApp) has its multi-view flag at +0x84 set, returns cAudioInterface_getNumGameView's view count, else 1.
 *
 * @return the number of views
 */
extern "C" int cSSXAudio_GetNumViews()
{
    if (cAudioInterface_getApp()->Game != 0) {
        return cAudioInterface_getNumGameView();
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_InitSoundLevels);
#ifdef SKIP_ASM
extern float gSFXScaling;
extern float gMusicScaling;
extern float gCharSpchScaling;
extern float gDJSpchScaling;
extern float gPASpchScaling;
extern float gBoardScaling;
extern float gCollisionScaling;
extern float gAmbientScaling;
extern float gArcadeSFXScaling;
extern float gArcadeSpeechScaling;
extern float gMobyScaling;
extern float gKaoriScaling;
extern float gAerielScaling;
extern float gMacScaling;
extern float gZoeScaling;
extern float gGrommetScaling;
extern float gEliseScaling;
extern float gRocoScaling;
extern float gPsymonScaling;
extern float gDeiterScaling;
extern "C" void cSSXAudio_SetCurrVolume(cSSXAudio*, float, int);
extern "C" float cSSXAudio_GetCurrSetVolume(cSSXAudio* self, int a1);

/**
 * Sets the fixed level scales for the front end or the mountain and reapplies every volume control.
 *
 * eGameAudioState_FE sets all of them to 1 except one at 0.6; eGameAudioState_Mountain sets the in-game balance.
 * Each of the eleven controls is then set again to its current value (GetCurrSetVolume, SetCurrVolume).
 *
 * @param mode  eGameAudioState_FE or eGameAudioState_Mountain
 */
void cSSXAudio::InitSoundLevels(int mode)
{
    if (mode == eGameAudioState_FE) {
        gSFXScaling = 1.0f;
        gMusicScaling = 1.0f;
        gCharSpchScaling = 0.5999999642372131f;
        gDJSpchScaling = 1.0f;
        gPASpchScaling = 1.0f;
        gBoardScaling = 1.0f;
        gCollisionScaling = 1.0f;
        gAmbientScaling = 1.0f;
        gArcadeSFXScaling = 1.0f;
        gArcadeSpeechScaling = 1.0f;
        gMobyScaling = 1.0f;
        gKaoriScaling = 1.0f;
        gAerielScaling = 1.0f;
        gMacScaling = 1.0f;
        gZoeScaling = 1.0f;
        gGrommetScaling = 1.0f;
        gEliseScaling = 1.0f;
        gRocoScaling = 1.0f;
        gPsymonScaling = 1.0f;
        gDeiterScaling = 1.0f;
    } else if (mode == eGameAudioState_Mountain) {
        gSFXScaling = 0.7999999523162842f;
        gMusicScaling = 1.0f;
        gCharSpchScaling = 0.7999999523162842f;
        gDJSpchScaling = 0.550000011920929f;
        gPASpchScaling = 0.429999977350235f;
        gBoardScaling = 0.75f;
        gCollisionScaling = 0.7999999523162842f;
        gAmbientScaling = 0.5f;
        gArcadeSFXScaling = 0.75f;
        gArcadeSpeechScaling = 0.75f;
        gMobyScaling = 0.8999999761581421f;
        gKaoriScaling = 0.8999999761581421f;
        gAerielScaling = 0.8999999761581421f;
        gMacScaling = 0.8999999761581421f;
        gZoeScaling = 0.7999999523162842f;
        gGrommetScaling = 0.8499999642372131f;
        gEliseScaling = 0.8999999761581421f;
        gRocoScaling = 1.0f;
        gPsymonScaling = 1.0f;
        gDeiterScaling = 0.949999988079071f;
    }
    SetCurrVolume(GetCurrSetVolume(0), 0);
    SetCurrVolume(GetCurrSetVolume(1), 1);
    SetCurrVolume(GetCurrSetVolume(2), 2);
    SetCurrVolume(GetCurrSetVolume(3), 3);
    SetCurrVolume(GetCurrSetVolume(4), 4);
    SetCurrVolume(GetCurrSetVolume(5), 5);
    SetCurrVolume(GetCurrSetVolume(6), 6);
    SetCurrVolume(GetCurrSetVolume(7), 7);
    SetCurrVolume(GetCurrSetVolume(8), 8);
    SetCurrVolume(GetCurrSetVolume(9), 9);
    SetCurrVolume(GetCurrSetVolume(10), 10);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_SetPreset);
#ifdef SKIP_ASM
// PORT: cSSXAudio_SetCurrVolume's real parameter order is (self, int, float); the unit declares (self, float, int).
void cSSXAudio_SetCurrVolume_if(void*, int, float) __asm__("cSSXAudio_SetCurrVolume");

/**
 * Applies a sound preset: stores it in mPreset and sets the ten volume controls and the arcade sounds for it.
 *
 * kSOUNDPRESET_All sets controls 1..10 to 10/11 with arcade on; kSOUNDPRESET_NoSpeech silences speech (2, 3, 4, 9,
 * 10); kSOUNDPRESET_NoMusic silences the music (1); kSOUNDPRESET_EffectsOnly keeps only the effects (5..8);
 * kSOUNDPRESET_MusicOnly keeps only the music; kSOUNDPRESET_Silent silences all; the last two turn the arcade sounds
 * off (cSSXAudio_SetArcadeSFX).
 *
 * @param mode  the preset (eSoundPreset)
 */
void cSSXAudio::SetPreset(int mode)
{
    mPreset = mode;
    switch (mode) {
    case kSOUNDPRESET_All:
        cSSXAudio_SetCurrVolume_if(this, 1, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 5, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 2, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 3, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 4, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 6, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 7, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 8, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 9, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 10, 0.9090909361839294f);
        SetArcadeSFX(1);
        break;
    case kSOUNDPRESET_NoSpeech:
        cSSXAudio_SetCurrVolume_if(this, 1, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 5, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 2, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 3, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 4, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 6, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 7, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 8, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 9, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 10, 0.0f);
        SetArcadeSFX(1);
        break;
    case kSOUNDPRESET_NoMusic:
        cSSXAudio_SetCurrVolume_if(this, 1, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 5, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 2, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 3, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 4, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 6, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 7, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 8, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 9, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 10, 0.9090909361839294f);
        SetArcadeSFX(1);
        break;
    case kSOUNDPRESET_EffectsOnly:
        cSSXAudio_SetCurrVolume_if(this, 1, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 5, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 2, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 3, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 4, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 6, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 7, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 8, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 9, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 10, 0.0f);
        SetArcadeSFX(1);
        break;
    case kSOUNDPRESET_MusicOnly:
        cSSXAudio_SetCurrVolume_if(this, 1, 0.9090909361839294f);
        cSSXAudio_SetCurrVolume_if(this, 5, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 2, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 3, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 4, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 6, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 7, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 8, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 9, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 10, 0.0f);
        SetArcadeSFX(0);
        break;
    case kSOUNDPRESET_Silent:
        cSSXAudio_SetCurrVolume_if(this, 1, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 5, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 2, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 3, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 4, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 6, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 7, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 8, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 9, 0.0f);
        cSSXAudio_SetCurrVolume_if(this, 10, 0.0f);
        SetArcadeSFX(0);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_PrevPreset);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_SetPreset(cSSXAudio* self, int mode);

/**
 * Steps to the previous sound preset (wrapping kSOUNDPRESET_All to kSOUNDPRESET_Silent) and applies it
 * (cSSXAudio_SetPreset).
 */
void cSSXAudio::PrevPreset()
{
    int cur = mPreset;
    if (cur == kSOUNDPRESET_All) {
        mPreset = kSOUNDPRESET_Silent;
    } else {
        mPreset = cur - 1;
    }
    SetPreset(mPreset);
}
#endif
//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_NextPreset);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_SetPreset(cSSXAudio* self, int mode);

/**
 * Steps to the next sound preset (wrapping kSOUNDPRESET_Silent to kSOUNDPRESET_All) and applies it
 * (cSSXAudio_SetPreset).
 */
void cSSXAudio::NextPreset()
{
    int n = mPreset + 1;
    mPreset = n;
    if (n == kSOUNDPRESET_Num) {
        mPreset = kSOUNDPRESET_All;
    }
    SetPreset(mPreset);
}
#endif
//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_DelayMonitorTriggers);
#ifdef SKIP_ASM
/**
 * Registers a 250 ms callback (cSSXAudio_HandleDelayMonitorTriggers) with the bank monitor through
 * cMonitor_MONITOR_Create.
 *
 * cMonitor_MONITOR_Create is probably MONITOR_Create; this probably holds back the monitor triggers for that time.
 */
void cSSXAudio::DelayMonitorTriggers()
{
    static_cast<cBankMonitor*>(this)->MONITOR_Create(250,
        static_cast<tMonitorCallback>(&cSSXAudio::HandleDelayMonitorTriggers), 0, 0, 0, 0, 0);
}
#endif
//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_HandleDelayMonitorTriggers);
#ifdef SKIP_ASM
extern "C" void cWorldTriggerManager_MonitorTriggers(cWorldTriggerManager* self, int enable, int delay);

/**
 * Monitor callback: re-enables the world triggers (cWorldTriggerManager_MonitorTriggers(gWorldTriggerManager, 1, 0)); returns 1.
 *
 * cSSXAudio_DelayMonitorTriggers installs it as a 250 ms monitor.
 *
 * @return 1
 */
int cSSXAudio::HandleDelayMonitorTriggers(cMonitorInstance*)
{
    cWorldTriggerManager_MonitorTriggers(gWorldTriggerManager, 1, 0);
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_ReadPlayListNames);
#ifdef SKIP_ASM
extern "C" int BXFILE_exists(char* name);
extern "C" void __10FileParserPCci(void* self, char* name, int size);
extern "C" char* FileParser_FindNextSection(void* self);
extern "C" void _$_10FileParser(void* self, int flags);
extern "C" char* strcpy(char* dst, const char* src);
extern char* str_x_H;

/**
 * Reads the play-list names: up to 20 section names of data/config/playlist.inf into the table, counted in
 * mNumPlayLists (0 when the file is missing).
 *
 * The cSSXAudio constructor calls it.
 */
void cSSXAudio::ReadPlayListNames()
{
    if (BXFILE_exists(str_x_H) != 0) {
        char parser[2064];
        __10FileParserPCci(parser, str_x_H, 0x100);
        mNumPlayLists = 0;
        while (mNumPlayLists < 20) {
            char* section = FileParser_FindNextSection(parser);
            if (section == 0) {
                break;
            }
            strcpy(mPlayListName[mNumPlayLists], section);
            mNumPlayLists = mNumPlayLists + 1;
        }
        _$_10FileParser(parser, 2);
        return;
    }
    mNumPlayLists = 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_SelectPlayList);
#ifdef SKIP_ASM
extern "C" void __10FileParserPCci(void* self, char* name, int size);
extern "C" void _$_10FileParser(void* self, int flags);
extern "C" int FileParser_FindPartialSection(void* self, const char* section);
extern "C" void FileParser_SkipSectionNames(void* self);
extern "C" int FileParser_IsEOF(void* self);
extern "C" char* FileParser_GetName(void* self);
extern "C" void FileParser_AssignString(void* self, const char* key, char* out);
extern "C" int strcasecmp(const char* a, const char* b);
extern "C" int strcmp(const void* a, const void* b);
extern "C" void cMusicSys_ClearActiveSongs(void* self);
extern "C" void cMusicSys_AddActiveSongByName(void* self, const char* name);
void func_002B4060(void* self);
extern char* str_x_H;
extern char str_SONG[];

/**
 * Selects a play list by name: loads its SONG entries into the music system and records its index.
 *
 * Clears the music system's song list (cMusicSys_ClearActiveSongs), reads the section of data/config/playlist.inf that matches
 * @p name and adds each SONG (cMusicSys_AddActiveSongByName), sets mPlayListIndex to the index of @p name in the play-list table (20
 * when absent), finishes the list (func_002B4060) and copies MusicSys.mActiveMap into +0x518. The constructor and the
 * debug menu call it.
 *
 * @param name  the play list (section) name
 */
void cSSXAudio::SelectPlayList(const char* name)
{
    char parser[2064];
    char buf[0x40];
    cMusicSys_ClearActiveSongs((char*)static_cast<cMusicSys*>(this));
    __10FileParserPCci(parser, str_x_H, 0x100);
    if (FileParser_FindPartialSection(parser, name) != 0) {
        FileParser_SkipSectionNames(parser);
        while (FileParser_IsEOF(parser) == 0) {
            char* key = FileParser_GetName(parser);
            if (strcasecmp(str_SONG, key) == 0) {
                FileParser_AssignString(parser, str_SONG, buf);
                cMusicSys_AddActiveSongByName((char*)static_cast<cMusicSys*>(this), buf);
            }
        }
    }
    mPlayListIndex = 20;
    for (int i = 0; i < 20; i++) {
        if (strcmp(mPlayListName[i], name) == 0) {
            mPlayListIndex = i;
            break;
        }
    }
    func_002B4060((char*)static_cast<cMusicSys*>(this));
    mDefaultActiveMap = mActiveMap;
    _$_10FileParser(parser, 2);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_HandleUserChunk);
#ifdef SKIP_ASM
// PORT: cSSXAudio_HandleStreamChunk is defined (void*) but this caller passes (system, msg).
void cSSXAudio_HandleStreamChunk_2(void* self, void* msg) __asm__("cSSXAudio_HandleStreamChunk__FPv");

/**
 * Sound-driver user-data callback: passes a stream header's chunk (type kSNDUSERDATA_StreamHeader) to the audio system
 * (cSSXAudio_HandleStreamChunk on gSSXAudio).
 *
 * @param msg  the user chunk (SNDUSERDATACBINFO; its first word is the type)
 */
extern "C" void cSSXAudio_HandleUserChunk(void* msg)
{
    if (*(int*)msg == kSNDUSERDATA_StreamHeader) {
        cSSXAudio_HandleStreamChunk_2((char*)gSSXAudio, msg);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_HandleStreamChunk__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: handles a stream user-data chunk passed on by cSSXAudio_HandleUserChunk.
 */
void cSSXAudio::HandleStreamChunk()
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_ApplyRMSData);
#ifdef SKIP_ASM
extern "C" int cSSXAudio_GetLastSpeechVolumeID(void* self, int a1);
extern "C" void cSSXAudio_DuckByRMS(cSSXAudio* self, float v);


/**
 * Ducks the music to the loudness (RMS) data of the current stream, if it has valid RMS data.
 *
 * Every second frame it reads the RMS byte for the current time and picks a target level. When the speech volume class
 * (cSSXAudio_GetLastSpeechVolumeID) is keVolumeControl_DJ a value of 30 or more gives level 0; otherwise the level is 1. The level goes
 * to DuckByRMS (cSSXAudio_DuckByRMS) right away. The ramp branch only runs if something else sets the step counter
 * negative.
 *
 */
void cSSXAudio::ApplyRMSData()
{
    cSSXAudio* audio = this;
    if (audio->mValidRMSData != 0) {
        int frame = audio->mRMSFrameTick;
        if (frame == (frame / 2) * 2) {
            audio->mRMSStepFrame = 0;
            audio->mRMSCurValue = audio->mRMSFinalValue;
            int idx = (int)((float)(frame * audio->mRMSDataFrameRate) / cAppMan_TheAppMan->FrameRate);
            if (idx < audio->mRMSSize) {
                int val = (signed char)audio->mRMSData[idx];
                if (val > 0) {
                    int lowThreshold, midThreshold, highThreshold;
                    float vb, va;
                    switch (cSSXAudio_GetLastSpeechVolumeID(((char*)this), 0)) {
                    case keVolumeControl_DJ:
                        lowThreshold = 0;
                        midThreshold = 0;
                        highThreshold = 30;
                        vb = 1.0f;
                        va = 0.0f;
                        break;
                    case keVolumeControl_PA:
                        va = 1.0f;
                        lowThreshold = 30;
                        midThreshold = 40;
                        highThreshold = 50;
                        vb = 1.0f;
                        break;
                    default:
                        va = 1.0f;
                        lowThreshold = 30;
                        midThreshold = 40;
                        highThreshold = 50;
                        vb = 1.0f;
                        break;
                    }
                    if (val < lowThreshold)
                        audio->mRMSFinalValue = 1.0f;
                    else if (val < midThreshold)
                        audio->mRMSFinalValue = vb;
                    else if (val < highThreshold)
                        audio->mRMSFinalValue = vb;
                    else
                        audio->mRMSFinalValue = va;
                } else {
                    audio->mRMSFinalValue = 1.0f;
                }
            } else {
                audio->mValidRMSData = 0;
                audio->mRMSFinalValue = 1.0f;
            }
            audio->mRMSStepValue = audio->mRMSFinalValue - audio->mRMSCurValue;
        }
        (audio->mRMSFrameTick)++;
    }
    int stepFrame = audio->mRMSStepFrame;
    if (stepFrame <= 0) {
        if (stepFrame == 0) {
            DuckByRMS(audio->mRMSFinalValue);
            (audio->mRMSStepFrame)++;
        } else {
            audio->mRMSCurValue = audio->mRMSCurValue + audio->mRMSStepValue;
            DuckByRMS(audio->mRMSCurValue);
            (audio->mRMSStepFrame)++;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_DuckByRMS);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_DuckVolume(cSSXAudio* self, int a1, float a2, float a3);

/**
 * Ducks the music by the stream's RMS level: when the level differs from mLastRMSDuckLevel, cSSXAudio_DuckVolume(1,
 * level, 0) and record it.
 *
 * @param duckLevel  the duck level
 */
void cSSXAudio::DuckByRMS(float duckLevel)
{
    if (mLastRMSDuckLevel != duckLevel) {
        DuckVolume(1, duckLevel, 0.0f);
        mLastRMSDuckLevel = duckLevel;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_CancelRMSData);
#ifdef SKIP_ASM
/**
 * Cancels the RMS ducking data: mValidRMSData = 0, the final value back to 1.0, the step frame 0 and the step 1.0 -
 * mRMSCurValue.
 *
 * The retail image has no call or data reference to it.
 *
 */
void cSSXAudio::CancelRMSData()
{
    mValidRMSData = 0;
    mRMSFinalValue = 1.0f;
    mRMSStepFrame = 0;
    mRMSStepValue = (float) (1.0f - (mRMSCurValue));
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_UpdateAudioWorldPainter);
#ifdef SKIP_ASM
extern "C" int cSSXAudio_IsMusicRadioMode(void* self);
extern "C" void func_0028D988(void* self, void* rider, const void* obj);
extern "C" int cSSXAudio_NeedWPAmbience(cSSXAudio* self);
extern "C" void cSSXAudio_ReactToWPAmbienceEvent(cSSXAudio* self, cRider* rider, tWPInGameData* obj);
extern "C" void cSSXAudio_ReactToWPMixEvent(cSSXAudio* self, cRider* rider, tWPInGameData* obj);


/**
 * Applies the world painter's audio data under a player rider: mix changes and ambience.
 *
 * Only the two players (mViewIndex below 2) count. The painter queries for that player are evaluated
 * at the rider's x/y. When cSSXAudio_IsMusicRadioMode allows it, two results go to func_0028D988 and to ReactToWPMixEvent.
 * When ambience is needed, a third result goes to ReactToWPAmbienceEvent (cSSXAudio_ReactToWPAmbienceEvent).
 *
 * @param rider  the rider (On Tour cRider*)
 */
void cSSXAudio::UpdateAudioWorldPainter(cRider* rider)
{
    unsigned int idx = (unsigned int)rider->mViewIndex;
    if (idx >= 2) return;
    t4Vector pos;
    {
        pos = *rider->getPosition();
    }
    if (cSSXAudio_IsMusicRadioMode(this) != 0) {
        float k = -99999.0f;
        tWorldPainterQuery* musicQuery = mpMusicTriggerQuery[idx];
        func_0028D988(this, rider, musicQuery->queryPosition(pos.x, pos.y, k));
        tWorldPainterQuery* mixQuery = mpMixQuery[idx];
        ReactToWPMixEvent(rider, (tWPInGameData*)mixQuery->queryPosition(pos.x, pos.y, k));
    }
    if (NeedWPAmbience() != 0) {
        tWorldPainterQuery* ambienceQuery = mpAmbienceQuery[idx];
        ReactToWPAmbienceEvent(rider,
                                         (tWPInGameData*)ambienceQuery->queryPosition(pos.x, pos.y, -99999.0f));
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_NeedWPAmbience);
#ifdef SKIP_ASM
/**
 * Tells whether the world painter's ambience should play: in the radio mode kRADIOMODE_MOUNTAIN (mRadioModeID).
 *
 * @return true when it is needed, otherwise false
 */
bool cSSXAudio::NeedWPAmbience()
{
    return mRadioModeID == kRADIOMODE_MOUNTAIN;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_ReactToWPAmbienceEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void cSSXAudio_StartLocationMusic(void* self, int a1, int a2, int a3, int a4);
extern "C" int cMusicSys_GetSongTag(void* monitor);
// cSSXAudio_GetFocusRider returns a rider pointer here (the unit declares it int).
void* cSSXAudio_GetFocusRider_p(void* self, int which) __asm__("cSSXAudio_GetFocusRider");


/**
 * Reacts to a world-painter music event for the focus rider: switches the song or the music track.
 *
 * Only for the focus rider (cSSXAudio_GetFocusRider(self, -1)) and with data. The id from the data's vtable slot 4: -1
 * nothing; 0x1F the peak-1 ambience (cSSXAudio_StartLocationMusic(.., kPEAKBIT_Peak1, ..)) unless the song tag is already
 * kSONGTAG_Peak1Amb; 0x20 the peak-2 ambience likewise; 33 nothing; any other id goes to the music system's vtable slot
 * 4 (set track). cSSXAudio_UpdateAudioWorldPainter calls it.
 *
 * @param rider  the rider
 * @param obj  the world-painter data (tWPInGameData)
 */
void cSSXAudio::ReactToWPAmbienceEvent(cRider* rider, tWPInGameData* obj)
{
    if (((void*)rider) != cSSXAudio_GetFocusRider_p(this, -1)) return;
    if (((void*)obj) == 0) return;
    int id = obj->BankID();
    if (id == -1) return;
    if (id == 0x1F) {
        if (cMusicSys_GetSongTag((char*)static_cast<cMusicSys*>(this)) != kSONGTAG_Peak1Amb) {
            cSSXAudio_StartLocationMusic(this, 0, 0, kPEAKBIT_Peak1, 0);
        }
    } else if (id == 0x20) {
        if (cMusicSys_GetSongTag((char*)static_cast<cMusicSys*>(this)) != kSONGTAG_Peak2Amb) {
            cSSXAudio_StartLocationMusic(this, 0, 0, kPEAKBIT_Peak2, 0);
        }
    } else if (id != 33) {
        SetMusicState(id);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_RiderCreated__FPv);
#ifdef SKIP_ASM
/**
 * Notification that a rider was created; does nothing.
 *
 * Called from cRider_cRider. On Tour's version takes the rider (cRider* pRider) and is empty too.
 */
void cSSXAudio::RiderCreated()
{
}
#endif

extern "C" void* cSSXAudio_StopRiderSound(void* self);

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_RiderDeleted__FPv);
#ifdef SKIP_ASM
/**
 * Stops a rider's sounds when the rider is destroyed: cSSXAudio_StopRiderSound with the rider passed on in $a1.
 *
 * _$_6cRider calls it.
 *
 * @return the result of cSSXAudio_StopRiderSound (unused)
 */
void* cSSXAudio::RiderDeleted()
{
    return cSSXAudio_StopRiderSound(this);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_PlayAniTag);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_BindingsOff(void* a0, void* a1);
extern "C" void cSSXAudio_BindingsOn(void* a0, void* a1);
extern "C" void cSSXAudio_UndoBindings(void* a0, void* a1);

/**
 * Plays an animation's sound tag: kANITAG_BindingsOff cSSXAudio_BindingsOff, kANITAG_BindingsOn cSSXAudio_BindingsOn,
 * kANITAG_UndoBindings cSSXAudio_UndoBindings.
 *
 * @param rider  the rider
 * @param type  the tag (patch)
 */
void cSSXAudio::PlayAniTag(cRider* rider, int type)
{
    if (type == kANITAG_BindingsOff) {
        cSSXAudio_BindingsOff(this, rider);
    } else if (type == kANITAG_BindingsOn) {
        cSSXAudio_BindingsOn(this, rider);
    } else if (type == kANITAG_UndoBindings) {
        cSSXAudio_UndoBindings(this, rider);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_PauseAudio);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_PauseSFX(void* self);
extern "C" void cMusicSys_PauseSong(void*);

/**
 * Pauses the sound effects (PauseSFX) and the stream part at +0x118, unless the audio is already paused.
 */
void cSSXAudio::PauseAudio()
{
    if (mAudioPaused == 0) {
        cSSXAudio_PauseSFX(this);
        cMusicSys_PauseSong((char*)static_cast<cMusicSys*>(this));
        mAudioPaused = 1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_ResumeAudio);
#ifdef SKIP_ASM
extern "C" void cMusicSys_ResumeSong(void*);
extern "C" void cSSXAudio_ResumeSFX(void*);
extern "C" void cSpeechSys_PurgeInstance(void*, int);
extern "C" void cSSXAudio_ClearPendingLines(void*);

/**
 * Resumes paused audio: the music (cMusicSys_ResumeSong) and the effects (cSSXAudio_ResumeSFX), clearing mAudioPaused.
 *
 * When mStopSpeechOnResume is set it also stops speech instance 0 (cSpeechSys_PurgeInstance), clears the pending speech flags
 * (cSSXAudio_ClearPendingLines) and mStopSpeechOnResume. cSSXAudio_Update, cSSXAudio_FrontEndLoad, cSSXAudio_InGameDeInit and a game
 * state call it.
 */
void cSSXAudio::ResumeAudio()
{
    if (mAudioPaused != 0) {
        cMusicSys_ResumeSong((char*)static_cast<cMusicSys*>(this));
        cSSXAudio_ResumeSFX(this);
        mAudioPaused = 0;
        if (mStopSpeechOnResume != 0) {
            cSpeechSys_PurgeInstance((char*)static_cast<cSpeechSys*>(this), 0);
            cSSXAudio_ClearPendingLines(this);
            mStopSpeechOnResume = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetCharacterLevel);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBEStatInterface_getStatLevel(void* iface, int id);

/**
 * Returns a rider's character level from its stat level: below 4 gives 0, below 8 gives 1, else 2.
 *
 * The stat level comes from cBEStatInterface_getStatLevel (BE interface 3) for the rider's AI index. cSSXAudio_UpdateMusicRamp and
 * func_0028F108 use it.
 *
 * @param src  the rider (cRider)
 * @return 0, 1 or 2
 */
int cSSXAudio::GetCharacterLevel(cRider* src)
{
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 3);
    int n = cBEStatInterface_getStatLevel(iface, src->getAIIndex());
    if (n < 4) {
        return 0;
    }
    if (n < 8) {
        return 1;
    }
    return 2;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_ReactToWPMixEvent);
#ifdef SKIP_ASM
extern "C" cRider* cSSXAudio_GetFocusRider(cSSXAudio* self, int which);
extern "C" void cSSXAudio_MixVolume(cSSXAudio* self, int id);

/**
 * Applies the mix preset from a world-painter result, when it is for the listening rider.
 *
 * The preset is the value that virtual slot 3 of @p obj returns. Nothing happens unless @p rider is the rider
 * cSSXAudio_GetFocusRider(self, -1) returns, and @p obj is set.
 *
 * @param rider  the rider (On Tour pRider)
 * @param obj  the painter data at the rider's position (On Tour const tWPInGameData*), or 0
 */
void cSSXAudio::ReactToWPMixEvent(cRider* rider, tWPInGameData* obj)
{
    if (rider == GetFocusRider(-1) && ((void*)obj) != 0) {
        MixVolume(obj->MixPreset());
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_BEAudioModeToAudioMode);
#ifdef SKIP_ASM
/**
 * Converts the options' sound mode to the sound driver's mode: 0 gives 1, 1 gives 2, 2 gives 0, 3 gives 3.
 *
 * cSSXApp_initload uses it.
 *
 * @param beMode  the options' sound mode
 * @return the driver mode (eSOUNDDEF_MODE)
 */
int cSSXAudio::BEAudioModeToAudioMode(unsigned char beMode)
{
    int result = 1;
    switch (beMode) {
    case 0:
        break;
    case 1:
        result = 2;
        break;
    case 2:
        result = 0;
        break;
    case 3:
        result = 3;
        break;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_AudioModeToBEAudioMode);
#ifdef SKIP_ASM
/**
 * Converts the sound driver's mode to the options' sound mode: keSOUNDDEF_MODE_STEREO gives 0,
 * keSOUNDDEF_MODE_DOLBYSURROUND 1, keSOUNDDEF_MODE_MONO 2 and 3 gives 3.
 *
 * @param audioMode  the driver mode (eSOUNDDEF_MODE)
 * @return the options' sound mode
 */
int cSSXAudio::AudioModeToBEAudioMode(int audioMode)
{
    int result = 0;
    switch (audioMode) {
    case keSOUNDDEF_MODE_STEREO:
        break;
    case keSOUNDDEF_MODE_DOLBYSURROUND:
        result = 1;
        break;
    case keSOUNDDEF_MODE_MONO:
        result = 2;
        break;
    case 3:
        result = 3;
        break;
    }
    return result;
}
#endif

extern "C" void* cSSXAudio_AudioModeToBEAudioMode(cSSXAudio*, int);

//99.29%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetCurrentSoundMode__FPv);
#ifdef SKIP_ASM
/**
 * Returns the current sound mode for the options: cSSXAudio_AudioModeToBEAudioMode of mAudioMode.
 *
 * cFEStateOptionsSound_updateWidget uses it.
 *
 * @return the options' sound mode
 */
int cSSXAudio::GetCurrentSoundMode()
{
    return AudioModeToBEAudioMode(mAudioMode);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_PlayIntroMovieWithDJ__FPv);
#ifdef SKIP_ASM
/**
 * Returns mPlayIntroMovieWithDJ and clears it (a one-shot flag; the constructor sets it).
 *
 * cRealFE_update reads it.
 *
 * @return the previous flag
 */
int cSSXAudio::PlayIntroMovieWithDJ()
{
    int old = mPlayIntroMovieWithDJ;
    mPlayIntroMovieWithDJ = 0;
    return old;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cAsyncSys_DoCancel);
#ifdef SKIP_ASM
extern "C" int ASYNCFILE_cancel(int h);
extern "C" int ASYNCFILE_release(int h, int a, int b);
extern "C" void cAsyncSys_ASYNCSYS_StartLoad(void* self);


/**
 * Cancels the current asynchronous bank load, optionally the whole queue, then starts the next one.
 *
 * Pops the front entries of the four request queues (user handle, slot, kind, flags). While a load is busy, kinds 0..2
 * cancel and release the async file and report the end through the object's vtable slot 5 (state 1 when the cancel
 * succeeded, else 2, with the slot's file name), clearing the busy flag. With @p flush set the queues are emptied.
 * Finally cAsyncSys_ASYNCSYS_StartLoad. cAsyncSys_ASYNCSYS_Cancel, cAsyncSys_ASYNCSYS_CancelCurrent,
 * cAsyncSys_ASYNCSYS_CancelAll, cAsyncSys_ASYNCSYS_DeInit, cAsyncSys_ASYNCSYS_Update and cSSXAudio_InGamePurge call it.
 *
 * @param flush  nonzero to cancel every queued request too
 */
void cAsyncSys::DoCancel(int flush)
{
    cAsyncSys* asyncSys = this;
    int id = -1;
    {
        cCircBuffer* queue = &asyncSys->mUserHandle;
        if (asyncSys->mUserHandle.Head != asyncSys->mUserHandle.Tail) {
            int frontValue = queue->Array[queue->Tail];
            if (++asyncSys->mUserHandle.Tail >= asyncSys->mUserHandle.ArraySize)
                asyncSys->mUserHandle.Tail = 0;
            id = frontValue;
        }
    }
    int slot;
    {
        cCircBuffer* queue = &asyncSys->mFilenameIndex;
        if (asyncSys->mFilenameIndex.Head == asyncSys->mFilenameIndex.Tail) {
            slot = -1;
        } else {
            int frontValue = queue->Array[queue->Tail];
            if (++asyncSys->mFilenameIndex.Tail >= asyncSys->mFilenameIndex.ArraySize)
                asyncSys->mFilenameIndex.Tail = 0;
            slot = frontValue;
        }
    }
    int kind;
    {
        cCircBuffer* queue = &asyncSys->mMemType;
        if (asyncSys->mMemType.Head == asyncSys->mMemType.Tail) {
            kind = -1;
        } else {
            int frontValue = queue->Array[queue->Tail];
            if (++asyncSys->mMemType.Tail >= asyncSys->mMemType.ArraySize)
                asyncSys->mMemType.Tail = 0;
            kind = frontValue;
        }
    }
    {
        cCircBuffer* queue = &asyncSys->mMainMemFlags;
        if (asyncSys->mMainMemFlags.Head != asyncSys->mMainMemFlags.Tail) {
            int frontValue = queue->Array[queue->Tail];
            if (++asyncSys->mMainMemFlags.Tail >= asyncSys->mMainMemFlags.ArraySize)
                asyncSys->mMainMemFlags.Tail = 0;
        }
    }
    if (asyncSys->mBusy) {
        switch (kind) {
        case keSoundMemLocation_Dynamic:
        case keSoundMemLocation_Sound: {
            int cancelResult = ASYNCFILE_cancel(asyncSys->mHandle);
            ASYNCFILE_release(asyncSys->mHandle, 0, 0);
            asyncSys->ASYNCSYS_OnEndAsyncLoad(id, -1,
                                              cancelResult == kASYNCFILE_Ok ? keAsyncSysEndState_Cancelled
                                                                            : keAsyncSysEndState_Error,
                                              asyncSys->mFilename[slot], 0, 0);
            asyncSys->mBusy = 0;
            break;
        }
        case keSoundMemLocation_Main: {
            int cancelResult = ASYNCFILE_cancel(asyncSys->mHandle);
            ASYNCFILE_release(asyncSys->mHandle, 0, 0);
            asyncSys->ASYNCSYS_OnEndAsyncLoad(id, -1,
                                              cancelResult == kASYNCFILE_Ok ? keAsyncSysEndState_Cancelled
                                                                            : keAsyncSysEndState_Error,
                                              asyncSys->mFilename[slot], 0, 0);
            asyncSys->mBusy = 0;
            break;
        }
        }
    }
    if (flush) {
        asyncSys->mUserHandle.Tail = asyncSys->mUserHandle.Head;
        asyncSys->mFilenameIndex.Tail = asyncSys->mFilenameIndex.Head;
        asyncSys->mMemType.Tail = asyncSys->mMemType.Head;
        asyncSys->mMainMemFlags.Tail = asyncSys->mMainMemFlags.Head;
    }
    cAsyncSys_ASYNCSYS_StartLoad(this);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cAsyncSys_cAsyncSys);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern char cAsyncSys_vtbl[];
extern char str_CircFIFOBuff[];
extern void* gpAsyncSys;

#if RETAIL_VTABLES
/**
 * Constructs the asynchronous sound-bank loader.
 *
 * Creates four circular FIFOs of 6 entries (each a 0x18-byte "CircFIFOBuff" buffer at +0x190, +0x1A0, +0x1B0, +0x1C0
 * with zeroed read/write indices), clears the other counters, installs the vtable cAsyncSys_vtbl at +0x1D4 and stores
 * itself in gpAsyncSys.
 *
 * @return this
 */
extern "C" void* cAsyncSys_cAsyncSys(cAsyncSys* self)
{
    self->mUserHandle.ArraySize = 6;
    self->mBusy = 0;
    self->mFileIndex = 0;
    self->mUserHandle.Head = 0;
    self->mUserHandle.Tail = 0;
    VPTR_OF(cAsyncSys, self) = (void**)cAsyncSys_vtbl;
    self->mUserHandle.Array = (int*)operator_new_tag(0x18, str_CircFIFOBuff, 0, 0);
    self->mFilenameIndex.ArraySize = 6;
    self->mFilenameIndex.Head = 0;
    self->mFilenameIndex.Tail = 0;
    self->mFilenameIndex.Array = (int*)operator_new_tag(0x18, str_CircFIFOBuff, 0, 0);
    self->mMemType.ArraySize = 6;
    self->mMemType.Head = 0;
    self->mMemType.Tail = 0;
    self->mMemType.Array = (int*)operator_new_tag(0x18, str_CircFIFOBuff, 0, 0);
    self->mMainMemFlags.ArraySize = 6;
    self->mMainMemFlags.Head = 0;
    self->mMainMemFlags.Tail = 0;
    self->mMainMemFlags.Array = (int*)operator_new_tag(0x18, str_CircFIFOBuff, 0, 0);
    self->mpBuffer = 0;
    self->mBufferSize = 0;
    gpAsyncSys = ((void*)self);
    return ((void*)self);
}
#else
/**
 * Constructs the asynchronous sound-bank loader.
 *
 * Creates four circular FIFOs of 6 entries (each a 0x18-byte "CircFIFOBuff" buffer, with zeroed read/write
 * indices), clears the other counters and stores itself in gpAsyncSys.
 */
cAsyncSys::cAsyncSys()
{
    mUserHandle.ArraySize = 6;
    mBusy = 0;
    mFileIndex = 0;
    mUserHandle.Head = 0;
    mUserHandle.Tail = 0;
    mUserHandle.Array = (int*)operator_new_tag(0x18, str_CircFIFOBuff, 0, 0);
    mFilenameIndex.ArraySize = 6;
    mFilenameIndex.Head = 0;
    mFilenameIndex.Tail = 0;
    mFilenameIndex.Array = (int*)operator_new_tag(0x18, str_CircFIFOBuff, 0, 0);
    mMemType.ArraySize = 6;
    mMemType.Head = 0;
    mMemType.Tail = 0;
    mMemType.Array = (int*)operator_new_tag(0x18, str_CircFIFOBuff, 0, 0);
    mMainMemFlags.ArraySize = 6;
    mMainMemFlags.Head = 0;
    mMainMemFlags.Tail = 0;
    mMainMemFlags.Array = (int*)operator_new_tag(0x18, str_CircFIFOBuff, 0, 0);
    mpBuffer = 0;
    mBufferSize = 0;
    gpAsyncSys = this;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", _$_9cAsyncSys);
#ifdef SKIP_ASM
void cMemMan_free(void*);
extern void* gpAsyncSys;

/**
 * Destroys the asynchronous sound-bank loader.
 *
 * Calls ASYNCSYS_DeInit, clears the singleton gpAsyncSys and frees the FIFO buffers at +0x1C0, +0x1B0, +0x1A0 and
 * +0x190 (the delete when bit 0 of the in-charge flags is set is g++'s).
 */
cAsyncSys::~cAsyncSys()
{
    ASYNCSYS_DeInit();
    gpAsyncSys = 0;
    if (mMainMemFlags.Array != 0) {
        cMemMan_free(mMainMemFlags.Array);
    }
    if (mMemType.Array != 0) {
        cMemMan_free(mMemType.Array);
    }
    if (mFilenameIndex.Array != 0) {
        cMemMan_free(mFilenameIndex.Array);
    }
    if (mUserHandle.Array != 0) {
        cMemMan_free(mUserHandle.Array);
    }
}
#endif

