#include "common.h"
#include "minmax.h"
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "be/be.h"
#include "be/bedbprofile.h"
#include "be/beintnewrace.h"
#include "be/beintoption.h"
#include "be/beintplayer.h"
#include "bx/bxutil.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#include "sound/audiointerface.h"
#include "sound/songinstance.h"
#include "sound/ssxaudio.h"
#include "sound/ssxaudiohelpers.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "worldpainter/worldpainterquery.h"

// cSSXAudio's music: which song plays when, on the radio and at the peaks, and how it follows a jump, a crash, a
// station or a menu. A song has "states", sections that its own data (data/config/*.mpf) connects; SetMusicState asks
// for one. Several functions were first matched in peak3project's fork (GitHub).

//100%
INCLUDE_ASM("sound/ssxMusic", SetRadioMode__9cSSXAudioi);
#ifdef SKIP_ASM
// Another kind of radio. The song stops only when it doesn't belong to the new kind.
void cSSXAudio::SetRadioMode(int mode)
{
    if (mRadioModeID == mode) {
        return;
    }
    mRadioModeID = (eRadioModeID)mode;
    switch (mode) {
    case kRADIOMODE_RADIO: {
        SetActiveSongs(SONG_MASK_S64(mDefaultActiveMap));
        SetDJSpeech(IsDJSpeechWanted());
        if (!cAudioInterface::isInGame()) {
            return;
        }
        if (!mSongPlaying) {
            return;
        }
        int tag = GetSongTag();
        if (tag != kSONGTAG_Peak1Amb && tag != kSONGTAG_Peak2Amb && tag != kSONGTAG_Peak3Amb) {
            return;
        }
        PickRandomSong();
        StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
        break;
    }
    case kRADIOMODE_REQUESTLINE:
    case kRADIOMODE_PLAYLIST: {
        SetActiveSongs(SONG_MASK_S64(mRadioPlayList));
        SetDJSpeech(IsDJSpeechWanted());
        if (SONG_MASK_S64(mRadioPlayList) == 0) {
            return;
        }
        if (!cAudioInterface::isInGame()) {
            return;
        }
        if (!mSongPlaying) {
            return;
        }
        int tag = GetSongTag();
        if (tag == kSONGTAG_Peak1 || tag == kSONGTAG_Peak2 || tag == kSONGTAG_Peak3) {
            return;
        }
        if (IsCurrentSongActive() != 0 && tag != kSONGTAG_CharSel) {
            return;
        }
        PickRandomSong();
        StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
        break;
    }
    case kRADIOMODE_MOUNTAIN: {
        SetDJSpeech(0);
        if (!cAudioInterface::isInGame()) {
            return;
        }
        int tag = GetSongTag();
        if (tag == kSONGTAG_Peak1Amb || tag == kSONGTAG_Peak2Amb || tag == kSONGTAG_Peak3Amb) {
            return;
        }
        StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
        mInBigChallenge = 0;
        mCurBigChallengeType = 0;
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", SetRadioPlayList__9cSSXAudiol);
#ifdef SKIP_ASM
// Changes the song if the one that plays is not on the playlist.
static inline void FollowPlayList(cSSXAudio* audio)
{
    if (!cAudioInterface::isInGame()) {
        return;
    }
    if (!audio->mSongPlaying) {
        return;
    }
    int tag = audio->GetSongTag();
    if (tag == kSONGTAG_Peak1 || tag == kSONGTAG_Peak2 || tag == kSONGTAG_Peak3) {
        return;
    }
    if (audio->IsCurrentSongActive() != 0 && tag != kSONGTAG_CharSel) {
        return;
    }
    audio->PickRandomSong();
    audio->StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
}

// Another list for the radio, which follows it at once in the modes that play from it.
void cSSXAudio::SetRadioPlayList(tSongMaskS songs)
{
    if (SONG_MASK_S64(mRadioPlayList) != songs) {
        SONG_MASK_S64(mRadioPlayList) = songs;
        if (mRadioModeID == kRADIOMODE_REQUESTLINE || mRadioModeID == kRADIOMODE_PLAYLIST) {
            SetActiveSongs(songs);
            FollowPlayList(this);
        }
    } else {
        if (mRadioModeID == kRADIOMODE_REQUESTLINE || mRadioModeID == kRADIOMODE_PLAYLIST) {
            FollowPlayList(this);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", PlayLoopBeat__9cSSXAudioP16cMonitorInstance);
#ifdef SKIP_ASM
// Plays the next beat of the loop laid over the song in a long jump, and comes back when that beat is over. The monitor
// carries the song, the first patch of a phrase, the beat and its length.
int cSSXAudio::PlayLoopBeat(cMonitorInstance* cue)
{
    int phraseStart = cue->mData1;
    int& beatIndex = cue->mData2;
    int beatLength = cue->mData3;
    cSongInstance* song = (cSongInstance*)cue->mPtr;
    cSongConfiguration* config = song->mpConfig;
    int bank = song->mBankIndex;
    int level = config->mAsynclevel;
    int beatsPerPhrase = config->mBeatsPerPhrase;
    if (beatIndex >= beatsPerPhrase) {
        beatIndex = 0;
    }
    if (beatIndex < beatsPerPhrase) {
        int beat = beatIndex;
        while (beat < 0) {
            beat += beatsPerPhrase;
        }
        SFX_Begin(bank, phraseStart + beat);
        OPTS_VolControl(&mOverlayLevel);
        OPTS_ScaleVol((float)level * 0.01f);
        MUSIC_SetDelay();
        SFX_End();
        beatIndex++;
        cue->mCountReset = beatLength;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", SetJumpCountdown__9cSSXAudioi);
#ifdef SKIP_ASM
// UpdateAirTimeVolume counts it down; nothing else reads it.
void cSSXAudio::SetJumpCountdown(int val)
{
    mJumpCountdown = val;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", UpdateAirTimeVolume__9cSSXAudio);
#ifdef SKIP_ASM
// A long jump: the wind rises, and from four seconds on the song gives way to its loop (StartOverlay), until the
// landing.
void cSSXAudio::UpdateAirTimeVolume()
{
    if (mJumpCountdown > 0) {
        mJumpCountdown--;
    }
    cRider* rider = HeardRider(this);
    float airTime;
    if (rider->getMotionState() == MS_Air) {
        int predicted = rider->mAirPredictor->isSimDone();
        if (predicted) {
            if (longAirFlag == true) {
                airTime = mJumpAirTime;
            } else {
                airTime = rider->mAirPredictor->TotalAirTime;
                mJumpMaxAirTime = 0.0f;
                mJumpAirTime = airTime;
            }
        } else if (longAirFlag == true) {
            airTime = mJumpAirTime;
        } else {
            goto noJump;
        }
    } else {
    noJump:
        airTime = 0.0f;
    }
    int duckSong = 0;
    mOverlayLevel = *GetCurrAppliedVolumePtr(keVolumeControl_Music, 0);
    prevLongAirFlag = longAirFlag;
    longAirFlag = 0;
    if (airTime > 3.9994986f) {
        int duckToLoops = GetDuckToLoops();
        if (duckToLoops == true && !IsBigAirEvent() && !IsHalfpipeEvent()) {
            if (!GetRiderMusicEvent()) {
                duckSong = duckToLoops;
            }
        }
    }
    if (!ReplayMode()) {
        if (airTime > 2.0f) {
            longAirFlag = 1;
            float now = rider->mAirPredictor->CurAirTime;
            if (now < mJumpMaxAirTime) {
                now = mJumpMaxAirTime;
            }
            mJumpMaxAirTime = now;
            float peakTime;    // the volumes stop changing half way between the start and the jump's highest point
            if (prevLongAirFlag == 0) {
                peakTime = (rider->mAirPredictor->ApexTime - rider->mAirPredictor->CurAirTime) * 0.5f;
                if (peakTime < 0.5f) {
                    peakTime = 0.5f;
                }
                peakTime = peakTime + now;
                mJumpVolumeAirTime = peakTime;
            } else {
                peakTime = mJumpVolumeAirTime;
            }
            float fullVolume = 127.0f;
            float toLevel = 1.0f / 127.0f;
            float lowVolume = MaxOf(MinOf((1.0f - airTime * 0.8425197f * 0.5f) * fullVolume, fullVolume), 20.0f);
            if (now < peakTime) {
                float progress = now / peakTime;
                int full = 127;
                float rawVolume = fullVolume - progress * 107.0f;
                char volume = (int)(MaxOf(MinOf(rawVolume, fullVolume), 20.0f));
                if (duckSong) {
                    float musicLevel = *GetCurrAppliedVolumePtr(keVolumeControl_Music, 0);
                    int aboveLow = volume - 20;
                    float level = (float)(full - aboveLow) * (musicLevel * toLevel);
                    mOverlayLevel = level;
                    SetOverlayLevel((int)(level * 100.0f));
                }
                rawVolume = fullVolume - (fullVolume - lowVolume) * progress;
                volume = (int)(MaxOf(MinOf(rawVolume, fullVolume), lowVolume));
                mWindVolume = (float)(full - volume) * toLevel;
                if (duckSong) {
                    SetBaseVolume(volume);
                }
            } else {
                mWindVolume = (fullVolume - lowVolume) * toLevel;
                if (duckSong) {
                    SetBaseVolume((int)lowVolume);
                    float musicLevel = *GetCurrAppliedVolumePtr(keVolumeControl_Music, 0);
                    mOverlayLevel = musicLevel;
                    SetOverlayLevel((int)(musicLevel * 100.0f));
                }
            }
            mWindVolume = mWindVolume * *GetCurrAppliedVolumePtr(keVolumeControl_SFX, 0);
            if (prevLongAirFlag == 0) {
                BeginWind();
                if (duckSong) {
                    if (StartOverlay() && IsMusicRadioMode()) {
                        SendMusicEvent(7);
                    }
                }
            }
            return;
        }
    }
    if (prevLongAirFlag == true) {
        EndWind();
        if (IsOverlayArmed()) {
            if (IsMusicRadioMode()) {
                SendMusicEvent(8);
            }
            ClearOverlayArmed();
        }
    }
    SetBaseVolume(127);
    SetOverlayLevel((int)(mOverlayLevel * 100.0f));
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", PlayPkTransSong__9cSSXAudio);
#ifdef SKIP_ASM
// The transport's music while a track loads.
void cSSXAudio::PlayPkTransSong()
{
    PlaySong("pktrans", kBANK_SongLoops, GetCurrAppliedVolumePtr(keVolumeControl_Music, 0), 1);
    SetSongTag(kSONGTAG_PkTrans);
    SetMusicState(1);
    SetVolume(127);
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", PlayCharTune__9cSSXAudio);
#ifdef SKIP_ASM
// The character's own tune for the podium, after the final heat.
void cSSXAudio::PlayCharTune()
{
    if (ReplayMode()) {
        return;
    }
    if (mRadioModeID == kRADIOMODE_MOUNTAIN) {
        return;
    }
    cGameModeMan* gameModeMan = SSXApp->GameModeMan;
    if (gameModeMan->iHeatNum != cGameModeMan::kFinalHeat) {
        return;
    }
    if (cGameModeMan::iRanking[0] >= 3) {
        return;
    }
    int tune = -1;
    switch (gameModeMan->iCharacters[cGameModeMan::iCharRank[0]]) {
    case kCHAR_MOBY:
        tune = 10;
        break;
    case kCHAR_KAORI:
        tune = 2;
        break;
    case kCHAR_ALLEGRA:
        tune = 8;
        break;
    case kCHAR_MAC:
        tune = 1;
        break;
    case kCHAR_ZOE:
        tune = 5;
        break;
    case kCHAR_GRIFF:
        tune = 9;
        break;
    case kCHAR_ELISE:
        tune = 3;
        break;
    case kCHAR_NATE:
        tune = 7;
        break;
    case kCHAR_PSYMON:
        tune = 4;
        break;
    case kCHAR_VIGGO:
        tune = 6;
        break;
    }
    if (tune < 0) {
        return;
    }
    mSavedSongNum = mCurrentSongNum;
    PlaySong("chartune", kBANK_SongLoops, GetCurrAppliedVolumePtr(keVolumeControl_Music, 0), 0);
    SetSongTag(kSONGTAG_CharTune);
    SetMusicState(tune);
    SetHoldEvents(1);
    SetVolume(127);
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", StartLocationMusic__9cSSXAudioiiii);
#ifdef SKIP_ASM
static inline void PlayTaggedSong(cSSXAudio* audio, const char* name, int volumeControl, int tag)
{
    audio->PlaySong(name, kBANK_SongLoops, audio->GetCurrAppliedVolumePtr(volumeControl, 0), 0);
    audio->SetSongTag(tag);
}

// The music that belongs to where the player is: the mountain's ambience in that radio mode, a peak's theme at a
// station (unless skipped, or the player has just asked for a song), and anywhere else the current song, entered at
// musicState.
void cSSXAudio::StartLocationMusic(int musicState, int skipPeakTheme, int peak, int requestLine)
{
    if (ReplayMode() && !mReplayMusicStarted) {
        return;
    }
    mPathfinderCanChangeVolume = 0;
    mMusicEventOwner = kNoMusicEventOwner;
    mRiderMusicEvent = 0;
    mNextRiderMusicEvent = 0;
    if (mRadioModeID == kRADIOMODE_MOUNTAIN) {
        int ambiencePeak = peak == kPEAKBIT_FromLocation ? GetLocationPeakBit(CurrentLocation()) : peak;
        PC_HOOK(track_music_peak, this, &ambiencePeak, peak);
        if (ambiencePeak == kPEAKBIT_Peak1) {
            PlayTaggedSong(this, "Peak1Amb", keVolumeControl_Ambient, kSONGTAG_Peak1Amb);
        } else if (ambiencePeak == kPEAKBIT_Peak2) {
            PlayTaggedSong(this, "Peak2Amb", keVolumeControl_Ambient, kSONGTAG_Peak2Amb);
        } else {
            PlayTaggedSong(this, "Peak3Amb", keVolumeControl_Ambient, kSONGTAG_Peak3Amb);
        }
        RequestOverlay();
        mPathfinderCanChangeVolume = 1;
        SetVolumeEnabled(0);
        SetVolume(127);
        return;
    }
    tBELocationDB location = *NewRace()->getLocation();
    PC_HOOK(track_music_location, &location.locationID);
    if (location.locationID >= kLOCATION_HUB_A && !skipPeakTheme && !requestLine && !IsPeakChallengeEvent()) {
        int themePeak = GetLocationPeakBit(CurrentLocation());
        if (themePeak == kPEAKBIT_Peak1) {
            PlayTaggedSong(this, "Peak1", keVolumeControl_Music, kSONGTAG_Peak1);
        } else if (themePeak == kPEAKBIT_Peak2) {
            PlayTaggedSong(this, "Peak2", keVolumeControl_Music, kSONGTAG_Peak2);
        } else {
            PlayTaggedSong(this, "Peak3", keVolumeControl_Music, kSONGTAG_Peak3);
        }
        SetVolumeEnabled(1);
        SetMusicState(12);
        SetVolume(127);
        return;
    }
    PlaySong(0, kBANK_SongLoops, GetCurrAppliedVolumePtr(keVolumeControl_Music, 0), 0);
    mLastPlaylistSong = mCurrentSongNum;
    mSongAnnounceNum = GetCurrentSongSedValue();
    SetVolumeEnabled(1);
    if (requestLine && location.locationID >= kLOCATION_HUB_A) {
        musicState = 36;
    }
    SetMusicState(musicState);
    RestartMusicRamp(GetFocusRider(kFocusLeadingHuman));
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", PickRandomSong__9cSSXAudio);
#ifdef SKIP_ASM
// One to eleven steps on from a random song, among those of the event's category, and not the last one again.
void cSSXAudio::PickRandomSong()
{
    unsigned int count = mNumFESongs;
    int last = mLastPlaylistSong;
    mCurrentSongNum = ((SndRand() & 0x7FFF) * count) / 0x7FFF;
    int steps = (((unsigned int)SndRand() & 0x7FFF) * 10) / 0x7FFF + 1;
    for (int i = 0; i < steps; i++) {
        NextActiveSong(1, GetSongCategory());
    }
    if (last == mCurrentSongNum) {
        NextActiveSong(1, GetSongCategory());
        if (last == mCurrentSongNum) {
            NextActiveSong(0, 0);
        }
    }
    PC_HOOK(music_pick, this);          // PC: the music order, Shuffle or Classic (pc/musicorder.cpp)
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", RefreshPeakAmbience__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::RefreshPeakAmbience(int location)
{
    if (mTransportTrack == kMAX_LOCATIONS) {
        return;
    }
    int tag = GetSongTag();
    int peak = GetLocationPeakBit(location);
    int wanted;
    if (peak == kPEAKBIT_Peak1) {
        wanted = kSONGTAG_Peak1Amb;
    } else if (peak == kPEAKBIT_Peak2) {
        wanted = kSONGTAG_Peak2Amb;
    } else {
        wanted = kSONGTAG_Peak3Amb;
    }
    if (wanted != tag) {
        StartLocationMusic(0, 0, peak, 0);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", StartRiderMusicEvent__9cSSXAudioiP6cRider);
#ifdef SKIP_ASM
// Places on a course can change the music for the rider who passes them; one rider at a time owns that. An event's
// number is the music state that starts it, and the next number ends it.
void cSSXAudio::StartRiderMusicEvent(int event, cRider* rider)
{
    if (mInBigChallenge) {
        return;
    }
    if (mBigChallengeStarting) {
        return;
    }
    if (mRiderMusicEvent == event) {
        return;
    }
    int isOwner = 0;
    if (mMusicEventOwner == kNoMusicEventOwner) {
        if (rider == GetFocusRider(kFocusLeadingHuman)) {
            isOwner = 1;
            mMusicEventOwner = rider->getAIIndex();
        }
    } else {
        isOwner = rider->getAIIndex() == mMusicEventOwner;
    }
    if (isOwner) {
        if (mRiderMusicEvent != 0) {
            SetMusicState(mRiderMusicEvent + 1);
        }
        mRiderMusicEvent = event;
        mNextRiderMusicEvent = 0;
        SetMusicState(event);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", EndRiderMusicEvent__9cSSXAudioiP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::EndRiderMusicEvent(int event, cRider* rider)
{
    if (mNextRiderMusicEvent == event) {
        return;
    }
    int isOwner = 0;
    if (mMusicEventOwner != kNoMusicEventOwner) {
        isOwner = rider->getAIIndex() == mMusicEventOwner;
    }
    if (isOwner) {
        if (mRiderMusicEvent == event) {
            mNextRiderMusicEvent = event;
            return;
        }
        ReleaseRiderMusicEvent(rider);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", ReleaseRiderMusicEvent__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// Without a rider it ends the event whoever owns it. Returns whether it did.
int cSSXAudio::ReleaseRiderMusicEvent(cRider* rider)
{
    int released = 0;
    if (rider == 0) {
        released = 1;
        mMusicEventOwner = kNoMusicEventOwner;
    } else {
        if (mMusicEventOwner != kNoMusicEventOwner) {
            if (rider->getAIIndex() == mMusicEventOwner) {
                mMusicEventOwner = kNoMusicEventOwner;
                released = 1;
            }
        }
    }
    if (released) {
        if (mRiderMusicEvent != 0) {
            SetMusicState(mRiderMusicEvent + 1);
            mRiderMusicEvent = 0;
            mNextRiderMusicEvent = 0;
        }
    }
    return released;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", GetRiderMusicEvent__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::GetRiderMusicEvent()
{
    return mRiderMusicEvent;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", GetSongCategory__9cSSXAudio);
#ifdef SKIP_ASM
// What kind of event the song is for: 0 a race, 1 slopestyle, 2 big air, 3 the superpipe, 4 none of them.
int cSSXAudio::GetSongCategory()
{
    int location = NewRace()->getLocation()->locationID;
    PC_HOOK(track_music_location, &location);
    int category;
    if (IsPeakTimeEvent()) {
        category = 0;
    } else if (IsPeakPointsEvent()) {
        category = 1;
    } else if (IsRaceLocation(location)) {
        category = 0;
    } else if (IsSlopestyleLocation(location)) {
        category = 1;
    } else if (IsBigAirLocation(location)) {
        category = 2;
    } else if (IsHalfpipeLocation(location)) {
        category = 3;
    } else {
        category = 4;
    }
    return category;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", IsMusicRadioMode__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::IsMusicRadioMode()
{
    if (mRadioModeID == kRADIOMODE_RADIO || mRadioModeID == kRADIOMODE_REQUESTLINE
        || mRadioModeID == kRADIOMODE_PLAYLIST) {
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", func_0028D988);
#ifdef SKIP_ASM
// The music trigger painted on the ground where a rider is. Its type says what its value is: 0 a music state, for the
// focus rider only; 1 and 2 a rider's music event that starts or ends; -1 is ground without a trigger.
// FAKEMATCH: `music` is set to `this` twice and never read: the second, redundant set keeps the first one, so the
// cMusicSys address is computed before the mSongPlaying test as in retail; plain form 99.48%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
void cSSXAudio::func_0028D988(cRider* rider, tWPInGameData* trigger)
{
    if (trigger == 0) {
        return;
    }
    int remember = 1;
    switch (trigger->Type()) {
    case -1:
        if (mLastMusicTriggerType == 1 || mLastMusicTriggerType == 2) {
            remember = cAudioInterface::bxAudio()->ReleaseRiderMusicEvent(rider);
        }
        mMusicTriggerReady = 1;
        break;
    case 0: {
        if (rider != GetFocusRider(kFocusLeadingHuman)) {
            return;
        }
        int state = trigger->Value();
        if (state == 0) {
            cMusicSys* music = this;
            if (!mSongPlaying) {
                StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
            } else {
                music = this;
                SetMusicState(0);
            }
        } else if (state == 11) {    // into a station
            if (!IsPeakChallengeEvent()) {
                if (mMusicTriggerReady && SetLastMusicState(11)) {
                    SetMusicState(11);
                    int force = 0; // PostMusicRequest's mData2: ask even while the old song still plays
                    if (mDJSpeech) {
                        force = 1;
                    }
                    MONITOR_Create(2000, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0, kMusicRequest_PeakTheme,
                                   force, 0, 0);
                    if (mLastMusicTriggerType != trigger->Type() || mLastMusicTriggerValue != trigger->Value()) {
                        if (!mPeakIntroDone) {
                            MONITOR_Create(1500, (tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent, 0,
                                           kDJCue_PeakIntro, 0, 0, 0);
                        } else {
                            MONITOR_Create(1500, (tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent, 0,
                                           kDJCue_StationAfterSong, 0, 0, 0);
                        }
                    }
                    mMusicTriggerReady = 0;
                }
            } else if (mMusicTriggerReady) {
                if (SetLastMusicState(11)) {
                    if (mLastMusicTriggerType != trigger->Type() || mLastMusicTriggerValue != trigger->Value()) {
                        SwitchToNextSong(0);
                    }
                    mMusicTriggerReady = 0;
                }
            }
        } else if (state == 13) {
            if (SetLastMusicState(13)) {
                if ((mLastMusicTriggerType != trigger->Type() || mLastMusicTriggerValue != trigger->Value())
                    && !IsPeakChallengeEvent()) {
                    mPendingBetweenEventsLine2 = 1;
                }
                SetMusicState(13);
            }
        } else if (state == 14 || state == 15) {    // the slopes that lead from a station to its events
            if (SetLastMusicState(state)
                && (mLastMusicTriggerType != trigger->Type() || mLastMusicTriggerValue != trigger->Value())
                && !IsPeakChallengeEvent()) {
                mPendingLocationPart = state;
                mPendingLocationPartLine = 1;
                mPendingLine8422 = 1;
            }
        } else if (state == 16 || state == 17) {
            if (SetLastMusicState(state)
                && (mLastMusicTriggerType != trigger->Type() || mLastMusicTriggerValue != trigger->Value())
                && !IsPeakChallengeEvent()) {
                mPendingLocationPart = state;
                mPendingLocationPartLine = 1;
                mPendingLine8422 = 1;
            }
        } else if (state == 18) {
            if (IsFreeride() && !IsPeakChallengeEvent() && mMusicTriggerReady) {
                if (SetLastMusicState(18)) {
                    if (mLastMusicTriggerType != trigger->Type() || mLastMusicTriggerValue != trigger->Value()) {
                        SwitchToNextSong(0);
                    }
                    mMusicTriggerReady = 0;
                }
            }
        } else if (state == 42) {
            if (mLastMusicTriggerType != trigger->Type() || mLastMusicTriggerValue != trigger->Value()) {
                SendMusicEvent(42);
            }
        } else {
            SetMusicState(state);
        }
        break;
    }
    case 1:
        StartRiderMusicEvent(trigger->Value(), rider);
        break;
    case 2:
        EndRiderMusicEvent(trigger->Value(), rider);
        break;
    }
    if (remember) {
        mLastMusicTriggerType = trigger->Type();
        mLastMusicTriggerValue = trigger->Value();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", SetLastMusicState__9cSSXAudioi);
#ifdef SKIP_ASM
// Returns whether the state is a new one.
bool cSSXAudio::SetLastMusicState(int newState)
{
    int old = mLastMusicState;
    mLastMusicState = newState;
    return old != newState;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", ResetLastMusicState__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::ResetLastMusicState()
{
    mLastMusicState = -1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", SwitchToNextSong__9cSSXAudioi);
#ifdef SKIP_ASM
// Not while the DJ talks: then it tries again every tenth of a second, unless this is such a try. Returns whether it
// did.
int cSSXAudio::SwitchToNextSong(int isRetry)
{
    int switched = 0;
    if (!IsCharacterSpeaking(kSpeaker_DJ)) {
        if (!mDJSpeech) {
            FadeOut(2.0f);
        }
        switched = 1;
        SetMusicState(18);
        PickRandomSong();
        MONITOR_Create(2000, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0, kMusicRequest_NextSong, 1, 0, 0);
        MONITOR_Create(1500, (tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent, 0, kDJCue_NextSong,
                       GetCurrentSongSedValue(), 0, 0);
    } else if (!isRetry) {
        MONITOR_Create(100, (tMonitorCallback)&cSSXAudio::RetrySwitchToNextSong, 0, 0, 0, 0, 0);
    }
    return switched;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", RetrySwitchToNextSong__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::RetrySwitchToNextSong()
{
    return SwitchToNextSong(1) != 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", PostMusicRequest__9cSSXAudioP16cMonitorInstance);
#ifdef SKIP_ASM
// The monitor calls it until it returns true: HandleMusicRequest gets the request (mData1, an eMusicRequest) once the
// old song has ended, or at once when mData2 is set.
bool cSSXAudio::PostMusicRequest(cMonitorInstance* event)
{
    if (mSongInstance == 0 || mSongInstance->GetPathStatus() == -1) {
        mMusicRequestPending = 1;
        mMusicRequest = event->mData1;
        return true;
    }
    if (event->mData2 == true) {
        mMusicRequestPending = 1;
        mMusicRequest = event->mData1;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", HandleMusicRequest__9cSSXAudio);
#ifdef SKIP_ASM
static inline void PlayPeakTheme(cSSXAudio* audio, int peak)
{
    if (peak == kPEAKBIT_Peak1) {
        PlayTaggedSong(audio, "Peak1", keVolumeControl_Music, kSONGTAG_Peak1);
    } else if (peak == kPEAKBIT_Peak2) {
        PlayTaggedSong(audio, "Peak2", keVolumeControl_Music, kSONGTAG_Peak2);
    } else {
        PlayTaggedSong(audio, "Peak3", keVolumeControl_Music, kSONGTAG_Peak3);
    }
    audio->SetMusicState(12);
    audio->SetVolume(127);
}

// Does what PostMusicRequest asked for, on the audio's own update.
void cSSXAudio::HandleMusicRequest()
{
    if (!mMusicRequestPending) {
        return;
    }
    if (mMusicRequest == kMusicRequest_PeakTheme) {
        if (IsMusicRadioMode()) {
            int peak;
            if (mTransportTrack == kMAX_LOCATIONS) {
                peak = GetLocationPeakBit(CurrentLocation());
            } else {
                peak = GetLocationPeakBit(mTransportTrack);
                mTransportTrack = kMAX_LOCATIONS;
            }
            PlayPeakTheme(this, peak);
        }
    } else if (mMusicRequest == kMusicRequest_Arrival) {
        if (IsMusicRadioMode()) {
            if (mTransportTrack != kMAX_LOCATIONS) {
                if (IsBackCountryLocation(mTransportTrack)) {
                    PickRandomSong();
                    StartLocationMusic(36, 1, kPEAKBIT_FromLocation, 0);
                } else {
                    PlayPeakTheme(this, GetLocationPeakBit(mTransportTrack));
                }
                mTransportTrack = kMAX_LOCATIONS;
            }
        }
    } else if (mMusicRequest == kMusicRequest_Location) {
        StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
    } else {
        if (IsMusicRadioMode()) {
            if (mMusicRequest == kMusicRequest_SongAtState36) {
                StartLocationMusic(36, 0, kPEAKBIT_FromLocation, 0);
            } else {
                StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
            }
        }
    }
    mMusicRequestPending = 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", SetMusicStateCallback__9cSSXAudioP16cMonitorInstance);
#ifdef SKIP_ASM
int cSSXAudio::SetMusicStateCallback(cMonitorInstance* event)
{
    SetMusicState(event->mData1);
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", HandleMusicChangeEvent__9cSSXAudioP16cMonitorInstance);
#ifdef SKIP_ASM
// The DJ's part when the music changes (mData1, an eDJCue): the DJ breaks in with an opening line and then has
// something to say about the peak, the location or the song (mData2 its SED value).
int cSSXAudio::HandleMusicChangeEvent(cMonitorInstance* event)
{
    int cue = event->mData1;
    if (cue == kDJCue_PeakIntro) {
        PurgeInstance(0);
        SpeakDJChoiceLine(1, 0);
        StartNextSpeech(0);
        if (!IsPeakChallengeEvent()) {
            mPendingPeakLine8378 = 1;
            if (GetLocationPeakBit(CurrentLocation()) == kPEAKBIT_Peak1) {
                mPendingLine8492 = 1;
                mLine8492Played = 2;
                mFirstTimeOnTrack[kLOCATION_ABC1] = 0;
            }
        }
    } else if (cue == kDJCue_StationAfterSong || cue == kDJCue_Station) {
        PurgeInstance(0);
        if (event->mData1 == kDJCue_Station) {
            SpeakDJChoiceLine(0, 1);
        } else {
            SpeakDJChoiceLine(1, 1);
        }
        StartNextSpeech(0);
        if (!IsPeakChallengeEvent()) {
            mPendingBetweenEventsLine = 1;
        }
    } else if (cue == kDJCue_NextSong || cue == kDJCue_SongQuiet || cue == kDJCue_Song) {
        if (event->mData2 != kNoSedValue) {
            if (event->mData1 == kDJCue_NextSong || event->mData1 == kDJCue_Song) {
                PurgeInstance(0);
                if (event->mData1 == kDJCue_Song) {
                    SpeakDJChoiceLine(0, 0);
                } else {
                    SpeakDJChoiceLine(1, 0);
                }
                StartNextSpeech(0);
            }
            if (!IsPeakChallengeEvent()
                && ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->isPeakLocked1(0, 1)) {
                int location = CurrentLocation();
                if (GetLocationPeakBit(location) == kPEAKBIT_Peak1) {
                    if (mFirstTimeOnTrack[location] == true) {
                        if (IsRaceLocation(location) || IsSlopestyleLocation(location)) {
                            mPendingLocationLine = 1;
                        }
                        mFirstTimeOnTrack[location] = 0;
                    }
                }
            }
            mSongAnnouncePending = 1;
            mSongAnnounceNum = event->mData2;
        }
    } else if (cue == kDJCue_NewPeak) {
        PurgeInstance(0);
        SpeakDJChoiceLine(1, 0);
        StartNextSpeech(0);
        mPendingPeakLine8491 = 1;
        mSongAnnouncePending = 1;
        mSongAnnounceNum = GetCurrentSongSedValue();
        if (GetLocationPeakBit(CurrentLocation()) == kPEAKBIT_Peak2) {
            mFirstTimeOnTrack[kLOCATION_DBC2] = 0;
        } else {
            mFirstTimeOnTrack[kLOCATION_EBC3] = 0;
        }
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", EndTransportMusic__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::EndTransportMusic()
{
    if (mInTransport) {
        HandleMusicEvent(kMusicEvent_TransportEnd, 1);
        mInTransport = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", HandleMusicEvent__9cSSXAudioii);
#ifdef SKIP_ASM
// A script's music event. Most are music states and go straight to the song. The ride on the transport (a lift, a
// helicopter) starts and ends with one (isTransport): it has music of its own on the first visit, and the DJ takes
// the chance.
void cSSXAudio::HandleMusicEvent(int event, int isTransport)
{
    if (PC_HOOK_HANDLED(music_event, this, event, isTransport)) { // PC: online, one song (pc/net/netglue.cpp)
        return;
    }
    if (event == kMusicEvent_TransportEnd && isTransport && mRaceMusicOn) {
        if (IsInBackCountry() && !mFirstTimeOnPeak) {
            if (IsMusicRadioMode()) {
                cBE::getBE()->getInterface(kInt_Newrace);
                int gameMode = cBENewRaceInterface_newRace.cGameMode;
                if (gameMode != kGAMEMODE_TIMECHALLENGE && gameMode != kGAMEMODE_PNTSCHALLENGE) {
                    if (!mBonusLineQueued) {
                        MONITOR_Create(0, (tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent, 0, kDJCue_Song,
                                       GetCurrentSongSedValue(), 0, 0);
                    } else {
                        MONITOR_Create(0, (tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent, 0, kDJCue_SongQuiet,
                                       GetCurrentSongSedValue(), 0, 0);
                    }
                    SetMusicState(0);
                }
            }
        } else if (mFirstTimeOnPeak) {
            if (IsMusicRadioMode()) {
                int firstPeak = kPEAKBIT_Peak1;
                int peak = GetLocationPeakBit(CurrentLocation());
                if (!mDJSpeech) {
                    FadeOut(2.0f);
                }
                if (peak == firstPeak) {
                    if (SetLastMusicState(11)) {
                        MONITOR_Create(3000, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0,
                                       kMusicRequest_PeakTheme, 1, 0, 0);
                        MONITOR_Create(2500, (tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent, 0,
                                       kDJCue_PeakIntro, 0, 0, 0);
                    }
                } else {
                    ResetLastMusicState();
                    PickRandomSong();
                    MONITOR_Create(2000, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0, kMusicRequest_NextSong, 1,
                                   0, 0);
                    MONITOR_Create(1500, (tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent, 0, kDJCue_NewPeak, 0, 0,
                                   0);
                }
            }
        } else {
            if (IsAtHub() && !mBonusLineQueued) {
                SpeakDJChoiceLine(0, 1);
                StartNextSpeech(0);
                mPendingBetweenEventsLine = 1;
            }
        }
        mBonusLineQueued = 0;
    } else if (event == kMusicEvent_TransportStart) {
        if (isTransport) {
            mBonusLineQueued = 0;
            mPendingLine8492 = 0;
            mInTransport = 1;
            mLastTransportTrack = mTransportTrack;
            ResetLastMusicState();
            mFirstTimeOnPeak = 0;
            ClearPendingLines();
            MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::PostMusicRequest);
            MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent);
            MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::RetrySwitchToNextSong);
            StopTone(5.029984f);
            WipeoutSlideEnd(cAudioInterface::getAI()->getRider(0));
            WipeoutTumbleEnd(cAudioInterface::getAI()->getRider(0));
            EndUberSpin(0);
            if (IsMusicRadioMode()) {
                int needSong = 1;
                if (!IsFreeride()) {
                    if (IsRaceEvent() || IsSlopestyleEvent()) {
                        if (SSXApp->GameModeMan->iHeatNum >= cGameModeMan::kHeat2) {
                            PickRandomSong();
                            needSong = 0;
                            MONITOR_Create(10, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0,
                                           kMusicRequest_SongAtState36, 1, 0, 0);
                        }
                    }
                }
                if (mTransportTrack == kMAX_LOCATIONS || !IsBackCountryLocation(mTransportTrack)
                    || mFirstTimeOnTrack[mTransportTrack] != true) {
                    if (needSong && mTransportTrack != kMAX_LOCATIONS) {
                        PickRandomSong();
                        MONITOR_Create(10, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0, kMusicRequest_Arrival, 1,
                                       0, 0);
                    }
                    if (HasTransportTrackChanged() && !IsScriptedDJLinePlaying()) {
                        SpeakDJChoiceLine(0, 1);
                        StartNextSpeech(0);
                        mPendingBonusBetweenEventsLine = 1;
                        mBonusLineQueued = 1;
                    }
                } else {
                    if (!IsScriptedDJLinePlaying()) {
                        PurgeInstance(0);
                    }
                    PlaySong("pktrans", kBANK_SongLoops, GetCurrAppliedVolumePtr(keVolumeControl_Music, 0), 1);
                    SetSongTag(kSONGTAG_PkTrans);
                    if (GetLocationPeakBit(mTransportTrack) == kPEAKBIT_Peak2) {
                        SetMusicState(2);
                    } else {
                        SetMusicState(3);
                    }
                    SetVolume(127);
                    PauseSong();
                }
            } else {
                RefreshPeakAmbience(mTransportTrack);
                SetMusicState(30);
            }
            mRaceMusicOn = 1;
        }
    } else if (event >= 21 && event <= 25) {
        if (IsMusicRadioMode()) {
            PickRandomSong();
            FadeOut(1.0f);
            MONITOR_Create(3000, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0, kMusicRequest_SongAtState36, 1, 0,
                           0);
        }
    } else {
        SetMusicState(event);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", RestartLocationMusic__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::RestartLocationMusic()
{
    mBonusLineQueued = 0;
    mPendingLine8492 = 0;
    ResetLastMusicState();
    mFirstTimeOnPeak = 0;
    PickRandomSong();
    MONITOR_Create(10, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0, kMusicRequest_Arrival, 1, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", UpdateMusicRamp__9cSSXAudio);
#ifdef SKIP_ASM
// A song comes up to its full volume over some 800 frames, longer for a rider with better stats: a wipeout or a reset
// starts that again (RestartMusicRamp). A peak's theme is always at full volume.
void cSSXAudio::UpdateMusicRamp()
{
    if (PC_HOOK_HANDLED(music_ramp, this)) { // PC: a pack song's variants follow its game's rule (pc/packmusic.cpp)
        return;
    }
    int tag = GetSongTag();
    if (tag >= kSONGTAG_Peak1 && tag <= kSONGTAG_Peak3) {
        SetVolume(127);
        return;
    }
    if (mMusicRampState != kMUSICRAMP_Ramping) {
        mMusicRampState = kMUSICRAMP_Ramping;
        mMusicRampCounter = 0;
    }
    int length = 800;
    int level = GetCharacterLevel(GetFocusRider(kFocusLeadingHuman));
    if (level == 1) {
        length = 1000;
    } else if (level == 2) {
        length = 1200;
    }
    float volume = (float)mMusicRampCounter / (float)length;
    if (mMusicRampCounter < length) {
        mMusicRampCounter++;
    } else {
        mMusicRampCounter = length;
    }
    volume = MinOf(volume, 1.0f);
    volume = MaxOf(volume, 0.0f);
    SetVolume((int)(volume * 127.0f));
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", func_0028F108);
#ifdef SKIP_ASM
// There was a start for each level of the rider once; in retail they are all 0.
void cSSXAudio::RestartMusicRamp(cRider* rider)
{
    int level = GetCharacterLevel(rider);
    int start = 0;
    if (level == 0) {
        start = 0;
    } else if (level == 1) {
        start = 0;
    } else if (level == 2) {
        start = 0;
    }
    mMusicRampCounter = start;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", SetFrontEndMusicMode__9cSSXAudioi);
#ifdef SKIP_ASM
// The menus' song has a state for most screens.
void cSSXAudio::SetFrontEndMusicMode(int mode)
{
    if (mode == mFrontEndMusicMode) {
        return;
    }
    mFrontEndMusicMode = mode;
    int state;
    switch (mode) {
    case 0:
        state = (mMusicState == -1) ? 0 : 9;
        break;
    case 1:
        state = 1;
        break;
    case 3:
        state = 3;
        break;
    case 4:
        state = 4;
        break;
    case 5:
        state = 5;
        break;
    case 6:
        state = 6;
        break;
    case 7:
        state = 7;
        break;
    case 8:
        state = 8;
        break;
    case 2:
    case 9:
        state = 2;
        break;
    default:
        state = -1;
        break;
    }
    if (state >= 0) {
        SetMusicState(state);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", BeginReplayMusic__9cSSXAudio);
#ifdef SKIP_ASM
// A replay keeps the song that plays. Without one, or after the podium's tune, it starts the event's song again.
void cSSXAudio::BeginReplayMusic()
{
    mReplayMusicStarted = 0;
    mReplaySongPlaying = 0;
    if (!mSongPlaying || GetSongTag() == kSONGTAG_CharTune) {
        if (IsMusicRadioMode()) {
            if (GetSongTag() == kSONGTAG_CharTune) {
                mCurrentSongNum = mSavedSongNum;
            }
            MONITOR_Create(10, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0, kMusicRequest_SongAtState36, 1, 0, 0);
        }
        mReplayMusicStarted = 1;
    } else {
        mReplaySongPlaying = 1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", EndReplayMusic__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::EndReplayMusic()
{
    if (mReplayMusicStarted) {
        cMusicSys::StopSong();
    } else if (mReplaySongPlaying) {
        SetMusicState(36);
    }
    mReplayMusicStarted = 0;
    mReplaySongPlaying = 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", SendMusicEvent__9cSSXAudioi);
#ifdef SKIP_ASM
// States 10, 11 and 18 end a song: the loop over it ends too.
void cSSXAudio::SendMusicEvent(int event)
{
    cMusicSys::SendMusicEvent(event);
    if (GetSongTag() == kSONGTAG_None) {
        if (event == 10 || event == 11 || event == 18) {
            if (prevLongAirFlag == true) {
                SendMusicEvent(8);
            }
            mSongPlaying = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", SetMusicState__9cSSXAudioi);
#ifdef SKIP_ASM
// States 10, 11 and 18 end the song, and with it what a long jump had changed in it.
int cSSXAudio::SetMusicState(int state)
{
    int changed = cMusicSys::SetMusicState(state);
    if (GetSongTag() == kSONGTAG_None) {
        if (state == 10 || state == 11 || state == 18) {
            if (prevLongAirFlag == true) {
                SendMusicEvent(8);
            }
            mSongPlaying = 0;
        }
    }
    return changed;
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", PlaySong__9cSSXAudioPCciPfi);
#ifdef SKIP_ASM
// Plays a song and lets the race's HUD show its title.
void cSSXAudio::PlaySong(const char* songName, int bankIndex, float* volumeControl, int syncLoad)
{
    cMusicSys::PlaySong(songName, bankIndex, volumeControl, syncLoad);
    if (GetCurrAppliedVolume(keVolumeControl_Music, 0) > 0.0f) {
        cGame* game = SSXApp->Game;
        if (game != 0) {
            cUIEngine* ui = game->UI;
            if (ui != 0) {
                cUIStateStack* states = &ui->mStateStack;
                if (states != 0) {
                    cUIState* hud = (cUIState*)states->findState(GetHashValue32("hud"));
                    if (hud != 0) {
                        hud->handleEvent(5, 0);
                    }
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", StopRadioSong__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::StopRadioSong()
{
    if (IsMusicRadioMode()) {
        cMusicSys::StopSong();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", SetTransportTrack__9cSSXAudio13eBELocationID);
#ifdef SKIP_ASM
void cSSXAudio::SetTransportTrack(eBELocationID location)
{
    mTransportTrack = location;
    cBENewRaceInterface* newRace = NewRace();
    if (newRace != 0) {
        if (newRace->getLocation()->locationID == mTransportTrack) {
            RestartLocationMusic();
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", EnterMapScreen__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::EnterMapScreen()
{
    mPausedSFXForMapScreen = 0;
    if (mAudioPaused) {
        return;
    }
    if (!cAudioInterface::isInGame()) {
        return;
    }
    if (!mScriptedDJLine) {
        PauseSFX();
        mPausedSFXForMapScreen = 1;
    }
    MenuSound(keMenuSoundType_IGForward);
    if (mRadioModeID != kRADIOMODE_MOUNTAIN) {
        FadeOut(1.0f);
        StartLoadingLoop();
        SetMusicState(0);
        SetVolume(127);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", LeaveMapScreen__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::LeaveMapScreen(int restartMusic)
{
    if (mPausedSFXForMapScreen) {
        ResumeSFX();
        mPausedSFXForMapScreen = 0;
    }
    if (mLoadingLoopHandle >= 0) {
        StopLoadingLoop(1.0f);
        if (restartMusic && IsAtHub()) {
            StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", LoadLoadingScreenBank__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::LoadLoadingScreenBank()
{
    BANK_SyncLoad(kBANK_LoadingLoop, loadingScreenBankName, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", UnloadLoadingScreenBank__9cSSXAudio);
#ifdef SKIP_ASM
// (Retail unloads the main bank here, not the loading screen's.)
void cSSXAudio::UnloadLoadingScreenBank()
{
    StopLoadingLoop(0.0f);
    BANK_UnLoad(kBANK_Main);
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", StartLoadingLoop__9cSSXAudio);
#ifdef SKIP_ASM
// What one hears while the game loads. No object of the world makes a sound meanwhile.
void cSSXAudio::StartLoadingLoop()
{
    if (PC_HOOK_HANDLED(loading_loop, this, -1.0f)) // PC: online, one loop over a co-op part's change (pc/hub)
        return;
    SFX_Begin(kBANK_LoadingLoop, 0);
    OPTS_Vol(127);
    OPTS_VolControl(GetCurrAppliedVolumePtr(keVolumeControl_Music, 0));
    mLoadingLoopHandle = SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", StopLoadingLoop__9cSSXAudiof);
#ifdef SKIP_ASM
void cSSXAudio::StopLoadingLoop(float fadeTime)
{
    if (PC_HOOK_HANDLED(loading_loop, this, fadeTime)) // PC: online, one loop over a co-op part's change (pc/hub)
        return;
    if (mLoadingLoopHandle >= 0) {
        BANKMONITOR_StopHandle(mLoadingLoopHandle, MONITOR_BANK, fadeTime);
        mLoadingLoopHandle = -1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", RestartMusicAfterMap__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::RestartMusicAfterMap()
{
    if (!IsMusicRadioMode()) {
        return;
    }
    MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::PostMusicRequest);
    MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent);
    MONITOR_DestroyAll((tMonitorCallback)&cSSXAudio::RetrySwitchToNextSong);
    int tag = GetSongTag();
    if (tag == kSONGTAG_Peak1 || tag == kSONGTAG_Peak2 || tag == kSONGTAG_Peak3 || tag == kSONGTAG_PkTrans
        || !mSongPlaying) {
        SetLastMusicState(18);
        mStopSpeechOnResume = 1;
        cMusicSys::StopSong();
        PickRandomSong();
        StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
        MONITOR_Create(3000, (tMonitorCallback)&cSSXAudio::HandleMusicChangeEvent, 0, kDJCue_Song,
                       GetCurrentSongSedValue(), 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", StopSong__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::StopSong()
{
    cMusicSys::StopSong();
}
#endif

//100%
INCLUDE_ASM("sound/ssxMusic", PlayCharSelSong__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::PlayCharSelSong()
{
    PlaySong("charsel", kBANK_SongLoops, GetCurrAppliedVolumePtr(keVolumeControl_Music, 0), 1);
    SetSongTag(kSONGTAG_CharSel);
    SetMusicState(mFrontEndMusicMode);
}
#endif
