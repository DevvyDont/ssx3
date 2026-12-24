#ifndef SOUND_SSXAUDIO_H
#define SOUND_SSXAUDIO_H
#pragma interface

// cSSXAudio: everything one hears, on top of the sound systems it derives from: the riders' boards, the crowd and the
// weather, the music, the DJ and the announcer, and how loud all of that is against each other. One instance,
// gSSXAudio. Its functions stand in sound/ssxAudio.cpp, ssxSFX.cpp, ssxMusic.cpp and ssxSpeech.cpp; the volume and
// pitch curves, the member names' evidence and the class's layout in docs/classes/ssxaudio.md.
//
// cSSXAudio : cController : cCrowdSys (: cMidiSys : cBankSys), cMusicSys, cSpeechSys, which share one cStreamSys, one
// cBankManager and one cSoundSys (virtual bases).

#include "common.h"
#include "layout.h"
#include "vtable.h"
#include "sound/asyncsys.h" // cCircBuffer
#include "sound/soundsys.h" // eSOUNDDEF_MODE, eSOUNDMANAGER_SETMODE
#include "bx/math3d.h"
#include "sound/musicsys.h"
#include "sound/speechsys.h"
#include "sound/bankmonitor.h"
#include "sound/crowdsys.h"
#include "visualfx/avalanche.h" // tAvalanchePositionalData
#include "sound/controller.h"   // the base
#include "be/belocationid.h"

struct cBankManager;
struct cStreamSys;
struct cSoundSys;
struct tInstanceRecord;
struct tWorldPainterQuery; // worldpainter/worldpainterquery.h

// A curve of five points for a volume or a pitch, straight between them.
struct AudioTable {
    float x[5];  // the keys, ascending
    float y[5];  // the value at each key

    // Methods bound to their retail symbols by asm labels.
    float evaluate(float x) __asm__("AudioTable_evaluate");
    static float evaluateByIndex(int i, float inputValue) __asm__("AudioTable_evaluateByIndex");
};

extern AudioTable gAudioTables[];

CHECK_OFFSET(AudioTable, x, 0x00);
CHECK_OFFSET(AudioTable, y, 0x14);
CHECK_SIZE(AudioTable, 0x28);

// A sound attached to an object of the world.
struct tAttachSoundStruct {
    enum { kModelMesh = -1 };   // the object as a whole
    int used;
    tInstanceRecord* inst;
    int mesh;       // which part of it moves the sound
    char unk_0C[0x4];
    t4Vector pos;
    int patch;
    int handle;
    char unk_28[0x8];
};

// One volume control: what it is set to, that times its scale, times its ducking, times its mix.
struct tSoundVolume {
    float setVolume;
    float curVolume;
    float duckedVolume;
    float appliedVolume;
};

// A mix: the controls' levels in percent, and the seconds it takes to get there.
struct tAudioMix {
    enum { kKeepLevel = -1 };

    int musicLevel;
    int djLevel;
    int paLevel;
    int characterLevel;
    int boardLevel;
    int collisionLevel;
    int ambientLevel;
    int arcadeSFXLevel;
    int arcadeSpeechLevel;
    float time;
};

CHECK_OFFSET(tAttachSoundStruct, pos, 0x10);
CHECK_OFFSET(tAttachSoundStruct, patch, 0x20);
CHECK_OFFSET(tAttachSoundStruct, handle, 0x24);
CHECK_SIZE(tAttachSoundStruct, 0x30);
CHECK_SIZE(tSoundVolume, 0x10);
CHECK_SIZE(tAudioMix, 0x28);

struct cBankMonitorInstance;
struct cRider;
struct cWipeoutControl;

struct SNDPLAYOPTS;
struct t4Vector;
struct tWPInGameData;

// The volume controls.
enum eVolumeControl {
    keVolumeControl_All = -1, keVolumeControl_Master = 0, keVolumeControl_Music = 1, keVolumeControl_DJ = 2,
    keVolumeControl_PA = 3, keVolumeControl_Character = 4, keVolumeControl_SFX = 5, keVolumeControl_Board = 6,
    keVolumeControl_Collision = 7, keVolumeControl_Ambient = 8, keVolumeControl_ArcadeSFX = 9,
    keVolumeControl_ArcadeSpeech = 10, keVolumeControl_Num = 11
};

// Sets of volume controls, which is what cSSXAudio::DuckVolume takes (names ours, after the controls).
enum eDuckControls {
    kDuck_Music = 0x1, kDuck_SFX = 0x2, kDuck_Character = 0x4, kDuck_DJ = 0x8, kDuck_Ambient = 0x10, kDuck_Board = 0x20,
    kDuck_Collision = 0x40, kDuck_PA = 0x80, kDuck_ArcadeSFX = 0x100, kDuck_ArcadeSpeech = 0x200
};

// What the audio system updates each frame. Retail uses the menus' and the event's.
enum eUpdateState {
    DEFAULT_UPDATE = 0, FE_UPDATE = 1, MUSIC_UPDATE = 2, PREGAME_UPDATE = 3, PRERACE_UPDATE = 4, PRECOUNT_UPDATE = 5,
    INGAME_UPDATE = 6
};

// mDuckStream when no stream turns the others down.
enum { kNoDuckStream = 3 };

// GetFocusRider for the best placed player on this machine and for the first, instead of a view.
enum { kFocusLeadingHuman = -1, kFocusFirstHuman = -2 };

// The sound banks, named after their entries in data/config/banks.inf (InGameLoad).
enum eSoundBank {
    kBANK_Main = 0,         // the front end has its own in the same place
    kBANK_Board = 1,        // the board on hard surfaces
    kBANK_Mountain = 2,
    kBANK_Swap = 3,         // the one a world trigger asks for by name
    kBANK_Transport = 4,
    kBANK_Crowd = 5,
    kBANK_Aux = 6,
    kBANK_Tricky = 7,
    kBANK_Track0 = 8,       // the two that come with the parts of the mountain
    kBANK_Track1 = 9,
    kBANK_Land = 10,
    kBANK_SongLoops = 12,       // the beats laid over a song (cMusicSys)
    kBANK_LoadingLoop = 13,
    kBANK_PlayerGrunts = 14,
    kBANK_AIGrunts = 15,
    kBANK_SpuBoard = 16,    // the board on snow and ice
    kNumBanks = 17
};

// What a surface sounds like under the board (Surface). A bank has kBoardPatch_PerSurface sounds for each.
enum eBoardSound {
    kBoardSound_Packed = 0, kBoardSound_Powder = 1, kBoardSound_Loose = 2, kBoardSound_Ice = 3, kBoardSound_Metal = 4,
    kBoardSound_Wood = 5, kBoardSound_Rock = 7, kBoardSound_Glass = 8,
    kBoardSound_LeftRail = 9    // none: the next surface is a new one
};
enum eBoardPatch {
    kBoardPatch_Land = 1, kBoardPatch_Lift = 2, kBoardPatch_Carve = 3, kBoardPatch_Glide = 4, kBoardPatch_AILand = 5,
    kBoardPatch_AIGlide = 6, kBoardPatch_PerSurface = 8
};

// What the play history remembers a sound for (PlayHistoryAdd); an object of the world goes by its address.
enum ePlayEvent {
    kPlayEvent_Start = 0,       // the start of an event, so that the DJ opens it only once
    kPlayEvent_TakeLead = 1, kPlayEvent_Grunt = 3, kPlayEvent_Punch = 5, kPlayEvent_WallCollision = 6,
    kPlayEvent_RiderCollision = 7
};

// A sound's own pitch, for a pitch multiplier (4.12 fixed point).
enum { kNoBend = 0x1000 };

// Which kinds of sound are on, for the debug menu.
enum eSoundPreset {
    kSOUNDPRESET_All = 0, kSOUNDPRESET_NoSpeech = 1, kSOUNDPRESET_NoMusic = 2, kSOUNDPRESET_EffectsOnly = 3,
    kSOUNDPRESET_MusicOnly = 4, kSOUNDPRESET_Silent = 5, kSOUNDPRESET_Num = 6
};

enum eGameAudioStates { eGameAudioState_FE = 0, eGameAudioState_Mountain = 1 };

enum eCharGruntLength { keCharGruntLength_Short = 0, keCharGruntLength_Long = 1, keCharGruntLength_Cycle = 2 };

// The sounds an animation asks for by tag (PlayAniTag).
enum { kANITAG_BindingsOff = 80, kANITAG_BindingsOn = 81, kANITAG_UndoBindings = 82 };

// What a surface sounds like while the board glides or carves.
enum eSurfaceProgramType { keSurfaceProgram_Hard = 0, keSurfaceProgram_Soft = 1, keSurfaceProgram_Rail = 2 };

// A menu's sound: FE in the front end, IG in the game.
enum eMenuSoundType {
    keMenuSoundType_FEForward = 0, keMenuSoundType_FEBack = 1, keMenuSoundType_FELeftRight = 2,
    keMenuSoundType_FEUpDown = 3, keMenuSoundType_FEError = 4, keMenuSoundType_FEScrollText = 5,
    keMenuSoundType_FESelectText = 6, keMenuSoundType_FEChallenge = 7, keMenuSoundType_FEMail = 8,
    keMenuSoundType_IGForward = 9, keMenuSoundType_IGBack = 10, keMenuSoundType_IGLeftRight = 11,
    keMenuSoundType_IGUpDown = 12, keMenuSoundType_IGError = 13, keMenuSoundType_IGOverlayPopup = 14,
    keMenuSoundType_SnowSwoosh = 15, keMenuSoundType_Num = 16
};
enum { kNoMenuSoundID = -1 };

// What a rider picks up (PlayIconSound).
enum eIconType {
    keIcon_SpeedBoost = 0, keIcon_TrickBoost = 1, keIcon_TrickMultiplier = 2, keIcon_Points = 3, keIcon_Mission = 4,
    keIcon_Collectable = 5
};

// The language of the speech, one bit each.
enum eSpeechLanguageBit {
    kSPEECHLANG_English = 1, kSPEECHLANG_French = 2, kSPEECHLANG_German = 4, kSPEECHLANG_Spanish = 8
};

// What plays on the mountain: all songs, requests by the riders, no songs but the mountain's ambience, or the
// player's list.
enum eRadioModeID {
    kRADIOMODE_RADIO = 0, kRADIOMODE_REQUESTLINE = 1, kRADIOMODE_MOUNTAIN = 2, kRADIOMODE_PLAYLIST = 3,
    kRADIOMODE_NUM = 4
};

