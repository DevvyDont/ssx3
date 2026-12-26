# The lobby events (include/online/onlineevent.h): where the names and the layout come from

Tags: [R] retail's constructors, destructors and allocation sizes; [U] how retail code uses the field; [P] the July 2003
preview's inline accessors; [O] SSX On Tour's PSP DWARF (names, types, order).

online::Event and its subclasses: the messages the online code (LobbyMan, BuddyMan's update, cConnMan, the setup
manager cSetupMan) posts to the front end on LobbyMan::mEventList (a std::list<online::Event*>, online/lobbyman.h);
the front-end states switch on mType and free them. Each class has a 2-slot vtable: 1 the deleting destructor, 2
clone() (a heap copy). Class names are EA's, from the July 2003 preview's linkonce sections (_vt$Q26online5Event,
_$_Q26online10ErrorEvent, clone__CQ26online15AcctLockedEvent, ...: the classes live in namespace online and their
methods are inline, so they are declared in a header). EA's header path is not known; online/ is our choice (the
online code's directory). There is no On Tour counterpart (On Tour has no online code). The real classes are online::X
with the fork's flat name as a typedef (online_X), like luno/lunotable.h; the structs not converted yet follow the
fork's Outer_Inner convention.

Retail adds five event classes the preview does not have (vtables 0x00481230, 0x004811B0, 0x00481150, 0x00481130,
0x00481110); with only one name signal each they are not declared here (see the group I report), except ChatEvent
(0x00481230), named after its "ChatEvent" allocation tag like its destructor and clone (online_ChatEvent_*), and
ServerDownEvent (0x004811B0) and PlayerInfoEvent (0x00481110), named after their vtable labels so the host can build
them as classes (their destructors and clones keep the func_ labels).

One copy of each method: retail links one out-of-line copy of each destructor and clone (dirtysock/tagsunk, the setup
lock / unlock events' in bx/bxstringctor). EA's methods were inline (the preview has them in linkonce sections,
emitted by every unit that used them and merged by the linker); src/dirtysock/tags2.cpp, which also lists them, is a
dead split (not in the splat config). Here the header has `#pragma interface`, so no unit emits a vtable or an inline
copy: the `_vt$` equates bind g++'s vtable names to the retail tables, the leaf destructors and the clones are
out-of-line definitions in dirtysock/tagsunk (the setup lock / unlock clones in bx/bxstringctor), and the inline base
destructors (~Event, ~ErrorEvent) keep their out-of-line copies as C functions under g++'s names (every derived
destructor inlines them, as in retail). bx/bxstringctor's lock / unlock destructors are g++'s implicit ones compiled
where ~Event was out of line (they only call it), so they are C functions too.

Layout: online::Event has one data member and declares the virtuals, so g++ 2.95 puts its vptr after it, at 0x4; the
subclasses append from 0x8. Every event is allocated with cMemMan_alloc(size, "NetEvent" | "NetErrorEvent" |
"ChatEvent", 0x20000000). cBXString members are one char* (bx/bxstring.h). Evidence tags: [R] the retail destructors
(slot 1) / clone (slot 2) and the allocations at the posting sites (src/dirtysock/tagsunk.cpp: LobbyMan_on*,
LobbyMan::update, cConnMan::disconnect); [U] how retail code uses the field. The destructors store online_Event_vtbl
(g++ drops the dead stores of the derived vtables), so they do not show the class tree; it comes from the types, the
sizes and the store order of the inlined constructors.

`enum tLobbyMsgCode`

Four-character codes of the LobbyApi and BuddyApi messages that are not errors, written as EA's multi-character
constants (the comment gives the ASCII, most significant byte first). Names ours, after the ASCII. [U]
LobbyMan::onconnectionmsg marks the lobby disconnected on 'disc'; LobbyMan::onchatmsg treats a 'priv' chat as a
private message; LobbyMan::onNewsRetrieved posts the news text for 'new1' and only marks the login done for 'new0';
BuddyMan::onconnect handles 'conn' (connection state) and 'auth' (login result) messages.

`enum tOnlineErrorCode`

