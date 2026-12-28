#ifndef ONLINE_LOBBYMAN_H
#define ONLINE_LOBBYMAN_H

// LobbyMan: the client of EA's lobby server: accounts, personas, rooms, chat, rankings, quick match and challenges. It
// sends DirtySock's LobbyApi a command, the answer comes to an on...() method, and that queues an online::Event for the
// front end. The class and most names are EA's. Evidence: docs/classes/lobbyman.md.

#include "layout.h"
#include "bx/bxstring.h"
#include "online/eventlist.h"
#include "online/event.h"

struct LobbyApiRefT;
struct LobbyApiMsgT;
struct LobbyApiRankT;
struct SortListT;
struct HostentT;                    // DirtySock's lookup of a server's name (dirtysock/dirtynet.h)
struct NetGameUtilRefT;
struct tRiderStats;
typedef void (*LobbyApiProcT)(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* context);

// What the account screens fill in, or the account signed in to.
struct tLobbyAccount {
    cBXString mName;                // 0x00
    cBXString mPassword;            // 0x04
    cBXString mConfirmPassword;     // 0x08
    cBXString mMail;                // 0x0C
    cBXString mParentMail;          // 0x10
    cBXString mNameOptions[4];      // 0x14 free names the server suggests when the one asked for is taken
    int mNumNameOptions;            // 0x24
    int mBornMonth;                 // 0x28
    int mBornDay;                   // 0x2C
    int mBornYear;                  // 0x30
    int mGender;                    // 0x34 0 male, 1 female
    int mSpam[2];                   // 0x38 mail wanted: from EA, from its partners
    int mLegalAccepted;             // 0x40
    int mChangePassword;            // 0x44 what editAccount() is to change
    int mChangeSpam;                // 0x48
    int mChangeMail;                // 0x4C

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

// A player's results online.
struct tLobbyStats {
    int mRank;                      // 0x00
    int mWins;                      // 0x04
    int mGamesPlayed;               // 0x08
    int mDisconnects;               // 0x0C
    int mPing;                      // 0x10 of a player in the room; -1 where it isn't known
};

CHECK_OFFSET(tLobbyStats, mRank, 0x00);
CHECK_OFFSET(tLobbyStats, mWins, 0x04);
CHECK_OFFSET(tLobbyStats, mGamesPlayed, 0x08);
CHECK_OFFSET(tLobbyStats, mDisconnects, 0x0C);
CHECK_OFFSET(tLobbyStats, mPing, 0x10);
CHECK_SIZE(tLobbyStats, 0x14);

// LobbyMan::mEventList: the event queue (online/eventlist.h), made and emptied with its owner.
struct tLobbyEventList : public sEventList {
    tLobbyEventList();
    ~tLobbyEventList();
};
CHECK_SIZE(tLobbyEventList, 0x8);

// The game the server has set up.
struct sMatchStrings {
    cBXString mGameName;            // 0x0
    cBXString mChallengeMessage;    // 0x4 the "challenge" message it came from: its race (cChallenger::mMessage)
    cBXString mHostName;            // 0x8
    cBXString mOppoName;            // 0xC
};
CHECK_OFFSET(sMatchStrings, mGameName, 0x0);
CHECK_OFFSET(sMatchStrings, mChallengeMessage, 0x4);
CHECK_OFFSET(sMatchStrings, mHostName, 0x8);
CHECK_OFFSET(sMatchStrings, mOppoName, 0xC);

struct LobbyMan {
    enum { kRoomIndex_None = -1 };      // for peekRoom and joinRoomAt: out of the room
    enum { kRankSlot_Count = 29 };      // the rankings the server has

    // mState. The names are EA's where the July 2003 preview's asserts have them; that build counts a little
    // differently.
    enum {
        disconnected = 0,
        idle = 1,                       // connected, no command under way
        looking_up_server = 2,
        connecting = 3,
        creating_account = 4,
        editing_account = 5,
        requesting_lost_account = 6,
        requesting_lost_password = 7,
        authenticating = 8,
        selecting_persona = 9,
        creating_persona = 10,
        deleting_persona = 11,
        selecting_room = 12,
        retrieving_news = 14,
        reporting_abuse = 16,
        creating_room = 17,
        requesting_quickmatch = 18,
        awaiting_quickmatch = 20,
        sending_challenge = 21,         // the challenge is accepted: this side tells the server, as the host
        awaiting_game = 22,             // a challenge is out, no answer yet
        locking_challenge = 23,         // accepted the other's challenge, which has to confirm it
        awaiting_play = 24,             // both have told the server, which has to start the game
        in_game = 25,
        connecting_buddies = 26,
        requesting_stats = 27
    };

