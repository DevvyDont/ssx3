#ifndef ONLINE_LOBBYMAN_H
#define ONLINE_LOBBYMAN_H

// LobbyMan: the online lobby client (EA's d:/ssx/code/source/online/lobbyman.cpp, from the July 2003 preview's
// assert strings). It drives DirtySock's LobbyApi: connect to ps2ssx04.ea.com, create/edit/recover accounts,
// authenticate, select/create/delete personas, rooms, news, rank lists, find player, challenges and quick match;
// each server reply arrives through a LobbyFunctor callback (preview: invoke__Q28LobbyMant12LobbyFunctor1...
// on*__8LobbyManP12LobbyApiMsgTP12LobbyApiRefTP12LobbyApiMsgTPv) and is posted to the front end as an
// online::Event on mEventList. No C++ base class and no virtual functions (no vptr store in the constructor).
//
// Size 0x300: [R] LobbyMan_createInstance creates the singleton with cMemMan_alloc(0x300, "LobbyMan", 0x20000000) +
// the constructor LobbyMan::LobbyMan (which stores every field up to the second tLobbyAccount, 0x2B0 + 0x50 = 0x300);
// LobbyMan_destroyInstance destroys it (destructor LobbyMan::~LobbyMan). Instance: D_004A3028 (EA: LobbyMan::mLobbyMan,
// preview assert "!mLobbyMan" in the create function).
//
// A FLAT layout, like main/game.h: every field at its retail offset. Evidence tags:
//   [R] retail's constructor LobbyMan::LobbyMan / destructor LobbyMan::~LobbyMan / LobbyMan_resetNewAccount
//       (account-form reset);
//   [P] the July 2003 preview's asserts in lobbyman.cpp, read at the preview offset: "state == ..." (preview 0x4),
//       "authenticated" (lw 0x8), "loggedin" (lw 0xC), "!disconnected" (lw 0x10), "idx >= 0 && idx < numpersonas"
//       / "numpersonas < max_personas" (lw 0x40), "idx < getnumrooms()" (lw 0x30). From 0x14 on retail inserted
//       0x2C bytes (preview 0x28 lobbyapi / 0x30 rooms / 0x40 numpersonas = retail 0x54 / 0x5C / 0x6C);
//   [U] how retail code uses the field (the LobbyApi tag names it sends or parses are quoted).
// There is no On Tour DWARF for this class (On Tour has no lobby). Unnamed fields are unk_XXX.
//
// mState values (retail; names from the preview asserts where the request matches): 0 after disconnect,
// 1 ready, 2/3 connecting (connect without / with a known server address), 4 creating_account ("acct"),
// 5 editing_account ("edit"), 6 requesting_lost_account ("lost" by MAIL), 7 requesting_lost_password ("lost" by
// NAME), 8 authenticating ("auth"), 9 selecting_persona ("pers"), 10 creating_persona ("cper"), 11 deleting_persona
// ("dper"), 12 selecting_room ("move"), 14 retrieving_news ("news"), 16 reporting_abuse ("rept"), 17 creating_room
// ("room"), 18 requesting_quickmatch ("quik"), 19 awaiting_quickmatch (preview; retail's
// LobbyMan_onQuickMatchResponse moves 18 straight to 20), 20/22/23/24 challenge states
// (22 = awaiting_game: preview li 22 before "state == awaiting_game"), 25 in game (onplaymsg), 27 "onln".

#include "layout.h"
#include "bx/bxstring.h"


struct LobbyApiRefT;    // DirtySock LobbyApi instance (preview mangled name P12LobbyApiRefT)
struct HostentT;        // DirtyNet's host-name lookup (seg/dirtynet.h)