The four-character error codes of online::ErrorEvent::mError (the lobby's replies) and online::NetErrorEvent::mError
(the disconnect reasons, '-' first), written as EA's multi-character constants: the comment gives the ASCII of the
value's bytes from the most significant down. Names ours, after the ASCII. [U] the front end's error handlers
(cFEStateNet::buildErrorPopup, cFEStateNet::getNetErrorText, cFEStateNetMessenger::showFindUserError,
cFEStateSelectPersona::handlePersonaError, cFEStateCreateStep2::handleAccountError,
cFEStateLobbyMenu::handleJoinRoomError, cFEStateLobbyMenu::handleCreateRoomError, ...) pick a popup text per code.

`namespace online`

The setup screen's update events (names ours, after their vtables' labels; [R] tag "cSetupMan::Update"). cSetupMan's
local senders (cSetupMan::sendBraggingSelection, cSetupMan::sendBraggingRule in online/setupman) and its message
handlers (cSetupMan::handleClientBragRow ... cSetupMan::handleBragUnlockMessage in online/all_in_one_network) allocate
one and push it onto LobbyMan's mEventList for the front end. Each derives from online::Event (one vtable each;
nothing shows a shared setup base).

`struct SetupLockEvent : Event`

The panel lock event: type 253, size 0xC ([R] cSetupMan::handleClientBragLock / cSetupMan::handleHostBragLock /
cSetupMan::handleBragLockAnswer allocate 0xC). Vtable online_SetupLockEvent_vtbl (0x004813E0).

`int mFlag;                      // 0x8 [R] 1 from cSetupMan::handleClientBragLock and cSetupMan::han`

mType 0x0 [R] 253; vptr 0x4 [R] online_SetupLockEvent_vtbl

- `int mFlag`: 0x8 [R] 1 from cSetupMan::handleClientBragLock and cSetupMan::handleHostBragLock; 0 from
  cSetupMan::handleBragLockAnswer

`struct SetupUnlockEvent : Event`

The panel unlock event: type 254, size 0xC ([R] cSetupMan::handleClientBragUnlock / cSetupMan::handleHostBragUnlock /
cSetupMan::handleBragUnlockMessage allocate 0xC). Vtable online_SetupUnlockEvent_vtbl (0x004813C0).

`int mFlag;                      // 0x8 [R] 1 from cSetupMan::handleClientBragUnlock and`

mType 0x0 [R] 254; vptr 0x4 [R] online_SetupUnlockEvent_vtbl

- `int mFlag`: 0x8 [R] 1 from cSetupMan::handleClientBragUnlock and cSetupMan::handleHostBragUnlock; 0 from
  cSetupMan::handleBragUnlockMessage

`struct SetupRowEvent : Event`

The bragging-rights row event: type 251, size 0x10, vtable online_SetupRowEvent_vtbl ([R]
cSetupMan::sendBraggingSelection, cSetupMan::handleClientBragRow, cSetupMan::handleHostBragRow and
cSetupMan::handleBragRowMessage allocate 0x10).

`int mFlag;                      // 0x8 [R] 1 from cSetupMan::handleClientBragRow and cSetupMan::hand`

mType 0x0 [R] 251; vptr 0x4 [R] online_SetupRowEvent_vtbl

- `int mFlag`: 0x8 [R] 1 from cSetupMan::handleClientBragRow and cSetupMan::handleHostBragRow; 0 from
  cSetupMan::sendBraggingSelection and cSetupMan::handleBragRowMessage
- `int mRow`: 0xC [R] the highlighted row (the menu's current row, or the message's)

`struct SetupRuleEvent : Event`

The race-rule event: type 252, size 0x14, vtable online_SetupRuleEvent_vtbl ([R] cSetupMan::sendBraggingRule,
cSetupMan::handleClientBragRule, cSetupMan::handleHostBragRule and cSetupMan::handleBragRuleMessage allocate 0x14).

`int mFlag;                      // 0x8 [R] 1 from cSetupMan::handleClientBragRule and cSetupMan::han`

mType 0x0 [R] 252; vptr 0x4 [R] online_SetupRuleEvent_vtbl

- `int mFlag`: 0x8 [R] 1 from cSetupMan::handleClientBragRule and cSetupMan::handleHostBragRule; 0 from
  cSetupMan::sendBraggingRule and cSetupMan::handleBragRuleMessage
- `int mRuleSlot`: 0xC [R] the rule slot
- `int mRuleValue`: 0x10 [R] its new value

`namespace online`

online::ErrorEvent: type 258, size 0xC ([R] online::ErrorEvent::clone allocates 0xC). Vtable online_ErrorEvent_vtbl
(0x00481290).

`int mError;                     // 0x8 [R] clone copies it; [U] a four-character code ('time', 'dnsf`

mType 0x0 [R] 258 (kNetEvent_Error); vptr 0x4 [R] online_ErrorEvent_vtbl