    int mState;                     // 0x000
    int mServerAddr;                // 0x004
    int mAuthenticated;             // 0x008
    int mLoggedIn;                  // 0x00C signed in, a persona chosen and the news read
    int mDisconnected;              // 0x010 the connection was lost: update() has to clean up
    int mbUseCachedAddr;            // 0x014
    int mHaveCPAT;                  // 0x018 the login's answer had a CPAT, which selectPersona() sends back hashed
    char mCPAT[0x24];               // 0x01C
    int mRequestId;                 // 0x040 of the last command
    int mFindingPlayer;             // 0x044
    cBXString mUserName;            // 0x048 the account to sign in to
    cBXString mPassword;            // 0x04C
    int mDeletePersonaIdx;          // 0x050
    LobbyApiRefT* mpLobbyApi;       // 0x054
    HostentT* mpHostLookup;         // 0x058
    SortListT* mpRoomList;          // 0x05C of LobbyApiRoomT
    SortListT* mpUserList;          // 0x060 of LobbyApiUserT: who is in the room
    SortListT* mpRankList;          // 0x064 of LobbyApiRankT
    int unk_068;                    // 0x068 nothing found that uses it
    int mNumPersonas;               // 0x06C
    cBXString mPersonas[4];         // 0x070
    cBXString mPersona;             // 0x080 the one chosen: this player's name online
    cBXString mRoomName;            // 0x084
    sMatchStrings mMatch;           // 0x088
    cBXString mOpponent;            // 0x098
    cBXString mAuth;                // 0x09C the game's key, for the report of its result
    int mWhen;                      // 0x0A0 when the game was made
    int mCtrlId;                    // 0x0A4 the controller of the player who is online
    int mHostAddr;                  // 0x0A8
    int mOppoAddr;                  // 0x0AC
    int mSeed;                      // 0x0B0
    int mIsHost;                    // 0x0B4
    tLobbyStats mStats;             // 0x0B8
    tLobbyStats mOpponentStats;     // 0x0CC
    float mTimeout;                 // 0x0E0 seconds until the state is given up
    float mCountdown;               // 0x0E4 counted down, never set
    cBXString mServerName;          // 0x0E8
    tLobbyEventList mEventList;     // 0x0EC
    NetGameUtilRefT* mpConfig;      // 0x0F4 finds players on the local network
    int mRankSlot;                  // 0x0F8 the ranking on show, 0..28
    int unk_0FC;                    // 0x0FC cleared, never read
    void* mpSlotTag;                // 0x100 set, never read
    unsigned int mRankCount[kRankSlot_Count];   // 0x104 the rows asked for so far
    unsigned int mRankRequest[kRankSlot_Count]; // 0x178 the command that did
    SortListT* mRankSnapshot[kRankSlot_Count];  // 0x1EC the rows that came, of LobbyApiRankT
    tLobbyAccount mNewAccount;      // 0x260 the account form
    tLobbyAccount mAccount;         // 0x2B0 the account signed in to

    LobbyMan();
    ~LobbyMan();
    static void createInstance();
    static void destroyInstance();

    void update();
    void connect(int useCachedAddr);
    void disconnect();
    cBXString getErrorText(unsigned int code);

    // The account.
    void createAccount(tLobbyAccount* account);
    void editAccount(tLobbyAccount* account);
    void requestLostAccount(const char* mail);
    void requestLostPassword(const char* name);
    void authenticate();
    void cancelAuthentication();
    void resetNewAccount();
    void readNameOptions(LobbyApiMsgT* msg);

    // The personas: the up to four names an account plays under.
    void selectPersonaAt(int personaIndex);
    void selectPersona(const char* name);
    void createPersona(const char* name);
    void deletePersona(int idx);
    void requestStats();
    void requestNews(int which);        // 0: where the buddy server is, 1: the text for the news screen

    // The chat rooms.
    int getnumrooms();
    char* getRoomNameAt(int roomIndex);
    int isRoomLocked(int roomIndex);
    char* getRoomName();
    bool isInRoom();
    void peekRoom(int idx);
    void joinRoomAt(int idx, const char* password);
    void joinRoom(const char* name, const char* password);
    void createRoom(const char* channel, const char* name, const char* password);
    int getNumUsers();
    char* getUserName(int idx, int* outIsSelf);
    int getUserFlag(int userIndex);     // is it this player?
    void getUserInfo(int userIndex, tLobbyStats* out);
    void sendChatMessage(const char* text);
    void postChatEvent(const char* sender, const char* text);

    // Other players.
    void findPlayer(const char* name);
    void requestPlayerInfo(const char* name);
    void pingPlayer(const char* name, int addr);
    void pingUser(int userIndex);
    void reportAbuse(const char* name);

    // The rankings.
    void selectRankList(int slot);
    void requestRankRows(int start, int range, int prevSlot);
    unsigned int getNumRankRows();
    LobbyApiRankT* getRankRow(int rowIndex, int* outValue, int* outSecond);

