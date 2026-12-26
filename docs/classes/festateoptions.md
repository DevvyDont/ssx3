# The options screens (include/fe/festateoptions.h): where the names and the layout come from

This header: cFEStateOptionsController, cFEStateOptionsDeviceSelect, cFEStateOptions and cFEStateOptionsSaveLoad
(the last two below).

cFEStateOptionsController: the front end's controller options screen ("22control"): per-pad vibration on/off and
default/pro button layout lists, with a short test buzz when vibration is switched on. EA's source:
d:/ssx/code/source/fe/festateoptions.cpp (preview strings); retail code: fe/festateoptions
(cFEStateOptionsController::cFEStateOptionsController ... 0x0018D108) and the default-ctor copy, the destructor and
the empty onLoseFocus in fe/all_in_one_festate (0x001DE080 ... 0x001DE0E8).

Size 0x54:
- [R] cMemMan_alloc(0x54, "cFEStateOptionsController") + cFEStateOptionsController::cFEStateOptionsController(mem,
  engine) in cFECustom_getNextState (state 31); the ctors write up to the byte at 0x50.
- [O] On Tour's class is 0x54 too, with the same members at the same offsets. Base: cFEState (no data; vtable
  cFEState_vtbl) : cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8). The ctor
  cFEStateOptionsController::cFEStateOptionsController runs cUIState_cUIState(this, pEngine), stores
  cFEStateOptionsController_vtbl (0x0046C480, 24 slots: 1 dtor, 4 onCreateScreen, 5 onDestroyScreen, 11 onLoseFocus
  cFEStateOptionsController::onLoseFocus, 12 onUpdate, 17 onPopupEvent, 19 onWidgetEvent, 20 onWidgetMenu, 21
  onWidgetPair; vtables.tsv stops at slot 10), mHashName 0x1F and mVibrateOn 0; the destructor stores cFEState_vtbl
  and runs cUIState__cUIState.

Derives from cFEState (fe/festate.h); its own members at their retail offsets. Evidence tags:
- [R] retail's constructors / destructor and allocation size;
- [P] the July 2003 preview (layout_xlate: 0x44 -> 0x48, 0x4C -> 0x50, from onUpdate and the ctor);
- [U] how retail code uses the field (the C bodies in src/fe/festateoptions.cpp and the asm);
- [O] SSX On Tour's DWARF (class cFEStateOptionsController, cUIState, cListNode): names, types and order.

## cFEStateOptionsController's members

- `mTimer[2]` (0x048): [O][P] (preview 0x44); [U] onCreateScreen zeroes both; onWidgetEvent sets pad i's to 60 when
  its test buzz starts, onUpdate counts it down
- `mVibrateOn` (0x050): [O][P] (preview 0x4C); [R] ctors 0; [U] bit 0 / bit 1 = pad 0 / pad 1 buzzing (onWidgetEvent
  sets, onUpdate clears)
- `unk_051[0x3]` (0x051): padding

## cFEStateOptionsDeviceSelect's members


cFEStateOptionsDeviceSelect: the memory-card device select screen (state id 33) for loading or saving the options /
profile from the front end (and the online quick-messages popup): a cFEMemCard with its own save / online flags.
EA's source is fe/festateoptions.cpp (the July 2003 preview's assert strings; builds/x/v2 file_hints for retail
cFEStateOptionsDeviceSelect::onCreateScreen, lines 1878 ... 1903). Retail code: fe/festateoptions (the ctor
cFEStateOptionsDeviceSelect::cFEStateOptionsDeviceSelect 0x0018D7F0 ... displayStatus 0x0018E510) and the destructor
/ engine-less ctor copy in fe/all_in_one_festate (0x001DE150, 0x001DE178).

Size 0x23C:
- [R] cMemMan_alloc(572, "cFEStateOptionsDeviceSelect") +
  cFEStateOptionsDeviceSelect::cFEStateOptionsDeviceSelect(mem, engine, cardMode, isSave, isOnline) in
  cFECustom_getNextState (fe/fecustom, four sites) and the quick-messages popup (fe/feasyncfile); the ctor writes
  0x22C ... 0x238.
- [O] On Tour 0x168 = cFEMemCard 0x164 + four bools (mIsSaveScreen, mbOnline, mIsHidden, mbChoseToSave); retail's
  bools are words: 0x22C ... 0x23C, in On Tour's order. Base: cFEMemCard (fe/fememcard.h, 0x22C) : cOVState
  (fe/ovstate.h, 0x9C) : cUIState : cListNode (vptr at 0x8). The ctor runs cFEMemCard::cFEMemCard(this, pEngine,
  cardMode), then stores cFEStateOptionsDeviceSelect_vtbl (0x0046C228, 47 slots: 1 dtor, 4 onCreateScreen, 19
  onWidgetEvent, 20 onWidgetMenu, 26 displayStatus, 33 updateDone, 37 hideActionButtons, 38 hideDeleteButton, 39
  hideMainButton; the rest cFEMemCard's / cOVState's / cUIState's) and mHashName 33. fe/fememcard.h has the
  inherited fields' evidence; only this class's own uses are noted here. Evidence tags: [R] retail's constructors /
  allocation size; [U] how retail code uses the field (this class's methods, asm and C in
  src/fe/festateoptions.cpp); [O] SSX On Tour's DWARF (class cFEStateOptionsDeviceSelect / cFEMemCard). (No preview
  evidence: layout_xlate finds no paired cFEStateOptionsDeviceSelect methods.)

- `mIsSaveScreen` (0x22C): [O] (bool); [R] the ctor's isSave; [U] onCreateScreen / onWidgetEvent / onWidgetMenu /
  displayStatus / the hide* functions pick save or load by it
