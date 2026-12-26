#ifndef SOUND_SONGINSTANCE_H
#define SOUND_SONGINSTANCE_H
#pragma interface

// cSongConfiguration and cSongInstance: cMusicSys's per-song data (sound/musicsys.h). cMusicSys's ctor reads one
// cSongConfiguration per section of data/config/music.inf into cMusicSys::mSongConfig[]; the playing song is a
// cSongInstance (cMusicSys::mSongInstance) that streams the song's interactive-music data ("Pathfinder") and its loop
// overlay. EA source d:/ssx/code/source/sound/musicsys.cpp (preview strings "SongInstance", "PathfinderStream",
// "PathfinderOverlay", "cSongConfiguration", "mSongConfigurations[mNumSongs]->mNumBankData < MUSIC_MAXLOOPFILES";
// preview vtable _vt$18cSongConfiguration). Retail methods: sound/musicsys unit 0x2B1A98..0x2B2850, just before
// cMusicSys's. On Tour has no music system: no [O] evidence.
// Sizes [R]: cMusicSys ctor cMusicSys_cMusicSys: cSongConfiguration::cSongConfiguration(cMemMan_alloc(0xAC, "cSongConfiguration"));
// cSongInstance::Create: cSongInstance::cSongInstance(cMemMan_alloc(0xC4, "SongInstance"), ...).
//
// cSongConfiguration is a real C++ class (`#pragma interface`; the equate binds g++'s _vt$18cSongConfiguration to
// cSongConfiguration_vtbl). Evidence tags:
//   [R] constructors cSongConfiguration::cSongConfiguration / cSongInstance::cSongInstance, destructors
//       _$_18cSongConfiguration / cSongInstance::~cSongInstance, the music.inf keys
//       cMusicSys's ctor parses into each cSongConfiguration (member names follow the key; EA's own names unknown);
//   [P] the preview's assert strings;
//   [U] how the retail methods use the field. Names marked "(our name)" describe that use; the rest are unk_.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"          // __builtin_delete (the destructor's delete)
#include "sound/bankmonitor.h"
#include "bx/memory.h"

// cSongConfiguration (0xAC): one music.inf song section. vptr last (g++ 2.95: after the data).
struct cSongConfiguration {
    char mPathData[0x20];    // 0x00 [R] music.inf PATHDATA (strcpy); [U] cSongInstance ctor loads "<song path><PATHDATA>" as the MPF file (cMusicSys::LoadMPFFile)
    char mMusData[0x20];     // 0x20 [R] music.inf MUSDATA; [U] cSongInstance::Update opens it as the main stream (0x11000001)
    int mNumBankData;        // 0x40 [P] "mSongConfigurations[mNumSongs]->mNumBankData < MUSIC_MAXLOOPFILES"; [R] ctor 0, LOOPDATA ++; [U] > 0 opens / closes the overlay stream (cSongInstance::Update, dtor cSongInstance::~cSongInstance); cSongInstance::GetRandomLoopBank % it
    char mBankData[1][0x20]; // 0x44 [P] MUSIC_MAXLOOPFILES = 1 (ctor's init loop runs once); [R] music.inf LOOPDATA; [U] cSongInstance::Update opens it as the overlay stream (0x11000002)
    int mBeatsPerMeasure;    // 0x64 [R] music.inf BeatsPerMeasure (ctor 4); [U] cSongInstance::GetBarLength
    int mMeasuresPerBar;     // 0x68 [R] music.inf MeasuresPerBar (ctor 2); [U] cSongInstance::GetBarLength
    int mPhrasesPerBank;     // 0x6C [R] music.inf PhrasesPerBank (ctor 4); [U] cSongInstance::GetRandomPhraseStart
    int mBeatsPerPhrase;     // 0x70 [R] music.inf BeatsPerPhrase (ctor 8)
    int mPhraseAlign;        // 0x74 [R] music.inf PhraseAlign (ctor 16); [U] cSongInstance::GetRandomPhraseStart
    int mDelayCount;         // 0x78 [R] music.inf DelayCount (ctor 0)
    int mDelayFeedback;      // 0x7C [R] music.inf DelayFeedback (ctor 90)
    int mDelayTime;          // 0x80 [R] music.inf DelayTime (ctor 100)
    int mDelayLevel;         // 0x84 [R] music.inf DelayLevel (ctor 50)
    int mPathlevel;          // 0x88 [R] music.inf Pathlevel (ctor 100); [U] cSongInstance ctor / cSongInstance::Update scale the volume by it / 100
    int mAsynclevel;         // 0x8C [R] music.inf Asynclevel (ctor 100)
    float mBPM;              // 0x90 [R] music.inf BPM (AssignFloat; ctor 120.0f); [U] cSongInstance::GetBeatLength: 60000 / mBPM ms per beat
    int mDuckToLoops;        // 0x94 [R] music.inf DUCKTOLOOPS (ctor 1)
    int mSedValue;           // 0x98 [R] music.inf SEDVALUE (ctor -1)
    int mLowPass;            // 0x9C [R] music.inf LOWPASS (ctor 0xFFFF); [U] cSongInstance::Update -> cSongInstance::SetLowPass (low-pass cutoff, 0..0xFFFF)
    int mPreview;            // 0xA0 [R] music.inf PREVIEW (ctor -1)
    int mSongBig;            // 0xA4 [R] music.inf SONGBIG (ctor 1); [U] cSongInstance ctor: 1 = "audio/music.big", else "audio/music2.big"
    // mSongBig for a song in "audio/music.big" (name ours); [U] the cSongInstance ctor opens "audio/music2.big"
    // otherwise.
    enum { kMusicBig = 1 };
    enum { MUSIC_MAXLOOPFILES = 1 };
    //   the vptr 0xA8 [R] cSongConfiguration_vtbl (_vt$18cSongConfiguration: slot 1 = the dtor)

