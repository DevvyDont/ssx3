# cLensFxMan and the halos: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/visualfx/lensfx.h)

The lens-flare effects: cLensFxMan (the manager), its per-view light halos (cLightHalo : cHalo) and per-view sun
(cSunHalo : cHalo), and the view description they are processed against (tViewInfo). EA's source:
d:/ssx/code/source/visualfx/lensfx.cpp (preview assert strings); the PS2 subclass cPS2LensFxMan is in
visualfx/ps2lensfx.h (d:/ssx/code/source/visualfx/ps2lensfx.cpp). Retail code: cLensFxMan::getHaloRadius ...
cLensFxMan::endDrawFrame in the visualfx/lensfx splat unit (0x2E27E8 ... 0x2E3680), cSunHalo_* in seg/seg_1F1548
(0x2F4380 ... 0x2F5148), the Lock/SetNumViews accessors in visualfx/worldlightman, cLensFxMan_construct in
visualfx/ps2lensfx.

Retail diverges from On Tour (a later game, single view, larger cHalo): retail keeps one halo list and one sun per
view, so mNumHalo, mLightHalo and mSunHalo each gain leading [1][2] (bank, view) dimensions (the bank: the
constructor's member-array loops have one level more than the view arrays, and SampleLens reads bank 1 as the
previous one), cHalo is 0x30 (no mVisTestID /
mNumPixels), and tSunLens is 0x1C (its tARGB is only 4-aligned). Every field below is placed by retail code; On Tour
supplies the names where the retail role is the same.

Sizes:
  cHalo / cLightHalo 0x30: *[R]* cLensFxMan::cLensFxMan constructs mLightHalo with cHalo::cHalo at a 0x30 stride
      (0x3000 per view); cLensFxMan::AddHalo indexes count * 0x30 + view * 0x3000.
  cSunHalo 0x210: *[R]* cLensFxMan::cLensFxMan constructs two with cSunHalo::cSunHalo at a 0x210 stride from +0x6070;
      cLensFxMan::ProcessLens / DrawLens / SampleLens index view * 0x210. 16-aligned (t4Vector mScreenPosition).
  cLensFxMan 0x64A0: *[R]* its vptr is the word at 0x649C (both ctors and the dtor store it) and cPS2LensFxMan's own
      data starts at 0x64A0 (cPS2LensFxMan::sampleZBuffer's first packet); 16-aligned, so the size is 0x64A0.
Bases: none for cHalo and cLensFxMan; cLightHalo and cSunHalo derive from cHalo (On Tour; *[R]* cSunHalo::cSunHalo
runs cHalo::cHalo on +0x0). cLensFxMan is the first class with virtuals in its chain, so g++ 2.95 puts the vptr
after its data: cLensFxMan_vtbl (0x004886B0, 4 slots: 1 dtor _$_10cLensFxMan, 2 beginDrawFrame,
3 endDrawFrame, 4 sampleZBuffer = __pure_virtual); cPS2LensFxMan_vtbl (0x00487F00) fills slot 4.
The static bool cLensFxMan::mbDrawSun is the global cLensFxMan_mbDrawSun (not a member).

Real C++ classes (`#pragma interface`; the equate after cLensFxMan binds g++'s vtable name to the retail table).
Evidence tags:
  *[R]* retail constructors / destructor and allocation size (cMemMan_alloc(0x6820, "LensFX") in
      cLensFxMan_construct, for the PS2 subclass);
  *[P]* the July 2003 preview's inline accessors cLensFxMan::SetNumViews(int) / Lock(bool) (sw 0x6490 / 0x6494, the
      retail offsets; tools/layout_xlate.py: vptr 0x649C -> 0x649C);
  *[U]* how retail code uses the field (C bodies in src/visualfx/lensfx.cpp, src/seg/seg_1F1548.cpp,
      src/visualfx/worldlightman.cpp, src/main/game.cpp and the asm);
  *[O]* SSX On Tour's DWARF (cLensFxMan, cHalo, cLightHalo, cSunHalo, tSunLens, tViewInfo): names, types and order.

## `tHaloRecord`

A world light halo (On Tour struct tHaloRecord : tHaloRecord_PSP : _tPSPHalo, 0x68; cHalo::mpHalo points at one).
Retail's record is more compact than the PSP one (no intensity / direction pads) and keeps one occlusion value per
view. Placed by *[U]* cChunkResolve::resolveHalo (*[O]* cChunkResolve::resolveHalo(tHaloRecord* pLightHalo): the box
is the position -/+ the radius of the halo type flags & 0x70; it clears both occlusion words; its view
cChunkResolve_resolveHalo_sObj in world/worldview.cpp) and cLightHalo::Render (the
colour is the normalised vector at 0x10, the sprite is drawn at 0x1C, alpha = the occlusion of the view index,
flags & 0x70 pick texture and size). The type / flags swap of tLightRecord (visualfx/worldlightman.h) shows here
too: retail flags at 0xC. Size: 0x48 is the end of the last member retail touches; no array stride is known.

## `eHaloType`

Halo types, m_iFlags & 0x70 (names ours, by size). *[U]* cLensFxMan::getHaloRadius gives them radius 180, 100 and
350; cLightHalo::Render draws them with effect textures 53, 54 and 53 at the same sizes.

## `cSunHalo`

inherited from cHalo (0x00-0x2F): mZRect (*[U]* cSunHalo::Process: the 16 x 16 square around the sun), mZSRect
(*[U]* Process: a copy clamped inside the view), mpHalo (not used by the sun's code), mZDist (*[U]* Process stores
the projected depth), mAngle (unused), mbOnScreen (*[R]* ctor zeroes; *[U]* Process sets / clears; Render skips
without it), mbRequestZSample (*[R]* ctor zeroes; *[U]* Process sets / clears; SampleLens samples by it)

## `cLensFxMan`

      after mbLocked is int mTexID)
