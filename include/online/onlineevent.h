#ifndef ONLINE_ONLINEEVENT_H
#define ONLINE_ONLINEEVENT_H
#pragma interface

// online::Event and its subclasses: the messages the online code (LobbyMan, BuddyMan's update, cConnMan, the setup
// manager cSetupMan) posts to the front end on LobbyMan::mEventList (a std::list<online::Event*>, online/lobbyman.h);
// the front-end states switch on mType and free them. Each class has a 2-slot vtable: 1 the deleting destructor, 2
// clone() (a heap copy). Class names are EA's, from the July 2003 preview's linkonce sections (_vt$Q26online5Event,
// _$_Q26online10ErrorEvent, clone__CQ26online15AcctLockedEvent, ...: the classes live in namespace online and their
// methods are inline, so they are declared in a header). EA's header path is not known; online/ is our choice (the
// online code's directory). There is no On Tour counterpart (On Tour has no online code).
// The real classes are online::X with the fork's flat name as a typedef (online_X), like luno/lunotable.h; the
// structs not converted yet follow the fork's Outer_Inner convention.
//
// Retail adds five event classes the preview does not have (vtables 0x00481230, 0x004811B0, 0x00481150, 0x00481130,
// 0x00481110); with only one name signal each they are not declared here (see the group I report), except ChatEvent
// (0x00481230), named after its "ChatEvent" allocation tag like its destructor and clone (online_ChatEvent_*), and
// ServerDownEvent (0x004811B0) and PlayerInfoEvent (0x00481110), named after their vtable labels so the host can
// build them as classes (their destructors and clones keep the func_ labels).
//
// One copy of each method: retail links one out-of-line copy of each destructor and clone (dirtysock/tagsunk, the
// setup lock / unlock events' in bx/bxstringctor). EA's methods were inline (the preview has them in linkonce sections,
// emitted by every unit that used them and merged by the linker); src/dirtysock/tags2.cpp, which also lists them, is a
// dead split (not in the splat config). Here the header has `#pragma interface`, so no unit emits a vtable or an
// inline copy: the `_vt$` equates bind g++'s vtable names to the retail tables, the leaf destructors and the clones
// are out-of-line definitions in dirtysock/tagsunk (the setup lock / unlock clones in bx/bxstringctor), and the inline
// base destructors (~Event, ~ErrorEvent) keep their out-of-line copies as C functions under g++'s names (every derived
// destructor inlines them, as in retail). bx/bxstringctor's lock / unlock destructors are g++'s implicit ones compiled
// where ~Event was out of line (they only call it), so they are C functions too.
//
// Layout: online::Event has one data member and declares the virtuals, so g++ 2.95 puts its vptr after it, at 0x4;
// the subclasses append from 0x8. Every event is allocated with cMemMan_alloc(size, "NetEvent" | "NetErrorEvent" |
// "ChatEvent", 0x20000000). cBXString members are one char* (bx/bxstring.h). Evidence tags:
//   [R] the retail destructors (slot 1) / clone (slot 2) and the allocations at the posting sites
//       (src/dirtysock/tagsunk.cpp: LobbyMan_on*, LobbyMan_update, cConnMan_disconnect);
//   [U] how retail code uses the field.
// The destructors store online_Event_vtbl (g++ drops the dead stores of the derived vtables), so they do not show
// the class tree; it comes from the types, the sizes and the store order of the inlined constructors.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"
#include "bx/bxstring.h"
#include "online/lobbyman.h"            // tLobbyStats