    cSongConfiguration();
    virtual ~cSongConfiguration();  // 1 (_$_18cSongConfiguration)
};

// cSongInstance (0xC4): the playing song (cMusicSys::mSongInstance). No vtable.
struct cBankManager;
struct cBankMonitor;
struct cMusicSys;


struct cSongInstance {
    cSongConfiguration* mpConfig; // 0x00 (our name) [R] ctor arg 3; [U] every method reads the song's settings through it
    SNDPLAYOPTS mPlayOpts;        // 0x04 (our name) [R] ctor copies the current cSndPlayOpts level (mCurrent[mInst], sdl/sdr); [U] cSongInstance::Update passes &mPlayOpts to the stream opens
    int mHandle;                   // 0x1C [P] assert "mHandle == -1" (musicsys.cpp:295, this+0x1C); [R] ctor -1; [U] cSongInstance::Update: main stream handle (PATH_openVoice(0x11000001, ...))
    int mOverlayHandle;           // 0x20 (our name) [U] cSongInstance::Update: overlay stream handle
                                  //      (PATH_openVoice(0x11000002, ...))
    void* mpPathfinderStream;     // 0x24 (our name, after the tag) [R] ctor operator new(0x37000, "PathfinderStream");
                                  //      dtor cMemMan_free; [U] main stream buffer
    void* mpPathfinderOverlay;    // 0x28 (our name, after the tag) [R] ctor operator new(PATH_getPlayerMemSize(1, 0),
                                  //      "PathfinderOverlay"); dtor cMemMan_free; [U] overlay stream buffer (0x6A400)
    int mStreamsOpen;             // 0x2C (our name) [R] ctor 0; [U] cSongInstance::Update sets 1 once the streams are open;
                                  //      cSongInstance::SendMusicEvent tests it
    int mPendingEvent;            // 0x30 (our name) [R] ctor -1; [U] cSongInstance::SendMusicEvent parks a music event here until
                                  //      the streams open; cSongInstance::Update applies and resets it
    // mPendingEvent with no music event parked (name ours). [R] ctor -1; [U] cSongInstance::SendMusicEvent parks one only while it is
    // -1, cSongInstance::Update sends a parked one and stores -1 again.
    enum { kNoPendingEvent = -1 };
    int mBankIndex;               // 0x34 (our name) [R] ctor arg 7; [U] a cBankManager bank index: cSongInstance::IsLoopBankReady checks
                                  //      BANK_Used / BANK_Handle of it, the dtor unloads it
                                  //      (cAsyncSys::ASYNCSYS_Cancel)
    int mLoopBankState;           // 0x38 (our name) [R] ctor 0; [U] cMusicSys::LoadRandomLoopBank 1 when it starts loading a loop bank;
                                  //      cMusicSys::StartOverlay 2 once it hands the loaded bank to the overlay stream
    float* mpVolumeControl;       // 0x3C (our name) [R] ctor arg 6; [U] cSongInstance::Update: optional volume control
                                  //      (*mpVolumeControl scales the volume)
    signed char mBaseVolume;      // 0x40 (our name) [R] ctor arg 5 (sb); [U] cSongInstance::Update lb: the base volume
    char unk_41[0x3];             // 0x41 padding
    int mLowPassCutoff;           // 0x44 (our name) [R] ctor = the play options' low-pass cutoff (SNDPLAYOPTS
                                  //      lowpasscutoff); [U] cSongInstance::SetLowPass caches the cutoff it set
    int mFadingOut;               // 0x48 (our name) [R] ctor 0; [U] cSongInstance::FadeOut 1 (fade out started); cSongInstance::Update
                                  //      stops updating the volume then
    int mOverlayArmed;            // 0x4C (our name) [R] ctor 0; [U] cMusicSys::ArmOverlay / cMusicSys::StartOverlay set it when the
                                  //      overlay's loop-bank callback is armed, cMusicSys::ClearOverlayArmed clears it; cSongInstance::IsLoopBankReady:
                                  //      0 = check the bank first
    int mOverlayRequested;        // 0x50 (our name) [R] ctor 0; [U] cMusicSys::RequestOverlay sets it; cMusicSys::UpdateSong then starts
                                  //      the overlay (cMusicSys::StartOverlay)
    int mVolumeEnabled;           // 0x54 (our name) [R] ctor 1; [U] cMusicSys::SetVolumeEnabled sets it; cSongInstance::Update /
                                  //      cSongInstance::SetOverlayLevel apply the volume and level only while set
    int mSongTag;                 // 0x58 (our name) [R] ctor -1; [U] cMusicSys::SetSongTag sets the eSongTag, cMusicSys::GetSongTag
                                  //      returns it
    int mHoldEvents;              // 0x5C (our name) [R] ctor 0; [U] cMusicSys::SetHoldEvents sets it; cSongInstance::SendMusicEvent: when set,
                                  //      only a forced call applies
    char mPath[0x64];             // 0x60 (our name) [R] ctor sprintf("%s%s%s", "data/", "audio/music.big" or "audio/music2.big", name); [U] cSongInstance::Update prefixes the stream file names with it

