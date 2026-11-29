#ifndef ONLINE_BUDDYMAN_H
#define ONLINE_BUDDYMAN_H
#pragma interface

// BuddyMan: the EA Online buddy-list manager (connection to the buddy server, the roster, private messages and
// pending challenges). EA's class name is BuddyMan (no `c`): the July 2003 preview keeps its functor callbacks
// invoke__Q28BuddyMant12BuddyFunctor1PM8BuddyMan...onconnect / onReceiveMessage / onrosterupdate / onBuddyAdd /
// onBuddyDelete / onBuddySend. Its code is in EA's d:/ssx/code/source/online/lobbyman.cpp (the preview's lobbyman.cpp
// string pool holds "!mBuddyMan", "BuddyMan", "state == idle", "state == connecting", "buddyapi"); this header's
// path online/buddyman.h is a guess. Retail: unit dirtysock/tagsunk, 0x261008-0x263660.
//
// Size 0xF0: BuddyMan_createInstance (the singleton creator) does operator new(0xF0, "BuddyMan", 0x20000000) and inlines the
// constructor (0x40 = -1, 0xA4 = 0x15180, 0xEC = the empty cBXString rep cBXString_EmptyString, zeroes 0xAC..0xE8); the
// instance is D_004A3328, destroyed by BuddyMan_destroyInstance (operator delete through BuddyMan__BuddyMan). No base class, no
// vtable. The preview's BuddyMan is a smaller 0x34-byte class (operator new(0x34, "BuddyMan")); its connect /
// disconnect / onconnect have the same shape, which places mpBuddyApi, mpRoster, miError, mfTimeout, mState and
// mbDisconnected (preview 0x18..0x2C); retail added the connect strings in front and the vectors' layout changed.
//
// A FLAT layout, like main/game.h. Evidence tags:
//   [R] the inlined constructor in BuddyMan_createInstance and the allocation size above;
//   [U] how retail code uses the field (BuddyMan methods, LobbyMan LobbyMan_onNewsRetrieved / LobbyMan_update, the FE states
//       through D_004A3328);
//   [P] the preview's matching code (its assert strings name `state`); no preview accessors exist for BuddyMan.
// STL containers (g++ 2.95 vector<T*, BXAllocator<...>>: a 4-byte allocator, then _M_start, _M_finish,
// _M_end_of_storage) are written out as their four words.

#include "layout.h"
#include "bx/bxstring.h"
#include "bx/memman.h"              // __builtin_delete (cChallenger's destructor's delete)

struct BuddyApiRefT;
struct cPrivateMessage;
struct cChallenger;

// The g++ 2.95 STL vector whose four words BuddyMan writes out (mMessages*, mChallengers*), for the code that takes the
// vector itself: the vector<..., BXAllocator<..>> instantiations' out-of-line members, e.g. _M_insert_aux ([P] preview
// .gnu.linkonce.t._M_insert_aux__t6vector2ZPC15cPrivateMessageZt11BXAllocator1ZP9cBXString... and
// ...ZPC11cChallengerZt11BXAllocator1ZP11cChallenger...; retail vector_cPrivateMessage_M_insert_aux / vector_cChallenger_M_insert_aux). [L] gcc-2.95.3
// libstdc++/stl/stl_vector.h: with an instance allocator, vector<_Tp, _Alloc> derives from _Vector_base -> 
// _Vector_alloc_base<_Tp, _Alloc, false> {_Alloc _M_data_allocator; _Tp* _M_start; _Tp* _M_finish;
// _Tp* _M_end_of_storage;}; BXAllocator is one word. Written flat with the element type as the only parameter (the
// allocator word as an int, as BuddyMan's m*Alloc members); a unit that includes the real <vector> must not include
// this definition. Use it as (vector<const cChallenger*>*)&buddyMan->mChallengersAlloc.
template <class _Tp>
struct vector {
    int _M_data_allocator;          // 0x0 [L] the BXAllocator (one word; never accessed)
    _Tp* _M_start;                  // 0x4 [L]; [R] _M_insert_aux reallocates and stores it
    _Tp* _M_finish;                 // 0x8 [L]; [R] compared with _M_end_of_storage, advanced on insert
    _Tp* _M_end_of_storage;         // 0xC [L]; [R] start + the doubled capacity after a reallocation
};

