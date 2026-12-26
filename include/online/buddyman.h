#ifndef ONLINE_BUDDYMAN_H
#define ONLINE_BUDDYMAN_H
#pragma interface

// BuddyMan: the EA Messenger client: the login to the buddy server, the roster (buddies, blocked players and
// strangers who wrote), the private messages and the challenges received. The class and method names are EA's.
// Evidence: docs/classes/buddyman.md.

#include "layout.h"
#include "vtable.h"
#include "bx/bxstring.h"
#include "bx/memman.h"
#include "bx/ptrvector.h"
#include "online/buddyroster.h"
#include "online/lobbyman.h"        // tLobbyStats

struct BuddyApiRefT;
struct BuddyApiMsgT;
struct SortListT;
struct cPrivateMessage;
struct cChallenger;

// Their vectors' _M_insert_aux (online/voipman.cpp).
extern "C" void vector_cPrivateMessage_M_insert_aux(vector<cPrivateMessage*>* self, cPrivateMessage** pos,
                                                    cPrivateMessage* const& x);
extern "C" void vector_cChallenger_M_insert_aux(vector<cChallenger*>* self, cChallenger** pos, cChallenger* const& x);

inline void vector_insertAux(vector<cPrivateMessage*>* self, cPrivateMessage** pos, cPrivateMessage* const& x)
{
    vector_cPrivateMessage_M_insert_aux(self, pos, x);
}

inline void vector_insertAux(vector<cChallenger*>* self, cChallenger** pos, cChallenger* const& x)
{
    vector_cChallenger_M_insert_aux(self, pos, x);
}

// tBuddyRosterEntry::mFlags (names ours; BuddyApi has more).
enum {
    kRosterFlag_Buddy = 0x4,
    kRosterFlag_Blocked = 0x200,
    kRosterFlag_Temp = 0x100000,
    kRosterFlag_WatchPresence = 0x800000    // BuddyApi asks the server for the player's presence
};

// An entry of the roster that BuddyApi keeps (the layout is seg/seg_2F0F40.c's; names ours).
struct tBuddyRosterEntry {
    char mName[0x20];                   // 0x00
    char mGroup[0x20];                  // 0x20
    char mProduct[0x14];                // 0x40 the game the player is in
    char mPresence[0x50];               // 0x54 what that game says about it: tags, as setPresence writes them
    char mLanguage[3];                  // 0xA4
    char mShow;                         // 0xA7 0 offline, 1 online, 2 away, 3 away for long, 4 busy, 5 passive
    int mFlags;                         // 0xA8 kRosterFlag_*
    char unk_AC[0x14];
};

struct BuddyMan {
    char mServerName[0x40];             // 0x000 the login, kept for reconnect()
    int miPort;                         // 0x040 -1: none yet
    char mUserName[0x20];               // 0x044
    char mPassword[0x40];               // 0x064
    int miMsgTimeout;                   // 0x0A4 seconds the server keeps a message (a day, or what the lobby says)
    vector<cPrivateMessage*> mMessages; // 0x0A8
    vector<cChallenger*> mChallengers;  // 0x0B8 the challenges received and not answered yet
    BuddyApiRefT* mpBuddyApi;           // 0x0C8
    SortListT* mpRoster;                // 0x0CC of tBuddyRosterEntry, by name
    int miError;                        // 0x0D0 1 for a lost connection, else the login's error
    float mfTimeout;                    // 0x0D4 set to 30 s, never read
    int mState;                         // 0x0D8 0 idle, 1 connecting
    int mbDisconnected;                 // 0x0DC update() has to disconnect
    int mbLoggedIn;                     // 0x0E0
    int unk_0E4;                        // 0x0E4 cleared, never read
    int mbRosterDone;                   // 0x0E8 the whole roster has come
    cBXString mResource;                // 0x0EC the game's name on the buddy server

    BuddyMan();
    ~BuddyMan();

    static void createInstance();
    static void destroyInstance();
    static inline BuddyMan* getBuddyMan();