    // Methods bound to their retail symbols by asm labels.
    void Pause();
    void Resume();
    void SendMusicEvent(int musicEvent, int force);
    void SetLowPass(int lowPass);
    void SetVolume(int volume);
    void SetPlayPosition(int position) __asm__("func_002B2140");
    void Update(int force);
    void SetOverlayLevel(signed char levelPercent);
    void FadeOut(float fadeSeconds);
    int GetStreamHandle();
    int GetRandomLoopBank();
    int GetRandomPhraseStart();
    int GetStreamStatus(void* out);
    void GetRequestStatus(void* requestStatus);
    float GetPlayPosition();
    float GetTimeToEnd();
    float GetBeatLength();
    float GetBarLength();
    float GetTimeToNextBeat();
    int GetCurrentBeat();
    bool IsLoopBankReady(cBankManager* other);
    int GetDuckToLoops();
    int GetSedValue();
    void ApplyDelay(cMusicSys* music);

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    ~cSongInstance();
    static void operator delete(void* p) { operator_delete((int*)p); }
    cSongInstance(const char* basePath, const char* sectionName, cSongConfiguration* config, cBankMonitor* playOpts,
                  char baseVol, float* volControl, int bankIndex, int syncLoad);
    static cSongInstance* Create(const char* basePath, const char* sectionName, cSongConfiguration* config,
                                 cBankMonitor* playOpts, char baseVol, float* volControl, int bankIndex, int syncLoad);
    int GetPathStatus();
};