// CHECK_SIZE / CHECK_OFFSET cannot paste a template-id, so the checks are spelled out.
#ifndef DECOMP_NO_LAYOUT_CHECKS
typedef char check_vector_cChallenger_size[(sizeof(vector<const cChallenger*>) == 0x10) ? 1 : -1];
typedef char check_vector_cChallenger_M_finish[(DECOMP_OFFSETOF(vector<const cChallenger*>, _M_finish) == 0x8) ? 1 : -1];
typedef char check_vector_cChallenger_M_end_of_storage[(DECOMP_OFFSETOF(vector<const cChallenger*>, _M_end_of_storage) == 0xC) ? 1 : -1];
#endif

struct BuddyApiMsgT;

// The error a roster change reports (BuddyMan_moveToRosterList's out word, from BuddyMan_addRosterEntry; names ours). [U] BuddyMan_moveToRosterList:
// 0 on success, 1 when the list is full, 2 when the flag-0x100000 entries are full, 3 for the player's own persona;
// the FE shows "kT_POPUP235MaxBuddiesExceeded" (cFEStateNet_showMaxBuddiesPopup) for kBuddyRosterFull.
enum eBuddyRosterError {
    kBuddyRosterOk = 0,
    kBuddyRosterFull = 1,
    kBuddyRosterTempFull = 2,
    kBuddyRosterSelf = 3
};

struct BuddyMan;

struct BuddyMan {
    char mServerName[0x40];             // 0x000 [U] connect (BuddyMan_connect) strcpy's its host argument (LobbyMan
                                        //       passes the "BUDDYSERVERNAME" tag); BuddyMan_clearConnectSettings clears byte 0
    int miPort;                         // 0x040 [R] ctor -1; [U] connect stores the "BUDDYPORT" number,
                                        //       BuddyMan_clearConnectSettings -1, reconnect (BuddyMan_reconnect) needs it >= 0
    char mUserName[0x20];               // 0x044 [U] connect strcpy's LobbyMan's persona name (LobbyMan + 0x80);
                                        //       reconnect passes it back; BuddyMan_clearConnectSettings clears byte 0
    char mPassword[0x40];               // 0x064 [U] connect strcpy's LobbyMan + 0x4C; BuddyMan_clearConnectSettings clears byte 0
    int miMsgTimeout;                   // 0x0A4 [R] ctor 0x15180 (one day); [U] LobbyMan LobbyMan_onNewsRetrieved stores the
                                        //       "BUDDYMSGTIMEOUT" number; sendMessage (BuddyMan_sendMessage) passes it
    // --- vector<cPrivateMessage*>: received private messages (cPrivateMessage: 3 cBXStrings + vptr, 0x10 bytes,
    //     operator new(0x10, "cPrivateMessage") in BuddyMan_storeMessage)
    int mMessagesAlloc;                 // 0x0A8 [U] the vector's allocator word (BuddyMan_storeMessage's view: alloc); never
                                        //       read or written
    cPrivateMessage** mMessagesStart;   // 0x0AC [R] ctor 0; [U] BuddyMan_getMessage / BuddyMan_getNumMessages (size) / BuddyMan_removeMessageAt
    cPrivateMessage** mMessagesFinish;  // 0x0B0 [R] ctor 0; [U] push_back in BuddyMan_storeMessage, erase in BuddyMan_removeMessageAt
    cPrivateMessage** mMessagesEnd;     // 0x0B4 [R] ctor 0; [U] BuddyMan_storeMessage compares finish with it (capacity)
    // --- vector<cChallenger*>: pending challenges (cChallenger: 0x40 bytes, vptr at 0x3C, operator new(0x40,
    //     "cChallenger") in BuddyMan_addChallenge)
    int mChallengersAlloc;              // 0x0B8 [U] the vector's allocator word (views' `alloc`); never accessed
    cChallenger** mChallengersStart;    // 0x0BC [R] ctor 0; [U] BuddyMan_getChallenge / BuddyMan_findChallenge; FE states read it
    cChallenger** mChallengersFinish;   // 0x0C0 [R] ctor 0; [U] push_back in BuddyMan_addChallenge, erase in BuddyMan_declineChallenge
    cChallenger** mChallengersEnd;      // 0x0C4 [R] ctor 0; [U] BuddyMan_addChallenge compares finish with it
    BuddyApiRefT* mpBuddyApi;           // 0x0C8 [R] ctor 0; [U] BuddyMan_createBuddyApi stores the handle BuddyApi_create creates
                                        //       (version "2003-10-20"); every BuddyApi call passes it;
                                        //       [P] preview 0x18 (same role)
    void* mpRoster;                     // 0x0CC [R] ctor 0; [U] onconnect ('auth' ok) stores BuddyApi_requestRoster's roster;
                                        //       BuddyMan_getNumRosterEntries counts it, BuddyMan_getRosterEntry indexes it; [P] preview 0x1C
    int miError;                        // 0x0D0 [R] ctor 0; [U] onconnect stores the auth error / 1 on a lost
                                        //       connection, connect and disconnect clear it, LobbyMan LobbyMan_update
                                        //       reads it; [P] preview 0x20
    float mfTimeout;                    // 0x0D4 [U] connect stores 30.0f (swc1); [P] preview 0x24 (30.0f, same place)
    int mState;                         // 0x0D8 [R] ctor 0; [U] connect 1 (connecting), onconnect 'auth' ok and
                                        //       disconnect 0, isConnected (BuddyMan_isLoggedIn) tests it != 1;
                                        //       [P] preview 0x28 asserted by "state == idle" (connect) and
                                        //       "state == connecting" (onconnect)
    int mbDisconnected;                 // 0x0DC [R] ctor 0; [U] onconnect sets it on a lost connection or failed
                                        //       login, update (BuddyMan_update) then disconnects and clears it;
                                        //       [P] preview 0x2C (same flow)
    int mbLoggedIn;                     // 0x0E0 [R] ctor 0; [U] onconnect 'auth' ok 1, connect / disconnect 0;
                                        //       isConnected needs it
    int unk_0E4;                        // 0x0E4 [R] ctor 0; no other access seen
    int mbRosterDone;                   // 0x0E8 [R] ctor 0; [U] onrosterupdate (BuddyMan_onrosterupdate) sets it at the first
                                        //       'endr' message, onconnect / disconnect clear it; FE states read it
    cBXString mResource;                // 0x0EC [R] ctor stores the empty cBXString rep; a cBXString: [U] connect
                                        //       assigns the "BUDDYRESOURCE" string, setPresence / addBuddy read it

