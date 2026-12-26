# The rule screens (include/fe/festateruleselect.h): where the names and the layout come from

Tags: [R] retail's constructors, destructors and allocation sizes; [U] how retail code uses the field; [P] the July 2003
preview's inline accessors; [O] SSX On Tour's PSP DWARF (names, types, order).

cFEStateRuleSelect: the rule select screen (a cFEState); cFEReal creates it with cMemMan_alloc(156,
"cFEStateRuleSelect"). Size 0x9C [R] (the retail allocation; On Tour's is the same). Derives from cFEState
(fe/festate.h); member names, order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access
in the methods falls on a member start. Enums and bools are words; members of class type are byte arrays (type in the
comment).

`signed char* mpGameEventMapping; // 0x048 [O] the event's rules (kRule_...), one per row`

cFEState (fe/festate.h, no data of its own; [R] the destructor stores cFEState_vtbl), on top of cUIState
(ui/uistate.h, 0x48) --- cFEStateRuleSelect

- `signed char* mpGameEventMapping`: 0x048 [O] the event's rules (kRule_...), one per row
- `int mCurrentMenuEnableState`: 0x04C [O]
- `char mcArraySize`: 0x050 [O] the number of rows
- `char mcRuleConflictRefTable[15]`: 0x051 [O] by rule: how many rules that are on rule it out
- `cUIPair* mpMenuItemTable[15]`: 0x060 [O]

`struct cUIMenu`

cBraggingRightsMenu: one player's column of the bragging-rights screen (a cUIMenu, its group and up to eight list
boxes, one per rule). Embedded twice in cFEStateBraggingRights. Size 0x34: [R]
cFEStateBraggingRights::cFEStateBraggingRights constructs mMenuCtrl[2] with a 0x34 stride (0x6D0, 0x704;
cFEStateBraggingRights's next member is at 0x738); [O] On Tour's class is 0x34 too. It has virtuals (EA's
~cBraggingRightsMenu): g++ 2.95 puts the vptr after the data, at 0x30. [R] the ctor
cBraggingRightsMenu::cBraggingRightsMenu (fe/festateruleselect 0x001926F0) stores its vtable _vt$19cBraggingRightsMenu
= cBraggingRightsMenu_vtbl (1 slot: the destructor _$_19cBraggingRightsMenu, in fe/all_in_one_festate) at 0x30 and
zeroes 0x0, 0x4, the eight list boxes, 0x28 and 0x2C.

- `cUIMenu* mpPlayerMenu`: 0x000 [O]; [R] 0; [U] setMenuItemColor reads it
- `cUIGroup* mpGroup`: 0x004 [O]; [R] 0; [U] cFEStateBraggingRights::onWidgetCreate stores the player's group
- `cUIListBox* mpListBox[8]`: 0x008 [O]; [R] all 0 (loop from 0x24 down); [U] setConfirmed / setMenuItemColor /
  setEnableItem walk them, findListBoxP searches them, onWidgetCreate stores them
- `int mbConfirmed`: 0x028 [O] (bool); [R] 0; [U] setConfirmed stores it; cFEStateBraggingRights's onGainFocus /
  onWidgetEvent / onWidgetMenu / updateConfirmedState test it
- `int mcItemEnableFlag`: 0x02C [O]; [R] 0; [U] setEnableFlag stores it, isItemEnable / setEnableItem test its bits

`cBraggingRightsMenu()`

0x030: the vptr. [R] _vt$19cBraggingRightsMenu cBraggingRightsMenu_vtbl (the ctor; the dtor stores it again):

`enum { kNotFound = -1 }`

findListBoxP's "not one of mine" result (names ours): [U] cBraggingRightsMenu::findListBoxP returns it when no
mpListBox entry matches.

`enum eBRAGRIGHTs`

EA's eBRAGRIGHTs: one bragging-rights rule (cFEStateBraggingRights::updateBE's `which`, the rule ids of
cFEStateBraggingRights::mpGameEventMapping). [O] On Tour's enum eBRAGRIGHTs, names and values; [U] retail fits:
updateBE / cFEStateBraggingRights::getBEData write / read the other player's HeadStartSecs (0), StartFullBoost (1),
FastRecovery (2) and StartingPoints (7) (tBEBraggingRights, be/beintoption.h) and the player's own NoUberTricks (3),
LooseAdrenalin (4), Level1Character (5) and HalfPoints (6); onCreateScreen fills rule 0 with Off / 5s .. 20s, rule 7
with Off / 3000 / 5000 and the others with No / Yes.

`struct cFEStateNetHelpPopup`

