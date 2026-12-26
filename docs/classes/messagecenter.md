# The message center (include/fe/messagecenter.h): where the names and the layout come from

The in-game message center (EA's d:/ssx/code/source/fe/messagecenter.cpp, preview assert strings; retail keeps its
code in fe/messagecenter 0x1E12F0-0x1E5AA0). Two UI states live here:

cOVState_MESSAGECENTER: the overlay listing the saved messages (screen "112messagecenter": From / Subject / Number
columns, unread-mail and FAQ icons, a scrollable "MenuFroms" menu). EA's name from the preview's linkonce sections
(__22cOVState_MESSAGECENTERP9cUIEngine12tOVStateEnum, _$_22cOVState_MESSAGECENTER). Size 0x180: the overlay
factory (cOVStateManager_triggerOverlay, fe/ovstates.cpp) does operator new(0x180, "cOVStateOverlay") and
calls the out-of-line constructor cOVState_MESSAGECENTER::cOVState_MESSAGECENTER(this, pEngine, 0x22). Derives from
cOVState (fe/ovstate.h, 0x9C). Retail vtable cOVState_MESSAGECENTER_vtbl (stored by
cOVState_MESSAGECENTER::cOVState_MESSAGECENTER after cOVState's cOVState_vtbl; destructor
cOVState_MESSAGECENTER__cOVState_MESSAGECENTER in fe/all_in_one_fe).

cOVState_ViewPopup: the popup that shows one message (screen "113ViewMessage"), pushed by
cOVState_MESSAGECENTER (cOVState_MESSAGECENTER::openViewPopup: cMemMan_alloc(0x70, "cOVState_ViewPopup") +
constructor cOVState_ViewPopup::cOVState_ViewPopup(this,
pEngine, pParent, message, number)). Size 0x70. Base cUIState (ui/uistate.h, 0x48) (it is not a cOVState: the
constructor is cUIState(cUIEngine*, cUIState*) cUIState_cUIState1 and nothing stores 0x48..0x9C as cOVState does).
Retail vtable cOVState_ViewPopup_vtbl (destructor cOVState_ViewPopup__cOVState_ViewPopup in fe/all_in_one_fe).

Derives from cOVState (fe/ovstate.h); its own members at their retail offsets. There is no SSX On Tour DWARF for
these classes and the preview keeps no accessors, so the own members carry [R]/[U]
evidence only; widget pointers are named after the UI object onWidgetCreate binds to them (names read from the
retail ELF). Evidence tags:
  [R] retail's constructors: cUIState(cUIEngine*) cUIState_cUIState / cUIState(cUIEngine*, cUIState*)
cUIState_cUIState1,
      cOVState(cUIEngine*, tOVStateEnum) (inlined in cOVState_MESSAGECENTER::cOVState_MESSAGECENTER),
cOVState_MESSAGECENTER::cOVState_MESSAGECENTER, cOVState_ViewPopup::cOVState_ViewPopup, and the
      allocation sizes above;
  [P] the July 2003 preview's inline accessors (inherited cUIState/cOVState fields only; see ui/uistate.h);
  [U] how retail code uses the field;
  [O] SSX On Tour's DWARF for the inherited cListNode / cUIState / cOVState members (see fe/ovstate.h).

## cOVState_MESSAGECENTER's members

