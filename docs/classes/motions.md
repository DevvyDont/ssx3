# The motions (include/ai/motion/): where the names come from

cGroundMotion, cAirMotion, cWipeoutMotion, cStaticMotion, cRailslideMotion and cHandplantMotion are the first six parts
of cRiderHandler, one per `eMotionState`. Each is a class of its own state (`c...MotionState`, what a replay frame keeps)
that derives virtually from the one cRider behind the handler, so `mVelocity` in a motion is the rider's.

| Class | In cRiderHandler | Size | Retail's code | File |
|---|---|---|---|---|
| cGroundMotion | 0x000 | 0x20 | 0x13C650-0x13F8B8 | groundmotion.cpp |
| cAirMotion | 0x020 | 0x10 | 0x1399E0-0x13AD20 | airmotion.cpp |
| cWipeoutMotion | 0x030 | 0x70 | 0x136958-0x138B48 | wipeoutmotion.cpp |
| cStaticMotion | 0x0A0 | 0x10 | 0x136958 | wipeoutmotion.cpp |
| cRailslideMotion | 0x0B0 | 0x60 | 0x13AD20-0x13C650 | railslidemotion.cpp |
| cHandplantMotion | 0x110 | 0xB0 | 0x138B48-0x1399E0 | handplantmotion.cpp |

**Sources.** *On Tour*: the debug data of SSX On Tour (PSP): the classes, their state bases with every member in order, the
functions' signatures and locals, and the tuning constants' names. *Preview*: the July 2003 build's asserts name the files
except handplantmotion; its vtables name the classes; its accessors `getWipeoutMotionState`, `getRiderAngVel`,
`getBoardSphereTree` and `getBoardBoundBox` place those members. *Retail*: the constructor of cRiderHandler and the
vtables' offsets place the parts; the values of the constants are retail's.

**Differences from On Tour.** Retail's bools are words. The thrown board is cRider's own pose
(`mRootPoseOverridePos` / `Rot`, On Tour's BoardOrientation) and cWipeoutMotion's members; On Tour has cYardsaleItem, whose
`stepMotion` and `resolveMotion` are retail's `stepThrownBoard` and `resolveThrownBoard`. Three attributes are read and
not used in retail (`getSlipForce`, `getDigForce`, `getBoostForce`); On Tour scales by them.

| Name | Evidence |
|---|---|
| cRider's sliders (`Lean`, `TiltBwd`, `Brake`, `Crouch`, `KneeOffset` ...) | On Tour's cRiderState has 19 in the same order; the code here uses eight of them for just that |
| `cRiderState::DigForce` | between AirBounceyFactor and InTunnel in On Tour; there too `step` stores the slip force in it |
| `kOnRailUberGrindMask` | On Tour's local of `cRailslideMotion::resolve`, four words there too |
| `kBoardSphereRadii`, `kWipeoutGravity`, `getPosedUp`, `scaleAtLeast`, `slideToZero` | names ours |
| `kHardRailBalFactor` on `m_iFlags & 4` | On Tour's code tests the flag and multiplies by that constant |

**Compiler.** The five files are built with `-fforce-addr` (configure.py). Inline functions that take a pointer into an
object, such as `cSlider::RateSlide` and `cfmGraphEval`, are what needs it: without the flag the address is computed first,
in retail it is not. 14 of the 60 functions match in this form only with it. Where a value's lower limit is written twice (`x * k < lo ? lo : x * k`), EA had a macro.