// online::Event::mType values whose poster names the event (names ours, after EA's LobbyMan / BuddyMan callbacks that
// post them; [R] src/dirtysock/tagsunk.cpp). The other types (200, 202, 205, 208, 209, 211, 213, 215, 217, 230, 231,
// 236-238, 242-247, 251-253, 256, 261, 263-265, 268, 270-276) come from unnamed request functions or several posters
// and stay numbers.
enum tNetEventType {
    kNetEvent_LobbyConnect = 201,             // LobbyMan_onlobbyconnect
    kNetEvent_AccountCreated = 203,           // LobbyMan_onaccountcreated
    kNetEvent_AccountEdited = 206,            // LobbyMan_onaccountedited
    kNetEvent_LostAccountRequestSent = 207,   // LobbyMan_onlostaccountrequestsent
    kNetEvent_LostPasswordRequestSent = 210,  // LobbyMan_onlostpasswordrequestsent
    kNetEvent_Authentication = 212,           // LobbyMan_onauthentication
    kNetEvent_PersonaCreated = 214,           // LobbyMan_onpersonacreated
    kNetEvent_PersonaDeleted = 216,           // LobbyMan_onpersonadeleted
    kNetEvent_PersonaSelected = 218,          // LobbyMan_onpersonaselected
    kNetEvent_RoomSelected = 220,             // LobbyMan_onroomselected
    kNetEvent_Chat = 222,                     // LobbyMan_postChatEvent (a ChatEvent)
    kNetEvent_RoomListUpdate = 223,           // LobbyMan_onroomlistupdate
    kNetEvent_RankListUpdate = 225,           // LobbyMan_onranklistupdate
    kNetEvent_News = 226,                     // LobbyMan_onNewsRetrieved (a NewsEvent)
    kNetEvent_Ping = 229,                     // LobbyMan_onPingReceived (a PingEvent)
    kNetEvent_Error = 258,                    // online::ErrorEvent (the lobby callbacks' failures)
    kNetEvent_BuddyConnect = 260,             // BuddyMan_onconnect
    kNetEvent_BuddyRosterUpdate = 262,        // BuddyMan_onrosterupdate
    kNetEvent_BuddyAdd = 266,                 // BuddyMan_onBuddyAdd
    kNetEvent_BuddyDelete = 267,              // BuddyMan_onBuddyDelete
    kNetEvent_PlayerInfo = 269,               // LobbyMan_handlePlayerInfoReply (a PlayerInfoEvent)
    kNetEvent_ConnectionMsg = 277,            // LobbyMan_onconnectionmsg (and LobbyMan_update)
    kNetEvent_NetError = 278                  // online::NetErrorEvent
};

// online::Event: size 8 ([R] online_Event_clone allocates 8; LobbyMan_cancelChallenge / LobbyMan_sendLockChallenge /
// cSetupMan_update post plain 8-byte events of types 218, 238, 246, 256, 272 ...). Vtable online_Event_vtbl
// (0x004812B0). The root of the event classes: one data member and the two virtuals, so g++ 2.95 puts the vptr after
// mType, at 0x4.
namespace online {

struct Event {
    int mType;                      // 0x0 [R] every poster stores it first (222 chat, 226 news, 227 find player,
                                    //     229 ping, 251/252 setup updates, 258 error, 259 buddy error, 269 user record,
                                    //     278 net error, ...); [U] the front end switches on it
    //   vptr 0x4 [R] online_Event_vtbl (clone, destructors)

    // Inline ([R] every posting site and clone builds the event in place: the type, then the vptr).
    Event(int type) : mType(type) {}
    // 1 Inline: every derived destructor in dirtysock/tagsunk ends with its vptr store. Its out-of-line copy
    // _$_Q26online5Event (the preview's name) stays a C function there; bx/bxstringctor's two setup events call it.
    virtual ~Event() {}
    virtual Event* clone() const __asm__("online_Event_clone");    // 2 a heap copy (dirtysock/tagsunk)
};

} // namespace online

typedef online::Event online_Event;
RETAIL_VTABLE_ALIAS("_vt$Q26online5Event", "online_Event_vtbl")

CHECK_OFFSET(online_Event, mType, 0x0);
CHECK_SIZE(online_Event, 0x8);