// A peak, one bit each. StartLocationMusic takes one, or finds it from the location.
enum ePeakBit {
    kPEAKBIT_FromLocation = -1, kPEAKBIT_None = 0, kPEAKBIT_Peak1 = 1, kPEAKBIT_Peak2 = 2, kPEAKBIT_Peak3 = 4
};

enum eMusicRampState { kMUSICRAMP_Idle = 0, kMUSICRAMP_Ramping = 2 };

// What PostMusicRequest asks HandleMusicRequest for (names ours).
enum eMusicRequest {
    kMusicRequest_PeakTheme = 0,
    kMusicRequest_NextSong = 1,
    kMusicRequest_Arrival = 2,          // the music of where the transport goes: a peak's theme, or a song
    kMusicRequest_SongAtState36 = 3,    // the location's music, entered at music state 36
    kMusicRequest_Location = 4          // the location's music in any radio mode
};

// Why the DJ breaks in when the music changes (HandleMusicChangeEvent; names ours).
enum eDJCue {
    kDJCue_PeakIntro = 0, kDJCue_StationAfterSong = 1, kDJCue_Station = 2, kDJCue_NextSong = 3, kDJCue_Song = 4,
    kDJCue_SongQuiet = 5,               // no opening line
    kDJCue_NewPeak = 7
};

// The two music events that are not plain music states (HandleMusicEvent).
enum { kMusicEvent_TransportEnd = 19, kMusicEvent_TransportStart = 20 };

// How two riders stand to each other (GetRiderRelation): 0 and 1 are the aggression interface's states.
enum { kRelation_None = 2 };

// Who speaks a line, besides the riders, who go by their eBECharacters.
enum { kSpeaker_DJ = 10, kSpeaker_PA = 11, kSpeaker_Arcade = 12 };

enum { kNoMusicEventOwner = -1 };

struct cMonitorInstance;

struct cSSXAudio : cController {
    // 0x0000 - 0x5727: cController, that is cCrowdSys (0x0), cMusicSys (0x118) and cSpeechSys (0x5560)
    int mLanguageBigFile;               // 0x5728  the archive of the chosen language's speech, 0 for none
    int mSpeechLanguage;                // 0x572C  the language it is for
    float mFrontEndDJVolume;            // 0x5730  always 1: the DJ in the menus has no control
    int mGruntPatchCycle;               // 0x5734  the next patch of a cycling grunt
    enum { kFrontEndDJVolumeClass = 11 };   // mSpeechVolumeID for the DJ in the menus
    // The control the last line plays at (eVolumeControl, or kFrontEndDJVolumeClass)
    int mSpeechVolumeID;                // 0x5738
    int mUsedBetweenEventsPicks;        // 0x573C  a bit for each line between events that was used

    // What the DJ has still to say (PlayPendingDJLine says one of them; numbers are the lines' in the speech bank).
    int mPendingLine8422;               // 0x5740
    int mPendingPlaceLine;              // 0x5744
    int mPlaceLineRider;                // 0x5748  ... about this rider
    int mPendingBetweenEventsLine;      // 0x574C
    int mPendingBetweenEventsLine2;     // 0x5750  the same line; nothing sets it
    int mPendingBonusBetweenEventsLine; // 0x5754
    int mPendingLocationPartLine;       // 0x5758
    int mPendingLocationPart;           // 0x575C  ... about this part of a location, or -1
    int mPendingOtherLine;              // 0x5760  only cleared
    int unk_5764;                       // 0x5764
    int mPendingChoiceLine;             // 0x5768
    int mPendingPeakLine8378;           // 0x576C
    int mPendingLocationLine;           // 0x5770
    int mSongAnnouncePending;           // 0x5774
    int mSongAnnounceNum;               // 0x5778  ... the song's number in the speech bank
    int mPendingLine8492;               // 0x577C
    int mLine8492Played;                // 0x5780
    int mPendingPeakLine8491;           // 0x5784
    int mRiderRemarkPending;            // 0x5788  a rider's remark on a rival
    int mFirstTimeOnPeak;               // 0x578C
    int mPeakIntroDone;                 // 0x5790  0: the DJ opens with the introduction
    int mChoiceLineFirstTime;           // 0x5794
    int mQueuedBetweenEventsPick;       // 0x5798  the line between events to say next, -1 for any
    int mFirstTimeOnTrack[23];          // 0x579C

    // The last event, for the DJ's comment on it.
    int mEventResultPending;            // 0x57F8
    int mEventFinished;                 // 0x57FC
    int mEventResultPlace;              // 0x5800  ... the place in its last heat, 0 the first, -1 for none
    int mEventResultFrags;              // 0x5804  ... riders knocked down in all heats
    int mEventResultUberTricks;         // 0x5808
    int mLastEventResultLine;           // 0x580C  ... the subject of the last comment, -1 for none
    int mEventResultLocation;           // 0x5810
    int mLastTransportTrack;            // 0x5814  where the last transport left from, kMAX_LOCATIONS for none
    int mScriptedDJLine;                // 0x5818  a script has the DJ
    int mLastUberLevel;                 // 0x581C  the focus rider's uber level a frame ago
    int mUberViewIndex;                 // 0x5820  ... and view
    int mGateDropHeat;                  // 0x5824  the heat the gate dropped for
    int mStopSpeechOnResume;            // 0x5828  the map screen ended the lines that were waiting

    // From here to mPlayIntroMovieWithDJ in On Tour's order.
    int mGruntCycle;                    // 0x582C  the tick of the event's start
    float mWindVolume;                  // 0x5830
    int mWindPlaying;                   // 0x5834
    char mUsedBank[64];                 // 0x5838  the bank loaded in kBANK_Swap
    int mNextUsedBank;                  // 0x5878
    char mSwapBasePath[128];            // 0x587C
    char mAemsSysName[128];             // 0x58FC
    enum { kPlayHistoryNoTimeout = -1 };    // kept until its sound ends
    cCircBuffer mPlayHistory;           // 0x597C  what was said or played lately, 5 words an entry (PlayHistoryAdd)
    int mRailType;                      // 0x598C
    float mLastCarveEdging[10];         // 0x5990  by rider, a frame ago
    float mLastGlide[10];               // 0x59B8  by rider, a frame ago
    int mTurboHandle;                   // 0x59E0
    int mTurboRef;                      // 0x59E4  the riders who boost
    int mNeedLift[6];                   // 0x59E8  by rider: a sound for leaving the ground is due
    tAttachSoundStruct AttachedSounds[30];  // 0x5A00
    tWorldPainterQuery* mpAmbienceQuery[2];  // 0x5FA0  by view
    int mPointsLastValue;               // 0x5FA8
    int mPointsEventHandle;             // 0x5FAC
    int mSFXPaused;                     // 0x5FB0
    int mAudioPaused;                   // 0x5FB4
    int mCharLandHandle;                // 0x5FB8
    int mCharLiftHandle;                // 0x5FBC
    unsigned int mLastPatchRID;         // 0x5FC0  the part of the mountain whose banks are in
    int mPlayingTone;                   // 0x5FC4  the big challenge's tone
    int mToneHandle;                    // 0x5FC8
    int mThunderHandle;                 // 0x5FCC
    int mCurBigChallengeType;           // 0x5FD0
    int mInBigChallenge;                // 0x5FD4
    int mBigChallengeStarting;          // 0x5FD8
    enum { kNoUberSpinHandle = -1 };
    int mUberSpinHandle;                // 0x5FDC
    int mBoostBarPreviousValue[2];      // 0x5FE0  by view
    unsigned short mBoostBarPitchMult[2];  // 0x5FE8
    int mUberSecPreviousValue[2];       // 0x5FEC
    int mAvalancheLoopHandle;           // 0x5FF4
    char unk_5FF8[0x8];                 // 0x5FF8
    t4Vector mAvalancheHitPositions[3];  // 0x6000  the last blocks to land
    int mAvalancheHitHandles[3];        // 0x6030
    int mAvalancheHitIndex;             // 0x603C
    int mAvalancheInstanceCount;        // 0x6040
    char unk_6044[0xC];                 // 0x6044
    tAvalanchePositionalData mAvalancheData;  // 0x6050
    int mpAvalancheRiderIndex;          // 0x6070
    float mCurTrickPower[2];            // 0x6074  by view, 0 to 1
    int mLastTime;                      // 0x607C
    float mLastWipeoutRecoverPercent[2];  // 0x6080  by view
    int mPausedSFXForMapScreen;         // 0x6088
    eRadioModeID mRadioModeID;          // 0x608C
    eRadioModeID mFrontEndRadioModeID;  // 0x6090  ... when the menus started
    char unk_6094[0x4];                 // 0x6094
    tSongMask mRadioPlayList;           // 0x6098  a bit for each song of the player's own list
    float mOverlayLevel;                // 0x60A0  the volume of the loops over a song
    char mPlayListName[20][20];         // 0x60A4  data/config's playlists, for the debug menu
    int mNumPlayLists;                  // 0x6234
    int mPlayListIndex;                 // 0x6238
    int mRiderMusicEvent;               // 0x623C  the song's part for what the rider does
    int mNextRiderMusicEvent;           // 0x6240  ... and the one to follow
    float mJumpAirTime;                 // 0x6244  the jump the music is turned down for:
    float mJumpMaxAirTime;              // 0x6248
    float mJumpVolumeAirTime;           // 0x624C
    int mJumpCountdown;                 // 0x6250
    int mInTransport;                   // 0x6254
    int mBonusLineQueued;               // 0x6258
    tWorldPainterQuery* mpMusicTriggerQuery[2];  // 0x625C  by view
    int mLastMusicTriggerType;          // 0x6264  the painted trigger the rider is in, -1 for none
    int mLastMusicTriggerValue;         // 0x6268
    int unk_626C;                       // 0x626C
    int mMusicTriggerReady;             // 0x6270
    int mMusicRequestPending;           // 0x6274
    int mMusicRequest;                  // 0x6278  an eMusicRequest
    int mRaceMusicOn;                   // 0x627C
    int mPathfinderCanChangeVolume;     // 0x6280
    int mTransportTrack;                // 0x6284  where the transport goes, kMAX_LOCATIONS for none
    int mMusicRampState;                // 0x6288  an eMusicRampState
    int mMusicRampCounter;              // 0x628C  frames into the ramp
    int mFrontEndMusicMode;             // 0x6290  the menu's music, 10 for none
    int mReplayMusicStarted;            // 0x6294  the replay started its song
    int mReplaySongPlaying;             // 0x6298  ... or kept the race's
    int mLastMusicState;                // 0x629C
    int mMusicEventOwner;               // 0x62A0  the rider mRiderMusicEvent is for
    int mLastPlaylistSong;              // 0x62A4
    int mLoadingLoopHandle;             // 0x62A8
    int mSavedSongNum;                  // 0x62AC  the song before the podium's
    int mAudioMode;                     // 0x62B0  an eSOUNDDEF_MODE
    int mArcadeSFX;                     // 0x62B4
    int mDJSpeech;                      // 0x62B8