Inherited: cUIState (ui/uistate.h, 0x48): the vptr at 0x008: [R] cOVState_MESSAGECENTER_vtbl, stored by
cOVState_MESSAGECENTER::cOVState_MESSAGECENTER (after cOVState's cOVState_vtbl) cOVState_MESSAGECENTER's notes on
cUIState's fields: mpEngine: [R] the ctor's engine argument; [U] cUIEngine_addScreenByHashName
(cOVState_MESSAGECENTER::onCreateScreen), cUITextureBank::getElementByHashname(mpEngine + 0x58, hash) in the ctor
miMiscData: [U] here the opening mode: the ctor stores 0/1 (hint 7 not yet / already seen, isMessageFlagSet(7)) or 2
(cOVState_MESSAGECENTER_openRequest set); onCreateScreen/onDestroyScreen/onGainFocus switch on it cOVState
(fe/ovstate.h, 0x9C)

- `cUIThing* mpUnreadMail[kNumRows];` 0x09C: [R] ctor zeroes 8; [U] onWidgetCreate
  (cOVState_MESSAGECENTER::onWidgetCreate): widgets "UnreadMail%d";
  cOVState_MESSAGECENTER::fillRows/cOVState_MESSAGECENTER::fillRow show/hide row i's
- `cUIIcon* mpFAQIcon[kNumRows];` 0x0BC: [R] zeroed; [U] widgets "FAQIcon%d"; cOVState_MESSAGECENTER::fillRow sets
  them to the folder / minus-folder / question-mark texture (mpFolderElem ...)
- `cUIText* mpFrom[kNumRows];` 0x0DC: [R] zeroed; [U] widgets "From%d"; cOVState_MESSAGECENTER::fillRow
  cUIText::setUnicodeStringByID and stores the message id in the widget's word at 0x18
- `cUIText* mpSubject[kNumRows];` 0x0FC: [R] zeroed; [U] widgets "Subject%d" (vt slot 27 called with 1 on creation);
  cOVState_MESSAGECENTER::fillRow / cOVState_MESSAGECENTER::setRowSubject set the subject text
- `cUIText* mpNumber[kNumRows];` 0x11C: [R] zeroed; [U] widgets "Number%d"; cOVState_MESSAGECENTER::fillRow
  cUIText::setAsciiString("%d.")
- `cUIText* mpTotalMessagesLabel;` 0x13C: [R] zeroed; [U] widget "TotalMessagesLabel";
  cOVState_MESSAGECENTER::showMessageCounts prints the count (kT_OVRCMNTotalMsg)
- `cUIText* mpUnreadMessagesLabel;` 0x140: [R] zeroed; [U] widget "UnreadMessagesLabel";
  cOVState_MESSAGECENTER::showMessageCounts (kT_OVRCMNUnread)
- `cUIMenu* mpMenu;` 0x144: [R] zeroed; [U] widget "MenuFroms"; cUIMenu::setScrollableMenu
  (cOVState_MESSAGECENTER::onCreateScreen, cOVState_MESSAGECENTER::fillRows), cUIMenu::setSelectedByIndex
  (cOVState_MESSAGECENTER::onGainFocus); its byte 0x95 is read/written as the selected row
  (cOVState_MESSAGECENTER::updateButtons, cOVState_MESSAGECENTER::deleteMessage,
  cOVState_MESSAGECENTER::onWidgetEvent)
- `cUIThing* mpNoMessage;` 0x148: [U] widget "NoMessage" (hidden on creation, vt slot 9); not zeroed by the ctor
- `cUIThing* mpButtonSquare;` 0x14C: [R] zeroed; [U] widget named by cOVState_MESSAGECENTER_squareButtonName
  ("ps2sq"); cOVState_MESSAGECENTER::updateButtons / cOVState_MESSAGECENTER::fillRows show or hide it
- `cUIThing* mpButtonText3;` 0x150: [R] zeroed; [U] widget "btext3"; shown/hidden with mpButtonSquare
- `cUIThing* mpButtonCross;` 0x154: [R] zeroed; [U] widget named by cOVState_MESSAGECENTER_crossButtonWidgetName
  ("ps2x"); cOVState_MESSAGECENTER::fillRows
- `cUIText* mpButtonText1;` 0x158: [R] zeroed; [U] widget "btext1"; cOVState_MESSAGECENTER::updateButtons sets
  kT_BTNView / Expand / Collapse
- `cUIThing* mpArrowUp;` 0x15C: [R] zeroed; [U] widget "arr_up"; cOVState_MESSAGECENTER::updateScrollArrows shows it
  when mScrollOffset != 0
- `cUIThing* mpArrowDown;` 0x160: [R] zeroed; [U] widget "arr_down"; cOVState_MESSAGECENTER::updateScrollArrows
  shows it while rows remain below
- `const cTextureElement* mpFolderElem;` 0x164: [R] = the texture bank's "folder" element; [U] fillRow
- `const cTextureElement* mpMinusFolderElem;` 0x168: [R] = the texture bank's "minus folder" element; [U] fillRow
- `const cTextureElement* mpQuestionMarkElem;` 0x16C: [R] = the texture bank's "questmark" element; [U] fillRow
- `int mbMessageDeleted;` 0x170: [U] onWidgetEvent (cOVState_MESSAGECENTER::onWidgetEvent) event 7 stores 0, then 1
  once cOVState_MESSAGECENTER::deleteMessage has removed the selected message (removeMessageAt); onWidgetMenu
  (cOVState_MESSAGECENTER::onWidgetMenu) event 8 returns it != 0; not set by the ctor (name is a guess from that
  use)
- `int mScrollOffset;` 0x174: [U] onCreateScreen zeroes it; onWidgetMenu event 4 stores the menu's value;
  cOVState_MESSAGECENTER::fillRows / cOVState_MESSAGECENTER::updateScrollArrows / cOVState_MESSAGECENTER::fillRow
  offset the rows by it (lw; cOVState_MESSAGECENTER::fillRows also reads its low byte with lbu for the menu's byte
  0x98)
- `int unk_178;` 0x178: no access seen (placed by the 0x180 size)
- `cUIScreen* mpMessageScreen;` 0x17C: [U] onCreateScreen (cOVState_MESSAGECENTER::onCreateScreen) stores the
  "112messagecenter" screen (cUIEngine_addScreenByHashName, then cUIScreen::playFrame);
  cOVState_MESSAGECENTER::openViewPopup pushes onto its mpState's engine's state stack; onWidgetEvent plays its
  "TransitionOut" frame

## cOVState_ViewPopup's members

Inherited: cUIState (ui/uistate.h, 0x48): the vptr at 0x008: [R] cOVState_ViewPopup_vtbl, stored by
cOVState_ViewPopup::cOVState_ViewPopup and the destructor cOVState_ViewPopup__cOVState_ViewPopup
cOVState_ViewPopup's notes on cUIState's fields: mpEngine: [R] the ctor's engine argument (the message center's
mpEngine); [U] cUIEngine_addScreenByHashName (cOVState_ViewPopup::onCreateScreen) mpParentState: [R] the ctor's
parent argument (the cOVState_MESSAGECENTER); [U] cOVState_ViewPopup::onWidgetEvent /
cOVState_ViewPopup::showNextMessage send it onPopupEvent(this, 0x14) mpScreen: [U] onCreateScreen
(cOVState_ViewPopup::onCreateScreen) stores the "113ViewMessage" screen