// Four-character codes of the LobbyApi and BuddyApi messages that are not errors, written as EA's multi-character
// constants (the comment gives the ASCII, most significant byte first). Names ours, after the ASCII. [U]
// LobbyMan_onconnectionmsg marks the lobby disconnected on 'disc'; LobbyMan_onchatmsg treats a 'priv' chat as a
// private message; LobbyMan_onNewsRetrieved posts the news text for 'new1' and only marks the login done for 'new0';
// BuddyMan_onconnect handles 'conn' (connection state) and 'auth' (login result) messages.
enum tLobbyMsgCode {
    kLobbyMsg_disc = 0x64697363,        // 'disc'
    kLobbyMsg_new0 = 0x6E657730,        // 'new0'
    kLobbyMsg_new1 = 0x6E657731,        // 'new1'
    kLobbyMsg_priv = 0x70726976,        // 'priv'
    kBuddyMsg_auth = 0x61757468,        // 'auth'
    kBuddyMsg_conn = 0x636F6E6E         // 'conn'
};

// The four-character error codes of online::ErrorEvent::mError (the lobby's replies) and online::NetErrorEvent::mError
// (the disconnect reasons, '-' first), written as EA's multi-character constants: the comment gives the ASCII of the
// value's bytes from the most significant down. Names ours, after the ASCII. [U] the front end's error handlers
// (cFEStateNet_buildErrorPopup, cFEStateNet_getNetErrorText, cFEStateNetMessenger_showFindUserError, cFEStateSelectPersona_handlePersonaError, cFEStateCreateStep2_handleAccountError, cFEStateLobbyMenu_handleJoinRoomError, cFEStateLobbyMenu_handleCreateRoomError, ...) pick
// a popup text per code.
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

// The setup screen's update events (names ours, after their vtables' labels; [R] tag "cSetupMan::Update"). cSetupMan's
// local senders (cSetupMan_sendBraggingSelection, cSetupMan_sendBraggingRule in dirtysock/tagsunk) and its message
// handlers (cSetupMan_handleClientBragRow ... cSetupMan_handleBragUnlockMessage in bx/bxstringctor) allocate one and
// push it onto LobbyMan's mEventList for the front end. Each derives from online::Event (one vtable each; nothing
// shows a shared setup base).
namespace online {

// The panel lock event: type 253, size 0xC ([R] cSetupMan_handleClientBragLock / cSetupMan_handleHostBragLock /
// cSetupMan_handleBragLockAnswer allocate 0xC). Vtable online_SetupLockEvent_vtbl (0x004813E0).
struct SetupLockEvent : Event {
    //   mType 0x0 [R] 253; vptr 0x4 [R] online_SetupLockEvent_vtbl
    int mFlag;                      // 0x8 [R] 1 from cSetupMan_handleClientBragLock and cSetupMan_handleHostBragLock;
                                    //     0 from cSetupMan_handleBragLockAnswer

    SetupLockEvent(int flag) : Event(253), mFlag(flag) {}
    // 1 implicit: retail's destructor (_$_Q26online14SetupLockEvent, bx/bxstringctor) is g++'s implicit one (it only
    // calls the out-of-line ~Event with the flags), so it stays a C function.
    virtual Event* clone() const __asm__("func_00269DC0");         // 2 (bx/bxstringctor)
};

// The panel unlock event: type 254, size 0xC ([R] cSetupMan_handleClientBragUnlock / cSetupMan_handleHostBragUnlock /
// cSetupMan_handleBragUnlockMessage allocate 0xC). Vtable online_SetupUnlockEvent_vtbl (0x004813C0).
struct SetupUnlockEvent : Event {
    //   mType 0x0 [R] 254; vptr 0x4 [R] online_SetupUnlockEvent_vtbl
    int mFlag;                      // 0x8 [R] 1 from cSetupMan_handleClientBragUnlock and
                                    //     cSetupMan_handleHostBragUnlock; 0 from cSetupMan_handleBragUnlockMessage

