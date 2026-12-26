# The riders' effects: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/visualfx/boardwakefx.h)

cWakeParams: a board wake's smoothed riding parameters (the ground frame, speed and alpha the wake ribbon is built
with), embedded in cBoardWakeFX at +0x60 (its ribbon colour follows at +0xA0). cBoardWakeFX::update blends it towards
the current ground normal / side / forward vectors and the surface's wake strength and grip each frame;
cBoardWakeFX::fillCurrentSeg builds the newest ribbon points from it; cBoardWakeFX::reset clears it
(cWakeParams::Clear, the class's only out-of-line method).
EA's source: d:/ssx/code/source/visualfx/boardwakefx.cpp (July 2003 preview assert strings; On Tour compiles
cWakeParams::Clear in visualfx/all_in_one_visualfx.cpp). Retail: unit visualfx/dynamicsprayfx (0x002DE368 Clear).
(cBoardWakeFX itself, a cRider-derived class with a virtual base, is laid out in ai/riderhandler.h.)

Size 0x40: *[U]* cBoardWakeFX's views place it at +0x60 and the next member (the wake colour) at +0xA0; Clear writes
0x0-0x34; t4Vector alignment rounds the three floats up to 0x40. On Tour: 0x40, same offsets.
No base class, no vtable.

A FLAT layout, like main/game.h. Evidence tags:
  *[R]* none (it is a member, never allocated; Clear is its only method);
  *[P]* none;
  *[U]* how retail code uses the field (cWakeParams::Clear; cBoardWakeFX::update and cBoardWakeFX::fillCurrentSeg at
      cBoardWakeFX + 0x60 + offset);
  *[O]* SSX On Tour's DWARF (class cWakeParams 0x40: mUp, mSide, mForward, mSpeed, mAlpha, mVeryTightTurn).

## Member by member

### `cWakeParams`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `mUp` | *[O]*; *[U]* Clear = t4vect_Zero; update blends it 0.8 / 0.2 towards the ground normal (wake +0x60); fillCurrentSeg scales the ribbon rows by it |
| 0x10 | `mSide` | *[O]*; *[U]* Clear = 0; update blends towards the side vector (wake +0x70); fillCurrentSeg bends the rows with it |
| 0x20 | `mForward` | *[O]*; *[U]* Clear = 0; update blends towards the forward vector (wake +0x80); fillCurrentSeg: segment direction = 0.85 * (velocity - mForward * \|velocity\|) |
| 0x30 | `mSpeed` | *[O]*; *[U]* Clear 0 (sw $0); update 0.8 / 0.2 blend of the surface's wake strength (wake +0x90); fillCurrentSeg scales the row width by it |
| 0x34 | `mAlpha` | *[O]*; *[U]* Clear 0 (sw $0); update 0.7 / 0.3 blend of the surface grip (wake +0x94), passed as the segment width; fillCurrentSeg alpha = mAlpha * 128 |
| 0x38 | `mVeryTightTurn` | *[O]*; no retail access found (Clear leaves it; the views pad it) |

## `eCheatState`

m_state values (names ours). *[U]* cCheatFX::updateState: the reset state 0 counts the code's inputs, a wrong count
drops to -1 (a handplant input starts over), kCheatCodeSteps right counts reach 1; cCheatFX::update turns on
eUS_UltraUber with full boost while it is 1.

## `tCheatState`

The code's length (name ours). *[O]* On Tour's cCheatFX::m_cheatStateEnterCounts[9]; *[U]* updateState turns the
cheat on when m_index reaches it.

## `tBoardWakeVertex`

One board-wake ribbon vertex (On Tour struct tBoardWakeVertex, 0x20: a, r, g, b bytes, u, v, p). Retail's is 0x30 and
laid out like tBxVertex (render/2drender.h): *[U]* cPS2GraphicsMan::sendWakeRibbon (under cPS2GraphicsMan::RenderBoardWake) copies each
one into the VIF packet as a tBxVertex; *[R]* cBoardWakeFX_cBoardWakeFX allocates one block of 160 (5 rows x 32).

## `tWakeLine`

