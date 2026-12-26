#ifndef ONLINE_LOBBYMAN_H
#define ONLINE_LOBBYMAN_H

// LobbyMan: the online lobby client (EA's d:/ssx/code/source/online/lobbyman.cpp, from the July 2003 preview's
// assert strings). It drives DirtySock's LobbyApi: connect to ps2ssx04.ea.com, create/edit/recover accounts,
// authenticate, select/create/delete personas, rooms, news, rank lists, find player, challenges and quick match;
// each server reply arrives through a LobbyFunctor callback (preview: invoke__Q28LobbyMant12LobbyFunctor1...
// on*__8LobbyManP12LobbyApiMsgTP12LobbyApiRefTP12LobbyApiMsgTPv) and is posted to the front end as an
// online::Event on mEventList. No C++ base class and no virtual functions (no vptr store in the constructor).
//
// Size 0x300: [R] LobbyMan::createInstance creates the singleton with cMemMan_alloc(0x300, "LobbyMan", 0x20000000) +
// the constructor LobbyMan::LobbyMan (which stores every field up to the second tLobbyAccount, 0x2B0 + 0x50 = 0x300);
// LobbyMan::destroyInstance destroys it (destructor LobbyMan::~LobbyMan). Instance: D_004A3028 (EA:
// LobbyMan::mLobbyMan, preview assert "!mLobbyMan" in the create function).
//
// A FLAT layout, like main/game.h: every field at its retail offset. Evidence tags:
//   [R] retail's constructor LobbyMan::LobbyMan / destructor LobbyMan::~LobbyMan / LobbyMan::resetNewAccount
//       (account-form reset);
//   [P] the July 2003 preview's asserts in lobbyman.cpp, read at the preview offset: "state == ..." (preview 0x4),
//       "authenticated" (lw 0x8), "loggedin" (lw 0xC), "!disconnected" (lw 0x10), "idx >= 0 && idx < numpersonas"
//       / "numpersonas < max_personas" (lw 0x40), "idx < getnumrooms()" (lw 0x30). From 0x14 on retail inserted
//       0x2C bytes (preview 0x28 lobbyapi / 0x30 rooms / 0x40 numpersonas = retail 0x54 / 0x5C / 0x6C);
//   [U] how retail code uses the field (the LobbyApi tag names it sends or parses are quoted).
// There is no On Tour DWARF for this class (On Tour has no lobby). Unnamed fields are unk_XXX.
//
// mState values (retail; names from the preview asserts where the request matches; the named ones are LobbyMan's
// enum below): 0 after disconnect,
// 1 ready, 2/3 connecting (connect without / with a known server address), 4 creating_account ("acct"),
// 5 editing_account ("edit"), 6 requesting_lost_account ("lost" by MAIL), 7 requesting_lost_password ("lost" by
// NAME), 8 authenticating ("auth"), 9 selecting_persona ("pers"), 10 creating_persona ("cper"), 11 deleting_persona
// ("dper"), 12 selecting_room ("move"), 14 retrieving_news ("news"), 16 reporting_abuse ("rept"), 17 creating_room
// ("room"), 18 requesting_quickmatch ("quik"), 19 awaiting_quickmatch (preview; retail's
// LobbyMan::onQuickMatchResponse moves 18 straight to 20), 20/22/23/24 challenge states
// (22 = awaiting_game: preview li 22 before "state == awaiting_game"), 25 in game (onplaymsg), 27 "onln".

#include "layout.h"
#include "bx/bxstring.h"
#include "online/eventlist.h"      // sEventList, tEventListNode
#include "online/event.h"


struct LobbyApiRefT;    // DirtySock LobbyApi instance (preview mangled name P12LobbyApiRefT)
struct HostentT;        // DirtyNet's host-name lookup (seg/dirtynet.h)

