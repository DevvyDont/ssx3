#ifndef ONLINE_ONLINEEVENT_H
#define ONLINE_ONLINEEVENT_H
#pragma interface

// What the online code tells the front end: LobbyMan, BuddyMan, cConnMan and cSetupMan queue these on
// LobbyMan::mEventList, and lobbyman_postEventToTopScreen hands each to the state on top. Evidence:
// docs/classes/onlineevent.md. The class names are EA's, but for ServerDownEvent, ChatEvent, PlayerInfoEvent and the
// four Setup ones.

#include "layout.h"
#include "vtable.h"
#include "libc.h"
#include "bx/memman.h"
#include "bx/bxstring.h"
#include "online/lobbyman.h"            // tLobbyStats
#include "online/event.h"               // online::Event

// online::Event::mType, by the code that posts it. Names ours, after EA's LobbyMan / BuddyMan callback where one posts
// it. Values a front-end state lists in a switch but nothing posts (221, 234, 235, 241, 250) stay numbers.
enum tNetEventType {
    // LobbyMan: a request that went out, then its answer
    kNetEvent_Connecting = 200,               // LobbyMan::connect
    kNetEvent_LobbyConnect = 201,             // LobbyMan::onlobbyconnect
    kNetEvent_CreatingAccount = 202,          // LobbyMan::createAccount
    kNetEvent_AccountCreated = 203,           // LobbyMan::onaccountcreated
    kNetEvent_EditingAccount = 205,           // LobbyMan::editAccount
    kNetEvent_AccountEdited = 206,            // LobbyMan::onaccountedited
    kNetEvent_LostAccountRequestSent = 207,   // LobbyMan::onlostaccountrequestsent
    kNetEvent_RequestingLostPassword = 208,   // LobbyMan::requestLostPassword
    kNetEvent_RequestingLostAccount = 209,    // LobbyMan::requestLostAccount
    kNetEvent_LostPasswordRequestSent = 210,  // LobbyMan::onlostpasswordrequestsent
    kNetEvent_Authenticating = 211,           // LobbyMan::authenticate
    kNetEvent_Authentication = 212,           // LobbyMan::onauthentication
    kNetEvent_CreatingPersona = 213,          // LobbyMan::createPersona
    kNetEvent_PersonaCreated = 214,           // LobbyMan::onpersonacreated
    kNetEvent_DeletingPersona = 215,          // LobbyMan::deletePersona
    kNetEvent_PersonaDeleted = 216,           // LobbyMan::onpersonadeleted
    kNetEvent_SelectingPersona = 217,         // LobbyMan::selectPersona
    kNetEvent_PersonaSelected = 218,          // LobbyMan::onpersonaselected
    kNetEvent_RoomSelected = 220,             // LobbyMan::onroomselected
    kNetEvent_Chat = 222,                     // LobbyMan::postChatEvent (a ChatEvent)
    kNetEvent_RoomListUpdate = 223,           // LobbyMan::onroomlistupdate
    kNetEvent_UserListUpdate = 224,           // LobbyMan::onuserlistupdate
    kNetEvent_RankListUpdate = 225,           // LobbyMan::onranklistupdate
    kNetEvent_News = 226,                     // LobbyMan::onNewsRetrieved (a NewsEvent)
    kNetEvent_PlayerFound = 227,              // LobbyMan::onPlayerFound (a FindPlayerEvent)
    kNetEvent_RoomCreated = 228,              // LobbyMan::onRoomCreated
    kNetEvent_Ping = 229,                     // LobbyMan::onPingReceived (a PingEvent)
    kNetEvent_QuickMatchTimeout = 230,        // LobbyMan::update
    kNetEvent_QuickMatchCancelled = 231,      // LobbyMan::cancelQuickMatch
    kNetEvent_AbuseReported = 232,            // LobbyMan::onAbuseReportReceived
    // Challenges
    kNetEvent_ChallengeReceived = 236,        // BuddyMan::addChallenge
    kNetEvent_ChallengeDeclined = 237,        // LobbyMan::onchatmsg ("decline")
    kNetEvent_ChallengeAborted = 238,         // LobbyMan::onchatmsg ("abort"), LobbyMan::cancelChallenge
    kNetEvent_GameStarting = 239,             // LobbyMan::onplaymsg: the server has paired the two players
    kNetEvent_ChallengeIgnored = 240,         // LobbyMan::onchatmsg ("ignore")
    kNetEvent_ChallengeBadVersion = 242,      // LobbyMan::onchatmsg ("badversion")
    // cSetupMan: the two players' character select and rules screens
    kNetEvent_OpponentCharacter = 243,        // the opponent's character arrived
    kNetEvent_HostCharacterConfirmed = 244,
    kNetEvent_ClientCharacterConfirmed = 245,
    kNetEvent_CharactersConfirmed = 246,      // both: on to the bragging rights screen
    kNetEvent_CharacterWithdrawn = 247,
    kNetEvent_OpponentCancelledSetup = 248,   // also the message that tells the opponent (cSetupMan::cancelSetup)
    kNetEvent_CancelledSetup = 249,
    kNetEvent_SetupRow = 251,                 // a SetupRowEvent
    kNetEvent_SetupRule = 252,                // a SetupRuleEvent
    kNetEvent_SetupLock = 253,                // a SetupLockEvent
    kNetEvent_SetupUnlock = 254,              // a SetupUnlockEvent
    // LobbyMan again
    kNetEvent_ReportingResults = 256,         // LobbyMan::reportRaceResult
    kNetEvent_ResultsReported = 257,          // LobbyMan::onresultsreportresponse
    kNetEvent_Error = 258,                    // online::ErrorEvent (the lobby callbacks' failures)
    // BuddyMan
    kNetEvent_BuddyError = 259,               // online::BuddyErrorEvent
    kNetEvent_BuddyConnect = 260,             // BuddyMan::onconnect
    kNetEvent_NetConnected = 261,             // cConnMan::update: the network connection is up
    kNetEvent_BuddyRosterUpdate = 262,        // BuddyMan::onrosterupdate
    kNetEvent_BuddyRosterDone = 263,          // BuddyMan::onrosterupdate: the first full list
    kNetEvent_BuddyTempReplaced = 264,        // BuddyMan::storeMessage and addChallenge: a temporary entry made room
    kNetEvent_MessageReceived = 265,          // BuddyMan::onReceiveMessage
    kNetEvent_BuddyAdd = 266,                 // BuddyMan::onBuddyAdd
    kNetEvent_BuddyDelete = 267,              // BuddyMan::onBuddyDelete
    kNetEvent_ChallengeCancelled = 268,       // cSetupMan::cancelSetup, cGameConnMan::shutdown
    kNetEvent_PlayerInfo = 269,               // LobbyMan::handlePlayerInfoReply (a PlayerInfoEvent)
    kNetEvent_FoundSelf = 270,                // LobbyMan::findPlayer: the player's own name
    kNetEvent_ChallengeLocked = 272,          // LobbyMan::sendLockChallenge
    kNetEvent_LoggedIn = 273,                 // LobbyMan::onNewsRetrieved
    kNetEvent_ChallengeTimeout = 274,         // LobbyMan::update, cGameConnMan::shutdown
    kNetEvent_ConnectionLost = 275,           // cGameConnMan::update: the opponent's channel failed during setup
    kNetEvent_Update = 276,                   // cFEStateNet::onUpdate, every frame; never queued
    kNetEvent_ConnectionMsg = 277,            // LobbyMan::onconnectionmsg (and LobbyMan::update)
    kNetEvent_NetError = 278                  // online::NetErrorEvent
};