- `mbOnline` (0x230): [O] (bool); [R] the ctor's isOnline; [U] updateDone asks for next-state choice 2 when it is
  set
- `mIsHidden` (0x234): [O] (bool); [R] 0; [U] hideActionButtons compares and stores the new state
- `mbChoseToSave` (0x238): [O] (bool); [R] 0; [U] onWidgetEvent sets it on a slot pick (event 5), clears it on back
  (event 6)

## cFEStateOptions's members


cFEStateOptions: the front end's options menu ("18options", state id 0x18): entries "1" ... "8" open the game,
sound, HUD, controller, save/load, network-name keyboard and device-select states; leaving with unsaved changes
first asks "save options?" (saveOptionPrompt pushes a cFEPopupOptionReset). EA's source: fe/festateoptions.cpp (see
above). Retail code: the engine ctor cFEStateOptions::cFEStateOptions (splat puts it at the end of
fe/festateoptions), cFEStateOptions::onCreateScreen ... cFEStateOptions::saveOptionPrompt in fe/festateoptions
(0x00188800 ... 0x00188E58), and the engine-less ctor and the dtor in fe/all_in_one_festate (0x001DDEE8,
0x001DDF20).

Size 0x54:
- [R] cMemMan_alloc(84, "cFEStateOptions" / "FEOptions") + cFEStateOptions::cFEStateOptions(mem, engine, reset) in
  cFECustom_getNextState (fe/fecustom), fe/festatecharsetup and fe/ovstates; the last member is the pointer at 0x50.
- [O] On Tour's class is 0x50: two bools (0x48, 0x49) then mpKeyboard (0x4C); retail's bools are words. Base:
  cFEState (no data; vtable cFEState_vtbl) : cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8). The ctor
  cFEStateOptions::cFEStateOptions runs cUIState_cUIState(this, pEngine), stores mHashName 0x18 and
  cFEStateOptions_vtbl (0x0046C7C0, 24 slots: 1 dtor, 4 onCreateScreen, 8 onInputBegin, 17 onPopupEvent, 18
  onWidgetCreate, 19 onWidgetEvent, 20 onWidgetMenu; the rest cFEState's / cUIState's) and, when reset is set,
  clears flow-state entry 0x18; the dtor stores cFEState_vtbl and runs cUIState__cUIState. Evidence tags: [R]
  retail's constructors / destructor and allocation size; [U] how retail code uses the field (the C bodies in
  src/fe/festateoptions.cpp and the asm); [O] SSX On Tour's DWARF (class cFEStateOptions, cUIState): names, types
  and order. (No preview evidence: layout_xlate pairs only the dtor, which touches the vptr.)

- `mbToSaveOptionScreen` (0x048): [O] (On Tour: bool at 0x48; a word in retail); [U] onCreateScreen 0; onPopupEvent
  stores the save-options answer (1 yes, 0 no); onWidgetEvent (entry "8") then sets the custom interface's +0xC to
  0x18 when it is set
- `mbLetFrameGo` (0x04C): [O] (On Tour: bool at 0x49; a word in retail); [U] onCreateScreen 1, saveOptionPrompt 0,
  onPopupEvent 1 once answered; onWidgetMenu holds keys (returns 1) while it is 0
- `mpKeyboard` (0x050): [O] (On Tour 0x4C); [U] onWidgetEvent: entry "6" allocates the cKeyboardPopup (0x444,
  "cKeyboardPopup") into it and pushes it as a popup; event 13 (keyboard done) reads its text (+0x74) and clears it

## cFEStateOptionsSaveLoad's members


cFEStateOptionsSaveLoad: the options' save/load menu ("25saveload", state id 0x20): save options, load options, load
replay, and "new game" (a cFEPopupConfirm, kT_HELPCreateNewFilePrompt; yes resets the profile and both front-end
riders). EA's source: fe/festateoptions.cpp (see above). Retail code: fe/festateoptions (the engine ctor
cFEStateOptionsSaveLoad::cFEStateOptionsSaveLoad 0x0018D240 ... cFEStateOptionsSaveLoad::onWidgetEvent 0x0018D648)
and the engine-less ctor and the dtor in fe/all_in_one_festate (0x001DE0F0, 0x001DE128).

Size 0x4C:
- [R] cMemMan_alloc(76, "cFEStateOptionsSaveLoad") + cFEStateOptionsSaveLoad::cFEStateOptionsSaveLoad(mem, engine)
  in cFECustom_getNextState / cFECustom_getPrevState (fe/fecustom, three sites); the ctor's last store is the byte
  at 0x48.
- [O] On Tour's class is 0x4C too, with its one member (char mCurrentCtrl) at 0x48. Base: cFEState (no data) :
  cUIState (ui/uistate.h, 0x48) : cListNode (vptr at 0x8). The ctor runs cUIState_cUIState(this, pEngine), stores
  mHashName 0x20, cFEStateOptionsSaveLoad_vtbl (0x0046C3B0, 24 slots: 1 dtor, 4 onCreateScreen, 14 onPreRender2D, 17
  onPopupEvent, 18 onWidgetCreate, 19 onWidgetEvent, 20 onWidgetMenu) and clears the byte at 0x48; the dtor stores
  cFEState_vtbl and runs cUIState__cUIState. Evidence tags as for cFEStateOptions (no preview evidence: layout_xlate
  pairs only the ctor's vptr store).

- `mSaveLoadCurrentCtrl` (0x048): [O] cFEStateOptionsSaveLoad::mCurrentCtrl (char; renamed here because the flat
  struct already has cUIState::mCurrentCtrl at 0x14); [R] ctor sb 0; [U] onWidgetEvent stores mCurrentCtrl before
  the "new game" popup; onPopupEvent's yes pushes the state for (1 << it) | 0x100 (lb)
- `unk_049[0x3]` (0x049): padding