// An account form (0x50 bytes; field names are ours, from the LobbyApi tags): mNewAccount at 0x260 is what the
// account screens fill and pass to createaccount (LobbyMan::createAccount(D_004A3028, D_004A3028 + 0x260)) /
// editaccount (LobbyMan::editAccount); mAccount at 0x2B0 is the logged-in account (onauthentication fills it).
// [R] built by its out-of-line constructor __13tLobbyAccount (online/all_in_one_network.cpp: the 5 strings, then g++'s
// element
// loop over mNameOptions); the LobbyMan destructor destroys the 5 strings one by one and the [4] as an array.
struct tLobbyAccount {
    cBXString mName;        // 0x00 [U] "NAME" (createaccount, editaccount); onauthentication copies mUserName
    cBXString mPassword;    // 0x04 [U] "PASS" (createaccount); editaccount sends it as "CHNG" (the new password)
    cBXString mConfirmPassword; // 0x08 (name ours) [U] onauthentication copies mPassword into it;
                            //      the account form keeps the "StaticConfirmPassword" entry in it (cFEStateCreateStep1::handleKeyboardText, keyboard id 12),
                            //      cFEStateCreateStep1::checkPassword compares it with mPassword, cFEStateCreateStep1::isFormFilled tests it is non-empty
    cBXString mMail;        // 0x0C [U] "MAIL" (createaccount, editaccount); onauthentication stores the server's
    cBXString mParentMail;  // 0x10 [U] "PMAIL" (createaccount, sent when non-empty)
    cBXString mNameOptions[4]; // 0x14 [U] "OPTS": LobbyMan::readNameOptions splits the server's comma list of
                            //      suggested names (onaccountcreated after a refusal); [R] destroyed as an array
    int mNumNameOptions;    // 0x24 [U] LobbyMan::readNameOptions counts them (up to 4)
    int mBornMonth;         // 0x28 [U] "BORN" "%4d%02d%02d" second field; [R] LobbyMan::resetNewAccount sets 1
    int mBornDay;           // 0x2C [U] "BORN" third field; [R] LobbyMan::resetNewAccount sets 1
    int mBornYear;          // 0x30 [U] "BORN" first field; [R] LobbyMan::resetNewAccount sets 0x7C1 (1985)
    int mGender;            // 0x34 [U] "GEND": non-zero 'F', else 'M'; [R] LobbyMan::resetNewAccount sets 0
    int mSpam[2];           // 0x38 [U] "SPAM" "%c%c" ('Y'/'N' each); [R] LobbyMan::resetNewAccount sets 1, 1;
                            //      onauthentication stores the server's two flags (0x2E8 / 0x2EC)
    int mLegalAccepted;     // 0x40 (name ours) [R] LobbyMan::resetNewAccount sets 0; [U] cFEStateCreateStep2::onWidgetEvent
                            //      stores "LBLegalYesNo" == 1; cFEStateCreateStep2::checkLegalAccepted shows "kT_POPUP211AcceptLegal" when 0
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

// A player's lobby stats (0x14 bytes, copied as a whole: cFEStateChallengeReceivedPopup::onCreateScreen / the setup manager cSetupMan::update store
// the opponent's into mOpponentStats with one block copy). Filled from the "onln" reply (LobbyMan::handleStatsReply).
struct tLobbyStats {
    int mRank;              // 0x00 [U] tag "R"; the setup manager sends it to the opponent (cSetupMan::sendRank)
    int mWins;              // 0x04 (name ours) [U] "STAT" field 2; [R] showOpponentStats shows it as the wins of
                            //      "kT_CMNWinRatio"
    int mGamesPlayed;       // 0x08 (name ours) [U] "STAT" fields 2 + 3 + 4; [R] showOpponentStats: "kT_CMNGamesPlayed"
    int mDisconnects;       // 0x0C (name ours) [U] "STAT" field 6; [R] showOpponentStats: "kT_CMNDisconnects"
    int mPing;              // 0x10 (name ours) [U] LobbyMan::getUserInfo: a room user's "P" text as a number, which
                            //      cFEStateChatRoom::updateQualityIcons draws as the connection-quality meter; LobbyMan::handleStatsReply stores -1
};

CHECK_OFFSET(tLobbyStats, mRank, 0x00);
CHECK_OFFSET(tLobbyStats, mWins, 0x04);
CHECK_OFFSET(tLobbyStats, mGamesPlayed, 0x08);
CHECK_OFFSET(tLobbyStats, mDisconnects, 0x0C);
CHECK_OFFSET(tLobbyStats, mPing, 0x10);
CHECK_SIZE(tLobbyStats, 0x14);

// LobbyMan::mEventList: the event queue (online/eventlist.h), with the inlined std::list constructor / destructor.
struct tLobbyEventList : public sEventList {
    // [R] the inlined std::list constructor / destructor (defined in online/lobbyman, where LobbyMan's constructor
    // and destructor inline them).
    tLobbyEventList();
    ~tLobbyEventList();
};
CHECK_SIZE(tLobbyEventList, 0x8);

struct LobbyApiMsgT;
struct tRiderStats;                  // ai/ridermetrix.h

struct LobbyMan;

// LobbyMan::mMatch. [R] sub-object (retail destroys the four strings from one base), name ours (no evidence).
struct sMatchStrings {
    cBXString mGameName;            // 0x0 [U] onplaymsg: "NAME" of the game session
    cBXString mChallengeMessage;    // 0x4 [U] cFEStateChallengeReceivedPopup::onCreateScreen copies the received
                                    //     challenge's chat message (cChallenger::mMessage) into it;
                                    //     cGameConnMan::update hands the word to the setup manager (name ours)
    cBXString mHostName;            // 0x8 [U] onplaymsg: "HOST"
    cBXString mOppoName;            // 0xC [U] onplaymsg: "OPPO"
};
CHECK_OFFSET(sMatchStrings, mGameName, 0x0);
CHECK_OFFSET(sMatchStrings, mChallengeMessage, 0x4);
CHECK_OFFSET(sMatchStrings, mHostName, 0x8);
CHECK_OFFSET(sMatchStrings, mOppoName, 0xC);

struct LobbyMan {
    // A room-list index for no room (name ours): [U] LobbyMan::peekRoom ('peek') and LobbyMan::joinRoomAt (join) use an empty
    // room name for it instead of looking the room up (LobbyMan::getRoomNameAt).
    enum { kRoomIndex_None = -1 };
    // The mState values tied to a request (see the mState note at the top). Spellings: [P] the preview's
    // "state == ..." asserts. Values: retail's, each tied by the LobbyApi tag its request sends (LobbyMan::sendRequest:
    // "acct", "edit", "lost" by MAIL / by NAME, "auth", "pers", "cper", "dper", "move", "news", "rept", "room"). The
    // preview numbers creating_account .. reporting_abuse one lower (retail has two connecting states, 2 and 3) and
    // creating_room the same (17; retail has no finding_player state). Values without such a tie stay numbers.
    enum {
        creating_account = 4, editing_account = 5, requesting_lost_account = 6, requesting_lost_password = 7,
        authenticating = 8, selecting_persona = 9, creating_persona = 10, deleting_persona = 11, selecting_room = 12,
        retrieving_news = 14, reporting_abuse = 16, creating_room = 17
    };