// An account form (0x50 bytes; field names are ours, from the LobbyApi tags): mNewAccount at 0x260 is what the
// account screens fill and pass to createaccount (LobbyMan_createAccount(D_004A3028, D_004A3028 + 0x260)) /
// editaccount (LobbyMan_editAccount); mAccount at 0x2B0 is the logged-in account (onauthentication fills it).
// [R] built by its out-of-line constructor __13tLobbyAccount (bx/bxstringctor.cpp: the 5 strings, then g++'s element
// loop over mNameOptions); the LobbyMan destructor destroys the 5 strings one by one and the [4] as an array.
struct tLobbyAccount {
    cBXString mName;        // 0x00 [U] "NAME" (createaccount, editaccount); onauthentication copies mUserName
    cBXString mPassword;    // 0x04 [U] "PASS" (createaccount); editaccount sends it as "CHNG" (the new password)
    cBXString mConfirmPassword; // 0x08 (name ours) [U] onauthentication copies mPassword into it;
                            //      the account form keeps the "StaticConfirmPassword" entry in it (cFEStateCreateStep1_handleKeyboardText, keyboard id 12),
                            //      cFEStateCreateStep1_checkPassword compares it with mPassword, cFEStateCreateStep1_isFormFilled tests it is non-empty
    cBXString mMail;        // 0x0C [U] "MAIL" (createaccount, editaccount); onauthentication stores the server's
    cBXString mParentMail;  // 0x10 [U] "PMAIL" (createaccount, sent when non-empty)
    cBXString mNameOptions[4]; // 0x14 [U] "OPTS": LobbyMan_readNameOptions splits the server's comma list of
                            //      suggested names (onaccountcreated after a refusal); [R] destroyed as an array
    int mNumNameOptions;    // 0x24 [U] LobbyMan_readNameOptions counts them (up to 4)
    int mBornMonth;         // 0x28 [U] "BORN" "%4d%02d%02d" second field; [R] LobbyMan_resetNewAccount sets 1
    int mBornDay;           // 0x2C [U] "BORN" third field; [R] LobbyMan_resetNewAccount sets 1
    int mBornYear;          // 0x30 [U] "BORN" first field; [R] LobbyMan_resetNewAccount sets 0x7C1 (1985)
    int mGender;            // 0x34 [U] "GEND": non-zero 'F', else 'M'; [R] LobbyMan_resetNewAccount sets 0
    int mSpam[2];           // 0x38 [U] "SPAM" "%c%c" ('Y'/'N' each); [R] LobbyMan_resetNewAccount sets 1, 1;
                            //      onauthentication stores the server's two flags (0x2E8 / 0x2EC)
    int mLegalAccepted;     // 0x40 (name ours) [R] LobbyMan_resetNewAccount sets 0; [U] cFEStateCreateStep2_onWidgetEvent
                            //      stores "LBLegalYesNo" == 1; cFEStateCreateStep2_checkLegalAccepted shows "kT_POPUP211AcceptLegal" when 0
    int mChangePassword;    // 0x44 [U] editaccount sends "PASS"/"CHNG" only when set
    int mChangeSpam;        // 0x48 [U] editaccount sends "SPAM" only when set
    int mChangeMail;        // 0x4C [U] editaccount sends "MAIL" only when set

    // [R] out of line (LobbyMan::LobbyMan calls it for both forms); the ints stay unset.
    tLobbyAccount();
};

CHECK_OFFSET(tLobbyAccount, mName, 0x00);
CHECK_OFFSET(tLobbyAccount, mPassword, 0x04);
CHECK_OFFSET(tLobbyAccount, mConfirmPassword, 0x08);
CHECK_OFFSET(tLobbyAccount, mMail, 0x0C);
CHECK_OFFSET(tLobbyAccount, mParentMail, 0x10);
CHECK_OFFSET(tLobbyAccount, mNameOptions, 0x14);
CHECK_OFFSET(tLobbyAccount, mNumNameOptions, 0x24);
CHECK_OFFSET(tLobbyAccount, mBornMonth, 0x28);
CHECK_OFFSET(tLobbyAccount, mBornDay, 0x2C);
CHECK_OFFSET(tLobbyAccount, mBornYear, 0x30);
CHECK_OFFSET(tLobbyAccount, mGender, 0x34);
CHECK_OFFSET(tLobbyAccount, mSpam, 0x38);
CHECK_OFFSET(tLobbyAccount, mLegalAccepted, 0x40);
CHECK_OFFSET(tLobbyAccount, mChangePassword, 0x44);
CHECK_OFFSET(tLobbyAccount, mChangeSpam, 0x48);
CHECK_OFFSET(tLobbyAccount, mChangeMail, 0x4C);
CHECK_SIZE(tLobbyAccount, 0x50);

// A player's lobby stats (0x14 bytes, copied as a whole: cFEStateChallengeReceivedPopup_onCreateScreen / the setup manager cSetupMan_update store
// the opponent's into mOpponentStats with one block copy). Filled from the "onln" reply (LobbyMan_handleStatsReply).
struct tLobbyStats {
    int mRank;              // 0x00 [U] tag "R"; the setup manager sends it to the opponent (cSetupMan_sendRank)
    int mWins;              // 0x04 (name ours) [U] "STAT" field 2; [R] showOpponentStats shows it as the wins of
                            //      "kT_CMNWinRatio"
    int mGamesPlayed;       // 0x08 (name ours) [U] "STAT" fields 2 + 3 + 4; [R] showOpponentStats: "kT_CMNGamesPlayed"
    int mDisconnects;       // 0x0C (name ours) [U] "STAT" field 6; [R] showOpponentStats: "kT_CMNDisconnects"
    int mPing;              // 0x10 (name ours) [U] LobbyMan_getUserInfo: a room user's "P" text as a number, which
                            //      cFEStateChatRoom_updateQualityIcons draws as the connection-quality meter; LobbyMan_handleStatsReply stores -1
};

CHECK_OFFSET(tLobbyStats, mRank, 0x00);
CHECK_OFFSET(tLobbyStats, mWins, 0x04);
CHECK_OFFSET(tLobbyStats, mGamesPlayed, 0x08);
CHECK_OFFSET(tLobbyStats, mDisconnects, 0x0C);
CHECK_OFFSET(tLobbyStats, mPing, 0x10);
CHECK_SIZE(tLobbyStats, 0x14);