    SetupUnlockEvent(int flag) : Event(254), mFlag(flag) {}
    // 1 implicit, as SetupLockEvent's (_$_Q26online16SetupUnlockEvent, a C function in bx/bxstringctor).
    virtual Event* clone() const __asm__("func_00269E40");         // 2 (bx/bxstringctor)
};

// The bragging-rights row event: type 251, size 0x10, vtable online_SetupRowEvent_vtbl ([R]
// cSetupMan_sendBraggingSelection, cSetupMan_handleClientBragRow, cSetupMan_handleHostBragRow and
// cSetupMan_handleBragRowMessage allocate 0x10).
struct SetupRowEvent : Event {
    //   mType 0x0 [R] 251; vptr 0x4 [R] online_SetupRowEvent_vtbl
    int mFlag;                      // 0x8 [R] 1 from cSetupMan_handleClientBragRow and cSetupMan_handleHostBragRow;
                                    //     0 from cSetupMan_sendBraggingSelection and cSetupMan_handleBragRowMessage
    int mRow;                       // 0xC [R] the highlighted row (the menu's current row, or the message's)

    SetupRowEvent(int flag, int row) : Event(251), mFlag(flag), mRow(row) {}
    virtual ~SetupRowEvent();                                       // 1 _$_Q26online13SetupRowEvent (tagsunk)
    virtual Event* clone() const __asm__("func_00268688");         // 2 (dirtysock/tagsunk)
};

// The race-rule event: type 252, size 0x14, vtable online_SetupRuleEvent_vtbl ([R] cSetupMan_sendBraggingRule,
// cSetupMan_handleClientBragRule, cSetupMan_handleHostBragRule and cSetupMan_handleBragRuleMessage allocate 0x14).
struct SetupRuleEvent : Event {
    //   mType 0x0 [R] 252; vptr 0x4 [R] online_SetupRuleEvent_vtbl
    int mFlag;                      // 0x8 [R] 1 from cSetupMan_handleClientBragRule and cSetupMan_handleHostBragRule; 0
                                    //     from cSetupMan_sendBraggingRule and cSetupMan_handleBragRuleMessage
    int mRuleSlot;                  // 0xC [R] the rule slot
    int mRuleValue;                 // 0x10 [R] its new value

    SetupRuleEvent(int flag, int ruleSlot, int ruleValue)
        : Event(252), mFlag(flag), mRuleSlot(ruleSlot), mRuleValue(ruleValue) {}
    virtual ~SetupRuleEvent();                                      // 1 _$_Q26online14SetupRuleEvent (tagsunk)
    virtual Event* clone() const __asm__("func_00268720");         // 2 (dirtysock/tagsunk)
};

} // namespace online

typedef online::SetupLockEvent online_SetupLockEvent;
typedef online::SetupUnlockEvent online_SetupUnlockEvent;
typedef online::SetupRowEvent online_SetupRowEvent;
typedef online::SetupRuleEvent online_SetupRuleEvent;
RETAIL_VTABLE_ALIAS("_vt$Q26online14SetupLockEvent", "online_SetupLockEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online16SetupUnlockEvent", "online_SetupUnlockEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online13SetupRowEvent", "online_SetupRowEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online14SetupRuleEvent", "online_SetupRuleEvent_vtbl")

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

// online::ErrorEvent: type 258, size 0xC ([R] online_ErrorEvent_clone allocates 0xC). Vtable online_ErrorEvent_vtbl
// (0x00481290).
namespace online {

struct ErrorEvent : Event {
    //   mType 0x0 [R] 258 (kNetEvent_Error); vptr 0x4 [R] online_ErrorEvent_vtbl
    int mError;                     // 0x8 [R] clone copies it; [U] a four-character code ('time', 'dnsf' from
                                    //     LobbyMan_update) or the LobbyApi reply's error (LobbyMan_onPlayerFound ...)

