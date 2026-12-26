# The transitions: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/visualfx/transitionman.h)

cTransitionMan: one view's screen-transition manager (fade/wipe in, hold, fade out, optionally over a screen grab),
both a scene node (cObjNode: update/render are its slots 2 and 4) and the script object "transition"
(cScriptObjTransition: scripts start it through OnStartObjectUse). cGame::load allocates one per view; script,
rider and AI code start/end transitions on it. EA's source: d:/ssx/code/source/visualfx/transitionman.cpp (preview
asserts); retail methods are in the visualfx/transitionman splat unit (0x2E4228..0x2E4CAC) plus five one-line
getters in visualfx/all_in_one_visualfx (0x2F7FD8..0x2F7FF8).
Size 0x84: retail cMemMan_alloc(0x84, "cTransitionMan") in cGame::load (src/main/game.cpp); On Tour 0x7C (its
cObjNode is 4 bytes smaller and its bools are bytes).
Bases: cObjNode (0x00-0x10, see object/instancenode.h) and cScriptObjTransition at +0x10 (0x30 bytes: cScriptObject
0x10 = mObjType/mObjID/mInUse + vptr, then cScriptObjTransition's own members), both real bases.
Vtables: cTransitionMan_vtbl (0x00488158, 13 cObjNode slots; slot 1 dtor, 2 update, 4 render) at 0x0C and
cTransitionMan_cScriptObjTransition_vtbl (the cScriptObjTransition-in-cTransitionMan vtable; slots dtor,
OnStartObjectUse, OnEndObjectUse, IsTransitionPending, GetViewIndex carry delta -0x10, so those methods get the whole
object) at 0x1C.

Its own members follow the two bases (every field at its retail offset). Evidence tags:
  *[R]* retail constructor cTransitionMan::cTransitionMan (with cObjNode::cObjNode and
      cScriptObjTransition::cScriptObjTransition / cScriptObject::cScriptObject on +0x10), the destructor
      _$_14cTransitionMan and the 0x84 allocation;
  *[P]* the July 2003 preview's inline accessors via tools/layout_xlate.py (preview == retail for every offset seen):
      IsTransitionActive lw 0x44, IsUsingTexture lw 0x60, IsWaitingForScreenGrab lw 0x64, GetViewIndex lw 0x74
      ("seen"), GetTransitionInitiator lw 0x78 (bracketed); retail keeps them out of line (visualfx/worldlightman);
  *[U]* how retail code uses the field (src/visualfx/transitionman.cpp and the retail asm);
  *[O]* SSX On Tour's DWARF (cObjNode, cScriptObject, cScriptObjTransition, tScriptObjTransitionInfo,
      tScreenGrabHandle, cTransitionMan): cTransitionMan's own members in On Tour's order, each On Tour offset + 4
      up to mfOutTime, + 4/+ 8 after the two byte bools.

## `eTransitionInitiator`

Who started a transition (cTransitionMan::mCurrentInitiator). *[O]* On Tour's enum eTransitionInitiator, names and
values. *[R]* the ctor and EndTransition store Invalid (0); *[U]* the script data manager starts its transitions as NIS
(2) (cDataManager in scripter/datamanager), and cRider::cancelRiderTransitions ends only a Rider (1) one.

## `tScreenGrabHandle`

mTextureId when no screen grab is held (name ours): *[R]* cTransitionMan's ctor; *[U]*
cPS2GraphicsMan::RemoveScreenGrabTexture frees only another id and stores it back.

## `cTransitionMan`

cObjNode (object/objnode.h, 0x10): the vptr at 0x0C, *[R]* cTransitionMan_vtbl (ctor and dtor).
cScriptObjTransition (scripter/scriptobjtransition.h, 0x30) at +0x10: its cScriptObject vptr at 0x1C,
  *[R]* cTransitionMan_cScriptObjTransition_vtbl (ctor and dtor; cScriptObjTransition_vtbl from the base ctor);
  *[U]* update: mInUse (0x18) > 0 -> the script drives the time; OnStartObjectUse reads mInfo (0x28-0x38, lw),
  update reads mInfo.currTime (lwc1 0x3C)
--- cTransitionMan (On Tour 0x3C)

## Member by member

### `tScreenGrabHandle`

| Offset | Member | Evidence |
|---|---|---|
| 0x0 | `mMemory` | *[O]*; *[R]* cTransitionMan's ctor zeroes it |
| 0x4 | `mTextureId` | *[O]*; *[R]* ctor -1; *[U]* -1 = no grab (StartTransition, EndTransition test ~id) |

### `cTransitionMan`

