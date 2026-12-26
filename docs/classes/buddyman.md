# BuddyMan (include/online/buddyman.h): where the names and the layout come from

Tags: [R] retail's constructors, destructors and allocation sizes; [U] how retail code uses the field; [P] the July 2003
preview's inline accessors; [O] SSX On Tour's PSP DWARF (names, types, order).

BuddyMan: the EA Online buddy-list manager (connection to the buddy server, the roster, private messages and pending
challenges). EA's class name is BuddyMan (no `c`): the July 2003 preview keeps its functor callbacks
invoke__Q28BuddyMant12BuddyFunctor1PM8BuddyMan...onconnect / onReceiveMessage / onrosterupdate / onBuddyAdd /
onBuddyDelete / onBuddySend. Its code is in EA's d:/ssx/code/source/online/lobbyman.cpp (the preview's lobbyman.cpp
string pool holds "!mBuddyMan", "BuddyMan", "state == idle", "state == connecting", "buddyapi"); this header's path
online/buddyman.h is a guess. Retail: unit dirtysock/tagsunk, 0x261008-0x263660.

Size 0xF0: BuddyMan::createInstance (the singleton creator) does operator new(0xF0, "BuddyMan", 0x20000000) and
inlines the constructor (0x40 = -1, 0xA4 = 0x15180, 0xEC = the empty cBXString rep cBXString_EmptyString, zeroes
0xAC..0xE8); the instance is D_004A3328, destroyed by BuddyMan::destroyInstance (operator delete through
_$_8BuddyMan). No base class, no vtable. The preview's BuddyMan is a smaller 0x34-byte class (operator new(0x34,
"BuddyMan")); its connect / disconnect / onconnect have the same shape, which places mpBuddyApi, mpRoster, miError,
mfTimeout, mState and mbDisconnected (preview 0x18..0x2C); retail added the connect strings in front and the vectors'
layout changed.

A FLAT layout, like main/game.h. Evidence tags: [R] the inlined constructor in BuddyMan::createInstance and the
allocation size above; [U] how retail code uses the field (BuddyMan methods, LobbyMan LobbyMan::onNewsRetrieved /
LobbyMan::update, the FE states through D_004A3328); [P] the preview's matching code (its assert strings name
`state`); no preview accessors exist for BuddyMan. STL containers (g++ 2.95 vector<T*, BXAllocator<...>>: a 4-byte
allocator, then _M_start, _M_finish, _M_end_of_storage) are the vector template below.

`template <class _Tp>`

The g++ 2.95 STL vector of BuddyMan's mMessages and mChallengers. The vector<..., BXAllocator<..>> instantiations'
out-of-line members are retail functions, e.g. _M_insert_aux ([P] preview
.gnu.linkonce.t._M_insert_aux__t6vector2ZPC15cPrivateMessageZt11BXAllocator1ZP9cBXString... and
...ZPC11cChallengerZt11BXAllocator1ZP11cChallenger...; retail vector_cPrivateMessage_M_insert_aux /
vector_cChallenger_M_insert_aux). [L] gcc-2.95.3 libstdc++/stl/stl_vector.h: with an instance allocator, vector<_Tp,
_Alloc> derives from _Vector_base -> _Vector_alloc_base<_Tp, _Alloc, false> {_Alloc _M_data_allocator; _Tp* _M_start;
_Tp* _M_finish; _Tp* _M_end_of_storage;}; BXAllocator is one word. Written flat with the element type as the only
parameter (the allocator word as an int); a unit that includes the real <vector> must not include this definition. The
preview's element types are const (vector<const cChallenger*>); BuddyMan's members drop the const, as its code deletes
and hands out the elements as plain pointers.

- `_Tp* _M_start`: 0x4 [L]; [R] _M_insert_aux reallocates and stores it
- `_Tp* _M_finish`: 0x8 [L]; [R] compared with _M_end_of_storage, advanced on insert
- `_Tp* _M_end_of_storage`: 0xC [L]; [R] start + the doubled capacity after a reallocation

`enum eBuddyRosterError`

The error a roster change reports (BuddyMan::moveToRosterList's out word, from BuddyMan::addRosterEntry; names ours).
[U] BuddyMan::moveToRosterList: 0 on success, 1 when the list is full, 2 when the flag-0x100000 entries are full, 3
for the player's own persona; the FE shows "kT_POPUP235MaxBuddiesExceeded" (cFEStateNet::showMaxBuddiesPopup) for
kBuddyRosterFull.

- `char mServerName[0x40]`: 0x000 [U] connect (BuddyMan::connect) strcpy's its host argument (LobbyMan passes the
  "BUDDYSERVERNAME" tag); BuddyMan::clearConnectSettings clears byte 0