CHECK_OFFSET(cSongConfiguration, mPathData, 0x00);
CHECK_OFFSET(cSongConfiguration, mMusData, 0x20);
CHECK_OFFSET(cSongConfiguration, mNumBankData, 0x40);
CHECK_OFFSET(cSongConfiguration, mBankData, 0x44);
CHECK_OFFSET(cSongConfiguration, mBeatsPerMeasure, 0x64);
CHECK_OFFSET(cSongConfiguration, mMeasuresPerBar, 0x68);
CHECK_OFFSET(cSongConfiguration, mPhrasesPerBank, 0x6C);
CHECK_OFFSET(cSongConfiguration, mBeatsPerPhrase, 0x70);
CHECK_OFFSET(cSongConfiguration, mPhraseAlign, 0x74);
CHECK_OFFSET(cSongConfiguration, mDelayCount, 0x78);
CHECK_OFFSET(cSongConfiguration, mDelayFeedback, 0x7C);
CHECK_OFFSET(cSongConfiguration, mDelayTime, 0x80);
CHECK_OFFSET(cSongConfiguration, mDelayLevel, 0x84);
CHECK_OFFSET(cSongConfiguration, mPathlevel, 0x88);
CHECK_OFFSET(cSongConfiguration, mAsynclevel, 0x8C);
CHECK_OFFSET(cSongConfiguration, mBPM, 0x90);
CHECK_OFFSET(cSongConfiguration, mDuckToLoops, 0x94);
CHECK_OFFSET(cSongConfiguration, mSedValue, 0x98);
CHECK_OFFSET(cSongConfiguration, mLowPass, 0x9C);
CHECK_OFFSET(cSongConfiguration, mPreview, 0xA0);
CHECK_OFFSET(cSongConfiguration, mSongBig, 0xA4);
CHECK_SIZE(cSongConfiguration, 0xAC);
RETAIL_VTABLE_ALIAS("_vt$18cSongConfiguration", "cSongConfiguration_vtbl")
CHECK_OFFSET(cSongInstance, mpConfig, 0x00);
CHECK_OFFSET(cSongInstance, mPlayOpts, 0x04);
CHECK_OFFSET(cSongInstance, mHandle, 0x1C);
CHECK_OFFSET(cSongInstance, mOverlayHandle, 0x20);
CHECK_OFFSET(cSongInstance, mpPathfinderStream, 0x24);
CHECK_OFFSET(cSongInstance, mpPathfinderOverlay, 0x28);
CHECK_OFFSET(cSongInstance, mStreamsOpen, 0x2C);
CHECK_OFFSET(cSongInstance, mPendingEvent, 0x30);
CHECK_OFFSET(cSongInstance, mBankIndex, 0x34);
CHECK_OFFSET(cSongInstance, mLoopBankState, 0x38);
CHECK_OFFSET(cSongInstance, mpVolumeControl, 0x3C);
CHECK_OFFSET(cSongInstance, mBaseVolume, 0x40);
CHECK_OFFSET(cSongInstance, unk_41, 0x41);
CHECK_OFFSET(cSongInstance, mLowPassCutoff, 0x44);
CHECK_OFFSET(cSongInstance, mFadingOut, 0x48);
CHECK_OFFSET(cSongInstance, mOverlayArmed, 0x4C);
CHECK_OFFSET(cSongInstance, mOverlayRequested, 0x50);
CHECK_OFFSET(cSongInstance, mVolumeEnabled, 0x54);
CHECK_OFFSET(cSongInstance, mSongTag, 0x58);
CHECK_OFFSET(cSongInstance, mHoldEvents, 0x5C);
CHECK_OFFSET(cSongInstance, mPath, 0x60);
CHECK_SIZE(cSongInstance, 0xC4);

#endif /* SOUND_SONGINSTANCE_H */
