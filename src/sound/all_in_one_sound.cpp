#include "common.h"

// The out-of-line copies of sound/'s inline functions. EA compiled the folder as one file, all_in_one_sound.cpp, and
// g++ puts these copies at the end of a compilation, in the order of their declarations. The code is in the headers:
// this file only asks the compiler for the copies.
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetSoundManager__9cSoundSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Instance__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Current__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetPos__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetStaticPos__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetVol__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetVolControl__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetCallback__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetAzimuth__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetElevation__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetDelay__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetPtr__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetViewport__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetVanish__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetRadius__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetExternalVol__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetMapToMaxVol__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetCloseOnEnd__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetTwoPlayerPan__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_GetTwoPlayerSide__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_LibDefault__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_SetDefault__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Reset__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Open__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Close__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Key__12cSndPlayOptsSc);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Velocity__12cSndPlayOptsSc);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Vol__12cSndPlayOptsi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_ScaleVol__12cSndPlayOptsf);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_ScaleVol__12cSndPlayOptsi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Bend__12cSndPlayOptsSc);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_PitchMult__12cSndPlayOptsUs);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_DelayCount__12cSndPlayOptsi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_DelayTime__12cSndPlayOptsi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_DelayFeedback__12cSndPlayOptsi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_DelayLevel__12cSndPlayOptsi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Azimuth__12cSndPlayOptsUs);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Elevation__12cSndPlayOptss);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Position__12cSndPlayOptsPC8t4Vector);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_StaticPos__12cSndPlayOpts);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Viewport__12cSndPlayOptsi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_LowPassCutOffFrequency__12cSndPlayOptsi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_Ptr__12cSndPlayOptsPv);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_VolControl__12cSndPlayOptsPf);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Callback);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_ExternalVol__12cSndPlayOptsb);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_MapToMaxVol__12cSndPlayOptsi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_CloseOnEnd__12cSndPlayOptsb);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_TwoPlayerPan__12cSndPlayOptsb);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", OPTS_TwoPlayerSide__12cSndPlayOptsi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MONITOR_Pause__8cMonitor);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MONITOR_Resume__8cMonitor);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MONITOR_Paused__8cMonitor);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MONITOR_Counter__8cMonitor);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MONITOR_Delta__8cMonitor);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", BANKMONITOR_GetInstance__12cBankMonitori);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", BANKMONITOR_Paused__12cBankMonitor);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", BANKMONITOR_SetDoppler__12cBankMonitorb);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", BANKMONITOR_SetPositional__12cBankMonitorb);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", BANKMONITOR_DopplerEnabled__12cBankMonitor);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", BANKMONITOR_PositionalEnabled__12cBankMonitor);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", ASYNCSYS_Busy__9cAsyncSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", ASYNCSYS_GetCurrOperationUserHandle__9cAsyncSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", ASYNCSYS_CancelCurrent__9cAsyncSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", ASYNCSYS_CancelAll__9cAsyncSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", BANK_Status__12cBankManageri);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", BANK_Used__12cBankManageri);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", BANK_Loading__12cBankManageri);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", BANK_InUse__12cBankManageri);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", BANK_Handle__12cBankManageri);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", SFX_Bank__8cBankSysi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", SFX_Patch__8cBankSysi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", SFX_Begin__8cBankSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", SFX_Begin__8cBankSysi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", SFX_Begin__8cBankSysii);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", SFX_Play2D__8cBankSysii);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", SFX_Play2DVol__8cBankSysiii);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MUSIC_Current__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MUSIC_GetStreamHandle__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MUSIC_GetNumSongs__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MUSIC_GetNumActiveSongs__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MUSIC_GetNumFESongs__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MUSIC_SongName__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MUSIC_GetCurrentSongNum__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MUSIC_SetDelay__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", IsSongPlaying__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", clearSongPlaying__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MUSIC_StoreDefaultActiveMap__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", MUSIC_GetDefaultActiveMap__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", setCurrentSongNum__9cMusicSysi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", getMusicState__9cMusicSys);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetSpeechVolumeIdentifier__10cSpeechSysiPc);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", UpdateSpeechVolume__10cSpeechSysiii);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", getBigFileName__10cSpeechSysi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cCrowdSys_CROWD_GetData);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", resetPeakIntro__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", isFirstTimeOnPeak__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", isPeakIntroDone__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", SetRailSurface__9cSSXAudioi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetSFXPaused__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetRadioModeID__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetRadioPlayList__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetNumPlayLists__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetPlayListName__9cSSXAudioi);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetPlayListIndex__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", getPathfinderCanChangeVolume__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetMode__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetDJSpeech__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetArcadeSFX__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetPreset__9cSSXAudio);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", GetAudioUpdateState__9cSSXAudio);

#ifdef SKIP_ASM
#pragma implementation "soundsys.h"
#pragma implementation "bankmonitor.h"
#pragma implementation "asyncsys.h"
#pragma implementation "bankmanager.h"
#pragma implementation "banksys.h"
#pragma implementation "musicsys.h"
#pragma implementation "speechsys.h"
#pragma implementation "crowdsys.h"
#pragma implementation "ssxaudio.h"
#include "sound/soundsys.h"
#include "sound/bankmonitor.h"
#include "sound/asyncsys.h"
#include "sound/bankmanager.h"
#include "sound/banksys.h"
#include "sound/musicsys.h"
#include "sound/speechsys.h"
#include "sound/crowdsys.h"
#include "sound/ssxaudio.h"
#endif