// The four-character codes of the LobbyApi and BuddyApi messages that are not errors (names ours, after the ASCII).
enum tLobbyMsgCode {
    kLobbyMsg_disc = 0x64697363,        // 'disc'
    kLobbyMsg_new0 = 0x6E657730,        // 'new0'
    kLobbyMsg_new1 = 0x6E657731,        // 'new1'
    kLobbyMsg_priv = 0x70726976,        // 'priv'
    kBuddyMsg_auth = 0x61757468,        // 'auth'
    kBuddyMsg_conn = 0x636F6E6E         // 'conn'
};

// The codes of online::ErrorEvent (the lobby server's answers) and online::NetErrorEvent (a lost connection: '-'
// first); names ours, after the ASCII. cFEStateNet::buildErrorPopup and getNetErrorText have a text for each.
enum tOnlineErrorCode {
    kLobbyErr_ajoi = 0x616A6F69,        // 'ajoi'
    kLobbyErr_aunr = 0x61756E72,        // 'aunr'
    kLobbyErr_auth = 0x61757468,        // 'auth'
    kLobbyErr_badc = 0x62616463,        // 'badc'
    kLobbyErr_blak = 0x626C616B,        // 'blak'
    kLobbyErr_bogu = 0x626F6775,        // 'bogu'
    kLobbyErr_born = 0x626F726E,        // 'born'
    kLobbyErr_cdev = 0x63646576,        // 'cdev'
    kLobbyErr_chal = 0x6368616C,        // 'chal'
    kLobbyErr_chet = 0x63686574,        // 'chet'
    kLobbyErr_dber = 0x64626572,        // 'dber'
    kLobbyErr_defp = 0x64656670,        // 'defp'
    kLobbyErr_dete = 0x64657465,        // 'dete'
    kLobbyErr_disa = 0x64697361,        // 'disa'
    kLobbyErr_dnsf = 0x646E7366,        // 'dnsf'
    kLobbyErr_down = 0x646F776E,        // 'down'
    kLobbyErr_dupl = 0x6475706C,        // 'dupl'
    kLobbyErr_econ = 0x65636F6E,        // 'econ'
    kLobbyErr_elen = 0x656C656E,        // 'elen'
    kLobbyErr_filt = 0x66696C74,        // 'filt'
    kLobbyErr_full = 0x66756C6C,        // 'full'
    kLobbyErr_gend = 0x67656E64,        // 'gend'
    kLobbyErr_gpar = 0x67706172,        // 'gpar'
    kLobbyErr_host = 0x686F7374,        // 'host'
    kLobbyErr_iadr = 0x69616472,        // 'iadr'
    kLobbyErr_igam = 0x6967616D,        // 'igam'
    kLobbyErr_igno = 0x69676E6F,        // 'igno'
    kLobbyErr_imst = 0x696D7374,        // 'imst'
    kLobbyErr_inam = 0x696E616D,        // 'inam'
    kLobbyErr_ingm = 0x696E676D,        // 'ingm'
    kLobbyErr_inps = 0x696E7073,        // 'inps'
    kLobbyErr_invp = 0x696E7670,        // 'invp'
    kLobbyErr_ipas = 0x69706173,        // 'ipas'
    kLobbyErr_iper = 0x69706572,        // 'iper'
    kLobbyErr_itrn = 0x6974726E,        // 'itrn'
    kLobbyErr_join = 0x6A6F696E,        // 'join'
    kLobbyErr_kick = 0x6B69636B,        // 'kick'
    kLobbyErr_kikh = 0x6B696B68,        // 'kikh'
    kLobbyErr_lock = 0x6C6F636B,        // 'lock'
    kLobbyErr_logn = 0x6C6F676E,        // 'logn'
    kLobbyErr_mail = 0x6D61696C,        // 'mail'
    kLobbyErr_many = 0x6D616E79,        // 'many'
    kLobbyErr_maut = 0x6D617574,        // 'maut'
    kLobbyErr_maxp = 0x6D617870,        // 'maxp'
    kLobbyErr_maxt = 0x6D617874,        // 'maxt'
    kLobbyErr_miss = 0x6D697373,        // 'miss'
    kLobbyErr_neml = 0x6E656D6C,        // 'neml'
    kLobbyErr_new0 = 0x6E657730,        // 'new0'
    kLobbyErr_nfnd = 0x6E666E64,        // 'nfnd'
    kLobbyErr_ngam = 0x6E67616D,        // 'ngam'
    kLobbyErr_nkik = 0x6E6B696B,        // 'nkik'
    kLobbyErr_nown = 0x6E6F776E,        // 'nown'
    kLobbyErr_npla = 0x6E706C61,        // 'npla'
    kLobbyErr_npri = 0x6E707269,        // 'npri'
    kLobbyErr_nrom = 0x6E726F6D,        // 'nrom'
    kLobbyErr_nspc = 0x6E737063,        // 'nspc'
    kLobbyErr_nsrv = 0x6E737276,        // 'nsrv'
    kLobbyErr_onln = 0x6F6E6C6E,        // 'onln'
    kLobbyErr_over = 0x6F766572,        // 'over'
    kLobbyErr_pass = 0x70617373,        // 'pass'
    kLobbyErr_paut = 0x70617574,        // 'paut'
    kLobbyErr_pmal = 0x706D616C,        // 'pmal'
    kLobbyErr_pset = 0x70736574,        // 'pset'
    kLobbyErr_quit = 0x71756974,        // 'quit'
    kLobbyErr_rang = 0x72616E67,        // 'rang'
    kLobbyErr_rank = 0x72616E6B,        // 'rank'
    kLobbyErr_raut = 0x72617574,        // 'raut'
    kLobbyErr_room = 0x726F6F6D,        // 'room'
    kLobbyErr_rsrv = 0x72737276,        // 'rsrv'
    kLobbyErr_same = 0x73616D65,        // 'same'
    kLobbyErr_self = 0x73656C66,        // 'self'
    kLobbyErr_soon = 0x736F6F6E,        // 'soon'
    kLobbyErr_spam = 0x7370616D,        // 'spam'
    kLobbyErr_strt = 0x73747274,        // 'strt'
    kLobbyErr_team = 0x7465616D,        // 'team'
    kLobbyErr_time = 0x74696D65,        // 'time'
    kLobbyErr_tooy = 0x746F6F79,        // 'tooy'
    kLobbyErr_tosa = 0x746F7361,        // 'tosa'
    kLobbyErr_tsta = 0x74737461,        // 'tsta'
    kLobbyErr_ugam = 0x7567616D,        // 'ugam'
    kLobbyErr_ulst = 0x756C7374,        // 'ulst'
    kLobbyErr_umac = 0x756D6163,        // 'umac'
    kLobbyErr_urom = 0x75726F6D,        // 'urom'
    kLobbyErr_uusr = 0x75757372,        // 'uusr'
    kLobbyErr_wolf = 0x776F6C66,        // 'wolf'
    kLobbyErr_xist = 0x78697374,        // 'xist'
    kNetErr_unknown = 0x2D3F3F3F,       // '-???'
    kNetErr_ath = 0x2D617468,           // '-ath'
    kNetErr_bsy = 0x2D627379,           // '-bsy'
    kNetErr_cfg = 0x2D636667,           // '-cfg'
    kNetErr_con = 0x2D636F6E,           // '-con'
    kNetErr_dev = 0x2D646576,           // '-dev'
    kNetErr_dif = 0x2D646966,           // '-dif'
    kNetErr_dns = 0x2D646E73,           // '-dns'
    kNetErr_ini = 0x2D696E69,           // '-ini'
    kNetErr_ton = 0x2D746F6E            // '-ton'
};