cBoardWakeFX (cRiderHandler + 0x3B0, 0xC0 bytes): FX part; ctor cBoardWakeFX_cBoardWakeFX (in charge: cRider at this
+ 0xC0); vtable cBoardWakeFX$6cRider cBoardWakeFX_cRider_vtbl.
Members: *[O]* On Tour's cBoardWakeFX (same order; retail has 5 vertex rows where On Tour has 4, so mWakeVerts and
mPreCalculatedGravityMultiplier have 5 entries and the members after them sit 8 bytes higher until mLastWakePos;
retail has no mWorldOffset). *[P]* the preview's IsWakeActive / GetChunkySprayVelocity and its asserts
"mWakeLineSegs %d kMaxWakeLineSegs %d" / "mWakeMaxNumLines %d kMaxWakeNumLines %d" (d:/ssx/code/source/visualfx/
boardwakefx.cpp). *[U]* cBoardWakeFX::reset, cBoardWakeFX::update, cBoardWakeFX::fillCurrentSeg,
cBoardWakeFX::createSeg.
One wake line of cBoardWakeFX (On Tour struct tWakeLine, 0x60 with mVel[4]; retail 0x70 with five rows, like
mWakeVerts[5]). *[R]* cBoardWakeFX_cBoardWakeFX: operator new[](32 x 0x70, "WakeLines_cBoardWakeFX"); *[P]* the preview's
GetChunkySprayVelocity__12cBoardWakeFX steps mWakeLines by 0x70 and returns mVel[mWakeLineSegs - 1] (retail
cBoardWakeFX::GetChunkySprayVelocity); *[U]* cBoardWakeFX::fillCurrentSeg fills one, cBoardWakeFX::update ages and drifts them.

## `cBoardWakeFX`

0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
     *[R]* cBoardWakeFX_cBoardWakeFX

## `cBoardWakeFX`

The most lines (kMaxWakeNumLines, *[P]* an assert's), and vertices a line (kMaxWakeLineSegs, *[P]*).

## `cBoardSparkFX`

cBoardSparkFX (cRiderHandler + 0x470, 0xB0 bytes): FX part; ctor cBoardSparkFX_cBoardSparkFX (in charge: cRider at
this + 0xB0); vtable cBoardSparkFX$6cRider cBoardSparkFX_cRider_vtbl.
Members: *[O]* On Tour's cBoardSparkFX (same order and, up to mSparkEmitter, the same offsets; retail keeps the three
flash sprites as 3 positions + 3 sizes instead of On Tour's tSpriteBasic mFlashSprites[3], its bools are words and
its sDrawState is 0x14 bytes). *[R]* the ctor's allocation tags ("mEmitter", "mEmitterData" are the member names).
*[U]* the unit's views (cBoardSparkFX::reset, cBoardSparkFX::update, cBoardSparkFX::render).

## `cBoardSparkFX`

0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
     *[R]* cBoardSparkFX_cBoardSparkFX

## `cBoardTrailFX`

cBoardTrailFX (cRiderHandler + 0x520, 0xF0 bytes): FX part; ctor cBoardTrailFX_initialize (in charge: cRider at this
+ 0xF0); vtable cBoardTrailFX$6cRider cBoardTrailFX_cRider_vtbl.
Members: On Tour class cBoardTrailFX (0x110) in the same order. Retail has the virtual-base pointer first (so the
first four members sit 4 bytes later) and lacks On Tour's m_L2WOffset and the three index-buffer pointer pairs
(0x24 bytes), so from CurSliceCap on every member sits 0x20 bytes before On Tour's. Placed by *[U]*
cBoardTrailFX::reset (State = 2 eBTSNormal, BufLen / BufHead / CurAlpha / CurDepth / CurHeight / LightSide = 0,
LastCen = t4vect_Origin, LastVel / LastSide = t4vect_Zero, Left/RightRandWidth = 1.0, DelaySampling = 0),
cBoardTrailFX_initialize (CurSliceCap = 0, SliceCaps[] = -1, BufVerts[0..5] = new [324] "BoardTrailVertices"),
cBoardTrailFX::update and cBoardTrailFX::shouldSample (the views sBoardTrailFXView, sBTrail_8938, sBTrail_86F0).

## `cBoardTrailFX`

0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
     *[R]* cBoardTrailFX_initialize

## `cBoardTrailFX`

The strips along the trail, from the left edge of the track to the right one (names ours), and their length in
points (*[P]* kTrailNumSeg, an assert's).

## `eBoardTrailState`

State values. *[O]* On Tour's enum eBoardTrailState, names and values; *[U]* update closes the trail into eBTSInAir,
restarts it in eBTSLand (shouldSample then samples at once) and runs it in eBTSNormal.

## `tSpeedBoostTrailSeg`

cSpeedBoostFX (cRiderHandler + 0x610, 0x3B0 bytes): FX part; ctor cSpeedBoostFX_cSpeedBoostFX (in charge: cRider at
this + 0x3B0); vtable cSpeedBoostFX$6cRider cSpeedBoostFX_cRider_vtbl.
On Tour's tSpeedBoostTrailSeg (0x30 there: t4Vector ends); retail 0x1C: *[U]* cSpeedBoostFX::UpdateSpeedBoostTrail
stores the two ends as 3-float values (t3Vector) at +0x4 / +0x10, the ctor's 30-entry loop strides 0x1C.

## `cSpeedBoostFX`

Members: *[O]* On Tour's cSpeedBoostFX (same order; On Tour has no vbptr, so the members up to
mSpeedBoostTrailCurrentLength sit 4 bytes higher in retail; tSpeedBoostTrailSeg is 0x1C here). *[U]*
cSpeedBoostFX::reset, cSpeedBoostFX::update, cSpeedBoostFX::UpdateSpeedBoostTrail, cSpeedBoostFX::render.