| Offset | Member | Evidence |
|---|---|---|
| 0x40 | `mNumPause` | *[O]*; *[R]* ctor 0; *[U]* PauseTransition counts it up/down, update skips while nonzero, EndTransition clears it |
| 0x44 | `mbPlayingTransition` | *[O]* bool (word); *[P]* IsTransitionActive (lw 0x44); *[R]* ctor 0; *[U]* StartTransition 1, EndTransition 0, update/render/GetTransitionTimeLeft test it |
| 0x48 | `mfCurrentTime` | *[O]*; *[U]* StartTransition 0 (sw $0), update advances it (lwc1/swc1), OnStartObjectUse copies mInfo.currTime, render/GetTransitionTimeLeft read it |
| 0x4C | `mTransitionIn` | *[O]*; *[R]* ctor 0; *[U]* StartTransition stores it, EndTransition deletes it (virtual slot 1, flags 3), render draws it |
| 0x50 | `mTransitionOut` | *[O]*; *[R]* ctor 0; *[U]* as mTransitionIn; StartTransitionOut adds one to a running transition |
| 0x54 | `mfInTime` | *[O]*; *[U]* StartTransition; render/update/GetTransitionTimeLeft sum the three times |
| 0x58 | `mfHoldTime` | *[O]*; *[U]* StartTransition; render |
| 0x5C | `mfOutTime` | *[O]*; *[U]* StartTransition, StartTransitionOut; render |
| 0x60 | `mUsingScreenGrab` | *[O]* bool (word; On Tour 0x5C); *[P]* IsUsingTexture (lw 0x60); *[R]* ctor 0; *[U]* StartTransition = useScreenGrab, EndTransition 0, IsTransitionPending |
| 0x64 | `mRequestingScreenGrab` | *[O]* bool (word; On Tour 0x5D); *[P]* IsWaitingForScreenGrab (lw 0x64); *[R]* ctor 0; *[U]* StartTransition 1 with a grab, render clears it after grabbing (slot 61) |
| 0x68 | `mScreenGrabHandle` | *[O]*; *[R]* ctor 0 / -1; *[U]* &handle passed to graphics slots 59/60/61 (StartTransition, dtor, update, render); EndTransition tests mTextureId |
| 0x70 | `mExternalTimePercentage` | *[O]*; *[R]* ctor 0; *[U]* StartTransition stores it, EndTransition clears it, update derefs it (time = *p * total) |
| 0x74 | `mViewIndex` | *[O]*; *[P]* GetViewIndex (lw 0x74); *[R]* ctor = viewIndex; *[U]* render draws only for the current view |
| 0x78 | `mCurrentInitiator` | *[O]*; *[P]* GetTransitionInitiator (lw 0x78, bracketed); *[R]* ctor 0; *[U]* StartTransition = initiator, EndTransition 0 |
| 0x7C | `mRequestingDelete` | *[O]* bool (word; On Tour 0x74); *[R]* ctor 0; *[U]* EndTransition sets it while a grab is held; update/dtor release the grab (slot 60) and clear it |
| 0x80 | `mRequestDeleteFrame` | *[O]*; *[R]* ctor 0; *[U]* EndTransition stores graphics slot 114 (frame count); update releases the grab 3 frames later |

## The header's types (include/visualfx/transitionobj.h)

The screen-transition objects cTransitionMan draws (visualfx/transitionman.h: mTransitionIn / mTransitionOut): each
is a cTransitionObj whose Draw(amount) covers the screen in a colour, amount 0..1 being how far the transition has
gone. cSSXScriptEngine::MakeTransitionObject makes them for scripts (types 1/7 fade, 2-5 wipe, 6 circle);
cGFSessionTeleportState::gainFocus (main/gamestate) and cResetControl::gainFocus (ai/control/resetcontrol) build
fades inline.
  cFade_TObj    a full-screen rectangle with the colour's alpha scaled by amount;
  cWipe_TObj    a full-screen rectangle slid in from a side (mHDir / mVDir: -1, 0 or 1);
  cCircle_TObj  an iris: everything outside a circle of radius (1 - amount) * 800 around (mOriginX, mOriginY); the
                one-colour ctor picks a random origin on the 640x480 screen, cCircle_TObj::cCircle_TObj takes it explicitly.