// online::Event is in online/event.h, without this equate: it would put an undefined symbol in every object.
RETAIL_VTABLE_ALIAS("_vt$Q26online5Event", "online_Event_vtbl")

namespace online {

// The rules screen (cFEStateBraggingRights): a panel was locked, unlocked, moved in or changed.
struct SetupLockEvent : Event {
    int mFlag;                      // 0x8 1: the opponent's panel, 0: this player's (in all four)

    SetupLockEvent(int flag) : Event(kNetEvent_SetupLock), mFlag(flag) {}
    virtual Event* clone() const;
};

struct SetupUnlockEvent : Event {
    int mFlag;                      // 0x8

    SetupUnlockEvent(int flag) : Event(kNetEvent_SetupUnlock), mFlag(flag) {}
    virtual Event* clone() const;
};

struct SetupRowEvent : Event {
    int mFlag;                      // 0x8
    int mRow;                       // 0xC the highlighted row

    SetupRowEvent(int flag, int row) : Event(kNetEvent_SetupRow), mFlag(flag), mRow(row) {}
    virtual Event* clone() const;
};

struct SetupRuleEvent : Event {
    int mFlag;                      // 0x8
    int mRuleSlot;                  // 0xC
    int mRuleValue;                 // 0x10

    SetupRuleEvent(int flag, int ruleSlot, int ruleValue)
        : Event(kNetEvent_SetupRule), mFlag(flag), mRuleSlot(ruleSlot), mRuleValue(ruleValue) {}
    virtual Event* clone() const;
};

struct ErrorEvent : Event {
    int mError;                     // 0x8 tOnlineErrorCode