    // Inline ([R] the posting sites: the type, the vptr, the code).
    ErrorEvent(int error) : Event(kNetEvent_Error), mError(error) {}
    // 1 Inline: AcctTooYoungEvent's destructor inlines it. Its out-of-line copy _$_Q26online10ErrorEvent stays a C
    // function in dirtysock/tagsunk.
    virtual ~ErrorEvent() {}
    virtual Event* clone() const __asm__("online_ErrorEvent_clone");    // 2
};

// online::BuddyErrorEvent: type 259, size 0xC ([R] LobbyMan_update allocates 0xC). Vtable online_BuddyErrorEvent_vtbl
// (0x00481270). Its clone builds an ErrorEvent (type 258, online_ErrorEvent_vtbl), as in the preview. Derived from
// Event: its own type (259) and nothing shared with ErrorEvent but the code word's place.
struct BuddyErrorEvent : Event {
    //   mType 0x0 [R] 259; vptr 0x4 [R] online_BuddyErrorEvent_vtbl
    int mError;                     // 0x8 [R] LobbyMan_update stores BuddyMan's miError; clone copies it

    BuddyErrorEvent(int error) : Event(259), mError(error) {}
    virtual ~BuddyErrorEvent();                                     // 1 _$_Q26online15BuddyErrorEvent
    virtual Event* clone() const __asm__("online_BuddyErrorEvent_clone");   // 2
};

// online::NetErrorEvent: type 278, size 0xC ([R] cConnMan_disconnect allocates 0xC with the tag "NetErrorEvent").
// Vtable online_NetErrorEvent_vtbl (0x00481250).
struct NetErrorEvent : Event {
    //   mType 0x0 [R] 278 (kNetEvent_NetError); vptr 0x4 [R] online_NetErrorEvent_vtbl
    int mError;                     // 0x8 [R] cConnMan_disconnect stores its argument (the disconnect reason); clone
                                    //     copies it

    NetErrorEvent(int error) : Event(kNetEvent_NetError), mError(error) {}
    virtual ~NetErrorEvent();                                       // 1 _$_Q26online13NetErrorEvent
    virtual Event* clone() const __asm__("online_NetErrorEvent_clone");     // 2
};

} // namespace online

typedef online::ErrorEvent online_ErrorEvent;
typedef online::BuddyErrorEvent online_BuddyErrorEvent;
typedef online::NetErrorEvent online_NetErrorEvent;
RETAIL_VTABLE_ALIAS("_vt$Q26online10ErrorEvent", "online_ErrorEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online15BuddyErrorEvent", "online_BuddyErrorEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online13NetErrorEvent", "online_NetErrorEvent_vtbl")

CHECK_OFFSET(online_ErrorEvent, mError, 0x8);
CHECK_SIZE(online_ErrorEvent, 0xC);
CHECK_OFFSET(online_BuddyErrorEvent, mError, 0x8);
CHECK_SIZE(online_BuddyErrorEvent, 0xC);
CHECK_OFFSET(online_NetErrorEvent, mError, 0x8);
CHECK_SIZE(online_NetErrorEvent, 0xC);

// online::NewsEvent: type 226, size 0xC ([R] online_NewsEvent_clone allocates 0xC). Vtable online_NewsEvent_vtbl
// (0x00481210).
namespace online {

struct NewsEvent : Event {
    //   mType 0x0 [R] 226; vptr 0x4 [R] online_NewsEvent_vtbl
    cBXString mText;                // 0x8 [R] clone builds it from the source's text, the destructor destroys it;
                                    //     [U] LobbyMan_onNewsRetrieved posts the news text

    NewsEvent(const char* text) : Event(226), mText(text) {}
    // 1 _$_Q26online9NewsEvent (dirtysock/tagsunk) stays a C function: retail's is g++'s implicit destructor (no
    // store of this class's vptr), and a declared destructor, even `{}`, stores its own vptr first.
    virtual ~NewsEvent();
    virtual Event* clone() const __asm__("online_NewsEvent_clone");        // 2
};

} // namespace online