    // Methods bound to their retail symbols by asm labels.
    void onconnect(int* msg) __asm__("BuddyMan_onconnect");
    void onrosterupdate(int* msg) __asm__("BuddyMan_onrosterupdate");
    void onReceiveMessage(BuddyApiMsgT* msg) __asm__("BuddyMan_onReceiveMessage");
    void onBuddySend() __asm__("BuddyMan_onBuddySend__FPv");
    void BuddyFunctor_onconnect_invoke(void* message, int buddyMan) __asm__("BuddyMan_BuddyFunctor_onconnect_invoke");
    void BuddyFunctor_onReceiveMessage_invoke(void* message, int buddyMan)
        __asm__("BuddyMan_BuddyFunctor_onReceiveMessage_invoke");
    void BuddyFunctor_onrosterupdate_invoke(void* message, int buddyMan)
        __asm__("BuddyMan_BuddyFunctor_onrosterupdate_invoke");
    void BuddyFunctor_onBuddyDelete_invoke(void* message, int buddyMan)
        __asm__("BuddyMan_BuddyFunctor_onBuddyDelete_invoke");
    void BuddyFunctor_onBuddyAdd_invoke(void* message, int buddyMan) __asm__("BuddyMan_BuddyFunctor_onBuddyAdd_invoke");
    void BuddyFunctor_onBuddySend_invoke(void* message, BuddyMan* buddyMan)
        __asm__("BuddyMan_BuddyFunctor_onBuddySend_invoke");
    void clearConnectSettings() __asm__("BuddyMan_clearConnectSettings__FPv");
    void deleteMessages() __asm__("BuddyMan_deleteMessages");
    void connect(void* name_, int port, void* a3_, void* a4_, int a5_) __asm__("BuddyMan_connect");
    void reconnect() __asm__("BuddyMan_reconnect");
    void disconnect() __asm__("BuddyMan_disconnect");
    void update() __asm__("BuddyMan_update");
    void createBuddyApi(void* resourceName) __asm__("BuddyMan_createBuddyApi");
    void destroyBuddyApi() __asm__("BuddyMan_destroyBuddyApi");
    void storeMessage(char* name, char* text, char* date) __asm__("BuddyMan_storeMessage");
    void moveToRosterList(int rawName, int kind, void* out) __asm__("BuddyMan_moveToRosterList");
    int addRosterEntry(char* name, int kind, int* err, char* other) __asm__("BuddyMan_addRosterEntry");
    int countNonTempEntries() __asm__("BuddyMan_countNonTempEntries");
    int countTempEntries() __asm__("BuddyMan_countTempEntries");
    int isBuddyByName(int name) __asm__("BuddyMan_isBuddyByName");
    int isBuddy() __asm__("BuddyMan_isBuddy__FPv");
    int isBlockedByName(int name) __asm__("BuddyMan_isBlockedByName");
    int isBlocked() __asm__("BuddyMan_isBlocked__FPv");
    int isTempEntry(int rosterIndex) __asm__("BuddyMan_isTempEntry");
    int isTempEntryByName(int name) __asm__("BuddyMan_isTempEntryByName");
    int findRosterEntry(int name) __asm__("BuddyMan_findRosterEntry");
    int findRosterEntryNoCase(void** key) __asm__("BuddyMan_findRosterEntryNoCase");
    int getNumRosterEntries() __asm__("BuddyMan_getNumRosterEntries");
    void* getRosterEntry(int idx) __asm__("BuddyMan_getRosterEntry");
    void* getBuddyEntry(int idx) __asm__("BuddyMan_getBuddyEntry");
    void* getBlockedEntry(int idx) __asm__("BuddyMan_getBlockedEntry");
    void sendMessage(const char* name, const char* messageText) __asm__("BuddyMan_sendMessage");
    void setPresence(int presenceState, int locationId, int detail1, int detail2, int detail3)
        __asm__("BuddyMan_setPresence");
    int checkPresenceState(int sel) __asm__("BuddyMan_checkPresenceState");
    int getNumMessages() __asm__("BuddyMan_getNumMessages");
    int countMessagesFrom(int idx) __asm__("BuddyMan_countMessagesFrom");
    int countMessagesFromName(int name) __asm__("BuddyMan_countMessagesFromName");
    bool hasMessageFrom(void* name) __asm__("BuddyMan_hasMessageFrom");
    bool hasAnyMessage(void** nameStr) __asm__("BuddyMan_hasAnyMessage");
    void addChallenge(char* name, int locationId, int gameMode, int gameEvent, int ranked, int multipliers,
                      int powerUps, int numberAI, int pointIcons, char* messageText, int statField2, int statTotal,
                      int statField6, int rank)
        __asm__("BuddyMan_addChallenge");
    int findChallenge(void* name) __asm__("BuddyMan_findChallenge");
    void removeTempEntry(int idx) __asm__("BuddyMan_removeTempEntry");
    void declineChallenge(void* name) __asm__("BuddyMan_declineChallenge");
    bool hasChallengeFrom(char* name) __asm__("BuddyMan_hasChallengeFrom");
    bool hasChallengeFromString(void** name) __asm__("BuddyMan_hasChallengeFromString");
    void* getChallengeFrom(void* name) __asm__("BuddyMan_getChallengeFrom");
    void* getChallenge(unsigned int i) __asm__("BuddyMan_getChallenge");
    bool isInSameGame(int idx) __asm__("BuddyMan_isInSameGame");
    int isInSameGameByName(int name) __asm__("BuddyMan_isInSameGameByName");
    void removeMessage(void* obj) __asm__("BuddyMan_removeMessage");
    void removeMessageAt(int idx) __asm__("BuddyMan_removeMessageAt");
    void* getMessage(unsigned int i) __asm__("BuddyMan_getMessage");
    int func_00263338(int idx) __asm__("func_00263338");
    int func_002633C8(int name) __asm__("func_002633C8");
};

