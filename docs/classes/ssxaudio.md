# cSSXAudio (include/sound/ssxaudio.h): where the names come from

One instance, `gSSXAudio`: `SSXAUDIO_Init` allocates 0x7780 bytes tagged "SSXAudioSystem". Its functions are at 0x284B50 -
0x29F000 (sound/ssxAudio, ssxSFX, ssxMusic, ssxSpeech), its inline ones in sound/all_in_one_sound.

**Sources.** *On Tour* ([O]): the debug data of SSX On Tour (PSP), class cSSXAudio (0x1D00): member names, types and order,
nested types, the functions' signatures and locals. *Preview* ([P]): the July 2003 preview's asserts and out-of-line
accessors. *Retail*: its constructor and destructor ([R]) and what its code does ([U]).

**Layout.** cController is 0x5728 bytes: cCrowdSys at 0 (its vptr at 0xC), cMusicSys at 0x118 (vptr 0x5558) and
cSpeechSys at 0x5560 (vptr 0x571C). g++ 2.95 puts the shared virtual bases last: cSoundSys 0x6C90, cBankManager 0x6C98,
cStreamSys 0x7768. From `mGruntCycle` to `mPlayIntroMovieWithDJ` retail has On Tour's member order; the radio, playlist
and jump members between `mPausedSFXForMapScreen` and `mAudioMode`, and all before `mGruntCycle`, are retail's own. On
Tour's bools take one byte, retail's a word.

**Compiler.** EA built sound/ with `-fforce-addr` (configure.py). With it the inlined `cBankSys::SFX_Begin`, the
constructor, which initialises its members in a list, and the destructors of the whole hierarchy are plain C++.

**Beginning a sound.** `SFX_Begin(bank, patch)`, the `OPTS_*` setters, `SFX_End()`: On Tour's debug build keeps the calls,
retail inlines them all. `SFX_Begin` is in sound/banksys.h, the setters in sound/bankmonitor.h; sound/all_in_one_sound.cpp
emits their copies, in the order the headers are included.

## Members