// LobbyMan::mEventList, a g++ 2.95 std::list<online::Event*, BXAllocator>: the allocator (one word: BXAllocator is
// stateful) and the pointer to the list's head node (a 0xC-byte node: next, prev, value; the list is circular through
// it, so the head's next is the first event). The node is the library's _List_node<online::Event*> (below).
// The list node, from the library itself (views group D: sMsgListNode_00261970 / sMsgListNode_002618C0 in
// dirtysock/tagsunk). [L] gcc-2.95.3 libstdc++/stl/stl_list.h, verbatim:
//
//   Copyright (c) 1994 Hewlett-Packard Company
//   Copyright (c) 1996,1997 Silicon Graphics Computer Systems, Inc.
//   Permission to use, copy, modify, distribute and sell this software and its documentation for any purpose is
//   hereby granted without fee, provided that the above copyright notice appear in all copies and that both that
//   copyright notice and this permission notice appear in supporting documentation. Hewlett-Packard Company and
//   Silicon Graphics make no representations about the suitability of this software for any purpose. It is provided
//   "as is" without express or implied warranty.
//
// [R] the event-list code allocates each node as operator new(0xC, "StlBlock") and links it exactly as
// _List_base / list::insert do (next, prev, then the value at 0x8). The links are void* in the library, so a walk
// casts them back to the node type. Use _List_node<online_Event*> (online/onlineevent.h); a unit that also includes
// the real <list> must not include this definition.
namespace online {
struct Event;                       // online/onlineevent.h
}
typedef online::Event online_Event;

template <class _Tp>
struct _List_node {
    void* _M_next;                  // 0x0 [L]; [R] the next node (the head's next is the first event)
    void* _M_prev;                  // 0x4 [L]; [R] the previous node
    _Tp _M_data;                    // 0x8 [L]; [R] the online::Event*
};

// CHECK_SIZE / CHECK_OFFSET cannot paste a template-id, so the checks are spelled out.
#ifndef DECOMP_NO_LAYOUT_CHECKS
typedef char check_List_node_online_Event_size[(sizeof(_List_node<online_Event*>) == 0xC) ? 1 : -1];
typedef char check_List_node_online_Event_M_data[(DECOMP_OFFSETOF(_List_node<online_Event*>, _M_data) == 0x8) ? 1 : -1];
#endif

// The list's node and iterator as the inlined list code uses them ([L] stl_list.h's _List_iterator holds one node
// pointer; its copy constructor makes it a class, so the inlined code passes and returns it in stack temporaries, as
// retail does). The two names are ours.
typedef _List_node<online_Event*> tEventListNode;

struct tEventListIter {
    tEventListNode* node;
    tEventListIter(tEventListNode* x) : node(x) {}
    tEventListIter(const tEventListIter& x) : node(x.node) {}
};

struct tLobbyEventList {
    int mAllocator;                 // 0x0 [R] BXAllocator (the ctor stores it before allocating the head node)
    tEventListNode* mpHead;         // 0x4 [R] the head node ("StlBlock", 0xC bytes); [U] new events are linked in
                                    //     before it (push_back)

    // [R] the inlined std::list constructor / destructor (defined in dirtysock/tagsunk, where LobbyMan's constructor
    // and destructor inline them).
    tLobbyEventList();
    ~tLobbyEventList();
    // Methods bound to their retail symbols by asm labels.
    void clear() __asm__("tLobbyEventList_clear");

    // [L] list::begin / end / erase / front / pop_front, as LobbyMan_update inlines them to drain the list (erase
    // unlinks the node and the allocator frees it with the global operator delete).
    tEventListIter begin() { return (tEventListNode*)mpHead->_M_next; }
    tEventListIter end() { return mpHead; }
    tEventListIter erase(tEventListIter pos)
    {
        tEventListNode* next = (tEventListNode*)pos.node->_M_next;
        tEventListNode* prev = (tEventListNode*)pos.node->_M_prev;
        prev->_M_next = next;
        next->_M_prev = prev;
        ::operator delete(pos.node);
        return next;
    }
    tEventListNode* first() { return (tEventListNode*)mpHead->_M_next; }
    online_Event* front() { return begin().node->_M_data; }
    void pop_front() { erase(begin()); }
};
CHECK_SIZE(tLobbyEventList, 0x8);

struct LobbyApiMsgT;

struct LobbyMan;

// LobbyMan::mMatch. [R] sub-object (retail destroys the four strings from one base), name ours (no evidence).
struct sMatchStrings {
    cBXString mGameName;            // 0x0 [U] onplaymsg: "NAME" of the game session
    cBXString mChallengeMessage;    // 0x4 [U] cFEStateChallengeReceivedPopup_onCreateScreen copies the received
                                    //     challenge's chat message (cChallenger::mMessage) into it; cGameConnMan_update
                                    //     hands the word to the setup manager (name ours)
    cBXString mHostName;            // 0x8 [U] onplaymsg: "HOST"
    cBXString mOppoName;            // 0xC [U] onplaymsg: "OPPO"
};
CHECK_OFFSET(sMatchStrings, mGameName, 0x0);
CHECK_OFFSET(sMatchStrings, mChallengeMessage, 0x4);
CHECK_OFFSET(sMatchStrings, mHostName, 0x8);
CHECK_OFFSET(sMatchStrings, mOppoName, 0xC);

