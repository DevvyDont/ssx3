# The camera classes (include/camera/): where the names come from

The files: camera.h, cameraalgorithms.h, cameracontroller.h, cameraalgolist.h, camerajitterer.h, race/*.h. camera/script and
camera/trigger keep their own notes.

**Sources.** *On Tour*: the debug data of SSX On Tour (PSP): every class, member, enum, function and parameter name here,
the locals' names, the tuning constants (`kStoppedDistance_DEFAULT_3` ...) and which argument of which call each of them is
(its unoptimised build). *Preview*: the July 2003 build's asserts give the file names (camera/camera.cpp,
camera/race/racecontroller.cpp, directionchasealgo.cpp, allspinchasealgo.cpp ...) and its vtables most classes. *Retail*: the
code; every number is retail's, On Tour has others.

EA compiled camera/ as one file, all_in_one_camera.cpp. cameraalgorithms.cpp and lazychasealgo.cpp are our cuts of what the
preview calls camera/race/racealgorithms.cpp; the names of racealgorithms.h and camerajitterer.h are guesses.

## Layout

| Class | Size | On Tour | Allocated as |
|---|---|---|---|
| cSimpleCamera / cCamera | 0xA0 / 0x4B0 | 0xA0 / 0x490 | "GameCamera", one a view (cGameViewMan) |
| cCameraController | 0x18 | same | - |
| cManualCameraController, cChaseCameraController | 0x20, 0x44 | same | "Manual / Chase Cam Controller" |
| cCameraAlgoList, its node | 0x8, 0x1C | same | "Algorithm List", "Algorithm List Node" |
| cBasicCameraAlgorithm and its two subclasses | 0x40 | same | "Manual / Editor Cam Algo" |
| cLookAtChaseAlgorithm and most chase cameras | 0x390 | 0x380 | "... Chase Camera Algorithm" |
| Matrix, Direction, SPOKE | 0x3A0 | 0x390 | |
| SUPERPIPE, POST_RACE_1 | 0x3B0 | 0x3A0 | |
| Relative / Spline | 0x3C0 / 0x3D0 | 0x3B0 / 0x3C0 | |
| cCameraJitterer | 0x30 | same | in the script cameras, at +0x74 |

A `bool` is four bytes in this compiler and one in On Tour's. That explains the differences: cLookAtChaseAlgorithm's nine
bools from 0x2D0 on, cChaseSetup's four (0x70 against 0x60), cCamera's five. Up to 0x2CC cLookAtChaseAlgorithm has On Tour's
offsets.

- g++ 2.95 puts the vtable pointer behind the data of the first class with a virtual function: 0x10 in the algorithms, 0x14
  in the controllers, 0x90 in the cameras.
- cCameraTarget is EA's interface; all its functions are pure. Slot 1 is getPosition: it has no virtual destructor, so
  cChaseCameraController deletes the target without one.
- Slots that On Tour has and retail does not: renderDebugInfo.
- cMidLeftChaseAlgorithm's constructor stores CAMERA_ALGORITHM_CHASE_MID_RIGHT, in On Tour too. Left and right were told
  apart by the allocation's name and by the sign of the lateral shift.

## Members nothing reads

LastCameraSwing, JiggleFrameCount, BoostingLastFrame, LastHorizontalMoveLen, LastEnemyPullback, SteerTime, LastSlowVelocity,
LastLookaheadSkew, LastVelLookahead, LastHalfPipeMove, LastHalfPipeDistCorrection and LastRiderPos are set and never used.
On Tour still has the constants of the steps they were for (`kVelLookaheadNormalSmoothness`, `kJiggleTime`, `kEnemyProximity`).

## Retail bugs, kept

- `updateCameraShake`: the secondary set's counters never advance, so it adds nothing.
- `cSUPERPIPEChaseAlgorithm::update`: the replacement for a look under 1 cm long is worked out and thrown away.
- `cSimpleCamera`: the start quaternion is (0, 1, 0, 1), as if the scalar came first; the first update replaces it.
- `cCamera::invalidateSafePosition` and `onRestart` reset only the first view's safe position.
- `AirborneLastFrame` is never set by the constructor or `snap`. A camera made while the rider is in the air (a replay's
  cut) reads what its heap block held, and builds the jump's curves or not by that. The flags are `bool32`, so the PC's
  class has the PS2's size and offsets and finds the same leftovers.

## The compiler

camera, cameraalgorithms, race/racealgorithms and race/allspinchasealgo are built with `-fforce-addr` (configure.py). Without
it these had to be written around: the PID filter's update and reset inline in setupCamDirection and snap, the quaternion
helpers on a member, the choice between two float parameters by reference in updateFollowDistance (once a FAKEMATCH), a
cDEFAULT_3ChaseAlgorithm on the stack in setupCamWithPosAndTarget. No function of the four files matches only without it.

What is left of it: `moveBy` and `inverse` in camera/cameramath.h, and the few calls of vu0.h's functions with a suffix. The
plain operators compile to an instruction more or less in those places.

## Credits

First matched in peak3project's fork (github.com/peak3project/ssx3):
cSimpleCamera_setupCamWithPosAndTarget, InitCamShakeValuesTable, cCamera_applyCameraShake,
cRiderCameraTarget_getLandingAngle; cLookAtChaseAlgorithm's updateCamTargetLate, updateLateralShift, updateDropWithSpeed,
updateViewCam, updateRailCam, updateCameraShake, setupInitialCamDir, calcPitchHeading, snap and verify;
cSplineCamAlgorithm_update; cIdleChaseAlgorithm's, cSPOKEChaseAlgorithm's and cLazyChaseAlgorithm's update and snap;
cSPOKEChaseAlgorithm_getDesiredPosition; cSUPERPIPEChaseAlgorithm's update and getIdealTargetPos;
cChaseCameraController_createChaseAlgorithmBlend.

First matched in candidtheartist's fork (github.com/candidtheartist/ssx3): cLookAtChaseAlgorithm's constructor.