    // The volume controls, by eVolumeControl: each control's volume times its duck level and its mix level.
    tSoundVolume mSoundVolume[11];      // 0x62BC
    float mCharacterVolume[10];         // 0x636C  each character's voice, of keVolumeControl_Character's
    float mDuckLevel[11];               // 0x6394
    int mDucking;                       // 0x63C0  a fade to mDuckFinalValue is on
    unsigned int mCurDuck;              // 0x63C4  ... of these controls (eDuckControls)
    float mDuckStep;                    // 0x63C8
    float mDuckFinalValue;              // 0x63CC
    float mDuckCurValue;                // 0x63D0
    int mDuckStream;                    // 0x63D4  the stream the others are turned down for, or kNoDuckStream
    float mDuckScale;                   // 0x63D8
    int mStreamIsDucked;                // 0x63DC
    int mDuckedStreamHasStarted;        // 0x63E0
    float mMixLevel[11];                // 0x63E4
    int mMixing;                        // 0x6410  a fade to mMixFinalValue is on
    float mMixStep[11];                 // 0x6414
    float mMixFinalValue[11];           // 0x6440
    int mLastMix;                       // 0x646C
    int mPreset;                        // 0x6470  an eSoundPreset
    int mAudioUpdateState;              // 0x6474  an eUpdateState
    int mNumAudioMixes;                 // 0x6478
    tAudioMix mAudioMixes[25];          // 0x647C

    // The loudness that came with a stream, to turn the music down by.
    int mRMSFrameTick;                  // 0x6864
    char mRMSData[1000];                // 0x6868
    int mRMSSize;                       // 0x6C50
    int mRMSDataFrameRate;              // 0x6C54
    int mValidRMSData;                  // 0x6C58  0 always: nothing fills the data in retail
    float mLastRMSDuckLevel;            // 0x6C5C
    int mRMSStepFrame;                  // 0x6C60
    float mRMSStepValue;                // 0x6C64
    float mRMSCurValue;                 // 0x6C68
    float mRMSFinalValue;               // 0x6C6C
    int mTrackBankLoaded[2];            // 0x6C70  kBANK_Track0 and kBANK_Track1
    int mTrackBankLoadedSection[2];     // 0x6C78  ... the track they are of
    tWorldPainterQuery* mpMixQuery[2];  // 0x6C80  by view
    int mPlayIntroMovieWithDJ;          // 0x6C88
    char unk_6C8C[0x4];                 // 0x6C8C
    // 0x6C90: the shared bases, cSoundSys, cBankManager (0x6C98) and cStreamSys (0x7768)

    // The retail label on the PS2 build only (a class with virtual bases: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cSSXAudio(int maxBanks, int maxStreams, int audioMode) __asm__("cSSXAudio_cSSXAudio");
#else
    cSSXAudio(int maxBanks, int maxStreams, int audioMode);
#endif /* RETAIL_VTABLES */
    ~cSSXAudio();    // overrides the virtual-base dtors (cSSXAudio_cSoundSys_vtbl, cSSXAudio_cBankManager_vtbl slot 1)