| Member | Offset | Evidence |
|---|---|---|
| `mLanguageBigFile` | 0x5728 | (name ours) [R] ctor 0; dtor closes it with FILESYS_delbigsync(h, 100); [U] OpenSpeechLanguage opens the chosen language's speech file ("data/audio/<language>.big") into it |
| `mSpeechLanguage` | 0x572C | (name ours) [R] ctor -1; [U] OpenSpeechLanguage: the language (GetSpeechLanguage) whose file is open in mLanguageBigFile |
| `mFrontEndDJVolume` | 0x5730 | (name ours) [R] ctor 1.0f; [U] UpdateSpeechVolume returns &it as the volume control of a front-end DJ line (class 11), so those play at 1.0 |
| `mGruntPatchCycle` | 0x5734 | (name ours) [R] ctor 0; [U] PlayGrunt: the patch of a cycling grunt, advanced after each use and wrapped to 0 at 6 |
| `mSpeechVolumeID` | 0x5738 | (name ours) [U] GetSpeechVolumeIdentifier stores speech instance 0's volume class from the file name prefix (DJ_ 2/11, PA_ 3, Arcade 10, else 4: eVolumeControl, 11 past it for the front-end DJ); GetLastSpeechVolumeID returns it |
| `mUsedBetweenEventsPicks` | 0x573C | (name ours) [U] SpeakDJBetweenEvents: bit mask of the between-events lines (picks 0..7) already used; cleared once all are |
| `mPendingLine8422` | 0x5740 | (name ours, after the speech line) [R] ctor; [U] PlayPendingDJLine plays DJ speech line 8422 (SpeakDJLine8422) while set and clears it; reset by ClearPendingLines |
| `mPendingPlaceLine` | 0x5744 | (name ours) [R] ctor; [U] PlayPendingDJLine requests the place line (SpeakPlace) for rider mPlaceLineRider while set and clears it; reset by ClearPendingLines |
| `mPlaceLineRider` | 0x5748 | (name ours) [U] PlayPendingDJLine: the cAI Riders[] index the place line is about |
| `mPendingBetweenEventsLine` | 0x574C | (name ours) [R] ctor; [U] HandleMusicChangeEvent (kinds 1, 2) and HandleMusicEvent set it; PlayPendingDJLine then plays a between-events line (SpeakDJBetweenEvents(0)) and clears it; reset by ClearPendingLines |
| `mPendingBetweenEventsLine2` | 0x5750 | (name ours) [R] ctor; [U] a second flag for the same line: PlayPendingDJLine plays SpeakDJBetweenEvents(0) while set and clears it; reset by ClearPendingLines; no setter found |
| `mPendingBonusBetweenEventsLine` | 0x5754 | (name ours) [R] ctor; [U] HandleMusicEvent sets it with mBonusLineQueued; PlayPendingDJLine then plays SpeakDJBetweenEvents(1) and clears it; reset by ClearPendingLines |
| `mPendingLocationPartLine` | 0x5758 | (name ours) [R] ctor; [U] PlayPendingDJLine plays DJ speech line 8396 about mPendingLocationPart (SpeakDJCurrentLocation) while set and clears it; reset by ClearPendingLines |
| `mPendingLocationPart` | 0x575C | (name ours) [U] PlayPendingDJLine passes it to SpeakDJCurrentLocation: the part of a combined location (-1 = all of it) |
| `mPendingOtherLine` | 0x5760 | (name ours) [U] ClearPendingLines clears it with the pending-line flags; no other access found |
| `unk_5764` | 0x5764 | [R] ctor -1 |
| `mPendingChoiceLine` | 0x5768 | (name ours) [R] ctor; [U] PlayPendingDJLine plays DJ speech line 8421 with two yes/no choices (SpeakDJChoiceLine(0, 0)) while set and clears it; reset by ClearPendingLines |
| `mPendingPeakLine8378` | 0x576C | (name ours, after the speech line) [R] ctor; [U] HandleMusicChangeEvent (kind 0) sets it; PlayPendingDJLine plays DJ speech line 8378 with the peak (SpeakDJLine8378) and clears it; reset by ClearPendingLines |
| `mPendingLocationLine` | 0x5770 | (name ours) [R] ctor; [U] HandleMusicChangeEvent sets it on a first visit; PlayPendingDJLine plays DJ speech line 8493 about the location (SpeakDJLine8493) and clears it; reset by ClearPendingLines |
| `mSongAnnouncePending` | 0x5774 | (name ours) [R] ctor; [U] the DJ's pending song announcement: set with mSongAnnounceNum by CountdownGateDrop, StartDJIntro and StartEventWithNoStartGate; PlayPendingDJLine plays SpeakDJSongAnnouncement(mSongAnnounceNum) and clears it; reset by ClearPendingLines |
| `mSongAnnounceNum` | 0x5778 | (name ours) [U] the song number PlayPendingDJLine passes to SpeakDJSongAnnouncement (the DJ's song announcement); stored from cMusicSys_GetCurrentSongSedValue (the current song) with mSongAnnouncePending |
| `mPendingLine8492` | 0x577C | (name ours, after the speech line) [R] ctor; [U] HandleMusicChangeEvent (kind 0, peak 1) sets it; PlayPendingDJLine plays DJ speech line 8492 (SpeakDJLine8492) and clears it; reset by ClearPendingLines and RestartLocationMusic |
| `mLine8492Played` | 0x5780 | (name ours) [R] ctor; [U] SpeakDJLine8492 passes it with speech line 8492, then sets it to 1 (played before); HandleMusicChangeEvent stores 2 |
| `mPendingPeakLine8491` | 0x5784 | (name ours, after the speech line) [R] ctor; [U] HandleMusicChangeEvent (kind 7) sets it; PlayPendingDJLine plays DJ speech line 8491 with the peak (SpeakDJLine8491) and clears it; reset by ClearPendingLines |
| `mRiderRemarkPending` | 0x5788 | (name ours) [R] ctor; [U] StartEventWithNoStartGate sets it in game events 4 and 5; PlayPendingDJLine then plays SpeakScriptEventType0(0, 0) (speech line 8403, a rider about another) and clears it; reset by ClearPendingLines |
| `mFirstTimeOnPeak` | 0x578C | (name ours, after the preview's GetFirstTimeOnPeak / SetFirstTimeOnPeak accessors) [R] ctor 0; resetPeakIntro sets 1; retail getter 0x2BAD48 (lw); [U] HandleMusicEvent plays the peak's first-visit music while set; SpeakDJBetweenEvents, HandleMusicEvent (event 20) and RestartLocationMusic clear it; ScheduleDJOpening opens the event only while 0 |
| `mPeakIntroDone` | 0x5790 | (name ours) [R] ctor 1; resetPeakIntro clears it; retail getter 0x2BAD50 (lw); [U] SpeakDJBetweenEvents: while 0 the next between-events call plays the opening line (pick 0) and sets it |
| `mChoiceLineFirstTime` | 0x5794 | (name ours) [R] ctor 1; [U] SpeakDJChoiceLine clears it once speech line 8421 is queued |
| `mQueuedBetweenEventsPick` | 0x5798 | (name ours) [R] ctor -1 (none); [U] SpeakDJBetweenEvents: a pick (0..7) to play next instead of a random one; it queues 3 after the opening line |
| `mFirstTimeOnTrack` | 0x579C | (name ours) [R] ctor zeroes 23; [U] InGameInit fills entry i with cBENewPlayerInterface_isFirstTimeOnTrack(rider, i) for the 23 tracks; HandleMusicChangeEvent tests entries for 1 and clears them, HandleMusicEvent tests [mTransportTrack] != 1 |
| `mEventResultPending` | 0x57F8 | (name ours) [U] AddHeatResult sets it on the event's last heat; SpeakDJEventResult clears it and plays a result line; ResetEventResult resets it |
| `mEventFinished` | 0x57FC | (name ours) [U] AddHeatResult sets it when the rider finished the final heat; SpeakDJEventResult picks a result line only then; ResetEventResult resets it |
| `mEventResultPlace` | 0x5800 | (name ours) [U] AddHeatResult: the rider's rank on the last heat (0 = first; ResetEventResult -1 = none); SpeakDJEventResult tests for first place |
| `mEventResultFrags` | 0x5804 | (name ours) [U] AddHeatResult adds each heat's frags; SpeakDJEventResult comments on 5 or more |
| `mEventResultUberTricks` | 0x5808 | (name ours) [U] AddHeatResult adds each heat's uber tricks; SpeakDJEventResult compares them with 27 (24 at some locations) |
| `mLastEventResultLine` | 0x580C | (name ours) [U] SpeakDJEventResult: the result line played last time (-1 = none), dropped when another one qualifies |
| `mEventResultLocation` | 0x5810 | (name ours) [U] AddHeatResult stores the current location on the last heat; SpeakDJEventResult passes it to the result line; ResetEventResult -1 |
| `mLastTransportTrack` | 0x5814 | (name ours) [U] HandleMusicEvent (event 20, the transport start) copies mTransportTrack into it; ResetEventResult resets it to 23 (kMAX_LOCATIONS, none); HasTransportTrackChanged compares it with the current location, SpeakDJEventResult picks a line about it |
| `mScriptedDJLine` | 0x5818 | (name ours) [R] ctor 0; [U] BeginScriptedDJLine sets it for 30 s (a scripted DJ moment), EndScriptedDJLineCallback clears it, IsScriptedDJLinePlaying tests it |
| `mLastUberLevel` | 0x581C | (name ours) [R] ctor -1; [U] UpdateLandedUber: the focus rider's mUberLevel last frame (the DJ event fires when it becomes 10) |
| `mUberViewIndex` | 0x5820 | (name ours) [R] ctor 0; [U] UpdateLandedUber: the focus rider's mViewIndex; a change only records the new view |
| `mGateDropHeat` | 0x5824 | (name ours) [U] CountdownGateDrop stores cGameModeMan iHeatNum; PartialRestart compares it with iNextHeat |
| `mStopSpeechOnResume` | 0x5828 | (name ours) [R] ctor 0; [U] RestartMusicAfterMap (map-screen music restart) sets it; ResumeAudio then stops speech instance 0, clears the pending speech flags (ClearPendingLines) and clears it |
| `mGruntCycle` | 0x582C | [O] first own member; [U] StartEvent/StartEventWithNoStartGate set it, SpeakOvertake reads it |
| `mWindVolume` | 0x5830 | [O]; [U] BeginWind passes &it as the stream's volume control, EndWind and BeginAllRiderSound clear it |
| `mWindPlaying` | 0x5834 | [O] (On Tour bool); [U] BeginWind/EndWind |
| `mUsedBank` | 0x5838 | [O]; [U] InGameLoad clears [0], func_0029B818 writes it |
| `mNextUsedBank` | 0x5878 | [O]; [U] InGameLoad zeroes it |
| `mSwapBasePath` | 0x587C | [O]; [U] InGameLoad builds it |
| `mAemsSysName` | 0x58FC | [O]; placed by order and the cCircBuffer at 0x597C |
| `mPlayHistory` | 0x597C | [O]; [R] ctor: ArraySize 200, Array = operator new(800, "CircFIFOBuff"), Head/Tail 0; dtor frees Array; [U] PlayHistoryExists..PlayHistoryTimeout (PlayHistory*) |
| `mRailType` | 0x598C | [O]; [P] SetRailSurface(int) (preview 0x5A68; retail accessor 0x2BAD58 sw 0x598C); [U] Surface reads it for a rider on a rail |
| `mLastCarveEdging` | 0x5990 | [O]; [U] HardCarveProgram/SoftCarveProgram (carve programs) index it |
| `mLastGlide` | 0x59B8 | [O]; [U] HardGlideProgram/SoftGlideProgram/RailGlideProgram (glide programs) |
| `mTurboHandle` | 0x59E0 | [O]; [U] TurboOn sets it, TurboOff/StopRiderLoops/StopAllRiderSounds stop it |
| `mTurboRef` | 0x59E4 | [O]; [U] TurboOn increments, TurboOff decrements |
| `mNeedLift` | 0x59E8 | [O] (On Tour bool[6]); [U] UpdateLift, ResetLift clears 6 words |
| `AttachedSounds` | 0x5A00 | [O] (On Tour's name); [R] ctor's 30-element empty-ctor loop; [U] AttachSound/DetachSound/InitAttachedSounds/ResetAttachedSounds walk 30 x 0x30 from 0x5A00 |
| `mpAmbienceQuery` | 0x5FA0 | [O]; [U] InGameInit stores, InGameDeInit frees, UpdateAudioWorldPainter queries |
| `mPointsLastValue` | 0x5FA8 | [O]; [U] PointsEvent |
| `mPointsEventHandle` | 0x5FAC | [O]; [U] PointsEvent |
| `mSFXPaused` | 0x5FB0 | [O] (On Tour bool); [R] ctor-time 0; [U] PauseSFX sets, ResumeSFX reads; retail accessor 0x2BAD60 (lw) |
| `mAudioPaused` | 0x5FB4 | [O] (On Tour bool); [U] PauseAudio/ResumeAudio (Pause/ResumeAudio), Update tests it |
| `mCharLandHandle` | 0x5FB8 | [O]; [U] Land |
| `mCharLiftHandle` | 0x5FBC | [O]; [U] Lift |
| `mLastPatchRID` | 0x5FC0 | [O] tResourceID (4 bytes); [R] ctor 0xFFFFFFFF; [U] InGameInit stores byte 0 (sb), UpdateTrackBanks compares byte 0 (lbu) and stores the word |
| `mPlayingTone` | 0x5FC4 | [O] (On Tour bool); [U] StartTone/UpdateTone/StopTone (Start/Update/StopTone) |
| `mToneHandle` | 0x5FC8 | [O]; [R] ctor -1; [U] tone functions |
| `mThunderHandle` | 0x5FCC | [O]; [U] PlayThunder |
| `mCurBigChallengeType` | 0x5FD0 | [O] eBEAudioType; [U] BigChallengeBegin stores it; BigChallengeComplete (the completion) clears it |
| `mInBigChallenge` | 0x5FD4 | [O] (On Tour bool); [R] ctor 0; [U] BigChallengeComplete, BigChallengeFailed |
| `mBigChallengeStarting` | 0x5FD8 | [O] (On Tour bool); [R] ctor 0; [U] SetBigChallengeStarting, BigChallengeBegin |
| `mUberSpinHandle` | 0x5FDC | [O]; [R] ctor -1; [U] StartUberSpin/EndUberSpin (Start/EndUberSpin) |
| `mBoostBarPreviousValue` | 0x5FE0 | [O]; [R] ctor zeroes both; [U] UpdateBoostBar (the per-frame boost-bar update) |
| `mBoostBarPitchMult` | 0x5FE8 | [O]; [U] UpdateBoostBar |
| `mUberSecPreviousValue` | 0x5FEC | [O]; [R] ctor zeroes both |
| `mAvalancheLoopHandle` | 0x5FF4 | [O]; [U] Avalanche |
| `unk_5FF8` | 0x5FF8 | padding (mAvalancheHitPositions is 16-aligned) |
| `mAvalancheHitPositions` | 0x6000 | [O]; [R] ctor's 3-element empty-ctor loop (t4Vector) |
| `mAvalancheHitHandles` | 0x6030 | [O]; [R] ctor sets 3 x -1 |
| `mAvalancheHitIndex` | 0x603C | [O]; [R] ctor -1 |
| `mAvalancheInstanceCount` | 0x6040 | [O]; [R] ctor 0; [U] Avalanche |
| `unk_6044` | 0x6044 | padding (mAvalancheData is 16-aligned) |
| `mAvalancheData` | 0x6050 | [O]; [U] Avalanche/HandleAvalanche copy it with two sq |
| `mpAvalancheRiderIndex` | 0x6070 | [O]; [U] Avalanche/HandleAvalanche |
| `mCurTrickPower` | 0x6074 | [O]; [U] SetCurTrickPower swc1, ResetAudioVariables reads [0] and zero-stores both |
| `mLastTime` | 0x607C | [O]; [U] UpdateTimedEvent |
| `mLastWipeoutRecoverPercent` | 0x6080 | [O]; [U] ResetWipeoutRecoverHit/PlayWipeoutRecoverHit/PlayWipeoutRecoverFull (wipeout recover hits) |
| `mPausedSFXForMapScreen` | 0x6088 | [O] bool (a word in retail; On Tour's member right after mLastWipeoutRecoverPercent, before mAudioMode); [U] EnterMapScreen (cUITemplate_MAP's map-screen entry) clears it, then sets it to 1 when it pauses the SFX (PauseSFX); LeaveMapScreen (map-screen exit) resumes them (ResumeSFX) only when set, and clears it |
| `mRadioModeID` | 0x608C | [R] ctor 0; [U] SetRadioMode sets it (switching the radio mode restarts the music) and 11 methods read it (FrontEndLoad, FrontEndPurge, NeedWPAmbience, StartLocationMusic, ...); retail accessor 0x2BAD68; the radio mode: values 0..3 as On Tour's eRadioModeID (NeedWPAmbience tests 2, kRADIOMODE_MOUNTAIN); the preview's GetRadioModeID (0x6134; the paired NeedWPAmbience reads it) |
| `mFrontEndRadioModeID` | 0x6090 | (name ours) [R] ctor 0; [U] FrontEndLoad copies mRadioModeID into it, FrontEndPurge stops the stream (instead of a fade) when it or mRadioModeID is 2 |
| `unk_6094` | 0x6094 | no retail access seen (or padding) |
| `mRadioPlayList` | 0x6098 | [P] GetRadioPlayList (preview 0x6138, retail 0x2BAD70 ld 0x6098; layout_xlate pair-seen); [R] ctor sd 0 |
| `mOverlayLevel` | 0x60A0 | (name ours) [U] UpdateAirTimeVolume sets it every frame to the music volume, lowered during a long jump, and hands it to the song overlay (cMusicSys_SetOverlayLevel); PlayLoopBeat uses it as the volume control of the loop-bank phrases |
| `mPlayListName` | 0x60A4 | [P] GetPlayListName(int) returns this + 0x60A4 + i * 20 (retail 0x2BAD80; preview 0x6144) |
| `mNumPlayLists` | 0x6234 | [P] GetNumPlayLists (preview 0x62D4, same -0xA0 shift; retail accessor 0x2BAD78); [U] ReadPlayListNames counts them |
| `mPlayListIndex` | 0x6238 | [P] GetPlayListIndex (preview 0x62D8; retail accessor 0x2BAD98); [U] SelectPlayList stores it |
| `mRiderMusicEvent` | 0x623C | (name ours) [U] the running rider music event: StartRiderMusicEvent starts it, GetRiderMusicEvent returns it, EndRiderMusicEvent / ReleaseRiderMusicEvent end it, StartLocationMusic clears it |
| `mNextRiderMusicEvent` | 0x6240 | (name ours) [U] the event to follow it: EndRiderMusicEvent records it |
| `mJumpAirTime` | 0x6244 | (name ours) [U] UpdateAirTimeVolume: the air time, cached on the jump's first frame |
| `mJumpMaxAirTime` | 0x6248 | (name ours) [U] UpdateAirTimeVolume: the largest current air time of the jump |
| `mJumpVolumeAirTime` | 0x624C | (name ours) [U] UpdateAirTimeVolume: the volume scale's air time, set on the jump's first frame |
| `mJumpCountdown` | 0x6250 | (name ours) [R] ctor 0; [U] UpdateAirTimeVolume counts it down, SetJumpCountdown sets it; nothing reads it otherwise |
| `mInTransport` | 0x6254 | (name ours) [R] ctor 0; [U] set by HandleMusicEvent event 20 (the transport start) and by resetPeakIntro (retail 0x2BAD30); EndTransportMusic (the NIS list ended) runs event 19 and clears it; SpeakDJEventResult comments on mLastTransportTrack only while set |
| `mBonusLineQueued` | 0x6258 | (name ours) [U] HandleMusicEvent sets it with mPendingBonusBetweenEventsLine and clears it after events 19 / 20, as does RestartLocationMusic; while set SpeakDJBetweenEvents skips the opening line and the queued pick, and HandleMusicEvent holds its other DJ cues |
| `mpMusicTriggerQuery` | 0x625C | (name ours) [U] InGameInit creates two kWPR_MusicTrigger queries, InGameDeInit frees them, UpdateAudioWorldPainter queries them (result to func_0028D988) |
| `mLastMusicTriggerType` | 0x6264 | (name ours) [U] func_0028D988 compares the music-trigger region's m_Type (its query result's slot 1) with it and stores it; InGameInit = -1 |
| `mLastMusicTriggerValue` | 0x6268 | (name ours) [U] func_0028D988 compares the music-trigger region's m_Value (its query result's slot 2) with it and stores it; InGameInit = -1 |
| `unk_626C` | 0x626C | [U] InGameInit stores |
| `mMusicTriggerReady` | 0x6270 | (name ours) [U] InGameInit = 1; func_0028D988 sets it on leaving a type 1 / 2 trigger region (type -1), acts on a state-11 trigger only while it is set, and clears it after acting |
| `mMusicRequestPending` | 0x6274 | (name ours) [U] InGameInit stores; PostMusicRequest sets 1 with mMusicRequest, HandleMusicRequest acts while set and clears it (the shift here is -0x94: the preview's PathfinderCanChangeVolume is mPathfinderCanChangeVolume at 0x6280) |
| `mMusicRequest` | 0x6278 | (name ours) [U] PostMusicRequest posts the request code (its event's mData1), HandleMusicRequest carries it out (0 peak theme, 2 location song, 4 stop, else event 36 / 0). Not the preview's SetTransportTrack field: that is mTransportTrack, shift -0x94 |
| `mRaceMusicOn` | 0x627C | (name ours) [R] ctor 1; [U] InGameLoad = 1; OnFinishEvent clears it when it plays the between-heats track 36; CountdownBeep starts the race music only when set; CountdownGateDrop sets it (music state 37) when clear; HandleMusicEvent sets it on transport start, tests it on transport end |
| `mPathfinderCanChangeVolume` | 0x6280 | [P] PathfinderCanChangeVolume__9cSSXAudio (preview 0x6314; pathxSND_setVolume = preview 0x281170); retail accessor 0x2BADA0 (lw); [U] the Pathfinder volume callback applies a volume only when set |
| `mTransportTrack` | 0x6284 | [P] SetTransportTrack__9cSSXAudio13eBELocationID (preview 0x6318: both ctors store 23 there, kMAX_LOCATIONS); [R] ctor 23; [U] SetTransportTrack stores the map screen's location |
| `mMusicRampState` | 0x6288 | (name ours) [U] InGameInit = 0; UpdateMusicRamp starts a volume ramp (mMusicRampCounter = 0) when it is not 2 and sets it to 2 |
| `mMusicRampCounter` | 0x628C | (name ours) [U] UpdateMusicRamp: zeroed when a volume ramp starts (mMusicRampState = 2), then counted up to the tier's 800 / 1000 / 1200 |
| `mFrontEndMusicMode` | 0x6290 | (name ours) [U] SetFrontEndMusicMode switches the front-end music to a mode (0-9) only when it differs from this, then stores it; FrontEndLoad stores 10 (no mode, so the next switch applies); PlayCharSelSong restores it |
| `mReplayMusicStarted` | 0x6294 | (name ours) [R] ctor 0; [U] BeginReplayMusic sets it when the replay starts its own song (none was playing); EndReplayMusic then stops the song; StartLocationMusic loads music in a replay only while set |
| `mReplaySongPlaying` | 0x6298 | (name ours) [R] ctor 0; [U] BeginReplayMusic (replay music) sets it when a song is playing, EndReplayMusic then sets music state 36 and clears it; CountdownGateDrop sets state 37 in a replay when set |
| `mLastMusicState` | 0x629C | (name ours) [U] SetLastMusicState stores its argument (11, 13, 18) and reports whether it changed; ResetLastMusicState resets it to -1 |
| `mMusicEventOwner` | 0x62A0 | (name ours) [U] the AI index (cRider virtual slot 7) of the rider whose music event runs, -1 for none: StartLocationMusic resets it, StartRiderMusicEvent claims it, EndRiderMusicEvent / ReleaseRiderMusicEvent test and release |
| `mLastPlaylistSong` | 0x62A4 | (name ours) [R] ctor -1; [U] StartLocationMusic stores the playlist song it started (MusicSys.mCurrentSongNum); PickRandomSong avoids picking it again |
| `mLoadingLoopHandle` | 0x62A8 | (name ours) [R] ctor -1; [U] the loading-screen loop's voice handle (bank 13, patch 0): StartLoadingLoop starts it, StopLoadingLoop stops it (-1 = none); WorldSound and AttachSound play nothing while it is >= 0 |
| `mSavedSongNum` | 0x62AC | (name ours) [U] PlayCharTune saves MusicSys.mCurrentSongNum before the podium tune; BeginReplayMusic (replay music) restores it |
| `mAudioMode` | 0x62B0 | [O] eSOUNDDEF_MODE; [R] ctor stores its audioMode argument; [U] SetMode stores, Calc3DPos and GetCurrentSoundMode (GetMode) read |
| `mArcadeSFX` | 0x62B4 | [O] (On Tour bool, after mAudioMode); [R] ctor 0; [U] SetArcadeSFX stores it (and sets volume controls 9/10); SetSFXVolume re-applies controls 9/10 only when set |
| `mDJSpeech` | 0x62B8 | (name ours) [R] ctor 0; [U] SetDJSpeech stores 1 (DJ volume control 2 on) or 0; ApplyMusicVolume re-applies control 2 only when set (and the radio mode is not 2); retail accessor GetDJSpeech returns it |
| `mSoundVolume` | 0x62BC | [O]; [U] DuckVolume: entry j curVolume * duck -> duckedVolume, * mMixLevel[j] -> appliedVolume |
| `mCharacterVolume` | 0x636C | (name ours) per-character voice level, indexed Moby .. Deiter: [U] DuckVolume/MixVolume (DuckVolume/UpdateDuck/MixVolume/UpdateMix): mSoundVolume[4].appliedVolume times constants gMobyScaling.. |
| `mDuckLevel` | 0x6394 | [O]; [R] ctor 11 x 1.0f; [U] DuckVolume writes [j] |
| `mDucking` | 0x63C0 | [O] (On Tour bool); [R] ctor 0; [U] DuckVolume sets it when fading |
| `mCurDuck` | 0x63C4 | [O]; [U] DuckVolume stores the mask |
| `mDuckStep` | 0x63C8 | [O]; [U] DuckVolume |
| `mDuckFinalValue` | 0x63CC | [O]; [U] DuckVolume |
| `mDuckCurValue` | 0x63D0 | [O]; [R] ctor 1.0f; [U] DuckVolume |
| `mDuckStream` | 0x63D4 | [O]; [R] ctor 3; [U] Update |
| `mDuckScale` | 0x63D8 | [O]; [R] ctor 1.0f |
| `mStreamIsDucked` | 0x63DC | [O] (On Tour bool); [R] ctor 0; [U] DuckToStream |
| `mDuckedStreamHasStarted` | 0x63E0 | [O] (On Tour bool); [U] Update |
| `mMixLevel` | 0x63E4 | [O]; [R] ctor 11 x 1.0f; [U] DuckVolume, MixVolume |
| `mMixing` | 0x6410 | [O] (On Tour bool); [U] MixIntToFloat, UpdateMix |
| `mMixStep` | 0x6414 | [O]; [U] UpdateMix |
| `mMixFinalValue` | 0x6440 | [O]; placed by order |
| `mLastMix` | 0x646C | [O]; [R] ctor -1; [U] MixVolume |
| `mPreset` | 0x6470 | [O]; [P] GetPreset (preview 0x64DC; retail accessor 0x2BADC0 lw 0x6470); [U] SetPreset, PrevPreset/NextPreset |
| `mAudioUpdateState` | 0x6474 | [O]; [P] GetAudioUpdateState (preview 0x64E4; retail accessor 0x2BADC8); [U] SetAudioUpdateState, Update |
| `mNumAudioMixes` | 0x6478 | [O]; [U] LoadMixes |
| `mAudioMixes` | 0x647C | [O]; [U] LoadMixes fills 25 x 0x28 |
| `mRMSFrameTick` | 0x6864 | [O]; [U] ApplyRMSData |
| `mRMSData` | 0x6868 | [O]; placed by order (0x6868 + 1000 = mRMSSize) |
| `mRMSSize` | 0x6C50 | [O]; [U] ApplyRMSData |
| `mRMSDataFrameRate` | 0x6C54 | [O]; [R] ctor 60 |
| `mValidRMSData` | 0x6C58 | [O] (On Tour bool); [R] ctor 0; [U] ApplyRMSData/CancelRMSData |
| `mLastRMSDuckLevel` | 0x6C5C | [O]; [U] DuckByRMS |
| `mRMSStepFrame` | 0x6C60 | [O]; [R] ctor 1 |
| `mRMSStepValue` | 0x6C64 | [O]; [U] ApplyRMSData/CancelRMSData |
| `mRMSCurValue` | 0x6C68 | [O] |
| `mRMSFinalValue` | 0x6C6C | [O] |
| `mTrackBankLoaded` | 0x6C70 | [O] (On Tour bool[2]); [R] ctor zeroes both; [U] StartTone reads [1] |
| `mTrackBankLoadedSection` | 0x6C78 | [O]; [R] ctor sets both -1 |
| `mpMixQuery` | 0x6C80 | [O]; [U] InGameInit stores, InGameDeInit frees, UpdateAudioWorldPainter queries |
| `mPlayIntroMovieWithDJ` | 0x6C88 | [O] (On Tour bool, the last member); [R] ctor 1; [U] PlayIntroMovieWithDJ |
| `unk_6C8C` | 0x6C8C | no retail access seen (or padding) |

## Constants

| Constant | Evidence |
|---|---|
| `eVolumeControl` | A volume control (the index into cSSXAudio::mSoundVolume, mDuckLevel, mMixLevel). [O] On Tour's enum eVolumeControl, names and values; [U] SetCurrVolume scales 1..10 by gMusicScaling, gDJSpchScaling, gPASpchScaling, gCharSpchScaling, gSFXScaling, gBoardScaling, gCollisionScaling, gAmbientScaling, gArcadeSFXScaling and gArcadeSpeechScaling, sets the library master volume for 0 and the per-character levels for 4. |
| `eUpdateState` | What the audio system updates each frame (cSSXAudio::mAudioUpdateState). [O] On Tour's enum eUpdateState, names and values; [U] FrontEndLoad sets 1, FrontEndPurge / InGameDeInit 0, StartEvent 6, and Update runs the in-game updates only in 6. |
| `kNoDuckStream` | cSSXAudio::mDuckStream with no stream ducking the others (name ours). [R] ctor 3; [U] DuckToStream(3) restores the ducked controls and stores 3, Update watches the stream only while it is not 3. |
| `kFocusLeadingHuman` | GetFocusRider's two special arguments (names ours). [U] -1 picks the local human rider with the best RaceRanking, -2 the first local human; any other value is a viewport. |
| `eSoundPreset` | A sound preset (cSSXAudio::mPreset; names ours, after what SetPreset does with it). [U] 0 sets every control 1..10 to 10/11, 1 silences the speech controls (DJ, PA, Character, ArcadeSFX, ArcadeSpeech), 2 the music, 3 keeps only the effects (SFX, Board, Collision, Ambient), 4 keeps only the music, 5 silences everything; 4 and 5 also turn the arcade sounds off. NextPreset / PrevPreset wrap between 0 and 5. |
| `eGameAudioStates` | What InitSoundLevels sets the level scales for. [O] On Tour's enum eGameAudioStates, names and values; [U] FrontEndLoad passes 0 (all scales 1), InGameLoad 1 (the in-game balance). |
| `eCharGruntLength` | A grunt's length (PlayGrunt's length). [O] On Tour's enum eCharGruntLength, names and values; [U] PlayGrunt picks the character's odd patch for Long and its even one otherwise, and for character kind 14 a random patch of 0-2 for Long, 3-5 for Short and the next of six (mGruntPatchCycle) for any other length. |
| `kANITAG_BindingsOff` | The animation sound tags PlayAniTag handles (names ours, after the call each makes): [U] 80 BindingsOff, 81 BindingsOn, 82 UndoBindings. |
| `eSurfaceProgramType` | Which glide / carve program a surface uses (GetSurfaceProgramType's result). [O] On Tour's enum eSurfaceProgramType, names and values; [U] GlideProgram, AIGlideProgram and CarveProgram run their Hard*, Soft* and Rail* programs for 0, 1 and 2. |
| `eMenuSoundType` | A menu sound cue (MenuSound's argument). [O] On Tour's enum eMenuSoundType, names and values; [U] retail's MenuSound plays the same sound for each front-end cue and its in-game twin (0 / 9 .. 4 / 13), nothing for 5 and 6, and its own sounds for 7, 8, 14 and 15. |
| `kNoMenuSoundID` | MenuSound's sound id for a cue without a sound (name ours). [U] it starts at -1, keeps it for keMenuSoundType_FEScrollText / FESelectText and plays nothing when it is still -1. |
| `eIconType` | A pickup icon (PlayIconSound's kind). [O] On Tour's enum eIconType, names and values; [U] retail plays a sound per kind 0..3 and, for 2, a trick-multiplier line by the icon's multiplier (2, 3, 5 or 10). |
| `eSpeechLanguageBit` | The speech language as a bit (GetSpeechLanguage's result, cSSXAudio::mSpeechLanguage; names ours). [U] OpenSpeechLanguage opens data/audio/french.big for 2, german.big for 4, spanish.big for 8 and english.big otherwise; the speech hooks get it as the request's language bit. |
| `eRadioModeID` | The radio mode (cSSXAudio::mRadioModeID). [O] On Tour's enum eRadioModeID, names and values. [U] SetRadioMode plays the default song map in 0, the radio playlist (mRadioPlayList) in 1 and 3, and the peak ambience in 2 (NeedWPAmbience tests 2); IsMusicRadioMode lets the music system pick songs in 0, 1 and 3. |
| `ePeakBit` | The peak of a race location as GetLocationPeakBit returns it, one bit per peak (names ours). [U] GetLocationPeakBit maps locations 0, 1, 5, 8, 11, 14, 17, 18 to 1, locations 2, 3, 6, 9, 12, 15, 19, 20 to 2, and 4, 7, 10, 13, 16, 21 to 4 (0 for any other id); its callers pick "Peak1" for 1, "Peak2" for 2 and "Peak3" otherwise. StartLocationMusic takes one as its peak argument, or -1 to look it up from the race location. |
| `eMusicRampState` | cSSXAudio::mMusicRampState (names ours). [U] InGameInit stores 0; UpdateMusicRamp starts a volume ramp (mMusicRampCounter = 0) whenever it is not 2 and sets it to 2. |
| `kNoMusicEventOwner` | cSSXAudio::mMusicEventOwner with no owner (name ours). [U] StartLocationMusic and ReleaseRiderMusicEvent store -1; StartRiderMusicEvent lets only the focus rider claim the event then, EndRiderMusicEvent treats it as nobody. |
| `eDuckControls`, `eSoundBank`, `eBoardSound`, `eBoardPatch`, `ePlayEvent`, `eMusicRequest`, `eDJCue`, `kMusicEvent_*`, `kSpeaker_*`, `kRelation_None` | names are ours, after what retail does with each value; the banks after their entries in data/config/banks.inf |
| `AudioTable` | On Tour's struct (0x28) with `TABLE_Scale(AudioTable*, float)` and `TABLE_Scale(int, float)` over `gAudioTables[4]`; retail's `AudioTable_evaluate` and `AudioTable_evaluateByIndex` have the same shapes |
| `tAttachSoundStruct`, `tSoundVolume`, `tAudioMix` | On Tour's, names and offsets; `kModelMesh` and `kKeepLevel` are ours |