typedef online::NewsEvent online_NewsEvent;
RETAIL_VTABLE_ALIAS("_vt$Q26online9NewsEvent", "online_NewsEvent_vtbl")

CHECK_OFFSET(online_NewsEvent, mText, 0x8);
CHECK_SIZE(online_NewsEvent, 0xC);

// online::AcctTooYoungEvent: an ErrorEvent with code 'tooy' and the age, size 0x10 ([R] clone allocates 0x10).
// Vtable online_AcctTooYoungEvent_vtbl (0x004811F0). The base is ErrorEvent: [R] the clone and the poster
// (LobbyMan_onaccountcreated) store the type and the code before this class's vptr, as an inlined base ctor does.
namespace online {

struct AcctTooYoungEvent : ErrorEvent {
    //   mType 0x0 [R] 258; vptr 0x4 [R] online_AcctTooYoungEvent_vtbl; mError 0x8 [R] 'tooy' (kLobbyErr_tooy)
    int mAge;                       // 0xC [R] clone copies it; [U] LobbyMan_onaccountcreated stores the reply's "AGE"

    AcctTooYoungEvent(int age) : ErrorEvent(kLobbyErr_tooy), mAge(age) {}
    virtual ~AcctTooYoungEvent();                                   // 1 _$_Q26online17AcctTooYoungEvent
    virtual Event* clone() const __asm__("online_AcctTooYoungEvent_clone");     // 2
};

// online::AcctLockedEvent: an ErrorEvent with code 'lock' and two strings, size 0x14 ([R] clone allocates 20).
// Vtable online_AcctLockedEvent_vtbl (0x004811D0). Base ErrorEvent, as for AcctTooYoungEvent (the clone stores the
// type and 'lock' before the vptr).
struct AcctLockedEvent : ErrorEvent {
    //   mType 0x00 [R] 258; vptr 0x04 [R] online_AcctLockedEvent_vtbl; mError 0x08 [R] 'lock' (kLobbyErr_lock)
    cBXString mDate;                // 0x0C [R] clone builds it, the destructor destroys it second;
                                    //      [U] LobbyMan_onauthentication: the reply's "DATE"
    cBXString mIntro;               // 0x10 [R] destroyed first; [U] the reply's "INTRO" text

    AcctLockedEvent(const char* date, const char* intro) : ErrorEvent(kLobbyErr_lock), mDate(date), mIntro(intro) {}
    // 1 _$_Q26online15AcctLockedEvent: a C function in dirtysock/tagsunk, as ~NewsEvent.
    virtual ~AcctLockedEvent();
    virtual Event* clone() const __asm__("online_AcctLockedEvent_clone");       // 2
};

} // namespace online

typedef online::AcctTooYoungEvent online_AcctTooYoungEvent;
typedef online::AcctLockedEvent online_AcctLockedEvent;
RETAIL_VTABLE_ALIAS("_vt$Q26online17AcctTooYoungEvent", "online_AcctTooYoungEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online15AcctLockedEvent", "online_AcctLockedEvent_vtbl")

CHECK_OFFSET(online_AcctTooYoungEvent, mAge, 0xC);
CHECK_SIZE(online_AcctTooYoungEvent, 0x10);
CHECK_OFFSET(online_AcctLockedEvent, mDate, 0x0C);
CHECK_OFFSET(online_AcctLockedEvent, mIntro, 0x10);
CHECK_SIZE(online_AcctLockedEvent, 0x14);