Base cTransitionObj (On Tour 0x4, vptr only; vtable cTransitionObj_vtbl 0x004880E0: 1 dtor, 2 Draw = pure virtual):
its operator new / delete hand out one of four static 0x64-byte buffers (cTransitionObj_mBuffer, in-use flags cTransitionObj_mbBufferUsed;
cTransitionObj::operator new ignores the size its callers pass), so the objects are never heap-allocated.
EA's source file is unknown (the preview names none of these classes in asserts); cTransitionObj's ctor and
buffer functions sit right after cTransitionMan's methods in splat unit visualfx/transitionman (0x002E4CB0 ..
0x002E4D70), the Draw functions and the wipe / circle ctors in visualfx/transitionobj (0x002EBB10 cFade_TObj::Draw ..
0x002EC060 cCircle_TObj::Draw), the fade ctor and the dtors in visualfx/all_in_one_visualfx (0x002F8000 ..
0x002F8108).

Sizes: *[R]* the callers pass the object size to cTransitionObj::operator new: 20 (0x14) for cFade_TObj
(cSSXScriptEngine::MakeTransitionObject, cGFSessionTeleportState::gainFocus, cResetControl::gainFocus) and 0x1C for
cWipe_TObj and cCircle_TObj (MakeTransitionObject); the ctors write up to 0x18. On Tour: 0x20 / 0x30 / 0x30 (its
tARGB is 16-byte aligned, so mColour is at 0x10 there; retail's tARGB is 4-aligned and sits at 0x4).
Vtables (2 slots: 1 dtor, 2 Draw): cFade_TObj_vtbl 0x004880C0, cWipe_TObj_vtbl 0x004880A0, cCircle_TObj_vtbl
0x00488080.

Real classes: cTransitionObj has no data, so its vptr is at 0x0 (g++ 2.95), and each subclass's members follow it
at their retail offsets. The destructors are inline (each subclass's implicit one stores only cTransitionObj_vtbl),
as is cFade_TObj's constructor; their out-of-line copies (visualfx/all_in_one_visualfx) stay C functions. Evidence
tags:
  *[R]* retail ctors (cFade_TObj::cFade_TObj, cWipe_TObj::cWipe_TObj, cCircle_TObj::cCircle_TObj, cCircle_TObj::cCircle_TObj), dtors and
      the pool allocation sizes;
  *[P]* the preview has the same ctor __10cFade_TObjG5tARGB (colour by value); tools/layout_xlate.py pairs the dtors
      and Draws: 0x0, 0x4-0x13 (the colour), 0x14 and 0x18, preview == retail;
  *[U]* how retail code uses the field;
  *[O]* SSX On Tour's DWARF (cFade_TObj::mColour, cWipe_TObj::mColour/mHDir/mVDir, cCircle_TObj::mColour/mOriginX/
      mOriginY; cTransitionObj).

## `eTransitionHorizontal`

Which way a wipe goes. *[O]*

## `cTransitionObj`

no data; the vptr 0x00 *[R]* cTransitionObj_vtbl (ctor; every destructor stores it back)

## `cFade_TObj`

cTransitionObj: the vptr 0x00 *[R]* cFade_TObj_vtbl (ctor)

## `cFade_TObj`

*[P]* the preview's __10cFade_TObjG5tARGB (the colour by value); inline, as retail builds it in its callers

## `cWipe_TObj`

cTransitionObj: the vptr 0x00 *[R]* cWipe_TObj_vtbl (ctor)

## `cCircle_TObj`

cTransitionObj: the vptr 0x00 *[R]* cCircle_TObj_vtbl (both ctors)

## Member by member

### `cFade_TObj`

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `mColour` | *[O]*; *[R]* ctor stores the colour (A, R, G, B); *[U]* Draw draws it with A * amount (lwc1 0x4) |

### `cWipe_TObj`

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `mColour` | *[O]*; *[R]* ctor; *[U]* Draw passes its address as the rectangle colour |
| 0x14 | `mHDir` | *[O]*; *[R]* ctor (MakeTransitionObject passes -1 / 1 / 0); *[U]* Draw: x offset = mHDir * (1 - amount) * 640 (lwc1 + cvt.s.w) |
| 0x18 | `mVDir` | *[O]*; *[R]* ctor; *[U]* Draw: y offset = mVDir * (1 - amount) * -480 (lwc1 + cvt.s.w) |

### `cCircle_TObj`

| Offset | Member | Evidence |
|---|---|---|
| 0x04 | `mScreenColour` | *[O]*; *[R]* both ctors; *[U]* Draw passes its address to the rectangle and vertex helpers (drawRect, InitVertex__FR9tBxVertexffRC5tARGB) |
| 0x14 | `mOriginX` | *[O]*; *[R]* ctor (rand % 1000) * 0.64, cCircle_TObj::cCircle_TObj originX; *[U]* Draw (lwc1) |
| 0x18 | `mOriginY` | *[O]*; *[R]* ctor (rand % 1000) * 0.48, cCircle_TObj::cCircle_TObj originY; *[U]* Draw (lwc1) |
