# The buddy messenger (include/fe/festatenetmessenger.h): where the names and the layout come from

Tags: [R] retail's constructors, destructors and allocation sizes; [U] how retail code uses the field; [P] the July 2003
preview's inline accessors; [O] SSX On Tour's PSP DWARF (names, types, order).

cFEStateNetMessenger: the online messenger (buddy list) screen, a cFEStateNet. It finds users by name, keeps the buddy
names it shows in a vector and opens the read-message / challenge popups from it. EA source
d:/ssx/code/source/fe/festatenetmessenger.cpp (an assert string of the July 2003 preview).

Size 0x6FC: the cFEStateNet method cFEStateNet::openMessenger allocates it with cMemMan_alloc(0x6FC,
"cFEStateNetMessenger") and constructs it with cFEStateNetMessenger::cFEStateNetMessenger(mem, mpEngine, self); the
constructor stores up to 0x6F8. Constructor cFEStateNetMessenger::cFEStateNetMessenger (cFEStateNet ctor
cFEStateNet::cFEStateNet, then vtable cFEStateNetMessenger_vtbl, mHashName 0x46 and its members), destructor
cFEStateNetMessenger__cFEStateNetMessenger. Methods: fe/festatenetmessenger 0x1A3DC8-0x1A7390 (43 functions) and the
slots of cFEStateNetMessenger_vtbl.

Derives from cFEStateNet (fe/festatenet.h); its own members at their retail offsets. No EA member names exist for this
class (no On Tour DWARF, no preview accessors): the own fields are named from their retail use. Evidence tags: [R]
retail's constructor cFEStateNetMessenger::cFEStateNetMessenger / destructor
cFEStateNetMessenger__cFEStateNetMessenger (and cFEStateNet's, see fe/festatenet.h); [P] the July 2003 preview (see
fe/festatenet.h); [U] how retail code uses the field; [O] SSX On Tour's DWARF for the cListNode/cUIState base only.

`cBXString mszFoundName;         // 0x6D0 [R] cBXString: cFEStateNetMessenger::cFEStateNetMessenger s`

cUIState (ui/uistate.h, 0x48): the vptr at 0x008: [R] cFEStateNetMessenger_vtbl (vtables.tsv; 35 slots), stored by
cFEStateNetMessenger::cFEStateNetMessenger after the cFEStateNet ctor and by the destructor
cFEStateNetMessenger__cFEStateNetMessenger cFEStateNetMessenger's notes on cUIState's fields: mHashName: [P]
cUIState::getHashName (ui/uistate.h); [R] cFEStateNetMessenger::cFEStateNetMessenger stores 0x46 mpEngine: [R] the
ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) + ctor(mem, mpEngine)); mpEngine +
0x18 = the state stack mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
cUIScreen::getObjectByHashName(mpScreen, ...) everywhere mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet
stores 0 (sb) cFEStateNet (fe/festatenet.h, 0x6D0) --- cFEStateNetMessenger

- `cBXString mszFoundName`: 0x6D0 [R] cBXString: cFEStateNetMessenger::cFEStateNetMessenger stores the empty-string
  rep cBXString_EmptyString, the dtor destroys it; [U] cFEStateNetMessenger::showUserFoundPopup copies a find result's
  name (result + 0x8) into it and shows "kT_POPUP279UserFound" with it as option 0;
  cFEStateNetMessenger::onFoundUserPopupEvent (that XX
- `cBXString mszSearchName`: 0x6D4 [R] cBXString (as above); [U] cFEStateNetMessenger::startFindUser stores the name
  typed in the keyboard and submits the find ("kT_POPUP231SubmittingFind", LobbyMan::findPlayer);
  cFEStateNetMessenger::showFindUserError prints it into "kT_POPUP279InvalidName"
- `int mbFoundOnline`: 0x6D8 (name ours) [U] cFEStateNetMessenger::showUserFoundPopup copies the find result's online
  flag (online_FindPlayerEvent::mOnline); no read seen
- `int mLastRefreshFrame`: 0x6DC [R] 0; [U] onUpdate override cFEStateNetMessenger::onUpdate: when 1..59 frames have
  not passed since it (frame counter cAppMan_TheAppMan + 0x18) it only updates, else it stores the frame and rebuilds
  the list (cFEStateNetMessenger::redrawList)
- `cBXString mszShownName`: 0x6E0 (name ours) [R] cBXString (as above); [U] cFEStateNetMessenger::showBuddyDetails
  copies the shown buddy's roster name into it (cBXString_operatorE1)
- `vector<cBXString*> mNames`: 0x6E4 [R] zeroed by cFEStateNetMessenger::cFEStateNetMessenger, freed by
  cFEStateNetMessenger__cFEStateNetMessenger after cFEStateNetMessenger::clearNames destroys every element; [U]
  cFEStateNetMessenger::appendFlaggedNames / cFEStateNetMessenger::rebuildNameList push_back cMemMan_alloc(4,
  "cBXString") copies of the session's buddy names,
  cFEStateNetMessenger::hasName/cFEStateNetMessenger::findNameIndex/cFEStateNetMessenger::findNameIndexByString search
  it by name
- `int miScrollOffset`: 0x6F4 [R] 0; [U] cFEStateNetMessenger::onWidgetMenu (onWidgetMenu override) stores the list's
  new top row (event 4), cFEStateNetMessenger::getNameIndexForRow returns it + row,
  cFEStateNetMessenger::onWidgetEvent adds it to the selected row
- `int miSelectedIndex`: 0x6F8 [R] -1; [U] cFEStateNetMessenger::selectPendingBuddy stores the index of the session's
  first pending name (cFEStateNetMessenger::findNameIndexByString) or -1; cFEStateNetMessenger::onInputBegin passes it
  to cFEStateNetMessenger::selectMenuItem

`enum`

The ids the messenger's keyboard popups carry (the keyboard's miMiscData; names ours). [U]
cFEStateNetMessenger::onWidgetEvent opens the find-user keyboard with kKeyboardFindUser; cFEStateNet's read-or-reply
cFEStateNet::openPlayerMessages opens the reply keyboard with kKeyboardMessage;
cFEStateNetMessenger::handleKeyboardText dispatches on them.

`enum`

A buddy row's status icon (cFEStateNetMessenger::setRowStatusIcon's state; names ours). [U]
cFEStateNetMessenger::setRowStatusIcon shows "IconBlocked%02d" for kRowIconBlocked, "IconMessage%02d" for
kRowIconMessage and "IconChallenge%02d" for kRowIconChallenge, and none for any other value.

`enum`

A buddy's row class (cFEStateNetMessenger::getBuddyStatus's result; names ours). [U]
cFEStateNetMessenger::getBuddyStatus returns kBuddyFlagged for a roster entry with flag 0x100000
(BuddyMan::isTempEntry), kBuddyOnline when isOnline__8BuddyMani reports it online, else kBuddyOffline;
cFEStateNetMessenger::colourRow colours the row grey, light blue or dark blue by it.

`virtual void onFoundUserPopupEvent(void* popup, int event);                 // 33`

Its own virtuals, slots 33-35 of cFEStateNetMessenger_vtbl:

`virtual void publishPresence()`

Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