// online::ServerDownEvent: an ErrorEvent with code 'down' and the lobby server's text, size 0x10 ([R] LobbyMan_update
// and the clone func_002683F0 allocate 0x10). Vtable online_ServerDownEvent_vtbl (0x004811B0): 2 slots, the
// destructor func_00268398 and the clone func_002683F0. Retail only: the class is named after the vtable label, the
// member is ours. Base ErrorEvent, as for AcctTooYoungEvent (the poster and the clone store the type and 'down' before
// the vptr).
namespace online {

struct ServerDownEvent : ErrorEvent {
    //   mType 0x0 [R] 258; vptr 0x4 [R] online_ServerDownEvent_vtbl; mError 0x8 [R] 'down' (kLobbyErr_down)
    cBXString mText;                // 0xC [R] the clone copies it, the destructor destroys it; [U] LobbyMan_update:
                                    //     the lobby's 'down' text (LobbyApi_getText)

    ServerDownEvent(const char* text) : ErrorEvent(kLobbyErr_down), mText(text) {}
    // 1 func_00268398: a C function in dirtysock/tagsunk on the PS2, as ~NewsEvent.
    virtual ~ServerDownEvent();
    virtual Event* clone() const __asm__("func_002683F0");                  // 2
};

} // namespace online

typedef online::ServerDownEvent online_ServerDownEvent;
RETAIL_VTABLE_ALIAS("_vt$Q26online15ServerDownEvent", "online_ServerDownEvent_vtbl")

CHECK_OFFSET(online_ServerDownEvent, mText, 0xC);
CHECK_SIZE(online_ServerDownEvent, 0x10);

// online::FindPlayerEvent: type 227, size 0x2C ([R] LobbyMan_onPlayerFound and clone allocate 44). Vtable
// online_FindPlayerEvent_vtbl (0x00481190).
namespace online {

struct FindPlayerEvent : Event {
    //   mType 0x00 [R] 227; vptr 0x04 [R] online_FindPlayerEvent_vtbl
    cBXString mName;                // 0x08 [R] destroyed second; [U] the reply's "PERS" (persona name)
    cBXString mRoom;                // 0x0C [R] destroyed first; [U] the reply's "ROOM"
    int mOnline;                    // 0x10 [U] onPlayerFound: "ADDR" > 0
    int mAddr;                      // 0x14 [U] onPlayerFound: the "ADDR" number
    tLobbyStats mStats;             // 0x18 [R] clone block-copies 20 bytes; [U] "RANK" and "STAT" fields, -1 last

    // mStats is assigned after the construction ([R] onPlayerFound and clone copy it last).
    FindPlayerEvent(const char* name, const char* room, int online, int addr)
        : Event(227), mName(name), mRoom(room), mOnline(online), mAddr(addr) {}
    virtual ~FindPlayerEvent();     // 1 _$_Q26online15FindPlayerEvent: a C function, as ~NewsEvent
    virtual Event* clone() const __asm__("online_FindPlayerEvent_clone");  // 2
};

// online::PingEvent: type 229, size 0x10 ([R] clone allocates 0x10). Vtable online_PingEvent_vtbl (0x00481170).
struct PingEvent : Event {
    //   mType 0x0 [R] 229; vptr 0x4 [R] online_PingEvent_vtbl
    cBXString mName;                // 0x8 [R] clone, destructor; [U] LobbyMan_onPingReceived: "NAME"
    int mPing;                      // 0xC [R] clone copies it; [U] "PING", 32656 when the reply carried an error

    PingEvent(const char* name, int ping) : Event(229), mName(name), mPing(ping) {}
    virtual ~PingEvent();           // 1 _$_Q26online9PingEvent: a C function, as ~NewsEvent
    virtual Event* clone() const __asm__("online_PingEvent_clone");        // 2
};

// online::ChatEvent: type 222, size 0x10 ([R] LobbyMan_postChatEvent and online_ChatEvent_clone allocate 0x10 bytes
// tagged "ChatEvent"). Vtable 0x00481230 (online_ChatEvent_vtbl). Retail only (not in the preview), so the class and
// member names are ours (the class after its allocation tag).
struct ChatEvent : Event {
    //   mType 0x0 [R] 222 (LobbyMan_postChatEvent, clone); vptr 0x4 [R] online_ChatEvent_vtbl
    cBXString mSender;              // 0x8 [R] LobbyMan_postChatEvent copies its sender argument (the chat line's
                                    //     sender, from LobbyMan_onchatmsg); clone copies it; destroyed second
    cBXString mText;                // 0xC [R] the message text (LobbyMan_postChatEvent's text argument); destroyed
                                    //     first