    // Methods bound to their retail symbols by asm labels.
    void SetRailSurface(int railType) __asm__("cSSXAudio_SetRailSurface");
    int GetSFXPaused() __asm__("cSSXAudio_GetSFXPaused");
    int GetRadioModeID() __asm__("cSSXAudio_GetRadioModeID");
    tSongMaskS GetRadioPlayList() __asm__("cSSXAudio_GetRadioPlayList");
    int GetNumPlayLists() __asm__("cSSXAudio_GetNumPlayLists");
    char* GetPlayListName(int i) __asm__("cSSXAudio_GetPlayListName");
    int GetPlayListIndex() __asm__("cSSXAudio_GetPlayListIndex");
    int GetMode() __asm__("cSSXAudio_GetMode");
    int GetArcadeSFX() __asm__("cSSXAudio_GetArcadeSFX");
    int GetPreset() __asm__("cSSXAudio_GetPreset");
    int GetAudioUpdateState() __asm__("cSSXAudio_GetAudioUpdateState");
    int GetGruntVol(cRider* src) __asm__("cSSXAudio_GetGruntVol");
    int SFX_Play2D(int bank, int patch) __asm__("cSSXAudio_SFX_Play2D");
    void SetCurTrickPower(cRider* rider, float value) __asm__("cSSXAudio_SetCurTrickPower");
    void BeginWind() __asm__("cSSXAudio_BeginWind");
    void EndWind() __asm__("cSSXAudio_EndWind");
    void HandleWind(cBankMonitorInstance* Inst, float Time) __asm__("cSSXAudio_HandleWind");
    void PlayThunder(float delay) __asm__("cSSXAudio_PlayThunder");
    int GetBoardBank(int surfaceType) __asm__("cSSXAudio_GetBoardBank");
    void BeginAllRiderSound() __asm__("cSSXAudio_BeginAllRiderSound");
    void BeginRiderSound(cRider* rider) __asm__("cSSXAudio_BeginRiderSound");
    void StopRiderSound(cRider* Rider) __asm__("cSSXAudio_StopRiderSound");
    void StopAllRiderSounds() __asm__("cSSXAudio_StopAllRiderSounds");
    // Bank monitor callbacks (tSndCallback).
    void HandleChatter(cBankMonitorInstance* Inst, float Time) __asm__("cSSXAudio_HandleChatter");
    void HandleGlide(cBankMonitorInstance* Inst, float Time) __asm__("cSSXAudio_HandleGlide");
    void HandleAIGlide(cBankMonitorInstance* Inst, float Time) __asm__("cSSXAudio_HandleAIGlide");
    void HandleCarve(cBankMonitorInstance* Inst, float Time) __asm__("cSSXAudio_HandleCarve");
    void ChatterProgram(cRider* vrider, int& out1, int& out2) __asm__("cSSXAudio_ChatterProgram");
    void GlideProgram(int id, cRider* rider, int& out, int& size) __asm__("cSSXAudio_GlideProgram");
    void AIGlideProgram(int id, cRider* rider, int& out, int& size) __asm__("cSSXAudio_AIGlideProgram");
    void CarveProgram(int id, cRider* rider, int& out, int& size) __asm__("cSSXAudio_CarveProgram");
    int GetSurfaceProgramType(int kind, cRider* rider) __asm__("cSSXAudio_GetSurfaceProgramType");
    int Surface(cRider* rider) __asm__("cSSXAudio_Surface");
    void HardCarveProgram(cRider* rider, int& volume, int& pitch) __asm__("cSSXAudio_HardCarveProgram");
    void SoftCarveProgram(cRider* rider, int& volume, int& pitch) __asm__("cSSXAudio_SoftCarveProgram");
    void RailCarveProgram(cRider* rider, int& volume, int& pitch) __asm__("cSSXAudio_RailCarveProgram");
    void Lift(cRider* rider) __asm__("cSSXAudio_Lift");
    void LiftWithAirTime(cRider* rider) __asm__("cSSXAudio_LiftWithAirTime");
    void UpdateLift() __asm__("cSSXAudio_UpdateLift");
    int GetNeedLift(int i) __asm__("cSSXAudio_GetNeedLift");
    void SetNeedLift(int i, bool needLift) __asm__("cSSXAudio_SetNeedLift");
    void ResetLift() __asm__("cSSXAudio_ResetLift");
    void Land(cRider* rider, float powerupGained) __asm__("cSSXAudio_Land");
    int PlayPauseSound() __asm__("cSSXAudio_PlayPauseSound");
    void MenuSound(eMenuSoundType cue) __asm__("cSSXAudio_MenuSound");
    bool PlayHistoryExists(int Ptr, int Hull) __asm__("cSSXAudio_PlayHistoryExists");
    void PlayHistoryUpdate() __asm__("cSSXAudio_PlayHistoryUpdate");
    void PlayHistoryAdd(int Ptr, int Handle, int Time, int Looping, int Hull) __asm__("cSSXAudio_PlayHistoryAdd");
    void PlayHistoryUpdateTime(int SearchPtr, int NewTime, int SearchHull) __asm__("cSSXAudio_PlayHistoryUpdateTime");
    void PlayHistoryTimeout(int SearchPtr) __asm__("cSSXAudio_PlayHistoryTimeout");
    void CollisionSound(cRider* rider, tInstanceRecord* evt, int idx) __asm__("cSSXAudio_CollisionSound");
    void Wipeout(cRider* rider, float intensity) __asm__("cSSXAudio_Wipeout");
    void WipeoutHit(cRider* obj) __asm__("cSSXAudio_WipeoutHit");
    void WipeoutSlideStart(cWipeoutControl* wipeoutControl) __asm__("cSSXAudio_WipeoutSlideStart");
    void HandleWipeoutSlide(cBankMonitorInstance* Inst, float Time) __asm__("cSSXAudio_HandleWipeoutSlide");
    void WipeoutSlideEnd(cRider* obj) __asm__("cSSXAudio_WipeoutSlideEnd");
    void WipeoutTumbleStart(cWipeoutControl* wipeoutControl) __asm__("cSSXAudio_WipeoutTumbleStart");
    void HandleWipeoutTumble(cBankMonitorInstance* Inst, float Time) __asm__("cSSXAudio_HandleWipeoutTumble");
    void WipeoutTumbleEnd(cRider* obj) __asm__("cSSXAudio_WipeoutTumbleEnd");
    void WorldSound(tInstanceRecord* evt, int n) __asm__("cSSXAudio_WorldSound");
    void AttachSound(tInstanceRecord* obj, int type, int id) __asm__("cSSXAudio_AttachSound");
    void DetachSound(tInstanceRecord* inst, int patch) __asm__("cSSXAudio_DetachSound");
    void InitAttachedSounds() __asm__("cSSXAudio_InitAttachedSounds");
    void UpdateAttachedSounds() __asm__("cSSXAudio_UpdateAttachedSounds");
    void ResetAttachedSounds() __asm__("cSSXAudio_ResetAttachedSounds");
    void Punch(cRider* obj, cRider* obj2) __asm__("cSSXAudio_Punch");
    void WallCollision(cRider* obj) __asm__("cSSXAudio_WallCollision");
    void KnockdownSFX(cRider* obj) __asm__("cSSXAudio_KnockdownSFX");
    void TurboOn(cRider* obj, bool flag) __asm__("cSSXAudio_TurboOn");
    void TurboDeny(cRider* obj) __asm__("cSSXAudio_TurboDeny");
    int TurboUseCheck(cMonitorInstance* Inst) __asm__("cSSXAudio_TurboUseCheck");
    void MaxPowerEvent(cRider* obj) __asm__("cSSXAudio_MaxPowerEvent");
    void LoseMaxPowerEvent(cRider* obj) __asm__("cSSXAudio_LoseMaxPowerEvent");
    void UberRailDeny(cRider* obj) __asm__("cSSXAudio_UberRailDeny");
    void ChangePosition(cRider* obj, cRider* pPrevPosRider, cRider* pNextPosRider, int lim, int n)
        __asm__("cSSXAudio_ChangePosition");
    void PlayerResetEvent(cRider* obj) __asm__("cSSXAudio_PlayerResetEvent");
    void Tweak(cRider* obj) __asm__("cSSXAudio_Tweak");
    void PointsEvent(cRider* obj, int n) __asm__("cSSXAudio_PointsEvent");
    void BoostBar(cRider* obj) __asm__("cSSXAudio_BoostBar");
    void UpdateBoostBar() __asm__("cSSXAudio_UpdateBoostBar");
    void StartUberSpin(cRider* obj) __asm__("cSSXAudio_StartUberSpin");
    void EndUberSpin(cRider* obj) __asm__("cSSXAudio_EndUberSpin");
    void LandedUberTrick(cRider* obj, int iNum, int iPrevious) __asm__("cSSXAudio_LandedUberTrick");
    void UpdateLandedUber() __asm__("cSSXAudio_UpdateLandedUber");
    void LandedMonsterCombo(cRider* obj) __asm__("cSSXAudio_LandedMonsterCombo");
    void BindingsOn(cRider* obj) __asm__("cSSXAudio_BindingsOn");
    void BindingsOff(cRider* obj) __asm__("cSSXAudio_BindingsOff");
    void UndoBindings(cRider* obj) __asm__("cSSXAudio_UndoBindings");
    void CountdownBeep(int mode) __asm__("cSSXAudio_CountdownBeep");
    void CountdownGateDrop() __asm__("cSSXAudio_CountdownGateDrop");
    void UpdateTimedEvent() __asm__("cSSXAudio_UpdateTimedEvent");
    void PauseSFX() __asm__("cSSXAudio_PauseSFX");
    void ResumeSFX() __asm__("cSSXAudio_ResumeSFX");
    void PlayIconSound(eIconType kind, cRider* obj, float x) __asm__("cSSXAudio_PlayIconSound");
    void UpdateTrackBanks() __asm__("cSSXAudio_UpdateTrackBanks");
    void StartTone() __asm__("cSSXAudio_StartTone");
    void UpdateTone() __asm__("cSSXAudio_UpdateTone");
    void StopTone(float FadeTime) __asm__("cSSXAudio_StopTone");
    void SetBigChallengeStarting() __asm__("cSSXAudio_SetBigChallengeStarting__FPv");
    void BigChallengeBegin(unsigned int mission) __asm__("cSSXAudio_BigChallengeBegin");
    void BigChallengeComplete() __asm__("cSSXAudio_BigChallengeComplete");
    void BigChallengeFailed(bool keep) __asm__("cSSXAudio_BigChallengeFailed");
    void HandPlantSound(cRider* obj) __asm__("cSSXAudio_HandPlantSound");
    void Avalanche(bool on) __asm__("cSSXAudio_Avalanche");
    int GetAvalancheVolume(tAvalanchePositionalData* snd_) __asm__("cSSXAudio_GetAvalancheVolume");
    void HandleAvalanche(cBankMonitorInstance* Inst, float Time) __asm__("cSSXAudio_HandleAvalanche");
    void ResetWipeoutRecoverHit(cRider* rider) __asm__("cSSXAudio_ResetWipeoutRecoverHit");
    void PlayWipeoutRecoverHit(cRider* obj, float x) __asm__("cSSXAudio_PlayWipeoutRecoverHit");
    void PlayWipeoutRecoverFull(cRider* obj) __asm__("cSSXAudio_PlayWipeoutRecoverFull");
    int GetSpeechVolumeIdentifier(int instanceIndex, char* name) __asm__("cSSXAudio_GetSpeechVolumeIdentifier");
    float* UpdateSpeechVolume(int instanceIndex, int type, int charIndex) __asm__("cSSXAudio_UpdateSpeechVolume");
    void PlayGrunt(cRider* vrider, eCharGruntLength length, bool allowAI) __asm__("cSSXAudio_PlayGrunt");
    int SetMode(int value) __asm__("cSSXAudio_SetMode");
    int PlayPositional(int streamIndex, const char* fileName, int fileOffset, const t4Vector* position,
                       int holdTime, int userInfo, float radius, int isHuman, int viewport)
        __asm__("cSSXAudio_PlayPositional");
    float Calc3DPos(cBankMonitorInstance* source, SNDPLAYOPTS* outAngles) __asm__("cSSXAudio_Calc3DPos");
    void SetAudioUpdateState(eUpdateState State) __asm__("cSSXAudio_SetAudioUpdateState");
    cRider* GetFocusRider(int which) __asm__("cSSXAudio_GetFocusRider");
    void BANKMONITOR_DestroyAll() __asm__("cSSXAudio_BANKMONITOR_DestroyAll");
    void FrontEndLoad() __asm__("cSSXAudio_FrontEndLoad");
    void FrontEndFadeSong() __asm__("cSSXAudio_FrontEndFadeSong");
    void FrontEndPurge() __asm__("cSSXAudio_FrontEndPurge");
    void InGameLoad() __asm__("cSSXAudio_InGameLoad");
    void InGameInit() __asm__("cSSXAudio_InGameInit");
    void InGameDeInit() __asm__("cSSXAudio_InGameDeInit");
    void InGamePurge() __asm__("cSSXAudio_InGamePurge");
    void AttachAudioBank(unsigned int resourceID, char* data) __asm__("cSSXAudio_AttachAudioBank");
    void UnAttachAudioBank(unsigned int resourceID) __asm__("cSSXAudio_UnAttachAudioBank");
    void StartEvent() __asm__("cSSXAudio_StartEvent");
    void OnFinishEvent(cRider* rider) __asm__("cSSXAudio_OnFinishEvent");
    void RestartEvent() __asm__("cSSXAudio_RestartEvent");
    void PartialRestart() __asm__("cSSXAudio_PartialRestart");
    void ResetAudioVariables() __asm__("cSSXAudio_ResetAudioVariables");
    void StartEventWithNoStartGate() __asm__("cSSXAudio_StartEventWithNoStartGate");
    void SetSFXVolume(int setting) __asm__("cSSXAudio_SetSFXVolume");
    void SetDJSpeech(int on) __asm__("cSSXAudio_SetDJSpeech");
    void SetArcadeSFX(int on) __asm__("cSSXAudio_SetArcadeSFX");
    int GetSFXVolume() __asm__("cSSXAudio_GetSFXVolume");
    void SetCurrVolume(int ch, float volume) __asm__("cSSXAudio_SetCurrVolume");
    float GetCurrSetVolume(eVolumeControl volumeIndex) __asm__("cSSXAudio_GetCurrSetVolume");
    float GetCurrAppliedVolume(int volumeIndex, int charIndex) __asm__("cSSXAudio_GetCurrAppliedVolume");
    float* GetCurrAppliedVolumePtr(int volumeIndex, int charIndex) __asm__("cSSXAudio_GetCurrAppliedVolumePtr");
    float* GetCurrSetVolumePtr(int idx) __asm__("cSSXAudio_GetCurrSetVolumePtr");
    void IncCurrVolume(int idx) __asm__("cSSXAudio_IncCurrVolume");
    void DecCurrVolume(int idx) __asm__("cSSXAudio_DecCurrVolume");
    void DuckVolume(unsigned int mask, float finalLevel, float time) __asm__("cSSXAudio_DuckVolume");
    void UpdateDuck() __asm__("cSSXAudio_UpdateDuck");
    void DuckToStream(int duckStream, float fadeTime, float duckLevel) __asm__("cSSXAudio_DuckToStream");
    void LoadMixes() __asm__("cSSXAudio_LoadMixes");
    float MixIntToFloat(int i, int pct) __asm__("cSSXAudio_MixIntToFloat");
    void MixVolume(int id) __asm__("cSSXAudio_MixVolume");
    void ChangeMixFinalAndStepValues(int i, float target, float time, bool smooth)
        __asm__("cSSXAudio_ChangeMixFinalAndStepValues");
    void UpdateMix() __asm__("cSSXAudio_UpdateMix");
    int GetClosestCamera(const t4Vector* pos) __asm__("cSSXAudio_GetClosestCamera");
    int GetClosestCamera(cRider* rider) __asm__("cSSXAudio_GetClosestCamera1");
    int GetClosestCamera1(cRider* rider) __asm__("cSSXAudio_GetClosestCamera1");    // the old name, for ai/rider.cpp
    int GetNumViews() __asm__("cSSXAudio_GetNumViews");
    bool ReplayMode() __asm__("cSSXAudio_ReplayMode");
    int CameraInRange(const t4Vector& pos, float radius) __asm__("cSSXAudio_CameraInRange");
    bool InCameraView(const t4Vector& pos, float radius) __asm__("cSSXAudio_InCameraView");
    void InitSoundLevels(eGameAudioStates mode) __asm__("cSSXAudio_InitSoundLevels");
    void SetPreset(int mode) __asm__("cSSXAudio_SetPreset");
    void PrevPreset() __asm__("cSSXAudio_PrevPreset");
    void NextPreset() __asm__("cSSXAudio_NextPreset");
    void DelayMonitorTriggers() __asm__("cSSXAudio_DelayMonitorTriggers");
    int HandleDelayMonitorTriggers(cMonitorInstance* Inst) __asm__("cSSXAudio_HandleDelayMonitorTriggers");
    void ApplyRMSData() __asm__("cSSXAudio_ApplyRMSData");
    void DuckByRMS(float duckLevel) __asm__("cSSXAudio_DuckByRMS");
    void CancelRMSData() __asm__("cSSXAudio_CancelRMSData");
    void UpdateAudioWorldPainter(cRider* rider) __asm__("cSSXAudio_UpdateAudioWorldPainter");
    bool NeedWPAmbience() __asm__("cSSXAudio_NeedWPAmbience");
    void ReactToWPAmbienceEvent(cRider* rider, const tWPInGameData* obj) __asm__("cSSXAudio_ReactToWPAmbienceEvent");
    void PlayAniTag(cRider* rider, int type) __asm__("cSSXAudio_PlayAniTag");
    void PauseAudio() __asm__("cSSXAudio_PauseAudio");
    void ResumeAudio() __asm__("cSSXAudio_ResumeAudio");
    int GetCharacterLevel(cRider* src) __asm__("cSSXAudio_GetCharacterLevel");
    void ReactToWPMixEvent(cRider* rider, tWPInGameData* obj) __asm__("cSSXAudio_ReactToWPMixEvent");
    int BEAudioModeToAudioMode(unsigned char beMode) __asm__("cSSXAudio_BEAudioModeToAudioMode");
    int AudioModeToBEAudioMode(int audioMode) __asm__("cSSXAudio_AudioModeToBEAudioMode");
    int GetCurrentSoundMode() __asm__("cSSXAudio_GetCurrentSoundMode__FPv");
    int PlayIntroMovieWithDJ() __asm__("cSSXAudio_PlayIntroMovieWithDJ__FPv");
    int SwapBankStart(char* name, int& bank) __asm__("func_0029B818");
    void RestartMusicRamp(cRider* rider) __asm__("func_0028F108");
    void SwapBankStopped() __asm__("cSSXAudio_SwapBankStopped__FPv");
    void CountdownStart() __asm__("cSSXAudio_CountdownStart__FPv");
    void AvalancheGroundHit() __asm__("cSSXAudio_AvalancheGroundHit__FPv");
    const t4Vector& GetCameraPos(int view) __asm__("cSSXAudio_GetCameraPos__FPvi");
    void HandleStreamChunk(void* msg) __asm__("cSSXAudio_HandleStreamChunk__FPv");
    void RiderCreated(cRider* rider) __asm__("cSSXAudio_RiderCreated__FPv");
    void RiderDeleted(cRider* rider) __asm__("cSSXAudio_RiderDeleted__FPv");
    void BeginChatter(cRider* obj) __asm__("cSSXAudio_BeginChatter");
    void BeginGlide(cRider* obj, int n) __asm__("cSSXAudio_BeginGlide");
    void BeginCarve(cRider* obj, int n) __asm__("cSSXAudio_BeginCarve");
    void HardGlideProgram(cRider* rider, int& volume, int& pitch) __asm__("cSSXAudio_HardGlideProgram");
    void SoftGlideProgram(cRider* rider, int& volume, int& pitch) __asm__("cSSXAudio_SoftGlideProgram");
    void RailGlideProgram(cRider* rider, int& volume, int& pitch) __asm__("cSSXAudio_RailGlideProgram");
    void AIHardGlideProgram(cRider* rider, int& volume, int& pitch) __asm__("cSSXAudio_AIHardGlideProgram");
    void AISoftGlideProgram(cRider* rider, int& volume, int& pitch) __asm__("cSSXAudio_AISoftGlideProgram");
    void AIRailGlideProgram(cRider* rider, int& volume, int& pitch) __asm__("cSSXAudio_AIRailGlideProgram");
    void RiderCollision(cRider* rider, cRider* opponent) __asm__("cSSXAudio_RiderCollision");
    void TurboOff(cRider* obj) __asm__("cSSXAudio_TurboOff");
    void Update(float dt, bool bUnused) __asm__("cSSXAudio_Update");
    float Volume2Float(int n) __asm__("cSSXAudio_Volume2Float");
    void resetPeakIntro() __asm__("cSSXAudio_resetPeakIntro");
    int isFirstTimeOnPeak() __asm__("cSSXAudio_isFirstTimeOnPeak");
    int isPeakIntroDone() __asm__("cSSXAudio_isPeakIntroDone");
    int getPathfinderCanChangeVolume() __asm__("cSSXAudio_getPathfinderCanChangeVolume");
    int GetDJSpeech() __asm__("cSSXAudio_GetDJSpeech");
    void SetRadioMode(int state) __asm__("cSSXAudio_SetRadioMode");
    void SetRadioPlayList(tSongMaskS key) __asm__("cSSXAudio_SetRadioPlayList");
    void SetJumpCountdown(int val) __asm__("cSSXAudio_SetJumpCountdown__FPvi");
    void UpdateAirTimeVolume() __asm__("cSSXAudio_UpdateAirTimeVolume");
    void PlayPkTransSong() __asm__("cSSXAudio_PlayPkTransSong");
    void PlayCharTune() __asm__("cSSXAudio_PlayCharTune");
    void StartLocationMusic(int startEvent, int skipPeakTheme, int type, int requestLine)
        __asm__("cSSXAudio_StartLocationMusic");
    void PickRandomSong() __asm__("cSSXAudio_PickRandomSong");
    void RefreshPeakAmbience(int id) __asm__("cSSXAudio_RefreshPeakAmbience");
    void StartRiderMusicEvent(int id, cRider* obj) __asm__("cSSXAudio_StartRiderMusicEvent");
    void EndRiderMusicEvent(int id, cRider* obj) __asm__("cSSXAudio_EndRiderMusicEvent");
    int ReleaseRiderMusicEvent(cRider* obj) __asm__("cSSXAudio_ReleaseRiderMusicEvent");
    void func_0028D988(cRider* rider, tWPInGameData* trigger) __asm__("func_0028D988");
    int GetRiderMusicEvent() __asm__("cSSXAudio_GetRiderMusicEvent__FPv");
    int GetSongCategory() __asm__("cSSXAudio_GetSongCategory");
    bool IsMusicRadioMode() __asm__("cSSXAudio_IsMusicRadioMode");
    bool SetLastMusicState(int newValue) __asm__("cSSXAudio_SetLastMusicState");
    void ResetLastMusicState() __asm__("cSSXAudio_ResetLastMusicState__FPv");
    int SwitchToNextSong(int quiet) __asm__("cSSXAudio_SwitchToNextSong");
    bool RetrySwitchToNextSong() __asm__("cSSXAudio_RetrySwitchToNextSong");
    bool PostMusicRequest(cMonitorInstance* event) __asm__("cSSXAudio_PostMusicRequest");
    void HandleMusicRequest() __asm__("cSSXAudio_HandleMusicRequest");
    int SetMusicStateCallback(cMonitorInstance* ev) __asm__("cSSXAudio_SetMusicStateCallback");
    int HandleMusicChangeEvent(cMonitorInstance* ev) __asm__("cSSXAudio_HandleMusicChangeEvent");
    void EndTransportMusic() __asm__("cSSXAudio_EndTransportMusic");
    void HandleMusicEvent(int id, int transportCall) __asm__("cSSXAudio_HandleMusicEvent");
    void RestartLocationMusic() __asm__("cSSXAudio_RestartLocationMusic");
    void UpdateMusicRamp() __asm__("cSSXAudio_UpdateMusicRamp");
    void SetFrontEndMusicMode(int mode) __asm__("cSSXAudio_SetFrontEndMusicMode");
    void BeginReplayMusic() __asm__("cSSXAudio_BeginReplayMusic");
    void EndReplayMusic() __asm__("cSSXAudio_EndReplayMusic");
    void SendMusicEvent(int code) __asm__("cSSXAudio_SendMusicEvent");
    int SetMusicState(int code) __asm__("cSSXAudio_SetMusicState");
    void PlaySong(const char* songName, int bankIndex, float* volumeControl, int syncLoad)
        __asm__("cSSXAudio_PlaySong");
    void StopRadioSong() __asm__("cSSXAudio_StopRadioSong");
    void SetTransportTrack(eBELocationID id) __asm__("cSSXAudio_SetTransportTrack");
    void EnterMapScreen() __asm__("cSSXAudio_EnterMapScreen");
    void LeaveMapScreen(int restartMusic) __asm__("cSSXAudio_LeaveMapScreen");
    void LoadLoadingScreenBank() __asm__("cSSXAudio_LoadLoadingScreenBank");
    void UnloadLoadingScreenBank() __asm__("cSSXAudio_UnloadLoadingScreenBank");
    void StartLoadingLoop() __asm__("cSSXAudio_StartLoadingLoop");
    void StopLoadingLoop(float fadeTime) __asm__("cSSXAudio_StopLoadingLoop");
    void RestartMusicAfterMap() __asm__("cSSXAudio_RestartMusicAfterMap");
    void StopSong() __asm__("cSSXAudio_StopSong__FPv");
    void PlayCharSelSong() __asm__("cSSXAudio_PlayCharSelSong");
    int GetTrickPowerLevel(int which, int* pitchScale, int* volumeScale) __asm__("cSSXAudio_GetTrickPowerLevel");
    void StopRiderLoops() __asm__("cSSXAudio_StopRiderLoops");
    void OpenSpeechLanguage(int restart) __asm__("cSSXAudio_OpenSpeechLanguage");
    int GetLastSpeechVolumeID(int instanceIndex) __asm__("cSSXAudio_GetLastSpeechVolumeID");
    bool IsCharacterSpeechOn() __asm__("cSSXAudio_IsCharacterSpeechOn");
    bool IsDJSpeechOn() __asm__("cSSXAudio_IsDJSpeechOn");
    bool IsPASpeechOn() __asm__("cSSXAudio_IsPASpeechOn");
    bool IsArcadeSpeechOn() __asm__("cSSXAudio_IsArcadeSpeechOn");
    int GetSpeechLanguage() __asm__("cSSXAudio_GetSpeechLanguage");
    static int GetCharacterSpeechBit(unsigned int idx, int flag) __asm__("cSSXAudio_GetCharacterSpeechBit");
    static int GetRiderSpeechBit(cRider* rider) __asm__("cSSXAudio_GetRiderSpeechBit");
    int GetGruntCharacter(cRider* obj) __asm__("cSSXAudio_GetGruntCharacter");
    void LoadGruntBanks(int) __asm__("cSSXAudio_LoadGruntBanks");
    void UnloadGruntBanks() __asm__("cSSXAudio_UnloadGruntBanks");
    int GetGruntBank(cRider* obj) __asm__("cSSXAudio_GetGruntBank");
    void SpeakBigAir(cRider* rider) __asm__("cSSXAudio_SpeakBigAir");
    void SpeakCheer(cRider* rider, int alt) __asm__("cSSXAudio_SpeakCheer");
    void SpeakWipeout(cRider* rider) __asm__("cSSXAudio_SpeakWipeout");
    void SpeakOvertake(cRider* passer, cRider* passed) __asm__("cSSXAudio_SpeakOvertake");
    void SpeakRiderHit(cRider* attacker, cRider* victim, int isBump, int isHardHit) __asm__("cSSXAudio_SpeakRiderHit");
    void SpeakBump(cRider* rider, int play) __asm__("cSSXAudio_SpeakBump");
    bool StopCharacterSpeech(int id) __asm__("cSSXAudio_StopCharacterSpeech");
    bool IsCharacterSpeaking(int id) __asm__("cSSXAudio_IsCharacterSpeaking");
    void SpeakScriptEventType0(cRider* rider, cRider* subject) __asm__("cSSXAudio_SpeakScriptEventType0");
    void SpeakScriptEventType1(cRider* rider, cRider* subject) __asm__("cSSXAudio_SpeakScriptEventType1");
    int SpeakPlaceCallback(cMonitorInstance* obj) __asm__("cSSXAudio_SpeakPlaceCallback");
    void SpeakPlace(cRider* rider) __asm__("cSSXAudio_SpeakPlace");
    void SpeakOffBalance(cRider* rider) __asm__("cSSXAudio_SpeakOffBalance");
    void SpeakCharacterSelect(int identity) __asm__("cSSXAudio_SpeakCharacterSelect");
    void SpeakCustomize(int identity) __asm__("cSSXAudio_SpeakCustomize");
    int GetRiderRelation(cRider* firstRider, cRider* secondRider) __asm__("cSSXAudio_GetRiderRelation");
    bool PlayScriptSpeechEvent(int ev) __asm__("cSSXAudio_PlayScriptSpeechEvent");
    bool HandleRiderSpeechMessage(int msg, cRider* rider) __asm__("cSSXAudio_HandleRiderSpeechMessage");
    bool HandleSubjectSpeechEvent(int type, cRider* rider, cRider* subject)
        __asm__("cSSXAudio_HandleSubjectSpeechEvent");
    int GetLocationSpeechBit(int location, int subLocation) __asm__("cSSXAudio_GetLocationSpeechBit");
    int GetRiderSubjectBit(cRider* rider) __asm__("cSSXAudio_GetRiderSubjectBit");
    int GetSubjectCharacterBit(unsigned int idx, int flag) __asm__("cSSXAudio_GetSubjectCharacterBit");
    int GetLocationPeakBit(unsigned int x) __asm__("cSSXAudio_GetLocationPeakBit");
    int GetRiderPlaceBit(cRider* obj) __asm__("cSSXAudio_GetRiderPlaceBit");
    int GetRiderCharacterGroup(cRider* rider) __asm__("cSSXAudio_GetRiderCharacterGroup");
    void SpeakDJLine8392() __asm__("cSSXAudio_SpeakDJLine8392");
    void SpeakDJLine8393() __asm__("cSSXAudio_SpeakDJLine8393");
    void SpeakDJLine8394() __asm__("cSSXAudio_SpeakDJLine8394");
    void SpeakDJLine8423() __asm__("cSSXAudio_SpeakDJLine8423");
    void SpeakDJLine8424() __asm__("cSSXAudio_SpeakDJLine8424");
    void SpeakDJLine8425(int mode) __asm__("cSSXAudio_SpeakDJLine8425");
    void SpeakDJLocation(int location) __asm__("cSSXAudio_SpeakDJLocation");
    void SpeakDJCurrentLocation(int subLocation) __asm__("cSSXAudio_SpeakDJCurrentLocation");
    void SpeakDJLine8378() __asm__("cSSXAudio_SpeakDJLine8378");
    void SpeakDJChoiceLine(int firstChoice, int secondChoice) __asm__("cSSXAudio_SpeakDJChoiceLine");
    void SpeakDJLine8422() __asm__("cSSXAudio_SpeakDJLine8422");
    void SpeakDJSongAnnouncement(int n) __asm__("cSSXAudio_SpeakDJSongAnnouncement");
    void SpeakDJWinner() __asm__("cSSXAudio_SpeakDJWinner");
    void SpeakDJRival() __asm__("cSSXAudio_SpeakDJRival");
    void SpeakDJLine8491() __asm__("cSSXAudio_SpeakDJLine8491");
    void SpeakDJLine8492() __asm__("cSSXAudio_SpeakDJLine8492");
    void SpeakDJLine8493() __asm__("cSSXAudio_SpeakDJLine8493");
    void SpeakDJFragsResult(int location) __asm__("cSSXAudio_SpeakDJFragsResult");
    void SpeakDJUberTricksResult(int location) __asm__("cSSXAudio_SpeakDJUberTricksResult");
    void SpeakDJBetweenEvents(int bonus) __asm__("cSSXAudio_SpeakDJBetweenEvents");
    void StartDJIntro() __asm__("cSSXAudio_StartDJIntro");
    void SpeakPAEventStart() __asm__("cSSXAudio_SpeakPAEventStart");
    void SpeakPALine8385() __asm__("cSSXAudio_SpeakPALine8385");
    void SpeakPALine8386() __asm__("cSSXAudio_SpeakPALine8386");
    void SpeakPALine8387() __asm__("cSSXAudio_SpeakPALine8387");
    bool SpeakPAPlace(cRider *rider, int flag, int which) __asm__("cSSXAudio_SpeakPAPlace");
    void SpeakPAResult() __asm__("cSSXAudio_SpeakPAResult");
    void SpeakPARiderPlace(cRider* rider) __asm__("cSSXAudio_SpeakPARiderPlace");
    void SpeakPALine8379() __asm__("cSSXAudio_SpeakPALine8379");
    bool CheerOnStreamDoneCallback(cMonitorInstance* monitorInst) __asm__("cSSXAudio_CheerOnStreamDoneCallback");
    void SpeakArcadeBoost(cRider* obj, int eventValue) __asm__("cSSXAudio_SpeakArcadeBoost");
    void SpeakArcadeResult(cRider* obj, int resultBit) __asm__("cSSXAudio_SpeakArcadeResult");
    void SpeakArcadeCheckpoint(cRider* rider, int n) __asm__("cSSXAudio_SpeakArcadeCheckpoint");
    void SpeakArcadeUberMilestone(cRider* obj, int ev) __asm__("cSSXAudio_SpeakArcadeUberMilestone");
    void SpeakArcadeMultiplier(cRider* obj, int ev) __asm__("cSSXAudio_SpeakArcadeMultiplier");
    int IsAtHub() __asm__("cSSXAudio_IsAtHub");
    bool IsHubLocation(unsigned int location) __asm__("cSSXAudio_IsHubLocation");
    int IsInBackCountry() __asm__("cSSXAudio_IsInBackCountry");
    bool IsBackCountryLocation(unsigned int location) __asm__("cSSXAudio_IsBackCountryLocation");
    bool IsFreeride() __asm__("cSSXAudio_IsFreeride");
    bool IsRaceEvent() __asm__("cSSXAudio_IsRaceEvent");
    bool IsRaceLocation(unsigned int location) __asm__("cSSXAudio_IsRaceLocation");
    int IsSlopestyleEvent() __asm__("cSSXAudio_IsSlopestyleEvent");
    bool IsSlopestyleLocation(unsigned int location) __asm__("cSSXAudio_IsSlopestyleLocation");
    bool IsBigAirEvent() __asm__("cSSXAudio_IsBigAirEvent");
    bool IsBigAirLocation(unsigned int location) __asm__("cSSXAudio_IsBigAirLocation");
    bool IsHalfpipeEvent() __asm__("cSSXAudio_IsHalfpipeEvent");
    bool IsHalfpipeLocation(unsigned int location) __asm__("cSSXAudio_IsHalfpipeLocation");
    bool IsRivalTimeEvent() __asm__("cSSXAudio_IsRivalTimeEvent");
    void PlayPendingDJLine() __asm__("cSSXAudio_PlayPendingDJLine");
    void ClearPendingLines() __asm__("cSSXAudio_ClearPendingLines");
    void ResetEventResult(int flag) __asm__("cSSXAudio_ResetEventResult");
    void RecordHeatResult() __asm__("cSSXAudio_RecordHeatResult");
    void AddHeatResult(int rank, int frags, int uberTricks, int finished) __asm__("cSSXAudio_AddHeatResult");
    bool HasTransportTrackChanged() __asm__("cSSXAudio_HasTransportTrackChanged");
    bool SpeakDJEventResult() __asm__("cSSXAudio_SpeakDJEventResult");
    void BeginScriptedDJLine() __asm__("cSSXAudio_BeginScriptedDJLine");
    bool IsScriptedDJLinePlaying() __asm__("cSSXAudio_IsScriptedDJLinePlaying");
    int EndScriptedDJLineCallback() __asm__("cSSXAudio_EndScriptedDJLineCallback");
    void ScheduleDJOpening() __asm__("cSSXAudio_ScheduleDJOpening");
    void StopSpeechForPkTrans() __asm__("cSSXAudio_StopSpeechForPkTrans");
    void ApplyMusicVolume(int setting) __asm__("cSSXAudio_ApplyMusicVolume");
    void ApplySpeechVolume(int setting) __asm__("cSSXAudio_ApplySpeechVolume");
    int GetMusicVolumeSetting() __asm__("cSSXAudio_GetMusicVolumeSetting");
    int GetSpeechVolumeSetting() __asm__("cSSXAudio_GetSpeechVolumeSetting");
    void ReadPlayListNames() __asm__("cSSXAudio_ReadPlayListNames");
    void SelectPlayList(const char* name) __asm__("cSSXAudio_SelectPlayList");
    virtual void BANKMONITOR_DestroyAll(tSndCallback key) __asm__("cSSXAudio_BANKMONITOR_DestroyAll1");
    // cMusicSys's pure slot 1 (cSSXAudio_cMusicSys_vtbl)
    virtual int PlayLoopBeat(cMonitorInstance* cue) __asm__("cSSXAudio_PlayLoopBeat");
    static void WipeoutStart() __asm__("cSSXAudio_WipeoutStart");
    static void WipeoutEnd() __asm__("cSSXAudio_WipeoutEnd");
    static void AvalancheObjectHit() __asm__("cSSXAudio_AvalancheObjectHit");
    static void BonusSFX() __asm__("cSSXAudio_BonusSFX");
    bool IsRivalEvent() __asm__("cSSXAudio_IsRivalEvent");
    bool IsPeakChallengeEvent() __asm__("cSSXAudio_IsPeakChallengeEvent");
    bool IsPeakTimeEvent() __asm__("cSSXAudio_IsPeakTimeEvent");
    bool IsPeakPointsEvent() __asm__("cSSXAudio_IsPeakPointsEvent");

