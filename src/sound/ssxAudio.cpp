#include "common.h"
#include "eefpu.h"
#include "fakematch.h"
#include "libc.h"
#include "minmax.h"
#include "pc_hook.h"
#include "bx/math3d.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "be/be.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "be/beintstat.h"
#include "bx/appman.h"
#include "bx/bx.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "camera/camera.h"
#include "ealib/snd.h"
#include "ealib/spch.h"
#include "fe/ovstate.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "main/ssxappdtor.h"
#include "render/lightman.h"
#include "sound/audiointerface.h"
#include "sound/fileparser.h"
#include "sound/icepick/worldtriggermanager.h"
#include "sound/ssxaudio.h"
#include "sound/ssxaudiohelpers.h"
#include "world/world.h"
#include "worldpainter/regiontypes.h"
#include "worldpainter/worldpainterman.h"
#include "worldpainter/worldpainterquery.h"

// cSSXAudio itself: its creation, what it loads and does at each stage of the game (menus, event, finish), its
// volumes with ducking and mixes, and the views it listens from. The rest of the class: ssxSFX.cpp, ssxMusic.cpp,
// ssxSpeech.cpp. Several functions were first matched in peak3project's fork (GitHub).

//100%
INCLUDE_ASM("sound/ssxAudio", StreamToDuckVolumeControl);
#ifdef SKIP_ASM
// What a stream turns down while it plays: the DJ's (0) all but the speech, the SFX and the collisions among the
// controls.
extern "C" int StreamToDuckVolumeControl(int duckStream)
{
    return (duckStream != 0)
        ? 0
        : kDuck_Music | kDuck_SFX | kDuck_Ambient | kDuck_Board | kDuck_Collision | kDuck_ArcadeSFX;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", SSXAUDIO_Init);
#ifdef SKIP_ASM
extern "C" void SSXAUDIO_Init(int mode)
{
    if (gSSXAudio == 0) {
        gSSXAudio = new ("SSXAudioSystem", 0x80000400, 0) cSSXAudio(28, 3, mode);
    }
    gSSXAudio->MONITOR_BeginMonitoring();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", SSXAUDIO_DeInit);
#ifdef SKIP_ASM
extern "C" void SSXAUDIO_DeInit()
{
    delete gSSXAudio;
    gSSXAudio = 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_cSSXAudio);
#ifdef SKIP_ASM
// Everything up to here has its default; then the settings, the mixes, the speech and the loading screen's bank.
cSSXAudio::cSSXAudio(int maxBanks, int maxStreams, int audioMode)
    : cSoundSys(audioMode),
      cBankManager(maxBanks, audioMode),
      cStreamSys(maxBanks, maxStreams, audioMode),
      cController(maxBanks, maxStreams, audioMode),
      mLanguageBigFile(0),
      mSpeechLanguage(-1),
      mFrontEndDJVolume(1.0f),
      mGruntPatchCycle(0),
      mPendingLine8422(0),
      mPendingPlaceLine(0),
      mPendingBetweenEventsLine(0),
      mPendingBetweenEventsLine2(0),
      mPendingBonusBetweenEventsLine(0),
      mPendingLocationPartLine(0),
      unk_5764(-1),
      mPendingChoiceLine(0),
      mPendingPeakLine8378(0),
      mPendingLocationLine(0),
      mSongAnnouncePending(0),
      mPendingLine8492(0),
      mLine8492Played(1),
      mPendingPeakLine8491(0),
      mRiderRemarkPending(0),
      mFirstTimeOnPeak(0),
      mPeakIntroDone(1),
      mChoiceLineFirstTime(1),
      mQueuedBetweenEventsPick(-1),
      mScriptedDJLine(0),
      mLastUberLevel(-1),
      mUberViewIndex(0),
      mStopSpeechOnResume(0),
      mPlayHistory(200),
      mLastPatchRID(0xFFFFFFFF),
      mToneHandle(-1),
      mInBigChallenge(0),
      mBigChallengeStarting(0),
      mUberSpinHandle(-1),
      mAvalancheHitIndex(-1),
      mAvalancheInstanceCount(0),
      mRadioModeID(kRADIOMODE_RADIO),
      mFrontEndRadioModeID(kRADIOMODE_RADIO),
      mRadioPlayList(0),
      mInTransport(0),
      mRaceMusicOn(1),
      mTransportTrack(23),
      mReplayMusicStarted(0),
      mReplaySongPlaying(0),
      mLastPlaylistSong(-1),
      mLoadingLoopHandle(-1),
      mArcadeSFX(0),
      mDJSpeech(0),
      mDucking(0),
      mDuckCurValue(1.0f),
      mDuckStream(kNoDuckStream),
      mDuckScale(1.0f),
      mStreamIsDucked(0),
      mLastMix(-1),
      mAudioUpdateState(0),
      mRMSDataFrameRate(60),
      mValidRMSData(0),
      mRMSStepFrame(1),
      mPlayIntroMovieWithDJ(1)
{
    mAudioMode = audioMode;
    mJumpCountdown = 0;
    for (int i = 0; i < keVolumeControl_Num; i++) {
        mDuckLevel[i] = 1.0f;
        mMixLevel[i] = 1.0f;
    }
    SetCurrVolume(keVolumeControl_Master, 10.0f / 11.0f);
    mPreset = kSOUNDPRESET_All;
    SetPreset(kSOUNDPRESET_All);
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
    for (int i = 0; i < 3; i++) {
        mAvalancheHitHandles[i] = -1;
    }
    ResetLift();
    for (int i = 0; i < kMAX_LOCATIONS; i++) {
        mFirstTimeOnTrack[i] = 0;
    }
    ResetEventResult(1);
    OpenSpeechLanguage(0);
    SPCH_Init(this);
    cSpeechSys::CreateInstance(0, 0, "CHAR", GetCurrAppliedVolumePtr(keVolumeControl_Character, 0), 1, -1);
    LoadLoadingScreenBank();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", _$_9cSSXAudio);
#ifdef SKIP_ASM
cSSXAudio::~cSSXAudio()
{
    UnloadLoadingScreenBank();
    SNDSYS_removeuserdataclient(cSSXAudio_HandleUserChunk);
    cSpeechSys::Shutdown();
    if (mLanguageBigFile != 0) {
        FILESYS_delbigsync(mLanguageBigFile, 100);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_SetMode);
#ifdef SKIP_ASM
int cSSXAudio::SetMode(int mode)
{
    int result = cSoundSys::SetMode(mode);
    if (result == keSOUNDMANAGER_SETMODE_SUCCESS) {
        mAudioMode = mode;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", PlayPositional__9cSSXAudioiPCciPC8t4Vectoriifii);
#ifdef SKIP_ASM
// Starts a line of speech at its speaker. Without a radius of its own a player is heard 30 m away, an AI rider 100 m.
int cSSXAudio::PlayPositional(int streamIndex, const char* fileName, int fileOffset, const t4Vector* position,
                              int holdTime, int userInfo, float radius, int isHuman, int viewport)
{
    int handle = STREAM_Queue(streamIndex, holdTime, fileName, fileOffset);
    if (handle < 0) {
        return handle;
    }
    OPTS_Open();
    PC_HOOK(snd_speaker, &isHuman, viewport); // PC: online, another machine's human speaks as an AI rider (pc/net)
    if (radius <= 0.0f) {
        if (isHuman) {
            OPTS_Radius(29.997713f, -1.0f);
        } else {
            OPTS_Radius(BOARD_RADIUS, -1.0f);
        }
    } else {
        OPTS_Radius(radius, -1.0f);
    }
    OPTS_Ptr((void*)userInfo);
    if (position != 0) {
        OPTS_Position(position);
        OPTS_Viewport(GetClosestCamera(position));
    }
    if (NewRace() != 0 && GamePath() == kGAMEPATH_MULTIPLAYER && isHuman && !ReplayMode()) {
        OPTS_TwoPlayerPan(true);
        OPTS_TwoPlayerSide(viewport);
    }
    cBankMonitorInstance* sound = BANKMONITOR_Create(handle, 127, MONITOR_STREAM);
    if (sound != 0) {
        sound->SetStream(STREAM_GetInstance(streamIndex), fileName, fileOffset);
    }
    OPTS_Close();
    return handle;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_Calc3DPos);
#ifdef SKIP_ASM
// The sound driver takes angles in 1/65536 turns.
static inline int DriverAngle(float y, float x)
{
    return (int)(ATan2F(y, x) * (65536.0f / 6.2831855f));
}

// Where a sound is as its view's camera hears it: the angles go to the driver, the squared distance in metres is
// returned. The ear is not at the camera but 25 cm lower and 1 m ahead. With two views each player's own
// sounds come from that player's side instead.
float cSSXAudio::Calc3DPos(cBankMonitorInstance* source, SNDPLAYOPTS* outAngles)
{
    if (cAudioInterface::getApp()->Game == 0) {
        return 1.0f;
    }
    cCamera* camera = cAudioInterface::getGame()->ViewMan->PlayerCamera[source->mViewport];
    const t4Vector* position = source->mPosition;
    t3Vector relPos;
    t4Vector camPos = camera->CamMat * t4Vector(position->x, position->y, position->z, 1.0f);
    float up;
    float ahead = -100.0f;
    relPos.x = camPos.x * 0.01f;
    up = 25.0f;
    relPos.y = (camPos.y + up) * 0.01f;
    relPos.z = (camPos.z + ahead) * 0.01f;
    if (mAudioMode == keSOUNDDEF_MODE_MONO) {
        outAngles->azimuth = 0;
        outAngles->elevation = 0;
    } else {
        // PC: online (one view of a multi-human race) no split-screen side pan (pc/net/race.cpp)
        if (source->mTwoPlayerPan != 0 && !PC_HOOK_HANDLED(snd_one_view, source)) {
            if (source->mTwoPlayerSide != 0) {
                outAngles->azimuth = 0x4000;
            } else {
                outAngles->azimuth = 0xC000;
            }
        } else {
            outAngles->azimuth = DriverAngle(relPos.x, relPos.z);
        }
        float distance = SqrtF(relPos.x * relPos.x + relPos.z * relPos.z);
        outAngles->elevation = DriverAngle(relPos.y, distance);
    }
    return relPos.x * relPos.x + relPos.y * relPos.y + relPos.z * relPos.z;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", SetAudioUpdateState__9cSSXAudio12eUpdateState);
#ifdef SKIP_ASM
void cSSXAudio::SetAudioUpdateState(eUpdateState State)
{
    if (mAudioUpdateState != State) {
        mAudioUpdateState = State;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", Update__9cSSXAudiofb);
#ifdef SKIP_ASM
void cSSXAudio::Update(float dt, bool)
{
    PC_HOOK(snd_update, this); // PC: a monster trick's speech faded out (pc/monstertricks.cpp)
    if (::PlayThunder()) {
        cAudioInterface::bxAudio()->PlayThunder(0.0f);
    }
    cController::Update(dt);
    if (mDuckStream != kNoDuckStream) {
        if (!mDuckedStreamHasStarted) {
            if (STREAM_Playing(mDuckStream)) {
                mDuckedStreamHasStarted = 1;
            }
        } else if (!STREAM_Playing(mDuckStream)) {
            DuckToStream(kNoDuckStream, 0.5f, 1.0f);
        }
    }
    UpdateDuck();
    UpdateMix();
    if (cAudioInterface::getApp()->Game != 0) {
        UpdateAirTimeVolume();
        if (mAudioUpdateState == INGAME_UPDATE) {
            if (!mAudioPaused) {
                UpdateMusicRamp();
            }
            PlayHistoryUpdate();
            if (cAudioInterface::getGame()->mCurrentStateID == kGFSM_Riding) {
                UpdateLift();
            } else {
                ResetLift();
            }
            UpdateAttachedSounds();
            HandleMusicRequest();
            UpdateTrackBanks();
            UpdateBoostBar();
            UpdateLandedUber();
            UpdateTimedEvent();
            UpdateTone();
            if (mAudioPaused && !(cPauseState_Flags & 2)) {
                ResumeAudio();
            }
        }
    }
    ApplyRMSData();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", GetFocusRider__9cSSXAudioi);
#ifdef SKIP_ASM
// The rider a view's sounds follow. There are two more questions to ask than a view's number: the best placed player on
// this machine (kFocusLeadingHuman), and the first (kFocusFirstHuman). In a replay it is always the first player.
cRider* cSSXAudio::GetFocusRider(int view)
{
    if (ReplayMode()) {
        return cAudioInterface::getAI()->getPlayer(0);
    }
    if (view == kFocusLeadingHuman) {
        int best = 0;
        int bestRanking = 30000;
        for (int i = 0; i < cAudioInterface::getAI()->getNumPlayers(); i++) {
            cRider* rider = cAudioInterface::getAI()->getRider(i);
            if (rider->isLocalHuman() && rider->RaceRanking < bestRanking) {
                bestRanking = rider->RaceRanking;
                best = i;
            }
        }
        return cAudioInterface::getAI()->getRider(best);
    }
    if (view == kFocusFirstHuman) {
        for (int i = 0; i < cAudioInterface::getAI()->getNumRiders(); i++) {
            cRider* rider = cAudioInterface::getAI()->getRider(i);
            if (rider->isLocalHuman()) {
                return rider;
            }
        }
    } else {
        for (int i = 0; i < cAudioInterface::getAI()->getNumRiders(); i++) {
            cRider* rider = cAudioInterface::getAI()->getRider(i);
            if (rider->getViewIndex() == view) {
                return rider;
            }
        }
    }
    return cAudioInterface::getAI()->getRider(0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", BANKMONITOR_DestroyAll__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::BANKMONITOR_DestroyAll()
{
    RemoveAllObjects();
    cBankMonitor::BANKMONITOR_DestroyAll();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_BANKMONITOR_DestroyAll1);
#ifdef SKIP_ASM
void cSSXAudio::BANKMONITOR_DestroyAll(tSndCallback callback)
{
    cBankMonitor::BANKMONITOR_DestroyAll(callback);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", FrontEndLoad__9cSSXAudio);
#ifdef SKIP_ASM
// The menus have the character select song and a bank of their own.
void cSSXAudio::FrontEndLoad()
{
    InitSoundLevels(eGameAudioState_FE);
    SetAudioUpdateState(FE_UPDATE);
    FileParser parser(kpBanksFilename, 0x100);
    char globalPath[128];
    char basePath[128];
    char file[96];
    char path[64];
    parser.Reset();
    if (parser.FindSection("GLOBAL")) {
        while (!parser.IsEOF()) {
            parser.GetName();
            parser.AssignString("BASEPATH", globalPath);
        }
    }
    parser.Reset();
    if (parser.FindSection("FE")) {
        strcpy(basePath, globalPath);
        while (!parser.IsEOF()) {
            char* key = parser.GetName();
            parser.AssignString("BASEPATH", basePath);
            if (strcasecmp(key, "MAIN") == 0) {
                parser.AssignString("MAIN", file);
                sprintf(path, "%s%s%s", "data/", basePath, file);
                BANK_SyncLoad(kBANK_Main, path, 0);
            }
        }
    }
    DuckToStream(kNoDuckStream, 0.5f, 1.0f);
    PlaySong("charsel", kBANK_SongLoops, GetCurrAppliedVolumePtr(keVolumeControl_Music, 0), 1);
    SetSongTag(kSONGTAG_CharSel);
    mFrontEndMusicMode = 10;
    mFrontEndRadioModeID = mRadioModeID;
    ResumeAudio();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", FrontEndFadeSong__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::FrontEndFadeSong()
{
    SetMusicState(1);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", FrontEndPurge__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::FrontEndPurge()
{
    if (mRadioModeID == kRADIOMODE_MOUNTAIN || mFrontEndRadioModeID == kRADIOMODE_MOUNTAIN) {
        cMusicSys::StopSong();
    } else {
        FadeOut(1.0f);
    }
    SetAudioUpdateState(DEFAULT_UPDATE);
    MONITOR_DestroyAll();
    static_cast<cBankManager*>(this)->BANKMONITOR_DestroyAll();
    BANK_UnLoad(kBANK_Main);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", InGameLoad__9cSSXAudio);
#ifdef SKIP_ASM
// Loads the sound banks that data/config/banks.inf names for the mountain, and the crowd.
void cSSXAudio::InGameLoad()
{
    char section[64];
    char globalPath[128];
    strcpy(section, "WORLD");
    InitSoundLevels(eGameAudioState_Mountain);
    ASYNCSYS_Init(0, 0);
    strcpy(mUsedBank, "");
    mNextUsedBank = 0;
    FileParser parser(kpBanksFilename, 0x100);
    char basePath[128];
    char file[96];
    char path[112];
    parser.Reset();
    if (parser.FindSection("GLOBAL")) {
        while (!parser.IsEOF()) {
            if (strcasecmp(parser.GetName(), "BASEPATH") == 0) {
                parser.AssignString("BASEPATH", globalPath);
            }
        }
    }
    parser.Reset();
    char* name;
    while ((name = parser.FindNextSection()) != 0) {
        if (strcmp(name, section) == 0) {
            strcpy(basePath, globalPath);
            strcpy(mSwapBasePath, basePath);
            while (!parser.IsEOF()) {
                char* key = parser.GetName();
                parser.AssignString("BASEPATH", basePath);
                if (strcasecmp(key, "MAIN") == 0) {
                    parser.AssignString("MAIN", file);
                    sprintf(path, "%s%s%s", "data/", basePath, file);
                    BANK_SyncLoad(kBANK_Main, path, 0);
                } else if (strcasecmp(key, "BOARD") == 0) {
                    parser.AssignString("BOARD", file);
                    sprintf(path, "%s%s%s", "data/", basePath, file);
                    BANK_SyncLoad(kBANK_Board, path, 0);
                } else if (strcasecmp(key, "SPUBOARD") == 0) {
                    parser.AssignString("SPUBOARD", file);
                    sprintf(path, "%s%s%s", "data/", basePath, file);
                    BANK_SyncLoad(kBANK_SpuBoard, path, 0);
                } else if (strcasecmp(key, "CROWD") == 0) {
                    parser.AssignString("CROWD", file);
                    sprintf(path, "%s%s%s", "data/", basePath, file);
                    BANK_SyncLoad(kBANK_Crowd, path, 0);
                } else if (strcasecmp(key, "AUX") == 0) {
                    parser.AssignString("AUX", file);
                    sprintf(path, "%s%s%s", "data/", basePath, file);
                    BANK_SyncLoad(kBANK_Aux, path, 0);
                } else if (strcasecmp(key, "TRICKY") == 0) {
                    parser.AssignString("TRICKY", file);
                    sprintf(path, "%s%s%s", "data/", basePath, file);
                    BANK_SyncLoad(kBANK_Tricky, path, 0);
                } else if (strcasecmp(key, "MOUNTAIN") == 0) {
                    parser.AssignString("MOUNTAIN", file);
                    sprintf(path, "%s%s%s", "data/", basePath, file);
                    BANK_SyncLoad(kBANK_Mountain, path, 0);
                } else if (strcasecmp(key, "TRANSPORT") == 0) {
                    parser.AssignString("TRANSPORT", file);
                    sprintf(path, "%s%s%s", "data/", basePath, file);
                    BANK_SyncLoad(kBANK_Transport, path, 0);
                } else if (strcasecmp(key, "LAND") == 0) {
                    parser.AssignString("LAND", file);
                    sprintf(path, "%s%s%s", "data/", basePath, file);
                    BANK_SyncLoad(kBANK_Land, path, 0);
                }
            }
        }
    }
    BANK_AllocMem(kBANK_Swap, 0x19000, 0, 0);
    BANK_AllocMem(kBANK_SongLoops, 0x6A400, 0, 0);
    NewRace();
    if (GamePath() == kGAMEPATH_MULTIPLAYER) {
        Init(kpCrowdFilename, section, 2, kBANK_Crowd);
    } else {
        Init(kpCrowdFilename, section, 1, kBANK_Crowd);
    }
    LoadGruntBanks(0);
    mRaceMusicOn = 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", InGameInit__9cSSXAudio);
#ifdef SKIP_ASM
WPR_DECLARE(sound)

// An event begins: the player's own radio settings, the music, and the painted ground's audio
// (UpdateAudioWorldPainter).
void cSSXAudio::InGameInit()
{
    cBERewardInterface* rewards = (cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward);
    int character = cAudioInterface::getAI()->getRider(0)->getIdentity();
    tSongMaskS radioPlayList = rewards->getPlayList(0, character);
    PC_HOOK(music_playlist_load, &radioPlayList); // PC: the song packs' ticked songs (pc/packmusic.cpp)
    SetRadioMode(rewards->getRadioMode(0, character));
    SetRadioPlayList(radioPlayList);
    if (!mSongPlaying || GetSongTag() != kSONGTAG_PkTrans) {
        PickRandomSong();
            NewRace();
            if (GamePath() == kGAMEPATH_WORLDCIRCUIT) {
            StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
        } else {
            StartLocationMusic(36, 0, kPEAKBIT_FromLocation, 0);
        }
    }
    ResetLift();
    cWorldPainterMan* painterMan = SSXApp->Game->World->m_pWorldPainterMan;
    mpMusicTriggerQuery[0] = painterMan->getQuery(kWPR_MusicTrigger_sound);
    mpMusicTriggerQuery[1] = painterMan->getQuery(kWPR_MusicTrigger_sound);
    mpAmbienceQuery[0] = painterMan->getQuery(kWPR_Ambience_sound);
    mpAmbienceQuery[1] = painterMan->getQuery(kWPR_Ambience_sound);
    mpMixQuery[0] = painterMan->getQuery(kWPR_Mix_sound);
    mpMixQuery[1] = painterMan->getQuery(kWPR_Mix_sound);
    unk_626C = 0;
    mMusicRequestPending = 0;
    mPlayingTone = 0;
    mLastMusicTriggerType = -1;
    mLastMusicTriggerValue = -1;
    mMusicTriggerReady = 1;
    *(char*)&mLastPatchRID = 50;    // the resource id's track byte
    DuckToStream(kNoDuckStream, 0.5f, 1.0f);
    mMusicRampState = kMUSICRAMP_Idle;
    NewRace();
    if (GamePath() == kGAMEPATH_WORLDCIRCUIT) {
        for (int i = 0; i < kMAX_LOCATIONS; i++) {
            cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
            mFirstTimeOnTrack[i] = players->isFirstTimeOnTrack(cAudioInterface::getAI()->getRider(0)->getAIIndex(), i);
        }
    }
    ResetLastMusicState();
    StartEvent();
    ScheduleDJOpening();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", InGameDeInit__9cSSXAudio);
#ifdef SKIP_ASM
static inline void DeleteQuery(tWorldPainterQuery*& query)
{
    delete query;
    query = 0;
}

void cSSXAudio::InGameDeInit()
{
    ResumeAudio();
    SetAudioUpdateState(DEFAULT_UPDATE);
    cMusicSys::StopSong();
    StopTone(0.0f);
    ClearPendingLines();
    StopAllRiderSounds();
    DeleteQuery(mpMusicTriggerQuery[0]);
    DeleteQuery(mpMusicTriggerQuery[1]);
    DeleteQuery(mpAmbienceQuery[0]);
    DeleteQuery(mpAmbienceQuery[1]);
    DeleteQuery(mpMixQuery[0]);
    DeleteQuery(mpMixQuery[1]);
    ResetAttachedSounds();
    MixVolume(0);
    MONITOR_DestroyAll();
    static_cast<cBankManager*>(this)->BANKMONITOR_DestroyAll();
    PurgeInstance(0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", InGamePurge__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::InGamePurge()
{
    cCrowdSys::Shutdown();
    ASYNCSYS_CancelAll();
    for (int i = 0; i < kNumBanks; i++) {
        if (i != kBANK_LoadingLoop) {
            BANK_UnLoad(i);
        }
    }
    BANK_DeallocMem(kBANK_Swap);
    BANK_DeallocMem(kBANK_SongLoops);
    ASYNCSYS_DeInit();
    UnloadGruntBanks();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_AttachAudioBank);
#ifdef SKIP_ASM
// A part of the mountain has come from disc with a sound bank: the bank's number (0 or 1) is in the resource id's upper
// bits, the part's track in its low byte.
void cSSXAudio::AttachAudioBank(unsigned int resourceID, char* data)
{
    unsigned int bank = resourceID >> 8;
    if (data != 0) {
        BANK_Attach(kBANK_Track0 + bank, data, 0x20000);
        mTrackBankLoaded[bank] = 1;
        mTrackBankLoadedSection[bank] = resourceID & 0xFF;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", UnAttachAudioBank__9cSSXAudioUi);
#ifdef SKIP_ASM
void cSSXAudio::UnAttachAudioBank(unsigned int resourceID)
{
    unsigned int bank = resourceID >> 8;
    if ((unsigned int)mTrackBankLoadedSection[bank] != (resourceID & 0xFF)) {
        return;
    }
    if (bank == 0) {
        BANKMONITOR_StopBank(BANK_Handle(kBANK_Track0), 0.0f);
    } else {
        StopTone(0.0f);
        BANKMONITOR_StopBank(BANK_Handle(kBANK_Track1), 0.0f);
    }
    if (mTrackBankLoaded[bank]) {
        BANK_UnAttach(bank + kBANK_Track0);
        mTrackBankLoaded[bank] = 0;
        mTrackBankLoadedSection[bank] = -1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", StartEvent__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::StartEvent()
{
    SetAudioUpdateState(INGAME_UPDATE);
    gWorldTriggerManager->ResetStates();
    BeginAllRiderSound();
    mGruntCycle = cAudioInterface::getGame()->AI->AITick;
    NewRace();
    if (GamePath() == kGAMEPATH_SINGLEEVENT || GamePath() == kGAMEPATH_MULTIPLAYER) {
        SpeakPALine8379();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", OnFinishEvent__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// A view's rider finishes: the crowd cheers, the song ends (or goes on quietly until the next heat) and the PA says the
// place, for good once all heats are over.
void cSSXAudio::OnFinishEvent(cRider* rider)
{
    if (rider != GetFocusRider(rider->getViewIndex())) {
        return;
    }
    gSSXAudio->PlayTrickCheer(2, ReplayMode() ? 0 : rider->getViewIndex());
    int endSong = 1;
    WipeoutSlideEnd(rider);
    WipeoutTumbleEnd(rider);
    EndUberSpin(rider);
    cGameModeMan* gameModeMan = SSXApp->GameModeMan;
    int nextHeat = gameModeMan->iNextHeat;
    int heat = gameModeMan->iHeatNum;
    PC_HOOK(music_heats, &heat, &nextHeat); // PC: online, a match's heats (pc/net/match.cpp)
    NewRace();
    int gameMode = GameMode();
    if ((gameMode == kGAMEMODE_BIGAIR || gameMode == kGAMEMODE_HALFPIPE) && heat < nextHeat) {
        if (IsMusicRadioMode()) {
            SetMusicState(36);
            endSong = 0;
            mRaceMusicOn = 0;
        }
    }
    PC_HOOK(music_finish, this, &endSong); // PC: online, the song held, not ended (pc/net/match.cpp)
    if (endSong) {
        if (IsMusicRadioMode()) {
            SetMusicState(10);
        }
    }
    NewRace();
    if (!rider->mDidNotFinish) {
        if (IsRaceEvent()) {
            SpeakPARiderPlace(rider);
        } else if (GamePath() == kGAMEPATH_MULTIPLAYER) {
            if (cAudioInterface::getAI()->isRaceFinished()) {
                SpeakPARiderPlace(rider);
            } else {
                SpeakPAPlace(rider, 0, -1);
            }
        } else if (heat < cGameModeMan::kFinalHeat) {
            SpeakPAPlace(rider, 0, -1);
        } else {
            SpeakPARiderPlace(rider);
        }
    }
    if (GamePath() == kGAMEPATH_WORLDCIRCUIT) {
        RecordHeatResult();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", RestartEvent__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::RestartEvent()
{
    ResetAudioVariables();
    if (!IsFreeride() && !PlayHistoryExists(kPlayEvent_Start, 0)) {
        PlayHistoryAdd(kPlayEvent_Start, 0, kPlayHistoryNoTimeout, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", PartialRestart__9cSSXAudio);
#ifdef SKIP_ASM
// The next heat begins. The DJ opens it unless that was done already.
void cSSXAudio::PartialRestart()
{
    ResetAudioVariables();
    if (IsBigAirEvent() || IsHalfpipeEvent()) {
        if (!IsFreeride() && mGateDropHeat >= SSXApp->GameModeMan->iNextHeat
            && !PlayHistoryExists(kPlayEvent_Start, 0)) {
            PlayHistoryAdd(kPlayEvent_Start, 0, kPlayHistoryNoTimeout, 0, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", ResetAudioVariables__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::ResetAudioVariables()
{
    int i = 0;
    ResetLift();
    EndUberSpin(0);
    DuckToStream(kNoDuckStream, 0.5f, 1.0f);
    gWorldTriggerManager->ResetStates();
    int numRiders = cAudioInterface::getAI()->getNumRiders();
    for (; i < numRiders; i++) {
        WipeoutSlideEnd(cAudioInterface::getAI()->getRider(i));
        WipeoutTumbleEnd(cAudioInterface::getAI()->getRider(i));
    }
    mCurTrickPower[0] = 0.0f;
    mCurTrickPower[1] = 0.0f;
    if (mTurboRef > 0) {
        BANKMONITOR_StopHandle(mTurboHandle, MONITOR_BANK, 0.0f);
        mTurboRef = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", StartEventWithNoStartGate__9cSSXAudio);
#ifdef SKIP_ASM
// The peaks' time and points challenges, which start without a gate: what CountdownGateDrop does elsewhere.
void cSSXAudio::StartEventWithNoStartGate()
{
    mGruntCycle = cAudioInterface::getGame()->AI->AITick;
    NewRace();
    int gameMode = GameMode();
    if (gameMode != kGAMEMODE_TIMECHALLENGE && gameMode != kGAMEMODE_PNTSCHALLENGE) {
        return;
    }
    if (mSongPlaying) {
        SetMusicState(0);
    } else {
        PickRandomSong();
        StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
    }
    if (PlayHistoryExists(kPlayEvent_Start, 0)) {
        return;
    }
    int gameEvent = GameEvent();
    if (gameEvent == kGAMEEVENT_RIVALTIME || gameEvent == kGAMEEVENT_RIVALPOINTS) {
        if (GamePath() != kGAMEPATH_MULTIPLAYER) {
            mRiderRemarkPending = 1;
        } else {
            SpeakDJChoiceLine(0, 0);
            StartNextSpeech(0);
        }
    }
    mSongAnnouncePending = 1;
    mSongAnnounceNum = GetCurrentSongSedValue();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", Volume2Float__9cSSXAudioi);
#ifdef SKIP_ASM
// The options' volumes go from 0 to 11.
float cSSXAudio::Volume2Float(int setting)
{
    return bracket(0.0f, setting * (1.0f / 11.0f), 1.0f);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", ApplyMusicVolume__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::ApplyMusicVolume(int setting)
{
    float volume = Volume2Float(setting);
    SetCurrVolume(keVolumeControl_Music, volume);
    SetCurrVolume(keVolumeControl_Ambient, volume);
    if (mDJSpeech && mRadioModeID != kRADIOMODE_MOUNTAIN) {
        SetCurrVolume(keVolumeControl_DJ, volume);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", SetSFXVolume__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::SetSFXVolume(int setting)
{
    float volume = Volume2Float(setting);
    SetCurrVolume(keVolumeControl_SFX, volume);
    SetCurrVolume(keVolumeControl_PA, volume);
    SetCurrVolume(keVolumeControl_Board, volume);
    SetCurrVolume(keVolumeControl_Collision, volume);
    if (mArcadeSFX) {
        SetCurrVolume(keVolumeControl_ArcadeSFX, volume);
        SetCurrVolume(keVolumeControl_ArcadeSpeech, volume);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", ApplySpeechVolume__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::ApplySpeechVolume(int setting)
{
    SetCurrVolume(keVolumeControl_Character, Volume2Float(setting));
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", SetDJSpeech__9cSSXAudioi);
#ifdef SKIP_ASM
// The DJ belongs to the radio: silent with the mountain's ambience and the player's own playlist.
void cSSXAudio::SetDJSpeech(int on)
{
    if (on && mRadioModeID != kRADIOMODE_MOUNTAIN && mRadioModeID != kRADIOMODE_PLAYLIST) {
        SetCurrVolume(keVolumeControl_DJ, GetCurrSetVolume(keVolumeControl_Music));
        mDJSpeech = 1;
    } else {
        SetCurrVolume(keVolumeControl_DJ, 0.0f);
        mDJSpeech = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", SetArcadeSFX__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::SetArcadeSFX(int on)
{
    if (on) {
        SetCurrVolume(keVolumeControl_ArcadeSFX, GetCurrSetVolume(keVolumeControl_SFX));
        SetCurrVolume(keVolumeControl_ArcadeSpeech, GetCurrSetVolume(keVolumeControl_SFX));
    } else {
        SetCurrVolume(keVolumeControl_ArcadeSFX, 0.0f);
        SetCurrVolume(keVolumeControl_ArcadeSpeech, 0.0f);
    }
    mArcadeSFX = on;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", GetMusicVolumeSetting__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::GetMusicVolumeSetting()
{
    return (int)(GetCurrSetVolume(keVolumeControl_Music) * 11.0f);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", GetSFXVolume__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::GetSFXVolume()
{
    return (int)(GetCurrSetVolume(keVolumeControl_SFX) * 11.0f);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", GetSpeechVolumeSetting__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::GetSpeechVolumeSetting()
{
    return (int)(GetCurrSetVolume(keVolumeControl_Character) * 11.0f);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_SetCurrVolume);
#ifdef SKIP_ASM
// Each character's voice has a level of its own on top of the Character control's.
static inline void ApplyCharacterVolumes(cSSXAudio* audio, const float& volume)
{
    audio->mCharacterVolume[0] = volume * gMobyScaling;
    audio->mCharacterVolume[1] = volume * gKaoriScaling;
    audio->mCharacterVolume[2] = volume * gAerielScaling;
    audio->mCharacterVolume[3] = volume * gMacScaling;
    audio->mCharacterVolume[4] = volume * gZoeScaling;
    audio->mCharacterVolume[5] = volume * gGrommetScaling;
    audio->mCharacterVolume[6] = volume * gEliseScaling;
    audio->mCharacterVolume[7] = volume * gRocoScaling;
    audio->mCharacterVolume[8] = volume * gPsymonScaling;
    audio->mCharacterVolume[9] = volume * gDeiterScaling;
}

// Sets a volume control, 0 to 1. What a sound hears (appliedVolume) is that times the control's scale in the balance
// of the game (InitSoundLevels), the ducking and the mix.
void cSSXAudio::SetCurrVolume(int control, float volume)
{
    volume = MaxOf(MinOf(volume, 1.0f), 0.0f);
    tSoundVolume* sound = &mSoundVolume[control];
    switch (control) {
    case keVolumeControl_Master:
        sound->setVolume = volume;
        sound->curVolume = volume;
        break;
    case keVolumeControl_Music:
        sound->setVolume = volume;
        sound->curVolume = volume * gMusicScaling;
        UpdateSong();
        break;
    case keVolumeControl_DJ:
        sound->setVolume = volume;
        sound->curVolume = volume * gDJSpchScaling;
        break;
    case keVolumeControl_PA:
        sound->setVolume = volume;
        sound->curVolume = volume * gPASpchScaling;
        break;
    case keVolumeControl_Character:
        sound->setVolume = volume;
        sound->curVolume = volume * gCharSpchScaling;
        break;
    case keVolumeControl_SFX:
        sound->setVolume = volume;
        sound->curVolume = volume * gSFXScaling;
        break;
    case keVolumeControl_Board:
        sound->setVolume = volume;
        sound->curVolume = volume * gBoardScaling;
        break;
    case keVolumeControl_Collision:
        sound->setVolume = volume;
        sound->curVolume = volume * gCollisionScaling;
        break;
    case keVolumeControl_Ambient:
        sound->setVolume = volume;
        sound->curVolume = volume * gAmbientScaling;
        break;
    case keVolumeControl_ArcadeSFX:
        sound->setVolume = volume;
        sound->curVolume = volume * gArcadeSFXScaling;
        break;
    case keVolumeControl_ArcadeSpeech:
        sound->setVolume = volume;
        sound->curVolume = volume * gArcadeSpeechScaling;
        break;
    }
    sound->duckedVolume = sound->curVolume * mDuckLevel[control];
    sound->appliedVolume = sound->duckedVolume * mMixLevel[control];
    switch (control) {
    case keVolumeControl_Master:
        SNDmastervol((signed char)(int)(sound->appliedVolume * 127.0f));
        break;
    case keVolumeControl_Music:
        UpdateSong();
        break;
    case keVolumeControl_Character:
        ApplyCharacterVolumes(this, sound->appliedVolume);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", GetCurrSetVolume__9cSSXAudio14eVolumeControl);
#ifdef SKIP_ASM
float cSSXAudio::GetCurrSetVolume(eVolumeControl control)
{
    return mSoundVolume[control].setVolume;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", GetCurrAppliedVolume__9cSSXAudioii);
#ifdef SKIP_ASM
float cSSXAudio::GetCurrAppliedVolume(int control, int character)
{
    if (control != keVolumeControl_Character || character >= 10) {
        return mSoundVolume[control].appliedVolume;
    }
    return mCharacterVolume[character];
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetCurrAppliedVolumePtr);
#ifdef SKIP_ASM
float* cSSXAudio::GetCurrAppliedVolumePtr(int control, int character)
{
    if (control != keVolumeControl_Character || character >= 10) {
        return &mSoundVolume[control].appliedVolume;
    }
    return &mCharacterVolume[character];
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", GetCurrSetVolumePtr__9cSSXAudioi);
#ifdef SKIP_ASM
float* cSSXAudio::GetCurrSetVolumePtr(int control)
{
    return &mSoundVolume[control].setVolume;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", IncCurrVolume__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::IncCurrVolume(int control)
{
    SetCurrVolume(control, mSoundVolume[control].setVolume + 1.0f / 11.0f);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", DecCurrVolume__9cSSXAudioi);
#ifdef SKIP_ASM
void cSSXAudio::DecCurrVolume(int control)
{
    SetCurrVolume(control, mSoundVolume[control].setVolume - 1.0f / 11.0f);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", DuckVolume__9cSSXAudioUiff);
#ifdef SKIP_ASM
static inline void DuckControl(cSSXAudio* audio, int control, float level)
{
    audio->mDuckLevel[control] = level;
    audio->mSoundVolume[control].duckedVolume = audio->mSoundVolume[control].curVolume * level;
    audio->mSoundVolume[control].appliedVolume = audio->mSoundVolume[control].duckedVolume * audio->mMixLevel[control];
}

// Turns some controls (eDuckControls) down to a level, at once or in `time` seconds.
void cSSXAudio::DuckVolume(unsigned int controls, float finalLevel, float time)
{
    if (PC_HOOK_HANDLED(audio_duck, this, controls, finalLevel)) { // PC: an online catch-up's hold (pc/net/netglue.cpp)
        return;
    }
    if (time == 0.0f) {
        if (controls & kDuck_Music) {
            DuckControl(this, keVolumeControl_Music, finalLevel);
        }
        if (controls & kDuck_SFX) {
            DuckControl(this, keVolumeControl_SFX, finalLevel);
        }
        if (controls & kDuck_Character) {
            DuckControl(this, keVolumeControl_Character, finalLevel);
            ApplyCharacterVolumes(this, mSoundVolume[keVolumeControl_Character].appliedVolume);
        }
        if (controls & kDuck_DJ) {
            DuckControl(this, keVolumeControl_DJ, finalLevel);
        }
        if (controls & kDuck_PA) {
            DuckControl(this, keVolumeControl_PA, finalLevel);
        }
        if (controls & kDuck_Board) {
            DuckControl(this, keVolumeControl_Board, finalLevel);
        }
        if (controls & kDuck_Collision) {
            DuckControl(this, keVolumeControl_Collision, finalLevel);
        }
        if (controls & kDuck_Ambient) {
            DuckControl(this, keVolumeControl_Ambient, finalLevel);
        }
        if (controls & kDuck_ArcadeSFX) {
            DuckControl(this, keVolumeControl_ArcadeSFX, finalLevel);
        }
        if (controls & kDuck_ArcadeSpeech) {
            DuckControl(this, keVolumeControl_ArcadeSpeech, finalLevel);
        }
    } else {
        mCurDuck = controls;
        mDuckFinalValue = finalLevel;
        mDuckStep = (finalLevel - mDuckCurValue) / time * (1.0f / 60.0f);
        if (mDuckStep != 0.0f) {
            mDucking = 1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", UpdateDuck__9cSSXAudio);
#ifdef SKIP_ASM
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
        if (mCurDuck & kDuck_Music) {
            DuckControl(this, keVolumeControl_Music, mDuckCurValue);
        }
        if (mCurDuck & kDuck_SFX) {
            DuckControl(this, keVolumeControl_SFX, mDuckCurValue);
        }
        if (mCurDuck & kDuck_Character) {
            DuckControl(this, keVolumeControl_Character, mDuckCurValue);
            ApplyCharacterVolumes(this, mSoundVolume[keVolumeControl_Character].appliedVolume);
        }
        if (mCurDuck & kDuck_DJ) {
            DuckControl(this, keVolumeControl_DJ, mDuckCurValue);
        }
        if (mCurDuck & kDuck_PA) {
            DuckControl(this, keVolumeControl_PA, mDuckCurValue);
        }
        if (mCurDuck & kDuck_Board) {
            DuckControl(this, keVolumeControl_Board, mDuckCurValue);
        }
        if (mCurDuck & kDuck_Collision) {
            DuckControl(this, keVolumeControl_Collision, mDuckCurValue);
        }
        if (mCurDuck & kDuck_Ambient) {
            DuckControl(this, keVolumeControl_Ambient, mDuckCurValue);
        }
        if (mCurDuck & kDuck_ArcadeSFX) {
            DuckControl(this, keVolumeControl_ArcadeSFX, mDuckCurValue);
        }
        if (mCurDuck & kDuck_ArcadeSpeech) {
            DuckControl(this, keVolumeControl_ArcadeSpeech, mDuckCurValue);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", DuckToStream__9cSSXAudioiff);
#ifdef SKIP_ASM
// Turns the other sounds down for as long as a stream plays (Update watches it), or with kNoDuckStream up again.
void cSSXAudio::DuckToStream(int duckStream, float fadeTime, float duckLevel)
{
    if (duckStream == kNoDuckStream) {
        if (mStreamIsDucked) {
            DuckVolume(StreamToDuckVolumeControl(mDuckStream), 1.0f, fadeTime);
            mDuckScale = duckLevel;
            mDuckStream = duckStream;
            mStreamIsDucked = 0;
        }
    } else if (!mStreamIsDucked) {
        DuckVolume(StreamToDuckVolumeControl(duckStream), duckLevel, fadeTime);
        mDuckStream = duckStream;
        mStreamIsDucked = 1;
        mDuckScale = duckLevel;
        mDuckedStreamHasStarted = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", LoadMixes__9cSSXAudio);
#ifdef SKIP_ASM
// Reads the mixes, one a section: the controls' levels in percent and the time a change takes in milliseconds.
void cSSXAudio::LoadMixes()
{
    mNumAudioMixes = 0;
    FileParser parser(kpAudioMixFilename, 0x100);
    int value;
    parser.Reset();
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
    while (mNumAudioMixes < 25 && parser.FindNextSection() != 0) {
        while (!parser.IsEOF()) {
            char* key = parser.GetName();
            if (strcasecmp(key, "MUSIC") == 0) {
                parser.AssignInt("MUSIC", &value);
                mAudioMixes[mNumAudioMixes].musicLevel = value;
            } else if (strcasecmp(key, "DJ") == 0) {
                parser.AssignInt("DJ", &value);
                mAudioMixes[mNumAudioMixes].djLevel = value;
            } else if (strcasecmp(key, "PA") == 0) {
                parser.AssignInt("PA", &value);
                mAudioMixes[mNumAudioMixes].paLevel = value;
            } else if (strcasecmp(key, "CHARACTER") == 0) {
                parser.AssignInt("CHARACTER", &value);
                mAudioMixes[mNumAudioMixes].characterLevel = value;
            } else if (strcasecmp(key, "BOARD") == 0) {
                parser.AssignInt("BOARD", &value);
                mAudioMixes[mNumAudioMixes].boardLevel = value;
            } else if (strcasecmp(key, "COLLISION") == 0) {
                parser.AssignInt("COLLISION", &value);
                mAudioMixes[mNumAudioMixes].collisionLevel = value;
            } else if (strcasecmp(key, "AMBIENT") == 0) {
                parser.AssignInt("AMBIENT", &value);
                mAudioMixes[mNumAudioMixes].ambientLevel = value;
            } else if (strcasecmp(key, "ARCADESFX") == 0) {
                parser.AssignInt("ARCADESFX", &value);
                mAudioMixes[mNumAudioMixes].arcadeSFXLevel = value;
            } else if (strcasecmp(key, "ARCADESPEECH") == 0) {
                parser.AssignInt("ARCADESPEECH", &value);
                mAudioMixes[mNumAudioMixes].arcadeSpeechLevel = value;
            } else if (strcasecmp(key, "TIME") == 0) {
                parser.AssignInt("TIME", &value);
                mAudioMixes[mNumAudioMixes].time = (float)value * 0.001f;
            }
        }
        mNumAudioMixes++;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", MixIntToFloat__9cSSXAudioii);
#ifdef SKIP_ASM
// A negative level leaves the control where it is, or is going.
float cSSXAudio::MixIntToFloat(int control, int percent)
{
    if (percent >= 0) {
        return percent * 0.01f;
    }
    if (mMixing) {
        return mMixFinalValue[control];
    }
    return mMixLevel[control];
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", MixVolume__9cSSXAudioi);
#ifdef SKIP_ASM
// Changes to another mix. The SFX control is not part of one.
void cSSXAudio::MixVolume(int mix)
{
    if (mix < 0) {
        mix = 0;
    }
    if (mix == mLastMix) {
        return;
    }
    mLastMix = mix;
    float musicLevel = MixIntToFloat(keVolumeControl_Music, mAudioMixes[mix].musicLevel);
    float djLevel = MixIntToFloat(keVolumeControl_DJ, mAudioMixes[mix].djLevel);
    float paLevel = MixIntToFloat(keVolumeControl_PA, mAudioMixes[mix].paLevel);
    float characterLevel = MixIntToFloat(keVolumeControl_Character, mAudioMixes[mix].characterLevel);
    float boardLevel = MixIntToFloat(keVolumeControl_Board, mAudioMixes[mix].boardLevel);
    float collisionLevel = MixIntToFloat(keVolumeControl_Collision, mAudioMixes[mix].collisionLevel);
    float ambientLevel = MixIntToFloat(keVolumeControl_Ambient, mAudioMixes[mix].ambientLevel);
    float arcadeSFXLevel = MixIntToFloat(keVolumeControl_ArcadeSFX, mAudioMixes[mix].arcadeSFXLevel);
    float arcadeSpeechLevel = MixIntToFloat(keVolumeControl_ArcadeSpeech, mAudioMixes[mix].arcadeSpeechLevel);
    float time = mAudioMixes[mix].time;
    if (time == 0.0f) {
        mMixLevel[keVolumeControl_Music] = musicLevel;
        mMixLevel[keVolumeControl_DJ] = djLevel;
        mMixLevel[keVolumeControl_PA] = paLevel;
        mMixLevel[keVolumeControl_Character] = characterLevel;
        mMixLevel[keVolumeControl_Board] = boardLevel;
        mMixLevel[keVolumeControl_Collision] = collisionLevel;
        mMixLevel[keVolumeControl_Ambient] = ambientLevel;
        mMixLevel[keVolumeControl_ArcadeSFX] = arcadeSFXLevel;
        mMixLevel[keVolumeControl_ArcadeSpeech] = arcadeSpeechLevel;
        for (int i = 0; i < keVolumeControl_Num; i++) {
            mSoundVolume[i].appliedVolume = mSoundVolume[i].duckedVolume * mMixLevel[i];
        }
        ApplyCharacterVolumes(this, mSoundVolume[keVolumeControl_Character].appliedVolume);
    } else {
        ChangeMixFinalAndStepValues(keVolumeControl_Music, musicLevel, time,
                                    mAudioMixes[mix].musicLevel != tAudioMix::kKeepLevel);
        ChangeMixFinalAndStepValues(keVolumeControl_DJ, djLevel, time,
                                    mAudioMixes[mix].djLevel != tAudioMix::kKeepLevel);
        ChangeMixFinalAndStepValues(keVolumeControl_PA, paLevel, time,
                                    mAudioMixes[mix].paLevel != tAudioMix::kKeepLevel);
        ChangeMixFinalAndStepValues(keVolumeControl_Character, characterLevel, time,
                                    mAudioMixes[mix].characterLevel != tAudioMix::kKeepLevel);
        ChangeMixFinalAndStepValues(keVolumeControl_Board, boardLevel, time,
                                    mAudioMixes[mix].boardLevel != tAudioMix::kKeepLevel);
        ChangeMixFinalAndStepValues(keVolumeControl_Collision, collisionLevel, time,
                                    mAudioMixes[mix].collisionLevel != tAudioMix::kKeepLevel);
        ChangeMixFinalAndStepValues(keVolumeControl_Ambient, ambientLevel, time,
                                    mAudioMixes[mix].ambientLevel != tAudioMix::kKeepLevel);
        ChangeMixFinalAndStepValues(keVolumeControl_ArcadeSFX, arcadeSFXLevel, time,
                                    mAudioMixes[mix].arcadeSFXLevel != tAudioMix::kKeepLevel);
        ChangeMixFinalAndStepValues(keVolumeControl_ArcadeSpeech, arcadeSpeechLevel, time,
                                    mAudioMixes[mix].arcadeSpeechLevel != tAudioMix::kKeepLevel);
        mMixing = 1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", ChangeMixFinalAndStepValues__9cSSXAudioiffb);
#ifdef SKIP_ASM
void cSSXAudio::ChangeMixFinalAndStepValues(int control, float level, float time, bool changes)
{
    mMixFinalValue[control] = level;
    if (level != mMixLevel[control]) {
        if (changes) {
            mMixStep[control] = (level - mMixLevel[control]) / time * (1.0f / 60.0f);
        }
    } else {
        mMixStep[control] = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", UpdateMix__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::UpdateMix()
{
    if (!mMixing) {
        return;
    }
    mMixing = 0;
    for (int i = 0; i < keVolumeControl_Num; i++) {
        if (mMixStep[i] == 0.0f) {
            continue;
        }
        mMixLevel[i] += mMixStep[i];
        if (mMixStep[i] < 0.0f) {
            if (mMixLevel[i] <= mMixFinalValue[i]) {
                mMixLevel[i] = mMixFinalValue[i];
                mMixStep[i] = 0.0f;
            } else {
                mMixing = 1;
            }
        } else {
            if (mMixLevel[i] >= mMixFinalValue[i]) {
                mMixLevel[i] = mMixFinalValue[i];
                mMixStep[i] = 0.0f;
            } else {
                mMixing = 1;
            }
        }
        mSoundVolume[i].appliedVolume = mSoundVolume[i].duckedVolume * mMixLevel[i];
    }
    ApplyCharacterVolumes(this, mSoundVolume[keVolumeControl_Character].appliedVolume);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", GetClosestCamera__9cSSXAudioPC8t4Vector);
#ifdef SKIP_ASM
// Which of two views is nearer to a place.
// FAKEMATCH: `nearest` pinned to $2; retail's register allocation puts it there by itself (94.02% without).
int cSSXAudio::GetClosestCamera(const t4Vector* pos)
{
    if (GetNumViews() < 2) {
        return 0;
    }
    t4Vector offset0 = GetCameraPos(0) - *pos;
    t4Vector offset1 = GetCameraPos(1) - *pos;
    register int nearest FM_REG("$2") = 0;
    if (!(Vec4Dot(offset0, offset0) < Vec4Dot(offset1, offset1))) {
        nearest = 1;
    }
    return nearest;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_GetClosestCamera1);
#ifdef SKIP_ASM
// The view that hears a rider: the rider's own, or the nearer one.
int cSSXAudio::GetClosestCamera(cRider* rider)
{
    if (!cAudioInterface::isInGame()) {
        return 0;
    }
    if (rider->isLocalHuman()) {
        return rider->getViewIndex();
    }
    if (GetNumViews() == 1) {
        return 0;
    }
    return GetClosestCamera(rider->getPosition());
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", GetCameraPos__9cSSXAudioi);
#ifdef SKIP_ASM
const t4Vector& cSSXAudio::GetCameraPos(int view)
{
    return cAudioInterface::getGameView(view)->Pose.P;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", ReplayMode__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::ReplayMode()
{
    if (cAudioInterface::isInGame()) {
        if (cAudioInterface::getGame()->Replay != 0) {
            if (cAudioInterface::getGame()->Replay->isPlayback()) {
                return true;
            }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", CameraInRange__9cSSXAudioRC8t4Vectorf);
#ifdef SKIP_ASM
// The first view whose camera is within a radius (in metres) of a place, or -1.
int cSSXAudio::CameraInRange(const t4Vector& pos, float radius)
{
    float distSq = radius * 100.0f;
    distSq = distSq * distSq;
    for (int i = 0; i < GetNumViews(); i++) {
        t4Vector offset = GetCameraPos(i) - pos;
        if (Vec4Dot(offset, offset) < distSq) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", InCameraView__9cSSXAudioRC8t4Vectorf);
#ifdef SKIP_ASM
// Retail's test for "in front of the camera" is that the camera is higher than the place.
bool cSSXAudio::InCameraView(const t4Vector& pos, float radius)
{
    float distSq = radius * 100.0f;
    distSq = distSq * distSq;
    for (int i = 0; i < GetNumViews(); i++) {
        t4Vector offset = GetCameraPos(i) - pos;
        if (Vec4Dot(offset, offset) < distSq && offset.z > 0.0f) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", GetNumViews__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::GetNumViews()
{
    if (cAudioInterface::getApp()->Game != 0) {
        return cAudioInterface::getNumGameView();
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", InitSoundLevels__9cSSXAudio16eGameAudioStates);
#ifdef SKIP_ASM
// The balance between the volume controls, and between the characters' voices, in the menus and on the mountain.
void cSSXAudio::InitSoundLevels(eGameAudioStates state)
{
    if (state == eGameAudioState_FE) {
        gSFXScaling = 1.0f;
        gMusicScaling = 1.0f;
        gCharSpchScaling = 0.59999996f;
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
    } else if (state == eGameAudioState_Mountain) {
        gSFXScaling = 0.79999995f;
        gMusicScaling = 1.0f;
        gCharSpchScaling = 0.79999995f;
        gDJSpchScaling = 0.55f;
        gPASpchScaling = 0.42999998f;
        gBoardScaling = 0.75f;
        gCollisionScaling = 0.79999995f;
        gAmbientScaling = 0.5f;
        gArcadeSFXScaling = 0.75f;
        gArcadeSpeechScaling = 0.75f;
        gMobyScaling = 0.9f;
        gKaoriScaling = 0.9f;
        gAerielScaling = 0.9f;
        gMacScaling = 0.9f;
        gZoeScaling = 0.79999995f;
        gGrommetScaling = 0.84999996f;
        gEliseScaling = 0.9f;
        gRocoScaling = 1.0f;
        gPsymonScaling = 1.0f;
        gDeiterScaling = 0.95f;
    }
    SetCurrVolume(keVolumeControl_Master, GetCurrSetVolume(keVolumeControl_Master));
    SetCurrVolume(keVolumeControl_Music, GetCurrSetVolume(keVolumeControl_Music));
    SetCurrVolume(keVolumeControl_DJ, GetCurrSetVolume(keVolumeControl_DJ));
    SetCurrVolume(keVolumeControl_PA, GetCurrSetVolume(keVolumeControl_PA));
    SetCurrVolume(keVolumeControl_Character, GetCurrSetVolume(keVolumeControl_Character));
    SetCurrVolume(keVolumeControl_SFX, GetCurrSetVolume(keVolumeControl_SFX));
    SetCurrVolume(keVolumeControl_Board, GetCurrSetVolume(keVolumeControl_Board));
    SetCurrVolume(keVolumeControl_Collision, GetCurrSetVolume(keVolumeControl_Collision));
    SetCurrVolume(keVolumeControl_Ambient, GetCurrSetVolume(keVolumeControl_Ambient));
    SetCurrVolume(keVolumeControl_ArcadeSFX, GetCurrSetVolume(keVolumeControl_ArcadeSFX));
    SetCurrVolume(keVolumeControl_ArcadeSpeech, GetCurrSetVolume(keVolumeControl_ArcadeSpeech));
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", SetPreset__9cSSXAudioi);
#ifdef SKIP_ASM
// Which kinds of sound are on, for the debug menu. On is 10 of 11.
#define ON (10.0f / 11.0f)
#define OFF 0.0f
void cSSXAudio::SetPreset(int preset)
{
    mPreset = preset;
    switch (preset) {
    case kSOUNDPRESET_All:
        SetCurrVolume(keVolumeControl_Music, ON);
        SetCurrVolume(keVolumeControl_SFX, ON);
        SetCurrVolume(keVolumeControl_DJ, ON);
        SetCurrVolume(keVolumeControl_PA, ON);
        SetCurrVolume(keVolumeControl_Character, ON);
        SetCurrVolume(keVolumeControl_Board, ON);
        SetCurrVolume(keVolumeControl_Collision, ON);
        SetCurrVolume(keVolumeControl_Ambient, ON);
        SetCurrVolume(keVolumeControl_ArcadeSFX, ON);
        SetCurrVolume(keVolumeControl_ArcadeSpeech, ON);
        SetArcadeSFX(1);
        break;
    case kSOUNDPRESET_NoSpeech:
        SetCurrVolume(keVolumeControl_Music, ON);
        SetCurrVolume(keVolumeControl_SFX, ON);
        SetCurrVolume(keVolumeControl_DJ, OFF);
        SetCurrVolume(keVolumeControl_PA, OFF);
        SetCurrVolume(keVolumeControl_Character, OFF);
        SetCurrVolume(keVolumeControl_Board, ON);
        SetCurrVolume(keVolumeControl_Collision, ON);
        SetCurrVolume(keVolumeControl_Ambient, ON);
        SetCurrVolume(keVolumeControl_ArcadeSFX, OFF);
        SetCurrVolume(keVolumeControl_ArcadeSpeech, OFF);
        SetArcadeSFX(1);
        break;
    case kSOUNDPRESET_NoMusic:
        SetCurrVolume(keVolumeControl_Music, OFF);
        SetCurrVolume(keVolumeControl_SFX, ON);
        SetCurrVolume(keVolumeControl_DJ, ON);
        SetCurrVolume(keVolumeControl_PA, ON);
        SetCurrVolume(keVolumeControl_Character, ON);
        SetCurrVolume(keVolumeControl_Board, ON);
        SetCurrVolume(keVolumeControl_Collision, ON);
        SetCurrVolume(keVolumeControl_Ambient, ON);
        SetCurrVolume(keVolumeControl_ArcadeSFX, ON);
        SetCurrVolume(keVolumeControl_ArcadeSpeech, ON);
        SetArcadeSFX(1);
        break;
    case kSOUNDPRESET_EffectsOnly:
        SetCurrVolume(keVolumeControl_Music, OFF);
        SetCurrVolume(keVolumeControl_SFX, ON);
        SetCurrVolume(keVolumeControl_DJ, OFF);
        SetCurrVolume(keVolumeControl_PA, OFF);
        SetCurrVolume(keVolumeControl_Character, OFF);
        SetCurrVolume(keVolumeControl_Board, ON);
        SetCurrVolume(keVolumeControl_Collision, ON);
        SetCurrVolume(keVolumeControl_Ambient, ON);
        SetCurrVolume(keVolumeControl_ArcadeSFX, OFF);
        SetCurrVolume(keVolumeControl_ArcadeSpeech, OFF);
        SetArcadeSFX(1);
        break;
    case kSOUNDPRESET_MusicOnly:
        SetCurrVolume(keVolumeControl_Music, ON);
        SetCurrVolume(keVolumeControl_SFX, OFF);
        SetCurrVolume(keVolumeControl_DJ, OFF);
        SetCurrVolume(keVolumeControl_PA, OFF);
        SetCurrVolume(keVolumeControl_Character, OFF);
        SetCurrVolume(keVolumeControl_Board, OFF);
        SetCurrVolume(keVolumeControl_Collision, OFF);
        SetCurrVolume(keVolumeControl_Ambient, OFF);
        SetCurrVolume(keVolumeControl_ArcadeSFX, OFF);
        SetCurrVolume(keVolumeControl_ArcadeSpeech, OFF);
        SetArcadeSFX(0);
        break;
    case kSOUNDPRESET_Silent:
        SetCurrVolume(keVolumeControl_Music, OFF);
        SetCurrVolume(keVolumeControl_SFX, OFF);
        SetCurrVolume(keVolumeControl_DJ, OFF);
        SetCurrVolume(keVolumeControl_PA, OFF);
        SetCurrVolume(keVolumeControl_Character, OFF);
        SetCurrVolume(keVolumeControl_Board, OFF);
        SetCurrVolume(keVolumeControl_Collision, OFF);
        SetCurrVolume(keVolumeControl_Ambient, OFF);
        SetCurrVolume(keVolumeControl_ArcadeSFX, OFF);
        SetCurrVolume(keVolumeControl_ArcadeSpeech, OFF);
        SetArcadeSFX(0);
        break;
    }
}
#undef ON
#undef OFF
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", PrevPreset__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::PrevPreset()
{
    if (mPreset == kSOUNDPRESET_All) {
        mPreset = kSOUNDPRESET_Silent;
    } else {
        mPreset--;
    }
    SetPreset(mPreset);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", NextPreset__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::NextPreset()
{
    mPreset++;
    if (mPreset == kSOUNDPRESET_Num) {
        mPreset = kSOUNDPRESET_All;
    }
    SetPreset(mPreset);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", DelayMonitorTriggers__9cSSXAudio);
#ifdef SKIP_ASM
// Turns the world's triggers on in a quarter of a second.
void cSSXAudio::DelayMonitorTriggers()
{
    MONITOR_Create(250, (tMonitorCallback)&cSSXAudio::HandleDelayMonitorTriggers, 0, 0, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", HandleDelayMonitorTriggers__9cSSXAudioP16cMonitorInstance);
#ifdef SKIP_ASM
int cSSXAudio::HandleDelayMonitorTriggers(cMonitorInstance*)
{
    gWorldTriggerManager->MonitorTriggers(1, 0);
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", ReadPlayListNames__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::ReadPlayListNames()
{
    if (BXFILE_exists(kpPlayListFilename)) {
        FileParser parser(kpPlayListFilename, 0x100);
        mNumPlayLists = 0;
        while (mNumPlayLists < 20) {
            char* section = parser.FindNextSection();
            if (section == 0) {
                break;
            }
            strcpy(mPlayListName[mNumPlayLists], section);
            mNumPlayLists = mNumPlayLists + 1;
        }
    } else {
        mNumPlayLists = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", SelectPlayList__9cSSXAudioPCc);
#ifdef SKIP_ASM
void cSSXAudio::SelectPlayList(const char* name)
{
    ClearActiveSongs();
    FileParser parser(kpPlayListFilename, 0x100);
    char song[64];
    if (parser.FindPartialSection(name)) {
        parser.SkipSectionNames();
        while (!parser.IsEOF()) {
            char* key = parser.GetName();
            if (strcasecmp("SONG", key) == 0) {
                parser.AssignString("SONG", song);
                AddActiveSongByName(song);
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
    func_002B4060(static_cast<cMusicSys*>(this));
    MUSIC_StoreDefaultActiveMap();
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", cSSXAudio_HandleUserChunk);
#ifdef SKIP_ASM
// The sound library calls it for the data that comes with a stream.
extern "C" void cSSXAudio_HandleUserChunk(void* msg)
{
    const SNDUSERDATAMSG* userData = (const SNDUSERDATAMSG*)msg;
    if (userData->type == kSNDUSERDATA_StreamHeader) {
        gSSXAudio->HandleStreamChunk(msg);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", HandleStreamChunk__9cSSXAudioPv);
#ifdef SKIP_ASM
void cSSXAudio::HandleStreamChunk(void*)
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", ApplyRMSData__9cSSXAudio);
#ifdef SKIP_ASM
// Turns the music down while a line is loud, by the loudness that came with its stream. Nothing fills that data in
// retail.
void cSSXAudio::ApplyRMSData()
{
    if (mValidRMSData) {
        if (mRMSFrameTick == (mRMSFrameTick / 2) * 2) {
            mRMSStepFrame = 0;
            mRMSCurValue = mRMSFinalValue;
            int i = (int)((float)(mRMSFrameTick * mRMSDataFrameRate) / cAppMan_TheAppMan->FrameRate);
            if (i < mRMSSize) {
                int loudness = (signed char)mRMSData[i];
                if (loudness > 0) {
                    int quiet, medium, loud;
                    float mediumLevel, loudLevel;
                    switch (GetLastSpeechVolumeID(0)) {
                    case keVolumeControl_DJ:
                        quiet = 0;
                        medium = 0;
                        loud = 30;
                        mediumLevel = 1.0f;
                        loudLevel = 0.0f;
                        break;
                    case keVolumeControl_PA:
                        loudLevel = 1.0f;
                        quiet = 30;
                        medium = 40;
                        loud = 50;
                        mediumLevel = 1.0f;
                        break;
                    default:
                        loudLevel = 1.0f;
                        quiet = 30;
                        medium = 40;
                        loud = 50;
                        mediumLevel = 1.0f;
                        break;
                    }
                    if (loudness < quiet) {
                        mRMSFinalValue = 1.0f;
                    } else if (loudness < medium) {
                        mRMSFinalValue = mediumLevel;
                    } else if (loudness < loud) {
                        mRMSFinalValue = mediumLevel;
                    } else {
                        mRMSFinalValue = loudLevel;
                    }
                } else {
                    mRMSFinalValue = 1.0f;
                }
            } else {
                mValidRMSData = 0;
                mRMSFinalValue = 1.0f;
            }
            mRMSStepValue = mRMSFinalValue - mRMSCurValue;
        }
        mRMSFrameTick++;
    }
    if (mRMSStepFrame <= 0) {
        if (mRMSStepFrame == 0) {
            DuckByRMS(mRMSFinalValue);
            mRMSStepFrame++;
        } else {
            mRMSCurValue += mRMSStepValue;
            DuckByRMS(mRMSCurValue);
            mRMSStepFrame++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", DuckByRMS__9cSSXAudiof);
#ifdef SKIP_ASM
void cSSXAudio::DuckByRMS(float duckLevel)
{
    if (mLastRMSDuckLevel != duckLevel) {
        DuckVolume(kDuck_Music, duckLevel, 0.0f);
        mLastRMSDuckLevel = duckLevel;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", CancelRMSData__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::CancelRMSData()
{
    mValidRMSData = 0;
    mRMSFinalValue = 1.0f;
    mRMSStepFrame = 0;
    mRMSStepValue = 1.0f - mRMSCurValue;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", UpdateAudioWorldPainter__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
// The ground can be painted with music triggers, mixes and ambiences. This looks at what is under a rider with a view.
void cSSXAudio::UpdateAudioWorldPainter(cRider* rider)
{
    unsigned int view = rider->getViewIndex();
    if (view >= 2) {
        return;
    }
    if (PC_HOOK_HANDLED(audio_world_painter, this, rider)) { // PC: an online catch-up's music hold (pc/net/netglue.cpp)
        return;
    }
    t4Vector pos;
    pos = *rider->getPosition();
    if (IsMusicRadioMode()) {
        func_0028D988(rider, (tWPInGameData*)mpMusicTriggerQuery[view]->queryPosition(pos.x, pos.y, -99999.0f));
        ReactToWPMixEvent(rider, (tWPInGameData*)mpMixQuery[view]->queryPosition(pos.x, pos.y, -99999.0f));
    }
    if (NeedWPAmbience()) {
        ReactToWPAmbienceEvent(rider, mpAmbienceQuery[view]->queryPosition(pos.x, pos.y, -99999.0f));
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", NeedWPAmbience__9cSSXAudio);
#ifdef SKIP_ASM
bool cSSXAudio::NeedWPAmbience()
{
    return mRadioModeID == kRADIOMODE_MOUNTAIN;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", ReactToWPAmbienceEvent__9cSSXAudioP6cRiderPC13tWPInGameData);
#ifdef SKIP_ASM
// A painted region's ambience, while the radio plays the mountain's.
void cSSXAudio::ReactToWPAmbienceEvent(cRider* rider, const tWPInGameData* data)
{
    if (rider != GetFocusRider(kFocusLeadingHuman)) {
        return;
    }
    if (data == 0) {
        return;
    }
    int ambience = data->BankID();
    if (ambience == -1) {
        return;
    }
    if (ambience == 31) {
        if (GetSongTag() != kSONGTAG_Peak1Amb) {
            StartLocationMusic(0, 0, kPEAKBIT_Peak1, 0);
        }
    } else if (ambience == 32) {
        if (GetSongTag() != kSONGTAG_Peak2Amb) {
            StartLocationMusic(0, 0, kPEAKBIT_Peak2, 0);
        }
    } else if (ambience != 33) {
        SetMusicState(ambience);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", RiderCreated__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::RiderCreated(cRider* rider)
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", RiderDeleted__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
void cSSXAudio::RiderDeleted(cRider* rider)
{
    StopRiderSound(rider);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", PlayAniTag__9cSSXAudioP6cRideri);
#ifdef SKIP_ASM
void cSSXAudio::PlayAniTag(cRider* rider, int tag)
{
    if (tag == kANITAG_BindingsOff) {
        BindingsOff(rider);
    } else if (tag == kANITAG_BindingsOn) {
        BindingsOn(rider);
    } else if (tag == kANITAG_UndoBindings) {
        UndoBindings(rider);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", PauseAudio__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::PauseAudio()
{
    if (!mAudioPaused) {
        PauseSFX();
        PauseSong();
        mAudioPaused = 1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", ResumeAudio__9cSSXAudio);
#ifdef SKIP_ASM
void cSSXAudio::ResumeAudio()
{
    if (mAudioPaused) {
        ResumeSong();
        ResumeSFX();
        mAudioPaused = 0;
        if (mStopSpeechOnResume) {
            PurgeInstance(0);
            ClearPendingLines();
            mStopSpeechOnResume = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", GetCharacterLevel__9cSSXAudioP6cRider);
#ifdef SKIP_ASM
int cSSXAudio::GetCharacterLevel(cRider* rider)
{
    int statLevel
        = ((cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat))->getStatLevel(rider->getAIIndex());
    if (statLevel < 4) {
        return 0;
    }
    if (statLevel < 8) {
        return 1;
    }
    return 2;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", ReactToWPMixEvent__9cSSXAudioP6cRiderP13tWPInGameData);
#ifdef SKIP_ASM
void cSSXAudio::ReactToWPMixEvent(cRider* rider, tWPInGameData* data)
{
    if (rider == GetFocusRider(kFocusLeadingHuman) && data != 0) {
        MixVolume(data->MixPreset());
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", BEAudioModeToAudioMode__9cSSXAudioUc);
#ifdef SKIP_ASM
int cSSXAudio::BEAudioModeToAudioMode(unsigned char beMode)
{
    int mode = keSOUNDDEF_MODE_STEREO;
    switch (beMode) {
    case 0:
        break;
    case 1:
        mode = keSOUNDDEF_MODE_DOLBYSURROUND;
        break;
    case 2:
        mode = keSOUNDDEF_MODE_MONO;
        break;
    case 3:
        mode = 3;
        break;
    }
    return mode;
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", AudioModeToBEAudioMode__9cSSXAudioi);
#ifdef SKIP_ASM
int cSSXAudio::AudioModeToBEAudioMode(int audioMode)
{
    int beMode = 0;
    switch (audioMode) {
    case keSOUNDDEF_MODE_STEREO:
        break;
    case keSOUNDDEF_MODE_DOLBYSURROUND:
        beMode = 1;
        break;
    case keSOUNDDEF_MODE_MONO:
        beMode = 2;
        break;
    case 3:
        beMode = 3;
        break;
    }
    return beMode;
}
#endif

//99.29%
INCLUDE_ASM("sound/ssxAudio", GetCurrentSoundMode__9cSSXAudio);
#ifdef SKIP_ASM
int cSSXAudio::GetCurrentSoundMode()
{
    return AudioModeToBEAudioMode(mAudioMode);
}
#endif

//100%
INCLUDE_ASM("sound/ssxAudio", PlayIntroMovieWithDJ__9cSSXAudio);
#ifdef SKIP_ASM
// True once, the first time the menus start.
int cSSXAudio::PlayIntroMovieWithDJ()
{
    int withDJ = mPlayIntroMovieWithDJ;
    mPlayIntroMovieWithDJ = 0;
    return withDJ;
}
#endif
