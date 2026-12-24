#include "common.h"

// The out-of-line copies of sound/'s inline functions. EA compiled the folder as one file, all_in_one_sound.cpp, and
// g++ puts these copies at the end of a compilation, in the order of their declarations. The code is in the headers:
// this file only asks the compiler for the copies.
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSoundSys_GetSoundManager);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Instance);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Current);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetPos);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetStaticPos);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetVol);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetVolControl);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetCallback);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetAzimuth);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetElevation);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetDelay);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetPtr);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetViewport);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetVanish);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetRadius);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetExternalVol);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetMapToMaxVol);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetCloseOnEnd);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetTwoPlayerPan);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_GetTwoPlayerSide);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_LibDefault);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_SetDefault);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Reset);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Open);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Close);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Key);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Velocity);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Vol);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_ScaleVol);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_ScaleVol1);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Bend);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_PitchMult);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_DelayCount);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_DelayTime);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_DelayFeedback);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_DelayLevel);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Azimuth);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Elevation);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Position);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_StaticPos);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Viewport);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_LowPassCutOffFrequency);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Ptr);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_VolControl);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_Callback);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_ExternalVol);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_MapToMaxVol);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_CloseOnEnd);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_TwoPlayerPan);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSndPlayOpts_OPTS_TwoPlayerSide);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMonitor_MONITOR_Pause);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMonitor_MONITOR_Resume);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMonitor_MONITOR_Paused);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMonitor_MONITOR_Counter);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMonitor_MONITOR_Delta);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_GetInstance);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_Paused);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_SetDoppler);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_SetPositional);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_DopplerEnabled);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankMonitor_BANKMONITOR_PositionalEnabled);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cAsyncSys_ASYNCSYS_Busy);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cAsyncSys_ASYNCSYS_GetCurrOperationUserHandle);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cAsyncSys_ASYNCSYS_CancelCurrent);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cAsyncSys_ASYNCSYS_CancelAll);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankManager_BANK_Status);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankManager_BANK_Used);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankManager_BANK_Loading);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankManager_BANK_InUse);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankManager_BANK_Handle);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Bank);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Patch);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Begin);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Begin1);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Begin2);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Play2D);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cBankSys_SFX_Play2DVol);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_Current);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetStreamHandle);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetNumSongs);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetNumActiveSongs);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetNumFESongs);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_SongName);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetCurrentSongNum);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_SetDelay);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_IsSongPlaying);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_clearSongPlaying);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_StoreDefaultActiveMap);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_MUSIC_GetDefaultActiveMap);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_setCurrentSongNum);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cMusicSys_getMusicState);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSpeechSys_GetSpeechVolumeIdentifier);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSpeechSys_UpdateSpeechVolume);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSpeechSys_getBigFileName);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cCrowdSys_CROWD_GetData);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_resetPeakIntro);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_isFirstTimeOnPeak);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_isPeakIntroDone);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_SetRailSurface);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetSFXPaused);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetRadioModeID);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetRadioPlayList);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetNumPlayLists);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetPlayListName);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetPlayListIndex);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_getPathfinderCanChangeVolume);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetMode);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetDJSpeech);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetArcadeSFX);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetPreset);
HEADER_INCLUDE_ASM("sound/all_in_one_sound", cSSXAudio_GetAudioUpdateState);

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