- `int mError`: 0x8 [R] clone copies it; [U] a four-character code ('time', 'dnsf' from LobbyMan::update) or the
  LobbyApi reply's error (LobbyMan::onPlayerFound ...)

`ErrorEvent(int error) : Event(kNetEvent_Error), mError(error) {}`

Inline ([R] the posting sites: the type, the vptr, the code).

`struct BuddyErrorEvent : Event`

online::BuddyErrorEvent: type 259, size 0xC ([R] LobbyMan::update allocates 0xC). Vtable online_BuddyErrorEvent_vtbl
(0x00481270). Its clone builds an ErrorEvent (type 258, online_ErrorEvent_vtbl), as in the preview. Derived from
Event: its own type (259) and nothing shared with ErrorEvent but the code word's place.

`int mError;                     // 0x8 [R] LobbyMan::update stores BuddyMan's miError; clone copies `

mType 0x0 [R] 259; vptr 0x4 [R] online_BuddyErrorEvent_vtbl

- `int mError`: 0x8 [R] LobbyMan::update stores BuddyMan's miError; clone copies it

`struct NetErrorEvent : Event`

online::NetErrorEvent: type 278, size 0xC ([R] cConnMan::disconnect allocates 0xC with the tag "NetErrorEvent").
Vtable online_NetErrorEvent_vtbl (0x00481250).

`int mError;                     // 0x8 [R] cConnMan::disconnect stores its argument (the disconnect `

mType 0x0 [R] 278 (kNetEvent_NetError); vptr 0x4 [R] online_NetErrorEvent_vtbl

- `int mError`: 0x8 [R] cConnMan::disconnect stores its argument (the disconnect reason); clone copies it

`namespace online`

online::NewsEvent: type 226, size 0xC ([R] online::NewsEvent::clone allocates 0xC). Vtable online_NewsEvent_vtbl
(0x00481210).

`cBXString mText;                // 0x8 [R] clone builds it from the source's text, the destructor de`

mType 0x0 [R] 226; vptr 0x4 [R] online_NewsEvent_vtbl

- `cBXString mText`: 0x8 [R] clone builds it from the source's text, the destructor destroys it; [U]
  LobbyMan::onNewsRetrieved posts the news text

`namespace online`

online::AcctTooYoungEvent: an ErrorEvent with code 'tooy' and the age, size 0x10 ([R] clone allocates 0x10). Vtable
online_AcctTooYoungEvent_vtbl (0x004811F0). The base is ErrorEvent: [R] the clone and the poster
(LobbyMan::onaccountcreated) store the type and the code before this class's vptr, as an inlined base ctor does.

`int mAge;                       // 0xC [R] clone copies it; [U] LobbyMan::onaccountcreated stores th`

mType 0x0 [R] 258; vptr 0x4 [R] online_AcctTooYoungEvent_vtbl; mError 0x8 [R] 'tooy' (kLobbyErr_tooy)

- `int mAge`: 0xC [R] clone copies it; [U] LobbyMan::onaccountcreated stores the reply's "AGE"

`struct AcctLockedEvent : ErrorEvent`

online::AcctLockedEvent: an ErrorEvent with code 'lock' and two strings, size 0x14 ([R] clone allocates 20). Vtable
online_AcctLockedEvent_vtbl (0x004811D0). Base ErrorEvent, as for AcctTooYoungEvent (the clone stores the type and
'lock' before the vptr).

`cBXString mDate;                // 0x0C [R] clone builds it, the destructor destroys it second`

mType 0x00 [R] 258; vptr 0x04 [R] online_AcctLockedEvent_vtbl; mError 0x08 [R] 'lock' (kLobbyErr_lock)

- `cBXString mDate`: 0x0C [R] clone builds it, the destructor destroys it second; [U] onauthentication__8LobbyManP12LobbyApiMsgT: the
  reply's "DATE"
- `cBXString mIntro`: 0x10 [R] destroyed first; [U] the reply's "INTRO" text

`namespace online`

online::ServerDownEvent: an ErrorEvent with code 'down' and the lobby server's text, size 0x10 ([R] LobbyMan::update
and the clone clone__CQ26online15ServerDownEvent allocate 0x10). Vtable online_ServerDownEvent_vtbl (0x004811B0): 2 slots, the destructor
_$_Q26online15ServerDownEvent and the clone clone__CQ26online15ServerDownEvent. Retail only: the class is named after the vtable label, the member is ours.
Base ErrorEvent, as for AcctTooYoungEvent (the poster and the clone store the type and 'down' before the vptr).

`cBXString mText;                // 0xC [R] the clone copies it, the destructor destroys it; [U] Lobb`