CHECK_OFFSET(BuddyMan, mServerName, 0x000);
CHECK_OFFSET(BuddyMan, miPort, 0x040);
CHECK_OFFSET(BuddyMan, mUserName, 0x044);
CHECK_OFFSET(BuddyMan, mPassword, 0x064);
CHECK_OFFSET(BuddyMan, miMsgTimeout, 0x0A4);
CHECK_OFFSET(BuddyMan, mMessagesAlloc, 0x0A8);
CHECK_OFFSET(BuddyMan, mMessagesStart, 0x0AC);
CHECK_OFFSET(BuddyMan, mMessagesFinish, 0x0B0);
CHECK_OFFSET(BuddyMan, mMessagesEnd, 0x0B4);
CHECK_OFFSET(BuddyMan, mChallengersAlloc, 0x0B8);
CHECK_OFFSET(BuddyMan, mChallengersStart, 0x0BC);
CHECK_OFFSET(BuddyMan, mChallengersFinish, 0x0C0);
CHECK_OFFSET(BuddyMan, mChallengersEnd, 0x0C4);
CHECK_OFFSET(BuddyMan, mpBuddyApi, 0x0C8);
CHECK_OFFSET(BuddyMan, mpRoster, 0x0CC);
CHECK_OFFSET(BuddyMan, miError, 0x0D0);
CHECK_OFFSET(BuddyMan, mfTimeout, 0x0D4);
CHECK_OFFSET(BuddyMan, mState, 0x0D8);
CHECK_OFFSET(BuddyMan, mbDisconnected, 0x0DC);
CHECK_OFFSET(BuddyMan, mbLoggedIn, 0x0E0);
CHECK_OFFSET(BuddyMan, unk_0E4, 0x0E4);
CHECK_OFFSET(BuddyMan, mbRosterDone, 0x0E8);
CHECK_OFFSET(BuddyMan, mResource, 0x0EC);
CHECK_SIZE(BuddyMan, 0xF0);