struct LobbyMan {
    // A room-list index for no room (name ours): [U] LobbyMan_peekRoom ('peek') and LobbyMan_joinRoomAt (join) use an empty
    // room name for it instead of looking the room up (LobbyMan_getRoomNameAt).
    enum { kRoomIndex_None = -1 };

    int mState;                     // 0x000 [P] "state == ..." asserts (preview offset 0x4); [R] ctor 0;
                                    //       [U] LobbyMan_sendRequest (send request) stores the new state; values above
    int mServerAddr;                // 0x004 [R] ctor 0; [U] connect (LobbyMan_connect) / update (LobbyMan_update) store
                                    //       the lobby server's address and connect to it on port 11000 (0x2AF8);
                                    //       the online pause-error overlay pings it (cGameComm_startServerPing)
    int mAuthenticated;             // 0x008 [P] assert "authenticated" (lw 0x8); [U] onauthentication sets 1,
                                    //       disconnect (LobbyMan_disconnect) clears
    int mLoggedIn;                  // 0x00C [P] assert "loggedin" (lw 0xC); [U] onNewsRetrieved ("new0") sets 1,
                                    //       disconnect clears; update polls the room/user lists only when set
    int mDisconnected;              // 0x010 [P] assert "!disconnected" (lw 0x10); [U] onconnectionmsg sets 1,
                                    //       update clears it and disconnects
    int mbUseCachedAddr;            // 0x014 (name ours) [R] ctor 0; [U] connect stores its argument (non-zero: use
                                    //       the known address, state 3; zero: look the server name up, state 2)
    int mHaveCPAT;                  // 0x018 [R] ctor 0; [U] onauthentication: 1 when the reply has "CPAT";
                                    //       selectpersona (LobbyMan_selectPersona) then sends mCPAT as "CDEV"
    char mCPAT[0x24];               // 0x01C [U] onauthentication decodes "CPAT" into it (LobbyUtil_hashMemoryRanges, up to 0x21)
    int mRequestId;                 // 0x040 [U] LobbyMan_sendRequest stores the LobbyApi request (LobbyApi_sendCommand); the
                                    //       cancel paths pass it to LobbyApi_cancelCallbacks; the rank list keeps it per slot
    int mFindingPlayer;             // 0x044 [R] ctor 0; [U] findplayer ("user", LobbyMan_findPlayer) sets 1,
                                    //       onPlayerFound clears, update times it out
    cBXString mUserName;            // 0x048 [R] ctor empty cBXString; [U] "NAME" in login/editaccount; 16 readers
                                    //       outside the unit copy it (front-end account screens)
    cBXString mPassword;            // 0x04C [R] ctor empty cBXString; [U] "PASS" in login/editaccount; the buddy
                                    //       login (onNewsRetrieved) passes it to BuddyMan
    int mDeletePersonaIdx;          // 0x050 [U] deletepersona (LobbyMan_deletePersona) stores the index, onpersonadeleted
                                    //       removes that entry
    LobbyApiRefT* mpLobbyApi;       // 0x054 [P] preview "lobbyapi" (offset 0x28 there); [R] ctor 0;
                                    //       [U] LobbyMan_createLobbyApi stores LobbyApi_create's handle; every request uses it
    HostentT* mpHostLookup;         // 0x058 [R] ctor 0; [U] connect stores SocketLookup(mServerName, 0) (a
                                    //       DirtySock host lookup, seg/dirtynet.h: addr +0x4, Done +0x8, Free +0xC);
                                    //       update polls/frees it through those
    void* mpRoomList;               // 0x05C [P] getnumrooms() reads it (preview 0x30); [U] LobbyMan_openLists:
                                    //       LobbyApi_openList(api, 0, onroomlistupdate thunk); LobbyMan_getnumrooms/F150/F180
    void* mpUserList;               // 0x060 [U] LobbyApi_openList(api, 1, onuserlistupdate thunk); LobbyMan_getNumUsers..
    void* mpRankList;               // 0x064 [U] LobbyApi_openList(api, 2, onranklistupdate thunk)
    int unk_068;                    // 0x068 no access seen
    int mNumPersonas;               // 0x06C [P] "idx < numpersonas", "numpersonas < max_personas" (preview 0x40);
                                    //       [U] onauthentication counts "PERSONAS"; createpersona appends
    cBXString mPersonas[4];         // 0x070 [P] "idx >= 0 && idx < max_personas" (max_personas = 4); [R] ctor inits
                                    //       4 empty strings, dtor destroys them as an array; [U] "PERSONAS" list
    cBXString mPersona;             // 0x080 [U] selectpersona copies the chosen name; sent as "PERS" (onln, buddy
                                    //       login, find player); 8 readers outside the unit
    cBXString mRoomName;            // 0x084 [U] onroomselected ("move" reply) stores "NAME", resets on error;
                                    //       LobbyMan_getRoomName returns it when connected and non-empty
    sMatchStrings mMatch;           // 0x088 the game's name, challenge message, host and opponent (see above)
    cBXString mOpponent;            // 0x098 [U] onplaymsg: the one of HOST/OPPO that is not "SELF"; challenge
                                    //       (LobbyMan_challengePlayer) stores the challenged name; onchatmsg compares; 15 readers
    cBXString mAuth;                // 0x09C [U] onplaymsg: "AUTH"
    int mWhen;                      // 0x0A0 [U] onplaymsg: "WHEN" (TagFieldGetTime)
    int mMatchType;                 // 0x0A4 [U] the game-kind argument of challenge (LobbyMan_challengePlayer, LobbyMan_lockChallenge)
                                    //       and quickmatch (LobbyMan_startQuickMatch); onplaymsg passes it to lobbyman_startRaceConnection
    int mHostAddr;                  // 0x0A8 [U] onplaymsg: "FROM" address (LobbyMan_getConfigValue may override it)
    int mOppoAddr;                  // 0x0AC [U] onplaymsg: "ADDR" address
    int mSeed;                      // 0x0B0 [U] onplaymsg: "SEED"
    int mIsHost;                    // 0x0B4 [U] onplaymsg: "SELF" == "HOST"; challenge sets 1
    tLobbyStats mStats;             // 0x0B8 [U] "onln" reply (LobbyMan_handleStatsReply); challenge sends them
    tLobbyStats mOpponentStats;     // 0x0CC [U] block-copied in by cFEStateChallengeReceivedPopup_onCreateScreen / cSetupMan_update
    float mTimeout;                 // 0x0E0 [U] LobbyMan_sendRequest stores the request timeout (20.0), connect 30.0;
                                    //       update subtracts the frame time and gives up when it goes negative
    float mCountdown;               // 0x0E4 (name ours) [U] update subtracts the frame time (no other writer seen)
    cBXString mServerName;          // 0x0E8 [R] ctor cBXString(.., "ps2ssx04.ea.com"); [U] connect looks it up
    tLobbyEventList mEventList;     // 0x0EC [R] std::list<online::Event*, BXAllocator>: allocator word at 0xEC,
                                    //       node pointer at 0xF0 (ctor allocates the 0xC-byte head node "StlBlock",
                                    //       dtor tLobbyEventList_clear + delete); [U] every reply pushes an Event before
                                    //       the head node (mEventList.mpHead); 51 functions outside the class
    void* mpConfig;                 // 0x0F4 [R] ctor 0; [U] LobbyMan_createConfig creates it (NetGameUtilCreate) from the
                                    //       logged-in "pers" config; LobbyMan_getConfigValue looks keys up; LobbyMan_destroyConfig frees
    int mRankSlot;                  // 0x0F8 [R] ctor 0; [U] LobbyMan_selectRankList selects the rank-list slot (0..28)
    int unk_0FC;                    // 0x0FC [R] ctor 0 (no other access)
    void* mpSlotTag;                // 0x100 [R] ctor 0; [U] LobbyMan_selectRankList stores LobbyApi_getStatus(api, 'slot')
    unsigned int mRankCount[29];    // 0x104 [U] LobbyMan_openLists sets all 0xFFFFFFFF (an unsigned constant: lui/ori,
                                    //       not li -1); onRanklistRetrieved: "START" + "RANGE" per "SEQN" slot;
                                    //       LobbyMan_selectRankList compares the slot's row count with it (unsigned)
    unsigned int mRankRequest[29];  // 0x178 [U] LobbyMan_openLists sets all 0xFFFFFFFF (as mRankCount);
                                    //       LobbyMan_requestRankRows cancels the slot's old
                                    //       request and stores mRequestId ("snap" request)
    void* mRankSnapshot[29];        // 0x1EC [R] ctor zeroes 29 words; [U] LobbyMan_requestRankRows opens a snapshot per slot
                                    //       (LobbyApi_openList(api, 4, ..)); LobbyMan_releaseRankSnapshots frees them
    tLobbyAccount mNewAccount;      // 0x260 [R] ctor builds it, LobbyMan_resetNewAccount resets it; [U] createaccount's form
    tLobbyAccount mAccount;         // 0x2B0 [R] ctor builds it; [U] onauthentication fills it