cFEStateBraggingRights: the online "bragging rights" screen (state id 20): two player columns of rule list boxes that
both players confirm before an online race; the rule rows come from one of six game-event mapping tables. EA's source
is fe/festateruleselect.cpp (+ fe/festateruleselect.h): builds/x/v2 file_hints for retail
cFEStateBraggingRights::onCreateScreen (lines 887 ... 934, header line 182). Retail code: the ctor at the end of
fe/festateruleselect (0x00192D00), the methods in fe/festateruleselect (0x00192D80 ... 0x001941B0) and the out-of-line
inlines in fe/all_in_one_festate (0x001DF470 ... 0x001DF578).

Size 0x73C: [R] cMemMan_alloc(1852, "cFEStateBraggingRights") + cFEStateBraggingRights::cFEStateBraggingRights(mem,
engine) in cFECustom_getNextState (fe/fecustom) and fe/feasyncfile; the ctor writes mMenuCtrl at 0x6D0 / 0x704 and
0x738. [O] On Tour 0xB4 = a 0x48 cFEState base + mMenuCtrl[2] (0x68) + mpGameEventMapping. Retail's base is
cFEStateNet (0x6D0; On Tour has no cFEStateNet), so the same two members sit at 0x6D0 and 0x738. Base: cFEStateNet
(fe/festatenet.h, 0x6D0) : cUIState : cListNode (vptr at 0x8); see that header for the inherited fields' evidence. The
ctor runs cFEStateNet::cFEStateNet(this, pEngine, 0), stores cFEStateBraggingRights_vtbl (0x0046AF68, 32 slots: 1
dtor, 4 onCreateScreen, 6 onGainFocus, 7 onGainTransition, 12 onUpdate, 13 onMenuGainFocus, 15 onRender2D, 17
onPopupEvent, 18 onWidgetCreate, 19 onWidgetEvent, 20 onWidgetMenu, 24 handleEvent, 25
cFEStateBraggingRights::fillHelpPopup, 31 cFEStateBraggingRights::onNetEvent; the rest cFEStateNet's / cUIState's),
constructs both menus and stores mHashName 20. Evidence tags: [R] retail's constructor / allocation size; [U] how
retail code uses the field (C bodies in src/fe/festateruleselect.cpp, src/fe/fepopupmisc.cpp, and the asm); [O] SSX On
Tour's DWARF (class cFEStateBraggingRights, cBraggingRightsMenu): names, types and order.

`cBraggingRightsMenu mMenuCtrl[2]; // 0x6D0 [O]; [R] cBraggingRightsMenu::cBraggingRightsMenu x2 (0x6`

cUIState (ui/uistate.h, 0x48): the vptr at 0x008: [R] _vt$11cFEStateNet cFEStateNet_vtbl, stored by
cFEStateNet::cFEStateNet/cFEStateNet::cFEStateNet; subclasses store theirs after calling it cFEStateBraggingRights's
notes on cUIState's fields: mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor
(cMemMan_alloc(..) + ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack mpParentState: [U]
cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent) mpScreen: [U] cUIEngine_addScreenByHashName
result (onCreateScreen overrides), cUIScreen::getObjectByHashName(mpScreen, ...) everywhere mUserNum: [R] cUIState
ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb) cFEStateNet (fe/festatenet.h, 0x6D0) --- cFEStateBraggingRights

- `cBraggingRightsMenu mMenuCtrl[2]`: 0x6D0 [O]; [R] cBraggingRightsMenu::cBraggingRightsMenu x2 (0x6D0, 0x704); [U]
  onWidgetCreate stores each column's group and list boxes; onGainFocus / onWidgetEvent / onWidgetMenu /
  updateConfirmedState test mbConfirmed (0x6F8 / 0x72C); onCreateScreen / cFEStateBraggingRights::onNetEvent index the
  list boxes
- `signed char* mpGameEventMapping`: 0x738 [O]; [R] 0; [U] onCreateScreen picks one of six rule-id byte tables
  (cFEStateBraggingRights_raceRuleList ... cFEStateBraggingRights_rivalPointsRuleList) by game mode; onCreateScreen /
  onWidgetEvent / cFEStateBraggingRights::onNetEvent read rule ids from it (lb; EE char is signed)

`enum { kNoRule = -1 }`

A row without a rule in mpGameEventMapping (names ours): [U] onWidgetEvent and cFEStateBraggingRights::onNetEvent skip
updateBE for it.

`enum { kCancelChallengePopup = 2104 }`

The miMiscData of the "cancel challenge" popup (names ours): [U] onWidgetEvent tags the popup it opens with
kT_POPUPCMNCancelChallenge with it; onPopupEvent hands that popup's events to
cFEStateBraggingRights::onCancelChallengePopupEvent.