// The buddy-list manager (BuddyMan::mBuddyMan; preview assert "!mBuddyMan"): set when BuddyMan_createInstance creates it.
extern BuddyMan* BuddyMan_mBuddyMan;

// cChallenger: one pending race challenge received from another player (BuddyMan::mChallengers*). Only BuddyMan's
// challenge handler BuddyMan_addChallenge (called by LobbyMan_onchatmsg with the fields of a "challenge" private message) makes
// one: `new ("cChallenger", 0x20000000, 0) cChallenger(...)` with the constructor inlined (vtable, two cBXStrings, the
// words 0x8..0x34); BuddyMan_declineChallenge / BuddyMan_destroyBuddyApi delete it (the only virtual, the destructor
// _$_11cChallenger, is in unit bx/bxstringctor). Readers: BuddyMan_findChallenge / BuddyMan_hasChallengeFrom /
// BuddyMan_getChallengeFrom / BuddyMan_getChallenge (the name at 0x0) and
// cFEStateChallengeReceivedPopup_onCreateScreen (fe/feasyncfile.cpp, view sRaceSetup_FE68: the race settings).
// No EA path (no out-of-line method besides the destructor); BuddyMan's code is in EA's online/lobbyman.cpp.
// Not in SSX On Tour (no [O]); member names are from retail use.
//
// Size 0x40: [R] the allocation in BuddyMan_addChallenge. No base class: its one virtual (the destructor; vtable
// _vt$11cChallenger = cChallenger_vtbl 0x004810E0, 1 slot) puts the vptr after the data (g++ 2.95), at 0x3C ([R]
// BuddyMan_addChallenge and the destructor store it). A real C++ class (`#pragma interface`), like cPrivateMessage
// (online/privatemessage.h); its destructor is empty (the member destructors destroy the two strings).
// Tags: [R] BuddyMan_addChallenge's stores, the destructor; [U] how retail code uses the field.
class cChallenger {
public:
    cBXString mName;                // 0x00 [R] cBXString(name) (cBXString_cBXString2(this, name)); dtor destroys it;
                                    //      [U] BuddyMan_findChallenge / BuddyMan_hasChallengeFrom / BuddyMan_getChallengeFrom compare it with the
                                    //      challenger's name (strcasecmp / strcmp)
    cBXString mMessage;             // 0x04 [R] cBXString(messageText) (this + 4): the whole chat message; dtor destroys
                                    //      it; [U] the challenge popup copies it to LobbyMan::mMatch.mChallengeMessage
                                    //      (view `name`)
    int miLocation;                 // 0x08 [R] the message's 1st number; [U] the popup stores it in
                                    //      cBENewRaceInterface_newRace.iLocationIdx (view f8)
    int miGameMode;                 // 0x0C [R] 2nd number; [U] the popup's setGameMode (view mode)
    int miGameEvent;                // 0x10 [R] 3rd number; [U] the popup's setGameEvent (view event)
    int mbRanked;                   // 0x14 [R] 4th number as 0/1; [U] the popup: cBENetworkInterface_networkOpt
                                    //      .bIsRankedGame (view f14)
    int mbMultipliers;              // 0x18 [R] 5th number as 0/1; [U] the popup: race-option bit 6 of cBERules_mRules (the
                                    //      multipliers bit, festatenetchallenge mpLBMultipliers) (view f18)
    int mbPowerUps;                 // 0x1C [R] 6th number as 0/1; [U] the popup: race-option bit 8 (power-ups) (view f1C)
    int miNumberAI;                 // 0x20 [R] 7th number; [U] the popup's cBENewRaceInterface_setNumberAI (view numAI)
    int mbPointIcons;               // 0x24 [R] 8th number as 0/1; [U] the popup: race-option bit 7 (point icons) (view f24)
    // 0x28..0x3B: the challenger's lobby stats, a tLobbyStats (online/lobbyman.h, 0x14) that the popup block-copies into
    // LobbyMan::mOpponentStats (view info[5]); written out as its five words with tLobbyStats' names.
    int mRank;                      // 0x28 [R] the 4th number after the signature ("rank"); [U] tLobbyStats::mRank
    int mWins;                      // 0x2C [R] 1st number after the signature (tLobbyStats::mWins, "STAT" field 2)
    int mGamesPlayed;               // 0x30 [R] 2nd number after it (tLobbyStats::mGamesPlayed, "STAT" fields 2 + 3 + 4)
    int mDisconnects;               // 0x34 [R] 3rd number after it (tLobbyStats::mDisconnects, "STAT" field 6)
    int mPing;                      // 0x38 never written by BuddyMan_addChallenge; copied by the popup as tLobbyStats::mPing
    //   the vptr 0x3C [R] cChallenger_vtbl (BuddyMan_addChallenge, the dtor); [U] BuddyMan_declineChallenge /
    //   BuddyMan_destroyBuddyApi delete through it