    // Methods bound to their retail symbols by asm labels.
    void onconnectionmsg(int* msg) __asm__("LobbyMan_onconnectionmsg");
    void onuserlistupdate() __asm__("LobbyMan_onuserlistupdate");
    void onranklistupdate(int message) __asm__("LobbyMan_onranklistupdate");
    void onlobbyconnect(LobbyApiMsgT* msg) __asm__("LobbyMan_onlobbyconnect");
    void onaccountcreated(LobbyApiMsgT* msg) __asm__("LobbyMan_onaccountcreated");
    void onaccountedited(LobbyApiMsgT* msg) __asm__("LobbyMan_onaccountedited");
    void onlostaccountrequestsent(LobbyApiMsgT* msg) __asm__("LobbyMan_onlostaccountrequestsent");
    void onlostpasswordrequestsent(LobbyApiMsgT* msg) __asm__("LobbyMan_onlostpasswordrequestsent");
    void onauthentication(LobbyApiMsgT* msg) __asm__("LobbyMan_onauthentication");
    void onpersonaselected(LobbyApiMsgT* msg) __asm__("LobbyMan_onpersonaselected");
    void onpersonacreated(LobbyApiMsgT* msg) __asm__("LobbyMan_onpersonacreated");
    void onpersonadeleted(LobbyApiMsgT* msg) __asm__("LobbyMan_onpersonadeleted");
    void onroomlistupdate() __asm__("LobbyMan_onroomlistupdate");
    void onRoomCreated(LobbyApiMsgT* msg) __asm__("LobbyMan_onRoomCreated");
    void onPingReceived(LobbyApiMsgT* msg) __asm__("LobbyMan_onPingReceived");
    void onAbuseReportReceived(LobbyApiMsgT* msg) __asm__("LobbyMan_onAbuseReportReceived");
    void onNewsRetrieved(LobbyApiMsgT* msg) __asm__("LobbyMan_onNewsRetrieved");
    void onRanklistRetrieved(LobbyApiMsgT* msg) __asm__("LobbyMan_onRanklistRetrieved");
    void onPlayerFound(LobbyApiMsgT* msg) __asm__("LobbyMan_onPlayerFound");
    void onQuickMatchResponse(LobbyApiMsgT* msg) __asm__("LobbyMan_onQuickMatchResponse");
    int getnumrooms() __asm__("LobbyMan_getnumrooms");
    void onresultsreportresponse(LobbyApiMsgT* msg) __asm__("LobbyMan_onresultsreportresponse");
    void* onincomingmsg() __asm__("LobbyMan_onincomingmsg__FPv");
    void onchatmsg(LobbyApiMsgT* msg) __asm__("LobbyMan_onchatmsg");
    void onplaymsg(LobbyApiMsgT* msg) __asm__("LobbyMan_onplaymsg");
    void onroomselected(LobbyApiMsgT* msg) __asm__("LobbyMan_onroomselected");
    void onchallengeresponse(LobbyApiMsgT* msg) __asm__("LobbyMan_onchallengeresponse");
    void LobbyFunctor_onroomlistupdate_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onroomlistupdate_invoke");
    void LobbyFunctor_onuserlistupdate_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onuserlistupdate_invoke");
    void LobbyFunctor_onranklistupdate_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onranklistupdate_invoke");
    void LobbyFunctor_onincomingmsg_invoke(void* message, LobbyMan* lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onincomingmsg_invoke");
    void LobbyFunctor_onchatmsg_invoke(void* message, int lobbyMan) __asm__("LobbyMan_LobbyFunctor_onchatmsg_invoke");
    void LobbyFunctor_onconnectionmsg_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onconnectionmsg_invoke");
    void LobbyFunctor_onplaymsg_invoke(void* message, int lobbyMan) __asm__("LobbyMan_LobbyFunctor_onplaymsg_invoke");
    void LobbyFunctor_onlobbyconnect_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onlobbyconnect_invoke");
    void LobbyFunctor_onaccountcreated_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onaccountcreated_invoke");
    void LobbyFunctor_onaccountedited_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onaccountedited_invoke");
    void LobbyFunctor_onlostaccountrequestsent_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onlostaccountrequestsent_invoke");
    void LobbyFunctor_onlostpasswordrequestsent_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onlostpasswordrequestsent_invoke");
    void LobbyFunctor_onauthentication_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onauthentication_invoke");
    void LobbyFunctor_onpersonaselected_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onpersonaselected_invoke");
    void LobbyFunctor_onpersonacreated_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onpersonacreated_invoke");
    void LobbyFunctor_onpersonadeleted_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onpersonadeleted_invoke");
    void LobbyFunctor_onroomselected_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onroomselected_invoke");
    void LobbyFunctor_onRoomCreated_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onRoomCreated_invoke");
    void LobbyFunctor_onPingReceived_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onPingReceived_invoke");
    void LobbyFunctor_onAbuseReportReceived_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onAbuseReportReceived_invoke");
    void LobbyFunctor_onNewsRetrieved_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onNewsRetrieved_invoke");
    void LobbyFunctor_onRanklistRetrieved_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onRanklistRetrieved_invoke");
    void LobbyFunctor_onPlayerFound_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onPlayerFound_invoke");
    void LobbyFunctor_onQuickMatchResponse_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onQuickMatchResponse_invoke");
    void LobbyFunctor_onchallengeresponse_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onchallengeresponse_invoke");
    void LobbyFunctor_onresultsreportresponse_invoke(void* message, int lobbyMan)
        __asm__("LobbyMan_LobbyFunctor_onresultsreportresponse_invoke");
    void createConfig() __asm__("LobbyMan_createConfig");
    void destroyConfig() __asm__("LobbyMan_destroyConfig");
    int getConfigValue(const char* key, int def) __asm__("LobbyMan_getConfigValue");
    void releaseRankSnapshots() __asm__("LobbyMan_releaseRankSnapshots");
    void closeLists() __asm__("LobbyMan_closeLists");
    void createLobbyApi() __asm__("LobbyMan_createLobbyApi");
    void destroyLobbyApi() __asm__("LobbyMan_destroyLobbyApi");
    void sendChatMessage(const char* value) __asm__("LobbyMan_sendChatMessage");
    void postChatEvent(const char* sender, const char* text) __asm__("LobbyMan_postChatEvent");
    void update() __asm__("LobbyMan_update");
    void sendRequest(int newState, int tag, void* cb, int callback, float timeout) __asm__("LobbyMan_sendRequest");
    void connect(int conn) __asm__("LobbyMan_connect");
    void openLists() __asm__("LobbyMan_openLists");
    void disconnect() __asm__("LobbyMan_disconnect");
    cBXString getErrorText(unsigned int tag) __asm__("LobbyMan_getErrorText");
    void createAccount(tLobbyAccount* msg) __asm__("LobbyMan_createAccount");
    void readNameOptions(LobbyApiMsgT* msg) __asm__("LobbyMan_readNameOptions");
    void editAccount(tLobbyAccount* msg) __asm__("LobbyMan_editAccount");
    void requestLostAccount(const char* value) __asm__("LobbyMan_requestLostAccount");
    void requestLostPassword(const char* value) __asm__("LobbyMan_requestLostPassword");
    void authenticate() __asm__("LobbyMan_authenticate");
    void cancelAuthentication() __asm__("LobbyMan_cancelAuthentication");
    void* selectPersonaAt(int personaIndex) __asm__("LobbyMan_selectPersonaAt__FPvi");
    void selectPersona(const char* name) __asm__("LobbyMan_selectPersona");
    void requestStats() __asm__("LobbyMan_requestStats");
    void handleStatsReply(LobbyApiMsgT* msg) __asm__("LobbyMan_handleStatsReply");
    void createPersona(const char* name) __asm__("LobbyMan_createPersona");
    void deletePersona(int idx) __asm__("LobbyMan_deletePersona");
    void peekRoom(int idx) __asm__("LobbyMan_peekRoom");
    void joinRoomAt(int idx, const char* password) __asm__("LobbyMan_joinRoomAt");
    void joinRoom(const char* name, const char* password) __asm__("LobbyMan_joinRoom");
    char* getRoomName() __asm__("LobbyMan_getRoomName");
    void createRoom(int namePrefix, int nameSuffix, const char* password) __asm__("LobbyMan_createRoom");
    void pingPlayer(const char* key, int def) __asm__("LobbyMan_pingPlayer");
    void pingUser() __asm__("LobbyMan_pingUser");
    void reportAbuse(const char* name) __asm__("LobbyMan_reportAbuse");
    void requestNews(int value) __asm__("LobbyMan_requestNews");
    void requestRankRows(int start, int range, int prevSlot) __asm__("LobbyMan_requestRankRows");
    void selectRankList(int slot) __asm__("LobbyMan_selectRankList");
    void findPlayer(const char* name) __asm__("LobbyMan_findPlayer");
    void requestPlayerInfo(const char* name) __asm__("LobbyMan_requestPlayerInfo");
    void handlePlayerInfoReply(LobbyApiMsgT* msg) __asm__("LobbyMan_handlePlayerInfoReply");
    void startQuickMatch(const void* data, int matchType) __asm__("LobbyMan_startQuickMatch");
    void cancelQuickMatch() __asm__("LobbyMan_cancelQuickMatch");
    char* getRoomNameAt() __asm__("LobbyMan_getRoomNameAt");
    int isRoomLocked() __asm__("LobbyMan_isRoomLocked");
    int getNumUsers() __asm__("LobbyMan_getNumUsers");
    char* getUserName(int idx, int* outFlag) __asm__("LobbyMan_getUserName");
    int getUserFlag() __asm__("LobbyMan_getUserFlag");
    unsigned int getNumRankRows() __asm__("LobbyMan_getNumRankRows");
    void* getRankRow(int rowIndex, int* outA, int* outB) __asm__("LobbyMan_getRankRow");
    bool isInRoom() __asm__("LobbyMan_isInRoom");
    void challengeUser(int idx, int matchType) __asm__("LobbyMan_challengeUser");
    void challengePlayer(const char* name, int matchType) __asm__("LobbyMan_challengePlayer");
    void cancelChallenge(int notify, int flag) __asm__("LobbyMan_cancelChallenge");
    void leaveGame(int type) __asm__("LobbyMan_leaveGame");
    void clearChallenge() __asm__("LobbyMan_clearChallenge");
    void sendHostChallenge(const char* name) __asm__("LobbyMan_sendHostChallenge");
    void sendGuestChallenge(const char* name) __asm__("LobbyMan_sendGuestChallenge");
    void lockChallenge(const char* recipient, int matchType) __asm__("LobbyMan_lockChallenge");
    int sendPrivateMessage(const char* recipient, const char* text) __asm__("LobbyMan_sendPrivateMessage");
    int sendDecline(const char* playerName) __asm__("LobbyMan_sendDecline__FPvi");
    int sendAbortChallenge() __asm__("LobbyMan_sendAbortChallenge__FPv");
    void sendLockChallenge(const char* playerName, int newState) __asm__("LobbyMan_sendLockChallenge");
    void resetNewAccount() __asm__("LobbyMan_resetNewAccount");
    void getUserInfo(int userIndex, tLobbyStats* out) __asm__("LobbyMan_getUserInfo");

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    LobbyMan();
    ~LobbyMan();
};

CHECK_OFFSET(LobbyMan, mState, 0x000);
CHECK_OFFSET(LobbyMan, mServerAddr, 0x004);
CHECK_OFFSET(LobbyMan, mAuthenticated, 0x008);
CHECK_OFFSET(LobbyMan, mLoggedIn, 0x00C);
CHECK_OFFSET(LobbyMan, mDisconnected, 0x010);
CHECK_OFFSET(LobbyMan, mbUseCachedAddr, 0x014);
CHECK_OFFSET(LobbyMan, mHaveCPAT, 0x018);
CHECK_OFFSET(LobbyMan, mCPAT, 0x01C);
CHECK_OFFSET(LobbyMan, mRequestId, 0x040);
CHECK_OFFSET(LobbyMan, mFindingPlayer, 0x044);
CHECK_OFFSET(LobbyMan, mUserName, 0x048);
CHECK_OFFSET(LobbyMan, mPassword, 0x04C);
CHECK_OFFSET(LobbyMan, mDeletePersonaIdx, 0x050);
CHECK_OFFSET(LobbyMan, mpLobbyApi, 0x054);
CHECK_OFFSET(LobbyMan, mpHostLookup, 0x058);
CHECK_OFFSET(LobbyMan, mpRoomList, 0x05C);
CHECK_OFFSET(LobbyMan, mpUserList, 0x060);
CHECK_OFFSET(LobbyMan, mpRankList, 0x064);
CHECK_OFFSET(LobbyMan, unk_068, 0x068);
CHECK_OFFSET(LobbyMan, mNumPersonas, 0x06C);
CHECK_OFFSET(LobbyMan, mPersonas, 0x070);
CHECK_OFFSET(LobbyMan, mPersona, 0x080);
CHECK_OFFSET(LobbyMan, mRoomName, 0x084);
CHECK_OFFSET(LobbyMan, mMatch, 0x088);
CHECK_OFFSET(LobbyMan, mOpponent, 0x098);
CHECK_OFFSET(LobbyMan, mAuth, 0x09C);
CHECK_OFFSET(LobbyMan, mWhen, 0x0A0);
CHECK_OFFSET(LobbyMan, mMatchType, 0x0A4);
CHECK_OFFSET(LobbyMan, mHostAddr, 0x0A8);
CHECK_OFFSET(LobbyMan, mOppoAddr, 0x0AC);
CHECK_OFFSET(LobbyMan, mSeed, 0x0B0);
CHECK_OFFSET(LobbyMan, mIsHost, 0x0B4);
CHECK_OFFSET(LobbyMan, mStats, 0x0B8);
CHECK_OFFSET(LobbyMan, mOpponentStats, 0x0CC);
CHECK_OFFSET(LobbyMan, mTimeout, 0x0E0);
CHECK_OFFSET(LobbyMan, mCountdown, 0x0E4);
CHECK_OFFSET(LobbyMan, mServerName, 0x0E8);
CHECK_OFFSET(LobbyMan, mEventList, 0x0EC);
CHECK_OFFSET(LobbyMan, mpConfig, 0x0F4);
CHECK_OFFSET(LobbyMan, mRankSlot, 0x0F8);
CHECK_OFFSET(LobbyMan, unk_0FC, 0x0FC);
CHECK_OFFSET(LobbyMan, mpSlotTag, 0x100);
CHECK_OFFSET(LobbyMan, mRankCount, 0x104);
CHECK_OFFSET(LobbyMan, mRankRequest, 0x178);
CHECK_OFFSET(LobbyMan, mRankSnapshot, 0x1EC);
CHECK_OFFSET(LobbyMan, mNewAccount, 0x260);
CHECK_OFFSET(LobbyMan, mAccount, 0x2B0);
CHECK_SIZE(LobbyMan, 0x300);

// The lobby manager (LobbyMan::mLobbyMan; preview assert "!mLobbyMan"): set when LobbyMan_createInstance creates it.
extern LobbyMan* LobbyMan_mLobbyMan;

#endif /* ONLINE_LOBBYMAN_H */
