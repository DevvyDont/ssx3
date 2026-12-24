# The rider's controls (src/ai/control/, src/ai/ridercontrol.cpp): where the names come from

A control is what the rider is doing: thirteen classes, one per `eControlState` (cVoidControl does nothing). cRiderHandler
runs the current one once a tick with the command that the player's pad or the computer made for it (ai/controlcmd.h);
`setControlState` goes on to another, through `loseFocus(next)` and `gainFocus(prev)`. Each is a class of its own state
(`c...ControlState`, what a replay frame keeps) that derives virtually from the one cRider behind the handler, so
`mVelocity` in a control is the rider's. What they share is cRider's (ridercontrol.cpp): leaning, crouching and braking,
the boost, the jump, riding backwards.

| Class | State | In cRiderHandler | Size |
|---|---|---|---|
| cCruiseControl | CS_Cruise | 0x1C0 | 0x10 |
| cBoardPressControl | CS_BoardPress | 0x1D0 | 0x20 |
| cPrewindControl | CS_Prewind | 0x1F0 | 0x10 |
| cBumpControl | CS_Bump | 0x200 | 0x10 |
| cNaturalAirControl | CS_NaturalAir | 0x210 | 0x20 |
| cSpinControl | CS_Spin | 0x230 | 0x60 |
| cGateControl | CS_Gate | 0x290 | 0x20 |
| cRailslideControl | CS_Railslide | 0x2B0 | 0x10 |
| cWipeoutControl | CS_Wipeout | 0x2C0 | 0x90 |
| cResetControl | CS_Reset | 0x350 | 0x10 |
| cFinishLineControl | CS_FinishLine | 0x360 | 0x10 |
| cHandplantControl | CS_Handplant | 0x370 | 0x20 |
| cUberGrindControl | CS_UberGrind | 0x390 | 0x10 |
| cVoidControl | CS_Void | 0x3A0 | 0x10 |

**Sources.** *On Tour*: the debug data of SSX On Tour (PSP): the classes, their state bases with every member in order and
the enums of their states, the functions' signatures and locals, and the names of the tuning constants (from the
symbols its code loads). *Preview*: the July 2003 build's vtables name the classes. *Retail*: the constructor of
cRiderHandler and the vtables' offsets place the parts; the values of the constants are retail's.

**Differences from On Tour.** Retail's bools are words. cSpinControlState has no CurrentUberVar, cWipeoutControlState one
BoardPrevPose (On Tour has one for each ski), cCruiseControl no state. `calcVelFromAnim` and `isPastFinishLine` are
functions of their own in On Tour; retail has them written out.

| Name | Evidence |
|---|---|
| the sliders (`Lean`, `Brake`, `Crouch`, `PrewindSpin`, `BoardPressPivot` ...) | On Tour's cRiderState has the same 19 in the same order |
| `cWipeoutControl::isYardsale` | On Tour's inline function; it tests the pose override that a thrown board has |
| `kEventEarlyBail`, `kEventHold`, `kEventLandable`, `kEventLateBail` | On Tour's locals of `isGrabPlaying`, its only numbers there |
| `kFlipAngVelFactor` 2/3, `kSpinEndAbruptness` 0.8, `kAirAdjDampFactor` 10 ... | On Tour's constants at the same place of the same formula |
| `kPopStrengthPerSpeed`, `isRaceOver`, `pickAnim`, `getOutOfAngVel`, `setOutOfAngVel`, `getAbortAng`, `getDesAirAdj`, `kNoGrab`, `kNoGrind` | names ours |

**Compiler.** The files are built with `-fforce-addr` (configure.py): see docs/classes/ridermetrix.md. With it all of them
still match, and the sliders' own methods (`Set`, `RateSlide`, On Tour's cSlider) can be written. One place needs more
than the plain form, and says so: a division in `applyJumpPop` whose store stays out of a delay slot.