    ErrorEvent(int error) : Event(kNetEvent_Error), mError(error) {}
    virtual Event* clone() const;
};

struct BuddyErrorEvent : Event {
    int mError;                     // 0x8

    BuddyErrorEvent(int error) : Event(kNetEvent_BuddyError), mError(error) {}
    virtual Event* clone() const;   // an ErrorEvent, in retail too
};

struct NetErrorEvent : Event {
    int mError;                     // 0x8 tOnlineErrorCode

    NetErrorEvent(int error) : Event(kNetEvent_NetError), mError(error) {}
    virtual Event* clone() const;
};

struct NewsEvent : Event {
    cBXString mText;                // 0x8

    NewsEvent(const char* text) : Event(kNetEvent_News), mText(text) {}
    virtual Event* clone() const;
};

struct AcctTooYoungEvent : ErrorEvent {
    int mAge;                       // 0xC

    AcctTooYoungEvent(int age) : ErrorEvent(kLobbyErr_tooy), mAge(age) {}
    virtual Event* clone() const;
};

struct AcctLockedEvent : ErrorEvent {
    cBXString mDate;                // 0x0C until when
    cBXString mIntro;               // 0x10 why

    AcctLockedEvent(const char* date, const char* intro) : ErrorEvent(kLobbyErr_lock), mDate(date), mIntro(intro) {}
    virtual Event* clone() const;
};

struct ServerDownEvent : ErrorEvent {
    cBXString mText;                // 0xC what the server says about it