    void connect(const char* serverName, int port, const char* userName, const char* password, const char* resource);
    void reconnect();
    void disconnect();
    int isLoggedIn() __asm__("BuddyMan_isLoggedIn");
    void update();
    void clearConnectSettings();
    void createBuddyApi(const char* resourceName);
    void destroyBuddyApi();

    // BuddyApi's callbacks and what they call.
    void onconnect(BuddyApiMsgT* msg);
    void onrosterupdate(BuddyApiMsgT* msg);
    void onReceiveMessage(BuddyApiMsgT* msg);
    void onBuddyDelete(BuddyApiMsgT* msg);
    void onBuddyAdd(BuddyApiMsgT* msg);
    void onBuddySend(BuddyApiMsgT* msg);
    static void BuddyFunctor_onconnect_invoke(BuddyApiRefT* buddy, BuddyApiMsgT* msg, void* buddyMan);
    static void BuddyFunctor_onReceiveMessage_invoke(BuddyApiRefT* buddy, BuddyApiMsgT* msg, void* buddyMan);
    static void BuddyFunctor_onrosterupdate_invoke(BuddyApiRefT* buddy, BuddyApiMsgT* msg, void* buddyMan);
    static void BuddyFunctor_onBuddyDelete_invoke(BuddyApiRefT* buddy, BuddyApiMsgT* msg, void* buddyMan);
    static void BuddyFunctor_onBuddyAdd_invoke(BuddyApiRefT* buddy, BuddyApiMsgT* msg, void* buddyMan);
    static void BuddyFunctor_onBuddySend_invoke(BuddyApiRefT* buddy, BuddyApiMsgT* msg, void* buddyMan);

    // The roster. An index is -1 when the player isn't in it; the is...() functions then say no.
    int getNumRosterEntries();
    tBuddyRosterEntry* getRosterEntry(int idx);
    tBuddyRosterEntry* getBuddyEntry(int idx);
    tBuddyRosterEntry* getBlockedEntry(int idx);
    int findRosterEntry(const char* name);
    int findRosterEntryNoCase(cBXString* name);
    void moveToRosterList(const char* name, eBuddyRosterList list, eBuddyRosterError* error);
    int addRosterEntry(const char* name, eBuddyRosterList list, eBuddyRosterError* error, tBuddyRosterEntry* old);
    void removeTempEntry(int idx);
    int countNonTempEntries();
    int countTempEntries();
    int isBuddyByName(const char* name);
    bool isBuddy(int rosterIndex);
    int isBlockedByName(const char* name);
    bool isBlocked(int rosterIndex);
    int isTempEntry(int rosterIndex);
    int isTempEntryByName(const char* name);
    int isOnline(int idx);
    int isOnlineByName(const char* name);
    bool isInSameGame(int idx);
    int isInSameGameByName(const char* name);

    // The presence shown to the others.
    void setPresence(int show, int locationId, const char* detail1, const char* detail2, const char* detail3);
    int checkPresenceState(int show);

    // The private messages.
    void sendMessage(const char* name, const char* messageText);
    void storeMessage(const char* name, const char* text, const char* date);
    static void addMessageSendersToRoster();
    int getNumMessages();
    cPrivateMessage* getMessage(unsigned int i);
    int countMessagesFrom(int rosterIndex);
    int countMessagesFromName(const char* name);
    bool hasMessageFrom(const char* name);
    bool hasAnyMessage(cBXString* name);
    void removeMessage(cPrivateMessage* message);
    void removeMessageAt(int idx);
    void deleteMessages();

    // The challenges.
    void addChallenge(const char* name, int locationId, int gameMode, int gameEvent, int ranked, int noMultipliers,
                      int noPowerUps, int numberAI, int noPointIcons, const char* messageText, int wins,
                      int gamesPlayed, int disconnects, int rank);
    int findChallenge(const char* name);
    cChallenger* getChallenge(unsigned int i);
    cChallenger* getChallengeFrom(const char* name);
    bool hasChallengeFrom(const char* name);
    bool hasChallengeFromString(cBXString* name);
    void declineChallenge(const char* name);
};

