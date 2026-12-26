# cOVStateHUD1P (include/fe/ovstatehud.h): where the names and the layout come from

cOVStateHUD1P: the in-game HUD overlay state (both players' HUDs in one state): place, time, trick/boost meter,
wipeout meter, the radio's title, slope-style places, countdown, message and skip lines.
EA's source is fe/ovstatehud.cpp (the July 2003 preview's strings; On Tour's asserts name ovstatehud.cpp too).
Retail code: fe/ovstatehud (ctor 0x001E9A30 ... cOVStateHUD1P::renderMultiText 0x001F2DB0) and the out-of-line
helpers in fe/all_in_one_fe (cOVStateHUD1P::cOVStateHUD1P, the destructor, cOVStateHUD1P_renderWipeoutMeter 0x0021D9A0 ...
cOVStateHUD1P_renderNISSkipMessage 0x00220AD0).

Size 0xC98:

- [R] operator new(3224, "cOVStateHUD1P") + cOVStateHUD1P::cOVStateHUD1P(mem, engine, 0) in main/gameload; the last field the code
  touches is the float at 0xC94 (onCreateScreen, onUpdate, onRender2D).
- [O] On Tour's class is 0xCC0: its tail from mTextUberIndexLast to mNISSkipMessageFrame sits 0x20 higher
  (0x57C ... 0xCB4) and its rider infos are 0x60 instead of retail's 0x8C (no course-progress tracker).

Base: cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8) - no cFEState / cOVState: the ctors run
cUIState_cUIState and the destructor goes straight from cOVStateHUD1P_vtbl to cUIState__cUIState. Vtable
cOVStateHUD1P_vtbl (0x00474160, 24 slots: 1 dtor, 4 onCreateScreen, 12 onUpdate, 15 onRender2D, 24 handleEvent; the
rest cListNode_* / cUIState_*).

Derives from cUIState (ui/uistate.h); its own members at their retail offsets. bools are ints (ee-gcc 2.95's bool is
4 bytes). On Tour's member order maps onto retail with these differences: the 0x3C
tracker inside each rider info, the three flash-icon words at 0x160, no mEventStateAdditionalData (retail's
mRenderFlags is the word after mEventStateData: handleEvent's flag bits 0x10000 / 0x20000 / 0x40000 and the reset
mask 0xFFBDC3FF are On Tour's), 0x18-byte slope-style infos (no isTime), a second font (mpFEFont) and a divider
string (mpTimeDivider), the "switch" texture (0x470), 26 gen textures, 5x3 boost textures, the "Sphere" texture
and two extra bar configs.
Evidence tags:

- [R] retail's constructors (cOVStateHUD1P::cOVStateHUD1P, cOVStateHUD1P::cOVStateHUD1P), destructor and allocation size;
- [U] how retail code uses the field (C bodies in src/fe/ovstatehud.cpp and src/fe/all_in_one_fe.cpp; the asm of
  onUpdate / onRender2D / func_002204A0);
- [O] SSX On Tour's DWARF (class cOVStateHUD1P, tHUDRiderInfo, tBigRadioText, tSSPlaceInfo, tBarConfig,
  cTextureElement) and its debug build's onCreateScreen / handleEvent (tools/ontour_asm.py), which do the same
  stores in the same order as retail.

(No preview evidence: layout_xlate has no paired cOVStateHUD1P accessors.)