    ServerDownEvent(const char* text) : ErrorEvent(kLobbyErr_down), mText(text) {}
    virtual Event* clone() const;
};

// The answer to LobbyMan::findPlayer.
struct FindPlayerEvent : Event {
    cBXString mName;                // 0x08
    cBXString mRoom;                // 0x0C
    int mOnline;                    // 0x10
    int mAddr;                      // 0x14 > 0 when online
    tLobbyStats mStats;             // 0x18 set after the construction

    FindPlayerEvent(const char* name, const char* room, int online, int addr)
        : Event(kNetEvent_PlayerFound), mName(name), mRoom(room), mOnline(online), mAddr(addr) {}
    virtual Event* clone() const;
};

struct PingEvent : Event {
    cBXString mName;                // 0x8
    int mPing;                      // 0xC 32656 when there was no answer

    PingEvent(const char* name, int ping) : Event(kNetEvent_Ping), mName(name), mPing(ping) {}
    virtual Event* clone() const;
};

struct ChatEvent : Event {
    cBXString mSender;              // 0x8
    cBXString mText;                // 0xC

    ChatEvent(cBXString sender, cBXString text) : Event(kNetEvent_Chat), mSender(sender), mText(text) {}
    virtual Event* clone() const;
};

// The answer to LobbyMan::requestPlayerInfo; the first five members are named after its tags.
struct PlayerInfoEvent : Event {
    char mTagM[0x20];               // 0x008
    char mTagN[0x20];               // 0x028
    char mTagA[0x100];              // 0x048
    int mTagP;                      // 0x148 -1: not in the answer
    int mTagF;                      // 0x14C -1: not in the answer
    tLobbyStats mStats;             // 0x150 set after the construction

    PlayerInfoEvent(const char* tagM, const char* tagN, const char* tagA, int tagP, int tagF)
        : Event(kNetEvent_PlayerInfo), mTagP(tagP), mTagF(tagF)
    {
        strcpy(mTagM, tagM);
        strcpy(mTagN, tagN);
        strcpy(mTagA, tagA);
    }
    virtual Event* clone() const;
};

} // namespace online

typedef online::SetupLockEvent online_SetupLockEvent;
typedef online::SetupUnlockEvent online_SetupUnlockEvent;
typedef online::SetupRowEvent online_SetupRowEvent;
typedef online::SetupRuleEvent online_SetupRuleEvent;
typedef online::ErrorEvent online_ErrorEvent;
typedef online::BuddyErrorEvent online_BuddyErrorEvent;
typedef online::NetErrorEvent online_NetErrorEvent;
typedef online::NewsEvent online_NewsEvent;
typedef online::AcctTooYoungEvent online_AcctTooYoungEvent;
typedef online::AcctLockedEvent online_AcctLockedEvent;
typedef online::ServerDownEvent online_ServerDownEvent;
typedef online::FindPlayerEvent online_FindPlayerEvent;
typedef online::PingEvent online_PingEvent;
typedef online::ChatEvent online_ChatEvent;
typedef online::PlayerInfoEvent online_PlayerInfoEvent;