CHECK_OFFSET(BuddyMan, mServerName, 0x000);
CHECK_OFFSET(BuddyMan, miPort, 0x040);
CHECK_OFFSET(BuddyMan, mUserName, 0x044);
CHECK_OFFSET(BuddyMan, mPassword, 0x064);
CHECK_OFFSET(BuddyMan, miMsgTimeout, 0x0A4);
CHECK_OFFSET(BuddyMan, mMessages, 0x0A8);
CHECK_OFFSET(BuddyMan, mChallengers, 0x0B8);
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
CHECK_OFFSET(tBuddyRosterEntry, mPresence, 0x54);
CHECK_OFFSET(tBuddyRosterEntry, mFlags, 0xA8);

// The buddy-list manager; BuddyMan::createInstance makes it.
extern BuddyMan* BuddyMan_mBuddyMan;

// The buddy-list manager, created and connected again when needed (name ours: retail has this inlined at every use).
inline BuddyMan* BuddyMan::getBuddyMan()
{
    if (BuddyMan_mBuddyMan == 0) {
        createInstance();
    }
    if (BuddyMan_mBuddyMan->isLoggedIn() == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    return BuddyMan_mBuddyMan;
}

// A challenge received from another player: what "challenge" message it came in, and its race.
class cChallenger {
public:
    cBXString mName;                // 0x00 who sent it
    cBXString mMessage;             // 0x04 the whole message
    int miLocation;                 // 0x08
    int miGameMode;                 // 0x0C
    int miGameEvent;                // 0x10
    int mbRanked;                   // 0x14
    int mbNoMultipliers;              // 0x18
    int mbNoPowerUps;                 // 0x1C
    int miNumberAI;                 // 0x20
    int mbNoPointIcons;               // 0x24
    tLobbyStats mStats;             // 0x28 the sender's; mPing is never set
    //   vptr 0x3C

    cChallenger(const char* name, int locationId, int gameMode, int gameEvent, int ranked, int noMultipliers,
                int noPowerUps, int numberAI, int noPointIcons, const char* messageText, int wins, int gamesPlayed,
                int disconnects, int rank)
        : mName(name), mMessage(messageText)
    {
        miLocation = locationId;
        miGameMode = gameMode;
        miGameEvent = gameEvent;
        mbRanked = ranked;
        mbNoMultipliers = noMultipliers;
        mbNoPowerUps = noPowerUps;
        miNumberAI = numberAI;
        mbNoPointIcons = noPointIcons;
        mStats.mWins = wins;
        mStats.mGamesPlayed = gamesPlayed;
        mStats.mDisconnects = disconnects;
        mStats.mRank = rank;
    }
    virtual ~cChallenger();
};

CHECK_OFFSET(cChallenger, mName, 0x00);
CHECK_OFFSET(cChallenger, mMessage, 0x04);
CHECK_OFFSET(cChallenger, miLocation, 0x08);
CHECK_OFFSET(cChallenger, miGameMode, 0x0C);
CHECK_OFFSET(cChallenger, miGameEvent, 0x10);
CHECK_OFFSET(cChallenger, mbRanked, 0x14);
CHECK_OFFSET(cChallenger, mbNoMultipliers, 0x18);
CHECK_OFFSET(cChallenger, mbNoPowerUps, 0x1C);
CHECK_OFFSET(cChallenger, miNumberAI, 0x20);
CHECK_OFFSET(cChallenger, mbNoPointIcons, 0x24);
CHECK_OFFSET(cChallenger, mStats, 0x28);
CHECK_SIZE(cChallenger, 0x40);
RETAIL_VTABLE_ALIAS("_vt$11cChallenger", "cChallenger_vtbl")

#endif /* ONLINE_BUDDYMAN_H */
