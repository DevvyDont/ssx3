# cSnowFall and cSnowBox: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/visualfx/snowfall.h)

cSnowFall: the falling snow. A scene node (cObjNode) that owns up to twelve cSnowBox flake boxes (visualfx/snowbox.h),
six per view (four flake boxes and two "fluff" boxes; the second view's six only with two players). update feeds
every box its view's snow settings (render-state queries 6/7, or the debug cSnowfallToggles); render moves the
current view's boxes by the camera's movement since the last frame and draws them. cGame::load creates the only
instance in bucket 2 (cGame::SnowFall, main/game.h +0x74; cGame::getSnowFall returns it).
EA's source: d:/ssx/code/source/visualfx/snowfall.cpp (July 2003 preview assert strings). Retail methods: unit
visualfx/snowfall (0x002E5920 ctor .. 0x002E62C8 readFromReplayFrame) and visualfx/all_in_one_visualfx (0x002F8168,
the empty writeToReplayFrame__FPv).

Size 0x60: *[R]* cGame::load does operator new(0x60, "SnowFall") + cSnowFall::cSnowFall(p, 2) (src/main/game.cpp);
the ctor writes the vptr, the twelve box pointers and both vectors (sq). On Tour: 0x60 as well (its cObjNode is
0xC, but t4Vector's 16-byte alignment puts mLastCameraPosition at 0x40 in both builds; mSnowBoxes is On Tour 0xC,
retail 0x10).
Base cObjNode (object/objnode.h; retail 0x10: unk_00, Next, Prev, vptr);
the ctor runs cObjNode::cObjNode(self, bucket) and stores cSnowFall_vtbl (0x00487FD8, 13 cObjNode
slots: 1 dtor cSnowFall__cSnowFall, 2 update, 4 render, 12 writeToReplayFrame__FPv, 13 readFromReplayFrame; the rest
are cObjNode's defaults). cGame's serialize / load call slots 12 / 13 through the vptr at 0xC.

Derives from cObjNode; its own members FLAT, like main/game.h. Evidence tags:
  *[R]* retail ctor cSnowFall::cSnowFall, dtor cSnowFall__cSnowFall and the 0x60 allocation;
  *[P]* tools/layout_xlate.py pairs four preview methods with retail (only the dtor's vptr store at 0xC to measure:
      preview == retail); no inline accessors;
  *[U]* how retail code uses the field;
  *[O]* SSX On Tour's DWARF (class cSnowFall 0x60: mSnowBoxes[12] (kMaxNumSnowBoxes), mLastCameraPosition[2]).

## `cSnowFall`

cObjNode (object/objnode.h, 0x10): the vptr at 0x0C:
  *[R]* cSnowFall_vtbl (ctor and dtor)
--- cSnowFall

## Member by member

### `cSnowFall`

| Offset | Member | Evidence |
|---|---|---|
| 0x10 | `mSnowBoxes` | *[O]* (kMaxNumSnowBoxes = 12); *[R]* the ctor zeroes all twelve, then allocates [0..5] (view 0) and, with two players, [6..11] (view 1) as 0xC0-byte "SnowBox"es; *[U]* the dtor deletes the non-null ones, update / render / readFromReplayFrame walk all twelve (a box's mViewNum picks its view) |
| 0x40 | `mLastCameraPosition` | *[O]*; *[R]* ctor (0, 0, 0, 1) each; *[U]* render: indexed by the current view, the view's camera position (+0x20 of its cGame::ViewMan entry) minus it is the boxes' move this frame, then it is overwritten |

## The header's types (include/visualfx/snowbox.h)

cSnowBox: one box of falling snow flakes that follows the camera (allocated as "SnowBox", 0xC0 each, five per
snowfall: visualfx/boardwakefx). Methods in visualfx/boardwakefx: the constructor (view, type, flake count, box
scale, wind scale, flake size, gravity), update, updateForCameraPosition, render, resetWind.
Size 0xC0 *[R]* (the retail allocation; On Tour's is the same). A FLAT layout, like main/game.h: member names,
order and offsets are EA's, from SSX On Tour's PSP DWARF (*[O]*), and every retail access in the methods
falls on a member start. Enums and bools are words; members of class type are byte arrays (type in
the comment).

## `eSnowBoxType`

cSnowBox::mSnowBoxType. *[O]* On Tour's enum eSnowBoxType, names and values. *[U]* cSnowBox::update takes the flake
colours and sizes for 0 and the fluff ones for 1; cSnowBox::render draws RenderSnowBoxFlakes / RenderSnowBoxFluffs.

## `tSnowBoxData`

The per-box parameters the renderer draws a snow box's flakes and fluffs from (On Tour struct tSnowBoxData, 0x90;
On Tour also has a ctor). *[O]* cGraphicsMan::RenderSnowBoxFlakes(const tSnowBoxData&) /
RenderSnowBoxFluffs(const tSnowBoxData&); *[R]* cSnowBox::render fills one on the stack and
cPS2GraphicsMan::RenderSnowBoxFlakes / RenderSnowBoxFluffs read it (views sPtObj_1310 / sPtObj_16F0: five quadwords
and the matrix at 0x50) at the On Tour offsets.

## `tWorldPainterSnowfallParameters`

One view's snowfall settings (On Tour struct tWorldPainterSnowfallParameters, 0x40; names and offsets *[O]*).
*[U]* cSnowFall::update fills one per view on the stack, from the debug toggles (cSnowfallToggles_m_*) or the render
state manager (cRenderStateMan_SnowIntensity ...), and passes the box's view entry to cSnowBox::update, which reads
it.

## Member by member

### `cSnowBox`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `mViewNum` | *[O]* |
| 0x004 | `mSnowBoxType` | *[O]* eSnowBoxType |
| 0x008 | `mNumFlakes` | *[O]* |
| 0x00C | `mBoxScale` | *[O]* |
| 0x010 | `mWindScale` | *[O]* |
| 0x014 | `mFlakeSize` | *[O]* |
| 0x018 | `mOpacity` | *[O]* |
| 0x01C | `mGravity` | *[O]* |
| 0x020 | `mOffset` | *[O]* |
| 0x030 | `mWindNext` | *[O]* |
| 0x040 | `mWindLast` | *[O]* |
| 0x050 | `mBoxMatrix` | *[O]* |
| 0x090 | `mCurrentTimeToWindChange` | *[O]* |
| 0x094 | `mTotalTimeToWindChange` | *[O]* |
| 0x098 | `mRandSeed` | *[O]* |
| 0x09C | `mRandSeed2` | *[O]* |
| 0x0A0 | `mRandSeed3` | *[O]* |
| 0x0A4 | `mColourR` | *[O]* |
| 0x0A8 | `mColourG` | *[O]* |
| 0x0AC | `mColourB` | *[O]* |
| 0x0B0 | `mResetWind` | *[O]* bool |

### `tSnowBoxData`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `mParticleOffset` | *[O]*; *[R]* cSnowBox::render: the box offset |
| 0x10 | `mColour` | *[O]* tARGB; *[R]* cSnowBox::render: red, green, blue, alpha, times 128 |
| 0x20 | `mNumFlakes` | *[O]*; *[R]* cSnowBox::render copies cSnowBox::mNumFlakes |
| 0x24 | `mRandSeed` | *[O]*; *[R]* cSnowBox::mRandSeed |
| 0x28 | `mRandSeed2` | *[O]*; *[R]* cSnowBox::mRandSeed2 |
| 0x2C | `mRandSeed3` | *[O]*; *[R]* cSnowBox::mRandSeed3 |
| 0x30 | `mMinX` | *[O]*; *[R]* the box minimum (written as one quadword) |
| 0x34 | `mMinY` | *[O]* |
| 0x38 | `mMinZ` | *[O]* |
| 0x3C | `mFlakeSize` | *[O]*; *[R]* the quadword's w |
| 0x40 | `mMaxX` | *[O]*; *[R]* the box maximum (written as one quadword) |
| 0x44 | `mMaxY` | *[O]* |
| 0x48 | `mMaxZ` | *[O]* |
| 0x4C | `mBoxScale` | *[O]*; *[R]* the quadword's w |
| 0x50 | `mSnowBoxToWorldMatrix` | *[O]*; *[R]* cSnowBox::render: from cSnowBox::mBoxMatrix |

### `tWorldPainterSnowfallParameters`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `mFlakeRatio` | *[O]*; *[U]* cRenderStateMan_SnowIntensity; cSnowBox::update: flakes = it * 500 |
| 0x04 | `mFlakeWindRatio` | *[O]*; *[U]* cRenderStateMan_WindIntensity; flake wind = it * 500 |
| 0x08 | `mFluffRatio` | *[O]*; *[U]* cRenderStateMan_SnowFluffItensity; fluffs = it * 6 |
| 0x0C | `mFluffWindRatio` | *[O]*; *[U]* cRenderStateMan_SnowFluffWindIntensity; fluff wind = it * 250 |
| 0x10 | `mFlakeSize` | *[O]*; *[U]* cRenderStateMan_FlakeSize; copied to cSnowBox::mFlakeSize |
| 0x14 | `mWindRotation` | *[O]*; *[U]* cRenderStateMan_WindRotation; the wind angle in degrees |
| 0x18 | `mSnowFlurries` | *[O]*; *[U]* cRenderStateMan_SnowFlurries; the random share of the wind |
| 0x1C | `mGravityMultiplier` | *[O]*; *[U]* cRenderStateMan_SnowGravityMultiplier; scales cSnowBox::mGravity |
| 0x20 | `mFlakeColourA` | *[O]*; *[U]* the flake box's opacity |
| 0x24 | `mFlakeColourR` | *[O]* |
| 0x28 | `mFlakeColourG` | *[O]* |
| 0x2C | `mFlakeColourB` | *[O]* |
| 0x30 | `mFluffColourA` | *[O]*; *[U]* the fluff box's opacity |
| 0x34 | `mFluffColourR` | *[O]* |
| 0x38 | `mFluffColourG` | *[O]* |
| 0x3C | `mFluffColourB` | *[O]* |
