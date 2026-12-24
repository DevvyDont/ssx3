#include "common.h"
#include "minmax.h"
#include "ealib/snd.h"
#include "ealib/hlafile.h"
#include "vtable.h"
#include "pc_hook.h"
#include "sound/ssxaudio.h"
#include "sound/songinstance.h"
#include "sound/soundsys.h"
#include "sound/fileparser.h"   // host build: cMusicSys's constructor reads music.inf with a FileParser
#include "ai/rider.h"           // host build: cSpeechSys::ApplyRequest reads the request's rider
#include "sound/ps2soundman.h"
#include "sound/bankmonitor.h"
#include "sound/pathfinderplat.h"
#include "sound/musicsys.h"
#include "sound/streamsys.h"
#include "sound/bankmanager.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/pathlib.h"
#include "fe/ovstate.h"
#include "libc.h"

#ifdef SKIP_ASM
extern "C" void* cSoundSys_cSoundSys(cSoundSys* self, int a);
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
struct sSndVtSlot {
    short delta;
    short index;
    void* fn;
};

// One entry of cSndPlayOpts' option stack (mCurrent[], 0x18 bytes); byte 0 seeds mBaseVol.
struct sSndOptsRec {
    signed char vol;
    char pad1[3];
    int f4[5];
};

tPathPlayer* pathxSND_getPlayer(int slot);
extern "C" void _$_10FileParser(void* parser, int flags);
extern "C" void* cBankManager_cBankManager(void* self, int embedded, int count, int heap);
extern "C" void* cStreamSys_cStreamSys(void* self, int inchrg, int banks, int count, int heap);
// The shared virtual bases of a cSpeechSys or cMusicSys as their hand-written constructors reach them (g++ 2.95's
// layout): the virtual-base pointer to cStreamSys at +0x0, cStreamSys's to cBankManager at +0x0 of it, and the
// cBankMonitor base's to cSoundSys at +0x1D8 of the cBankManager.
#define SND_STREAMSYS(sys) (*(cStreamSys**)(sys))
#define SND_BANKMANAGER(sys) (*(cBankManager**)SND_STREAMSYS(sys))
#define SND_SOUNDSYS(sys) (*(cSoundSys**)((char*)SND_BANKMANAGER(sys) + 0x1D8))
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_OpenStream);
#ifdef SKIP_ASM
/**
 * Opens cStreamSys stream 2 with the given play options and memory; returns cStreamSys_STREAM_GetHandle's value for it.
 *
 * Pushes a play-option level on the shared cBankManager's cBankMonitor (the OPTS_Open sequence: copy mDefault, reset
 * the per-level arrays, delays 100/0/90/50, mMapToMaxVol 127, mCloseOnEnd 1), overwrites the new level with *entry,
 * creates the stream (cStreamSys_STREAM_CreateInstance1(stream system, 2, 0, mem, size, n, m)) and pops the level.
 *
 * @param entry  the play options (SNDPLAYOPTS) for the stream
 * @param n  the maximum queued requests
 * @param maxChunks  the maximum packet-player chunks
 * @param mem  the stream's memory
 * @param size  its size
 * @return cStreamSys_STREAM_GetHandle(stream system, 2)
 */
int cMusicSys::OpenStream(SNDPLAYOPTS* entry, int n, int maxChunks, char* mem, int size)
{
    cBankManager& mg = *gMusicSys;
    cBankMonitor& st = mg;
    mg.mInst++;
    st.mCurrent[mg.mInst] = mg.mDefault;
    mg.mPosition[mg.mInst] = 0;
    st.mPosStatic[mg.mInst] = 0;
    st.mBaseVol[mg.mInst] = st.mCurrent[mg.mInst].vol;
    st.mVolControl[mg.mInst] = 0;
#if RETAIL_VTABLES
    memset((char*)&st + mg.mInst * 8 + 0x40, 0, 8);
#else
    memset(&st.mCallback[mg.mInst], 0, sizeof(tSndCallback));
#endif /* RETAIL_VTABLES */
    st.mPtr[mg.mInst] = 0;
    st.mViewport[mg.mInst] = 0;
    st.mVanish[mg.mInst] = 0;
    st.mRadius[mg.mInst] = 0;
    st.mDelay[mg.mInst].mCount = 0;
    st.mDelay[mg.mInst].mTime = 100;
    st.mDelay[mg.mInst].mFeedback = 90;
    st.mDelay[mg.mInst].mLevel = 50;
    st.mExternalVol[mg.mInst] = 0;
    st.mTwoPlayerPan[mg.mInst] = 0;
    st.mTwoPlayerSide[mg.mInst] = 0;
    st.mMapToMaxVol[mg.mInst] = 127;
    st.mCloseOnEnd[mg.mInst] = 1;
    {
        cBankManager& bankManager = *gMusicSys;
        // through a pointer to the entry: retail adds base first (mCurrent[i] = *entry puts the index first)
        SNDPLAYOPTS* level = &bankManager.mCurrent[bankManager.mInst];
        *level = *entry;
    }
    cStreamSys& musicStreams = *gMusicSys;
    musicStreams.STREAM_CreateInstance1(2, 0, mem, size, n, maxChunks);
    gMusicSys->mInst--;
    return gMusicSys->STREAM_GetHandle(2);
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_PurgeStream);
#ifdef SKIP_ASM
/**
 * Purges cStreamSys stream 2 (cStreamSys_STREAM_Purge on gMusicSys's stream system).
 */
void cMusicSys::PurgeStream() {
    gMusicSys->STREAM_Purge(2);
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongConfiguration_cSongConfiguration);
#ifdef SKIP_ASM
extern unsigned char str_empty_j[];

struct cSongConfiguration_cSongConfiguration_sElem20 {
    unsigned char b;
    char pad[0x1F];
};

/**
 * Constructs a song configuration with the music.inf defaults.
 *
 * Sets the defaults a music.inf section can override: no bank data, 4 beats per
 * measure, 2 measures per bar, 4 phrases per bank, 8 beats per phrase, phrase align 16, delay count 0 / feedback 90 /
 * time 100 / level 50, path and async levels 100, 120 BPM, duck to loops on, mSedValue and mPreview -1, mLowPass
 * 0xFFFF, mSongBig 1, and empties the path strings (first byte of str_empty_j).
 */