    static AudioTable chatterBendCurve __asm__("cSSXAudio_chatterBendCurve");
    static AudioTable chatterVolumeCurve __asm__("cSSXAudio_chatterVolumeCurve");
    static AudioTable wipeoutVolumeCurve __asm__("cSSXAudio_wipeoutVolumeCurve");
    static const AudioTable hardCarveBendCurve __asm__("cSSXAudio_hardCarveBendCurve");
    static const AudioTable hardCarveVolumeCurve __asm__("cSSXAudio_hardCarveVolumeCurve");
    static const AudioTable hardGlideBendCurve __asm__("cSSXAudio_hardGlideBendCurve");
    static const AudioTable hardGlideVolumeCurve __asm__("cSSXAudio_hardGlideVolumeCurve");
    static const AudioTable landVolumeCurve __asm__("cSSXAudio_landVolumeCurve");
    static const AudioTable railCarveBendCurve __asm__("cSSXAudio_railCarveBendCurve");
    static const AudioTable railGlideBendCurve __asm__("cSSXAudio_railGlideBendCurve");
    static const AudioTable railGlideVolumeCurve __asm__("cSSXAudio_railGlideVolumeCurve");
    static const AudioTable softCarveBendCurve __asm__("cSSXAudio_softCarveBendCurve");
    static const AudioTable softCarveVolumeCurve __asm__("cSSXAudio_softCarveVolumeCurve");
    static const AudioTable softGlideBendCurve __asm__("cSSXAudio_softGlideBendCurve");
    static const AudioTable softGlideVolumeCurve __asm__("cSSXAudio_softGlideVolumeCurve");
    static float speechCameraRange __asm__("cSSXAudio_speechCameraRange");
    static int longAirFlag __asm__("cSSXAudio_longAirFlag");
    static int prevLongAirFlag __asm__("cSSXAudio_prevLongAirFlag");
    static void* loadingScreenBankName __asm__("cSSXAudio_loadingScreenBankName");
};