mType 0x0 [R] 258; vptr 0x4 [R] online_ServerDownEvent_vtbl; mError 0x8 [R] 'down' (kLobbyErr_down)

- `cBXString mText`: 0xC [R] the clone copies it, the destructor destroys it; [U] LobbyMan::update: the lobby's 'down'
  text (LobbyApi_getText)

`namespace online`

online::FindPlayerEvent: type 227, size 0x2C ([R] LobbyMan::onPlayerFound and clone allocate 44). Vtable
online_FindPlayerEvent_vtbl (0x00481190).

`cBXString mName;                // 0x08 [R] destroyed second; [U] the reply's "PERS" (persona name)`

mType 0x00 [R] 227; vptr 0x04 [R] online_FindPlayerEvent_vtbl

- `cBXString mName`: 0x08 [R] destroyed second; [U] the reply's "PERS" (persona name)
- `cBXString mRoom`: 0x0C [R] destroyed first; [U] the reply's "ROOM"
- `int mOnline`: 0x10 [U] onPlayerFound: "ADDR" > 0
- `int mAddr`: 0x14 [U] onPlayerFound: the "ADDR" number
- `tLobbyStats mStats`: 0x18 [R] clone block-copies 20 bytes; [U] "RANK" and "STAT" fields, -1 last

`FindPlayerEvent(const char* name, const char* room, int online, int addr)`

mStats is assigned after the construction ([R] onPlayerFound and clone copy it last).

`struct PingEvent : Event`

online::PingEvent: type 229, size 0x10 ([R] clone allocates 0x10). Vtable online_PingEvent_vtbl (0x00481170).

`cBXString mName;                // 0x8 [R] clone, destructor; [U] LobbyMan::onPingReceived: "NAME"`

mType 0x0 [R] 229; vptr 0x4 [R] online_PingEvent_vtbl

- `cBXString mName`: 0x8 [R] clone, destructor; [U] LobbyMan::onPingReceived: "NAME"
- `int mPing`: 0xC [R] clone copies it; [U] "PING", 32656 when the reply carried an error

`struct ChatEvent : Event`

online::ChatEvent: type 222, size 0x10 ([R] LobbyMan::postChatEvent and online::ChatEvent::clone allocate 0x10 bytes
tagged "ChatEvent"). Vtable 0x00481230 (online_ChatEvent_vtbl). Retail only (not in the preview), so the class and
member names are ours (the class after its allocation tag).

`cBXString mSender;              // 0x8 [R] LobbyMan::postChatEvent copies its sender argument (the c`

mType 0x0 [R] 222 (LobbyMan::postChatEvent, clone); vptr 0x4 [R] online_ChatEvent_vtbl

- `cBXString mSender`: 0x8 [R] LobbyMan::postChatEvent copies its sender argument (the chat line's sender, from
  LobbyMan::onchatmsg); clone copies it; destroyed second
- `cBXString mText`: 0xC [R] the message text (LobbyMan::postChatEvent's text argument); destroyed first

`ChatEvent(cBXString sender, cBXString text) : Event(222), mSender(sender), mText(text) {}`

Retail's constructor takes both strings by value (copy-constructed temporaries, destroyed after the member copies);
LobbyMan::postChatEvent and clone use it.

`namespace online`

online::PlayerInfoEvent: type 269, size 0x164 ([R] LobbyMan::handlePlayerInfoReply and the clone clone__CQ26online15PlayerInfoEvent
allocate 356). Vtable online_PlayerInfoEvent_vtbl (0x00481110): 2 slots, the destructor _$_Q26online15PlayerInfoEvent and the clone
clone__CQ26online15PlayerInfoEvent. Retail only: the class is named after the vtable label, the members after the 'onln' reply tag each is
read from. The texts are inline char arrays (strcpy'd with no length check), so the destructor only restores the base
vptr.

`char mTagM[0x20];               // 0x008 [U] the reply's "M" text`

mType 0x000 [R] 269; vptr 0x004 [R] online_PlayerInfoEvent_vtbl

- `char mTagM[0x20]`: 0x008 [U] the reply's "M" text
- `char mTagN[0x20]`: 0x028 [U] the "N" text
- `char mTagA[0x100]`: 0x048 [U] the "A" text
- `int mTagP`: 0x148 [U] the "P" number (default -1)
- `int mTagF`: 0x14C [U] the "F" number (default -1)
- `tLobbyStats mStats`: 0x150 [R] the clone block-copies 20 bytes; [U] "R", the "S" fields (wins, games played,
  disconnects), then F