cSongConfiguration::cSongConfiguration()
{
    mNumBankData = 0;
    mBeatsPerMeasure = 4;
    mMeasuresPerBar = 2;
    mPhrasesPerBank = 4;
    mBeatsPerPhrase = 8;
    mPhraseAlign = 0x10;
    mDelayCount = 0;
    mDelayFeedback = 90;
    mDelayTime = 100;
    mDelayLevel = 50;
    mPathlevel = 100;
    mAsynclevel = 100;
    mBPM = 120.0f;
    mDuckToLoops = 1;
    mSedValue = -1;
    mLowPass = 0xFFFF;
    mPreview = -1;
    mSongBig = 1;
    mPathData[0] = str_empty_j[0];
    mMusData[0] = str_empty_j[0];
    cSongConfiguration_cSongConfiguration_sElem20* bankData =
        (cSongConfiguration_cSongConfiguration_sElem20*)&mBankData;
    for (int i = 0; i >= 0; i--, bankData++) {
        bankData->b = str_empty_j[0];
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", _$_18cSongConfiguration);
#ifdef SKIP_ASM
/**
 * Destroys a cSongConfiguration: nothing of its own to release (it is freed when the destructor is called to delete
 * it).
 *
 * Virtual slot 1 of _vt$18cSongConfiguration; cMusicSys's destructor deletes each song's configuration.
 */
cSongConfiguration::~cSongConfiguration()
{
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_Create);
#ifdef SKIP_ASM
extern "C" void* cSongInstance_cSongInstance(void* mem, int a0, int a1, int a2, int a3, char a4, int a5, int a6, int a7);

/**
 * Allocates and constructs a cSongInstance: cMemMan_alloc(0xC4, "SongInstance") + cSongInstance_cSongInstance.
 *
 * Called by cMusicSys_StartSong with cMusicSys's mBasePath first: the first parameter is the base path, not the song name (a1
 * is the music.inf section name).
 *
 * @param songName  the music base path (cMusicSys::mBasePath)
 * @param sectionName  the song's section name
 * @param config  the song's cSongConfiguration
 * @param playOpts  the cBankMonitor play options (cSndPlayOpts part)
 * @param baseVol  the base volume
 * @param volControl  an optional volume control, or 0
 * @param bankIndex  the cBankManager bank used for the loop overlay
 * @param syncLoad  nonzero to load and open the streams at once
 * @return the new cSongInstance
 */
void* cSongInstance::Create(int songName, int sectionName, int config, int playOpts, char baseVol, int volControl,
                            int bankIndex, int syncLoad)
{
    return cSongInstance_cSongInstance(cMemMan_alloc(196, "SongInstance", 0, 0), songName, sectionName, config,
                                       playOpts, baseVol, volControl, bankIndex, syncLoad);
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_cSongInstance);
#ifdef SKIP_ASM
extern "C" void cMusicSys_LoadMPFFile(cMusicSys* self, void* name, int sync);
extern "C" void cSongInstance_Update(cSongInstance*, int);

// The constructor's view of the play options (SNDPLAYOPTS, ealib/snd.h): vol and lowpasscutoff are On Tour's [O]
// member names at the same offsets.
struct sBankEntry_1C50 {
    unsigned char vol;              // 0x0
    char pad1[0x13];
    unsigned short lowpasscutoff;   // 0x14
    short pad16;
};

struct sBankDef_1C50 {
    char pad00[0x1C];
    volatile int cur;           // 0x1C
    sBankEntry_1C50* entries;   // 0x20
    char pad24[0x14];
    int* vols;                  // 0x38
};

// The constructor's view of the cSongInstance it builds; the fields carry the class's member names at the same offsets
// (include/sound/songinstance.h has the evidence for each).
struct sBankMon_1C50 {
    cSongConfiguration* mpConfig;   // 0x0
    sBankEntry_1C50 mPlayOpts;      // 0x4
    int mHandle;                    // 0x1C
    int mOverlayHandle;             // 0x20
    void* mpPathfinderStream;       // 0x24
    void* mpPathfinderOverlay;      // 0x28
    int mStreamsOpen;               // 0x2C
    int mPendingEvent;              // 0x30
    int mBankIndex;                 // 0x34
    int mLoopBankState;             // 0x38
    int mpVolumeControl;            // 0x3C (a float* in the class)
    char mBaseVolume;               // 0x40
    int mLowPassCutoff;             // 0x44
    int mFadingOut;                 // 0x48
    int mOverlayArmed;              // 0x4C
    int mOverlayRequested;          // 0x50
    int mVolumeEnabled;             // 0x54
    int mSongTag;                   // 0x58
    int mHoldEvents;                // 0x5C
    char mPath[0x40];               // 0x60
};

#define BM_MIN_1C50(a, b) ((a) < (b) ? (a) : (b))
#define BM_MAX_1C50(a, b) ((a) >= (b) ? (a) : (b))

static inline sBankEntry_1C50* bankCur_1C50(sBankDef_1C50* d)
{
    return &d->entries[d->cur];
}

// PORT: callers declare the first parameter as void*; the body takes the typed object (bound by asm label)
extern "C" void* cSongInstance_cSongInstance_body(sBankMon_1C50* self, int a0, int a1, int a2, int a3, char a4, int a5, int a6, int a7) __asm__("cSongInstance_cSongInstance");

/**
 * Constructs a cSongInstance (0xC4): the playing song's streams, buffers and settings.
 *
 * Initialises the fields (mHandle/mPendingEvent/mSongTag -1, mVolumeEnabled 1, others 0), stores the bank index
 * (mBankIndex), volume control (mpVolumeControl), base volume (mBaseVolume) and the current play options' low-pass
 * cutoff (mLowPassCutoff), and allocates the 0x37000-byte "PathfinderStream" and the PATH_getPlayerMemSize(1, 0)-byte
 * "PathfinderOverlay" buffers. Scales mBaseVol[mInst] by the song's mPathlevel / 100 (clamped 0..127) into the play
 * level's vol and copies that level into mPlayOpts.
 *
 * mPath becomes "data/" + "audio/music.big" (mSongBig 1) or "audio/music2.big" + a0. Loads the MPF file
 * "<mPath><mPathData>" (cMusicSys_LoadMPFFile) and, with a7 set, opens the streams at once (cSongInstance_Update with force). Note a1
 * is not used.
 *
 * @param basePath  the music base path
 * @param sectionName  the song's section name (not used)
 * @param songConfig  the song's cSongConfiguration
 * @param playOpts  the cBankMonitor play options (cSndPlayOpts part)
 * @param baseVol  the base volume
 * @param volControl  an optional volume control, or 0
 * @param bankIndex  the cBankManager bank index for the overlay
 * @param syncLoad  nonzero to load synchronously and open the streams
 * @return self
 */
extern "C" void* cSongInstance_cSongInstance_body(sBankMon_1C50* self, int basePath, int sectionName, int songConfig, int playOpts, char baseVol, int volControl, int bankIndex, int syncLoad)
{
    cSongConfiguration* snd = (cSongConfiguration*)songConfig;
    sBankDef_1C50* def = (sBankDef_1C50*)playOpts;
    self->mHandle = -1;
    self->mpPathfinderStream = 0;
    self->mpPathfinderOverlay = 0;
    self->mStreamsOpen = 0;
    self->mPendingEvent = -1;
    self->mLoopBankState = 0;
    self->mBankIndex = bankIndex;
    self->mpVolumeControl = volControl;
    self->mBaseVolume = baseVol;
    self->mFadingOut = 0;
    self->mOverlayArmed = 0;
    self->mOverlayRequested = 0;
    self->mVolumeEnabled = 1;
    self->mSongTag = -1;
    self->mHoldEvents = 0;
    self->mLowPassCutoff = bankCur_1C50(def)->lowpasscutoff;
    self->mpPathfinderStream = operator_new(0x37000, "PathfinderStream", 0, 0);
    self->mpPathfinderOverlay = operator_new(PATH_getPlayerMemSize(1, 0), "PathfinderOverlay", 0, 0);
    float scale = (float)snd->mPathlevel * 0.01f;
    def->vols[def->cur] = (int)BM_MAX_1C50(BM_MIN_1C50((float)def->vols[def->cur] * scale, 127.0f), 0.0f);
    def->entries[def->cur].vol = BM_MAX_1C50(BM_MIN_1C50(def->vols[def->cur], 127), 0);
    if (snd->mSongBig == cSongConfiguration::kMusicBig) {
        sprintf(self->mPath, "%s%s%s", "data/", "audio/music.big", basePath);
    } else {
        sprintf(self->mPath, "%s%s%s", "data/", "audio/music2.big", basePath);
    }
    PC_HOOK(music_song_path, self->mPath, snd); // PC: a pack song's folder (pc/packmusic.cpp)
    self->mpConfig = snd;
    self->mPlayOpts = *bankCur_1C50(def);
    char buf[0x100];
    sprintf(buf, "%s%s", self->mPath, snd->mPathData);
    gMusicSys->LoadMPFFile(buf, syncLoad);
    if (syncLoad != 0) {
        ((cSongInstance*)self)->Update(1);
    }
    return self;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", _$_13cSongInstance);
#ifdef SKIP_ASM
/**
 * Destroys a cSongInstance: cancels its overlay bank load, closes its Pathfinder streams and frees its buffers.
 *
 * Cancels the async load of bank mBankIndex (cAsyncSys_ASYNCSYS_Cancel), closes the main path stream (PATH_closeVoice
 * with 0x11000001) and, when the song has loop banks (mNumBankData > 0), the overlay (0x11000002), and frees the stream
 * and overlay buffers (mpPathfinderStream, mpPathfinderOverlay). Called with 3 by cMusicSys_StopSong and the cMusicSys
 * destructor.
 */
cSongInstance::~cSongInstance()
{
    gMusicSys->ASYNCSYS_Cancel(mBankIndex);
    PATH_closeVoice(0x11000001);
    if (mpConfig->mNumBankData > 0) {
        PATH_closeVoice(0x11000002);
    }
    if (mpPathfinderStream != 0) {
        cMemMan_free(mpPathfinderStream);
    }
    if (mpPathfinderOverlay != 0) {
        cMemMan_free(mpPathfinderOverlay);
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_Pause);
#ifdef SKIP_ASM
extern "C" int cSongInstance_GetStreamHandle(cSongInstance* self);

/**
 * Pauses a song: sets its main stream's pitch multiplier to 0 and pauses the overlay (PATH_setPaused(.., 1)).
 *
 * The pitch change runs inside the critical section and only when the stream has a handle (cSongInstance_GetStreamHandle).
 */
void cSongInstance::Pause()
{
    SNDSYS_entercritical();
    int handle = GetStreamHandle();
    if (handle >= 0) {
        SNDSTRM_pitchmult(handle, 0);
    }
    SNDSYS_leavecritical();
    PATH_setPaused(0x11000002, 1);
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_Resume);
#ifdef SKIP_ASM
/**
 * Resumes a song paused by cSongInstance_Pause: pitch multiplier 0x1000 and PATH_setPaused(0x11000002, 0).
 */
void cSongInstance::Resume()
{
    SNDSYS_entercritical();
    int handle = GetStreamHandle();
    if (handle >= 0) {
        SNDSTRM_pitchmult(handle, 0x1000);
    }
    SNDSYS_leavecritical();
    PATH_setPaused(0x11000002, 0);
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_SendMusicEvent);
#ifdef SKIP_ASM
extern "C" void PATH_postEvent(int id, short v);

/**
 * Sends a music event to the song's Pathfinder players (PATH_postEvent(-1, v)), or parks it until they open.
 *
 * Does nothing while mHoldEvents is set unless force is. Without open streams (mStreamsOpen 0) the event is kept in
 * mPendingEvent (only when none is parked yet); cSongInstance_Update sends it with force after opening them. Reached from
 * cMusicSys's slot 3 (cMusicSys_SendMusicEvent).
 *
 * @param musicEvent  the music event (the cMusicSys state code)
 * @param force  nonzero to send even while mHoldEvents is set
 */
void cSongInstance::SendMusicEvent(int musicEvent, int force)
{
    if (mHoldEvents != 0 && force == 0) {
        return;
    }
    if (mStreamsOpen != 0) {
        PATH_postEvent(-1, musicEvent);
    } else if (mPendingEvent == cSongInstance::kNoPendingEvent) {
        mPendingEvent = musicEvent;
    }
}
#endif

extern "C" int PATH_setVolume(unsigned int mask, int val);

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_SetVolume);
#ifdef SKIP_ASM
/**
 * Sets the volume of the main path stream (0x11000001) with PATH_setVolume. cMusicSys_SetVolume calls it with a
 * volume such as 127.
 *
 * @param volume  the volume (0..0x7F)
 */
void cSongInstance::SetVolume(int volume)
{
    PATH_setVolume(0x11000001U, volume);
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", func_002B2140);
#ifdef SKIP_ASM
/**
 * Sets the play position of the main path stream (0x11000001) with PATH_setVoicePosition (name ours). Called by
 * func_002B3C60 (cMusicSys::SetPlayPosition).
 *
 * @param position  the new position
 */
void cSongInstance::SetPlayPosition(int position)
{
    PATH_setVoicePosition(0x11000001, position);
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_SetLowPass);
#ifdef SKIP_ASM
/**
 * Sets the low-pass cutoff of the song's main stream (SNDSTRM_setLowPass), clamped to 0..0xFFFF, when it changed.
 *
 * The cutoff is cached in mLowPassCutoff (only when the stream has a handle) and applied inside the critical section.
 *
 * @param lowPass  the cutoff
 */
void cSongInstance::SetLowPass(int lowPass)
{
    if (lowPass > 0xFFFF) {
        lowPass = 0xFFFF;
    }
    if (lowPass < 0) {
        lowPass = 0;
    }
    if (lowPass != mLowPassCutoff) {
        SNDSYS_entercritical();
        int streamHandle = GetStreamHandle();
        if (streamHandle >= 0) {
            mLowPassCutoff = lowPass;
            SNDSTRM_setLowPass(streamHandle, lowPass);
        }
        SNDSYS_leavecritical();
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_Update);
#ifdef SKIP_ASM
extern "C" bool cMusicSys_IsMPFLoaded(cMusicSys* self, int force);


/**
 * Updates a song: opens its Pathfinder streams once the MPF file is loaded, then keeps the low-pass and volume set.
 *
 * While the streams are closed (mStreamsOpen 0) it waits for the MPF load (cMusicSys_IsMPFLoaded, unless force), sets
 * mStreamsOpen, passes cMusicSys::mMPFFile to Pathfinder (func_003D2350) and opens the main path stream
 * "<mPath><mMusData>" (func_003D25F0(0x11000001, .., 500, &mPlayOpts, 2, 150, mpPathfinderStream, 0x37000)) and, with
 * loop banks, the overlay "<mPath><mBankData[0]>" (0x11000002, 10 requests, the 0x6A400-byte mpPathfinderOverlay
 * buffer); a parked event (mPendingEvent) is then sent with force (cSongInstance_SendMusicEvent).
 *
 * Once open it applies the song's mLowPass (cSongInstance_SetLowPass) and, unless fading out (mFadingOut) or mVolumeEnabled is 0,
 * sets the stream volume (SNDSTRM_setVolume) to base volume (mBaseVolume) x mPathlevel / 100 x the volume control
 * (mpVolumeControl, when set) x gMusicScaling, clamped to 0..127. Called by the constructor with force and by
 * cMusicSys_UpdateSong.
 *
 * @param mon  the cSongInstance
 * @param force  nonzero to open the streams without waiting for the async MPF load
 */
void cSongInstance::Update(int force)
{
    if (mStreamsOpen == 0)
    {
        if (gMusicSys->IsMPFLoaded(force) == 0)
            return;
        mStreamsOpen = 1;
        func_003D2350(gMusicSys->GetMPFFile());
        char buf[256];
        sprintf(buf, "%s%s", mPath, mpConfig->mMusData);
        mHandle = func_003D25F0(0x11000001, buf, 500, &mPlayOpts, 2, 150, mpPathfinderStream, 0x37000);
        if (mpConfig->mNumBankData > 0)
        {
            sprintf(buf, "%s%s", mPath, mpConfig->mBankData[0]);
            mOverlayHandle = func_003D25F0(0x11000002, buf, 10, &mPlayOpts, 1, 0, mpPathfinderOverlay,
                    0x6A400);
        }
        if (mPendingEvent != cSongInstance::kNoPendingEvent)
        {
            SendMusicEvent(mPendingEvent, 1);
            mPendingEvent = cSongInstance::kNoPendingEvent;
        }
        return;
    }
    SetLowPass(mpConfig->mLowPass);
    if (mFadingOut != 0)
        return;
    if (mVolumeEnabled == 0)
        return;
    float volume;
    float* volumeControl = mpVolumeControl;
    if (volumeControl)
        volume = (float)mBaseVolume * 0.01f * (float)mpConfig->mPathlevel * *volumeControl;
    else
        volume = (float)mBaseVolume * 0.01f * (float)mpConfig->mPathlevel;
    volume *= gMusicScaling;
    SNDSYS_entercritical();
    int streamHandle = GetStreamHandle();
    if (streamHandle >= 0)
    {
        signed char vol = (int)(MaxOf(MinOf(volume, 127.0f), 0.0f));
        SNDSTRM_setVolume(streamHandle, vol);
    }
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_SetOverlayLevel);
#ifdef SKIP_ASM
/**
 * Sets the song overlay's level (PATH_setLevel(0x11000002, v), 0..100) when mVolumeEnabled is set.
 *
 * @param levelPercent  the level in percent
 */
void cSongInstance::SetOverlayLevel(signed char levelPercent)
{
    if (mVolumeEnabled != 0) {
        PATH_setLevel(0x11000002, levelPercent);
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_FadeOut);
#ifdef SKIP_ASM
/**
 * Fades the song's main stream out to 0 over t seconds (SNDSTRM_fadeVolume) and marks it fading (mFadingOut = 1).
 *
 * The fade runs inside the critical section, only when the stream has a handle; cSongInstance_Update stops applying the volume
 * once mFadingOut is set.
 *
 * @param fadeSeconds  the fade time in seconds
 */
void cSongInstance::FadeOut(float fadeSeconds)
{
    SNDSYS_entercritical();
    int streamHandle = GetStreamHandle();
    if (streamHandle >= 0) {
        SNDSTRM_fadeVolume(streamHandle, (int)(fadeSeconds * 1000.0f), 0);
    }
    SNDSYS_leavecritical();
    mFadingOut = 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cSongInstance_GetStreamHandle);
#ifdef SKIP_ASM
/**
 * Returns the song's main stream handle: the first word of the Pathfinder slot playing 0x11000001, or -1.
 *
 * The slot comes from PATH_getVoiceMonitor and pathxSND_getPlayer.
 *
 * @return the stream handle, or -1 when the main stream has no slot
 */
int cSongInstance::GetStreamHandle()
{
    int idx = PATH_getVoiceMonitor(0x11000001);
    if (idx < 0) {
        return -1;
    }
    return pathxSND_getPlayer(idx)->mHandle;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_GetRandomLoopBank);
#ifdef SKIP_ASM
/**
 * Returns a random loop-bank index for the song: cSoundSys_SndRand() modulo its config's mNumBankData.
 *
 * cMusicSys_LoadRandomLoopBank uses it to pick the overlay bank.
 *
 * @return the bank index
 */
int cSongInstance::GetRandomLoopBank()
{
    return SoundSys->SndRand() % (unsigned int)mpConfig->mNumBankData;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_GetRandomPhraseStart);
#ifdef SKIP_ASM
/**
 * Returns a random phrase start for the song: (SndRand % (mPhrasesPerBank - 1)) x mPhraseAlign.
 *
 * Used as mData1 of the beat-synchronised overlay callback armed by cMusicSys_ArmBeatCallback.
 *
 * @return the phrase start
 */
int cSongInstance::GetRandomPhraseStart()
{
    cSongConfiguration* config;
    unsigned int randVal = SoundSys->SndRand();
    config = mpConfig;
    return (randVal % (unsigned int)(config->mPhrasesPerBank - 1)) * config->mPhraseAlign;
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_GetPathStatus);
#ifdef SKIP_ASM
extern "C" void PATH_status(int, void*);

/**
 * Returns word 9 of the main path stream's status (PATH_status(0x11000001)).
 *
 * cSSXAudio_PostMusicRequest treats -1 as no playing stream.
 *
 * @return the status word
 */
int cSongInstance::GetPathStatus()
{
    int buf[11];  // PATH_status fills 11 words (0x2C): retail's frame has the room (ra at sp + 0x30)
    PATH_status(0x11000001, buf);
    return buf[9];
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_GetStreamStatus);
#ifdef SKIP_ASM
/**
 * Reads the main stream's status (SNDSTRM_status) into out, or returns -1 when the song has no stream handle.
 *
 * @param out  receives the stream status
 * @return SNDSTRM_status's result, or -1
 */
int cSongInstance::GetStreamStatus(void* out)
{
    return this->GetStreamHandle() < 0 ? -1 : SNDSTRM_status(
            this->GetStreamHandle(), (int*)out);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cSongInstance_GetRequestStatus);
#ifdef SKIP_ASM
struct sBmInfo {
    int a;
    int handle;
    int c;
    int d;
};

/**
 * Reads the status of the song stream's current request (SNDSTRM_requeststatus) into the given buffer.
 *
 * Gets the stream status first (cSongInstance_GetStreamStatus) and uses its second word as the request handle.
 *
 * @param requestStatus  receives the request status (type, position, length, ...)
 */
void cSongInstance::GetRequestStatus(void* requestStatus)
{
    sBmInfo info;
    GetStreamStatus(&info);
    SNDSTRM_requeststatus(info.handle, (int*)requestStatus);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cSongInstance_GetPlayPosition);
#ifdef SKIP_ASM
/**
 * Returns the song's play position in ms: the current request's position while it plays (kSNDREQUEST_Playing), else 0.
 *
 * Reads the request status through cSongInstance_GetRequestStatus.
 *
 * @return the position
 */
float cSongInstance::GetPlayPosition()
{
    SNDREQUESTSTATUS info;
    GetRequestStatus(&info);
    if (info.state == kSNDREQUEST_Playing) {
        return (float)info.currenttime;
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_GetTimeToEnd);
#ifdef SKIP_ASM
extern "C" float cSongInstance_GetBarLength(cSongInstance* self);

/**
 * Returns the current request's length while it plays (kSNDREQUEST_Playing), otherwise one bar's length
 * (cSongInstance_GetBarLength).
 *
 * @return the length in ms
 */
float cSongInstance::GetTimeToEnd()
{
    SNDREQUESTSTATUS info;
    GetRequestStatus(&info);
    if (info.state == kSNDREQUEST_Playing) {
        return (float)info.timetoend;
    }
    return GetBarLength();
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_GetBeatLength);
#ifdef SKIP_ASM
/**
 * Returns the song's beat length in ms: 60 / mBPM x 1000.
 *
 * @return the beat length
 */
float cSongInstance::GetBeatLength()
{
    cSongConfiguration* config = mpConfig;
    return (60.0f / config->mBPM) * 1000.0f;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_GetBarLength);
#ifdef SKIP_ASM
/**
 * Returns the song's bar length in ms: beat length (cSongInstance_GetBeatLength) x mBeatsPerMeasure x mMeasuresPerBar.
 *
 * @return the bar length
 */
float cSongInstance::GetBarLength()
{
    float beatMs = GetBeatLength();
    cSongConfiguration* config = mpConfig;
    return beatMs * (float)config->mBeatsPerMeasure * (float)config->mMeasuresPerBar;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", func_002B26F8);
#ifdef SKIP_ASM
/**
 * Calls cSongInstance::GetTimeToEnd on @p song and discards the result.
 *
 * @param song  the song instance
 */
extern "C" void func_002B26F8(cSongInstance* song)
{
    song->GetTimeToEnd();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cSongInstance_GetTimeToNextBeat);
#ifdef SKIP_ASM
/**
 * Returns the time to the song's next beat: beat length minus the position modulo the beat length (fmodf).
 *
 * @return the time in ms
 */
float cSongInstance::GetTimeToNextBeat()
{
    float beatLength = GetBeatLength();
    float playPosition = GetPlayPosition();
    return beatLength - fmodf(playPosition, GetBeatLength());
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_GetCurrentBeat);
#ifdef SKIP_ASM
/**
 * Returns the song's current beat number: play position (cSongInstance_GetPlayPosition) / beat length (cSongInstance_GetBeatLength).
 *
 * @return the beat index
 */
int cSongInstance::GetCurrentBeat()
{
    return (int)(GetPlayPosition() / GetBeatLength());
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_IsLoopBankReady);
#ifdef SKIP_ASM
/**
 * Returns whether the song's loop bank is ready: mOverlayArmed set, or bank mBankIndex loaded (USED) and in use.
 *
 * With mOverlayArmed clear it checks inside the critical section that the cBankManager's bank record is USED and that
 * SNDbankinuse(cBankManager_BANK_Handle(..)) is true (a voice plays from it).
 *
 * @param other  the cBankManager
 * @return true when ready, else false
 */
bool cSongInstance::IsLoopBankReady(cBankManager* other)
{
    if (mOverlayArmed == 0) {
        int slot = mBankIndex;
        int ok = 0;
        SNDSYS_entercritical();
        bool notReady = other->mBank[slot].mBankStatus != USED;
        if (!notReady) {
            ok = SNDbankinuse(other->BANK_Handle(slot)) == true;
        }
        SNDSYS_leavecritical();
        if (ok == 0) {
            return false;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_ApplyDelay);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// Retail's path to the play-option level (g++ 2.95 layout): **music is the cBankManager (the virtual-base pointers
// cMusicSys -> cStreamSys -> cBankManager at word 0 of each); its cBankMonitor's mInst sits at +0x1F4 and mDelay at
// +0x248. The host has each class's vptr at word 0, so these views hold on the PS2 only.
struct sBMVec16 {
    int x;
    int y;
    int z;
    int w;
};

struct sBMTrack {
    char pad0[0x1F4];
    int cur;
    char pad1F8[0x248 - 0x1F8];
    sBMVec16* vecs;
};

struct sBMSrc {
    char pad0[0x78];
    int a;
    int b;
    int c;
};
#else
// the host reaches the delay settings through the real members (cSongInstance::ApplyDelay below)
#endif /* RETAIL_VTABLES */

/**
 * Copies the song's delay settings into the current play-option level: mDelay[mInst] of the music system's
 * cBankMonitor gets the song configuration's mDelayCount (mCount), mDelayFeedback (mFeedback) and mDelayTime (mTime);
 * mDelayLevel is not used. cMusicSys::MUSIC_SetDelay (sound/all_in_one_sound) and cSSXAudio::PlayLoopBeat
 * (sound/ssxMusic)
 * call it on mSongInstance.
 *
 * @param music  the music system
 */
void cSongInstance::ApplyDelay(cMusicSys* music)
{
#if RETAIL_VTABLES
    // retail reloads the whole path before each store; the members' form adds g++ 2.95's null checks of each
    // virtual-base pointer
    sBMSrc** src = (sBMSrc**)this;
    sBMTrack*** dst = (sBMTrack***)music;
    (**dst)->vecs[(**dst)->cur].y = (*src)->a;
    (**dst)->vecs[(**dst)->cur].z = (*src)->b;
    (**dst)->vecs[(**dst)->cur].x = (*src)->c;
#else
    cBankMonitor& monitor = *music;
    cDelayOpts& delay = monitor.mDelay[monitor.mInst];
    const cSongConfiguration* config = mpConfig;
    delay.mCount = config->mDelayCount;
    delay.mFeedback = config->mDelayFeedback;
    delay.mTime = config->mDelayTime;
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_cMusicSys);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
class cController;
class cBankMonitorInstance;
// Sound callback: a g++ 2.95 pointer to member function (8 bytes), as cSndPlayOpts::OPTS_Callback takes it
// (same type as sound/soundsys).
typedef void (cController::*sSndCallback)(cController*, cBankMonitorInstance*, float);
// 4-entry vtable image (the hand-expanded virtual-base ctors / dtors copy one to the stack and patch a delta).
struct sSndVtbl4 {
    sSndVtSlot e[4];
} __attribute__((aligned(8)));

// 7-entry vtable image (same use as sSndVtbl4).
struct sSndVtbl7 {
    sSndVtSlot e[7];
} __attribute__((aligned(8)));

// Virtual-base vtable images patched by the ctors / dtors below.
extern const sSndVtbl4 cMusicSys_cSoundSys_vtbl_v __asm__("cMusicSys_cSoundSys_vtbl");
extern const sSndVtbl7 cMusicSys_cBankManager_vtbl_v __asm__("cMusicSys_cBankManager_vtbl");
// One entry of cSndPlayOpts' option stack (mCurrent[], 0x18 bytes); byte 0 seeds mBaseVol.
// One cSndPlayOpts mDelay[] entry (reset to 100 / 0 / 90 / 50 on every push).
// cSndPlayOpts (prototype class, as in sound/soundsys): the play-option stack; push = cur++ and copy def into
// ch[cur]. Field names follow sound/soundsys (ch = mCurrent, vals = mBaseVol, p70 = mDelay, ...).
// One of a sound player's 48 monitored-sound slots (0x2C bytes).
// Sound player: a cSndPlayOpts (0x88 bytes) plus 48 monitored-sound slots; virtual base at 0x8DC.
// cBankManager as this unit sees it (as in sound/soundsys): only its sound player at 0x1D8 is used here.
extern char str_BPM[];
extern "C" void* FileParser_FileParser_p(void* parser, void* src, int n) __asm__("__10FileParserPCci");

#if RETAIL_VTABLES
struct sLoc28C0 {
    char parser[0x810];
    char buf[0x20];
    int iA;
    int iB;
    int iC;
    float fD;
};

// One row of the per-song category grid (cMusicSys::mCategory).
static inline int* Row_28C0(int (*g)[5], int i)
{
    return g[i];
}

/**
 * Constructs cMusicSys: sets up its sound bases, then reads music.inf into the song list and song configurations.
 *
 * When in charge it constructs the virtual bases (the complete object: cSoundSys at +0x5448, cBankManager, cStreamSys)
 * with the bank and stream counts; it installs the cSoundSys and cBankManager vtables (cMusicSys_cSoundSys_vtbl, cBankMonitor_vtbl,
 * cMusicSys_cBankManager_vtbl), and when not in charge points the objects at stack copies with adjusted this deltas. Clears the counts,
 * sets the vptr cMusicSys_vtbl and gMusicSys = self, allocates the 25600-byte "MPF data file" buffer (mMPFFile), clears
 * mCategory / mCategoryCount and empties every title, artist and album.
 *
 * Parses music.inf (cMusicSys::musicInfPath): GLOBAL's BASEPATH goes to mBasePath; every other section (up to 64)
 * becomes a song: its bit is set in mActiveMap, its name copied to mSongName, and a cSongConfiguration (0xAC,
 * "cSongConfiguration") reads TITLE, ARTIST, ALBUM, ADDTOFE (counted in mNumFESongs), CATEGORY (< 5 sets mCategory),
 * PATHDATA, MUSDATA, LOOPDATA (appended to mBankData), BeatsPerMeasure ... BPM, SEDVALUE, LOWPASS, DUCKTOLOOPS,
 * PREVIEW and SONGBIG. Called by the cSSXAudio constructor on gSSXAudio + 0x118.
 *
 * @param inchrg  g++ 2.95 in-charge flag (nonzero: also construct the virtual bases)
 * @param maxBanks  the maximum bank count for the bases
 * @param maxStreams  the maximum stream count for cStreamSys
 * @param heap  the memory type for the bases
 * @return self
 */
// The music system's constructor (sound/musicsys.cpp in the July 2003 prototype): reads the song list.
// PORT: g++ 2.95 constructor of a class with virtual bases (stack vtable this-adjust fix-ups written out by hand).
extern "C" char* cMusicSys_cMusicSys(cMusicSys* self, int inchrg, int maxBanks, int maxStreams, int heap)
{
    if (inchrg) {
        // the complete object: the shared virtual bases follow the 0x5448-byte non-virtual part (cSoundSys, then
        // cBankManager at +0x5450 and cStreamSys at +0x5F20), each one pointed at through a g++ 2.95 virtual-base
        // pointer
        char* complete = (char*)self;
        cSoundSys* vb = (cSoundSys*)(complete + 0x5448);
        cStreamSys* vb2 = (cStreamSys*)(complete + 0x5F20);
        *(cBankManager**)(complete + 0x5F20) = (cBankManager*)(complete + 0x5450);
        SND_STREAMSYS(self) = vb2;
        *(cSoundSys**)(complete + 0x5450 + 0x1D8) = vb;
        cSoundSys_cSoundSys(vb, heap);
        cBankManager_cBankManager(*(cBankManager**)(complete + 0x5F20), 0, maxBanks, heap);
        cStreamSys_cStreamSys(SND_STREAMSYS(self), 0, maxBanks, maxStreams, heap);
    }
    VPTR_OF(cSoundSys, SND_SOUNDSYS(self)) = (void**)&cMusicSys_cSoundSys_vtbl_v;
    VPTR_AT(SND_BANKMANAGER(self), BANKMANAGER_MONITOR_VPTR) = cBankMonitor_vtbl;
    VPTR_AT(SND_BANKMANAGER(self), BANKMANAGER_VPTR) = (void**)&cMusicSys_cBankManager_vtbl_v;
    if (inchrg == 0) {
        sSndVtbl4 soundSysVtbl = cMusicSys_cSoundSys_vtbl_v;
        VPTR_OF(cSoundSys, SND_SOUNDSYS(self)) = (void**)&soundSysVtbl;
        char* base1 = (char*)SND_SOUNDSYS(self) - 0x5448;
        int soundSysDelta = ((char*)self) - base1;
        soundSysVtbl.e[1].delta = cMusicSys_cSoundSys_vtbl_v.e[1].delta + soundSysDelta;
        sSndVtbl7 bankManagerVtbl = cMusicSys_cBankManager_vtbl_v;
        VPTR_AT(SND_BANKMANAGER(self), BANKMANAGER_VPTR) = (void**)&bankManagerVtbl;
        char* base2 = (char*)SND_BANKMANAGER(self) - 0x5450;
        int bankManagerDelta = ((char*)self) - base2;
        bankManagerVtbl.e[1].delta = cMusicSys_cBankManager_vtbl_v.e[1].delta + bankManagerDelta;
    }
    self->mNumSongs = 0;
    self->mNumActiveSongs = 0;
    VPTR_AT(self, MUSICSYS_VPTR) = cMusicSys_vtbl;
    self->mNumFESongs = 0;
    self->mCurrentSongNum = 0;
    *(int64_t*)&self->mActiveMap = 0;
    self->mSongInstance = 0;
    self->mSongPlaying = 0;
    self->mpMpfFile = 0;
    self->mShortcut = 0;
    gMusicSys = self;
    self->mMPFFile = new ("MPF data file", 0, 0) char[25600];
    int i = 0;
    do {
        int* categoryInts = Row_28C0((self)->mCategory, i);
        for (int j = 4; j >= 0; j--)
            categoryInts[j] = 0;
        i++;
    } while (i < 0x40);
    {
        int* categoryInts = (int*)(&self->mCategoryCount[0]);
        for (int j = 4; j >= 0; j--)
            categoryInts[j] = 0;
    }
    for (int textOffset = 0; textOffset < 6400; textOffset += 100) {
        ((char*)self->mDisplaySongName)[textOffset] = str_empty_j[0];
        ((char*)self->mDisplaySongArtist)[textOffset] = str_empty_j[0];
        ((char*)self->mDisplaySongAlbum)[textOffset] = str_empty_j[0];
    }
    sLoc28C0 musicInf;
    FileParser_FileParser_p(musicInf.parser, cMusicSys::musicInfPath, 0x100);
    *(int*)(musicInf.parser + 8) = *(int*)(musicInf.parser + 4);
    if (((FileParser*)musicInf.parser)->FindSection("GLOBAL") != 0) {
        while (((FileParser*)musicInf.parser)->IsEOF() == 0) {
            ((FileParser*)musicInf.parser)->GetName();
            ((FileParser*)musicInf.parser)->AssignString("BASEPATH", self->mBasePath);
        }
    }
    *(int*)(musicInf.parser + 8) = *(int*)(musicInf.parser + 4);
    self->mNumSongs = 0;
    self->mNumFESongs = 0;
    while (self->mNumSongs < 0x40) {
        char* tok = ((FileParser*)musicInf.parser)->FindNextSection();
        if (tok == 0)
            break;
        if (strcasecmp(tok, "GLOBAL") == 0)
            continue;
        // The song's bit is built in a variable: the target keeps its li 1 in the loop while the
        // other constants (100) are hoisted.
        int64_t bit = 1;
        bit <<= self->mNumSongs;
        *(int64_t*)&self->mActiveMap |= bit;
        strcpy(self->mSongName[self->mNumSongs], tok);
        cSongConfiguration* songConfig = new ("cSongConfiguration", 0, 0) cSongConfiguration;
        self->mSongConfig[self->mNumSongs] = songConfig;
        while (((FileParser*)musicInf.parser)->IsEOF() == 0) {
            char* key = ((FileParser*)musicInf.parser)->GetName();
            if (strcasecmp(key, "TITLE") == 0) {
                ((FileParser*)musicInf.parser)->AssignString("TITLE", self->mDisplaySongName[self->mNumSongs]);
            } else if (strcasecmp(key, "ARTIST") == 0) {
                ((FileParser*)musicInf.parser)->AssignString("ARTIST", self->mDisplaySongArtist[self->mNumSongs]);
            } else if (strcasecmp(key, "ALBUM") == 0) {
                ((FileParser*)musicInf.parser)->AssignString("ALBUM", self->mDisplaySongAlbum[self->mNumSongs]);
            } else if (strcasecmp(key, "ADDTOFE") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("ADDTOFE", &musicInf.iA);
                if (musicInf.iA == true)
                    self->mNumFESongs += 1;
            } else if (strcasecmp(key, "CATEGORY") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("CATEGORY", &musicInf.iB);
                if (musicInf.iB < 5)
                    (self)->mCategory[(self)->mNumSongs][musicInf.iB] = 1;
            } else if (strcasecmp(key, "PATHDATA") == 0) {
                ((FileParser*)musicInf.parser)->AssignString("PATHDATA", musicInf.buf);
                strcpy(self->mSongConfig[self->mNumSongs]->mPathData, musicInf.buf);
            } else if (strcasecmp(key, "MUSDATA") == 0) {
                ((FileParser*)musicInf.parser)->AssignString("MUSDATA", musicInf.buf);
                strcpy(self->mSongConfig[self->mNumSongs]->mMusData, musicInf.buf);
            } else if (strcasecmp(key, "LOOPDATA") == 0) {
                ((FileParser*)musicInf.parser)->AssignString("LOOPDATA", musicInf.buf);
                strcpy(self->mSongConfig[self->mNumSongs]->mBankData[self->mSongConfig[self->mNumSongs]->mNumBankData],
                       musicInf.buf);
                self->mSongConfig[self->mNumSongs]->mNumBankData++;
            } else if (strcasecmp(key, "BeatsPerMeasure") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("BeatsPerMeasure", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mBeatsPerMeasure = musicInf.iC;
            } else if (strcasecmp(key, "MeasuresPerBar") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("MeasuresPerBar", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mMeasuresPerBar = musicInf.iC;
            } else if (strcasecmp(key, "PhrasesPerBank") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("PhrasesPerBank", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mPhrasesPerBank = musicInf.iC;
            } else if (strcasecmp(key, "BeatsPerPhrase") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("BeatsPerPhrase", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mBeatsPerPhrase = musicInf.iC;
            } else if (strcasecmp(key, "PhraseAlign") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("PhraseAlign", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mPhraseAlign = musicInf.iC;
            } else if (strcasecmp(key, "DelayCount") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("DelayCount", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mDelayCount = musicInf.iC;
            } else if (strcasecmp(key, "DelayFeedback") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("DelayFeedback", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mDelayFeedback = musicInf.iC;
            } else if (strcasecmp(key, "DelayTime") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("DelayTime", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mDelayTime = musicInf.iC;
            } else if (strcasecmp(key, "DelayLevel") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("DelayLevel", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mDelayLevel = musicInf.iC;
            } else if (strcasecmp(key, "Pathlevel") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("Pathlevel", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mPathlevel = musicInf.iC;
            } else if (strcasecmp(key, "Asynclevel") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("Asynclevel", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mAsynclevel = musicInf.iC;
            } else if (strcasecmp(key, str_BPM) == 0) {
                ((FileParser*)musicInf.parser)->AssignFloat(str_BPM, &musicInf.fD);
                self->mSongConfig[self->mNumSongs]->mBPM = musicInf.fD;
            } else if (strcasecmp(key, "SEDVALUE") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("SEDVALUE", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mSedValue = musicInf.iC;
            } else if (strcasecmp(key, "LOWPASS") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("LOWPASS", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mLowPass = musicInf.iC;
            } else if (strcasecmp(key, "DUCKTOLOOPS") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("DUCKTOLOOPS", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mDuckToLoops = musicInf.iC;
            } else if (strcasecmp(key, "PREVIEW") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("PREVIEW", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mPreview = musicInf.iC;
            } else if (strcasecmp(key, "SONGBIG") == 0) {
                ((FileParser*)musicInf.parser)->AssignInt("SONGBIG", &musicInf.iC);
                self->mSongConfig[self->mNumSongs]->mSongBig = musicInf.iC;
            }
        }
        self->mNumSongs += 1;
    }
    PC_HOOK(music_songs, self); // PC: the song packs' songs (pc/packmusic.cpp)
    _$_10FileParser(musicInf.parser, 2);
    return ((char*)self);
}
#else
/**
 * Constructs cMusicSys: sets up its sound bases, then reads music.inf into the song list and song configurations.
 *
 * In a complete cMusicSys it first constructs the shared virtual bases (cSoundSys, cBankManager, cStreamSys). Clears
 * the counts, the song instance and the MPF state, sets gMusicSys = this, allocates the 25600-byte "MPF data file"
 * buffer (mMPFFile), clears mCategory / mCategoryCount and empties every title, artist and album.
 *
 * Parses music.inf (cMusicSys::musicInfPath): GLOBAL's BASEPATH goes to mBasePath; every other section (up to 64)
 * becomes a song: its bit is set in mActiveMap, its name copied to mSongName, and a cSongConfiguration reads TITLE,
 * ARTIST, ALBUM, ADDTOFE (counted in mNumFESongs), CATEGORY (< 5 sets mCategory), PATHDATA, MUSDATA, LOOPDATA
 * (appended to mBankData), BeatsPerMeasure ... BPM, SEDVALUE, LOWPASS, DUCKTOLOOPS, PREVIEW and SONGBIG.
 *
 * @param maxBanks  the maximum bank count for the bases
 * @param maxStreams  the maximum stream count for cStreamSys
 * @param audioMode  the audio mode for the bases (On Tour audioMode)
 */
cMusicSys::cMusicSys(int maxBanks, int maxStreams, int audioMode)
    : cSoundSys(audioMode), cBankManager(maxBanks, audioMode), cStreamSys(maxBanks, maxStreams, audioMode)
{
    mNumSongs = 0;
    mNumActiveSongs = 0;
    mNumFESongs = 0;
    mCurrentSongNum = 0;
    mActiveMap = 0;
    mSongInstance = 0;
    mSongPlaying = 0;
    mpMpfFile = 0;
    mShortcut = 0;
    gMusicSys = this;
    mMPFFile = new ("MPF data file", 0, 0) char[25600];
    for (int song = 0; song < kMaxSongs; song++) {
        for (int category = 0; category < 5; category++)
            mCategory[song][category] = 0;
    }
    for (int category = 0; category < 5; category++)
        mCategoryCount[category] = 0;
    for (int song = 0; song < kMaxSongs; song++) {
        mDisplaySongName[song][0] = str_empty_j[0];
        mDisplaySongArtist[song][0] = str_empty_j[0];
        mDisplaySongAlbum[song][0] = str_empty_j[0];
    }
    FileParser musicInf((const char*)cMusicSys::musicInfPath, 0x100);
    musicInf.mPtr = musicInf.mBasePtr;
    if (musicInf.FindSection("GLOBAL")) {
        while (musicInf.IsEOF() == 0) {
            musicInf.GetName();
            musicInf.AssignString("BASEPATH", mBasePath);
        }
    }
    musicInf.mPtr = musicInf.mBasePtr;
    mNumSongs = 0;
    mNumFESongs = 0;
    while (mNumSongs < 64) {
        char* section = musicInf.FindNextSection();
        if (section == 0)
            break;
        if (strcasecmp(section, "GLOBAL") == 0)
            continue;
        mActiveMap |= SONG_BIT(mNumSongs);
        strcpy(mSongName[mNumSongs], section);
        cSongConfiguration* songConfig = new ("cSongConfiguration", 0, 0) cSongConfiguration;
        mSongConfig[mNumSongs] = songConfig;
        int addToFE;
        int category;
        int value;
        float bpm;
        char path[0x20];
        while (musicInf.IsEOF() == 0) {
            char* key = musicInf.GetName();
            if (strcasecmp(key, "TITLE") == 0) {
                musicInf.AssignString("TITLE", mDisplaySongName[mNumSongs]);
            } else if (strcasecmp(key, "ARTIST") == 0) {
                musicInf.AssignString("ARTIST", mDisplaySongArtist[mNumSongs]);
            } else if (strcasecmp(key, "ALBUM") == 0) {
                musicInf.AssignString("ALBUM", mDisplaySongAlbum[mNumSongs]);
            } else if (strcasecmp(key, "ADDTOFE") == 0) {
                musicInf.AssignInt("ADDTOFE", &addToFE);
                if (addToFE == true)
                    mNumFESongs += 1;
            } else if (strcasecmp(key, "CATEGORY") == 0) {
                musicInf.AssignInt("CATEGORY", &category);
                if (category < 5)
                    mCategory[mNumSongs][category] = 1;
            } else if (strcasecmp(key, "PATHDATA") == 0) {
                musicInf.AssignString("PATHDATA", path);
                strcpy(songConfig->mPathData, path);
            } else if (strcasecmp(key, "MUSDATA") == 0) {
                musicInf.AssignString("MUSDATA", path);
                strcpy(songConfig->mMusData, path);
            } else if (strcasecmp(key, "LOOPDATA") == 0) {
                musicInf.AssignString("LOOPDATA", path);
                strcpy(songConfig->mBankData[songConfig->mNumBankData], path);
                songConfig->mNumBankData++;
            } else if (strcasecmp(key, "BeatsPerMeasure") == 0) {
                musicInf.AssignInt("BeatsPerMeasure", &value);
                songConfig->mBeatsPerMeasure = value;
            } else if (strcasecmp(key, "MeasuresPerBar") == 0) {
                musicInf.AssignInt("MeasuresPerBar", &value);
                songConfig->mMeasuresPerBar = value;
            } else if (strcasecmp(key, "PhrasesPerBank") == 0) {
                musicInf.AssignInt("PhrasesPerBank", &value);
                songConfig->mPhrasesPerBank = value;
            } else if (strcasecmp(key, "BeatsPerPhrase") == 0) {
                musicInf.AssignInt("BeatsPerPhrase", &value);
                songConfig->mBeatsPerPhrase = value;
            } else if (strcasecmp(key, "PhraseAlign") == 0) {
                musicInf.AssignInt("PhraseAlign", &value);
                songConfig->mPhraseAlign = value;
            } else if (strcasecmp(key, "DelayCount") == 0) {
                musicInf.AssignInt("DelayCount", &value);
                songConfig->mDelayCount = value;
            } else if (strcasecmp(key, "DelayFeedback") == 0) {
                musicInf.AssignInt("DelayFeedback", &value);
                songConfig->mDelayFeedback = value;
            } else if (strcasecmp(key, "DelayTime") == 0) {
                musicInf.AssignInt("DelayTime", &value);
                songConfig->mDelayTime = value;
            } else if (strcasecmp(key, "DelayLevel") == 0) {
                musicInf.AssignInt("DelayLevel", &value);
                songConfig->mDelayLevel = value;
            } else if (strcasecmp(key, "Pathlevel") == 0) {
                musicInf.AssignInt("Pathlevel", &value);
                songConfig->mPathlevel = value;
            } else if (strcasecmp(key, "Asynclevel") == 0) {
                musicInf.AssignInt("Asynclevel", &value);
                songConfig->mAsynclevel = value;
            } else if (strcasecmp(key, str_BPM) == 0) {
                musicInf.AssignFloat(str_BPM, &bpm);
                songConfig->mBPM = bpm;
            } else if (strcasecmp(key, "SEDVALUE") == 0) {
                musicInf.AssignInt("SEDVALUE", &value);
                songConfig->mSedValue = value;
            } else if (strcasecmp(key, "LOWPASS") == 0) {
                musicInf.AssignInt("LOWPASS", &value);
                songConfig->mLowPass = value;
            } else if (strcasecmp(key, "DUCKTOLOOPS") == 0) {
                musicInf.AssignInt("DUCKTOLOOPS", &value);
                songConfig->mDuckToLoops = value;
            } else if (strcasecmp(key, "PREVIEW") == 0) {
                musicInf.AssignInt("PREVIEW", &value);
                songConfig->mPreview = value;
            } else if (strcasecmp(key, "SONGBIG") == 0) {
                musicInf.AssignInt("SONGBIG", &value);
                songConfig->mSongBig = value;
            }
        }
        mNumSongs += 1;
    }
    PC_HOOK(music_songs, this); // PC: the song packs' songs (pc/packmusic.cpp)
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("sound/musicsys", _$_9cMusicSys);
#ifdef SKIP_ASM
/**
 * Destroys the music system.
 *
 * Deletes every song configuration (its virtual destructor), frees the MPF data file and the
 * song instance and clears gMusicSys; g++ 2.95 re-installs the cMusicSys vtables first and destroys the shared
 * virtual bases (cStreamSys, cBankManager, cSoundSys) of a complete object after.
 */
cMusicSys::~cMusicSys()
{
    for (int i = 0; i < mNumSongs; i++) {
        cSongConfiguration* songConfig = mSongConfig[i];
        delete songConfig;
    }
    if (mMPFFile != 0) {
        cMemMan_free(mMPFFile);
    }
    delete (cSongInstance*)(mSongInstance);
    gMusicSys = 0;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_PlaySong);
#ifdef SKIP_ASM
extern "C" void cMusicSys_StartSong(cMusicSys* self, int a1, int a2, int a3);

/**
 * cMusicSys virtual slot 2: plays a song with a volume control on its own play-option level (cMusicSys_StartSong).
 *
 * Pushes a level as cSndPlayOpts_OPTS_Open does, stores the volume control in it, starts the song and pops the level.
 * cSSXAudio's override cSSXAudio_PlaySong calls it; callers pass the song name, bank 12 and music volume control 1.
 *
 * @param songName  the song (section) name, or 0 for mCurrentSongNum
 * @param bankIndex  the cBankManager bank for its loop overlay
 * @param volumeControl  the volume control
 * @param syncLoad  nonzero to load and open the streams at once
 */
void cMusicSys::PlaySong(const char* songName, int bankIndex, float* volumeControl, int syncLoad)
{
    cBankManager& bankManager = *static_cast<cStreamSys*>(this);
    cBankMonitor& playOpts = bankManager;
    bankManager.mInst++;
    playOpts.mCurrent[bankManager.mInst] = playOpts.mDefault;
    bankManager.mPosition[bankManager.mInst] = 0;
    playOpts.mPosStatic[bankManager.mInst] = 0;
    playOpts.mBaseVol[bankManager.mInst] = playOpts.mCurrent[bankManager.mInst].vol;
    playOpts.mVolControl[bankManager.mInst] = 0;
#if RETAIL_VTABLES
    memset((char*)&playOpts + bankManager.mInst * 8 + 0x40, 0, 8);
#else
    memset(&playOpts.mCallback[bankManager.mInst], 0, sizeof(tSndCallback));
#endif /* RETAIL_VTABLES */
    playOpts.mPtr[bankManager.mInst] = 0;
    playOpts.mViewport[bankManager.mInst] = 0;
    playOpts.mVanish[bankManager.mInst] = 0;
    playOpts.mRadius[bankManager.mInst] = 0;
    playOpts.mDelay[bankManager.mInst].mCount = 0;
    playOpts.mDelay[bankManager.mInst].mTime = 100;
    playOpts.mDelay[bankManager.mInst].mFeedback = 90;
    playOpts.mDelay[bankManager.mInst].mLevel = 50;
    playOpts.mExternalVol[bankManager.mInst] = 0;
    playOpts.mTwoPlayerPan[bankManager.mInst] = 0;
    playOpts.mTwoPlayerSide[bankManager.mInst] = 0;
    playOpts.mMapToMaxVol[bankManager.mInst] = 0x7F;
    playOpts.mCloseOnEnd[bankManager.mInst] = 1;
    cBankManager& volManager = *static_cast<cStreamSys*>(this);
    volManager.mVolControl[volManager.mInst] = volumeControl;
    StartSong(songName, bankIndex, syncLoad);
    cBankManager& popManager = *static_cast<cStreamSys*>(this);
    popManager.mInst--;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_StartSong);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
class cController;
class cBankMonitorInstance;
// Sound callback: a g++ 2.95 pointer to member function (8 bytes), as cSndPlayOpts::OPTS_Callback takes it
// (same type as sound/soundsys).
typedef void (cController::*sSndCallback)(cController*, cBankMonitorInstance*, float);

// The speech-bank monitor (_$_9cMusicSys dtor): up to 64 named banks, the selection mask and per-kind counts.
extern "C" void cMusicSys_StopSong(cMusicSys* self);
extern "C" void cMusicSys_LoadRandomLoopBank(cMusicSys* self);

static inline float bmMin3838(float a, float b)
{
    return MinOf(a, b);
}
static inline float bmMax3838(float a, float b)
{
    return MaxOf(a, b);
}

/**
 * Starts a song: stops the current one and creates a cSongInstance for the named or current song (mSongInstance).
 *
 * Scales the play level's base volume by its volume control (clamped 0..127) and writes it to the level. With a1 it
 * searches mSongName from the end (strcmp) and stores the index in mCurrentSongNum; likely bug: an unknown name
 * leaves -1 and reads mSongConfig[-1]. Creates the song with cSongInstance_Create(mBasePath, name, config, play options, base
 * volume, volume control, a2, a3), loads its overlay bank (cMusicSys_LoadRandomLoopBank), sets mMusicState = -1 and mSongPlaying = 1.
 *
 * @param songName  the song name, or 0 for mCurrentSongNum
 * @param bankIndex  the cBankManager bank for its loop overlay
 * @param syncLoad  nonzero to load synchronously
 */
void cMusicSys::StartSong(const char* songName, int bankIndex, int syncLoad)
{
    cBankManager* bankManager;
    cBankMonitor* sub;
    float* pf;
    char baseVol;
    int songConfig;
    int name;
    int base;
    StopSong();
    bankManager = static_cast<cBankManager*>(this);
    sub = static_cast<cBankMonitor*>(this);
    baseVol = sub->mBaseVol[sub->mInst];
    pf = sub->mVolControl[sub->mInst];
    if (pf != 0) {
        float scaledVol = (float)baseVol * *pf;
        scaledVol = bmMax3838(bmMin3838(scaledVol, 127.0f), 0.0f);
        sub->mBaseVol[bankManager->mInst] = (char)(int)scaledVol;
        {
            signed char* levelVol = &((sSndOptsRec*)(bankManager->mInst * 24 + (int)sub->mCurrent))->vol;
            unsigned char clampedVol;
            if (sub->mBaseVol[sub->mInst] > 0x7E || sub->mBaseVol[sub->mInst] >= 0) {
                clampedVol = sub->mBaseVol[sub->mInst] < 0x7F ? (unsigned char)sub->mBaseVol[sub->mInst] : 0x7F;
            } else {
                clampedVol = 0;
            }
            *levelVol = clampedVol;
        }
    }
    if (songName != 0) {
        int idx = mNumSongs - 1;
        while (idx >= 0) {
            if (strcmp(mSongName[idx], (const char*)((void*)songName)) == 0) {
                break;
            }
            idx--;
        }
        mCurrentSongNum = idx;
        name = (int)songName;
        base = (int)static_cast<cBankMonitor*>(this);
        mSongInstance = (cSongInstance*)cSongInstance::Create((int)mBasePath, name, (int)mSongConfig[idx], base,
                                                              baseVol, (int)pf, bankIndex, syncLoad);
    } else {
        int k = mCurrentSongNum;
        name = (int)mSongName[k];
        songConfig = (int)mSongConfig[k];
        base = (int)static_cast<cBankMonitor*>(this);
        mSongInstance = (cSongInstance*)cSongInstance::Create((int)mBasePath, name, songConfig, base, baseVol,
                                                              (int)pf, bankIndex, syncLoad);
    }
    LoadRandomLoopBank();
    mMusicState = -1;
    mSongPlaying = 1;
    PC_HOOK(music_song, this); // PC: the music's trace counts the song (pc/net/netglue.cpp)
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_PauseSong);
#ifdef SKIP_ASM
/**
 * Pauses the current song (cSongInstance_Pause) when there is one.
 */
void cMusicSys::PauseSong()
{
    cSongInstance* curSong = mSongInstance;
    if (curSong != 0) {
        curSong->Pause();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_ResumeSong);
#ifdef SKIP_ASM
/**
 * Resumes the current song (cSongInstance_Resume) when there is one.
 */
void cMusicSys::ResumeSong()
{
    cSongInstance* curSong = mSongInstance;
    if (curSong != 0) {
        curSong->Resume();
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_StopSong);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Stops the current song: cancels its callbacks, unloads its overlay bank and destroys it.
 *
 * Cancels its monitor callbacks cMusicSys_WaitLoopBankCallback, cMusicSys_OverlayBeatCallback and
 * cMusicSys_CheckLoopBankCallback (cMonitor_MONITOR_DestroyAll1), cancels and unloads bank mBankIndex
 * (cAsyncSys_ASYNCSYS_Cancel, cBankManager_BANK_UnLoad), resumes the song (cMusicSys_ResumeSong), clears mSongPlaying, destroys mCurrent
 * (cSongInstance::~cSongInstance with 3) and clears it.
 */
void cMusicSys::StopSong()
{
    static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll1((tMonitorCallback)&cMusicSys::WaitLoopBankCallback);
    static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll1((tMonitorCallback)&cMusicSys::OverlayBeatCallback);
    static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll1((tMonitorCallback)&cMusicSys::CheckLoopBankCallback);
    if (mSongInstance != 0) {
        ASYNCSYS_Cancel(mSongInstance->mBankIndex);
        BANK_UnLoad(mSongInstance->mBankIndex);
    }
    ResumeSong();
    mSongPlaying = 0;
    delete (cSongInstance*)(mSongInstance);
    mSongInstance = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_SendMusicEvent);
#ifdef SKIP_ASM
/**
 * cMusicSys virtual slot 3: sends a music event to the current song (cSongInstance_SendMusicEvent, not forced) while playing.
 *
 * @param musicEvent  the music event
 */
void cMusicSys::SendMusicEvent(int musicEvent)
{
    if (mSongPlaying != 0) {
        cSongInstance* curSong = mSongInstance;
        if (curSong != 0) {
            curSong->SendMusicEvent(musicEvent, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_SetMusicState);
#ifdef SKIP_ASM
/**
 * cMusicSys virtual slot 4: changes the music state; calls virtual slot 3 and stores v in mMusicState when it differs.
 *
 * Only while a song is playing (mSongPlaying). v stays in the second argument register for the slot 3 call.
 *
 * @param musicState  the new music state
 * @return 1 when the state changed, else 0
 */
int cMusicSys::SetMusicState(int musicState)
{
    int changed = 0;
    if (mSongPlaying != 0 && musicState != mMusicState) {
        SendMusicEvent(musicState);
        mMusicState = musicState;
        changed = 1;
    }
    return changed;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_SetVolume);
#ifdef SKIP_ASM
/**
 * Calls cSongInstance_SetVolume on the current song while playing.
 *
 * @param volume  the volume (0..127)
 */
void cMusicSys::SetVolume(int volume)
{
    if (mSongPlaying != 0) {
        cSongInstance* curSong = mSongInstance;
        if (curSong != 0) {
            curSong->SetVolume(volume);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", func_002B3C60);
#ifdef SKIP_ASM
/**
 * Sets the current song's play position while playing (func_002B2140, its SetPlayPosition; name ours).
 *
 * @param position  the new position
 */
void cMusicSys::SetPlayPosition(int position)
{
    cSongInstance* song;

    if (mSongPlaying != 0) {
        song = mSongInstance;
        if (song != 0) {
            song->SetPlayPosition(position);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_SetBaseVolume);
#ifdef SKIP_ASM
/**
 * Sets the current song's base volume (mBaseVolume) while a song is playing.
 *
 * @param baseVol  the base volume
 */
void cMusicSys::SetBaseVolume(signed char baseVol)
{
    if (mSongPlaying != 0) {
        cSongInstance* curSong = mSongInstance;
        if (((void*)curSong) != 0) {
            curSong->mBaseVolume = baseVol;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_SetVolumeEnabled);
#ifdef SKIP_ASM
/**
 * Sets the current song's mVolumeEnabled, which cSongInstance_Update and cSongInstance_SetOverlayLevel need set to apply volume and level.
 *
 * @param enabled  the new value
 */
void cMusicSys::SetVolumeEnabled(int enabled)
{
    cSongInstance* curSong = mSongInstance;
    if (((void*)curSong) != 0) {
        curSong->mVolumeEnabled = enabled;
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_SetLowPass);
#ifdef SKIP_ASM
/**
 * Sets the current song's low-pass cutoff (cSongInstance_SetLowPass) while a song is playing.
 *
 * @param cutoff  the cutoff
 */
void cMusicSys::SetLowPass(int cutoff)
{
    if (mSongPlaying != 0) {
        cSongInstance* curSong = mSongInstance;
        if (curSong != 0) {
            curSong->SetLowPass(cutoff);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_SetOverlayLevel);
#ifdef SKIP_ASM
/**
 * Sets the current song's overlay level (cSongInstance_SetOverlayLevel) while a song is playing.
 *
 * @param levelPercent  the level in percent
 */
void cMusicSys::SetOverlayLevel(signed char levelPercent)
{
    if (mSongPlaying != 0) {
        cSongInstance* curSong = mSongInstance;
        if (curSong != 0) {
            curSong->SetOverlayLevel(levelPercent);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_FadeOut);
#ifdef SKIP_ASM
/**
 * Fades the current song out over fadeTime seconds (cSongInstance_FadeOut) while a song is playing.
 *
 * @param fadeTime  the fade time in seconds
 */
void cMusicSys::FadeOut(float fadeTime)
{
    if (mSongPlaying != 0) {
        cSongInstance* curSong = mSongInstance;
        if (curSong != 0) {
            curSong->FadeOut(fadeTime);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_FadeBaseVolume);
#ifdef SKIP_ASM
/**
 * Starts a base-volume fade of the current song to target over duration seconds, stepped by cMusicSys_StepBaseVolumeFade.
 *
 * When the song's mBaseVolume differs it sets mFadeTarget = target, mFadeVolume = the current value and mFadeStep =
 * ((target - current) / 25) / duration (integer division first, so differences below 25 give no step) and arms
 * cMusicSys_StepBaseVolumeFade every 40 ms.
 *
 * @param target  the target base volume
 * @param duration  the fade time in seconds
 */
void cMusicSys::FadeBaseVolume(signed char target, float duration)
{
    signed char cur;
    cSongInstance* voice = mSongInstance;
    if (((void*)voice) != 0 && target != (cur = voice->mBaseVolume)) {
        int steps = (target - cur) / 25;
        mFadeTarget = target;
        mFadeVolume = (float)cur;
        mFadeStep = (float)steps / duration;
        static_cast<cBankMonitor*>(this)->MONITOR_Create(40, (tMonitorCallback)&cMusicSys::StepBaseVolumeFade, 0, 0, 0,
                                                         0, 0);
    }
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_StepBaseVolumeFade);
#ifdef SKIP_ASM
/**
 * Monitor callback stepping the base-volume fade started by cMusicSys_FadeBaseVolume (adds mFadeStep to mFadeVolume).
 *
 * Writes the new value to the current song's mBaseVolume and returns false while short of the target (mFadeTarget);
 * then writes the target and returns true. cMusicSys_FadeBaseVolume arms it.
 *
 * @return true when the fade is done, else false
 */
bool cMusicSys::StepBaseVolumeFade()
{
    float step = mFadeStep;
    float cur = mFadeVolume + step;
    mFadeVolume = cur;
    if ((step > 0.0f && cur < (float)mFadeTarget)
        || (step < 0.0f && cur > (float)mFadeTarget)) {
        mSongInstance->mBaseVolume = (signed char)(int)mFadeVolume;
        return false;
    }
    signed char targetVol = mFadeTarget;
    mSongInstance->mBaseVolume = targetVol;
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_ClearActiveSongs);
#ifdef SKIP_ASM
/**
 * Empties the active song set: mActiveMap = 0, mNumActiveSongs = 0 and mCategoryCount cleared.
 */
void cMusicSys::ClearActiveSongs()
{
    mActiveMap = 0;
    mNumActiveSongs = 0;
    for (int i = 4; i >= 0; i--) {
        mCategoryCount[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_AddActiveSongByName);
#ifdef SKIP_ASM
int strstr_view(const char* a, const char* b) __asm__("strstr");

/**
 * Adds the first song whose mSongName contains name (strstr) to the active set and counts its categories.
 *
 * Sets its bit in mActiveMap and increments mNumActiveSongs and mCategoryCount for each of its mCategory flags. Does
 * nothing when 64 songs are active or none matches.
 *
 * @param name  the text to look for
 */
void cMusicSys::AddActiveSongByName(const char* name)
{
    if (mNumActiveSongs < kMaxSongs) {
        for (int i = 0; i < mNumSongs; i++) {
            if (strstr_view(mSongName[i], name) != 0) {
                mActiveMap |= SONG_BIT(i);
                mNumActiveSongs++;
                for (int j = 0; j < 5; j++) {
                    if (mCategory[i][j] != 0) {
                        mCategoryCount[j]++;
                    }
                }
                return;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_AddActiveSong);
#ifdef SKIP_ASM
/**
 * Adds song idx to the active set: sets its mActiveMap bit, counts it and its categories (at most 64).
 *
 * @param idx  the song index
 */
void cMusicSys::AddActiveSong(int idx)
{
    if (mNumActiveSongs < kMaxSongs) {
        mNumActiveSongs++;
        mActiveMap |= SONG_BIT(idx);
        for (int i = 0; i < 5; i++) {
            if (mCategory[idx][i] != 0) {
                mCategoryCount[i]++;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", func_002B4060__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: an empty cMusicSys step that runs after the active-song list has been rebuilt.
 *
 * cMusicSys_SetActiveSongs calls it after setting songs from a mask, and the play-list selection in ssxAudio after loading a
 * list's SONG entries; the body is empty in this build.
 */
void func_002B4060(void* self)
{
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_getActiveMap);
#ifdef SKIP_ASM
/**
 * Returns the music system's active-song mask, mActiveMap (bit n set for each active song n).
 *
 * @param musicSys  the cMusicSys
 * @return the 64-bit active song mask
 */
tSongMaskS cMusicSys::getActiveMap()
{
    return (SONG_S64(mActiveMap));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_SetActiveSongs);
#ifdef SKIP_ASM
/**
 * Sets the active songs from a mask over the first mNumFESongs songs (cMusicSys_ClearActiveSongs, then cMusicSys_AddActiveSong).
 *
 * Ends with the empty func_002B4060.
 *
 * @param mask  the 64-bit song mask
 */
void cMusicSys::SetActiveSongs(tSongMask mask)
{
    ClearActiveSongs();
    for (int i = 0; i < mNumFESongs; i++) {
        int bit = (mask >> i) & 1;
        if (bit) {
            AddActiveSong(i);
        }
    }
    PC_HOOK(music_active_songs, this); // PC: an empty song list gets Radio BIG's songs, not a hang (pc/packmusic.cpp)
    func_002B4060(this);
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_GetSongTitle);
#ifdef SKIP_ASM
/**
 * Returns song i's title (mTitle[i]); i < 0 means the current song; 0 when there is none.
 *
 * @param i  the song index, or < 0 for mCurrentSongNum
 * @return the title
 */
char* cMusicSys::GetSongTitle(int i)
{
    if (i < 0) {
        i = mCurrentSongNum;
        if (i < 0) {
            return 0;
        }
    }
    return mDisplaySongName[i];
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_GetSongArtist);
#ifdef SKIP_ASM
/**
 * Returns song i's artist (mArtist[i]); i < 0 means the current song; 0 when there is none.
 *
 * @param i  the song index, or < 0 for mCurrentSongNum
 * @return the artist
 */
char* cMusicSys::GetSongArtist(int i)
{
    if (i < 0) {
        i = mCurrentSongNum;
        if (i < 0) {
            return 0;
        }
    }
    return mDisplaySongArtist[i];
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_GetSongAlbum);
#ifdef SKIP_ASM
/**
 * Returns song i's album (mAlbum[i]); i < 0 means the current song; 0 when there is none.
 *
 * @param i  the song index, or < 0 for mCurrentSongNum
 * @return the album
 */
char* cMusicSys::GetSongAlbum(int i)
{
    if (i < 0) {
        i = mCurrentSongNum;
        if (i < 0) {
            return 0;
        }
    }
    return mDisplaySongAlbum[i];
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_SelectActiveSong);
#ifdef SKIP_ASM
/**
 * Resets mCurrentSongNum to -1 and advances to the next active song n + 1 times (NextActiveSong, unfiltered).
 *
 * @param n  the number of extra steps
 */
void cMusicSys::SelectActiveSong(int n)
{
    mCurrentSongNum = -1;
    NextActiveSong(0, 0);
    for (int i = 0; i < n; i++) {
        NextActiveSong(0, 0);
    }
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_PrevActiveSong);
#ifdef SKIP_ASM
/**
 * Moves mCurrentSongNum back to the previous active song (wrapping), optionally within category kind.
 *
 * The category applies only when filter is set and mCategoryCount[kind] is nonzero.
 *
 * @param filter  nonzero to stay within the category
 * @param kind  the category (0..4)
 */
void cMusicSys::PrevActiveSong(int filter, int kind)
{
    if (filter == 0 || mCategoryCount[kind] == 0) {
        do {
            if (--mCurrentSongNum < 0) {
                mCurrentSongNum = mNumSongs - 1;
            }
        } while (!((mActiveMap >> mCurrentSongNum) & 1));
    } else {
        do {
            if (--mCurrentSongNum < 0) {
                mCurrentSongNum = mNumSongs - 1;
            }
        } while (!((mActiveMap >> mCurrentSongNum) & 1) || mCategory[mCurrentSongNum][kind] == 0);
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_NextActiveSong);
#ifdef SKIP_ASM
/**
 * Moves mCurrentSongNum on to the next active song (wrapping), optionally within category kind.
 *
 * The category applies only when filter is set and mCategoryCount[kind] is nonzero. cSSXAudio_PickRandomSong uses it to pick a
 * song.
 *
 * @param filter  nonzero to stay within the category
 * @param kind  the category (0..4)
 */
void cMusicSys::NextActiveSong(int filter, int kind)
{
    if (filter == 0 || mCategoryCount[kind] == 0) {
        do {
            if (++mCurrentSongNum >= mNumSongs) {
                mCurrentSongNum = 0;
            }
        } while (!((mActiveMap >> mCurrentSongNum) & 1));
    } else {
        do {
            if (++mCurrentSongNum >= mNumSongs) {
                mCurrentSongNum = 0;
            }
        } while (!((mActiveMap >> mCurrentSongNum) & 1) || mCategory[mCurrentSongNum][kind] == 0);
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_UpdateSong);
#ifdef SKIP_ASM
extern "C" void cMusicSys_StartOverlay(void*);

/**
 * Updates the current song (cSongInstance_Update without force) and starts its overlay (cMusicSys_StartOverlay) when mOverlayRequested
 * is set.
 */
void cMusicSys::UpdateSong()
{
    cSongInstance* curSong = mSongInstance;
    if (curSong != 0) {
        curSong->Update(0);
        if (mSongInstance->mOverlayRequested != 0) {
            StartOverlay();
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_LoadRandomLoopBank);
#ifdef SKIP_ASM
/**
 * Loads a random loop bank of the current song into its cBankManager bank (cBankManager_BANK_AsyncLoad) and sets
 * mLoopBankState to 1.
 *
 * Only when the song has loop banks; the file is "<mPath><mBankData[n]>" with n from cSongInstance_GetRandomLoopBank.
 */
void cMusicSys::LoadRandomLoopBank()
{
    char buf[256];
    cSongInstance* songInstance = (cSongInstance*)mSongInstance;
    if (((void*)songInstance) != 0) {
        int bank = songInstance->mBankIndex;
        if (songInstance->mpConfig->mNumBankData != 0) {
            int n = songInstance->GetRandomLoopBank();
            cSongInstance* currentSong = mSongInstance;
            sprintf(buf, "%s%s", currentSong->mPath, currentSong->mpConfig->mBankData[n]);
            BANK_AsyncLoad(bank, buf, 0x100);
            mSongInstance->mLoopBankState = 1;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_ArmOverlay);
#ifdef SKIP_ASM
/**
 * Arms the callback cMusicSys_WaitLoopBankCallback at once and sets mOverlayArmed, when the current song's
 * mOverlayArmed is 0.
 */
void cMusicSys::ArmOverlay()
{
    cSongInstance* songInstance = mSongInstance;
    if (((void*)songInstance) != 0 && songInstance->mOverlayArmed == 0) {
        songInstance->mOverlayArmed = 1;
        static_cast<cBankMonitor*>(this)->MONITOR_Create(0, (tMonitorCallback)&cMusicSys::WaitLoopBankCallback, 0, 0, 0,
                                                         0, 0);
    }
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_CancelOverlay);
#ifdef SKIP_ASM
extern "C" void cMusicSys_ClearOverlayArmed(cMusicSys* self);

/**
 * Cancels the song's callbacks cMusicSys_WaitLoopBankCallback and cMusicSys_OverlayBeatCallback
 * (cMonitor_MONITOR_DestroyAll1) and clears mOverlayArmed
 * (cMusicSys_ClearOverlayArmed).
 *
 * Only when there is a current song.
 */
void cMusicSys::CancelOverlay()
{
    if (mSongInstance != 0) {
        static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll1((tMonitorCallback)&cMusicSys::WaitLoopBankCallback);
        static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll1((tMonitorCallback)&cMusicSys::OverlayBeatCallback);
        ClearOverlayArmed();
    }
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_OverlayBeatCallback);
#ifdef SKIP_ASM
/**
 * Monitor callback: hands the beat cue to PlayLoopBeat (cMusicSys's virtual slot 1).
 *
 * On gSSXAudio that is cSSXAudio_PlayLoopBeat, which plays the next loop-bank phrase.
 *
 * @param cue  the monitor instance that fired
 */
void cMusicSys::OverlayBeatCallback(cMonitorInstance* cue)
{
    PlayLoopBeat(cue);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_ArmBeatCallback);
#ifdef SKIP_ASM
/**
 * Arms the beat-synchronised overlay callback (cMusicSys_OverlayBeatCallback) for the song ent.
 *
 * The delay is the time to the next beat (cSongInstance_GetTimeToNextBeat); mPtr = mCurrent, mData1 = a random phrase start
 * (cSongInstance_GetRandomPhraseStart), mData2 = the next beat (cSongInstance_GetCurrentBeat + 1), mData3 = the beat length (cSongInstance_GetBeatLength). Only when
 * there is a current song.
 *
 * @param ent  the cSongInstance to time against
 */
void cMusicSys::ArmBeatCallback(cSongInstance* ent)
{
    if (mSongInstance != 0) {
        float beatLength = ent->GetBeatLength();
        float timeToBeat = ent->GetTimeToNextBeat();
        int nextBeat = ent->GetCurrentBeat() + 1;
        int phraseStart = ent->GetRandomPhraseStart();
        static_cast<cBankMonitor*>(this)->MONITOR_Create(
                (int)timeToBeat, (tMonitorCallback)&cMusicSys::OverlayBeatCallback, mSongInstance, phraseStart,
                nextBeat, (int)beatLength, 0);
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_StartOverlay);
#ifdef SKIP_ASM
static inline int cMusicSys_StartOverlay_ready(cBankInstance* e)
{
    return e->mBankStatus == 1;
}

/**
 * Starts the current song's overlay once its loop bank is loaded; returns whether the overlay is running.
 *
 * Sets mOverlayArmed. With mLoopBankState == 1 and the bank record in state 1 it passes the bank handle to the overlay
 * stream (PATH_requestPart(0x11000002, 0, handle)) and sets mLoopBankState = 2. Called by cMusicSys_UpdateSong and the audio
 * update.
 *
 * @return 1 when started or already running, 0 otherwise (also without a song)
 */
int cMusicSys::StartOverlay()
{
    int one = 1;
    if ((char*)mSongInstance == 0) return 0;
    mSongInstance->mOverlayArmed = one;
    int ready = 0;
    cSongInstance* curSong = mSongInstance;
    int st = curSong->mLoopBankState;
    if (st == one) {
        // PORT: pointer arithmetic through int (index first, as retail adds it)
        cBankInstance* bankInst =
            (cBankInstance*)(curSong->mBankIndex * 0x60 + (int)mBank);
        if (cMusicSys_StartOverlay_ready(bankInst)) {
            PATH_requestPart(0x11000002, 0, bankInst->mBankHandle);
            mSongInstance->mLoopBankState = 2;
            ready = 1;
        }
    } else if (st == 2) {
        ready = one;
    }
    return ready;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_RequestOverlay);
#ifdef SKIP_ASM
/**
 * Sets the current song's mOverlayRequested, so cMusicSys_UpdateSong starts its overlay.
 */
void cMusicSys::RequestOverlay()
{
    cSongInstance* curSong = mSongInstance;
    if (((void*)curSong) != 0) {
        curSong->mOverlayRequested = 1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_IsOverlayArmed);
#ifdef SKIP_ASM
/**
 * Returns the current song's mOverlayArmed (set while its overlay is armed), or 0 without a song.
 *
 * @return mOverlayArmed, or 0
 */
int cMusicSys::IsOverlayArmed()
{
    cSongInstance* inner = mSongInstance;
    if (((void*)inner) == 0) {
        return 0;
    }
    return inner->mOverlayArmed;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_ClearOverlayArmed);
#ifdef SKIP_ASM
/**
 * Clears the current song's mOverlayArmed when there is a song.
 */
void cMusicSys::ClearOverlayArmed()
{
    cSongInstance* curSong = mSongInstance;
    if (((void*)curSong) != 0) {
        curSong->mOverlayArmed = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_GetBaseVolume);
#ifdef SKIP_ASM
/**
 * Returns the current song's base volume (mBaseVolume), or 0 without a song.
 *
 * @return the base volume
 */
int cMusicSys::GetBaseVolume()
{
    cSongInstance* curSong = mSongInstance;
    if (((char*)curSong) == 0) {
        return 0;
    }
    return curSong->mBaseVolume;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_WaitLoopBankCallback);
#ifdef SKIP_ASM
/**
 * Monitor callback waiting for the song's loop bank: arms the beat callback once it is loaded.
 *
 * By the bank record's mBankStatus: USED arms cMusicSys_ArmBeatCallback and returns true; LOADING returns false (call again); EMPTY
 * and others return true.
 *
 * @return true when done, false to be called again
 */
bool cMusicSys::WaitLoopBankCallback()
{
    cSongInstance* ent = mSongInstance;
    cBankInstance* table = mBank;
    int state = table[ent->mBankIndex].mBankStatus;
    switch (state) {
    case EMPTY:
        return true;
    case USED:
        ArmBeatCallback(ent);
        return true;
    case LOADING:
        return false;
    default:
        return true;
    }
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_CheckLoopBankCallback);
#ifdef SKIP_ASM
/**
 * Monitor callback: when the song's loop bank is not loaded or not in use, clears mOverlayArmed and ends.
 *
 * The check (mBankStatus USED and SNDbankinuse true) runs inside the critical section.
 *
 * @return true when mOverlayArmed was cleared, false to be called again
 */
bool cMusicSys::CheckLoopBankCallback()
{
    int ok = 0;
    int slot = mSongInstance->mBankIndex;
    cBankManager& other = *static_cast<cStreamSys*>(this);
    SNDSYS_entercritical();
    bool notReady = other.mBank[slot].mBankStatus != USED;
    if (!notReady) {
        ok = SNDbankinuse(other.BANK_Handle(slot)) == true;
    }
    SNDSYS_leavecritical();
    if (ok == 0) {
        mSongInstance->mOverlayArmed = 0;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_GetDuckToLoops__FPv);
#ifdef SKIP_ASM
/**
 * Returns a song's mDuckToLoops (from its cSongConfiguration).
 *
 * @return mDuckToLoops
 */
int cSongInstance::GetDuckToLoops()
{
    return mpConfig->mDuckToLoops;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_GetDuckToLoops);
#ifdef SKIP_ASM
/**
 * Returns the current song's mDuckToLoops while a song is playing, otherwise 1.
 *
 * @return mDuckToLoops, or 1
 */
int cMusicSys::GetDuckToLoops()
{
    if (mSongPlaying != 0) {
        cSongInstance* curSong = mSongInstance;
        if (curSong != 0) {
            return curSong->GetDuckToLoops();
        }
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cSongInstance_GetSedValue);
#ifdef SKIP_ASM
/**
 * Returns a song's mSedValue (from its cSongConfiguration).
 *
 * @return mSedValue
 */
int cSongInstance::GetSedValue()
{
    return mpConfig->mSedValue;
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_GetSedValue);
#ifdef SKIP_ASM
/**
 * Returns the current song's mSedValue while a song is playing, otherwise -1.
 *
 * @return mSedValue, or -1
 */
int cMusicSys::GetSedValue()
{
    if (mSongPlaying != 0) {
        cSongInstance* curSong = mSongInstance;
        if (curSong != 0) {
            return curSong->GetSedValue();
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_GetCurrentSongSedValue__FPv);
#ifdef SKIP_ASM
/**
 * Returns mSedValue of the song configuration at mCurrentSongNum (no playing song needed).
 *
 * @return mSedValue
 */
int cMusicSys::GetCurrentSongSedValue()
{
    cSongConfiguration* config = mSongConfig[mCurrentSongNum];
    return config->mSedValue;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", cMusicSys_GetTimeToNextBeat);
#ifdef SKIP_ASM
/**
 * Returns the time to the current song's next beat (cSongInstance_GetTimeToNextBeat, in the critical section), or 0 when idle.
 *
 * The script engine's beat timer reads it.
 *
 * @return the time in ms
 */
float cMusicSys::GetTimeToNextBeat()
{
    if (mSongPlaying == 0) {
        return 0.0f;
    }
    SNDSYS_entercritical();
    float timeToBeat = mSongInstance->GetTimeToNextBeat();
    SNDSYS_leavecritical();
    return timeToBeat;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_PreviewSong);
#ifdef SKIP_ASM
/**
 * Previews song i: sends its mPreview value as a music event (SendMusicEvent, slot 3) when that is >= 0.
 *
 * The message center's music list calls it on gSSXAudio + 0x118.
 *
 * @param i  the song index
 */
void cMusicSys::PreviewSong(int i)
{
    if (PC_HOOK_HANDLED(music_preview, this, i)) // PC: a pack song plays its own preview (pc/packmusic.cpp)
        return;
    int previewValue = mSongConfig[i]->mPreview;
    if (previewValue >= 0) {
        SendMusicEvent(previewValue);
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_SetSongTag);
#ifdef SKIP_ASM
/**
 * Sets the current song's tag (mSongTag) while a song is playing.
 *
 * The audio code tags songs 101-103 (peak ambience), 201, 301 ("charsel") and 401 ("pktrans").
 *
 * @param songTag  the tag
 */
void cMusicSys::SetSongTag(int songTag)
{
    if (mSongPlaying != 0) {
        cSongInstance* curSong = mSongInstance;
        if (((void*)curSong) != 0) {
            curSong->mSongTag = songTag;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_GetSongTag);
#ifdef SKIP_ASM
/**
 * Returns the current song's tag (mSongTag) while a song is playing, otherwise -1.
 *
 * @return the tag, or -1
 */
int cMusicSys::GetSongTag()
{
    if (mSongPlaying != 0) {
        cSongInstance* curSong = mSongInstance;
        if (((void*)curSong) != 0) {
            return curSong->mSongTag;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_SetHoldEvents);
#ifdef SKIP_ASM
/**
 * Sets the current song's mHoldEvents, which makes cSongInstance_SendMusicEvent ignore unforced music events.
 *
 * @param holdEvents  the new value
 */
void cMusicSys::SetHoldEvents(int holdEvents)
{
    cSongInstance* curSong = mSongInstance;
    if (((void*)curSong) != 0) {
        curSong->mHoldEvents = holdEvents;
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_LoadMPFFile);
#ifdef SKIP_ASM
void ASYNCFILE_cancel_view(void* f) __asm__("ASYNCFILE_cancel");
void ASYNCFILE_release_view(void* f, int a, int b) __asm__("ASYNCFILE_release");
extern "C" void* ASYNCFILE_loadat(void* name, void* buf, int size);
extern "C" void FILE_loadat(void* name, void* buf, int size);

/**
 * Loads an MPF file into mMPFFile (25600 bytes), asynchronously (ASYNCFILE_loadat) or at once (FILE_loadat).
 *
 * A pending async load (mpMpfFile) is cancelled and released first; an async load's handle is kept in mpMpfFile.
 *
 * @param name  the file name
 * @param sync  nonzero to load synchronously
 */
void cMusicSys::LoadMPFFile(void* name, int sync)
{
    if (mpMpfFile != 0) {
        ASYNCFILE_cancel_view(mpMpfFile);
        ASYNCFILE_release_view(mpMpfFile, 0, 0);
    }
    if (sync == 0) {
        mpMpfFile = ASYNCFILE_loadat(name, mMPFFile, 25600);
    } else {
        FILE_loadat(name, mMPFFile, 25600);
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_IsMPFLoaded);
#ifdef SKIP_ASM
int ASYNCFILE_getstatus_view(void*) __asm__("ASYNCFILE_getstatus");

/**
 * Returns whether the MPF file can be used: force set, or the async load (mpMpfFile) reports kASYNCFILE_Done.
 *
 * @param force  nonzero to return true at once
 * @return true when the MPF file can be used
 */
bool cMusicSys::IsMPFLoaded(int force)
{
    void* asyncFile;
    if (force != 0) {
        return true;
    }
    asyncFile = mpMpfFile;
    if (asyncFile != 0 && ASYNCFILE_getstatus_view(asyncFile) == kASYNCFILE_Done) {
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_GetMPFFile__FPv);
#ifdef SKIP_ASM
/**
 * Returns mMPFFile, the music system's MPF data buffer.
 *
 * Only cSongInstance_Update calls it, on gMusicSys, once the MPF load has finished.
 *
 * @return mMPFFile
 */
char* cMusicSys::GetMPFFile()
{
    return mMPFFile;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_IsCurrentSongActive);
#ifdef SKIP_ASM
/**
 * Returns whether the song at mCurrentSongNum is active (its bit in mActiveMap).
 *
 * @return 1 or 0
 */
ulong cMusicSys::IsCurrentSongActive()
{
    return (mActiveMap >> mCurrentSongNum) & 1;
}
#endif
