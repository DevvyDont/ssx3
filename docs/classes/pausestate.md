# cPauseState (include/main/pausestate.h): where the names come from

All its data is static; cGame's member PauseState is there only so that the game's constructor starts it.

**Sources.** *[O]* SSX On Tour's debug data: class cPauseState, its four statics, its methods (set, push, pop, isPaused,
isActive) and enum tPauseState. *[P]* the July 2003 preview has `set__11cPauseState11tPauseState`. Retail keeps only `set`
as a function of its own; push, pop and the two questions are inline everywhere.

**Retail has one state more than On Tour.** Its FlagsTable holds 14 words, On Tour's 13. The first 12 are equal word by
word, and On Tour's last (NetworkError, every flag set) is retail's 13, which cGameComm pushes with the online-error overlay. So
retail's 12 is the extra one. Only the opening of the message center pushes it, hence `kPauseState_MessageCenter` (name
ours).

**The flags' names are ours**, from what cGame's frame (src/main/game.inl, src/main/game.cpp) leaves out while each is set:

| Flag | Name | What stands still |
|---|---|---|
| 1 | `kStopAI` | the riders, and what the game means by "paused" |
| 2 | `kStopWorldObjects` | the world's moving objects |
| 4 | `kStopEffects` | the visual effects |
| 8 | `kStopScripts` | the world's scripts |
| 0x10 | `kStopWeather` | the falling snow |
| 0x20 | `kStopGameFlow` | the game-flow state (cGame::updateState) |