vptr at 0x649C: *[R]* cLensFxMan_vtbl (ctor, dtor), cPS2LensFxMan_vtbl (PS2 ctor, dtor); *[U]* DrawLens calls
slots 2 / 3, SampleLens slot 4; *[P]* same offset

## Member by member

### `tHaloRecord`

| Offset | Member | Evidence |
|---|---|---|
| 0x0C | `m_iFlags` | *[O]* m_iFlags; *[U]* resolveHalo / cLightHalo::Render: flags & 0x70 = the halo type (0x10, 0x20, 0x40) |
| 0x10 | `m_fvColor` | *[O]* tf3Vector (the first vector, as in On Tour); *[U]* cLightHalo::Render: normalised, it gives the sprite's r, g, b |
| 0x1C | `m_fvWorldPos` | *[O]* tf3Vector; *[U]* resolveHalo centres the box on it; cLightHalo::Render draws the sprite there |
| 0x28 | `m_fvMin` | *[O]* tf3Vector; *[U]* resolveHalo = m_fvWorldPos - radius |
| 0x34 | `m_fvMax` | *[O]* tf3Vector; *[U]* resolveHalo = m_fvWorldPos + radius |
| 0x40 | `m_fOcclude` | *[O]* m_fOcclude (one float on the single-view PSP); *[U]* resolveHalo clears both; cLightHalo::Render reads [view] as the alpha (cLensFxMan's 2 views) |

### `tViewInfo`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `mViewRect` | *[O]*; *[U]* ProcessLens stores GrMan slot 28 (GetViewportWindow); the halos clamp their sample rectangles inside it |
| 0x010 | `mViewMat` | *[O]*; *[U]* ProcessLens copies GrMan slot 35's matrix (lqc2/sqc2); the Process functions read its rows |
| 0x050 | `mFOV` | *[O]*; *[U]* ProcessLens passes &mFOV, &mZNear, &mZFar to GrMan slot 30 (GetViewportPerspective) |
| 0x054 | `mZNear` | *[O]*; *[U]* ditto |
| 0x058 | `mZFar` | *[O]*; *[U]* ditto; cSunHalo::Process puts the sun at mZFar - 500 |

### `cHalo`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `mZRect` | *[O]*; *[U]* cLightHalo::Process: the depth-scaled sample area (up to 16 x 8) centred on the halo; cPS2LensFxMan::sampleZBuffer counts samples inside it and compares the count with W * H |
| 0x010 | `mZSRect` | *[O]*; *[U]* cLightHalo::Process: the 16 x 8 (sun: 16 x 16) area clamped inside the view; sampleZBuffer reads it back from the GS (TRXPOS/TRXREG) |
| 0x020 | `mpHalo` | *[O]*; *[U]* cLensFxMan::AddHalo stores the record; cLightHalo::Render/Process read its type (+0xC & 0x70), colour (+0x10), position (+0x1C) and per-view visibility (+0x40); SampleLens writes that visibility |
| 0x024 | `mZDist` | *[O]*; *[U]* Process stores the projected depth; sampleZBuffer's threshold (fptoui) |
| 0x028 | `mAngle` | *[O]*; *[U]* cLightHalo::Process stores (screen x in -1..1) * pi/2; cLightHalo::Render draws with it as the rotation; AddHalo zeroes it |
| 0x02C | `mbOnScreen` | *[O]*; *[U]* Process sets/clears it; Render and DrawLens skip a halo without it; *[R]* cSunHalo::cSunHalo zeroes it |
| 0x02E | `mbRequestZSample` | *[O]*; *[U]* Process sets it when the halo is far enough to sample; SampleLens samples only these; Render picks the sampled alpha by it |

### `tSunLens`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `mType` | *[O]*; *[U]* cSunHalo::InitLens stores 0..3; cSunHalo::RenderLens picks the texture quarter by it |
| 0x004 | `mPosition` | *[O]*; *[U]* RenderLens: the element sits at centre + (sun - centre) * this |
| 0x008 | `mScale` | *[O]*; *[U]* RenderLens draws a mScale * 300 square |
| 0x00C | `mColor` | *[O]*; *[U]* InitLens, RenderLens |

### `cSunHalo`

| Offset | Member | Evidence |
|---|---|---|
| 0x030 | `mSunLens` | *[O]*; *[U]* InitLens fills entries 0..8; RenderLens draws mNumLens of them |
| 0x1F0 | `mScreenPosition` | *[O]*; *[U]* Process stores GrMan slot 92's projection (sq); Render and RenderLens read x, y |
| 0x200 | `mNumLens` | *[O]*; *[U]* InitLens zeroes and counts it up; RenderLens loops over it |
| 0x204 | `mfOcclude` | *[O]*; *[R]* ctor zeroes; *[U]* SampleLens stores the visible fraction; Process zeroes it when culled; Render / RenderLens scale the alpha by it |

### `cLensFxMan`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `mViewInfo` | *[O]*; *[U]* cLensFxMan::ProcessLens fills it; cSunHalo::Process / cLightHalo::Process get &mViewInfo |
| 0x060 | `mNumHalo` | *[O]* ([bank][view] in retail); *[R]* ctor zeroes both; *[U]* Reset(view) zeroes, AddHalo counts up, ProcessLens / DrawLens / SampleLens loop over it |
| 0x068 | `mLightHalo` | *[O]* ([bank][view] in retail); *[R]* ctor runs cHalo::cHalo on each (3 loop levels: 0x6000 / 0x3000 / 0x30 strides); *[U]* AddHalo fills [0][view][mNumHalo[0][view]] |
| 0x6070 | `mSunHalo` | *[O]* ([bank][view] in retail); *[R]* ctor runs cSunHalo::cSunHalo on both (2 loop levels: 0x420 / 0x210); *[U]* ProcessLens / DrawLens / SampleLens use [0][view] |
| 0x6490 | `mNumViews` | *[O]*; *[P]* SetNumViews (sw); *[U]* SampleLens's view loop bound |
| 0x6494 | `mbLocked` | *[O]* (bool, a word in retail); *[P]* Lock(bool) (sw); *[R]* ctor sets 1; *[U]* SampleLens does nothing while set; cGame::renderLightHalos sets it around its halo update |

## The header's types (include/visualfx/ps2lensfx.h)

cPS2LensFxMan: the PS2 lens-flare manager. It adds the halo visibility test cLensFxMan leaves pure virtual
(sampleZBuffer, slot 4): read a halo's depth-buffer rectangle back from the GS and count the samples in front of it.
EA's source: d:/ssx/code/source/visualfx/ps2lensfx.cpp (preview assert strings); retail code: cLensFxMan_construct,
cPS2LensFxMan::cPS2LensFxMan, _$_13cPS2LensFxMan and cPS2LensFxMan::sampleZBuffer in the visualfx/ps2lensfx
splat unit (0x2EC3E0 ... 0x2EC9D0). On Tour (a PSP build) has cPSPLensFxMan instead, with no data of its own.

Size 0x6820: *[R]* cLensFxMan_construct: cMemMan_alloc(0x6820, "LensFX") + cPS2LensFxMan::cPS2LensFxMan; the last
region (the read-back buffer at 0x6510) runs to the end.
Base: cLensFxMan (visualfx/lensfx.h, 0x64A0, vptr at 0x649C). The ctor runs cLensFxMan::cLensFxMan and stores
cPS2LensFxMan_vtbl (0x00487F00, 4 slots: 1 dtor _$_13cPS2LensFxMan, 2 cLensFxMan::beginDrawFrame,
3 cLensFxMan::endDrawFrame, 4 cPS2LensFxMan::sampleZBuffer); the dtor stores it again and tail-calls
_$_10cLensFxMan.

A real C++ class (`#pragma interface`; the equate after it binds g++'s vtable name to the retail table).
Evidence tags: *[R]* retail constructor / destructor / allocation; *[U]* how retail code uses the field
(cPS2LensFxMan::sampleZBuffer); *[O]* SSX On Tour's DWARF (for the cLensFxMan base, see
visualfx/lensfx.h); *[P]* the preview's cLensFxMan accessors (base fields).

## `cPS2LensFxMan`

inherited from cLensFxMan (0x0000-0x649F): mViewInfo, mNumHalo, mLightHalo, mSunHalo, mNumViews, mbLocked, the
vptr (0x649C: *[R]* cPS2LensFxMan_vtbl, stored by cPS2LensFxMan::cPS2LensFxMan and the dtor)

## Member by member

### `cPS2LensFxMan`

| Offset | Member | Evidence |
|---|---|---|
| 0x64A0 | `mFinishPacket` | *[U]* sampleZBuffer builds a 2-qword GIF packet here (GIFtag NLOOP 1, EOP, A+D; then FINISH = 0) and sends it with dma_sendGifNormal(this+0x64A0, 2, 6) before the read-back (EE long = 8 bytes) |
| 0x64C0 | `mTransferPacket` | *[U]* sampleZBuffer's 5-qword GIF packet (GIFtag NLOOP 4, EOP, A+D; BITBLTBUF 0x50 built from the graphics manager's current buffer, TRXPOS 0x51 / TRXREG 0x52 from the halo's mZSRect, TRXDIR 0x53 = 1, local -> host); sent with dma_sendGifNormal(this+0x64C0, 5, 6) |
| 0x6510 | `mZBuffer` | *[U]* sampleZBuffer points VIF1 DMA (D1_MADR) here and reads the rectangle's 24-bit z samples back (3 bytes each; at most 16 x 16 = 0x300 bytes are used), then counts those at or below the halo's mZDist |
