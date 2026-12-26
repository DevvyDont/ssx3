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

## tMapLocation's members

One map location / event (On Tour tMapLocation, 0x64; retail 0x6C). The goal tables kPeakRaceLocations [3][4]
(race), kPeakFreestyleLocations [3][5] (freestyle) and kPeakFreerideLocations [3][8] (freeride) are arrays of it;
onWidgetEvent copies the picked entry into cUITemplate_MAP::mSelectedLocation, isMapEventCompleted takes one by
value.

- `location` (0x00): [O] eBELocationID; [U] the track (isMapEventCompleted: 23 never completes)
- `gameMode` (0x04): [O] eBEGameMode
- `gameEvent` (0x08): [O] eBEGameEvent; [U] the event kind (isMapEventCompleted: 4, 5 = peak events)
- `disableInSingleEvent` (0x0C): [O] (bool)
- `useLocationAsLabel` (0x10): [O] (bool); [U] setupLocationInfo: use the track's name as the label
- `labelName[30]` (0x14): [O]; [U] the location widget's hash name / label
- `eventDescriptionStr[35]` (0x32): [O]; [U] setupLocationInfo's help-text key
- `pathName[20]` (0x55): [O]; [U] showEventPath(pathName)
- `unk_69[0x3]` (0x69): padding

## cUITemplate_MAP's members

- `mShowInfo` (0x000): [O] (bool); [U] setShowInfo stores it; onGainTransition / onUpdate / onWidgetEvent /
  setupLayout test it
- `mbPeakUnlocked[3]` (0x004): [O] (bool[3]); [U] setupPeakUnlock fills it; setupMenus / setupPeakInfo
- `mbEventUnlocked[4]` (0x010): [O] (bool[4]); [U] setupEventUnlock__FP15cUITemplate_MAP fills it; setupMenus
- `mbLocationUnlocked[3][3][8]` (0x020): [O] (bool; On Tour's DWARF prints [8][3][3]); [U] setupMenus fills it,
  setupLocationInfo indexes it [mPeak][mSelectedEvent][location]
- `mbLocationEventCompleted[3][3][8]` (0x140): [O] (bool); [U] setupMenus (isMapEventCompleted) fills it,
  setupLocationInfo indexes it like mbLocationUnlocked
- `mSelectedLocation` (0x260): [O]; [U] onWidgetEvent copies the picked goal-table entry here and reads location /
  gameMode / gameEvent (0x260 / 0x264 / 0x268)
- `mTransportPopupActive` (0x2CC): [O] (bool); [U] onCreateScreen 0; setupPopup / onWidgetEvent / setupLayout
- `mPopupType` (0x2D0): [O]; [U] onCreateScreen, setupPopup, setupMenuFocus
- `mMapPicType` (0x2D4): [O]; [U] onCreateScreen 0, setupMapPic
- `mFEAsyncMapFileIndex` (0x2D8): [O]; [U] setupMapPic loads the map picture file into it; onUpdate waits on it;
  onDestroyScreen releases it
- `mMapTextureSet` (0x2DC): [O] (bool); [U] setupMapPic clears it, onUpdate sets it once the texture is on mpMap
- `mMapPicAlpha` (0x2E0): [O]; [U] onUpdate fades the map picture in (lwc1/swc1)
- `mpMap` (0x2E4): [O]; [U] onCreateScreen looks the map picture up; onUpdate / setupScreenExit
- `mpScreen` (0x2E8): [O]; [U] onCreateScreen's screen argument; every widget lookup
- `mpUIState` (0x2EC): [O]; [U] onCreateScreen's state argument (the embedding screen); its engine / state stack are
  reached through it
- `mScreenExiting` (0x2F0): [O] (bool); [U] onCreateScreen 0, setupScreenExit sets it, onUpdate

## The enums

The map's enums. [O] On Tour's eMapStyle (global there; the class static mMapStyle), eMapFEStartPoint (mMapFEStart)
and cUITemplate_MAP's own eMapPicTypes, eMapPopupType, eMapSelectableEvent and eMapState, names and values. Retail
fits them: [U] onCreateScreen adds the PDA template for kMAPSTYLE_BE_SELECTPEAKEVENT, kMAPSTYLE_TRANSPORT and
kMAPSTYLE_EOE_TRANSPORT and hides the PDA buttons only for kMAPSTYLE_EOE_TRANSPORT; setupLayout titles
kMAPSTATE_SELECTPEAK "kT_240SelectPeak", kMAPSTATE_SELECTGOAL "kT_FESelPeakGoal" and kMAPSTATE_SELECTLOCATION the
race / freestyle / freeride event titles by mSelectedEvent; setupPeakGoals' goal groups are race, freestyle (5
goals), freeride and earnings; setupMapPic loads the three-peak picture (Load3PeakPic) for kMAP_3PEAK; setupPopup
gives kMAPPOPUP_TRANSPORT_NOMONEY a lone "OK" button.