CHECK_OFFSET(cSSXAudio, mLanguageBigFile, 0x5728);
CHECK_OFFSET(cSSXAudio, mSpeechLanguage, 0x572C);
CHECK_OFFSET(cSSXAudio, mFrontEndDJVolume, 0x5730);
CHECK_OFFSET(cSSXAudio, mGruntPatchCycle, 0x5734);
CHECK_OFFSET(cSSXAudio, mSpeechVolumeID, 0x5738);
CHECK_OFFSET(cSSXAudio, mUsedBetweenEventsPicks, 0x573C);
CHECK_OFFSET(cSSXAudio, mPendingLine8422, 0x5740);
CHECK_OFFSET(cSSXAudio, mPendingPlaceLine, 0x5744);
CHECK_OFFSET(cSSXAudio, mPlaceLineRider, 0x5748);
CHECK_OFFSET(cSSXAudio, mPendingBetweenEventsLine, 0x574C);
CHECK_OFFSET(cSSXAudio, mPendingBetweenEventsLine2, 0x5750);
CHECK_OFFSET(cSSXAudio, mPendingBonusBetweenEventsLine, 0x5754);
CHECK_OFFSET(cSSXAudio, mPendingLocationPartLine, 0x5758);
CHECK_OFFSET(cSSXAudio, mPendingLocationPart, 0x575C);
CHECK_OFFSET(cSSXAudio, mPendingOtherLine, 0x5760);
CHECK_OFFSET(cSSXAudio, unk_5764, 0x5764);
CHECK_OFFSET(cSSXAudio, mPendingChoiceLine, 0x5768);
CHECK_OFFSET(cSSXAudio, mPendingPeakLine8378, 0x576C);
CHECK_OFFSET(cSSXAudio, mPendingLocationLine, 0x5770);
CHECK_OFFSET(cSSXAudio, mSongAnnouncePending, 0x5774);
CHECK_OFFSET(cSSXAudio, mSongAnnounceNum, 0x5778);
CHECK_OFFSET(cSSXAudio, mPendingLine8492, 0x577C);
CHECK_OFFSET(cSSXAudio, mLine8492Played, 0x5780);
CHECK_OFFSET(cSSXAudio, mPendingPeakLine8491, 0x5784);
CHECK_OFFSET(cSSXAudio, mRiderRemarkPending, 0x5788);
CHECK_OFFSET(cSSXAudio, mFirstTimeOnPeak, 0x578C);
CHECK_OFFSET(cSSXAudio, mPeakIntroDone, 0x5790);
CHECK_OFFSET(cSSXAudio, mChoiceLineFirstTime, 0x5794);
CHECK_OFFSET(cSSXAudio, mQueuedBetweenEventsPick, 0x5798);
CHECK_OFFSET(cSSXAudio, mFirstTimeOnTrack, 0x579C);
CHECK_OFFSET(cSSXAudio, mEventResultPending, 0x57F8);
CHECK_OFFSET(cSSXAudio, mEventFinished, 0x57FC);
CHECK_OFFSET(cSSXAudio, mEventResultPlace, 0x5800);
CHECK_OFFSET(cSSXAudio, mEventResultFrags, 0x5804);
CHECK_OFFSET(cSSXAudio, mEventResultUberTricks, 0x5808);
CHECK_OFFSET(cSSXAudio, mLastEventResultLine, 0x580C);
CHECK_OFFSET(cSSXAudio, mEventResultLocation, 0x5810);
CHECK_OFFSET(cSSXAudio, mLastTransportTrack, 0x5814);
CHECK_OFFSET(cSSXAudio, mScriptedDJLine, 0x5818);
CHECK_OFFSET(cSSXAudio, mLastUberLevel, 0x581C);
CHECK_OFFSET(cSSXAudio, mUberViewIndex, 0x5820);
CHECK_OFFSET(cSSXAudio, mGateDropHeat, 0x5824);
CHECK_OFFSET(cSSXAudio, mStopSpeechOnResume, 0x5828);
CHECK_OFFSET(cSSXAudio, mGruntCycle, 0x582C);
CHECK_OFFSET(cSSXAudio, mWindVolume, 0x5830);
CHECK_OFFSET(cSSXAudio, mWindPlaying, 0x5834);
CHECK_OFFSET(cSSXAudio, mUsedBank, 0x5838);
CHECK_OFFSET(cSSXAudio, mNextUsedBank, 0x5878);
CHECK_OFFSET(cSSXAudio, mSwapBasePath, 0x587C);
CHECK_OFFSET(cSSXAudio, mAemsSysName, 0x58FC);
CHECK_OFFSET(cSSXAudio, mPlayHistory, 0x597C);
CHECK_OFFSET(cSSXAudio, mRailType, 0x598C);
CHECK_OFFSET(cSSXAudio, mLastCarveEdging, 0x5990);
CHECK_OFFSET(cSSXAudio, mLastGlide, 0x59B8);
CHECK_OFFSET(cSSXAudio, mTurboHandle, 0x59E0);
CHECK_OFFSET(cSSXAudio, mTurboRef, 0x59E4);
CHECK_OFFSET(cSSXAudio, mNeedLift, 0x59E8);
CHECK_OFFSET(cSSXAudio, AttachedSounds, 0x5A00);
CHECK_OFFSET(cSSXAudio, mpAmbienceQuery, 0x5FA0);
CHECK_OFFSET(cSSXAudio, mPointsLastValue, 0x5FA8);
CHECK_OFFSET(cSSXAudio, mPointsEventHandle, 0x5FAC);
CHECK_OFFSET(cSSXAudio, mSFXPaused, 0x5FB0);
CHECK_OFFSET(cSSXAudio, mAudioPaused, 0x5FB4);
CHECK_OFFSET(cSSXAudio, mCharLandHandle, 0x5FB8);
CHECK_OFFSET(cSSXAudio, mCharLiftHandle, 0x5FBC);
CHECK_OFFSET(cSSXAudio, mLastPatchRID, 0x5FC0);
CHECK_OFFSET(cSSXAudio, mPlayingTone, 0x5FC4);
CHECK_OFFSET(cSSXAudio, mToneHandle, 0x5FC8);
CHECK_OFFSET(cSSXAudio, mThunderHandle, 0x5FCC);
CHECK_OFFSET(cSSXAudio, mCurBigChallengeType, 0x5FD0);
CHECK_OFFSET(cSSXAudio, mInBigChallenge, 0x5FD4);
CHECK_OFFSET(cSSXAudio, mBigChallengeStarting, 0x5FD8);
CHECK_OFFSET(cSSXAudio, mUberSpinHandle, 0x5FDC);
CHECK_OFFSET(cSSXAudio, mBoostBarPreviousValue, 0x5FE0);
CHECK_OFFSET(cSSXAudio, mBoostBarPitchMult, 0x5FE8);
CHECK_OFFSET(cSSXAudio, mUberSecPreviousValue, 0x5FEC);
CHECK_OFFSET(cSSXAudio, mAvalancheLoopHandle, 0x5FF4);
CHECK_OFFSET(cSSXAudio, unk_5FF8, 0x5FF8);
CHECK_OFFSET(cSSXAudio, mAvalancheHitPositions, 0x6000);
CHECK_OFFSET(cSSXAudio, mAvalancheHitHandles, 0x6030);
CHECK_OFFSET(cSSXAudio, mAvalancheHitIndex, 0x603C);
CHECK_OFFSET(cSSXAudio, mAvalancheInstanceCount, 0x6040);
CHECK_OFFSET(cSSXAudio, unk_6044, 0x6044);
CHECK_OFFSET(cSSXAudio, mAvalancheData, 0x6050);
CHECK_OFFSET(cSSXAudio, mpAvalancheRiderIndex, 0x6070);
CHECK_OFFSET(cSSXAudio, mCurTrickPower, 0x6074);
CHECK_OFFSET(cSSXAudio, mLastTime, 0x607C);
CHECK_OFFSET(cSSXAudio, mLastWipeoutRecoverPercent, 0x6080);
CHECK_OFFSET(cSSXAudio, mPausedSFXForMapScreen, 0x6088);
CHECK_OFFSET(cSSXAudio, mRadioModeID, 0x608C);
CHECK_OFFSET(cSSXAudio, mFrontEndRadioModeID, 0x6090);
CHECK_OFFSET(cSSXAudio, unk_6094, 0x6094);
CHECK_OFFSET(cSSXAudio, mRadioPlayList, 0x6098);
CHECK_OFFSET(cSSXAudio, mOverlayLevel, 0x60A0);
CHECK_OFFSET(cSSXAudio, mPlayListName, 0x60A4);
CHECK_OFFSET(cSSXAudio, mNumPlayLists, 0x6234);
CHECK_OFFSET(cSSXAudio, mPlayListIndex, 0x6238);
CHECK_OFFSET(cSSXAudio, mRiderMusicEvent, 0x623C);
CHECK_OFFSET(cSSXAudio, mNextRiderMusicEvent, 0x6240);
CHECK_OFFSET(cSSXAudio, mJumpAirTime, 0x6244);
CHECK_OFFSET(cSSXAudio, mJumpMaxAirTime, 0x6248);
CHECK_OFFSET(cSSXAudio, mJumpVolumeAirTime, 0x624C);
CHECK_OFFSET(cSSXAudio, mJumpCountdown, 0x6250);
CHECK_OFFSET(cSSXAudio, mInTransport, 0x6254);
CHECK_OFFSET(cSSXAudio, mBonusLineQueued, 0x6258);
CHECK_OFFSET(cSSXAudio, mpMusicTriggerQuery, 0x625C);
CHECK_OFFSET(cSSXAudio, mLastMusicTriggerType, 0x6264);
CHECK_OFFSET(cSSXAudio, mLastMusicTriggerValue, 0x6268);
CHECK_OFFSET(cSSXAudio, unk_626C, 0x626C);
CHECK_OFFSET(cSSXAudio, mMusicTriggerReady, 0x6270);
CHECK_OFFSET(cSSXAudio, mMusicRequestPending, 0x6274);
CHECK_OFFSET(cSSXAudio, mMusicRequest, 0x6278);
CHECK_OFFSET(cSSXAudio, mRaceMusicOn, 0x627C);
CHECK_OFFSET(cSSXAudio, mPathfinderCanChangeVolume, 0x6280);
CHECK_OFFSET(cSSXAudio, mTransportTrack, 0x6284);
CHECK_OFFSET(cSSXAudio, mMusicRampState, 0x6288);
CHECK_OFFSET(cSSXAudio, mMusicRampCounter, 0x628C);
CHECK_OFFSET(cSSXAudio, mFrontEndMusicMode, 0x6290);
CHECK_OFFSET(cSSXAudio, mReplayMusicStarted, 0x6294);
CHECK_OFFSET(cSSXAudio, mReplaySongPlaying, 0x6298);
CHECK_OFFSET(cSSXAudio, mLastMusicState, 0x629C);
CHECK_OFFSET(cSSXAudio, mMusicEventOwner, 0x62A0);
CHECK_OFFSET(cSSXAudio, mLastPlaylistSong, 0x62A4);
CHECK_OFFSET(cSSXAudio, mLoadingLoopHandle, 0x62A8);
CHECK_OFFSET(cSSXAudio, mSavedSongNum, 0x62AC);
CHECK_OFFSET(cSSXAudio, mAudioMode, 0x62B0);
CHECK_OFFSET(cSSXAudio, mArcadeSFX, 0x62B4);
CHECK_OFFSET(cSSXAudio, mDJSpeech, 0x62B8);
CHECK_OFFSET(cSSXAudio, mSoundVolume, 0x62BC);
CHECK_OFFSET(cSSXAudio, mCharacterVolume, 0x636C);
CHECK_OFFSET(cSSXAudio, mDuckLevel, 0x6394);
CHECK_OFFSET(cSSXAudio, mDucking, 0x63C0);
CHECK_OFFSET(cSSXAudio, mCurDuck, 0x63C4);
CHECK_OFFSET(cSSXAudio, mDuckStep, 0x63C8);
CHECK_OFFSET(cSSXAudio, mDuckFinalValue, 0x63CC);
CHECK_OFFSET(cSSXAudio, mDuckCurValue, 0x63D0);
CHECK_OFFSET(cSSXAudio, mDuckStream, 0x63D4);
CHECK_OFFSET(cSSXAudio, mDuckScale, 0x63D8);
CHECK_OFFSET(cSSXAudio, mStreamIsDucked, 0x63DC);
CHECK_OFFSET(cSSXAudio, mDuckedStreamHasStarted, 0x63E0);
CHECK_OFFSET(cSSXAudio, mMixLevel, 0x63E4);
CHECK_OFFSET(cSSXAudio, mMixing, 0x6410);
CHECK_OFFSET(cSSXAudio, mMixStep, 0x6414);
CHECK_OFFSET(cSSXAudio, mMixFinalValue, 0x6440);
CHECK_OFFSET(cSSXAudio, mLastMix, 0x646C);
CHECK_OFFSET(cSSXAudio, mPreset, 0x6470);
CHECK_OFFSET(cSSXAudio, mAudioUpdateState, 0x6474);
CHECK_OFFSET(cSSXAudio, mNumAudioMixes, 0x6478);
CHECK_OFFSET(cSSXAudio, mAudioMixes, 0x647C);
CHECK_OFFSET(cSSXAudio, mRMSFrameTick, 0x6864);
CHECK_OFFSET(cSSXAudio, mRMSData, 0x6868);
CHECK_OFFSET(cSSXAudio, mRMSSize, 0x6C50);
CHECK_OFFSET(cSSXAudio, mRMSDataFrameRate, 0x6C54);
CHECK_OFFSET(cSSXAudio, mValidRMSData, 0x6C58);
CHECK_OFFSET(cSSXAudio, mLastRMSDuckLevel, 0x6C5C);
CHECK_OFFSET(cSSXAudio, mRMSStepFrame, 0x6C60);
CHECK_OFFSET(cSSXAudio, mRMSStepValue, 0x6C64);
CHECK_OFFSET(cSSXAudio, mRMSCurValue, 0x6C68);
CHECK_OFFSET(cSSXAudio, mRMSFinalValue, 0x6C6C);
CHECK_OFFSET(cSSXAudio, mTrackBankLoaded, 0x6C70);
CHECK_OFFSET(cSSXAudio, mTrackBankLoadedSection, 0x6C78);
CHECK_OFFSET(cSSXAudio, mpMixQuery, 0x6C80);
CHECK_OFFSET(cSSXAudio, mPlayIntroMovieWithDJ, 0x6C88);
CHECK_OFFSET(cSSXAudio, unk_6C8C, 0x6C8C);
CHECK_SIZE(cSSXAudio, 0x7780);
RETAIL_VTABLE_ALIAS("_vt$9cSSXAudio", "cSSXAudio_vtbl")
RETAIL_VTABLE_ALIAS("_vt$9cSSXAudio$9cMusicSys", "cSSXAudio_cMusicSys_vtbl")
RETAIL_VTABLE_ALIAS("_vt$9cSSXAudio$10cSpeechSys", "cSSXAudio_cSpeechSys_vtbl")
RETAIL_VTABLE_ALIAS("_vt$9cSSXAudio$9cSoundSys", "cSSXAudio_cSoundSys_vtbl")
// the cBankManager-in-cSSXAudio vtable
RETAIL_VTABLE_ALIAS("_vt$9cSSXAudio$12cBankManager", "cSSXAudio_cBankManager_vtbl")
// the cBankMonitor-in-cSSXAudio vtable
RETAIL_VTABLE_ALIAS("_vt$9cSSXAudio$12cBankMonitor", "cSSXAudio_cBankMonitor_vtbl")