RETAIL_VTABLE_ALIAS("_vt$Q26online14SetupLockEvent", "online_SetupLockEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online16SetupUnlockEvent", "online_SetupUnlockEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online13SetupRowEvent", "online_SetupRowEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online14SetupRuleEvent", "online_SetupRuleEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online10ErrorEvent", "online_ErrorEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online15BuddyErrorEvent", "online_BuddyErrorEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online13NetErrorEvent", "online_NetErrorEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online9NewsEvent", "online_NewsEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online17AcctTooYoungEvent", "online_AcctTooYoungEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online15AcctLockedEvent", "online_AcctLockedEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online15ServerDownEvent", "online_ServerDownEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online15FindPlayerEvent", "online_FindPlayerEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online9PingEvent", "online_PingEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online9ChatEvent", "online_ChatEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online15PlayerInfoEvent", "online_PlayerInfoEvent_vtbl")

CHECK_OFFSET(online_SetupLockEvent, mFlag, 0x8);
CHECK_SIZE(online_SetupLockEvent, 0xC);
CHECK_OFFSET(online_SetupUnlockEvent, mFlag, 0x8);
CHECK_SIZE(online_SetupUnlockEvent, 0xC);
CHECK_OFFSET(online_SetupRowEvent, mFlag, 0x8);
CHECK_OFFSET(online_SetupRowEvent, mRow, 0xC);
CHECK_SIZE(online_SetupRowEvent, 0x10);
CHECK_OFFSET(online_SetupRuleEvent, mFlag, 0x8);
CHECK_OFFSET(online_SetupRuleEvent, mRuleSlot, 0xC);
CHECK_OFFSET(online_SetupRuleEvent, mRuleValue, 0x10);
CHECK_SIZE(online_SetupRuleEvent, 0x14);
CHECK_OFFSET(online_ErrorEvent, mError, 0x8);
CHECK_SIZE(online_ErrorEvent, 0xC);
CHECK_OFFSET(online_BuddyErrorEvent, mError, 0x8);
CHECK_SIZE(online_BuddyErrorEvent, 0xC);
CHECK_OFFSET(online_NetErrorEvent, mError, 0x8);
CHECK_SIZE(online_NetErrorEvent, 0xC);
CHECK_OFFSET(online_NewsEvent, mText, 0x8);
CHECK_SIZE(online_NewsEvent, 0xC);
CHECK_OFFSET(online_AcctTooYoungEvent, mAge, 0xC);
CHECK_SIZE(online_AcctTooYoungEvent, 0x10);
CHECK_OFFSET(online_AcctLockedEvent, mDate, 0x0C);
CHECK_OFFSET(online_AcctLockedEvent, mIntro, 0x10);
CHECK_SIZE(online_AcctLockedEvent, 0x14);
CHECK_OFFSET(online_ServerDownEvent, mText, 0xC);
CHECK_SIZE(online_ServerDownEvent, 0x10);
CHECK_OFFSET(online_FindPlayerEvent, mName, 0x08);
CHECK_OFFSET(online_FindPlayerEvent, mRoom, 0x0C);
CHECK_OFFSET(online_FindPlayerEvent, mOnline, 0x10);
CHECK_OFFSET(online_FindPlayerEvent, mAddr, 0x14);
CHECK_OFFSET(online_FindPlayerEvent, mStats, 0x18);
CHECK_SIZE(online_FindPlayerEvent, 0x2C);
CHECK_OFFSET(online_PingEvent, mName, 0x8);
CHECK_OFFSET(online_PingEvent, mPing, 0xC);
CHECK_SIZE(online_PingEvent, 0x10);
CHECK_OFFSET(online_ChatEvent, mSender, 0x8);
CHECK_OFFSET(online_ChatEvent, mText, 0xC);
CHECK_SIZE(online_ChatEvent, 0x10);
CHECK_OFFSET(online_PlayerInfoEvent, mTagM, 0x008);
CHECK_OFFSET(online_PlayerInfoEvent, mTagN, 0x028);
CHECK_OFFSET(online_PlayerInfoEvent, mTagA, 0x048);
CHECK_OFFSET(online_PlayerInfoEvent, mTagP, 0x148);
CHECK_OFFSET(online_PlayerInfoEvent, mTagF, 0x14C);
CHECK_OFFSET(online_PlayerInfoEvent, mStats, 0x150);
CHECK_SIZE(online_PlayerInfoEvent, 0x164);

#endif /* ONLINE_ONLINEEVENT_H */