## `cSpeedBoostFX`

0x000: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
     *[R]* cSpeedBoostFX_cSpeedBoostFX

## `cSpeedBoostFX`

mSpeedBoostTrail's length (name ours). *[R]* the ctor's 30-entry placement loop; *[U]* UpdateSpeedBoostTrail wraps
mSpeedBoostTrailCurrentSeg at it and stops adding segments there.

## `cTrickBoostFX`

cTrickBoostFX (cRiderHandler + 0x9C0, 0x110 bytes): FX part; ctor cTrickBoostFX_cTrickBoostFX (in charge: cRider at this + 0x110);
vtable cTrickBoostFX$6cRider cTrickBoostFX_cRider_vtbl.
Members: *[O]* On Tour's cTrickBoostFX (same order; no vbptr there, so retail's members sit 4 bytes higher, and 0x10
higher from the 16-aligned mPositionBuffer on). *[U]* cTrickBoostFX::reset and the views of cTrickBoostFX::update /
cTrickBoostFX::render (sTrail_2EADD0).

## `cTrickBoostFX`

0x000: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
     *[R]* cTrickBoostFX_cTrickBoostFX

## `cAirStreamerFX`

Members: *[O]* On Tour's cAirStreamerFX (0x14 there, no vbptr: every member sits 4 bytes higher in retail). *[U]*
cAirStreamerFX::reset and the views of cAirStreamerFX::update / cAirStreamerFX::render (sTrail_EF6D0 / sTrail_EF950).

## `cAirStreamerFX`

0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
     *[R]* cAirStreamerFX_cAirStreamerFX

## `tAngerSign`

What a computer rider's anger sign shows to one player (names ours; *[R]* cAngerFX::update, cAngerFX::render).

## `cAngerFX`

0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
     *[R]* cAngerFX_cAngerFX

## `cPlayerIndicatorFX`

0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
     *[R]* cPlayerIndicatorFX_cPlayerIndicatorFX

## `cDynamicSprayFX`

0x000: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
     *[R]* cDynamicSprayFX_cDynamicSprayFX

## `cPunchFX`

0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
     *[R]* cPunchFX_cPunchFX

## `cCheatFX`

cCheatFX (cRiderHandler + 0xD20, 0x10 bytes): FX part, new in retail (no preview vtable); *[O]* On Tour's last
cRiderHandler base. ctor cCheatFX::cCheatFX (in charge: cRider at this + 0x10), vtables cCheatFX_cScriptObject_vtbl/cCheatFX_cRider_vtbl.

## `cCheatFX`