- `cUIText* mpNumberLabel;` 0x048: [R] cOVState_ViewPopup::cOVState_ViewPopup zeroes it; [U] onWidgetCreate
  (cOVState_ViewPopup::onWidgetCreate): widget "NumberLabel"
- `cUIText* mpNumber;` 0x04C: [R] zeroed; [U] widget "Number"; cOVState_ViewPopup::fillMessage prints the message
  number
- `cUIText* mpFrom;` 0x050: [R] zeroed; [U] widget "From"; cOVState_ViewPopup::fillMessage
  cUIText::setUnicodeStringByID
- `cUIText* mpSubject;` 0x054: [R] zeroed; [U] widget "Subject"; cOVState_ViewPopup::setSubject /
  cOVState_ViewPopup::setVariantSubject set it
- `cUIText* mpMessageLine0;` 0x058: [R] zeroed; [U] widget "MessageLine0"; cOVState_ViewPopup::setBody sets the body
  text
- `cUIThing* mpButtonSquare;` 0x05C: [R] zeroed; [U] widget named by cOVState_MESSAGECENTER_squareButtonName
  ("ps2sq"); cOVState_ViewPopup::fillMessage shows/hides it
- `cUIThing* mpDeleteMessage;` 0x060: [R] zeroed; [U] widget "MV_DeleteMessage"; cOVState_ViewPopup::fillMessage
  shows/hides it
- `cUIText* mpKeepMessage;` 0x064: [R] zeroed; [U] widget "MV_KeepMessage"; cOVState_ViewPopup::fillMessage sets
  kT_BTNKeepMsg
- `int miMessage;` 0x068: [R] the ctor's 4th argument; [U] index into the message list messageCenter_messageTable
  (cOVState_ViewPopup::fillMessage, cOVState_ViewPopup::onWidgetMenu); cOVState_ViewPopup::showNextMessage steps it
  to the next message
- `int miNumber;` 0x06C: [R] the ctor's 5th argument; [U] cOVState_ViewPopup::fillMessage prints it with "%d"
  (str_pct_d_j); cOVState_ViewPopup::showNextMessage increments / recomputes it