    // Retail's constructor takes both strings by value (copy-constructed temporaries, destroyed after the member
    // copies); LobbyMan_postChatEvent and clone use it.
    ChatEvent(cBXString sender, cBXString text) : Event(222), mSender(sender), mText(text) {}
    virtual ~ChatEvent();           // 1 _$_Q26online9ChatEvent: a C function, as ~NewsEvent
    virtual Event* clone() const __asm__("online_ChatEvent_clone");        // 2
};

} // namespace online

typedef online::FindPlayerEvent online_FindPlayerEvent;
typedef online::PingEvent online_PingEvent;
typedef online::ChatEvent online_ChatEvent;
RETAIL_VTABLE_ALIAS("_vt$Q26online15FindPlayerEvent", "online_FindPlayerEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online9PingEvent", "online_PingEvent_vtbl")
RETAIL_VTABLE_ALIAS("_vt$Q26online9ChatEvent", "online_ChatEvent_vtbl")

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

// online::PlayerInfoEvent: type 269, size 0x164 ([R] LobbyMan_handlePlayerInfoReply and the clone func_002687C0
// allocate 356). Vtable online_PlayerInfoEvent_vtbl (0x00481110): 2 slots, the destructor func_00268790 and the clone
// func_002687C0. Retail only: the class is named after the vtable label, the members after the 'onln' reply tag each
// is read from. The texts are inline char arrays (strcpy'd with no length check), so the destructor only restores the
// base vptr.
namespace online {

struct PlayerInfoEvent : Event {
    //   mType 0x000 [R] 269; vptr 0x004 [R] online_PlayerInfoEvent_vtbl
    char mTagM[0x20];               // 0x008 [U] the reply's "M" text
    char mTagN[0x20];               // 0x028 [U] the "N" text
    char mTagA[0x100];              // 0x048 [U] the "A" text
    int mTagP;                      // 0x148 [U] the "P" number (default -1)
    int mTagF;                      // 0x14C [U] the "F" number (default -1)
    tLobbyStats mStats;             // 0x150 [R] the clone block-copies 20 bytes; [U] "R", the "S" fields (wins, games
                                    //      played, disconnects), then F

    // The type, the numbers and the three texts; mStats is assigned after the construction, as FindPlayerEvent's.
    // Defined for the host only (dirtysock/tagsunk): the PS2 builds the event inline at the posting site and in the
    // clone.
    PlayerInfoEvent(const char* tagM, const char* tagN, const char* tagA, int tagP, int tagF);
    // 1 func_00268790: a C function in dirtysock/tagsunk on the PS2 (no store of this class's vptr).
    virtual ~PlayerInfoEvent();
    virtual Event* clone() const __asm__("func_002687C0");                  // 2
};

} // namespace online

typedef online::PlayerInfoEvent online_PlayerInfoEvent;
RETAIL_VTABLE_ALIAS("_vt$Q26online15PlayerInfoEvent", "online_PlayerInfoEvent_vtbl")

CHECK_OFFSET(online_PlayerInfoEvent, mTagM, 0x008);
CHECK_OFFSET(online_PlayerInfoEvent, mTagN, 0x028);
CHECK_OFFSET(online_PlayerInfoEvent, mTagA, 0x048);
CHECK_OFFSET(online_PlayerInfoEvent, mTagP, 0x148);
CHECK_OFFSET(online_PlayerInfoEvent, mTagF, 0x14C);
CHECK_OFFSET(online_PlayerInfoEvent, mStats, 0x150);
CHECK_SIZE(online_PlayerInfoEvent, 0x164);

#endif /* ONLINE_ONLINEEVENT_H */