    int mState;                     // 0x000 [P] "state == ..." asserts (preview offset 0x4); [R] ctor 0;
                                    //       [U] LobbyMan::sendRequest (send request) stores the new state; values above
    int mServerAddr;                // 0x004 [R] ctor 0; [U] connect (LobbyMan::connect) / update (LobbyMan::update)
                                    //       store the lobby server's address and connect to it on port 11000 (0x2AF8);
                                    //       the online pause-error overlay pings it (cGameComm::startServerPing)
    int mAuthenticated;             // 0x008 [P] assert "authenticated" (lw 0x8); [U] onauthentication sets 1,
                                    //       disconnect (LobbyMan::disconnect) clears
    int mLoggedIn;                  // 0x00C [P] assert "loggedin" (lw 0xC); [U] onNewsRetrieved ("new0") sets 1,
                                    //       disconnect clears; update polls the room/user lists only when set
    int mDisconnected;              // 0x010 [P] assert "!disconnected" (lw 0x10); [U] onconnectionmsg sets 1,
                                    //       update clears it and disconnects
    int mbUseCachedAddr;            // 0x014 (name ours) [R] ctor 0; [U] connect stores its argument (non-zero: use
                                    //       the known address, state 3; zero: look the server name up, state 2)
    int mHaveCPAT;                  // 0x018 [R] ctor 0; [U] onauthentication: 1 when the reply has "CPAT";
                                    //       selectpersona (LobbyMan::selectPersona) then sends mCPAT as "CDEV"
    char mCPAT[0x24];               // 0x01C [U] onauthentication decodes "CPAT" into it (LobbyUtil_hashMemoryRanges, up to 0x21)
    int mRequestId;                 // 0x040 [U] LobbyMan::sendRequest stores the LobbyApi request (LobbyApi_sendCommand); the
                                    //       cancel paths pass it to LobbyApi_cancelCallbacks; the rank list keeps it per slot
    int mFindingPlayer;             // 0x044 [R] ctor 0; [U] findplayer ("user", LobbyMan::findPlayer) sets 1,
                                    //       onPlayerFound clears, update times it out
    cBXString mUserName;            // 0x048 [R] ctor empty cBXString; [U] "NAME" in login/editaccount; 16 readers
                                    //       outside the unit copy it (front-end account screens)
    cBXString mPassword;            // 0x04C [R] ctor empty cBXString; [U] "PASS" in login/editaccount; the buddy
                                    //       login (onNewsRetrieved) passes it to BuddyMan
    int mDeletePersonaIdx;          // 0x050 [U] deletepersona (LobbyMan::deletePersona) stores the index, onpersonadeleted
                                    //       removes that entry
    LobbyApiRefT* mpLobbyApi;       // 0x054 [P] preview "lobbyapi" (offset 0x28 there); [R] ctor 0;
                                    //       [U] LobbyMan::createLobbyApi stores LobbyApi_create's handle; every request uses it
    HostentT* mpHostLookup;         // 0x058 [R] ctor 0; [U] connect stores SocketLookup(mServerName, 0) (a
                                    //       DirtySock host lookup, seg/dirtynet.h: addr +0x4, Done +0x8, Free +0xC);
                                    //       update polls/frees it through those
    void* mpRoomList;               // 0x05C [P] getnumrooms() reads it (preview 0x30); [U] LobbyMan::openLists:
                                    //       LobbyApi_openList(api, 0, onroomlistupdate thunk); LobbyMan::getnumrooms/F150/F180
    void* mpUserList;               // 0x060 [U] LobbyApi_openList(api, 1, onuserlistupdate thunk); LobbyMan::getNumUsers..
    void* mpRankList;               // 0x064 [U] LobbyApi_openList(api, 2, onranklistupdate thunk)
    int unk_068;                    // 0x068 no access seen
    int mNumPersonas;               // 0x06C [P] "idx < numpersonas", "numpersonas < max_personas" (preview 0x40);
                                    //       [U] onauthentication counts "PERSONAS"; createpersona appends
    cBXString mPersonas[4];         // 0x070 [P] "idx >= 0 && idx < max_personas" (max_personas = 4); [R] ctor inits
                                    //       4 empty strings, dtor destroys them as an array; [U] "PERSONAS" list
    cBXString mPersona;             // 0x080 [U] selectpersona copies the chosen name; sent as "PERS" (onln, buddy
                                    //       login, find player); 8 readers outside the unit
    cBXString mRoomName;            // 0x084 [U] onroomselected ("move" reply) stores "NAME", resets on error;
                                    //       LobbyMan::getRoomName returns it when connected and non-empty
    sMatchStrings mMatch;           // 0x088 the game's name, challenge message, host and opponent (see above)
    cBXString mOpponent;            // 0x098 [U] onplaymsg: the one of HOST/OPPO that is not "SELF"; challenge
                                    //       (LobbyMan::challengePlayer) stores the challenged name; onchatmsg compares; 15 readers
    cBXString mAuth;                // 0x09C [U] onplaymsg: "AUTH"
    int mWhen;                      // 0x0A0 [U] onplaymsg: "WHEN" (TagFieldGetTime)
    int mMatchType;                 // 0x0A4 [U] the game-kind argument of challenge (LobbyMan::challengePlayer, LobbyMan::lockChallenge)
                                    //       and quickmatch (LobbyMan::startQuickMatch); onplaymsg passes it to lobbyman_startRaceConnection
    int mHostAddr;                  // 0x0A8 [U] onplaymsg: "FROM" address (LobbyMan::getConfigValue may override it)
    int mOppoAddr;                  // 0x0AC [U] onplaymsg: "ADDR" address
    int mSeed;                      // 0x0B0 [U] onplaymsg: "SEED"
    int mIsHost;                    // 0x0B4 [U] onplaymsg: "SELF" == "HOST"; challenge sets 1
    tLobbyStats mStats;             // 0x0B8 [U] "onln" reply (LobbyMan::handleStatsReply); challenge sends them
    tLobbyStats mOpponentStats;     // 0x0CC [U] block-copied in by cFEStateChallengeReceivedPopup::onCreateScreen / cSetupMan::update
    float mTimeout;                 // 0x0E0 [U] LobbyMan::sendRequest stores the request timeout (20.0), connect 30.0;
                                    //       update subtracts the frame time and gives up when it goes negative
    float mCountdown;               // 0x0E4 (name ours) [U] update subtracts the frame time (no other writer seen)
    cBXString mServerName;          // 0x0E8 [R] ctor cBXString(.., "ps2ssx04.ea.com"); [U] connect looks it up
    tLobbyEventList mEventList;     // 0x0EC [R] std::list<online::Event*, BXAllocator>: allocator word at 0xEC,
                                    //       node pointer at 0xF0 (ctor allocates the 0xC-byte head node "StlBlock",
                                    //       dtor sEventList::clear + delete); [U] every reply pushes an Event before
                                    //       the head node (mEventList.mpHead); 51 functions outside the class
    struct NetGameUtilRefT* mpConfig; // 0x0F4 [R] ctor 0; [U] LobbyMan::createConfig creates it (NetGameUtilCreate)
                                    //       from the
                                    //       logged-in "pers" config; LobbyMan::getConfigValue looks keys up; LobbyMan::destroyConfig frees
    int mRankSlot;                  // 0x0F8 [R] ctor 0; [U] LobbyMan::selectRankList selects the rank-list slot (0..28)
    int unk_0FC;                    // 0x0FC [R] ctor 0 (no other access)
    void* mpSlotTag;                // 0x100 [R] ctor 0; [U] LobbyMan::selectRankList stores LobbyApi_getStatus(api, 'slot')
    unsigned int mRankCount[29];    // 0x104 [U] LobbyMan::openLists sets all 0xFFFFFFFF (an unsigned constant: lui/ori,
                                    //       not li -1); onRanklistRetrieved: "START" + "RANGE" per "SEQN" slot;
                                    //       LobbyMan::selectRankList compares the slot's row count with it (unsigned)
    unsigned int mRankRequest[29];  // 0x178 [U] LobbyMan::openLists sets all 0xFFFFFFFF (as mRankCount);
                                    //       LobbyMan::requestRankRows cancels the slot's old
                                    //       request and stores mRequestId ("snap" request)
    void* mRankSnapshot[29];        // 0x1EC [R] ctor zeroes 29 words; [U] LobbyMan::requestRankRows opens a snapshot per slot
                                    //       (LobbyApi_openList(api, 4, ..)); LobbyMan::releaseRankSnapshots frees them
    tLobbyAccount mNewAccount;      // 0x260 [R] ctor builds it, LobbyMan::resetNewAccount resets it; [U] createaccount's form
    tLobbyAccount mAccount;         // 0x2B0 [R] ctor builds it; [U] onauthentication fills it

