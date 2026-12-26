# cUITemplate_MAP (include/fe/uitemplatemap.h): where the names and the layout come from

cUITemplate_MAP: the mountain-map template (peaks, event groups and locations with their unlock / completed state,
the selected location's info panel, the map picture, the transport popup). It is not a state: the screens that
show the map embed one and forward their virtuals to it with its address: cFEStateEventSelect (fe/festateload.h,
at 0x48) and cOVState_TRANSPORT (fe/ovstatetransport.h, at 0x9C). Its class statics are globals:
cUITemplate_MAP::mMapStyle (cUITemplate_MAP_mMapStyle, D_004A2594), mMapState (D_004A259C), mSelectedEvent
(D_004A25A0), mPeak (D_004A25A4) and On Tour's mMapFEStart (by position cUITemplate_MAP_mMapFEStart, which the FE state factories
set next to mMapStyle).
EA's source file is not known (no assert of its own); retail code: fe/uitemplatemap (0x00200700 ... 0x00208438) and
cUITemplate_MAP::init in fe/uitemplatemap (0x002006B8, statics only).

Size 0x2F4:

- [R] cOVState_TRANSPORT is 0x390 (operator new(912, "cOVStateOverlay") in cOVStateManager_triggerOverlay) with the
  template at 0x9C and nothing after it (On Tour: cOVState 0x90 + cUITemplate_MAP), so 0x390 - 0x9C = 0x2F4;
  cFEStateEventSelect, the template at 0x48 and nothing after it, is cMemMan_alloc(0x33C, "cFEStateEventSelect")
  (cFECustom_getNextState / getPrevState, cFEStateChallengePopup::onWidgetEvent): 0x33C - 0x48 = 0x2F4.
- [O] On Tour's DWARF says 0x124: its 3 + 4 + 72 + 72 + 4 bools are 1 byte (retail: words) and its tMapLocation is
  0x64 (retail 0x6C, two word bools). With those, On Tour's members fill retail's 0x2F4 exactly, in On Tour's
  order, and every retail access lands on one (the highest is the word mScreenExiting at 0x2F0).

No base class and no virtual functions (no vtable; the methods are called directly).

A FLAT layout, like main/game.h: every field at its retail offset. bools are ints (ee-gcc 2.95's bool is 4 bytes).
Evidence tags:

- [R] retail's allocation sizes of the embedding classes;
- [U] how retail code uses the field (cUITemplate_MAP_* asm and C bodies);
- [O] SSX On Tour's DWARF (class cUITemplate_MAP, struct tMapLocation): names, types and order.

(No preview evidence: layout_xlate finds no paired cUITemplate_MAP methods.)
