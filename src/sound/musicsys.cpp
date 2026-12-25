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

// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
tPathPlayer* pathxSND_getPlayer(int slot);

//100%
INCLUDE_ASM("sound/musicsys", OpenStream__9cMusicSysP11SNDPLAYOPTSiiPci);
#ifdef SKIP_ASM
// Opens the music's stream (stream 2) for Pathfinder, with the play options it gives.
int cMusicSys::OpenStream(SNDPLAYOPTS* playOpts, int maxRequests, int maxChunks, char* mem, int size)
{
    gMusicSys->OPTS_Open();
    *gMusicSys->OPTS_Current() = *playOpts;
    gMusicSys->STREAM_CreateInstance(2, 0, mem, size, maxRequests, maxChunks);
    gMusicSys->OPTS_Close();
    return gMusicSys->STREAM_GetHandle(2);
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", PurgeStream__9cMusicSys);
#ifdef SKIP_ASM
/**
 * Purges cStreamSys stream 2 (cStreamSys::STREAM_Purge on gMusicSys's stream system).
 */
void cMusicSys::PurgeStream() {
    gMusicSys->STREAM_Purge(2);
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", __18cSongConfiguration);
#ifdef SKIP_ASM
// What a song has when its section in music.inf doesn't say otherwise.
cSongConfiguration::cSongConfiguration()
    : mNumBankData(0), mBeatsPerMeasure(4), mMeasuresPerBar(2), mPhrasesPerBank(4), mBeatsPerPhrase(8),
      mPhraseAlign(16), mDelayCount(0), mDelayFeedback(90), mDelayTime(100), mDelayLevel(50), mPathlevel(100),
      mAsynclevel(100), mBPM(120.0f), mDuckToLoops(1), mSedValue(-1), mLowPass(0xFFFF), mPreview(-1), mSongBig(1)
{
    strcpy(mPathData, "");
    strcpy(mMusData, "");
    for (int i = 0; i < MUSIC_MAXLOOPFILES; i++) {
        strcpy(mBankData[i], "");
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
INCLUDE_ASM("sound/musicsys", Create__13cSongInstancePCcT1P18cSongConfigurationP12cBankMonitorcPfii);
#ifdef SKIP_ASM
cSongInstance* cSongInstance::Create(const char* basePath, const char* sectionName, cSongConfiguration* config,
                                     cBankMonitor* playOpts, char baseVol, float* volControl, int bankIndex,
                                     int syncLoad)
{
    return new ("SongInstance", 0, 0)
        cSongInstance(basePath, sectionName, config, playOpts, baseVol, volControl, bankIndex, syncLoad);
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", __13cSongInstancePCcT1P18cSongConfigurationP12cBankMonitorcPfii);
#ifdef SKIP_ASM
// The song's streams open here only when it must play at once (syncLoad); otherwise Update opens them.
cSongInstance::cSongInstance(const char* basePath, const char*, cSongConfiguration* config, cBankMonitor* playOpts,
                             char baseVol, float* volControl, int bankIndex, int syncLoad)
    : mHandle(-1), mpPathfinderStream(0), mpPathfinderOverlay(0), mStreamsOpen(0), mPendingEvent(kNoPendingEvent),
      mBankIndex(bankIndex), mLoopBankState(0), mpVolumeControl(volControl), mBaseVolume(baseVol),
      mFadingOut(0), mOverlayArmed(0), mOverlayRequested(0), mVolumeEnabled(1), mSongTag(-1), mHoldEvents(0)
{
    mLowPassCutoff = playOpts->OPTS_Current()->lowpasscutoff;
    mpPathfinderStream = (char*)operator_new(0x37000, "PathfinderStream", 0, 0);
    mpPathfinderOverlay = (char*)operator_new(PATH_getPlayerMemSize(1, 0), "PathfinderOverlay", 0, 0);
    playOpts->OPTS_ScaleVol(config->mPathlevel * 0.01f);
    if (config->mSongBig == cSongConfiguration::kMusicBig) {
        sprintf(mPath, "%s%s%s", "data/", "audio/music.big", basePath);
    } else {
        sprintf(mPath, "%s%s%s", "data/", "audio/music2.big", basePath);
    }
    PC_HOOK(music_song_path, mPath, config); // PC: a pack song's folder (pc/packmusic.cpp)
    mpConfig = config;
    mPlayOpts = *playOpts->OPTS_Current();
    char mpfPath[0x100];
    sprintf(mpfPath, "%s%s", mPath, config->mPathData);
    gMusicSys->LoadMPFFile(mpfPath, syncLoad);
    if (syncLoad) {
        Update(1);
    }
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", _$_13cSongInstance);
#ifdef SKIP_ASM
/**
 * Destroys a cSongInstance: cancels its overlay bank load, closes its Pathfinder streams and frees its buffers.
 *
 * Cancels the async load of bank mBankIndex (cAsyncSys::ASYNCSYS_Cancel), closes the main path stream (PATH_closeVoice
 * with 0x11000001) and, when the song has loop banks (mNumBankData > 0), the overlay (0x11000002), and frees the stream
 * and overlay buffers (mpPathfinderStream, mpPathfinderOverlay). Called with 3 by cMusicSys::StopSong and the cMusicSys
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
INCLUDE_ASM("sound/musicsys", Pause__13cSongInstance);
#ifdef SKIP_ASM
extern "C" int GetStreamHandle__13cSongInstance(cSongInstance* self);

/**
 * Pauses a song: sets its main stream's pitch multiplier to 0 and pauses the overlay (PATH_setPaused(.., 1)).
 *
 * The pitch change runs inside the critical section and only when the stream has a handle (cSongInstance::GetStreamHandle).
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
INCLUDE_ASM("sound/musicsys", Resume__13cSongInstance);
#ifdef SKIP_ASM
/**
 * Resumes a song paused by cSongInstance::Pause: pitch multiplier 0x1000 and PATH_setPaused(0x11000002, 0).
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
INCLUDE_ASM("sound/musicsys", SendMusicEvent__13cSongInstanceii);
#ifdef SKIP_ASM
extern "C" void PATH_postEvent(int id, short v);

/**
 * Sends a music event to the song's Pathfinder players (PATH_postEvent(-1, v)), or parks it until they open.
 *
 * Does nothing while mHoldEvents is set unless force is. Without open streams (mStreamsOpen 0) the event is kept in
 * mPendingEvent (only when none is parked yet); cSongInstance::Update sends it with force after opening them. Reached from
 * cMusicSys's slot 3 (cMusicSys::SendMusicEvent).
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
INCLUDE_ASM("sound/musicsys", SetVolume__13cSongInstancei);
#ifdef SKIP_ASM
/**
 * Sets the volume of the main path stream (0x11000001) with PATH_setVolume. cMusicSys::SetVolume calls it with a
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
INCLUDE_ASM("sound/musicsys", SetLowPass__13cSongInstancei);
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
INCLUDE_ASM("sound/musicsys", Update__13cSongInstancei);
#ifdef SKIP_ASM
extern "C" bool IsMPFLoaded__9cMusicSysi(cMusicSys* self, int force);


/**
 * Updates a song: opens its Pathfinder streams once the MPF file is loaded, then keeps the low-pass and volume set.
 *
 * While the streams are closed (mStreamsOpen 0) it waits for the MPF load (cMusicSys::IsMPFLoaded, unless force), sets
 * mStreamsOpen, passes cMusicSys::mMPFFile to Pathfinder (func_003D2350) and opens the main path stream
 * "<mPath><mMusData>" (func_003D25F0(0x11000001, .., 500, &mPlayOpts, 2, 150, mpPathfinderStream, 0x37000)) and, with
 * loop banks, the overlay "<mPath><mBankData[0]>" (0x11000002, 10 requests, the 0x6A400-byte mpPathfinderOverlay
 * buffer); a parked event (mPendingEvent) is then sent with force (cSongInstance::SendMusicEvent).
 *
 * Once open it applies the song's mLowPass (cSongInstance::SetLowPass) and, unless fading out (mFadingOut) or mVolumeEnabled is 0,
 * sets the stream volume (SNDSTRM_setVolume) to base volume (mBaseVolume) x mPathlevel / 100 x the volume control
 * (mpVolumeControl, when set) x gMusicScaling, clamped to 0..127. Called by the constructor with force and by
 * cMusicSys::UpdateSong.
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
INCLUDE_ASM("sound/musicsys", SetOverlayLevel__13cSongInstanceSc);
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
INCLUDE_ASM("sound/musicsys", FadeOut__13cSongInstancef);
#ifdef SKIP_ASM
/**
 * Fades the song's main stream out to 0 over t seconds (SNDSTRM_fadeVolume) and marks it fading (mFadingOut = 1).
 *
 * The fade runs inside the critical section, only when the stream has a handle; cSongInstance::Update stops applying the volume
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
INCLUDE_ASM("sound/musicsys", GetStreamHandle__13cSongInstance);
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
INCLUDE_ASM("sound/musicsys", GetRandomLoopBank__13cSongInstance);
#ifdef SKIP_ASM
/**
 * Returns a random loop-bank index for the song: cSoundSys::SndRand() modulo its config's mNumBankData.
 *
 * cMusicSys::LoadRandomLoopBank uses it to pick the overlay bank.
 *
 * @return the bank index
 */
int cSongInstance::GetRandomLoopBank()
{
    return SoundSys->SndRand() % (unsigned int)mpConfig->mNumBankData;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", GetRandomPhraseStart__13cSongInstance);
#ifdef SKIP_ASM
/**
 * Returns a random phrase start for the song: (SndRand % (mPhrasesPerBank - 1)) x mPhraseAlign.
 *
 * Used as mData1 of the beat-synchronised overlay callback armed by cMusicSys::ArmBeatCallback.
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
INCLUDE_ASM("sound/musicsys", GetPathStatus__13cSongInstance);
#ifdef SKIP_ASM
extern "C" void PATH_status(int, void*);

/**
 * Returns word 9 of the main path stream's status (PATH_status(0x11000001)).
 *
 * cSSXAudio::PostMusicRequest treats -1 as no playing stream.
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
INCLUDE_ASM("sound/musicsys", GetStreamStatus__13cSongInstancePv);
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
INCLUDE_ASM("sound/musicsys", GetRequestStatus__13cSongInstancePv);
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
 * Gets the stream status first (cSongInstance::GetStreamStatus) and uses its second word as the request handle.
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
INCLUDE_ASM("sound/musicsys", GetPlayPosition__13cSongInstance);
#ifdef SKIP_ASM
/**
 * Returns the song's play position in ms: the current request's position while it plays (kSNDREQUEST_Playing), else 0.
 *
 * Reads the request status through cSongInstance::GetRequestStatus.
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
INCLUDE_ASM("sound/musicsys", GetTimeToEnd__13cSongInstance);
#ifdef SKIP_ASM
extern "C" float GetBarLength__13cSongInstance(cSongInstance* self);

/**
 * Returns the current request's length while it plays (kSNDREQUEST_Playing), otherwise one bar's length
 * (cSongInstance::GetBarLength).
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
INCLUDE_ASM("sound/musicsys", GetBeatLength__13cSongInstance);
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
INCLUDE_ASM("sound/musicsys", GetBarLength__13cSongInstance);
#ifdef SKIP_ASM
/**
 * Returns the song's bar length in ms: beat length (cSongInstance::GetBeatLength) x mBeatsPerMeasure x mMeasuresPerBar.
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
INCLUDE_ASM("sound/musicsys", GetTimeToNextBeat__13cSongInstance);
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
INCLUDE_ASM("sound/musicsys", GetCurrentBeat__13cSongInstance);
#ifdef SKIP_ASM
/**
 * Returns the song's current beat number: play position (cSongInstance::GetPlayPosition) / beat length (cSongInstance::GetBeatLength).
 *
 * @return the beat index
 */
int cSongInstance::GetCurrentBeat()
{
    return (int)(GetPlayPosition() / GetBeatLength());
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", IsLoopBankReady__13cSongInstanceP12cBankManager);
#ifdef SKIP_ASM
// Ready: a loop is waiting for its beat, or one plays from the song's bank.
bool cSongInstance::IsLoopBankReady(cBankManager* bankManager)
{
    if (!mOverlayArmed) {
        if (!bankManager->BANK_InUse(mBankIndex)) {
            return false;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", ApplyDelay__13cSongInstanceP9cMusicSys);
#ifdef SKIP_ASM
// Gives the sound that is being set up the song's echo. The configuration's level is not used.
void cSongInstance::ApplyDelay(cMusicSys* music)
{
    music->OPTS_DelayCount(mpConfig->mDelayCount);
    music->OPTS_DelayFeedback(mpConfig->mDelayFeedback);
    music->OPTS_DelayTime(mpConfig->mDelayTime);
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", cMusicSys_cMusicSys);
#ifdef SKIP_ASM
extern char str_BPM[];

// Reads the song list, data/config/music.inf: a section a song, up to 64 of them.
cMusicSys::cMusicSys(int maxBanks, int maxStreams, int audioMode)
    : cSoundSys(audioMode), cBankManager(maxBanks, audioMode), cStreamSys(maxBanks, maxStreams, audioMode),
      mNumSongs(0), mNumActiveSongs(0), mNumFESongs(0), mCurrentSongNum(0), mActiveMap(0), mSongInstance(0),
      mSongPlaying(0), mpMpfFile(0), mShortcut(0)
{
    gMusicSys = this;
    mMPFFile = new ("MPF data file", 0, 0) char[25600];
    for (int song = 0; song < kMaxSongs; song++) {
        for (int category = 0; category < 5; category++) {
            mCategory[song][category] = 0;
        }
    }
    for (int category = 0; category < 5; category++) {
        mCategoryCount[category] = 0;
    }
    for (int song = 0; song < kMaxSongs; song++) {
        strcpy(mDisplaySongName[song], "");
        strcpy(mDisplaySongArtist[song], "");
        strcpy(mDisplaySongAlbum[song], "");
    }
    FileParser musicInf(musicInfPath, 0x100);
    musicInf.Reset();
    if (musicInf.FindSection("GLOBAL")) {
        while (!musicInf.IsEOF()) {
            musicInf.GetName();
            musicInf.AssignString("BASEPATH", mBasePath);
        }
    }
    musicInf.Reset();
    mNumSongs = 0;
    mNumFESongs = 0;
    char fileName[0x20];
    int addToFE;
    int category;
    int value;
    float bpm;
    while (mNumSongs < kMaxSongs) {
        char* section = musicInf.FindNextSection();
        if (section == 0) {
            break;
        }
        if (strcasecmp(section, "GLOBAL") == 0) {
            continue;
        }
        // Not SONG_BIT: its constant would leave the loop, which retail's does not.
        tSongMaskS bit = 1;
        bit = bit << mNumSongs;
        mActiveMap |= bit;
        strcpy(mSongName[mNumSongs], section);
        cSongConfiguration* songConfig = new ("cSongConfiguration", 0, 0) cSongConfiguration;
        mSongConfig[mNumSongs] = songConfig;
        while (!musicInf.IsEOF()) {
            char* key = musicInf.GetName();
            if (strcasecmp(key, "TITLE") == 0) {
                musicInf.AssignString("TITLE", mDisplaySongName[mNumSongs]);
            } else if (strcasecmp(key, "ARTIST") == 0) {
                musicInf.AssignString("ARTIST", mDisplaySongArtist[mNumSongs]);
            } else if (strcasecmp(key, "ALBUM") == 0) {
                musicInf.AssignString("ALBUM", mDisplaySongAlbum[mNumSongs]);
            } else if (strcasecmp(key, "ADDTOFE") == 0) {
                musicInf.AssignInt("ADDTOFE", &addToFE);
                if (addToFE == true) {
                    mNumFESongs++;
                }
            } else if (strcasecmp(key, "CATEGORY") == 0) {
                musicInf.AssignInt("CATEGORY", &category);
                if (category < 5) {
                    mCategory[mNumSongs][category] = 1;
                }
            } else if (strcasecmp(key, "PATHDATA") == 0) {
                musicInf.AssignString("PATHDATA", fileName);
                strcpy(mSongConfig[mNumSongs]->mPathData, fileName);
            } else if (strcasecmp(key, "MUSDATA") == 0) {
                musicInf.AssignString("MUSDATA", fileName);
                strcpy(mSongConfig[mNumSongs]->mMusData, fileName);
            } else if (strcasecmp(key, "LOOPDATA") == 0) {
                musicInf.AssignString("LOOPDATA", fileName);
                strcpy(mSongConfig[mNumSongs]->mBankData[mSongConfig[mNumSongs]->mNumBankData],
                       fileName);
                mSongConfig[mNumSongs]->mNumBankData++;
            } else if (strcasecmp(key, "BeatsPerMeasure") == 0) {
                musicInf.AssignInt("BeatsPerMeasure", &value);
                mSongConfig[mNumSongs]->mBeatsPerMeasure = value;
            } else if (strcasecmp(key, "MeasuresPerBar") == 0) {
                musicInf.AssignInt("MeasuresPerBar", &value);
                mSongConfig[mNumSongs]->mMeasuresPerBar = value;
            } else if (strcasecmp(key, "PhrasesPerBank") == 0) {
                musicInf.AssignInt("PhrasesPerBank", &value);
                mSongConfig[mNumSongs]->mPhrasesPerBank = value;
            } else if (strcasecmp(key, "BeatsPerPhrase") == 0) {
                musicInf.AssignInt("BeatsPerPhrase", &value);
                mSongConfig[mNumSongs]->mBeatsPerPhrase = value;
            } else if (strcasecmp(key, "PhraseAlign") == 0) {
                musicInf.AssignInt("PhraseAlign", &value);
                mSongConfig[mNumSongs]->mPhraseAlign = value;
            } else if (strcasecmp(key, "DelayCount") == 0) {
                musicInf.AssignInt("DelayCount", &value);
                mSongConfig[mNumSongs]->mDelayCount = value;
            } else if (strcasecmp(key, "DelayFeedback") == 0) {
                musicInf.AssignInt("DelayFeedback", &value);
                mSongConfig[mNumSongs]->mDelayFeedback = value;
            } else if (strcasecmp(key, "DelayTime") == 0) {
                musicInf.AssignInt("DelayTime", &value);
                mSongConfig[mNumSongs]->mDelayTime = value;
            } else if (strcasecmp(key, "DelayLevel") == 0) {
                musicInf.AssignInt("DelayLevel", &value);
                mSongConfig[mNumSongs]->mDelayLevel = value;
            } else if (strcasecmp(key, "Pathlevel") == 0) {
                musicInf.AssignInt("Pathlevel", &value);
                mSongConfig[mNumSongs]->mPathlevel = value;
            } else if (strcasecmp(key, "Asynclevel") == 0) {
                musicInf.AssignInt("Asynclevel", &value);
                mSongConfig[mNumSongs]->mAsynclevel = value;
            } else if (strcasecmp(key, str_BPM) == 0) {
                musicInf.AssignFloat(str_BPM, &bpm);
                mSongConfig[mNumSongs]->mBPM = bpm;
            } else if (strcasecmp(key, "SEDVALUE") == 0) {
                musicInf.AssignInt("SEDVALUE", &value);
                mSongConfig[mNumSongs]->mSedValue = value;
            } else if (strcasecmp(key, "LOWPASS") == 0) {
                musicInf.AssignInt("LOWPASS", &value);
                mSongConfig[mNumSongs]->mLowPass = value;
            } else if (strcasecmp(key, "DUCKTOLOOPS") == 0) {
                musicInf.AssignInt("DUCKTOLOOPS", &value);
                mSongConfig[mNumSongs]->mDuckToLoops = value;
            } else if (strcasecmp(key, "PREVIEW") == 0) {
                musicInf.AssignInt("PREVIEW", &value);
                mSongConfig[mNumSongs]->mPreview = value;
            } else if (strcasecmp(key, "SONGBIG") == 0) {
                musicInf.AssignInt("SONGBIG", &value);
                mSongConfig[mNumSongs]->mSongBig = value;
            }
        }
        mNumSongs++;
    }
    PC_HOOK(music_songs, this); // PC: the song packs' songs (pc/packmusic.cpp)
}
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
INCLUDE_ASM("sound/musicsys", PlaySong__9cMusicSysPCciPfi);
#ifdef SKIP_ASM
void cMusicSys::PlaySong(const char* songName, int bankIndex, float* volumeControl, int syncLoad)
{
    OPTS_Open();
    OPTS_VolControl(volumeControl);
    StartSong(songName, bankIndex, syncLoad);
    OPTS_Close();
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", StartSong__9cMusicSysPCcii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Starts a song by its name in music.inf, or without one the current song, with the options set before it. Likely
// bug: a name that isn't in the list reads mSongConfig[-1].
void cMusicSys::StartSong(const char* songName, int bankIndex, int syncLoad)
{
    StopSong();
    char baseVol = OPTS_GetVol();
    float* volControl = OPTS_GetVolControl();
    if (volControl != 0) {
        OPTS_Vol((char)(int)MaxOf(MinOf(baseVol * *volControl, 127.0f), 0.0f));
    }
    if (songName != 0) {
        int song = mNumSongs - 1;
        while (song >= 0) {
            if (strcmp(mSongName[song], songName) == 0) {
                break;
            }
            song--;
        }
        mCurrentSongNum = song;
        mSongInstance = cSongInstance::Create(mBasePath, songName, mSongConfig[song], this, baseVol, volControl,
                                              bankIndex, syncLoad);
    } else {
        mSongInstance = cSongInstance::Create(mBasePath, mSongName[mCurrentSongNum], mSongConfig[mCurrentSongNum], this,
                                              baseVol, volControl, bankIndex, syncLoad);
    }
    LoadRandomLoopBank();
    mMusicState = -1;
    mSongPlaying = 1;
    PC_HOOK(music_song, this); // PC: the music's trace counts the song (pc/net/netglue.cpp)
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", PauseSong__9cMusicSys);
#ifdef SKIP_ASM
/**
 * Pauses the current song (cSongInstance::Pause) when there is one.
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
INCLUDE_ASM("sound/musicsys", ResumeSong__9cMusicSys);
#ifdef SKIP_ASM
/**
 * Resumes the current song (cSongInstance::Resume) when there is one.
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
INCLUDE_ASM("sound/musicsys", StopSong__9cMusicSys);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Stops the current song: cancels its callbacks, unloads its overlay bank and destroys it.
 *
 * Cancels its monitor callbacks cMusicSys::WaitLoopBankCallback, cMusicSys::OverlayBeatCallback and
 * cMusicSys::CheckLoopBankCallback (cMonitor_MONITOR_DestroyAll1), cancels and unloads bank mBankIndex
 * (cAsyncSys::ASYNCSYS_Cancel, cBankManager::BANK_UnLoad), resumes the song (cMusicSys::ResumeSong), clears mSongPlaying, destroys mCurrent
 * (cSongInstance::~cSongInstance with 3) and clears it.
 */
void cMusicSys::StopSong()
{
    static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll((tMonitorCallback)&cMusicSys::WaitLoopBankCallback);
    static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll((tMonitorCallback)&cMusicSys::OverlayBeatCallback);
    static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll((tMonitorCallback)&cMusicSys::CheckLoopBankCallback);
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
INCLUDE_ASM("sound/musicsys", SendMusicEvent__9cMusicSysi);
#ifdef SKIP_ASM
/**
 * cMusicSys virtual slot 3: sends a music event to the current song (cSongInstance::SendMusicEvent, not forced) while playing.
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
INCLUDE_ASM("sound/musicsys", SetMusicState__9cMusicSysi);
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
INCLUDE_ASM("sound/musicsys", SetVolume__9cMusicSysi);
#ifdef SKIP_ASM
/**
 * Calls cSongInstance::SetVolume on the current song while playing.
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
INCLUDE_ASM("sound/musicsys", SetBaseVolume__9cMusicSysSc);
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
INCLUDE_ASM("sound/musicsys", SetVolumeEnabled__9cMusicSysi);
#ifdef SKIP_ASM
/**
 * Sets the current song's mVolumeEnabled, which cSongInstance::Update and cSongInstance::SetOverlayLevel need set to apply volume and level.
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
INCLUDE_ASM("sound/musicsys", SetLowPass__9cMusicSysi);
#ifdef SKIP_ASM
/**
 * Sets the current song's low-pass cutoff (cSongInstance::SetLowPass) while a song is playing.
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
INCLUDE_ASM("sound/musicsys", SetOverlayLevel__9cMusicSysSc);
#ifdef SKIP_ASM
/**
 * Sets the current song's overlay level (cSongInstance::SetOverlayLevel) while a song is playing.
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
INCLUDE_ASM("sound/musicsys", FadeOut__9cMusicSysf);
#ifdef SKIP_ASM
/**
 * Fades the current song out over fadeTime seconds (cSongInstance::FadeOut) while a song is playing.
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
INCLUDE_ASM("sound/musicsys", FadeBaseVolume__9cMusicSysScf);
#ifdef SKIP_ASM
/**
 * Starts a base-volume fade of the current song to target over duration seconds, stepped by cMusicSys::StepBaseVolumeFade.
 *
 * When the song's mBaseVolume differs it sets mFadeTarget = target, mFadeVolume = the current value and mFadeStep =
 * ((target - current) / 25) / duration (integer division first, so differences below 25 give no step) and arms
 * cMusicSys::StepBaseVolumeFade every 40 ms.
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
INCLUDE_ASM("sound/musicsys", StepBaseVolumeFade__9cMusicSys);
#ifdef SKIP_ASM
/**
 * Monitor callback stepping the base-volume fade started by cMusicSys::FadeBaseVolume (adds mFadeStep to mFadeVolume).
 *
 * Writes the new value to the current song's mBaseVolume and returns false while short of the target (mFadeTarget);
 * then writes the target and returns true. cMusicSys::FadeBaseVolume arms it.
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
INCLUDE_ASM("sound/musicsys", ClearActiveSongs__9cMusicSys);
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
INCLUDE_ASM("sound/musicsys", AddActiveSongByName__9cMusicSysPCc);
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
INCLUDE_ASM("sound/musicsys", AddActiveSong__9cMusicSysi);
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
 * cMusicSys::SetActiveSongs calls it after setting songs from a mask, and the play-list selection in ssxAudio after loading a
 * list's SONG entries; the body is empty in this build.
 */
void func_002B4060(void* self)
{
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", getActiveMap__9cMusicSys);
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
INCLUDE_ASM("sound/musicsys", SetActiveSongs__9cMusicSysUl);
#ifdef SKIP_ASM
/**
 * Sets the active songs from a mask over the first mNumFESongs songs (cMusicSys::ClearActiveSongs, then cMusicSys::AddActiveSong).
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
INCLUDE_ASM("sound/musicsys", GetSongTitle__9cMusicSysi);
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
INCLUDE_ASM("sound/musicsys", GetSongArtist__9cMusicSysi);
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
INCLUDE_ASM("sound/musicsys", GetSongAlbum__9cMusicSysi);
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
INCLUDE_ASM("sound/musicsys", SelectActiveSong__9cMusicSysi);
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
INCLUDE_ASM("sound/musicsys", PrevActiveSong__9cMusicSysii);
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
INCLUDE_ASM("sound/musicsys", NextActiveSong__9cMusicSysii);
#ifdef SKIP_ASM
/**
 * Moves mCurrentSongNum on to the next active song (wrapping), optionally within category kind.
 *
 * The category applies only when filter is set and mCategoryCount[kind] is nonzero. cSSXAudio::PickRandomSong uses it to pick a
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
INCLUDE_ASM("sound/musicsys", UpdateSong__9cMusicSys);
#ifdef SKIP_ASM
extern "C" void StartOverlay__9cMusicSys(void*);

/**
 * Updates the current song (cSongInstance::Update without force) and starts its overlay (cMusicSys::StartOverlay) when mOverlayRequested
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
INCLUDE_ASM("sound/musicsys", LoadRandomLoopBank__9cMusicSys);
#ifdef SKIP_ASM
/**
 * Loads a random loop bank of the current song into its cBankManager bank (cBankManager::BANK_AsyncLoad) and sets
 * mLoopBankState to 1.
 *
 * Only when the song has loop banks; the file is "<mPath><mBankData[n]>" with n from cSongInstance::GetRandomLoopBank.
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
INCLUDE_ASM("sound/musicsys", ArmOverlay__9cMusicSys);
#ifdef SKIP_ASM
/**
 * Arms the callback cMusicSys::WaitLoopBankCallback at once and sets mOverlayArmed, when the current song's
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
INCLUDE_ASM("sound/musicsys", CancelOverlay__9cMusicSys);
#ifdef SKIP_ASM
extern "C" void ClearOverlayArmed__9cMusicSys(cMusicSys* self);

/**
 * Cancels the song's callbacks cMusicSys::WaitLoopBankCallback and cMusicSys::OverlayBeatCallback
 * (cMonitor_MONITOR_DestroyAll1) and clears mOverlayArmed
 * (cMusicSys::ClearOverlayArmed).
 *
 * Only when there is a current song.
 */
void cMusicSys::CancelOverlay()
{
    if (mSongInstance != 0) {
        static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll((tMonitorCallback)&cMusicSys::WaitLoopBankCallback);
        static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll((tMonitorCallback)&cMusicSys::OverlayBeatCallback);
        ClearOverlayArmed();
    }
}
#endif
//100%
INCLUDE_ASM("sound/musicsys", OverlayBeatCallback__9cMusicSysP16cMonitorInstance);
#ifdef SKIP_ASM
/**
 * Monitor callback: hands the beat cue to PlayLoopBeat (cMusicSys's virtual slot 1).
 *
 * On gSSXAudio that is cSSXAudio::PlayLoopBeat, which plays the next loop-bank phrase.
 *
 * @param cue  the monitor instance that fired
 */
void cMusicSys::OverlayBeatCallback(cMonitorInstance* cue)
{
    PlayLoopBeat(cue);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/musicsys", ArmBeatCallback__9cMusicSysP13cSongInstance);
#ifdef SKIP_ASM
/**
 * Arms the beat-synchronised overlay callback (cMusicSys::OverlayBeatCallback) for the song ent.
 *
 * The delay is the time to the next beat (cSongInstance::GetTimeToNextBeat); mPtr = mCurrent, mData1 = a random phrase start
 * (cSongInstance::GetRandomPhraseStart), mData2 = the next beat (cSongInstance::GetCurrentBeat + 1), mData3 = the beat length (cSongInstance::GetBeatLength). Only when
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
INCLUDE_ASM("sound/musicsys", StartOverlay__9cMusicSys);
#ifdef SKIP_ASM
static inline int cMusicSys_StartOverlay_ready(cBankInstance* e)
{
    return e->mBankStatus == 1;
}

/**
 * Starts the current song's overlay once its loop bank is loaded; returns whether the overlay is running.
 *
 * Sets mOverlayArmed. With mLoopBankState == 1 and the bank record in state 1 it passes the bank handle to the overlay
 * stream (PATH_requestPart(0x11000002, 0, handle)) and sets mLoopBankState = 2. Called by cMusicSys::UpdateSong and the audio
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
INCLUDE_ASM("sound/musicsys", RequestOverlay__9cMusicSys);
#ifdef SKIP_ASM
/**
 * Sets the current song's mOverlayRequested, so cMusicSys::UpdateSong starts its overlay.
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
INCLUDE_ASM("sound/musicsys", IsOverlayArmed__9cMusicSys);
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
INCLUDE_ASM("sound/musicsys", ClearOverlayArmed__9cMusicSys);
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
INCLUDE_ASM("sound/musicsys", GetBaseVolume__9cMusicSys);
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
INCLUDE_ASM("sound/musicsys", WaitLoopBankCallback__9cMusicSys);
#ifdef SKIP_ASM
/**
 * Monitor callback waiting for the song's loop bank: arms the beat callback once it is loaded.
 *
 * By the bank record's mBankStatus: USED arms cMusicSys::ArmBeatCallback and returns true; LOADING returns false (call again); EMPTY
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
INCLUDE_ASM("sound/musicsys", CheckLoopBankCallback__9cMusicSys);
#ifdef SKIP_ASM
// Called until nothing plays from the song's bank any more, which is when the next loop may be armed.
bool cMusicSys::CheckLoopBankCallback()
{
    int bank = mSongInstance->mBankIndex;
    if (!BANK_InUse(bank)) {
        mSongInstance->mOverlayArmed = 0;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", GetDuckToLoops__13cSongInstance);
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
INCLUDE_ASM("sound/musicsys", GetDuckToLoops__9cMusicSys);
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
INCLUDE_ASM("sound/musicsys", GetSedValue__13cSongInstance);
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
INCLUDE_ASM("sound/musicsys", GetSedValue__9cMusicSys);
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
INCLUDE_ASM("sound/musicsys", GetCurrentSongSedValue__9cMusicSys);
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
INCLUDE_ASM("sound/musicsys", GetTimeToNextBeat__9cMusicSys);
#ifdef SKIP_ASM
/**
 * Returns the time to the current song's next beat (cSongInstance::GetTimeToNextBeat, in the critical section), or 0 when idle.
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
INCLUDE_ASM("sound/musicsys", PreviewSong__9cMusicSysi);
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
INCLUDE_ASM("sound/musicsys", SetSongTag__9cMusicSysi);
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
INCLUDE_ASM("sound/musicsys", GetSongTag__9cMusicSys);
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
INCLUDE_ASM("sound/musicsys", SetHoldEvents__9cMusicSysi);
#ifdef SKIP_ASM
/**
 * Sets the current song's mHoldEvents, which makes cSongInstance::SendMusicEvent ignore unforced music events.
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
INCLUDE_ASM("sound/musicsys", LoadMPFFile__9cMusicSysPvi);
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
INCLUDE_ASM("sound/musicsys", IsMPFLoaded__9cMusicSysi);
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
INCLUDE_ASM("sound/musicsys", GetMPFFile__9cMusicSys);
#ifdef SKIP_ASM
/**
 * Returns mMPFFile, the music system's MPF data buffer.
 *
 * Only cSongInstance::Update calls it, on gMusicSys, once the MPF load has finished.
 *
 * @return mMPFFile
 */
char* cMusicSys::GetMPFFile()
{
    return mMPFFile;
}
#endif

//100%
INCLUDE_ASM("sound/musicsys", IsCurrentSongActive__9cMusicSys);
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