    // Methods bound to their retail symbols by asm labels.
    void onconnectionmsg(int* msg)
        __asm__("onconnectionmsg__8LobbyManP12LobbyApiMsgT");
    void onuserlistupdate()
        __asm__("onuserlistupdate__8LobbyManP12LobbyApiMsgT");
    void onranklistupdate(int message)
        __asm__("onranklistupdate__8LobbyManP12LobbyApiMsgT");
    void onlobbyconnect(LobbyApiMsgT* msg);
    void onaccountcreated(LobbyApiMsgT* msg);
    void onaccountedited(LobbyApiMsgT* msg);
    void onlostaccountrequestsent(LobbyApiMsgT* msg);
    void onlostpasswordrequestsent(LobbyApiMsgT* msg);
    void onauthentication(LobbyApiMsgT* msg) __asm__("onauthentication__8LobbyManP12LobbyApiMsgT");
    void onpersonaselected(LobbyApiMsgT* msg);
    void onpersonacreated(LobbyApiMsgT* msg);
    void onpersonadeleted(LobbyApiMsgT* msg);
    void onroomlistupdate()
        __asm__("onroomlistupdate__8LobbyManP12LobbyApiMsgT");
    void onRoomCreated(LobbyApiMsgT* msg);
    void onPingReceived(LobbyApiMsgT* msg);
    void onAbuseReportReceived(LobbyApiMsgT* msg);
    void onNewsRetrieved(LobbyApiMsgT* msg);
    void onRanklistRetrieved(LobbyApiMsgT* msg);
    void onPlayerFound(LobbyApiMsgT* msg);
    void onQuickMatchResponse(LobbyApiMsgT* msg);
    int getnumrooms();
    void onresultsreportresponse(LobbyApiMsgT* msg);
    void onincomingmsg(LobbyApiMsgT* msg);
    void onchatmsg(LobbyApiMsgT* msg);
    void onplaymsg(LobbyApiMsgT* msg);
    void onroomselected(LobbyApiMsgT* msg);
    void onchallengeresponse(LobbyApiMsgT* msg);
    void LobbyFunctor_onroomlistupdate_invoke(void* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onroomlistupdate_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onuserlistupdate_invoke(void* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onuserlistupdate_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onranklistupdate_invoke(int message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onranklistupdate_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onincomingmsg_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onincomingmsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onchatmsg_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onchatmsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onconnectionmsg_invoke(int* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onconnectionmsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onplaymsg_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onplaymsg_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onlobbyconnect_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onlobbyconnect_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onaccountcreated_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onaccountcreated_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onaccountedited_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onaccountedited_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onlostaccountrequestsent_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onlostaccountrequestsent_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onlostpasswordrequestsent_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onlostpasswordrequestsent_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onauthentication_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onauthentication_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onpersonaselected_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onpersonaselected_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onpersonacreated_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onpersonacreated_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onpersonadeleted_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onpersonadeleted_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onroomselected_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onroomselected_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onRoomCreated_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onRoomCreated_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onPingReceived_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onPingReceived_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onAbuseReportReceived_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onAbuseReportReceived_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onNewsRetrieved_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onNewsRetrieved_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onRanklistRetrieved_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onRanklistRetrieved_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onPlayerFound_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onPlayerFound_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onQuickMatchResponse_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onQuickMatchResponse_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onchallengeresponse_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onchallengeresponse_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void LobbyFunctor_onresultsreportresponse_invoke(LobbyApiMsgT* message, LobbyMan* lobbyMan)
        __asm__("LobbyFunctor_onresultsreportresponse_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv");
    void createConfig();
    void destroyConfig();
    int getConfigValue(const char* key, int def);
    void releaseRankSnapshots();
    void closeLists();
    void createLobbyApi();
    void destroyLobbyApi();
    void sendChatMessage(const char* value);
    void postChatEvent(const char* sender, const char* text);
    void update();
    void sendRequest(int newState, int tag, void* cb, int callback, float timeout)
        __asm__("sendRequest__8LobbyManiiPCcPFP12LobbyApiRefTP12LobbyApiMsgTPv_vf");
    void connect(int conn);
    void openLists();
    void disconnect();
    cBXString getErrorText(unsigned int tag);
    void createAccount(tLobbyAccount* msg);
    void readNameOptions(LobbyApiMsgT* msg);
    void editAccount(tLobbyAccount* msg);
    void requestLostAccount(const char* value);
    void requestLostPassword(const char* value);
    void authenticate();
    void cancelAuthentication();
    void selectPersonaAt(int personaIndex);
    void selectPersona(const char* name);
    void requestStats();
    void handleStatsReply(LobbyApiMsgT* msg);
    void createPersona(const char* name);
    void deletePersona(int idx);
    void peekRoom(int idx);
    void joinRoomAt(int idx, const char* password);
    void joinRoom(const char* name, const char* password);
    char* getRoomName();
    void createRoom(int namePrefix, int nameSuffix, const char* password)
        __asm__("createRoom__8LobbyManPCcN21");
    void pingPlayer(const char* key, int def);
    void pingUser(int userIndex);
    void reportAbuse(const char* name);
    void requestNews(int value);
    void requestRankRows(int start, int range, int prevSlot);
    void selectRankList(int slot);
    void findPlayer(const char* name);
    void requestPlayerInfo(const char* name);
    void handlePlayerInfoReply(LobbyApiMsgT* msg);
    void startQuickMatch(const void* data, int matchType);
    void cancelQuickMatch();
    char* getRoomNameAt(int roomIndex);
    int isRoomLocked(int roomIndex);
    int getNumUsers();
    char* getUserName(int idx, int* outFlag);
    int getUserFlag(int userIndex);
    unsigned int getNumRankRows();
    void* getRankRow(int rowIndex, int* outA, int* outB);
    bool isInRoom();
    void challengeUser(int idx, int matchType);
    void challengePlayer(const char* name, int matchType);
    void cancelChallenge(int notify, int flag);
    void leaveGame(int type);
    void clearChallenge();
    void sendHostChallenge(const char* name);
    void sendGuestChallenge(const char* name);
    void lockChallenge(const char* recipient, int matchType);
    int sendPrivateMessage(const char* recipient, const char* text);
    int sendDecline(const char* playerName);
    int sendAbortChallenge();
    void sendLockChallenge(const char* playerName, int newState);
    void resetNewAccount();
    void getUserInfo(int userIndex, tLobbyStats* out);
    void reportRaceResult(int sendName, int idxA, int idxB, const tRiderStats* statsA, const tRiderStats* statsB);

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    LobbyMan();
    ~LobbyMan();
    static void createInstance();
    static void destroyInstance();

    static float challengeCountdown __asm__("LobbyMan_challengeCountdown");
    static int cachedServerAddr __asm__("LobbyMan_cachedServerAddr");
    static int rankChannelBase __asm__("LobbyMan_rankChannelBase");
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

// The lobby manager (LobbyMan::mLobbyMan; preview assert "!mLobbyMan"): set when LobbyMan::createInstance creates it.
extern LobbyMan* LobbyMan_mLobbyMan;

extern void* online_AcctLockedEvent_vtbl[];
extern void* online_ErrorEvent_vtbl[];
extern void* online_PlayerInfoEvent_vtbl[];
extern void* online_ServerDownEvent_vtbl[];

extern "C" char* lobbyman_getLanguageCode();
extern "C" int cDirtysock_tag_TagFieldSetUnk(char* buf, int size, const char* key, const char* value);
extern "C" int lobbyman_compareRosterNames(void* self, int sortParam, void* lhs, void* rhs);
extern "C" void lobbyman_postEventToTopScreen(online::Event* event);
void func_0025FC20(void* self) __asm__("onmessagesent__8LobbyManP12LobbyApiMsgT");

#endif /* ONLINE_LOBBYMAN_H */