    // [R] the inline ctor (BuddyMan_addChallenge): the vptr, the two strings, then the words in this order (the rank,
    // 0x28, last). Parameters as BuddyMan::addChallenge passes them.
    cChallenger(const char* name, int locationId, int gameMode, int gameEvent, int ranked, int multipliers,
                int powerUps, int numberAI, int pointIcons, const char* messageText, int wins, int gamesPlayed,
                int disconnects, int rank)
        : mName(name), mMessage(messageText)
    {
        miLocation = locationId;
        miGameMode = gameMode;
        miGameEvent = gameEvent;
        mbRanked = ranked;
        mbMultipliers = multipliers;
        mbPowerUps = powerUps;
        miNumberAI = numberAI;
        mbPointIcons = pointIcons;
        mWins = wins;
        mGamesPlayed = gamesPlayed;
        mDisconnects = disconnects;
        mRank = rank;
    }
    virtual ~cChallenger();         // 1 (_$_11cChallenger)
};

CHECK_OFFSET(cChallenger, mName, 0x00);
CHECK_OFFSET(cChallenger, mMessage, 0x04);
CHECK_OFFSET(cChallenger, miLocation, 0x08);
CHECK_OFFSET(cChallenger, miGameMode, 0x0C);
CHECK_OFFSET(cChallenger, miGameEvent, 0x10);
CHECK_OFFSET(cChallenger, mbRanked, 0x14);
CHECK_OFFSET(cChallenger, mbMultipliers, 0x18);
CHECK_OFFSET(cChallenger, mbPowerUps, 0x1C);
CHECK_OFFSET(cChallenger, miNumberAI, 0x20);
CHECK_OFFSET(cChallenger, mbPointIcons, 0x24);
CHECK_OFFSET(cChallenger, mRank, 0x28);
CHECK_OFFSET(cChallenger, mWins, 0x2C);
CHECK_OFFSET(cChallenger, mGamesPlayed, 0x30);
CHECK_OFFSET(cChallenger, mDisconnects, 0x34);
CHECK_OFFSET(cChallenger, mPing, 0x38);
CHECK_SIZE(cChallenger, 0x40);
__asm__("_vt$11cChallenger = cChallenger_vtbl");   // g++'s name for the retail vtable

#endif /* ONLINE_BUDDYMAN_H */