// The one audio system, created by SSXAUDIO_Init.
extern cSSXAudio* gSSXAudio;

// The sound's text files, data/config/*.inf.
extern char* kpBanksFilename __asm__("str_H_H");
extern char* kpCrowdFilename __asm__("str_H");
extern char* kpPlayListFilename __asm__("str_x_H");
extern char* kpAudioMixFilename;

// The controls' scales and the voices' (InitSoundLevels).
extern float gAerielScaling;
extern float gAmbientScaling;
extern float gArcadeSFXScaling;
extern float gArcadeSpeechScaling;
extern float gBoardScaling;
extern float gCharSpchScaling;
extern float gCollisionScaling;
extern float gDeiterScaling;
extern float gDJSpchScaling;
extern float gEliseScaling;
extern float gGrommetScaling;
extern float gKaoriScaling;
extern float gMacScaling;
extern float gMobyScaling;
extern float gMusicScaling;
extern float gPASpchScaling;
extern float gPsymonScaling;
extern float gRocoScaling;
extern float gSFXScaling;
extern float gZoeScaling;
extern "C" int StreamToDuckVolumeControl(int duckStream);
extern "C" void cSSXAudio_BigChallengeBegin(cSSXAudio* self, int mission);
extern "C" void cSSXAudio_HandleUserChunk(void* msg);
extern "C" void cSSXAudio_Lift(cSSXAudio* self, cRider* obj);
extern "C" void SSXAUDIO_DeInit();
extern "C" void SSXAUDIO_Init(int mode);