    // Finding a game.
    void startQuickMatch(const void* wishes, int ctrlId);
    void cancelQuickMatch();
    void challengeUser(int idx, int ctrlId);
    void challengePlayer(const char* name, int ctrlId);
    void cancelChallenge(int notify, int tellOpponent);
    void lockChallenge(const char* name, int ctrlId);
    void clearChallenge();
    void leaveGame(int event);
    void reportRaceResult(int sendAuth, int riderA, int riderB, const tRiderStats* statsA, const tRiderStats* statsB);

    // The messages that two players' games send each other about a challenge.
    void sendPrivateMessage(const char* recipient, const char* text);
    void sendDecline(const char* playerName);
    void sendAbortChallenge();
    void sendLockChallenge(const char* playerName, int newState);
    void sendHostChallenge(const char* name);
    void sendGuestChallenge(const char* name);

    // Queues an event that has no data but its type (tNetEventType). In online/eventlist.inl.
    void postEvent(int type);
    void postEvent(online_Event* event);

    void sendRequest(int newState, int tag, const char* record, LobbyApiProcT proc, float timeout);
    void createLobbyApi();
    void destroyLobbyApi();
    void openLists();
    void closeLists();
    void releaseRankSnapshots();
    void createConfig();
    void destroyConfig();
    int getConfigValue(const char* player, int def);    // a player's address: on the local network, else def

    // LobbyApi's callbacks and the methods they call.
    void onincomingmsg(LobbyApiMsgT* msg);
    void onconnectionmsg(LobbyApiMsgT* msg);
    void onlobbyconnect(LobbyApiMsgT* msg);
    void onaccountcreated(LobbyApiMsgT* msg);
    void onaccountedited(LobbyApiMsgT* msg);
    void onlostaccountrequestsent(LobbyApiMsgT* msg);
    void onlostpasswordrequestsent(LobbyApiMsgT* msg);
    void onauthentication(LobbyApiMsgT* msg);
    void onpersonaselected(LobbyApiMsgT* msg);
    void onpersonacreated(LobbyApiMsgT* msg);
    void onpersonadeleted(LobbyApiMsgT* msg);
    void handleStatsReply(LobbyApiMsgT* msg);
    void onNewsRetrieved(LobbyApiMsgT* msg);
    void onroomlistupdate(LobbyApiMsgT* msg);
    void onuserlistupdate(LobbyApiMsgT* msg);
    void onroomselected(LobbyApiMsgT* msg);
    void onRoomCreated(LobbyApiMsgT* msg);
    void onchatmsg(LobbyApiMsgT* msg);
    void onmessagesent(LobbyApiMsgT* msg);
    void onPlayerFound(LobbyApiMsgT* msg);
    void handlePlayerInfoReply(LobbyApiMsgT* msg);
    void onPingReceived(LobbyApiMsgT* msg);
    void onAbuseReportReceived(LobbyApiMsgT* msg);
    void onranklistupdate(LobbyApiMsgT* msg);
    void onRanklistRetrieved(LobbyApiMsgT* msg);
    void onQuickMatchResponse(LobbyApiMsgT* msg);
    void onchallengeresponse(LobbyApiMsgT* msg);
    void onplaymsg(LobbyApiMsgT* msg);
    void onresultsreportresponse(LobbyApiMsgT* msg);
    static void LobbyFunctor_onroomlistupdate_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onuserlistupdate_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onranklistupdate_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onincomingmsg_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onchatmsg_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onconnectionmsg_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onplaymsg_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onlobbyconnect_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onaccountcreated_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onaccountedited_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onlostaccountrequestsent_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onlostpasswordrequestsent_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onauthentication_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onpersonaselected_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onpersonacreated_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onpersonadeleted_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onroomselected_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onRoomCreated_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onPingReceived_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onAbuseReportReceived_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onNewsRetrieved_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onRanklistRetrieved_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onPlayerFound_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onQuickMatchResponse_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onchallengeresponse_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onresultsreportresponse_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_handleStatsReply_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_handlePlayerInfoReply_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);
    static void LobbyFunctor_onmessagesent_invoke(LobbyApiRefT* lobby, LobbyApiMsgT* msg, void* lobbyMan);

    static float challengeCountdown __asm__("LobbyMan_challengeCountdown");    // whole seconds, for the screens
    static int cachedServerAddr __asm__("LobbyMan_cachedServerAddr");          // the server's address, once looked up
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
CHECK_OFFSET(LobbyMan, mCtrlId, 0x0A4);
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

// The lobby manager; LobbyMan::createInstance makes it.
extern LobbyMan* LobbyMan_mLobbyMan;

extern "C" char* lobbyman_getLanguageCode();
extern "C" void lobbyman_postEventToTopScreen(online::Event* event);

// The order of BuddyMan's roster.
extern "C" int lobbyman_compareRosterNames(void* list, int sortParam, void* lhs, void* rhs);

// Text in a tag: a leading ' becomes `, and back.
extern "C" int cDirtysock_tag_TagFieldSetUnk(char* buf, int size, const char* key, const char* value);

#endif /* ONLINE_LOBBYMAN_H */