- `int miPort`: 0x040 [R] ctor -1; [U] connect stores the "BUDDYPORT" number, BuddyMan::clearConnectSettings -1,
  reconnect (BuddyMan::reconnect) needs it >= 0
- `char mUserName[0x20]`: 0x044 [U] connect strcpy's LobbyMan's persona name (LobbyMan + 0x80); reconnect passes it
  back; BuddyMan::clearConnectSettings clears byte 0
- `char mPassword[0x40]`: 0x064 [U] connect strcpy's LobbyMan + 0x4C; BuddyMan::clearConnectSettings clears byte 0
- `int miMsgTimeout`: 0x0A4 [R] ctor 0x15180 (one day); [U] LobbyMan LobbyMan::onNewsRetrieved stores the
  "BUDDYMSGTIMEOUT" number; sendMessage (BuddyMan::sendMessage) passes it
- `vector<cPrivateMessage*> mMessages`: 0x0A8 received private messages (cPrivateMessage: 3 cBXStrings + vptr, 0x10
  bytes, operator new(0x10, "cPrivateMessage") in BuddyMan::storeMessage); [R] ctor zeroes start, finish and
  end_of_storage; [U] BuddyMan::getMessage / BuddyMan::getNumMessages (size) / BuddyMan::removeMessageAt; push_back in
  BuddyMan::storeMessage
- `vector<cChallenger*> mChallengers`: 0x0B8 pending challenges (cChallenger: 0x40 bytes, vptr at 0x3C, operator
  new(0x40, "cChallenger") in BuddyMan::addChallenge); [R] ctor zeroes the three pointers; [U] BuddyMan::getChallenge
  / BuddyMan::findChallenge and the FE states read it; push_back in BuddyMan::addChallenge, erase in
  BuddyMan::declineChallenge
- `BuddyApiRefT* mpBuddyApi`: 0x0C8 [R] ctor 0; [U] BuddyMan::createBuddyApi stores the handle BuddyApi_create creates
  (version "2003-10-20"); every BuddyApi call passes it; [P] preview 0x18 (same role)
- `void* mpRoster`: 0x0CC [R] ctor 0; [U] onconnect ('auth' ok) stores BuddyApi_requestRoster's roster;
  BuddyMan::getNumRosterEntries counts it, BuddyMan::getRosterEntry indexes it; [P] preview 0x1C
- `int miError`: 0x0D0 [R] ctor 0; [U] onconnect stores the auth error / 1 on a lost connection, connect and
  disconnect clear it, LobbyMan LobbyMan::update reads it; [P] preview 0x20
- `float mfTimeout`: 0x0D4 [U] connect stores 30.0f (swc1); [P] preview 0x24 (30.0f, same place)
- `int mState`: 0x0D8 [R] ctor 0; [U] connect 1 (connecting), onconnect 'auth' ok and disconnect 0, isConnected
  (BuddyMan_isLoggedIn) tests it != 1; [P] preview 0x28 asserted by "state == idle" (connect) and "state ==
  connecting" (onconnect)
- `int mbDisconnected`: 0x0DC [R] ctor 0; [U] onconnect sets it on a lost connection or failed login, update
  (BuddyMan::update) then disconnects and clears it; [P] preview 0x2C (same flow)
- `int mbLoggedIn`: 0x0E0 [R] ctor 0; [U] onconnect 'auth' ok 1, connect / disconnect 0; isConnected needs it
- `int unk_0E4`: 0x0E4 [R] ctor 0; no other access seen
- `int mbRosterDone`: 0x0E8 [R] ctor 0; [U] onrosterupdate (onrosterupdate__8BuddyManP12BuddyApiMsgT) sets it at the
  first 'endr' message, onconnect / disconnect clear it; FE states read it
- `cBXString mResource`: 0x0EC [R] ctor stores the empty cBXString rep; a cBXString: [U] connect assigns the
  "BUDDYRESOURCE" string, setPresence / addBuddy read it

`extern BuddyMan* BuddyMan_mBuddyMan`

The buddy-list manager (BuddyMan::mBuddyMan; preview assert "!mBuddyMan"): set when BuddyMan::createInstance creates
it.