inline void cSSXAudio::resetPeakIntro()
{
    mPeakIntroDone = 0;
    mFirstTimeOnPeak = 1;
    mInTransport = 1;
}

inline int cSSXAudio::isFirstTimeOnPeak() { return mFirstTimeOnPeak; }
inline int cSSXAudio::isPeakIntroDone() { return mPeakIntroDone; }
inline void cSSXAudio::SetRailSurface(int railType) { mRailType = railType; }
inline int cSSXAudio::GetSFXPaused() { return mSFXPaused; }
inline int cSSXAudio::GetRadioModeID() { return mRadioModeID; }
inline tSongMaskS cSSXAudio::GetRadioPlayList() { return (SONG_S64(mRadioPlayList)); }
inline int cSSXAudio::GetNumPlayLists() { return mNumPlayLists; }
inline char* cSSXAudio::GetPlayListName(int i) { return mPlayListName[i]; }
inline int cSSXAudio::GetPlayListIndex() { return mPlayListIndex; }
inline int cSSXAudio::getPathfinderCanChangeVolume() { return mPathfinderCanChangeVolume; }
inline int cSSXAudio::GetMode() { return mAudioMode; }
inline int cSSXAudio::GetDJSpeech() { return mDJSpeech; }
inline int cSSXAudio::GetArcadeSFX() { return mArcadeSFX; }
inline int cSSXAudio::GetPreset() { return mPreset; }
inline int cSSXAudio::GetAudioUpdateState() { return mAudioUpdateState; }

#endif /* SOUND_SSXAUDIO_H */
