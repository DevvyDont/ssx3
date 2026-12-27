# cSSXApp (include/main/ssxapp.h): where the names and the types come from

The application object; there is one, and the global SSXApp points at it. It derives from cAppMan (*[O]* its base at
offset 0; *[R]* its constructor calls cAppMan's first); its vptr is cAppMan's, at 0x5C.

**Sources.** Members are EA's, from On Tour's debug data (class cSSXApp), at retail's offsets by: *[P]* the July 2003
preview's inline accessors (getBE is a load from 0x54, getFELocale from 0x68, Inputs 0x80, InputMaps 0x88,
getGameManager 0x90, getUserName 0x94, getNetMan 0xA0, GetFEAsyncManager 0xC4; retail moved them by 0x24 up to FELocale
and by 0x30 from InputPads to NetMan); *[R]* retail's constructor and cSSXApp::init, which store each part with the name
of its allocation; *[U]* how retail code uses the member. On Tour's class has three more members before Game and an input
for each player (getNumInputs is 2 in SSX 3).

The big files: *[R]* the constructor clears them, *[U]* initload opens the named file into each (FILESYS_addbigsync), purge
closes them.

| Offset | Member | Evidence |
|---|---|---|
| 0x060 | `UseRealFE` | [R] set to 1 by the constructor |
| 0x064 | `ShowHUD` | [R] set to 1 by the constructor |
| 0x068 | `EnableAudioTool` | [O] cSSXApp::EnableAudioTool (bool), the first of the three members On Tour has between ShowHUD and AutoLobby; [R] zeroed by the constructor with the next two, right after AutoLobby (as On Tour's) |
| 0x06C | `EnableScreenShot` | [O] cSSXApp::EnableScreenShot (see EnableAudioTool); [R] zeroed |
| 0x070 | `EnableSpeechEvents` | [O] cSSXApp::EnableSpeechEvents (see EnableAudioTool); [R] zeroed |
| 0x074 | `AutoLobby` | [R] zeroed by the constructor |
| 0x078 | `BE` | [P] getBE; [U] passed to cBE_getInterface |
| 0x07C | `RealFE` | [P] getRealFE; [U] +0xB0 is cFE::mRiderManager (as in On Tour) |
| 0x080 | `DebugFE` | [P] getDebugFE |
| 0x084 | `Game` | [P] getGame; [U] passed to cGame_exit, cGame::partialRestart |
| 0x088 | `Fonts` | [U] stored into cUIEngine::mpFontInterface (+0x8) |
| 0x08C | `FELocale` | [P] getFELocale; [U] passed to util/locale's functions |
| 0x090 | `AnimDataBase` | On Tour member order (between FELocale and ConsoleConfig) |
| 0x094 | `GameAnimMap` | On Tour member order |
| 0x098 | `ConfMan` | On Tour member order |
| 0x09C | `ConsoleConfig` | [R] init stores cConsoleConfig::construct() |
| 0x0A0 | `LoadIconTextureID` | [R] init loads the "loadicon" texture into it |
| 0x0A4 | `LoadIndicator` | [R] init: new ("LoadIndicator") |
| 0x0A8 | `InputPads` | [R] init: one 0x2A4-byte "InputPad" per player |
| 0x0B0 | `Inputs` | [P] getInput(i) |
| 0x0B8 | `InputMaps` | [P] getInputMap(i) |
| 0x0C0 | `GameModeMan` | [P] getGameManager; [R] init stores cGameModeMan::getGM() |
| 0x0C4 | `UserName` | [P] getUserName: a cBXString (4 bytes: its text pointer) |
| 0x0C8 | `Password` | [P] getPassword: a cBXString |
| 0x0CC | `CommandLineTrack` | On Tour member order: a cBXString (the ctor sets all three) |
| 0x0D0 | `NetMan` | [P] getNetMan |
| 0x0D4 | `mAudioBigFile` | [O]; [U] "data/audio/audio.big" (when present) |
| 0x0D8 | `mMusicBigFile` | [O]; [U] "data/audio/music.big" (when present) |
| 0x0DC | `mMusic2BigFile` | [O]; [U] "data/audio/music2.big" (when present) |
| 0x0E0 | `mSpeechBigFile` | [O]; [U] "data/audio/speech.big" (when present) |
| 0x0E4 | `mScriptDataBigFile` | [O]; [U] "data/scripts/scdat.big" |
| 0x0E8 | `mModelBigFile` | [O]; [U] "data/char/mdlps2.big" |
| 0x0EC | `mTextureBigFile` | [U] the cSSXApp_textureBigFileTable list: "data/char/mobytxp.big" .. "viggotxp.big" (ten riders), then "othertxp.big" = [O] On Tour's mTextureBigFileOthers |
| 0x118 | `mRewardsBigFile` | [O]; [U] "data/char/rwrdps2.big" |
| 0x11C | `mFEAsyncManager` | [P] GetFEAsyncManager; [R] init: new ("FEAsyncManager") |