0x00: the virtual-base pointer to the shared cRider (g++ 2.95's _vb$6cRider);
     *[R]* cCheatFX::cCheatFX

## `eCheatInput`

setCheatInput's inputs and the m_misc bits they set (names ours). *[U]* the callers: cRider::setupBoostWarp sends
0 on a boost press, cRider::checkForPrewind 1 on a jump press, cRider::checkHandplantCollisions 2.

## Member by member

### `tCheatState`

| Offset | Member | Evidence |
|---|---|---|
| 0x0 | `m_state` | *[O]* eCheatState; *[U]* lb/sb (cCheatFX::update, cCheatFX::updateState) |
| 0x1 | `m_index` | *[O]* char; *[U]* lbu/sb, compared unsigned with kCheatCodeSteps (cCheatFX::updateState) |
| 0x2 | `m_count` | *[O]*; *[U]* lb/lbu/sb |
| 0x3 | `m_misc` | *[O]* char; *[U]* lbu/sb only (cCheatFX::setCheatInput, cCheatFX::clearInput, cCheatFX::getInput, cCheatFX::update's srl) |

### `tBoardWakeVertex`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `u` | *[O]*; *[U]* createSeg: the wake length * 0.5 wrapped into -32..32; reset 0 |
| 0x04 | `v` | *[O]*; *[U]* reset: the row's height factor (0.99 - row * 0.98 / (rows - 1)) |
| 0x08 | `one` | (name as tBxVertex::one) *[U]* reset 1.0 (the Q coordinate) |
| 0x0C | `w` | (name ours; tBxVertex::pad) *[U]* reset 0 (the texture qword's 4th word) |
| 0x10 | `r` | *[O]*; *[U]* createSeg: the ground colour's R * 128 |
| 0x14 | `g` | *[O]*; *[U]* createSeg: G * 128 |
| 0x18 | `b` | *[O]*; *[U]* createSeg: B * 128 |
| 0x1C | `a` | *[O]*; *[U]* fillCurrentSeg: the wake parameters' alpha * 128 |
| 0x20 | `p` | *[O]*; *[U]* fillCurrentSeg sets the head entry's position; update drifts it |

### `tWakeLine`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `mVel` | *[O]* mVel[4] (retail 5 rows); *[P]* GetChunkySprayVelocity returns row mWakeLineSegs - 1; *[U]* fillCurrentSeg: row i = (side * t * t * 0.75 + up * t) * the wake speed |
| 0x50 | `mAngleCorrection` | *[O]* (On Tour 0x40, after mVel); *[U]* fillCurrentSeg: 0.85 * (mVelocity - forward * \|mVelocity\|); update drifts the line by it, fading with age |
| 0x60 | `mExtraInitalVelocityFactor` | *[O]* (EA's spelling; On Tour 0x50); *[U]* fillCurrentSeg stores its last argument (*[O]* fillCurrentSeg(..., float extraInitialVelocity)); update scales a young line's growth by it |
| 0x64 | `mAge` | *[O]* (On Tour 0x54); *[U]* fillCurrentSeg zeroes it; update adds 1/60 a frame and drops the line once it passes mWakeLife |

### `cBoardWakeFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `mNumWakeLines` | *[O]*; *[P]* IsWakeActive (preview lw 0x4, > 0); *[U]* reset 0, createSeg counts it up to mWakeMaxNumLines, update cuts it at the first dead line |
| 0x08 | `mCurrentWakeLine` | *[O]*; *[P]* GetChunkySprayVelocity (preview lw 0x8, x 0x70); *[U]* reset 0, createSeg moves it back one place in the ring, update walks from it |
| 0x0C | `mWakeLines` | *[O]*; *[P]* GetChunkySprayVelocity (preview lw 0xC); *[R]* ctor operator new[](32 x 0x70, "WakeLines_cBoardWakeFX"); dtor frees it |
| 0x10 | `mWakeVerts` | *[O]* (On Tour [4]); *[R]* ctor: one "WakeVerts_cBoardWakeFX" block of 160 x 0x30, row i = row 0 + i * 32; dtor frees row 0; *[U]* reset, update |
| 0x24 | `mPreCalculatedGravityMultiplier` | *[O]* (On Tour [4] at 0x20); *[U]* reset: row i = i / (mWakeLineSegs - 1) * -25; update adds row j's to its points' z each frame |
| 0x38 | `mWakeRandomnessSeed` | *[O]* (On Tour 0x30); *[U]* reset 0; createSeg advances it by 1/30 (wraps at 4); fillCurrentSeg feeds it to perlinNoise |
| 0x3C | `mWasSpraying` | *[O]* bool (On Tour 0x34; a word in retail); *[U]* reset 0; update sets 1 when a wake starts, 0 when it ends |
| 0x40 | `mWakeLength` | *[O]* (On Tour 0x38); *[U]* reset / update (wake start) 0; createSeg gives the new segment u = mWakeLength * 0.5, then increments it |
| 0x50 | `mLastWakePos` | *[O]* (On Tour 0x40; retail drops On Tour's mWorldOffset); *[U]* update: the wake start / last createSeg position (a new segment every 50 units) |
| 0x60 | `mWakeParams` | *[O]*; *[U]* reset cWakeParams::Clear (this + 0x60); update blends it; fillCurrentSeg builds the ribbon from it (visualfx/boardwakefx.h) |
| 0xA0 | `mGroundColour` | *[O]*; *[U]* reset white; createSeg the surface colour doubled, clamped |
| 0xB0 | `mLeanPositive` | *[O]* bool (a word in retail); *[U]* update: = (0 < lean) when the wake starts; the wake stops when the lean changes side |
| 0xB4 | `mWakeLineSegs` | *[O]*; *[P]* assert "mWakeLineSegs %d kMaxWakeLineSegs %d" and GetChunkySprayVelocity (lw 0xB4); *[R]* ctor -1; *[U]* reset 5 (a rider with a view) / 4: the rows used |
| 0xB8 | `mWakeMaxNumLines` | *[O]*; *[P]* assert "mWakeMaxNumLines %d kMaxWakeNumLines %d"; *[U]* reset 32 / 22; update / createSeg: the ring size |
| 0xBC | `mWakeLife` | *[O]*; *[U]* reset 1.25f / 0.8f; update drops lines older than it |

### `cBoardSparkFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x10 | `mFlashBasePosition` | *[O]*; *[U]* reset t4vect_Origin; update = board position + velocity * 0.01, the flash sprites are scattered +-4 around it |
| 0x20 | `mEmitter` | *[O]*; *[R]* ctor cDynamicColourEmitter::cDynamicColourEmitter(cMemMan_alloc( 0x210, "mEmitter")); *[U]* update (cDynamicColourEmitter_update), render |
| 0x24 | `mEmitterData` | *[O]*; *[R]* cMemMan_alloc(0xD8, "mEmitterData"), filled by the ctor; *[U]* update hands it to mEmitter's setupEmitter (vtable slot 3) |
| 0x28 | `mSparkEmitter` | *[O]*; *[R]* tParticleEmitter::tParticleEmitter(cMemMan_alloc(0x150, "Board Spark Emitter")); *[U]* update steps / colours it; render draws it (graphics vtable slot 82) |
| 0x30 | `mFlashPos` | (name ours) *[U]* the flash sprites' positions (update / render) |
| 0x60 | `mFlashSize` | (name ours) *[U]* and their sizes; no EA name: On Tour's tSpriteBasic mFlashSprites[3] (pos, size, color) is laid out differently |
| 0x6C | `mSetupEmitters` | *[O]* bool (a word in retail); *[R]* ctor 1; *[U]* update: when set, re-runs mEmitter's setupEmitter with mEmitterData |
| 0x70 | `mRenderSparks` | *[O]* bool (word); *[U]* reset 0; update sets it on a glowing surface above ~278 speed; render draws mSparkEmitter with mSparkDrawState |
| 0x74 | `mRenderSparkFlash` | *[O]* bool (word); *[U]* reset 0; update sets it while rail sliding; render draws the 3 flash sprites with mSparkFlashDrawState |
| 0x78 | `mRenderChunks` | *[O]* bool (word); *[U]* reset 0; update: throw grit through mEmitter |
| 0x7C | `mSparkDrawState` | *[O]*; *[U]* reset: sDrawState_s_defaultDrawState + additive bits, effect texture 22; render pushes it |
| 0x90 | `mSparkFlashDrawState` | *[O]*; *[U]* reset (the second state, word 0 \|= 0xC); render pushes it |

### `cBoardTrailFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `LeftRandWidth` | *[O]* (0x00); *[U]* reset 1.0; update: 1 + random spread, scales the inner edge |
| 0x08 | `RightRandWidth` | *[O]* (0x04); *[U]* reset 1.0; update: the same for the outer edge |
| 0x0C | `BufId` | *[O]* (0x08); *[U]* update flips it (1 - BufId) |
| 0x10 | `BufVerts` | *[O]* (0x0C; On Tour tColourUVVertex*, the PSP vertex); *[R]* initialize: new tBxVertex[324] each ("BoardTrailVertices", 0x30 bytes with the empty construction loop); *[U]* reset rewrites u / v / one of 54 per strip |
| 0x28 | `CurSliceCap` | *[O]* (0x48); *[R]* initialize 0 |
| 0x2C | `SliceCaps` | *[O]* (0x4C); *[R]* initialize fills -1 (from the last) |
| 0x8C | `BufHead` | *[O]* (0xAC); *[U]* reset 0; update: the ring-buffer head |
| 0x90 | `BufLen` | *[O]* (0xB0); *[U]* reset 0; update counts up to the segment count |
| 0x94 | `State` | *[O]* eBoardTrailState (0xB4): 0 eBTSInAir, 1 eBTSLand, 2 eBTSNormal; *[U]* reset 2; update / shouldSample test 0 and 1 |
| 0x98 | `CurAlpha` | *[O]* (0xB8); *[U]* reset 0 |
| 0x9C | `CurDepth` | *[O]* (0xBC); *[U]* reset 0; update: CurHeight = a - CurDepth * b |
| 0xA0 | `CurHeight` | *[O]* (0xC0); *[U]* reset 0; update scales the rider's up vector by it |
| 0xA4 | `LightSide` | *[O]* (0xC4); *[U]* reset 0 |
| 0xB0 | `LastCen` | *[O]* (0xD0); *[U]* reset t4vect_Origin; shouldSample: distance from it |
| 0xC0 | `LastVel` | *[O]* (0xE0); *[U]* reset t4vect_Zero; update: the last direction |
| 0xD0 | `LastSide` | *[O]* (0xF0); *[U]* reset t4vect_Zero; update: the last side vector |
| 0xE0 | `DelaySampling` | *[O]* (0x100); *[U]* reset 0; shouldSample counts it down, sets 2 on landing |

### `cSpeedBoostFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x004 | `mTrailLength` | *[O]* (On Tour 0x0); *[U]* update: (boost * 400 + 400) * speed / 3333, else * 0.95; UpdateSpeedBoostTrail trims the trail to it |
| 0x008 | `mAlpha` | *[O]*; *[U]* reset 0; update 1.0 while boosting, else * 0.95; render |
| 0x00C | `mWidth` | *[O]*; *[U]* reset 0; update boost * 9 + 6 (50 at uber level 11), else * 0.95; render |
| 0x010 | `mVOffset` | *[O]*; *[U]* reset 0; update scrolls it with the speed (wraps 0..1); render: the texture v |
| 0x014 | `mSpeedBoostTrailNumSegs` | *[O]*; *[U]* reset 0; UpdateSpeedBoostTrail counts up to 30; update clears it on landing |
| 0x018 | `mSpeedBoostTrailCurrentLength` | *[O]*; *[U]* reset 0; UpdateSpeedBoostTrail: the summed mLength |
| 0x020 | `mSpeedBoostTrailLastPos` | *[O]*; *[U]* UpdateSpeedBoostTrail: the previous sample's position |
| 0x030 | `mSpeedBoostTrailCurrentSeg` | *[O]*; *[U]* reset 0; UpdateSpeedBoostTrail: the ring head (mod 30) |
| 0x040 | `mLastSide` | *[O]*; *[U]* reset (1, 0, 0, 1); UpdateSpeedBoostTrail keeps the side axis facing it and stores it back |
| 0x050 | `mSpeedBoostTrail` | *[O]*; *[R]* ctor's 30-entry placement loop; *[U]* UpdateSpeedBoostTrail |
| 0x398 | `mCurrentTexture` | *[O]*; *[U]* reset 57; update 57..61 by the uber level / boost |
| 0x39C | `mStreamBufHead` | *[O]*; *[U]* reset 0; update: the streamer ring head (mod 20) |
| 0x3A0 | `mStreamBufLen` | *[O]*; *[U]* reset 0; update counts up to mMaxStreamerSegments while boosting, clears it on landing |
| 0x3A4 | `mMaxStreamerSegments` | *[O]*; *[U]* reset 20 for a rider with a view, else 18 |
| 0x3A8 | `mWasInAir` | *[O]* bool (a word in retail); *[U]* reset 0; update stores (motion state == MS_Air) |
| 0x3AC | `mStreamBuf` | *[O]*; *[R]* ctor operator new[](20 x 0x20, "cSpeedBoostStreamerFX"); dtor frees it; *[U]* update, render |

### `cTrickBoostFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x00C | `mNumActiveBlurBuffers` | *[O]* (On Tour 0x8); *[U]* reset 0; update: in the air min(n + 1, 3), else 0; render needs 2 or more |
| 0x010 | `mCurrentBlurBuffer` | *[O]* (On Tour 0xC); *[U]* reset 0; update (n + 2) % 3; render walks from it |
| 0x020 | `mPositionBuffer` | *[O]* (On Tour declares t4Vector [4][3] at 0x10); *[U]* update stores the four board-quad corners in buffer mCurrentBlurBuffer; render draws strips through them |
| 0x0E0 | `mConnectVertLeft` | *[O]* (On Tour 0xD0); *[U]* update: board position - side * 12; render |
| 0x0F0 | `mConnectVertRight` | *[O]* (On Tour 0xE0); *[U]* update: board position + side * 12; render |

### `cAirStreamerFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `StreamBuf` | *[O]* (On Tour 0x0); *[R]* ctor operator new[](25 x 0x20, "cAirStreamerFX"); dtor frees it; *[U]* update writes StreamBuf[StreamBufHead] |
| 0x08 | `StreamBufHead` | *[O]*; *[U]* reset 0; update (head + 1) % 25 on even AI ticks |
| 0x0C | `StreamBufLen` | *[O]*; *[U]* reset 0; update counts up to mMaxStreamerSegments in the air, down by 2 otherwise |
| 0x10 | `mVOffset` | *[O]*; *[U]* reset 0 (sw $0); update scrolls it by speed / 6000 (wraps 0..1) |
| 0x14 | `mMaxStreamerSegments` | *[O]*; *[U]* reset 25 for a rider with a view, else 18 |

### `cAngerFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `mSigns` | (name ours) *[R]* ctor, dtor, clearViewState |

### `cPlayerIndicatorFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `PulseAng` | *[O]*; *[U]* cPlayerIndicatorFX::reset zeroes it; cPlayerIndicatorFX::update advances it and blends CurColor between MinColor and MaxColor by it |
| 0x08 | `MinColor` | *[O]*; *[U]* reset: (0.5, 1, 0, 0) |
| 0x18 | `MaxColor` | *[O]*; *[U]* reset: (0.7, 1, 0.7, 0.7) |
| 0x28 | `CurColor` | *[O]*; *[U]* reset copies MinColor; update stores the blend |

### `cDynamicSprayFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x004 | `mShedAmount` | (name ours) *[U]* cDynamicSprayFX::reset clears it; cDynamicSprayFX::updateBurst raises it on an impact (at most 2); cDynamicSprayFX::updateBodyShed sheds snow from the body bones while it is positive (alpha = it * 1.5) and lowers it |
| 0x008 | `unk_008` | *[R]* the ctor stores 50.0 (no reader known) |
| 0x00C | `unk_00C` | *[R]* the ctor stores 1 (no reader known) |
| 0x010 | `mPowderLevel` | (name ours) *[U]* cDynamicSprayFX::reset clears it; cDynamicSprayFX::updatePowderTrail moves it towards the surface's SnowBuildupAmount and fades the powder trail with it |
| 0x014 | `mBreathAccum` | (name ours) *[U]* cDynamicSprayFX::updateBreath: grows by 18 to 24 a second while the puffs blink on, each whole unit emits one puff; cleared above speed 1111.1 |
| 0x018 | `mBreathOut` | (name ours) *[U]* cDynamicSprayFX::initBreath sets it; cDynamicSprayFX::updateBreath toggles it every mBreathPeriod (puffs only while it is set) |
| 0x01C | `mExhaustion` | (name ours) *[U]* cDynamicSprayFX::reset clears it; cDynamicSprayFX::updateBreath steps it towards the anim's target and derives the head puffs' period and alpha from it |
| 0x020 | `mBreathTimer` | (name ours) *[U]* cDynamicSprayFX::initBreath clears it; cDynamicSprayFX::updateBreath counts it up to mBreathPeriod |
| 0x024 | `mBreathPeriod` | (name ours) *[U]* cDynamicSprayFX::initBreath: 0.4 to 0.5 at random; cDynamicSprayFX::updateBreath: 0.4 on, 0.4 to 1.0 off (by the glow) |
| 0x028 | `mEmitters` | (name ours) *[R]* ctor new cDynamicColourEmitter[10] ("DynamicSprayEmitter"), dtor delete[]; *[U]* cDynamicSprayFX::selectEmittersForLOD sets their m_enabled, cDynamicSprayFX::tuneBurstEmitters re-runs emitters 5 and 6's setupEmitter |
| 0x02C | `mSprayData` | (name ours) *[R]* ctor "DynamicSprayData" |
| 0x030 | `mBoardUp` | (name ours) *[U]* cDynamicSprayFX::update: row 1 of the board bone's matrix (across mBoardForward and mBoardSide); cDynamicSprayFX::updateCarveSpray / cDynamicSprayFX::updatePowderTrail spray along it |
| 0x040 | `mBoardSide` | (name ours) *[U]* cDynamicSprayFX::update: row 2 of the board bone's (mBoneBoardChild) SkelMatrices (cBoardTrailFX::update steps across the board along it); cDynamicSprayFX::scatterEmitPosition scatters the emission point +-10 along it |
| 0x050 | `mBoardForward` | (name ours) *[U]* cDynamicSprayFX::update: row 0 of that matrix (the board's length); cDynamicSprayFX::scatterEmitPosition scatters the emission point along it by the lean side |
| 0x060 | `mbReinitEmitters` | (name ours) *[U]* the ctor sets it; cDynamicSprayFX::update re-initialises the emitters (cDynamicSprayFX::reinitEmitters) while it is set; cDynamicSprayFX::reinitEmitters clears it |
| 0x074 | `mLastSpeed` | (name ours) *[U]* cDynamicSprayFX::update: last frame's speed (the slow-down test); cDynamicSprayFX::reset clears it |
| 0x078 | `mShedBone` | (name ours) *[U]* cDynamicSprayFX::updateBodyShed walks mBoneIndicies with it (wraps at 30); cDynamicSprayFX::reset clears it |
| 0x07C | `mBoneIndicies` | (name ours, the allocation tag's spelling) *[R]* ctor: a 0x78-byte "BoneIndicies" block (30 ints), dtor frees it; *[U]* cDynamicSprayFX::lookUpBones fills it with cAnimModel::getBoneSkelIndex results |
| 0x080 | `mBoneIndiciesValid` | (name ours) *[U]* cDynamicSprayFX::lookUpBones sets 1 after filling mBoneIndicies; cDynamicSprayFX::reset clears it; cDynamicSprayFX::update refills the table while 0 |
| 0x090 | `mColour` | (name ours) *[U]* cDynamicSprayFX::reset: white; cDynamicSprayFX::update: the rider's render state colour doubled, alpha 1 (the emitters' colour) |
| 0x0A0 | `mBoardPos` | (name ours) *[U]* cDynamicSprayFX::update: row 3 of the board bone's matrix (the emitters' source point) |
| 0x0B0 | `mbSprayOn` | (name ours) *[U]* cDynamicSprayFX::update: 1, cleared in the air, wiping out, on a rail, in control state CS_Reset or in a NIS without board FX; the emitters spray only while it is set |
| 0x0B4 | `mEdgeLean` | (name ours) *[U]* cDynamicSprayFX::update: -mSlewed[0].cur * (1 - \|mSlewed[3].cur\|), negated riding fakie; cDynamicSprayFX::updateCarveSpray picks the spray side by its sign |
| 0x0B8 | `mSpeed` | (name ours) *[U]* cDynamicSprayFX::update: the length of the rider's velocity |
| 0x0BC | `mAbsSpeed` | (name ours) *[U]* cDynamicSprayFX::update: \|mSpeed\|; the emitters scale with it |
| 0x0C0 | `mVelocityDir` | (name ours) *[U]* cDynamicSprayFX::update: the rider's mVelocity normalised |
| 0x0D0 | `mpSurfData` | (name ours) *[U]* cDynamicSprayFX::update: the SurfPropCache record of the rider's mSurfaceType; the emitters test its Particle* / Impact* switches |
| 0x0D4 | `mMotionState` | (name ours) *[U]* cDynamicSprayFX::update: cRider::getMotionState; cDynamicSprayFX::updateBurst / cDynamicSprayFX::updateBodyShed test MS_Wipeout |
| 0x0E0 | `mBurstStrength` | (name ours) *[U]* cDynamicSprayFX::recordBurst keeps the strongest burst's strength; cDynamicSprayFX::updateBurst plays it and decays it; cDynamicSprayFX::reset clears it |
| 0x0F0 | `mBurstPos` | (name ours) *[U]* cDynamicSprayFX::recordBurst stores the burst's point; cDynamicSprayFX::updateBurst sprays from it and reports the impact there |
| 0x100 | `mBurstDir` | (name ours) *[U]* cDynamicSprayFX::recordBurst: the burst's direction (surface normal) |
| 0x110 | `mBurstSurface` | (name ours) *[U]* cDynamicSprayFX::recordBurst: the burst's surface type |
| 0x114 | `mbBurstIsSlowdown` | (name ours) *[U]* cDynamicSprayFX::recordBurst: 1 for a slow-down spray, 0 for an impact; cDynamicSprayFX::updateBurst throws an impact's spray harder |
| 0x120 | `mBurstAlpha` | (name ours) *[U]* cDynamicSprayFX::reset 0.5; cDynamicSprayFX::updateBurst blends the burst colour's alpha with it |
| 0x124 | `mIsPlayer` | (name ours) *[U]* cDynamicSprayFX::tuneBurstEmitters: = (rider's mViewIndex >= 0); cDynamicSprayFX::reset re-tunes when it changes; cDynamicSprayFX::selectEmittersForLOD enables the player emitters with it |
| 0x128 | `mLOD` | (name ours) *[U]* cDynamicSprayFX::selectEmittersForLOD stores the rider's mLOD; cDynamicSprayFX::update re-chooses the emitters when it differs |
| 0x12C | `mLeanSide` | (name ours) *[U]* cDynamicSprayFX::update: +-1 from PressMode, the anim and IsRidingFakie, else 0; cDynamicSprayFX::reset clears it; cDynamicSprayFX::scatterEmitPosition biases the emission point with it |

### `cPunchFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x10 | `mSpritePos` | (name ours) *[U]* cPunchFX::update scatters them around the punching hand; cPunchFX::render draws a sprite at each. On Tour keeps the four sprites as tSpriteBasic mSprites[4] (pos, size, color); retail has three arrays. |
| 0x50 | `mSpriteColour` | (name ours) *[U]* update: opaque greys (A = 1); render passes them to DrawSprite |
| 0x90 | `mSpriteSize` | (name ours) *[U]* update: 15 .. 15 + 15 x PunchStrength; render: the square size |
| 0xA0 | `mActive` | *[O]* cPunchFX::mActive (bool, after mSprites[4]); *[R]* cPunchFX::reset clears it, as On Tour's reset does (sb zero,0xD0); *[U]* cPunchFX::update sets it to rider PunchStrength > 0 |

### `cCheatFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `m_cheatState` | *[O]*; *[R]* ctor -> resetStates (cCheatFX::resetStates: memset(this + 4, 0, 4)); *[U]* update/updateState byte fields |