`class cChallenger`

cChallenger: one pending race challenge received from another player (BuddyMan::mChallengers*). Only BuddyMan's
challenge handler BuddyMan::addChallenge (called by LobbyMan::onchatmsg with the fields of a "challenge" private
message) makes one: `new ("cChallenger", 0x20000000, 0) cChallenger(...)` with the constructor inlined (vtable, two
cBXStrings, the words 0x8..0x34); BuddyMan::declineChallenge / BuddyMan::destroyBuddyApi delete it (the only virtual,
the destructor _$_11cChallenger, is in unit online/all_in_one_network). Readers: BuddyMan::findChallenge /
BuddyMan::hasChallengeFrom / BuddyMan::getChallengeFrom / BuddyMan::getChallenge (the name at 0x0) and
cFEStateChallengeReceivedPopup::onCreateScreen (fe/festatenetchallenge.cpp, view sRaceSetup_FE68: the race settings).
No EA path (no out-of-line method besides the destructor); BuddyMan's code is in EA's online/lobbyman.cpp. Not in SSX
On Tour (no [O]); member names are from retail use.

Size 0x40: [R] the allocation in BuddyMan::addChallenge. No base class: its one virtual (the destructor; vtable
_vt$11cChallenger = cChallenger_vtbl 0x004810E0, 1 slot) puts the vptr after the data (g++ 2.95), at 0x3C ([R]
BuddyMan::addChallenge and the destructor store it). A real C++ class (`#pragma interface`), like cPrivateMessage
(online/privatemessage.h); its destructor is empty (the member destructors destroy the two strings). Tags: [R]
BuddyMan::addChallenge's stores, the destructor; [U] how retail code uses the field.

- `cBXString mName`: 0x00 [R] cBXString(name) (cBXString_cBXString2(this, name)); dtor destroys it; [U]
  BuddyMan::findChallenge / BuddyMan::hasChallengeFrom / BuddyMan::getChallengeFrom compare it with the challenger's
  name (strcasecmp / strcmp)
- `cBXString mMessage`: 0x04 [R] cBXString(messageText) (this + 4): the whole chat message; dtor destroys it; [U] the
  challenge popup copies it to LobbyMan::mMatch.mChallengeMessage (view `name`)
- `int miLocation`: 0x08 [R] the message's 1st number; [U] the popup stores it in
  cBENewRaceInterface_newRace.iLocationIdx (view f8)
- `int miGameMode`: 0x0C [R] 2nd number; [U] the popup's setGameMode (view mode)
- `int miGameEvent`: 0x10 [R] 3rd number; [U] the popup's setGameEvent (view event)
- `int mbRanked`: 0x14 [R] 4th number as 0/1; [U] the popup: cBENetworkInterface_networkOpt .bIsRankedGame (view f14)
- `int mbMultipliers`: 0x18 [R] 5th number as 0/1; [U] the popup: race-option bit 6 of cBERules_mRules (the
  multipliers bit, festatenetchallenge mpLBMultipliers) (view f18)
- `int mbPowerUps`: 0x1C [R] 6th number as 0/1; [U] the popup: race-option bit 8 (power-ups) (view f1C)
- `int miNumberAI`: 0x20 [R] 7th number; [U] the popup's cBENewRaceInterface::setNumberAI (view numAI)
- `int mbPointIcons`: 0x24 [R] 8th number as 0/1; [U] the popup: race-option bit 7 (point icons) (view f24)
- `tLobbyStats mStats`: 0x28 (name ours, as LobbyMan's) the challenger's lobby stats; [U] the challenge popup
  block-copies it into LobbyMan::mOpponentStats (view info[5]). [R] BuddyMan::addChallenge stores mRank (the 4th
  number after the signature), mWins / mGamesPlayed / mDisconnects (the 1st-3rd); mPing is never written there

`// [R] the inline ctor (BuddyMan::addChallenge): the vptr, the two strings, then the words in this o`

the vptr 0x3C [R] cChallenger_vtbl (BuddyMan::addChallenge, the dtor); [U] BuddyMan::declineChallenge /
BuddyMan::destroyBuddyApi delete through it

`cChallenger(const char* name, int locationId, int gameMode, int gameEvent, int ranked, int multiplie`

[R] the inline ctor (BuddyMan::addChallenge): the vptr, the two strings, then the words in this order (the rank, 0x28,
last). Parameters as BuddyMan::addChallenge passes them.
