// pc/hub/hub.h: the online hub's client (round H1; docs/online/HUB.md sections 5, 6 and 12). Host build only.
//
// The front end's online pages (pc/hub/hubpages.cpp, hubriders.cpp) talk to the online service through PcHub, never
// to a network directly:
//   - requests are asynchronous: each call returns at once with a request id; its reply arrives later as an event
//     (kPcHubReply, with the id and an error kind);
//   - the service's pushed events (queue.status, match.found, race.ready, lobby.updated ...) arrive as events too;
//   - a page calls PcHubUpdate() once a frame from its onUpdate: the back end advances, every event that is due
//     updates the client's model (the status, you, the queue, the lobby, the match, the race), then waits in a queue
//     the page drains with PcHubPoll(). Nothing blocks the game thread.
// The back end behind it is chosen by the setting online_hub: "fake" (pc/hub/hubfake.cpp, in process, scripted by
// online_fake; no network; round H1) or "http" (pc/hub/hubhttp.cpp, round H2: REST + server-sent events to the
// service at online_service, today tools/online/hub_stub.py on loopback): send() hands a request to its worker
// thread, pump() moves the finished replies and the stream's events into the sink on the main thread.
// Round H2's hand-off (pc/hub/hubrace.cpp): a race.ready with a connect token starts pc/net's online race from the
// front end (PcHubUpdate drives it, so any hub page does); after the race's results the front end reopens on the hub
// (the lobby, or the hub's first page) instead of the title.
// Round H5's sign-in (pc/hub/hubsignin.cpp, hubstore.cpp): the device flow (a code shown in the game, confirmed on the
// service's web page), the rider name, a silent sign-in from the refresh token stored per user (protected: DPAPI on
// Windows, a 0600 file on Linux), sign-out; an expired or revoked sign-in returns the player to the sign-in screen.
// The setting online_name stays a test override (the stand-in POST /v1/auth/dev, no device flow).
//
// The Riders list (the user's Riders menu, HUB.md section 11): six distinct characters ranked 1-6, each with its
// look. It is kept in the PC-only save (<save folder>/pc/hub.txt, never the retail save) with the player's other hub
// choices, and sent to the service (putRiders) when it changes. A race gives every human one of their six riders by
// the priority rule (PcHubAssign).
#ifndef PC_HUB_HUB_H
#define PC_HUB_HUB_H

enum {
    kPcHubSlots = 6,            ///< riders in a race, members in a lobby, ranks in a Riders list
    kPcHubCharacters = 10,      ///< SSX 3's characters, by id: 0 Moby ... 9 Viggo (PcHubCharacterName)
    kPcHubNameMax = 13,         ///< a rider name: 3-12 characters and the NUL (the race descriptor's 12 bytes)
    kPcHubCodeLen = 6,          ///< a lobby code's characters
    kPcHubLookItems = 64,       ///< a look's shown bolts (round H4: the career record's flag 0x10 items)
    kPcHubUberGrabs = 6,        ///< round DS: a rider's uber tricks (pc/net/race.h kPcRaceUberGrabs)
    kPcHubLookProfile = 8,      ///< round H4: profile index of FE rider 0's look; rider i's is this + i (hubscene)
    kPcHubTextMax = 96,         ///< an event's text, a status message
    kPcHubBuildMax = 64,        ///< round VS: a build id (host_build.py's at most 48 characters)
    kPcHubTokenBytes = 308,     ///< a connect token (docs/online/TOKENS.md section 2; pc/net/secure.h kSecTokenBytes)
    kPcHubBoardIdMax = 40       ///< round LB3: a leaderboard's id and its NUL ("race-ara1"; LEADERBOARDS.md 9.2)
};

/** The kinds of error a request can end with (HUB.md section 2.7). */
enum PcHubError {
    kPcHubOk = 0,
    kPcHubUnreachable,          ///< no network, or the service does not answer
    kPcHubMaintenance,          ///< the service is in maintenance (its message says why)
    kPcHubSignedOut,            ///< the session expired or was revoked (401): sign in again (H5)
    kPcHubBanned,               ///< the account is banned
    kPcHubOldBuild,             ///< this build is older than the service accepts (426): Update needed
    kPcHubDataMismatch,         ///< the game data's hash is not one the service accepts (409 data_mismatch)
    kPcHubLobbyFull,            ///< the lobby has six members (409)
    kPcHubLobbyNotFound,        ///< no lobby has that code (404)
    kPcHubNotAllowed,           ///< the call needs the host, or the lobby's state forbids it
    kPcHubNoServer,             ///< no race server is free in the region
    kPcHubNameTaken,            ///< round H5: another account has that rider name (409 name_taken)
    kPcHubNameInvalid,          ///< round H5: the name breaks the rules or is reserved (400 name_invalid / reserved)
    kPcHubCodeExpired,          ///< round H5: the sign-in code expired before it was confirmed (410 expired_token)
    kPcHubDeclined,             ///< round H5: the sign-in was declined on the web page (403 access_denied)
    kPcHubRecordsOff,           ///< round LB3: the service runs without its records (503 records_off)
    kPcHubRankedLocked,         ///< round R3: ranked opens at a level this account has not reached (403 locked)
    kPcHubRankedCooldown,       ///< round R3: a cooldown (409 cooldown; round URC: Quick Match's too, RANKED.md 19.3)
    kPcHubRankedOff,            ///< round R3: no ranked on this service or its race servers (503 no_ranked)
    kPcHubDuoRefused,           ///< round R3: a duo's search refused (409 partner_*, busy, too_far; 400 solo_only)
    kPcHubGone,                 ///< round S3: an invite that can no longer be used (410: "That invite has expired.")
    kPcHubSocialOff,            ///< round S3: the service runs without social (503 social_off; SOCIAL.md 7.7)
    kPcHubRateLimited,          ///< round S3: too many requests or invites (429 rate_limited)
    kPcHubPartyRefused,         ///< round S3: a party's rule refused the call (409 party: "Your party leader ...")
    kPcHubReplayGone,           ///< round RP3: no replay with that code (404 not_found on /v1/replays: unknown,
                                ///< expired or removed alike)
    kPcHubReplayNotReady,       ///< round RP3: the replay's log is still being saved (409 not_ready)
    kPcHubReplaySaveLimit,      ///< round RP3: 20 saved replays already (409 save_limit)
    kPcHubReplayNotRider,       ///< round RP3: only the match's riders save it (403 not_a_rider)
    kPcHubReplaysOff,           ///< round RP3: the service runs without replays (503 replays_off)
    kPcHubErrorCount
};

/** The events PcHubPoll returns. */
enum PcHubEventType {
    kPcHubReply = 1,            ///< a request finished: request, error, text
    kPcHubStatusChanged,        ///< GET /v1/status answered: PcHubGetStatus()
    kPcHubMeChanged,            ///< GET /v1/me answered: PcHubGetMe()
    kPcHubQueueChanged,         ///< queue.status: PcHubGetQueue()
    kPcHubMatchFound,           ///< match.found (a quick match, or a lobby's start): PcHubGetMatch()
    kPcHubRaceReady,            ///< race.ready: PcHubGetRace(); the hand-off to pc/net (H3)
    kPcHubLobbyChanged,         ///< lobby.updated: PcHubGetLobby()
    kPcHubLobbyClosed,          ///< lobby.closed: the lobby is gone (text: why)
    kPcHubLobbyKicked,          ///< lobby.kicked: the host removed you
    kPcHubResultsChanged,       ///< race.results: the last race's standings, PcHubGetLastRace()
    kPcHubVoteChanged,          ///< vote.updated / vote.closed: the Race Again vote, PcHubGetVote()
    kPcHubAuthChanged,          ///< round H5: the sign-in's state, PcHubGetAuth() (text: the service's words)
    kPcHubRecordsChanged,       ///< round LB3: a records read answered (text: the board's id, or "" for the others)
    kPcHubProfileChanged,       ///< round R3: a profile read answered (text: the rider's name, "" for yours)
    kPcHubSocialChanged,        ///< round S3: friends.updated (or a social call's snapshot): PcHubGetSocial()
    kPcHubPartyChanged,         ///< round S3: party.updated (or a party call's answer): PcHubGetParty() (text: reason)
    kPcHubRecentChanged,        ///< round S3: GET /v1/riders/recent answered: PcHubGetRecent()
    kPcHubLobbyLeft,            ///< round S3: lobby.left {reason}: out of the lobby by a party move (a toast, text)
    kPcHubReplayChanged,        ///< round RP3: a replay's info, save or log answered (text: the code)
    kPcHubReplaysChanged,       ///< round RP3: GET /v1/me/replays answered: PcHubGetReplays()
    // round TV2 (HUB.md 63.3): matchmaking's track vote, on the match PcHubGetMatch() holds (its `ballot`)
    kPcHubMatchVoted,           ///< match.vote (or a vote call's answer): a vote cast or changed, a joiner, a leaver
    kPcHubMatchDecided,         ///< match.decided: the winner (PcHubBallot::decided, winner, drawnTrack)
    kPcHubMatchCancelled,       ///< match.cancelled: the vote closed without an event (text: why)
    // round K5 (HUB.md 73, 74): online Conquer the Mountain
    kPcHubCareerChanged,        ///< GET /v1/me/career answered: PcHubGetCareer()
    kPcHubCtmChanged            ///< career.segment / career.session, or a session call's answer: PcHubGetCtm()
};

/** The requests (PcHubRequest::kind). */
enum PcHubRequestKind {
    kPcHubReqStatus = 1,        ///< GET /v1/status
    kPcHubReqMe,                ///< GET /v1/me
    kPcHubReqRiders,            ///< PUT /v1/me/riders {riders}
    kPcHubReqQueue,             ///< POST /v1/queue {mode, pool, region, riders}
    kPcHubReqQueueCancel,       ///< DELETE /v1/queue/{ticket}
    kPcHubReqLobbyCreate,       ///< POST /v1/lobbies {settings}
    kPcHubReqLobbyJoin,         ///< POST /v1/lobbies/{code}/join
    kPcHubReqLobbyLeave,        ///< POST /v1/lobbies/{id}/leave
    kPcHubReqLobbyReady,        ///< POST /v1/lobbies/{id}/ready {ready}
    kPcHubReqLobbySettings,     ///< PATCH /v1/lobbies/{id}/settings (host)
    kPcHubReqLobbyKick,         ///< POST /v1/lobbies/{id}/kick {member} (host)
    kPcHubReqLobbyStart,        ///< POST /v1/lobbies/{id}/start (host; every member ready)
    kPcHubReqVote,              ///< POST /v1/races/{id}/vote {again} (flag 1 / 0): Quick Match's Race Again
    kPcHubReqRejoin,            ///< POST /v1/races/{id}/rejoin (race): the race's race.ready again (round H3)
    kPcHubReqSignIn,            ///< round H5: POST /v1/auth/device {provider} (flag: PcHubProvider): a code to show
    kPcHubReqSignInPoll,        ///< POST /v1/auth/device/token {device_code}: confirmed yet? (the client's timer)
    kPcHubReqSignInCancel,      ///< drops the waiting code (flag: PcHubSignOutWhy); no call
    kPcHubReqNameCheck,         ///< GET /v1/names/{name} (name): free and allowed?
    kPcHubReqSetName,           ///< PUT /v1/me/name {name}
    kPcHubReqSignOut,           ///< POST /v1/auth/logout {refresh}; the stored sign-in is forgotten
    kPcHubReqLobbyEnd,          ///< round OL1b: POST /v1/lobbies/{id}/end (host): the match ends, back to the lobby
    kPcHubReqRecords,           ///< round LB3: GET /v1/records (no sign-in; flag 1: If-None-Match, the index is held)
    kPcHubReqBoard,             ///< round LB3: GET /v1/records/{board}?limit=10&around=me (board)
    kPcHubReqBests,             ///< round LB3: GET /v1/me/records
    kPcHubReqTracks,            ///< round TO: PUT /v1/me/tracks (the Track Packs tracks this PC has; their hashes)
    kPcHubReqProfile,           ///< round R3: GET /v1/riders/{name}/profile (name), or GET /v1/me/profile (name "")
    kPcHubReqProfilePrefs,      ///< round R3: PUT /v1/me/profile/prefs (flag: hidden -1 kept, 0, 1; round ACGAME:
                                ///< rewardKind, rewardId: what to wear; achCount, ach: the achievements shown)
    kPcHubReqQueueUnranked,     ///< round R3: POST /v1/queue/unranked: the unranked offer taken (RANKED.md 4.1)
    // round S3 (SOCIAL.md 7.2, HUB.md sections 52 and 54): name is a rider's name, invite an invite's id
    kPcHubReqFriends,           ///< GET /v1/friends: the social snapshot
    kPcHubReqFriendAdd,         ///< POST /v1/friends/requests {name}: a request (or an accept of theirs)
    kPcHubReqFriendAccept,      ///< POST /v1/friends/requests/{name}/accept
    kPcHubReqFriendDecline,     ///< POST /v1/friends/requests/{name}/decline
    kPcHubReqFriendCancel,      ///< DELETE /v1/friends/requests/{name}: your request cancelled
    kPcHubReqFriendRemove,      ///< DELETE /v1/friends/{name}
    kPcHubReqFriendJoin,        ///< POST /v1/friends/{name}/join: their party or lobby (5.2)
    kPcHubReqRecent,            ///< GET /v1/riders/recent: Recent riders (2.1)
    kPcHubReqBlock,             ///< POST /v1/blocks {name}
    kPcHubReqUnblock,           ///< DELETE /v1/blocks/{name}
    kPcHubReqSocialPrefs,       ///< PUT /v1/me/social {requests, appear_offline, party_open} (prefs[]: -1 kept)
    kPcHubReqParty,             ///< GET /v1/party
    kPcHubReqPartyInvite,       ///< POST /v1/party/invite {name}
    kPcHubReqLobbyInvite,       ///< POST /v1/lobbies/{id}/invite {name}
    kPcHubReqInviteAccept,      ///< POST /v1/invites/{id}/accept (invite)
    kPcHubReqInviteDecline,     ///< POST /v1/invites/{id}/decline (invite)
    kPcHubReqPartyLeave,        ///< POST /v1/party/leave
    kPcHubReqPartyKick,         ///< POST /v1/party/kick {name} (the leader)
    kPcHubReqPartyPromote,      ///< POST /v1/party/promote {name} (the leader)
    kPcHubReqBusy,              ///< PUT /v1/me/busy {busy} (flag 1: "customizing", 0: "")
    // round RP3 (REPLAYS.md 8, 13; HUB.md 61): replay is the code (8 characters, no dash)
    kPcHubReqReplay,            ///< GET /v1/replays/{code}: the match, its riders, whether it plays on this build
    kPcHubReqReplayLog,         ///< GET /v1/replays/{code}/log into file (written whole, then renamed into place)
    kPcHubReqReplaySave,        ///< PUT (flag 1) / DELETE (flag 0) /v1/replays/{code}/save
    kPcHubReqReplays,           ///< GET /v1/me/replays: your recent matches with a replay and your saved ones
    // round TV2 (HUB.md 63.3, 63.4): the track vote and the match lobby
    kPcHubReqMatchVote,         ///< POST /v1/matches/{id}/vote {option} (flag: the option)
    kPcHubReqMatchLeave,        ///< POST /v1/matches/{id}/leave: out of the vote (no penalty)
    kPcHubReqLobbyBack,         ///< POST /v1/lobbies/{id}/back: the match lobby's screen opened after the event
    kPcHubReqLobbyAgain,        ///< POST /v1/lobbies/{id}/again {yes} (flag 1 Go again, 0 Leave)
    kPcHubReqLobbySpectate,     ///< round SV2: POST /v1/lobbies/{id}/spectate {on, member} (flag: on; member 0 you)
    // round K5 (HUB.md 73, 74): online Conquer the Mountain (a hub with --ctm: /v1/status's features name "ctm")
    kPcHubReqCareer,            ///< GET /v1/me/career: the career's hash and completion (PcHubCareer)
    kPcHubReqCtmStart,          ///< POST /v1/career/sessions {character} (flag: the character)
    kPcHubReqCtmSession,        ///< GET /v1/career/session
    kPcHubReqCtmContinue,       ///< POST /v1/career/session/continue {} (a parked session's next segment)
    kPcHubReqCtmReady,          ///< round COSCREEN: POST /v1/career/session/ready {segment} (flag: its number)
    kPcHubReqCtmLodge,          ///< round COLODGE: POST /v1/career/session/lodge {menu, ready, alone} (flag: PcHubCtmLodgeSend)
    kPcHubReqCtmRider,          ///< round K18: POST /v1/career/session/rider {character} (flag: who rides on)
    kPcHubReqCtmEnd,            ///< DELETE /v1/career/session (the session ends after its segment's end commit)
    kPcHubReqCareerFile,        ///< GET /v1/career/file?hash=H (career) into file (written whole, then renamed)
    kPcHubReqCtmOrder,          ///< round K6 (HUB.md 75): POST /v1/career/orders (order: the body, built by the lodge)
    kPcHubReqCareerMake,        ///< round K7 (HUB.md 76): POST /v1/me/career (the online career made when none)
    kPcHubReqNoticeSeen,        ///< round K7: DELETE /v1/me/notice (the one-time notice was shown)
    kPcHubReqAchSeen            ///< round ACGAME: POST /v1/me/achievements/seen {items} (ach, achCount): told
};

/** Round H5: where the sign-in page signs in (POST /v1/auth/device's provider). */
enum PcHubProvider { kPcHubDiscord = 0, kPcHubEmail = 1 };

/** Round H5: the sign-in's states (PcHubAuth::state). */
enum PcHubAuthState {
    kPcHubAuthUnknown = 0,      ///< not looked at yet
    kPcHubAuthChecking,         ///< the stored sign-in is being renewed (silent sign-in), or the test name signs in
    kPcHubAuthSignedOut,        ///< no sign-in: the sign-in screen (why says why)
    kPcHubAuthStarting,         ///< a code was asked for
    kPcHubAuthWaiting,          ///< the code is shown; the client polls the service until it is confirmed
    kPcHubAuthNeedName,         ///< signed in, but the account has no rider name yet
    kPcHubAuthSignedIn          ///< signed in with a rider name: the hub
};

/** Round H5: why the player is signed out (PcHubAuth::why). */
enum PcHubSignOutWhy {
    kPcHubWhyNone = 0,          ///< never signed in on this PC (or the stored sign-in was for another service)
    kPcHubWhyEnded,             ///< the sign-in expired or was revoked: the screen says so (a toast)
    kPcHubWhyPlayer,            ///< signed out from Profile
    kPcHubWhyCancelled,         ///< the player cancelled the code
    kPcHubWhyCodeExpired,       ///< the code expired unconfirmed
    kPcHubWhyDeclined,          ///< the code was declined on the web page
    kPcHubWhyFailed,            ///< the service refused or could not be reached while asking for a code
    kPcHubWhyNoLauncher         ///< round AV3: a release started without the SSX3+ launcher (it holds the sign-in)
};

/** A rider's look: the character and its gear (HUB.md section 5.2's look). */
struct PcHubLook {
    signed char character;                  ///< 0-9 (PcHubCharacterName)
    unsigned short items[kPcHubLookItems];  ///< the bolts shown, each its bolt id + 1; 0 ends the list (none: the
                                            ///< character's default gear). The service sends the ids themselves.
};

/** The account's ranked riders: rank[0] is priority 1. Six distinct characters. */
struct PcHubRiders {
    PcHubLook rank[kPcHubSlots];
};

/** A track and mode: an SSX 3 location, or a Track Packs track (pc/tracks/packs.h) by its engine name. */
struct PcHubTrack {
    int pack;                   ///< -1: SSX 3 (location); else PcPack
    int location;               ///< SSX 3's location (eBELocationID) when pack is -1
    char engine[12];            ///< the Track Packs track's engine name when pack >= 0
    char title[32];             ///< the name the pages show
    int mode;                   ///< PcPackMode (0 race)
    int type;                   ///< round TB: an SSX 3 track's PcHubTrackType (with the location: its row of the
                                ///< track table, pc/hub/hubtracks.cpp); the service's track `type` (its key)
};

/** One rider in a lobby, a queue's line-up or a match. */
struct PcHubMember {
    int id;                     ///< the account (0: an open slot; -1: an AI rider)
    char name[kPcHubNameMax];
    int level;                  ///< the online level (0: none yet: the slot is drawn empty, HUB.md section 11)
    int progress;               ///< the progress icon (0: the default)
    PcHubRiders riders;         ///< their ranked riders
    int order;                  ///< the priority rule's order: a lobby's ready order (1, 2, ...; 0 not ready), a
                                ///< quick match's queue order (1: the longest waiting)
    signed char assigned;       ///< the character the race gives them (the service's; in a lobby, fork issue #54: as
                                ///< it stands, and one not ready the character readying now gives; -1: not known)
    bool host;                  ///< the lobby's host
    bool ready;                 ///< ready in a lobby
    bool again;                 ///< voted Race Again (after a quick match's race)
    bool you;                   ///< this client's account
    signed char needs;          ///< round TO: what they lack for the lobby's Track Packs track (PcHubNeeds)
    char rank[20];              ///< round R3: a ranked match's line-up: the rider's rank there ("Gold II",
                                ///< "Placement 2/5"; "": none, or not a ranked match)
    signed char where;          ///< round TV2: a match lobby's rider: PcHubWhere (none in any other list)
    bool spectator;             ///< round SV2: a lobby's spectator (its `spectators` list: outside the rider places)
};

/** Round TV2 (HUB.md 63.4): where a match lobby's rider is (`where`). */
enum PcHubWhere {
    kPcHubWhereNone = 0,        ///< not a match lobby's row
    kPcHubWhereResults,         ///< still on the game's results, or loading back
    kPcHubWhereBack,            ///< on the lobby screen, not picked yet
    kPcHubWhereAgain,           ///< picked Go again
    kPcHubWhereLeft,            ///< left the match (listed until the next vote)
    kPcHubWhereWatching         ///< round ML: watching the match's replay (counted as still on the results)
};

/** GET /v1/status. */
struct PcHubStatus {
    bool known;                 ///< answered at least once
    int error;                  ///< PcHubError of the last answer (unreachable, maintenance, old build)
    char message[kPcHubTextMax];    ///< the service's news or maintenance line
    char region[24];            ///< the region's name (one region: the server's city)
    int pingMs;
    int ridersOnline, racesRunning, searching;
    char need[kPcHubBuildMax];  ///< round VS: the build id the service needs (its 426's "need"; "": not known)
    bool social;                ///< round S3: `features` names "social" (SOCIAL.md 7.7; none: an older hub, no social)
    bool spectate;              ///< round SV2: `features` names "spectate" (lobby spectators; none: an older hub)
    bool ctm;                   ///< round K5: `features` names "ctm" (online Conquer the Mountain: its entry shows)
    char instance[20];          ///< round S3: the hub's `instance` (new at each start: a party ends with a restart)
};

/** Round TO: what a rider lacks to race a Track Packs track (a member's `needs`; a catalogue track's). */
enum PcHubNeeds {
    kPcHubNeedsNothing = 0,     ///< has it (or an SSX 3 track)
    kPcHubNeedsPack = 1,        ///< the track's pack is not added (the SSX3+ launcher adds it)
    kPcHubNeedsUpdate = 2       ///< another conversion of it: the launcher updates the pack
};
enum {
    kPcHubPackTracksMax = 64,   ///< round TO: the hub's Track Packs tracks a client keeps (pc/tracks kPcPackMaxTracks)
    kPcHubPackHashHex = 16,     ///< round TO: the content hash's hex digits a client sends and the hub shows
    kPcHubInstalledMax = 2400   ///< round TO: PUT /v1/me/tracks's list ("ENGINE":"hex", ...) and its NUL
};
/**
 * Round TO (alpha A7): one Track Packs track the hub offers (GET /v1/me, PUT /v1/me/tracks: `me.tracks`, in the Track
 * Packs menu's order); the track browser lists them under their game's tab (pc/hub/hubtracks.cpp: rows past the SSX 3
 * table's).
 */
struct PcHubPackTrack {
    int pack;                   ///< PcPack (pc/tracks/packs.h): kPcPackSsx, kPcPackTricky
    char engine[12];            ///< its engine name (the descriptor's track line)
    char title[32];             ///< its name ("Garibaldi")
    unsigned int modes;         ///< bit (1 << PcHubMode) per mode the hub offers on it
    char hash[kPcHubPackHashHex + 1];   ///< the hub's conversion: its content hash's first hex digits
    int needs;                  ///< PcHubNeeds: what this PC lacks for it (the hub's word)
};
/** GET /v1/me. */
struct PcHubMe {
    bool known;
    int id;
    char name[kPcHubNameMax];
    int level, progress;
    int activeRace;             ///< round H3: a race this account is still in (Rejoin Race), 0 none
    bool activeSpectate;        ///< round SV2: ... as a spectator (`active_spectate`: Watch again)
    bool nameSet;               ///< round H5: the account has its rider name (a new one picks it first)
    char account[16];           ///< round H5: how it signs in: "Discord", "Email", "Test name" (online_name)
    bool packsKnown;            ///< round TO: this answer carries the hub's Track Packs tracks (`tracks`)
    int packCount;
    PcHubPackTrack packs[kPcHubPackTracksMax];  ///< round TO: the hub's Track Packs tracks, the menu's order
    char notice[200];           ///< round K7: a one-time notice (the looks' migration; "": none), shown as a toast
};

/** Round H5: the sign-in (PcHubGetAuth; kPcHubAuthChanged). The tokens stay in the back end, never here. */
struct PcHubAuth {
    int state;                  ///< PcHubAuthState
    int why;                    ///< PcHubSignOutWhy (signed out)
    char text[kPcHubTextMax];   ///< the service's words for the last change ("Your sign-in expired.")
    int provider;               ///< PcHubProvider of the code
    char userCode[16];          ///< the code to confirm ("BCDF-GHJK")
    char verifyUrl[160];        ///< the page that confirms it (the code filled in; round AH: a domain)
    int expiresInMs;            ///< the code's life (at the event)
    unsigned int expiresAt;     ///< the client's clock (PcHubNowMs) when it expires
    int intervalMs;             ///< the poll interval the service asks for
    bool dev;                   ///< the test name (online_name) signs in: no code, no sign-out
    bool launcher;              ///< round AV3: the SSX3+ launcher holds the sign-in (pc/launcher.h): no code here
    char suggest[3][kPcHubNameMax];     ///< free names near the last one the service refused as taken
};

enum PcHubQueueState { kPcHubQueueIdle = 0, kPcHubQueueSearching, kPcHubQueueFound };

/** Round MM (HUB.md 57): the Matchmaking sheet's casual picks (PcHubQueueRequest::picks). */
enum PcHubPickBits { kPcHubPickRace = 1, kPcHubPickJam = 2, kPcHubPickShowoff = 4, kPcHubPicksAll = 7 };
enum {
    kPcHubEventsAll = 7,        ///< round MM: the trick events' bits (1 << (PcHubEventKind - 1): Slopestyle .. Pipe)
    kPcHubPicksMax = 8          ///< round MM: the queues one search waits in (the hub's QUEUE_PICKS_MAX)
};

/** The quick match request. Round MM: also the Matchmaking sheet's remembered picks (pc/hub.txt `matchmaking`). */
struct PcHubQueueRequest {
    int mode;                   ///< round OL1b: the event (PcHubEventKind; 0 race as PcPackMode's)
    int format;                 ///< round OL1b: a trick event's format (PcHubFormat: Jam or Showoff; none for a race)
    int pool;                   ///< 0 every track all riders have, 1 SSX 3 only, 2 Track Packs only
    int region;                 ///< 0 Auto
    int picks;                  ///< round MM: the casual picks ticked (PcHubPickBits)
    int events;                 ///< round MM: the trick events Jam and Showoff may draw (kPcHubEventsAll's bits; not 0)
    int ranked;                 ///< round MM: ranked picks (1 << PcHubLadder): the separate ranked queue's (a hub
                                ///< with --ranked-queue; SSX3_HUB_TEST search:ranked), never Matchmaking's
};

/** Round MM: one queue a search waits in (queue.status's `picks`; the hub counts each on its own). */
struct PcHubQueuePick {
    bool ranked;                ///< a ranked ladder (else a Quick Match event and format)
    int ladder;                 ///< ranked: its PcHubLadder
    int mode, format;           ///< Quick Match: PcHubEventKind and PcHubFormat
    int found, needed;          ///< riders found (counts) and wanted
    int aiFillInMs;             ///< -1: none
    int earlyStartInMs;         ///< ranked: the early start's countdown (-1: none)
    int windowRp;               ///< ranked: the window in RP (-1: any)
    bool unrankedOffer;         ///< ranked Race: "Race unranked with them?"
};

/** queue.status. */
struct PcHubQueue {
    int state;                  ///< PcHubQueueState
    int ticket;
    int found, needed;          ///< riders found (you included) and wanted (6)
    int elapsedMs;              ///< time searching
    int aiFillInMs;             ///< time until AI riders fill the rest (-1: no fill)
    bool waitingServer;         ///< found, but no race server is free yet
    int count;
    PcHubMember members[kPcHubSlots];
    // round R3: a ranked search (RANKED.md 4.1, 4.3; counts, never names: members stays empty)
    bool ranked;                ///< a ranked search (else Quick Match's)
    int ladder;                 ///< its PcHubLadder
    int windowRp;               ///< the rank window either side, in RP (-1: unlimited)
    int earlyStartInMs;         ///< the early start's countdown (-1: none)
    bool unrankedOffer;         ///< "Race unranked with them?" (two riders after 3 minutes)
    bool duo;                   ///< a duo's search (one entry for two riders: RANKED.md 13.2)
    char rankLabel[20];         ///< your rank on that ladder ("Gold II"; "": none yet)
    int rankPlayed, rankOf;     ///< ... or its placement (rankOf 0: none)
    char reason[16];            ///< an idle answer's reason ("duo_left"; "": none)
    char message[kPcHubTextMax];    ///< ... and its words
    int pickCount;              ///< round MM: the queues this search waits in (0: an old hub's one, the fields above)
    PcHubQueuePick picks[kPcHubPicksMax];
    bool matchedKnown;          ///< round MM: a found answer named its pick (`pick`) ...
    PcHubQueuePick matched;     ///< ... the one that matched
};

enum PcHubLobbyState { kPcHubLobbyNone = 0, kPcHubLobbyOpen, kPcHubLobbyStarting, kPcHubLobbyRacing };

/**
 * Round OL1b: the events (the course's: PcHubTrackEvent). 0-2 are PcPackMode's race, slopestyle and big air; Super
 * Pipe and Free Ride are SSX 3's own (docs/online/MODES_ONLINE.md 1.1). Round EV: Backcountry, SSX 3's backcountry
 * trick event (Happiness Jam ...: the game's Rival Points, a 300 s run) at 14-16, a trick event (its label "Backcountry
 * Jam" / "Backcountry Showoff"); the backcountry also runs a Race. A backcountry track's mode names its event. Round MR
 * (fork issue #24): the Marathon runs, the career's peak runs from the backcountry's top: Marathon Race (the time run)
 * and Marathon (the points run, a trick event: "Marathon Jam" / "Marathon Showoff"); the run is the start's peak's.
 */
enum PcHubEventKind {
    kPcHubEventRace = 0,
    kPcHubEventSlopestyle = 1,
    kPcHubEventBigAir = 2,
    kPcHubEventSuperPipe = 3,
    kPcHubEventFreeRide = 4,
    kPcHubEventBackcountryJam = 5,
    kPcHubEventMarathonRace = 6,
    kPcHubEventMarathonJam = 7,
    kPcHubEventCount = 8
};
/** Round OM1a / OL1b: the trick events' formats (PcHubRules::format; race.results' "format"). */
enum PcHubFormat { kPcHubFormatNone = 0, kPcHubFormatShowoff = 1, kPcHubFormatJam = 2 };
/**
 * Round TB (fork issue #26): an SSX 3 track's type: the track browser's groups (in this order) and each card's label;
 * the track table's (pc/hub/hubtracks.cpp). A Marathon run is round MR's (fork issue #24).
 */
enum PcHubTrackType {
    kPcHubTypeRace = 0,
    kPcHubTypeSlopestyle = 1,
    kPcHubTypeBigAir = 2,
    kPcHubTypeSuperPipe = 3,
    kPcHubTypeBackcountry = 4,
    kPcHubTypeMarathon = 5,
    kPcHubTypePack = 6,         ///< round TO (alpha A7): a Track Packs track (the hub's catalogue: PcHubPackTrack).
                                ///< Round BC1: a lobby's track carries it for every pack course; its row in the table
                                ///< (PcHubCourseAt) is Backcountry or Big Air for the courses of that kind
    kPcHubTypeCount = 7
};
/**
 * Round TB: the lobby's modes (the track browser's Mode filter and pop-out, the Rules' Mode row). Jam and Showoff are a
 * trick event's two formats (PcHubFormat); which event a mode runs on a track is its type's (PcHubModeEvent).
 */
enum PcHubMode {
    kPcHubModeRace = 0,
    kPcHubModeJam = 1,
    kPcHubModeShowoff = 2,
    kPcHubModeFreeRide = 3,
    kPcHubModeCount = 4
};
/**
 * Round TB: one row of the track table (pc/hub/hubtracks.cpp; the service's twin is tools/online/ssx3hub/courses.py):
 * an SSX 3 track a private lobby offers.
 */
struct PcHubCourse {
    int location;               ///< eBELocationID: the race descriptor's location
    int type;                   ///< PcHubTrackType: the browser's group and the card's label
    int peak;                   ///< 1-3: the Peak filter (a Marathon run: the peak it starts on)
    unsigned int modes;         ///< bit (1 << PcHubMode) per mode the lobby offers on it; none: not listed
    const char* title;          ///< the card's name; 0: the game's own location name (PcHubLocationName)
};
/** Round OL1b: how heats add up: a trick event's (PcHubRules::heatScore), a race's (PcHubRules::raceScore). */
enum PcHubHeatScore { kPcHubHeatBest = 0, kPcHubHeatTotal = 1 };
enum PcHubRaceScore { kPcHubRacePoints = 0, kPcHubRaceTime = 1 };
enum {
    kPcHubHeatsMax = 3,         ///< heats in a match (1-3)
    kPcHubShowoffRiders = 2,    ///< a Showoff is a 1v1: the lobby holds two
    kPcHubSpectatorsMax = 4     ///< round SV2: a private lobby's spectators beyond its riders (the user's decision)
};
/**
 * Round OL1b: a private lobby's rules (the host's rules sheet; docs/online/HUB.md section 25). The race descriptor
 * gets them as `format`, `heats`, `heat_score`, `race_score`, `contact`, and for Free Ride `freeride 1`, `start`,
 * `session` and `finish` (RACE.md section 2). Only the fields of the course's event apply (PcHubRulesFit).
 */
struct PcHubRules {
    int format;                 ///< trick events: kPcHubFormatJam or kPcHubFormatShowoff; else kPcHubFormatNone
    int heats;                  ///< races and trick events: 1-3
    int heatScore;              ///< trick events over heats: PcHubHeatScore
    int raceScore;              ///< races over heats: PcHubRaceScore
    int contact;                ///< races and Showoff: 1 the riders collide, 0 they ride through each other (a Jam:
                                ///< always 0, its riders are ghosts: round PM, fork issue #50)
    int start;                  ///< Free Ride: the start point (-1: the location's first)
    int session;                ///< Free Ride: the timer, seconds (0: no limit)
    int finish;                 ///< Free Ride: 1 a finish zone offers a reset to the start (round FZ), 0 ignored
    int ai;                     ///< races: 1 AI riders fill the open slots, 0 they stay empty (round PM, fork #49)
};
/** A lobby's race settings (PATCH /v1/lobbies/{id}/settings). */
struct PcHubLobbySettings {
    PcHubTrack track;
    int emptySlots;             ///< 0 AI riders, 1 left empty
    int visibility;             ///< 0 invite only (a code), 1 friends
    int region;                 ///< 0 Auto
    PcHubRules rules;           ///< round OL1b: the host's rules (settings.rules)
};

/** lobby.updated. */
struct PcHubLobby {
    int state;                  ///< PcHubLobbyState (none: not in a lobby)
    int id;
    char code[kPcHubCodeLen + 1];
    PcHubLobbySettings settings;
    int count;                  ///< members (the open slots follow)
    PcHubMember members[kPcHubSlots];
    // round SV2 (SPECTATORS.md 4.2): its spectators (`spectators`, outside the rider places) and how many it takes
    int spectatorCount;
    PcHubMember spectators[kPcHubSpectatorsMax];
    int spectatorPlaces;        ///< `spectator_places` (0: none, a match lobby or an older hub)
    // round TV2 (HUB.md 63.4): a match lobby (matchmade: no host, no settings; each member's `where`)
    bool matchmade;
    int format;                 ///< its format: PcHubFormat (none: a Race lobby)
    int lastRace;               ///< the event it came back from (`last_race`)
    int nextInMs;               ///< the next vote at the latest, in (at the event; -1: nobody back yet)
    unsigned int nextAt;        ///< ... on the client's clock (PcHubNowMs; 0: not known)
};

/** Round TV2 (HUB.md 63.3): one card of a track vote (`vote.options[]`). */
struct PcHubBallotOption {
    int option;                 ///< its number (0 ..); Random is the last
    bool random;                ///< Random's card (no track until it wins)
    bool marathon;              ///< a Marathon run (voted for only, never drawn)
    PcHubTrack track;           ///< the card's track (not Random's)
    int event;                  ///< the event it runs (PcHubEventKind of `event`; -1: Random's)
    int count;                  ///< votes on it
    int voterCount;
    int voters[kPcHubSlots];    ///< the accounts voting for it
};
enum { kPcHubBallotMax = 3 };   ///< round TV2: the cards on a ballot (two tracks and Random)
/** Round TV2 (HUB.md 63.3): match.found's `vote`: the ballot, the votes, the time left; the winner once decided. */
struct PcHubBallot {
    bool known;                 ///< the match votes (a mixed match's match.found has none: today's Match found)
    int id;                     ///< the vote's id (the match's, the event's later)
    bool decided;               ///< `state` decided (else voting)
    int format;                 ///< PcHubFormat (none: a Race)
    int count;                  ///< options[]
    PcHubBallotOption options[kPcHubBallotMax];
    int endsInMs;               ///< the vote's time left (at the event)
    unsigned int endsAt;        ///< ... on the client's clock (PcHubNowMs)
    int seconds;                ///< the vote's length, s
    int mine;                   ///< your option (-1: none)
    int openSlots;              ///< joiners can still come (0: full or decided)
    bool full;
    int winner;                 ///< decided: the winning option
    PcHubTrack drawnTrack;      ///< decided: the event's track (Random's drawn one when Random won)
    int drawn;                  ///< decided: 0 a majority, 1 a tie drawn, 2 no votes (drawn among all)
};

/** match.found. */
struct PcHubMatch {
    bool known;
    int id;
    bool fromLobby;
    PcHubTrack track;
    char server[24];
    int pingMs;
    int startsInMs;             ///< loading starts in (at the event)
    int count;                  ///< 6: humans first, then AI riders (id -1)
    PcHubMember riders[kPcHubSlots];
    bool ranked;                ///< round R3: the separate ranked queue's match (`ranked`: its ladder's word)
    int ladder;                 ///< ... its PcHubLadder
    int pick;                   ///< round MM: a casual search's pick that matched (PcHubFormat; -1: not known)
    bool rated;                 ///< round URC (RANKED.md 19): the match counts toward a ladder (`ladder`: any match
                                ///< of 2+ humans), each human's rank chip in `rank`
    int ratedLadder;            ///< ... that PcHubLadder
    // round TV2 (HUB.md 63.3): a matchmade match (its vote; a match lobby after it)
    bool matchmade;             ///< `matchmade`: a match lobby follows it (not a mixed match)
    int format;                 ///< `format`: PcHubFormat (none: a Race)
    unsigned int startsAt;      ///< Loading's start on the client's clock (PcHubNowMs; stamped at each event)
    PcHubBallot ballot;         ///< `vote` (known: false for a mixed match, a lobby's start, the ranked queue's)
    bool spectate;              ///< round SV2: you watch it (`spectate`: a lobby spectator's match.found)
    int spectators;             ///< round SV2: how many watch it (`spectators`)
};

/** race.ready: what pc/net needs to connect (the hand-off, pc/hub/hubrace.cpp). */
struct PcHubRace {
    bool known;
    int raceId;
    int slot;                   ///< your slot in the race descriptor
    char server[32];            ///< "ip:port"
    int expiresMs;              ///< the connect token's life
    int tokenBytes;             ///< kPcHubTokenBytes with a connect token (the Http back end); 0: none (the Fake)
    unsigned char token[kPcHubTokenBytes];  ///< the connect token (secret: never logged)
    bool spectate;              ///< round SV2: a spectator's (`spectate`: slot 0xFF, its token's spectate flag)
    int spectators;             ///< round SV2: how many watch the event (`spectators`: the loading screen's count)
};

// ---- round R3: ranks, levels and profiles (RANKED.md 6; the views: pc/hub/hubprofile.cpp, HUB.md section 53) ----

/** The two ladders (RANKED.md 3; round URC, RANKED.md 19: Race, and Trick for Jam and Showoff; round LM: Trick is
 *  Freestyle, `race`, `freestyle`). */
enum PcHubLadder { kPcHubLadderRace = 0, kPcHubLadderFreestyle = 1, kPcHubLadders = 2 };
/** A ladder's state for a rider (the profile's `state`). */
enum PcHubRankState {
    kPcHubRankNone = 0,         ///< not known (no answer, a banned rider's)
    kPcHubRankLocked,           ///< below ranked's level (RANKED.md v2; v3's hub never says it: shown as unranked)
    kPcHubRankUnranked,         ///< no ranked match this season
    kPcHubRankPlacement,        ///< in its placement matches
    kPcHubRankRanked            ///< placed: a rank
};
enum {
    kPcHubRankLabelMax = 20,    ///< a rank's label and its NUL ("Champion #12", "Platinum III")
    kPcHubNoChange = -100000,   ///< an RP change the answer leaves out (null)
    kPcHubRankedGate = 5,       ///< the separate ranked queue's level (the hub's --ranked-queue only; RANKED.md 19.4:
                                ///< every rated match opens at level 1; the service's word wins: its 403 locked)
    kPcHubXpLines = 8,          ///< a results' XP lines kept
    kPcHubUnlocksMax = 4,       ///< a results' unlocks kept
    kPcHubProfileCourses = 24,  ///< a profile's courses kept
    kPcHubProfileMatches = 10,  ///< a profile's recent matches (the API's ten)
    kPcHubProfileTop = 5,       ///< a profile's top records (the API's five)
    kPcHubOwnedMax = 192,       ///< your owned rewards kept, all kinds
    kPcHubRewardIdMax = 24,     ///< a reward's id and its NUL ("emotional-support-rider")
    kPcHubAchMax = 64,          ///< the list's achievements, at most (pc/hub/achievements.inc; round ACGAME)
    kPcHubAchSpecialMax = 8,    ///< ... and the special ones: numbered from kPcHubAchMax on
    kPcHubAchStepsMax = 3,
    kPcHubAchShownMax = 3,      ///< achievements a rider shows on the profile
    kPcHubAchNewsMax = 128      ///< the steps of one achievements.new (the whole list is 110)
};
/** Round ACGAME: the kinds of rewards a rider owns and wears (ACHIEVEMENTS.md 6 in the private notes; the pages'
 *  order, the hub's words: PcHubRewardKey). */
enum PcHubRewardKind {
    kPcHubRewardTitle = 0,
    kPcHubRewardTrail,
    kPcHubRewardNameplate,
    kPcHubRewardMark,
    kPcHubRewardBanner,         ///< ids "0" to "9" are the levels' (two colours)
    kPcHubRewardFrame,
    kPcHubRewardCard,
    kPcHubRewardKinds
};
/** What a rider wears: an id by kind ("": nothing, or the default). In a roster's `look` the title is not said. */
struct PcHubWorn {
    char id[kPcHubRewardKinds][kPcHubRewardIdMax];
};
/** An owned reward. */
struct PcHubOwned {
    signed char kind;           ///< PcHubRewardKind
    char id[kPcHubRewardIdMax];
};
/** A rider's progress in one achievement (profile_json's `achievements.list`). */
struct PcHubAchState {
    int n;                      ///< toward the next step, in that step's unit
    int of;                     ///< the last step's goal where the list leaves it open (Walk-in Closet; 0: the list's)
    int step;                   ///< steps done
    unsigned int at[kPcHubAchStepsMax];     ///< each done step's date (Unix time; 0: not told)
};
/** A rider's achievements (`achievements` in a profile), by the numbers of pc/hub/hubach.h's tables. */
struct PcHubAchievements {
    bool known;                 ///< the answer had them (an older hub's has none)
    int done[3], of[3], steps[3], ofSteps[3];       ///< the bars (PcHubAchBar): finished, of; steps done, of
    PcHubAchState list[kPcHubAchMax];
    bool special[kPcHubAchSpecialMax];
    unsigned int specialAt[kPcHubAchSpecialMax];
    int shownCount;
    int shown[kPcHubAchShownMax];   ///< the ones picked for the profile (kPcHubAchMax + i: a special one)
};
/** A step of an achievement: one earned (achievements.new), one told. */
struct PcHubAchItem {
    short ach;                  ///< its number (kPcHubAchMax + i: a special one)
    short step;                 ///< 1 on
    int xp;
};
/** achievements.new: the steps earned and not told yet; @p history: found in the events of before. */
struct PcHubAchNews {
    bool history;
    int count;
    PcHubAchItem items[kPcHubAchNewsMax];
};
/** A results row's rank line (race.results' `ladder` on a human's row; RANKED.md 6.2, 6.3). */
struct PcHubLadderLine {
    bool known;                 ///< the row has one (a ranked match's human)
    bool noShow;                ///< a no-show: no rating, the cooldown (and -20 RP once placed: change)
    char label[kPcHubRankLabelMax];     ///< the rank after the match ("": in placement)
    char before[kPcHubRankLabelMax];    ///< the rank before it ("": not placed then)
    int rp;                     ///< RP after (-1: not placed)
    int change;                 ///< the RP change (kPcHubNoChange: none, in placement or placed now)
    int place, catchUp;         ///< the change's two parts (RANKED.md 3.3; kPcHubNoChange: none)
    int played, of;             ///< the placement's matches (of 0: none)
    bool promoted, demoted, placedNow;
};
/** One ladder's rank on a profile (`ranked.race` / `ranked.freestyle`, an older hub's `trick` or `showoff`). */
struct PcHubRank {
    int state;                  ///< PcHubRankState
    char label[kPcHubRankLabelMax];     ///< "Gold II", "Champion" ("": not placed)
    int rp;                     ///< -1: not placed
    int inDivision;             ///< the bar: RP into the division (0-100; Champion: RP past its line)
    int played, of;             ///< placement matches (of 0: none)
    int matches, wins;          ///< this season's ranked matches and sole wins
    int championPlace;          ///< Champion #N (0: none)
    int gateOpponents, gateOf;  ///< Champion's gate while closed: distinct opponents met, of (gateOf 0: none)
    int gateMatches, gateMatchesOf;     ///< ... and matches played, of
    char peak[kPcHubRankLabelMax];      ///< the season's peak ("": none)
};
/** An XP line of a results' gain (`xp.lines`). */
struct PcHubXpLine {
    char why[24];               ///< the reason's word ("ride", "finish", "beat", "win", "match", "achievement" ...)
    int xp;
};
/** An unlock a results' XP earned (`xp.unlocked`). */
struct PcHubUnlock {
    char kind[16];              ///< "title", "frame", "banner", "trail", "nameplate", "mark", "card"
    char name[32];              ///< its name for the player ("Regular", "Powder", "Banner 6")
};
/** Your XP from the last race (race.results' `xp` on your row; RANKED.md 6.2). */
struct PcHubXpGain {
    bool known;
    int gained;                 ///< the match's XP
    int level;                  ///< the level after it
    bool levelUp;               ///< it took you up a level (or more)
    int intoLevel, levelXp;     ///< XP into that level, and the level's XP to the next
    int lineCount;
    PcHubXpLine lines[kPcHubXpLines];
    int unlockCount;
    PcHubUnlock unlocked[kPcHubUnlocksMax];
};

/** One rider of the last race's standings (race.results; from the race server's report). */
struct PcHubStanding {
    int place;                  ///< 1-6
    int id;                     ///< the account (-1: an AI rider)
    char name[kPcHubNameMax];
    signed char character;      ///< the character ridden (-1: not known)
    bool you;
    bool autoRode;              ///< the server's bot rode this rider for part of the race (AUTO)
    bool finished;              ///< crossed the finish line
    int timeMs;                 ///< the race time (-1: did not finish)
    int slot;                   ///< the descriptor slot
    int score;                  ///< round OM1a: a trick format's points (0 for a did-not-finish; -1: a race's row)
    bool scoreFrozen;           ///< round OM1a: the bot rode this rider in: its score frozen at the drop (AUTO)
    int boardRank;              ///< round LB1: the rider's rank on this run's leaderboard (`rank`; 0: no entry)
    int boardBest;              ///< round LB1: the rider's best there (`best`: ms or points; -1: no entry)
    bool newBest;               ///< round LB1: this match set that best (`new_best`)
    int matchTotal;             ///< round LU (fork issue #73): a match over heats: the rider's total (`match_total`:
                                ///< points, a total time in 1/60 s, a best or total score), when matchTotals
    int level;                  ///< round R3: a human's online level (`level`; 0: not known)
    PcHubLadderLine ladder;     ///< round R3: a ranked match's rank line on a human's row (`ladder`)
    int bestHeat;               ///< round LM: a match over heats: the rider's best heat (`best_heat`: ms or points;
                                ///< -1: none finished, or an older hub's results)
};

/** Round H6: how a race ended (race.results' `outcome`; HUB.md section 18). */
enum PcHubRaceOutcome {
    kPcHubRaceFinished = 0,     ///< "finished" (or no outcome: before H6): the standings are the race's
    kPcHubRaceCalledOff,        ///< "called_off": nobody joined before the server's load cap (no standings)
    kPcHubRaceFailed,           ///< "failed": the race server did not start, or ended with no standings
    kPcHubRaceCrashed,          ///< round N10: "crashed": the race server crashed (no standings)
    kPcHubRaceEnded,            ///< round OL1b: "ended": the host ended the match (the standings so far, if any)
};

/** race.results: the last race (HUB.md section 2.6). */
struct PcHubLastRace {
    bool known;
    int raceId;
    bool fromLobby;
    int outcome;                ///< round H6: PcHubRaceOutcome
    PcHubTrack track;
    int count;
    PcHubStanding riders[kPcHubSlots];  ///< by place
    int format;                 ///< round OM1a: kPcHubFormatNone, or kPcHubFormatShowoff (the 1v1 trick format)
    int matchResult;            ///< round OM1a: a Showoff's kPcHubMatchWin or kPcHubMatchDraw (else kPcHubMatchNone)
    int winnerSlot;             ///< round OM1a: the winner's descriptor slot (-1: a draw, or none)
    bool matchTotals;           ///< round LU (fork issue #73): a match over heats: every row has its matchTotal
    bool matchTime;             ///< round LU: that match ranked by the total time (the match's `scoring` time)
    int scoring;                ///< round LM: the match's `scoring` (PcHubMatchScoring; a trick format's too)
    int heatsPlayed;            ///< round LM: the heats it played (the match's `played`; 0: one, or not known)
    char board[kPcHubBoardIdMax];   ///< round LB3: the leaderboard its runs went on (`board.id`; "": none)
    char reason[kPcHubTextMax];     ///< round SJ: why a failed race did not start, in the player's words (`reason`)
    bool ranked;                ///< round R3: the match counts toward a ladder (`ranked`; round URC, RANKED.md 19:
                                ///< every match of 2+ humans but Free Ride)
    int ladder;                 ///< ... its PcHubLadder
    bool rated;                 ///< ... rated (else why: "called off", "ended by the host", "the day's limit" ...)
    char why[32];
    bool rankedQueue;           ///< round URC: the separate ranked queue's match (match.found's `ranked`): no Race
                                ///< Again after it, Search ranked again (the hub's --ranked-queue only)
    PcHubXpGain xp;             ///< round R3: your XP from it (`xp` on your row)
    char replay[12];            ///< round RP3: the match's replay code (`replay`, 8 characters; "": none)
    bool matchmade;             ///< round TV2: a voted match's (`matchmade`): its match lobby follows, no Race Again
};

/** Round LM: how a match over heats ranked its riders (race.results' `match.scoring`; the Last match's columns). */
enum PcHubMatchScoring {
    kPcHubScoringNone = 0,      ///< one heat, or an older hub's trick format (its `match` was the outcome only)
    kPcHubScoringTime,          ///< a race by the total time
    kPcHubScoringPoints,        ///< a race by place points
    kPcHubScoringBest,          ///< a trick event by each rider's best heat
    kPcHubScoringTotal          ///< a trick event by the heats' total
};
/** Round OM1a: race.results' "match" (docs/online/MODES_ONLINE.md section 9; the format: PcHubFormat). */
enum PcHubMatchResult { kPcHubMatchNone = 0, kPcHubMatchWin = 1, kPcHubMatchDraw = 2 };

/** vote.updated: Quick Match's Race Again vote (a majority: match.found on a new track; 20 s without one: closed). */
struct PcHubVote {
    bool open;
    int yes;                    ///< riders who voted yes
    int needed;                 ///< yes votes that carry it
    int voters;                 ///< humans of the race who can vote
    int leftMs;                 ///< time left (at the event)
    bool mine;                  ///< you voted yes
};

/**
 * Round LB3 (fork issue #20): the leaderboards the Records view reads (docs/online/LEADERBOARDS.md section 9: API v1,
 * GET /v1/records, /v1/records/{board}?around=me, /v1/me/records). Only SSX 3's own boards (`game` ssx3, `pack` -1):
 * Track Packs boards come with alpha A7.
 */
enum {
    kPcHubBoardsMax = 96,       ///< boards in the index (SSX 3's 26; round TO: the Track Packs tracks' boards too)
    kPcHubBoardTop = 10,        ///< a board's rows the view asks for (its top 10)
    kPcHubAroundMax = 5,        ///< the rows around the viewer's (two above, two below)
    kPcHubRecordNameMax = 24,   ///< a row's name and its NUL ("Deleted rider" is longer than a rider name)
    kPcHubRecordsMaxAgeMs = 60000   ///< a read is asked for again once its answer is this old (the API's max-age)
};
/** One board of GET /v1/records (9.2): its id, names and the track it is on. */
struct PcHubBoardInfo {
    char id[kPcHubBoardIdMax];  ///< "race-ara1"
    char name[48];              ///< "Snow Jam - Race", "Peak 2 Race"; round TO: "Snowdream (SSX Tricky) - Race"
    char title[28];             ///< the track's: "Snow Jam", "Peak 2"
    char eventName[20];         ///< "Race", "Big Air", "Backcountry", "Marathon Race"
    int location;               ///< SSX 3's location (0-16; round TO: 22, a Track Packs track)
    int type;                   ///< PcHubTrackType (the hub's track type; kPcHubTypePack for a Track Packs track's)
    int peak;                   ///< 1-3; round TO: a Track Packs track's, kPcHubRecordsPackPeak + its PcPack
    int pack;                   ///< round TO: -1 SSX 3's; else the board's PcPack (`game`: ssx, tricky)
    char engine[12];            ///< round TO: a Track Packs track's engine name ("" for SSX 3's)
    bool current;               ///< round TO: the track's current conversion (`current`; an older one's: false)
    bool time;                  ///< `kind` time_ms (lower is better: m:ss.cc); else score (higher)
    int entries;                ///< rows on it in the epoch
};
/** GET /v1/records: the boards in the hub's track order, and the epoch. */
struct PcHubBoards {
    bool known;
    char epoch[33];             ///< the epoch's id ("alpha")
    char epochLabel[33];        ///< its label for the player ("Alpha")
    int count;
    PcHubBoardInfo boards[kPcHubBoardsMax];
};
/** A board's row (9.3), or a best (9.4). Rows are shown as the API gives them; none is acted on. */
struct PcHubRecordRow {
    int rank;                   ///< 1 + the rows strictly better (ties share a rank)
    char name[kPcHubRecordNameMax];     ///< the rider name now; "Deleted rider"
    signed char character;      ///< the rider ridden, 0-9 (-1: not known)
    int value;                  ///< ms (a time board) or points
    bool you;                   ///< the viewer's row
    bool showoff;               ///< round LE: a Showoff's run (`format` showoff): the view's "1v1" tag
    signed char career;         ///< round K15: an online career's run (PcHubRunCareerKind; a hub with CTM)
};
/** Round K15: whose run it was: an open event's, a solo online career's, a co-op career's. */
enum PcHubRunCareerKind { kPcHubRunOpen = 0, kPcHubRunCareer, kPcHubRunCoop };
/** GET /v1/records/{board}?limit=10&around=me: its top 10, the rows around yours, and yours. */
struct PcHubBoard {
    char id[kPcHubBoardIdMax];
    int total;                  ///< rows on the board
    int count;                  ///< rows[] (the top, at most kPcHubBoardTop)
    PcHubRecordRow rows[kPcHubBoardTop];
    int aroundCount;            ///< around[] (none: you have no row there)
    PcHubRecordRow around[kPcHubAroundMax];
    bool hasYou;                ///< viewer_row given
    PcHubRecordRow you;
};
/** One of your bests (GET /v1/me/records). */
struct PcHubBest {
    char board[kPcHubBoardIdMax];
    int entries;                ///< the board's rows
    PcHubRecordRow row;         ///< your rank, value and character there
};
/** GET /v1/me/records: your best on every board you have a row on. */
struct PcHubBests {
    bool known;
    int count;
    PcHubBest bests[kPcHubBoardsMax];
};

/** Round R3: a profile's course row (`courses[]`: one per course and event). */
struct PcHubProfileCourse {
    char title[32];             ///< "Snow Jam"
    char event[16];             ///< the event's word ("race", "slopestyle", "bigair", "superpipe", "freeride" ...)
    char board[kPcHubBoardIdMax];   ///< its leaderboard ("": none)
    int location, pack;         ///< SSX 3's location (pack -1), or a Track Packs track's pack
    int races, finished, wins, podiums, minutes;
    int best;                   ///< the best on its board (-1: none): ms or points
    bool bestTime;              ///< ... a time
    int bestRank, bestEntries;  ///< ... its rank, of
};
/** Round R3: a profile's recent match (`recent[]`). */
struct PcHubProfileMatch {
    char title[32];             ///< the course
    char event[16];             ///< its event's word
    char format[10];            ///< "jam", "showoff" ("": a race's)
    char at[11];                ///< the date ("2026-12-16")
    bool ranked;                ///< rated (`ranked`: the ladder's word; round URC: any rated match)
    int ladder;                 ///< ... its PcHubLadder
    int place, humans, riders;  ///< place 0: none (Free Ride, did not finish)
    int value;                  ///< the time (ms) or score (-1: none)
    bool time;
    int rpChange, rpPlace, rpCatchUp;   ///< a rated match's RP change and its parts (kPcHubNoChange: none)
    int xp;                     ///< your XP from it (your own profile; -1: not shown)
    char runKey[40];            ///< the race's key (the last match's: PcHubLastRace has no key: the newest is it)
};
/** Round R3: a top record on a profile (`records.top[]`). */
struct PcHubProfileRecord {
    char board[kPcHubBoardIdMax];
    int rank, entries, value;
    bool time;
};
/** Round R3: a rider's profile (GET /v1/riders/{name}/profile; yours: GET /v1/me/profile; RANKED.md 6.2). */
struct PcHubProfile {
    bool known;
    bool you;                   ///< your own
    bool hidden;                ///< the stats are private (totals, courses, matches: not given)
    char name[kPcHubNameMax];
    char title[32];             ///< the title shown ("": none)
    char frame[kPcHubRewardIdMax];      ///< the frame's id ("plain", "powder" ...)
    int banner;
    PcHubWorn worn;             ///< round ACGAME: what it wears (`look`)
    PcHubAchievements ach;      ///< round ACGAME
    int mainCharacter;          ///< the most ridden character (-1: none)
    char memberSince[11];       ///< the date
    int level;
    int xp, intoLevel, levelXp; ///< your own: XP in all, into the level, the level's XP (others: 0)
    int nextLevel;              ///< your own: the next unlock's level (0: none)
    char nextUnlock[32];        ///< ... and its name ("Regular", "Ranked")
    bool ranksKnown;            ///< `ranked` given (null: a banned rider's)
    char season[24];            ///< the season's label ("Alpha")
    int seasonRiders[kPcHubLadders];    ///< placed riders on each ladder ("ranks among N riders" under 10)
    PcHubRank ranks[kPcHubLadders];
    bool statsKnown;            ///< the totals given (not hidden)
    int races, heats, finished, wins, podiums, rideMinutes, freeRideMinutes, courses;
    char favourite[48];         ///< the favourite course and event ("": none)
    int recordsTotal;           ///< boards with a record
    int recordCount;
    PcHubProfileRecord records[kPcHubProfileTop];
    int courseCount;
    PcHubProfileCourse courseList[kPcHubProfileCourses];
    int matchCount;
    PcHubProfileMatch matches[kPcHubProfileMatches];
    // your own only (`private`)
    int cooldownS;              ///< a ranked cooldown's seconds left at the answer (0: none)
    char cooldownWhy[16];       ///< its reason's word ("leave", "no_show")
    int ownedCount;
    PcHubOwned owned[kPcHubOwnedMax];   ///< round ACGAME: every kind (was the titles and the frames)
    bool prefHidden;            ///< "Hide my stats"
    PcHubWorn pref;             ///< what you chose ("": the level's title and frame; of the others nothing)
};

// ---- round S3: friends, presence, parties and invites (SOCIAL.md 6.6, 7.2; the views: pc/hub/hubsocial.cpp) ----

enum {
    kPcHubFriendsMax = 100,     ///< friends kept (SOCIAL.md 2.4's limit)
    kPcHubRequestsInMax = 50,   ///< requests waiting for you (2.4)
    kPcHubRequestsOutMax = 10,  ///< your pending requests (2.4)
    kPcHubInvitesMax = 8,       ///< invites held for you (2.4)
    kPcHubBlockedMax = 100,     ///< your blocks (2.4)
    kPcHubRecentMax = 20,       ///< Recent riders (2.1)
    kPcHubInviteIdLen = 8       ///< an invite's id (the lobby codes' alphabet)
};
/** A friend's presence state (`presence.state`; SOCIAL.md 3.1). */
enum PcHubPresenceState {
    kPcHubPresOffline = 0,
    kPcHubPresHub,              ///< online, in the hub (maybe in a party)
    kPcHubPresSearching,        ///< a Quick Match or ranked search
    kPcHubPresLobby,            ///< in a lobby
    kPcHubPresRacing            ///< in an event (its results included)
};
/** A friend's presence as you see it (`presence`): the state, the event and course, counts; your joinable. */
struct PcHubPresence {
    int state;                  ///< PcHubPresenceState
    char event[16];             ///< the event's key ("race", "slopestyle" ...; "": a ranked search)
    char format[10];            ///< "jam", "showoff" or ""
    char course[32];            ///< the course's name (a lobby's or a race's)
    int riders, of;             ///< how many riders (never who), of how many
    bool ranked;                ///< a ranked race
    int party;                  ///< their party's size (2 or more; 0: none)
    bool joinable;              ///< you can join their party or lobby now (your own view)
    char why[48];               ///< else why not, in 3.1's words ("": nothing to join)
    bool spectating;            ///< round SV2: racing as a spectator ("Spectating")
    int spectators;             ///< round SV2: their lobby's or event's spectators (0: none)
};
/** A friend (`friends[]`). */
struct PcHubFriend {
    char name[kPcHubNameMax];
    int level;
    char since[11];             ///< friends since (the date)
    bool inParty;               ///< in your party
    bool invited;               ///< an invite of yours to them is still good ("Invited")
    PcHubPresence presence;
};
/** A friend request (`requests_in[]` / `requests_out[]`). */
struct PcHubRequestRow {
    char name[kPcHubNameMax];
    int level;                  ///< (requests_in only)
    char at[11];                ///< the date it was sent
    bool quiet;                 ///< requests_in: a re-send within 24 h of a cancel (no toast)
};
enum PcHubInviteKind { kPcHubInviteParty = 0, kPcHubInviteLobby = 1 };
/** An invite held for you (`invites[]`). */
struct PcHubInvite {
    char id[kPcHubInviteIdLen + 1];
    int kind;                   ///< PcHubInviteKind
    char from[kPcHubNameMax];
    int expiresInMs;            ///< at the snapshot
    unsigned int expiresAt;     ///< the client's clock (PcHubNowMs) when it expires (stamped at the snapshot)
    int riders;                 ///< the party's or the lobby's riders
    char event[16], format[10], course[32];     ///< a lobby invite's
};
/** A rider you blocked (`blocked[]`). */
struct PcHubBlockedRow {
    char name[kPcHubNameMax];
    char at[11];
};
/** Who may send you friend requests (`prefs.requests`). */
enum PcHubRequestsFrom { kPcHubFromAnyone = 0, kPcHubFromFriendsOfFriends = 1, kPcHubFromNobody = 2 };
/** The social snapshot (GET /v1/friends, friends.updated; SOCIAL.md 7.2): kept in a latest-wins slot, never in the
 *  event ring (6.6). */
struct PcHubSocial {
    bool known;                 ///< a snapshot came since the sign-in
    int friendCount;
    PcHubFriend friends[kPcHubFriendsMax];
    int inCount;
    PcHubRequestRow in[kPcHubRequestsInMax];
    int outCount;
    PcHubRequestRow out[kPcHubRequestsOutMax];
    int inviteCount;
    PcHubInvite invites[kPcHubInvitesMax];      ///< newest first
    int blockedCount;
    PcHubBlockedRow blocked[kPcHubBlockedMax];
    int requestsFrom;           ///< PcHubRequestsFrom
    bool appearOffline;
    bool partyOpen;             ///< your party is open to your friends (the leader's switch)
    int limitFriends, limitOut;
};
/** A party member (`members[]`). */
struct PcHubPartyMember {
    char name[kPcHubNameMax];
    int level;
    PcHubRiders riders;         ///< their Riders list with its looks (the hero shot's)
    bool leader, you;
    bool away;                  ///< no event stream: "Reconnecting"
    char busy[16];              ///< "customizing" or ""
};
/** Your party (GET /v1/party, party.updated; SOCIAL.md 4, 7.2). */
struct PcHubParty {
    bool known;                 ///< an answer came since the sign-in
    bool in;                    ///< you are in a party (a party of one too: an invite of yours pending)
    char leader[kPcHubNameMax];
    bool open;                  ///< open to the leader's friends (else invite only)
    int state;                  ///< PcHubPresenceState: hub, searching, lobby, racing (the leader's)
    int count;
    PcHubPartyMember members[kPcHubSlots];
    char reason[kPcHubTextMax]; ///< why it last changed ("kaori_s joined the party"; "": nothing to say)
};
/** One of Recent riders (GET /v1/riders/recent). */
struct PcHubRecentRow {
    char name[kPcHubNameMax];
    int level;
    char lastRaced[11];         ///< the date ("": your lobby's member)
    char course[32];
    bool isFriend, sent, wantsYou, blocked;
};
/** Recent riders (2.1). */
struct PcHubRecent {
    bool known;
    int error;                  ///< the last answer's PcHubError (records off: the lobby's members only)
    int count;
    PcHubRecentRow rows[kPcHubRecentMax];
};

// ---- round RP3: replays (REPLAYS.md 5, 8, 13; HUB.md 61; the views: pc/hub/hubreplays.cpp) ----

enum {
    kPcHubReplayCodeLen = 8,    ///< a replay code's characters (the lobby codes' alphabet), shown ABCD-EFGH
    kPcHubReplaysMax = 20,      ///< recent matches and saved replays the hub lists (each)
    kPcHubReplayHashHex = 64    ///< a Track Packs course's content hash (BLAKE2b-256) in hex
};
/** Whether a replay plays on this build (the API's `plays`). */
enum PcHubReplayPlays { kPcHubPlaysUnknown = -1, kPcHubPlaysNo = 0, kPcHubPlaysYes = 1 };
/** One rider of a replay's match (`riders[]`): the hub's names today, never the file's (REPLAYS.md 4.3). */
struct PcHubReplayRider {
    int slot;
    char name[kPcHubRecordNameMax];     ///< today's name, "Deleted rider", an AI rider's character
    signed char character;      ///< 0-9 (-1: not known)
    bool ai, deleted, you, finished, dnf, autoRode;
    int place;                  ///< 0: none
    int value;                  ///< ms (a time event) or points (-1: none)
};
/** GET /v1/replays/{code}: the match, its riders, whether it plays on this build, the log's facts. */
struct PcHubReplay {
    bool known;
    char code[kPcHubReplayCodeLen + 1];
    PcHubTrack track;           ///< as race.results' (a Track Packs course: pack, engine)
    char trackHash[kPcHubReplayHashHex + 1];    ///< a Track Packs course's content hash ("": an SSX 3 course)
    char event[16];             ///< the event's key ("race", "slopestyle" ...)
    char eventName[24];         ///< and its name ("Race", "Big Air" ...)
    int format;                 ///< PcHubFormat
    int heats;
    char at[11];                ///< the date ("2026-12-17")
    bool time;                  ///< values are times (`kind` time_ms), else points
    int count;
    PcHubReplayRider riders[kPcHubSlots];       ///< by slot
    char build[kPcHubBuildMax]; ///< the build that made it
    int plays;                  ///< PcHubReplayPlays
    char changedIn[16];         ///< plays no: the version it changed in ("0.9.3")
    bool ready;                 ///< the log is in (false: the race server has not exited yet: "Preparing")
    int bytes;
    char sha256[65];            ///< the log's (its cache name)
    bool saved, canSave, kept;  ///< you saved it; you rode in it; a save keeps it past its expiry
};
/** A row of GET /v1/me/replays (`recent[]`, `saved[]`). */
struct PcHubReplayRow {
    char code[kPcHubReplayCodeLen + 1];
    PcHubTrack track;
    char event[16];
    char eventName[24];
    int format;
    int heats;
    char at[11];
    int place;                  ///< your place (0: none)
    int value;                  ///< your time (ms) or points (-1: none)
    bool time;
    int plays;                  ///< PcHubReplayPlays
    char changedIn[16];
    bool ready, saved, kept;
};
/** GET /v1/me/replays: your recent matches with a replay (newest first) and your saved replays (newest save first). */
struct PcHubReplays {
    bool known;
    int recentCount;
    PcHubReplayRow recent[kPcHubReplaysMax];
    int savedCount;
    PcHubReplayRow saved[kPcHubReplaysMax];
    int savedMax;               ///< the hub's cap (20)
};

/** An event (PcHubPoll). */
struct PcHubEvent {
    int type;                   ///< PcHubEventType
    int seq;                    ///< 1, 2, ... in arrival order
    int request;                ///< kPcHubReply: the request's id
    int kind;                   ///< kPcHubReply: the request's PcHubRequestKind
    int error;                  ///< PcHubError
    char text[kPcHubTextMax];   ///< a reply's or an error's words for the player
};

/** A request as the back end sees it. */
enum { kPcHubOrderMax = 2048 };  ///< round K6: a lodge order's body (JSON), at most
struct PcHubRequest {
    int id;
    int kind;                   ///< PcHubRequestKind
    PcHubRiders riders;         ///< riders, queue, create, join: the account's riders
    /** Round DS: each rank's career uber tricks (PcRaceOwnUbers; a rank all 0: the character's defaults), sent with
     *  the riders ("ubers"): every machine of an online race rides each human's own (the descriptor's ubers lines). */
    unsigned char ubers[kPcHubSlots][kPcHubUberGrabs];
    PcHubQueueRequest queue;
    PcHubLobbySettings settings;
    char code[kPcHubCodeLen + 1];
    int flag;                   ///< ready: 1 / 0
    int member;                 ///< kick: the member's account id
    int race;                   ///< rejoin: the race's id (PcHubMe::activeRace)
    char name[kPcHubNameMax];   ///< round H5: name check / set: the rider name
    char board[kPcHubBoardIdMax];   ///< round LB3: kPcHubReqBoard's board id
    char tracks[kPcHubInstalledMax];    ///< round TO: kPcHubReqTracks's list (PcHubInstalledTracks)
    int ranked;                 ///< round R3: kPcHubReqQueue: 1 + PcHubLadder for a ranked search (0: Quick Match);
                                ///< name: a duo's partner ("": alone)
    int search;                 ///< round MM: kPcHubReqQueue: 1 queue's casual picks, 2 its ranked picks (`picks`;
                                ///< 0: the old single search)
    int rewardKind;             ///< round ACGAME: kPcHubReqProfilePrefs: the kind to change (-1: none) ...
    char rewardId[kPcHubRewardIdMax];   ///< ... and what to wear ("": the default, or nothing)
    int achCount;               ///< kPcHubReqProfilePrefs: the achievements to show (-1: kept); kPcHubReqAchSeen's
    PcHubAchItem ach[kPcHubAchNewsMax];
    char invite[kPcHubInviteIdLen + 1];     ///< round S3: kPcHubReqInviteAccept / Decline: the invite's id
    int prefs[3];               ///< round S3: kPcHubReqSocialPrefs: requests (PcHubRequestsFrom), appear_offline,
                                ///< party_open (-1: kept)
    char replay[12];            ///< round RP3: the kPcHubReqReplay* calls' code (8 characters, capitals)
    char career[65];            ///< round K5: kPcHubReqCareerFile's career hash (64 hex digits)
    char order[kPcHubOrderMax]; ///< round K6: kPcHubReqCtmOrder's body (pc/hub/hublodge.cpp's JSON)
    char file[512];             ///< round RP3: kPcHubReqReplayLog: the file the log goes to (UTF-8)
};

// ---- round K5: online Conquer the Mountain (HUB.md 73, 74; the screens and the hand-offs: pc/hub/hubctm.cpp) ----

/** Round K19: the medals a rider has won in the online career, repeats included: [kind][medal]: Race, Freestyle,
 *  Rivals, Peak runs by platinum, gold, silver, bronze. */
enum { kPcHubMedalKinds = 4, kPcHubMedals = 4 };
struct PcHubMedalsWon {
    int n[kPcHubMedalKinds][kPcHubMedals];
};

/** Round COLODGE: where a rider is in the lodge both share (the hub's names, kPcHubLodgeMenuNames' order). */
enum PcHubLodgeMenu {
    kPcHubLodgeMain = 0,
    kPcHubLodgeEquip,
    kPcHubLodgeBuy,
    kPcHubLodgeAttributes,
    kPcHubLodgeDetails,
    kPcHubLodgeRiders,          ///< the page of both riders
    kPcHubLodgeMenus
};
/** Round COLODGE: a co-op session's lodge as the hub has it: this player [0] and the partner [1]. */
struct PcHubCtmLodge {
    bool on;
    int menu[2];                ///< PcHubLodgeMenu (-1: not said yet)
    bool ready[2];
    bool partnerHere;           ///< the partner's game answers
    char from[2][65];           ///< the careers as they came in (what is new since)
    char partnerCareer[65];     ///< the partner's as stored now
};

/** GET /v1/me/career: the online career (one per account; its records come with the career file, by hash). */
struct PcHubCareer {
    bool known;                 ///< answered at least once
    bool has;                   ///< a career exists (null before the first session)
    int seq;                    ///< its commits
    char hash[65];              ///< its hash (the career file's name)
    int rider;                  ///< round K15: the character it last rode (-1: none yet): the page starts on it
    int completion;             ///< its completion in tenths of a percent (-1: not known; round K18: the account's)
    bool making;                ///< round K7: the hub makes the career (POST /v1/me/career)
    int equipId;                ///< round K7: the last equip order (Customize; 0: none)
    int equipState;             ///< PcHubCtmOrderState
    char equipWhy[160];         ///< a refused equip order's reason (the shop job's)
    bool wonKnown;              ///< round K19: the service counts the medals won (its `medals_won`)
    PcHubMedalsWon won[kPcHubCharacters];   ///< ... each rider's
};
/** A CTM session's states (GET /v1/career/session's `state`). */
enum PcHubCtmState {
    kPcHubCtmNone = 0,          ///< no session
    kPcHubCtmWaiting,           ///< waiting for a CTM server port
    kPcHubCtmStarting,          ///< the new career job (the first session)
    kPcHubCtmRunning,           ///< a segment's server is up (or starting)
    kPcHubCtmEnding,            ///< the player's end: the segment's end commit first
    kPcHubCtmParked,            ///< no segment until Continue (why says why)
    kPcHubCtmEnded              ///< over (the career stays as stored)
};
/** A CTM segment's kinds. */
enum PcHubCtmKind { kPcHubCtmWorld = 0, kPcHubCtmEvent = 1 };
/** The player's CTM session (GET /v1/career/session; career.segment, career.session). */
struct PcHubCtm {
    bool known;
    int id;                     ///< the session's id (0: none)
    int state;                  ///< PcHubCtmState
    int character;              ///< the rider (0-9)
    char career[65];            ///< the career's hash as stored
    int segments;               ///< segments started
    // its segment
    int number;                 ///< 1, 2, ... (0: none yet)
    int joins;                  ///< round LODGE1: this member's own returns into it so far (the running segment only)
    int kind;                   ///< PcHubCtmKind
    int event;                  ///< round K15: an event segment's game event when a backcountry's (4-11), else 0
    int location, start;        ///< where it rides (start -1: the game's; -2: a course's bottom)
    bool live;                  ///< the segment's server listens: server, slot, token below
    char segCareer[65];         ///< the career the segment started from (its descriptor's; co-op: slot 0's)
    char segCareer2[65];        ///< round K9: a co-op segment's slot 1 career (its "careers"; "" solo): both loaded
    char server[32];
    int slot;
    int wireId;                 ///< the segment's race id on the wire (the token's)
    int tokenBytes;
    unsigned char token[kPcHubTokenBytes];  ///< the connect token (secret: never logged)
    char boundary[16];          ///< how it ended ("transport", "event", "quit", ...; "" while it runs)
    int boundaryLocation;
    char result[100];           ///< an event's outcome (the server's "event over" line)
    // parked
    int nextKind, nextEvent, nextLocation, nextStart;
    char why[100];
    char note[40];              ///< round K15: why it is parked, for the player ("Connection lost"; "": none)
    // round K6: parked at a station (the world scripts' UserSelect: 4 a lodge's door, 3 a station's DJ; HUB.md 75)
    int stationLocation;        ///< -1: not at a station
    int stationArg;
    char stationFrom[65];       ///< round COLODGE: in a lodge the partner rode on from: the career it came in with
    int orderId;                ///< the lodge's last order (0: none)
    int orderState;             ///< PcHubCtmOrderState
    char orderWhy[160];         ///< a refused order's reason (the shop job's)
    // round K12: a co-op session (its `coop`): the partner, and who is away (dropped, lodge, joining; "": riding)
    char partner[kPcHubNameMax];
    int coopSlot;               ///< round COOPLOAD: this player's slot in it (0 the host)
    int partnerCharacter;       ///< ... and the partner's rider (-1: not said)
    char away[12];              ///< this player away (its view: parked; Continue rejoins)
    char partnerAway[12];
    int partnerReady;           ///< round COSCREEN: the partner is done with this segment's results (0: none)
    int runs;                   ///< round CTMDROP1: the segment that runs now, away or not (0: none; -1: not said)
    PcHubCtmLodge lodge;        ///< round COLODGE: both riders are in the lodge (parked at its station)
};
/** Round K6: a lodge order's states (the session's `order`). */
enum PcHubCtmOrderState { kPcHubCtmOrderNone = 0, kPcHubCtmOrderRunning, kPcHubCtmOrderDone, kPcHubCtmOrderRefused };

/** Where a back end puts what it has for the client (main thread, during pump). */
struct PcHubSink {
    virtual ~PcHubSink() {}
    /** A request finished: @p error a PcHubError, @p text the player's words (may be 0). */
    virtual void reply(const PcHubRequest& req, int error, const char* text) = 0;
    virtual void status(const PcHubStatus& s) = 0;
    virtual void me(const PcHubMe& m) = 0;
    virtual void queue(const PcHubQueue& q) = 0;
    virtual void match(const PcHubMatch& m) = 0;
    virtual void race(const PcHubRace& r) = 0;
    virtual void lobby(const PcHubLobby& l) = 0;
    /** The lobby is gone for you: @p type kPcHubLobbyClosed, kPcHubLobbyKicked or (round S3) kPcHubLobbyLeft, @p why
     *  the words. */
    virtual void lobbyGone(int type, const char* why) = 0;
    /** race.results (round H2). */
    virtual void results(const PcHubLastRace& r) = 0;
    /** vote.updated / vote.closed (round H2); @p yesIds the accounts voting yes (the quick match's riders' again). */
    virtual void vote(const PcHubVote& v, const int* yesIds, int yesCount) = 0;
    /** Round H5: the sign-in changed (the model's PcHubAuth; the client stamps expiresAt). */
    virtual void auth(const PcHubAuth& a) = 0;
    /** Round LB3: GET /v1/records answered (before the request's reply; a 304 sends no boards, only the reply). */
    virtual void boards(const PcHubBoards& b) = 0;
    /** Round LB3: GET /v1/records/{board} answered (before the request's reply). */
    virtual void board(const PcHubBoard& b) = 0;
    /** Round LB3: GET /v1/me/records answered (before the request's reply). */
    virtual void bests(const PcHubBests& b) = 0;
    /** Round R3: a profile answered (before the request's reply). */
    virtual void profile(const PcHubProfile& p) = 0;
    /** Round ACGAME: achievements.new: steps earned and not told yet (pc/hub/achnews.cpp tells them). */
    virtual void achNews(const PcHubAchNews& n) { (void)n; }
    /** Round S3: the social snapshot (latest wins: only the newest is passed on). */
    virtual void social(const PcHubSocial& s) = 0;
    /** Round S3: your party (@p p.in false: none), with the reason it changed. */
    virtual void party(const PcHubParty& p) = 0;
    /** Round S3: Recent riders answered (before the request's reply). */
    virtual void recent(const PcHubRecent& r) = 0;
    /** Round RP3: a replay's info answered (GET, or a save's answer), before the request's reply. */
    virtual void replay(const PcHubReplay& r) = 0;
    /** Round RP3: GET /v1/me/replays answered (before the request's reply). */
    virtual void replays(const PcHubReplays& r) = 0;
    /** Round TV2: match.vote (@p kind kPcHubMatchVoted; a vote call's answer too) or match.decided
     *  (kPcHubMatchDecided): the match's vote as it stands. Round VC: one ballot once (the call's answer and the hub's
     *  match.vote carry the same: the Http back end hands on one), an answer that decided the vote as match.decided. */
    virtual void matchVote(const PcHubMatch& m, int kind) = 0;
    /** Round TV2: match.cancelled {match_id, reason}: the vote @p matchId closed without an event (@p why). */
    virtual void matchCancelled(int matchId, const char* why) = 0;
    /** Round K5: GET /v1/me/career answered (before the request's reply). */
    virtual void career(const PcHubCareer& c) = 0;
    /** Round K7: career.order (an equip order's state changed, or the career was made): ask for the career again. */
    virtual void careerOrder() {}
    /** Round K12: career.invite {from}: the party's other rider asks to ride the career together. */
    virtual void careerInvite(const char* from) { (void)from; }
    /** Round K5: career.segment / career.session, or a session call's answer (before the request's reply). */
    virtual void ctm(const PcHubCtm& s) = 0;
};

/** A back end: the Fake (in process) or the Http one (round H2). */
struct PcHubBackend {
    virtual ~PcHubBackend() {}
    /** Its name in the log and the settings ("fake"). */
    virtual const char* name() const = 0;
    /** Takes a request; never blocks (an Http back end queues it for its worker thread). */
    virtual void send(const PcHubRequest& req) = 0;
    /** Round ACLIVE: the steps earned in the ride under way, once, without a pump (any frame). @return whether any */
    virtual bool achRide(PcHubAchNews* out) { (void)out; return false; }
    /** Advances to @p nowMs (the client's clock) and gives @p out what is due. Main thread, once a frame. */
    virtual void pump(unsigned int nowMs, PcHubSink& out) = 0;
    /**
     * Round H5: the sign-in's state when the client starts, before any call (whether a sign-in is stored): the hub's
     * entry opens the sign-in screen at once when there is none. The default: signed in (the Fake).
     */
    virtual void startAuth(PcHubAuth* a)
    {
        a->state = kPcHubAuthSignedIn;
        a->dev = true;
    }
};

/** The Fake back end (pc/hub/hubfake.cpp), scripted by @p script (the setting online_fake). */
PcHubBackend* PcHubNewFake(const char* script);
/**
 * The Http back end (pc/hub/hubhttp.cpp): the service at @p address ("ip:port", plain HTTP: loopback only until the
 * real service, N4), signed in as @p name (the rider name stand-in until H5's sign-in; "" lets the service pick).
 */
PcHubBackend* PcHubNewHttp(const char* address, const char* name);

// ---- the client ----

/** 1 when the setting `online` is on (classic = 1: off): the main menu's Online row and the hub. */
int PcHubEnabled(void);
/** Advances the back end and moves what is due into the model and the event queue. Once a frame (the pages). */
void PcHubUpdate(void);
/** Round K16: moves what is due into the model and the event queue, nothing else (during a race, whose link is lost:
 *  PcHubRaceGone). */
void PcHubListen(void);
/** The next event, or 0 when none is waiting (@p ev filled). */
int PcHubPoll(PcHubEvent* ev);
/** Drops every waiting event (a page that opens starts from the model). */
void PcHubFlush(void);
/** The client's clock in ms: the game's frames at 59.94 Hz (PlatInputFrame), the same in real time and lockstep. */
unsigned int PcHubNowMs(void);

// Requests: each returns its request id (> 0); the reply is a kPcHubReply event with that id.
int PcHubRequestStatus(void);
int PcHubRequestMe(void);
int PcHubQueueStart(const PcHubQueueRequest& q);
int PcHubQueueCancel(void);
/** Round HUI (fork issue #83): the AI riders rule starts at the track's default (PcHubRulesAiDefault). */
int PcHubLobbyCreate(const PcHubLobbySettings& s);
int PcHubLobbyJoin(const char* code);
int PcHubLobbyLeave(void);
int PcHubLobbyReady(bool ready);
int PcHubLobbySetSettings(const PcHubLobbySettings& s);
int PcHubLobbyKick(int member);
/**
 * Round SV2 (SPECTATORS.md 4.2): @p on spectate (or ride again): yourself (@p member 0), or the host's move of any
 * member (kPcHubReqLobbySpectate). Spectators sit outside the rider places; the switch loses the ready.
 */
int PcHubLobbySpectate(int member, bool on);
/** Round SV2: your place in the lobby became @p spectating (or riding): true when your own switch asked for it (else
 *  a join, the host's move: the lobby's toast); the switch under way is settled either way. */
bool PcHubSpectateAsked(bool spectating);
/** Round SV2: 1 when the hub has lobby spectators (its status `features`) and this lobby takes them (a private one). */
int PcHubSpectateOn(void);
int PcHubLobbyStart(void);
/** Round OL1b: the host ends the match under way: the race ends for everyone, back to the lobby (kPcHubReqLobbyEnd). */
int PcHubLobbyEnd(void);
/** Quick Match's Race Again vote: yes or no (kPcHubReqVote). */
int PcHubRaceAgain(bool yes);
// ---- round TV2: matchmaking's track vote and the match lobby (HUB.md 63, 65; the screens: pc/hub/hublobby.cpp) ----
/** Your vote on the match's ballot: card @p option (changeable until the end; kPcHubReqMatchVote). */
int PcHubMatchVote(int option);
/** Out of the match's vote (Back on it: no penalty; kPcHubReqMatchLeave); a match lobby's vote leaves the lobby too. */
int PcHubMatchLeave(void);
/** The match lobby's screen opened after its event (kPcHubReqLobbyBack): sent once per event (later calls: 0). */
int PcHubLobbyBack(void);
/**
 * Round ML (TRACKVOTE.md 14): a watch of the match's replay from the match lobby starts (@p watching: back
 * {watching: true}; the hub counts you as still on the results and clears your Go again) or ended with the lobby
 * screen up again (back {watching: false}). Sent only when it changes your place (the lobby open). @return the request
 */
int PcHubLobbyWatch(bool watching);
/** The match lobby's Go again (@p yes) or Leave (kPcHubReqLobbyAgain); Leave takes you out of the lobby at once. */
int PcHubLobbyAgain(bool yes);
/** 1 in a match lobby (lobby.updated's `matchmade`). */
int PcHubInMatchLobby(void);
/**
 * Round TV2: the late rider's note (HUB.md 63.4): your match lobby went on without you while you were still on the
 * results. Round ML: its words, the hub's ("Your group started the next event.", or "Your match lobby closed." when no
 * next event started), into @p text (@p size bytes). @return 1 once (then cleared) when it waits, else 0
 */
int PcHubTakeLateNote(char* text, int size);
/** Rejoin Race (round H3): the service sends the race's race.ready again; the hand-off follows (kPcHubReqRejoin).
 *  Round SV2: a spectator's Watch again (its spectator token again). */
int PcHubRejoin(void);
/** Round SV2: 1 while the hand-off's event is watched as a lobby spectator (race.ready's `spectate`). */
int PcHubSpectating(void);
/** Round H6: why a race hand-off ended (PcHubTakeRaceFailure). */
enum PcHubRaceFailure {
    kPcHubFailNone = 0,
    kPcHubFailConnect,          ///< the race server did not answer, or pc/net refused (H3): AUTO rides on
    kPcHubFailCalledOff,        ///< the service called the race off first (nobody joined in time)
    kPcHubFailNotRun,           ///< the race's server never started
    kPcHubFailOver,             ///< the race ended first (a late rejoin)
    kPcHubFailLost,             ///< round N10: the race server went silent mid-race (or in its load): back to the hub
    kPcHubFailCrashed,          ///< round N10: the race server crashed (the service's race.results says so)
    kPcHubFailEnded,            ///< round OL1b: the host ended the match: back in the lobby (a toast, no error)
};

/**
 * Round H3: the newest race hand-off failure, once: @return its PcHubRaceFailure with the reason in @p why (the error
 * popup), else 0. Round H6: a race.results for the race being handed off ends the hand-off with its outcome.
 */
int PcHubTakeRaceFailure(char* why, int size);
/** Round SV2: 1 when the last hand-off failure was a spectator's (its popup's words: no AUTO). */
int PcHubRaceFailSpectating(void);
/**
 * Round H6: the error popup for a hand-off failure (PcHubTakeRaceFailure's @p kind and @p why): its title and body.
 * A race the service ended first (called off, never started, over) has its own words; a connect failure is "Could not
 * reach the race server", @p rejoin choosing the body's advice (the hub's Rejoin Race tile, or Rejoin Race on the hub).
 * Round SJ: a race that never started says why when the service's results gave a reason (PcHubLastRace::reason).
 */
void PcHubRaceFailureText(int kind, const char* why, bool rejoin, char* title, int titleSize, char* body,
                          int bodySize);
/**
 * Round H6: back from a race (hub_return): the Quick Match search that found it is over, so a queue still "found"
 * goes back to idle (the service sends no queue.status after match.found; the hub's Quick Match tile read
 * "Searching ... Starting..." after every quick match race).
 */
void PcHubSearchOver(void);
/** Round H6: the last race's standings are worth showing (results in, with riders: not a called-off race). */
bool PcHubLastRaceShown(void);

// The model (the last state the service sent).
const PcHubStatus& PcHubGetStatus(void);
const PcHubMe& PcHubGetMe(void);
const PcHubQueue& PcHubGetQueue(void);
const PcHubLobby& PcHubGetLobby(void);
const PcHubMatch& PcHubGetMatch(void);
const PcHubRace& PcHubGetRace(void);
const PcHubLastRace& PcHubGetLastRace(void);
const PcHubVote& PcHubGetVote(void);
/** 1 from a race.ready with a token until the front end is back from that race (pc/hub/hubrace.cpp), else 0. */
int PcHubRacing(void);
/** You in the lobby, or 0. */
const PcHubMember* PcHubLobbyYou(void);

// ---- round H5: sign-in and the rider name ----

/** The sign-in's state. */
const PcHubAuth& PcHubGetAuth(void);
/**
 * Asks the service for a code to confirm on the web page (@p provider: PcHubProvider). Round AV3: when the launcher
 * holds the sign-in (PcHubAuth::launcher; always in a release), asks the launcher for it again instead (Try again).
 * @return the request id
 */
int PcHubSignIn(int provider);
/** Drops the waiting code: the player cancelled it (the sign-in screen's step 1 again). */
void PcHubSignInCancel(void);
/** Opens the code's web page in the system browser (Windows; never in hidden runs). @return 1 when it was asked */
int PcHubOpenSignInPage(void);
/** Asks whether @p name is free and allowed (kPcHubReply: kPcHubOk, kPcHubNameTaken, kPcHubNameInvalid). */
int PcHubCheckName(const char* name);
/** Sets the account's rider name (kPcHubReply; PcHubMe and the sign-in follow). */
int PcHubSetName(const char* name);
/** Signs out: the service revokes the sign-in and this PC forgets it. */
int PcHubSignOut(void);
/**
 * The rider name's rules as the client can check them (3-12 characters: letters, digits, - and _, a letter or digit
 * first). @return 1 when @p name keeps them, else 0 with the rule in @p why (@p size bytes; may be 0)
 */
int PcHubNameValid(const char* name, char* why, int size);

// ---- round H4: looks (pc/hub/hubscene.cpp) ----
/**
 * The look of @p character in the career profile (profile 0, the gear Customize edits): the bolts it shows, as
 * PcHubLook::items (bolt id + 1, 0-terminated, at most kPcHubLookItems). @return how many
 */
int PcHubLookOf(int character, unsigned short* items);
/** Fills every rank of @p r with its character's career look (PcHubLookOf): what the service is sent. */
void PcHubLooksFill(PcHubRiders* r);
/** Round DS: each rank's career uber tricks (PcRaceOwnUbers) into @p out, in @p r's rank order. */
void PcHubUbersFill(const PcHubRiders* r, unsigned char out[kPcHubSlots][kPcHubUberGrabs]);
/**
 * Round N8: builds look @p items (PcHubLook::items) on character record @p record (a cBECharProfileDB with its bolt
 * map) of @p profile and @p character, as the lobby builds a member's: the character's starting bolts
 * (cBECharProfileDB::buildBoltList), then each item shown by the equip screen's rule and only with every texture file
 * on the disc (an item refused, or another character's, is skipped). Round N9 (docs/online/SESSION.md section 24):
 * an item stays only when the outfit as a race loads it fits a rider (the equip screen's points limit, the rider's
 * 52 worn parts and 40 files), and the record is left as the race's load leaves it (the equip screen's flag 4 and the
 * load's refresh: its pairs, bolt 4), so the lobby shows what the race wears. The scene's look profiles (yours too)
 * and an online race's riders (pc/net/race.cpp, the descriptor's looks) take it. @p firstRefused: the first refused
 * bolt id, or -1. @return the items refused
 */
int PcHubLookBuild(void* record, int profile, int character, const unsigned short* items, int* firstRefused);
/**
 * Round N9, a test (SSX3_NET_LOOK_SWEEP): the largest look of @p character on @p record (of @p profile): its starting
 * bolts, then each of the character's bolts shown by PcHubLookBuild's rule, in the bolt database's order (@p mode bit
 * 0 clear) or the reverse (set); with bit 1 the rule alone (no budget), with bit 2 the points limit alone (what the
 * parts and files guards prevent). Fills @p items (the look's ids, PcHubLook::items) and @p parts (the parts a race
 * rider would wear). @return how many items
 */
int PcHubLookLargest(void* record, int profile, int character, int mode, unsigned short* items, int* parts);
/** Round N8: the hash the scene logs a look by ("look H": FNV-1a of @p items, PcHubLook::items, and @p character). */
unsigned int PcHubLookHash(const unsigned short* items, int character);
/**
 * Round N8: the bolts character record @p record shows (flag 0x10), as an FNV-1a of their ids in the record's order,
 * and how many (@p count, may be 0): the lobby's and the race's log lines compare them.
 */
unsigned int PcHubLookShown(const void* record, int* count);
/**
 * Tests (SSX3_HUB_TEST outfit:SEED, rawoutfit:SEED): random gear on the Riders list's characters in profile 0, each
 * item by the equip rule (cBEBoltInterface::trySetBoltVisible); with @p whole, a change whose texture file the disc
 * does not have is undone (HUB.md 17.5). rawoutfit keeps those: a broken look for the receivers' checks.
 * @return changes
 */
int PcHubTestOutfit(int seed, bool whole);

// ---- the Riders list and the player's choices (pc/hub.txt) ----

/** The account's ranked riders (loaded from the PC save once; the default list when there is none). */
const PcHubRiders& PcHubGetRiders(void);
/** Sets and saves the ranked riders (they must be six distinct characters), and sends them to the service. */
void PcHubSetRiders(const PcHubRiders& r);
/** The default Riders list: character select's first six (Zoe, Moby, Psymon, Griff, Viggo, Elise). */
void PcHubDefaultRiders(PcHubRiders* r);
/** 1 when @p r holds six distinct characters 0-9. */
int PcHubRidersValid(const PcHubRiders& r);
/** The last quick match choices, and the lobby settings Create Lobby starts from. */
const PcHubQueueRequest& PcHubGetQueueChoices(void);
void PcHubSetQueueChoices(const PcHubQueueRequest& q);
const PcHubLobbySettings& PcHubGetLobbyChoices(void);
void PcHubSetLobbyChoices(const PcHubLobbySettings& s);
/**
 * Round HUI (fork issue #83): the AI riders rule of the host's lobby on track @p t: the host's own choice in this lobby
 * (PcHubLobbySetAiChoice), else the track's default (PcHubRulesAiDefault): a new track follows the event until the
 * host picks. Not carried into the next lobby; a host who takes the lobby over has made no choice yet.
 */
int PcHubLobbyAi(const PcHubTrack& t);
/** Round HUI: the host set the AI riders rule to @p ai in the lobby they are in (the Rules sheet's row). */
void PcHubLobbySetAiChoice(int ai);

// ---- shared rules ----

/**
 * The priority rule (HUB.md section 12.2), the Fake's copy of the service's (tools/online/ssx3hub/lobbies.py assign and
 * lobby_picks): the humans of a race, in the rule's order (PcHubMember::order ascending, then the account id), each
 * take the highest-ranked character of their Riders list that no one before them took. Six distinct ranks against at
 * most five riders ahead means everyone gets one of their six. A lobby member not ready yet (order 0; fork issue
 * #54) gets the character they would take by readying now: the highest-ranked one no ready member took (two may show
 * the same one: the first to ready takes it). AI slots are left to the game, which picks AI riders from the
 * characters left at the load (RACE.md section 2). Fills @p m[i].assigned for the humans (id > 0) of
 * @p m[0 .. @p n - 1]. The pages show the service's `assigned` (a real service's, or the Fake's from here; a
 * service before round PT sent none: the lobby's pages apply this rule then).
 */
void PcHubAssign(PcHubMember* m, int n);
/** A character's name ("Zoe"), or "?" for an id out of range. */
const char* PcHubCharacterName(int character);
/** Character select's order of the ten characters: index -> character id. */
int PcHubCharacterAt(int index);
/** An error kind's words for the player. */
const char* PcHubErrorText(int error);
/**
 * Round VS: Update needed's words, into @p out: "You have ALPHA 0.2.0 (579dd0a6); the server needs ALPHA 0.3.0
 * (1234abcd)." (both as the corner's label shows them: host/plat/hostlog.h HostBuildLabelOf), @p need the build id
 * the service named ("" or 0: "a newer version"). @return @p out
 */
char* PcHubUpdateText(const char* need, char* out, int size);

// ---- round OL1b: the rules (pc/hub/hubrules.cpp; HUB.md section 25) ----

/**
 * The event of track @p t: an SSX 3 track's from the track table (round TB: its row's type and the track's mode:
 * PcPackMode race, free ride, else the type's trick event; a location with no row: 0-4 a race, 5-7 Slopestyle, 8-10
 * Big Air, 11-13 Super Pipe, 14-21 Free Ride), a Track Packs track's by its mode. @return PcHubEventKind
 */
int PcHubTrackEvent(const PcHubTrack& t);
/** The event's name for the player: "Race", "Slopestyle", "Big Air", "Super Pipe", "Free Ride". */
const char* PcHubEventName(int event);
/**
 * Round HL2: the service's key of PcHubEventKind @p event ("race", "slopestyle", "bigair", "superpipe", "freeride"):
 * the lobby settings' `event`, which the service checks against the course (HUB.md section 31).
 */
const char* PcHubEventKey(int event);
/** Round MR (fork issue #24): 1 for a Marathon run's events (one run down the peak: one heat), else 0. */
int PcHubEventMarathon(int event);
/** 1 for a trick event (Slopestyle, Big Air, Super Pipe: they have a format). */
int PcHubEventTrick(int event);
/** The format's name for the player ("Jam", "Showoff"; "" for none). */
const char* PcHubFormatName(int format);
/**
 * Round MF (fork issue #104): event @p event's label with its course type and mode, where the event's name alone
 * would leave one out: "Race" on a race course, "Backcountry  -  Race" with @p backcountry (a race at 14-16),
 * "Marathon  -  Race"; a trick event its course type and @p format ("Backcountry  -  Jam", "Big Air  -  Showoff",
 * "Slopestyle  -  Jam", "Marathon  -  Showoff"; Jam when none); "Free Ride". Into @p buf. @return buf
 */
const char* PcHubEventLabel(int event, int format, int backcountry, char* buf, int size);
/**
 * Round BC1: whether track @p t is a backcountry course: Happiness, Ruthless or The Throne (locations 14-16), or an
 * imported course of that kind (both games' Untracked: pc/tracks/packs.h PcPacksCourseKind).
 */
int PcHubBackcountry(const PcHubTrack& t);
/** Round MF: PcHubEventLabel of track @p t (its event; the race of a backcountry course says so: PcHubBackcountry). */
const char* PcHubTrackLabel(const PcHubTrack& t, int format, char* buf, int size);
/**
 * Fills @p r with @p event's defaults in @p format (Quick Match's, and a new lobby's): a race 1 heat, points per
 * place, contact on, AI riders in the open slots; Slopestyle 1 heat; Big Air and Super Pipe 2 heats, the best counts;
 * Jam contact off (always: ghosts), Showoff on; Free Ride the location's first start point, 10 minutes, finish zones
 * on.
 */
void PcHubRulesDefault(PcHubRules* r, int event, int format);
/** Keeps @p r within what @p event (at SSX 3 location @p location, for Free Ride's start points) takes. */
void PcHubRulesFit(PcHubRules* r, int event, int location);
/** How the heats add up, for the player ("Best heat", "Total of the heats"; "Points per place", "Total time"). */
const char* PcHubScoreName(const PcHubRules& r, int event);
/** The timer's words ("10 min", "No limit") in @p buf. @return buf */
const char* PcHubTimerName(int seconds, char* buf, int size);
/** The timer's choice @p step (-1 / +1) from @p seconds: 5, 10, 15, 30 min, no limit. @return seconds */
int PcHubTimerStep(int seconds, int step);
/** Location @p location's start points (0: none known), and point @p point's name for the player. */
int PcHubStartPoints(int location);
const char* PcHubStartName(int location, int point);
/** Round OF2: the start point @p step (+1 / -1) from @p point in the sheet's order (top down); -1 when none. */
int PcHubStartStep(int location, int point, int step);
/**
 * Round PM: 1 when @p event takes AI riders in its open slots (a race; not a trick event, Free Ride or a Marathon run:
 * the service's rule, D1), so its rules have the AI riders row.
 */
int PcHubEventTakesAi(int event);
/**
 * Round HUI (fork issue #83): the AI riders rule's default on track @p t: on for a race on a course, off for the
 * backcountry's Race (Happiness, Ruthless, The Throne: a 1v1 in the 2003 game) and for every event that takes none.
 */
int PcHubRulesAiDefault(const PcHubTrack& t);
/** Round PM: 1 when the rules have a contact choice: races and Showoff (a Jam's riders are always ghosts). */
int PcHubRulesHaveContact(const PcHubRules& r, int event);
/** The race card's two lines of the rules ("2 heats  -  Best heat", "2-6 riders  -  ghosts"). @return 2 */
int PcHubRulesText(const PcHubRules& r, int event, int location, char* line1, int size1, char* line2, int size2);
/** The descriptor's lines of the rules, one line for the log ("format jam; heats 2; heat_score best; contact 0"). */
int PcHubRulesLines(const PcHubRules& r, int event, char* buf, int size);

// ---- round TB: the track table (pc/hub/hubtracks.cpp; HUB.md section 37) ----

/** The track table's rows (in the browser's order: by type, then peak). */
int PcHubCourseCount(void);
/** Row @p i, or 0 past the end. */
const PcHubCourse* PcHubCourseAt(int i);
/**
 * The row of SSX 3 track @p t: its location and type (a track with no row of its type, as an older service's: the
 * location's first row). @return the row's index, or -1 (a Track Packs track; a location the lobby does not offer)
 */
int PcHubCourseIndex(const PcHubTrack& t);
/** The name of SSX 3 track @p t for the pages: its row's title, else the game's location name. */
const char* PcHubCourseTitle(const PcHubTrack& t);
/** The type's name ("Race", "Slopestyle", "Big Air", "Super Pipe", "Backcountry", "Marathon"). */
const char* PcHubTypeName(int type);
/**
 * Round BC1: the type whose events Track Packs course @p engine runs (its row's in the track table): Backcountry, Big
 * Air (pc/tracks/packs.h PcPacksCourseKind) or Track Packs (a race course: Race, Slopestyle, Free Ride).
 */
int PcHubPackType(const char* engine);
/** The type's key on the wire ("race", "slopestyle", "bigair", "superpipe", "backcountry", "marathon"). */
const char* PcHubTypeKey(int type);
/** The type of key @p key (PcHubTypeKey's), or -1. */
int PcHubTypeOfKey(const char* key);
/** The mode's name ("Race", "Jam", "Showoff", "Free Ride"). */
const char* PcHubModeName(int mode);
/** The mode's key ("race", "jam", "showoff", "freeride": the tests' `mode=`, the logs). */
const char* PcHubModeKey(int mode);
/**
 * Row @p row's default mode: its type's (Race; Jam on the trick courses; Free Ride on the backcountry, the game's own
 * event there) when the row offers it, else its first. @return PcHubMode, or -1 (no such row, or no modes)
 */
int PcHubCourseDefaultMode(int row);
/** The event (PcHubEventKind) mode @p mode runs on a track of type @p type, or -1 when the type has no such mode. */
int PcHubModeEvent(int type, int mode);
/**
 * The mode a lobby plays: the event of track @p t with rules @p r (Free Ride; a trick event's Jam or Showoff by its
 * format; else Race). @return PcHubMode
 */
int PcHubLobbyMode(const PcHubTrack& t, const PcHubRules& r);
/** The track of row @p row in mode @p mode into @p t (location, type, the event's PcPackMode, title). */
void PcHubCourseTrack(int row, int mode, PcHubTrack* t);
/**
 * Round TO (alpha A7): the hub's Track Packs tracks, rows past the SSX 3 table's (the model sets them from GET
 * /v1/me's `tracks`): row @p row's catalogue entry, or 0 (an SSX 3 row).
 */
const PcHubPackTrack* PcHubCoursePack(int row);
/** Round TO: the hub's Track Packs tracks (@p n of @p t, the menu's order) become the table's rows past its own. */
void PcHubSetPacks(const PcHubPackTrack* t, int n);
/** Round TO: the hub's Track Packs tracks. */
int PcHubPackCount(void);
/** Round TO: the hub's entry for Track Packs track @p t (its pack and engine), or 0 (SSX 3's; one it doesn't list). */
const PcHubPackTrack* PcHubPackOf(const PcHubTrack& t);
/**
 * Round TO: this PC's Track Packs tracks as PUT /v1/me/tracks lists them, `"ENGINE":"<hex>"` comma-separated (the
 * content hash's first kPcHubPackHashHex digits, from each pack's manifest.json; a mount without one: hashed here),
 * made again when the packs change (PcPackmanGeneration, the registry). @p count gets the tracks listed.
 */
const char* PcHubInstalledTracks(int* count);
/**
 * Round TO: how this PC gets Track Packs track @p t it lacks (@p needs: PcHubNeeds), a sentence for the player ("You
 * need SSX Tricky for Garibaldi: add it in the SSX3+ launcher.") into @p out. @return out
 */
const char* PcHubNeedsFix(int needs, const PcHubTrack& t, char* out, int size);
/**
 * The words for mode @p mode on a track of type @p type ("Race", "Slopestyle Jam", "Backcountry Showoff", "Free Ride")
 * into @p buf. @return buf
 */
const char* PcHubModeLabel(int type, int mode, char* buf, int size);
/**
 * Whether a lobby of @p riders can play mode @p mode: 1, else 0 with the reason in @p why ("Showoff is 1v1: this lobby
 * has 4 riders").
 */
int PcHubModePlayable(int mode, int riders, char* why, int size);

// ---- round LB3: the records (pc/hub/hub.cpp; the Records view: pc/hub/hubrecords.cpp; HUB.md section 41) ----

/** Round TO: the Records picker's "peaks" past SSX 3's three: one per Track Pack (4 SSX (2000), 5 SSX Tricky). */
enum { kPcHubRecordsPackPeak = 4 };
/** The records reads (PcHubRecordsFetch, PcHubRecordsState). */
enum PcHubRecordsRead {
    kPcHubReadBoards = 0,       ///< GET /v1/records: the boards and the epoch
    kPcHubReadBests = 1,        ///< GET /v1/me/records: your bests
    kPcHubReadBoard = 2         ///< GET /v1/records/{board}?limit=10&around=me: one board
};
/** A records read's state. */
struct PcHubReadState {
    bool known;                 ///< answered once at least: its data is in the model
    bool busy;                  ///< a request is under way
    int error;                  ///< the last answer's PcHubError (kPcHubOk: the data is current)
    char text[kPcHubTextMax];   ///< the last error's words
    unsigned int at;            ///< PcHubNowMs of the last good answer
};
/**
 * Asks the service for read @p what (PcHubRecordsRead; @p board: kPcHubReadBoard's id) unless one is under way or the
 * last good answer is younger than kPcHubRecordsMaxAgeMs; @p force asks unless one is under way (Try again). The view
 * calls it each frame for what it shows: what it shows is fetched when it opens, when the board changes, and once a
 * minute while it stays. The index is asked for without the sign-in, so the service's ETag holds: an unchanged one
 * answers 304 (LEADERBOARDS.md 9.1). @return the request id, or 0 when none was sent
 */
int PcHubRecordsFetch(int what, const char* board, bool force);
/** Read @p what's state (@p board: kPcHubReadBoard's; a board never asked for reads all zero). */
const PcHubReadState& PcHubRecordsState(int what, const char* board);
/** GET /v1/records' boards and epoch (known once answered). */
const PcHubBoards& PcHubGetBoards(void);
/** GET /v1/me/records (known once answered). */
const PcHubBests& PcHubGetBests(void);
/** Board @p id as last read, or 0 (never read, or dropped from the client's few). */
const PcHubBoard* PcHubGetBoard(const char* id);
/** The index's board @p id, or 0. */
const PcHubBoardInfo* PcHubBoardInfoOf(const char* id);
/** Your best on board @p id, or 0. */
const PcHubBest* PcHubBestOf(const char* id);
/** A record's value as the boards show it: m:ss.cc on the game's clock (@p time), else "N pts". @return @p buf */
const char* PcHubRecordValue(int value, bool time, char* buf, int size);
/** SSX 3 location @p location's code ("ARA1" .. "EBC3": eBELocationID's names), or "". */
const char* PcHubLocationCode(int location);
/**
 * The leaderboard a match of track @p t in format @p format puts its runs on (LEADERBOARDS.md 1: `<event>-<code>`,
 * lower case; round LE: a Showoff's on its event's Jam board; none for Free Ride or a Track Packs track) into @p out
 * (kPcHubBoardIdMax). @return 1, else 0 with ""
 */
int PcHubBoardIdOf(const PcHubTrack& t, int format, char* out, int size);

// ---- round R3: profiles, ranked and the toast queue (pc/hub/hub.cpp; HUB.md section 53) ----

/**
 * Asks for rider @p name's profile (0 or "" or your own name: yours, with its private part) unless one is under way or
 * the last answer is younger than kPcHubRecordsMaxAgeMs; @p force asks unless one is under way (Try again, a change).
 * The client keeps yours and the last two others'. @return the request id, or 0 when none was sent
 */
int PcHubProfileFetch(const char* name, bool force);
/** Profile @p name's read state (a rider never asked for reads all zero). */
const PcHubReadState& PcHubProfileState(const char* name);
/** Profile @p name as last read, or 0. */
const PcHubProfile* PcHubGetProfile(const char* name);
/** PUT /v1/me/profile/prefs: "Hide my stats". */
int PcHubProfileHide(bool hidden);
/** Round ACGAME: wear the owned reward @p id of @p kind (PcHubRewardKind; "": the level's title or frame, nothing). */
int PcHubProfileWear(int kind, const char* id);
/** Round ACGAME: show the achievements @p ach (at most kPcHubAchShownMax numbers) on your profile. */
int PcHubProfileShowAch(const int* ach, int count);
/** Round ACGAME: POST /v1/me/achievements/seen: the player was told of @p items. */
int PcHubAchSeen(const PcHubAchItem* items, int count);
/** Round ACLIVE: PcHubBackend::achRide (pc/hub/achnews.cpp). */
bool PcHubAchRideNews(PcHubAchNews* out);
/** A ranked search on @p ladder (PcHubLadder); @p duo a partner's name (0 / "": alone; RANKED.md 13.2). */
int PcHubRankedStart(int ladder, const char* duo);
/**
 * Round MM (HUB.md 57): one search on every pick of @p q (Matchmaking's: Race, and Jam and Showoff on each trick event
 * ticked; @p ranked: its ranked picks instead, the separate ranked queue's), the first match found winning (POST
 * /v1/queue {picks}). The picks are remembered. Round SP: a party's search sends only what it can play
 * (PcHubPartyPicks). @return the request's id (0: nothing ticked, or nothing the party can play)
 */
int PcHubSearch(const PcHubQueueRequest& q, bool ranked);
/** Round MM: the remembered picks' search (the Play tab's Square; the first time ever Race). */
int PcHubSearchLast(void);
/**
 * Round URC (RANKED.md 19.4): the "Show ranks" setting (on by default; the Profile tab's Account section, kept in
 * pc/hub.txt: the hub has no key for it). Off hides every rank chip, the results' RP lines, rank toasts and the
 * profiles' ranks, yours and everyone's; levels and XP still show.
 */
bool PcHubShowRanks(void);
/** Round URC: sets "Show ranks" (saved at once). */
void PcHubSetShowRanks(bool on);
/** Round URC: a ladder's word ("race"; "freestyle", an older hub's "trick" or "showoff") as a PcHubLadder (-1: none
 *  or unknown). */
int PcHubLadderOf(const char* word);
/** Round URC: a ladder's key ("race", "freestyle": the requests, the logs). */
const char* PcHubLadderKey(int ladder);
/** Round URC: a ladder's name for the player ("Race", "Freestyle"; round LM: was "Trick"). */
const char* PcHubLadderName(int ladder);
/** Round MM: @p q's picks (@p ranked: its ranked ones) as queue rows (Jam and Showoff once per trick event). */
int PcHubPicksOf(const PcHubQueueRequest& q, bool ranked, PcHubQueuePick* out, int max);
/**
 * Round SP (HUB.md 68): @p q as your party can play it (what a search sends, the Play tile's chips): a party of 2 or
 * more leaves out Showoff (a party plays it in a lobby) and the ladders it can't (Freestyle is solo, Race takes a duo:
 * none for 3 or more); alone, @p q. Your own picks stay as they are (back when you are alone again).
 */
PcHubQueueRequest PcHubPartyPicks(const PcHubQueueRequest& q);
/** The unranked offer taken: "Race unranked with them?" (POST /v1/queue/unranked). */
int PcHubRankedUnranked(void);
/** Your cooldown's seconds left now (your profile's; round URC: Quick Match's leaves too; 0: none or not known). */
int PcHubRankedCooldownS(void);
/** XP from @p intoLevel into level @p level (of @p levelXp) up to level @p target (RANKED.md 5.3's curve). */
int PcHubXpTo(int level, int intoLevel, int levelXp, int target);
/** A level's XP to the next (RANKED.md 5.3: 400 + 100 (L - 1), at most 2,500). */
int PcHubLevelXp(int level);

/** The toast queue's kinds, most important first (SOCIAL.md 6.x: shared with the social step S3). */
enum PcHubToastKind {
    kPcHubToastError = 0,       ///< an error or a warning (a no-show's cooldown); 10 s in the queue at most
    kPcHubToastResult = 1,      ///< results and ranks: a level, an unlock, a promotion; 60 s
    kPcHubToastSocial = 2,      ///< S3's requests and invites; 30 s; three wait at most (more fold into one line)
    kPcHubToastKinds
};
/**
 * Queues toast @p text (one line) of @p kind (PcHubToastKind) in pc/ui's @p tone (PcUiTone). The queue shows one at a
 * time once pc/ui shows none: the most important kind first, oldest first within a kind; nothing while you race (they
 * wait for the hub); a toast older than @p ttlMs (0: its kind's) is dropped unshown. @p key (0: none) replaces a
 * waiting toast with the same key (a count that grows). Each shown toast is logged ("ui: toast: ...").
 */
void PcHubToast(const char* text, int kind, int tone, unsigned int ttlMs, const char* key);
/** Toasts waiting in the queue (tests, the frame dumps' steps). */
int PcHubToastsWaiting(void);

// ---- round S3: friends, parties and invites (pc/hub/hub.cpp; the views: pc/hub/hubsocial.cpp; HUB.md section 55) ----

/** 1 when the service offers social (`features` has "social"; SOCIAL.md 7.7): the Friends tab, the party card, the
 *  profile sheet's social buttons, the lobby's "Invite a friend" and visibility row show only then. */
int PcHubSocialOn(void);
/** The social snapshot as last received (known once one came). */
const PcHubSocial& PcHubGetSocial(void);
/** Your party as last received (in false: none). */
const PcHubParty& PcHubGetParty(void);
/** Recent riders as last read (PcHubRecentFetch). */
const PcHubRecent& PcHubGetRecent(void);
/** Your party has other members (2 or more): it moves as a party. */
bool PcHubInParty(void);
/** You lead a party of 2 or more. */
bool PcHubPartyLeader(void);
/** Your party's size (1 when you are in none). */
int PcHubPartySize(void);
/** Friend @p name (case-blind), or 0. */
const PcHubFriend* PcHubFriendOf(const char* name);
/** What you and rider @p name are (the profile sheet's and the action sheet's Add friend button). */
enum PcHubRelation {
    kPcHubRelNone = 0,          ///< nothing: Add friend
    kPcHubRelFriend,            ///< friends
    kPcHubRelSent,              ///< your request waits
    kPcHubRelWantsYou,          ///< their request waits for you: Accept
    kPcHubRelBlocked,           ///< you blocked them: Unblock
    kPcHubRelYou                ///< yourself
};
int PcHubRelationOf(const char* name);
/** A friend's presence in words ("In a lobby: Snow Jam, Race, 3 of 6") into @p out. @return out */
const char* PcHubPresenceText(const PcHubPresence& p, char* out, int size);
/** An invite's words ("kaori_s invites you to their party" / "... to Snow Jam (Race, 3 of 6)") into @p out. */
const char* PcHubInviteText(const PcHubInvite& v, char* out, int size);
/** Invite @p v's seconds left now (0: expired). */
int PcHubInviteLeftS(const PcHubInvite& v);
// The calls (each returns its request id; the reply is a kPcHubReply event, the snapshot or party follows).
int PcHubFriendsFetch(void);
int PcHubPartyFetch(void);
int PcHubRecentFetch(void);
int PcHubFriendAdd(const char* name);
int PcHubFriendAccept(const char* name);
int PcHubFriendDecline(const char* name);
int PcHubFriendCancel(const char* name);
int PcHubFriendRemove(const char* name);
int PcHubFriendJoin(const char* name);
int PcHubBlock(const char* name);
int PcHubUnblock(const char* name);
/** PUT /v1/me/social: @p requests PcHubRequestsFrom, @p appearOffline, @p partyOpen (-1 each: kept). */
int PcHubSocialPrefs(int requests, int appearOffline, int partyOpen);
int PcHubPartyInvite(const char* name);
/** A lobby invite to friend @p name (your lobby's; any member). */
int PcHubLobbyInvite(const char* name);
int PcHubInviteAccept(const char* id);
int PcHubInviteDecline(const char* id);
int PcHubPartyLeave(void);
int PcHubPartyKick(const char* name);
int PcHubPartyPromote(const char* name);
/** The retail Setup Character / Change rider screens (4.8): "customizing" while @p busy; sent only on a change and
 *  only with social on. */
void PcHubSetBusy(bool busy);
/**
 * A screen's own immediate toast (a refusal, "Search cancelled"): shown at once, as PcUiToast; a social or result
 * toast of the queue that showed under a second and a half goes back to the queue's front (so nothing is lost).
 */
void PcHubToastNow(const char* text, int tone);
/** Round S3: the Play tab drew this frame (its banner shows invites: no invite toast while it does). */
void PcHubSocialPlayShown(void);
/** Round S3: a lobby screen is up (@p in) or gone: an invite's toast adds "Answer in the hub". */
void PcHubSocialInLobby(bool in);

// ---- round RP3: replays (REPLAYS.md 5, 8, 13; pc/hub/hubreplays.cpp's views and the watch) ----
/** Your recent matches and saved replays (PcHubReplaysFetch). */
const PcHubReplays& PcHubGetReplays(void);
/** Their read's state. */
const PcHubReadState& PcHubReplaysState(void);
/** Asks for your replays unless a read is under way or the last answer is younger than a minute (@p force: unless one
 *  is under way). @return the request id, or 0 */
int PcHubReplaysFetch(bool force);
/** Replay @p code's info (8 characters) as last answered, or 0. */
const PcHubReplay* PcHubGetReplay(const char* code);
/** Its read's state (a code never asked for reads all zero). */
const PcHubReadState& PcHubReplayState(const char* code);
/** Asks for replay @p code's info unless a read is under way or the last answer is younger than @p maxAgeMs.
 *  @return the request id, or 0 */
int PcHubReplayFetch(const char* code, unsigned int maxAgeMs);
/** Saves (@p on) or unsaves replay @p code (kPcHubReqReplaySave). @return the request id */
int PcHubReplaySave(const char* code, bool on);
/** Downloads replay @p code's log into @p file (kPcHubReqReplayLog). @return the request id */
int PcHubReplayDownload(const char* code, const char* file);
/** A download's or a save's answer (request @p req): -1 while it runs, else its error (0: done), its words in
 *  @p text. */
int PcHubReplayAnswer(int req, char* text, int size);
/** @p text as a replay code into @p code (kPcHubReplayCodeLen + 1): dashes and spaces dropped, capitals, the codes'
 *  alphabet only. @return 1: a code */
int PcHubReplayCodeFrom(const char* text, char* code);
/** Replay code @p code as people read it (ABCD-EFGH) into @p out (10 bytes). @return out */
const char* PcHubReplayCodeShown(const char* code, char* out);

// ---- round K5: online Conquer the Mountain (pc/hub/hubctm.cpp; HUB.md 74) ----
/** 1 when the service offers online Conquer the Mountain (/v1/status's features name "ctm"): its entry shows. */
int PcHubCtmOffered(void);
/** The online career as last answered (PcHubCareerFetch). */
const PcHubCareer& PcHubGetCareer(void);
/** The CTM session as last heard. */
const PcHubCtm& PcHubGetCtm(void);
/** Asks for the career and the session (GET /v1/me/career, GET /v1/career/session). */
void PcHubCareerFetch(void);
/** POST /v1/career/sessions with character @p character. @return the request id */
int PcHubCtmStart(int character);
/** Round K12: POST /v1/career/sessions {character, party: true} (ride together with the party's other rider: a pair,
 *  or a drop-in on its session). @return the request id */
int PcHubCtmStartTogether(int character);
/** Round K12: the party rider whose career.invite came last ("": none). */
const char* PcHubCtmInviteFrom(void);
/** Round K15: a career's place (0-21, the stations too) and its event's name (@p event 0: the course's; 4-11). */
const char* PcHubCtmPlaceName(int location);
const char* PcHubCtmEventName(int location, int event);
/** POST /v1/career/session/continue. @return the request id */
int PcHubCtmContinue(void);
/** Round K5 (a test: SSX3_HUB_TEST ctm:continue:LOC): Continue at location @p location (-1: the hub's next). */
int PcHubCtmContinueAt(int location);
/** Round K18: POST /v1/career/session/rider: @p character rides the session on (at a lodge's door). @return the request
 *  id */
int PcHubCtmSwitchRider(int character);
/** DELETE /v1/career/session. @return the request id */
int PcHubCtmEnd(void);
/** Round K6 (pc/hub/hublodge.cpp): 1 while the online lodge is up (the offline profile put aside). */
int PcHubLodgeOn(void);
/** Round COLODGE: 1 while it is the one both riders of a co-op session share. */
int PcHubLodgeShared(void);
/** Each frame (host/plat/cheats.cpp PlatCheatsFrame: no hub page pumps while the lodge is up): the online lodge's
 *  test steps (SSX3_CTM_LODGE_TEST); round COLODGE: the lodge both share: purchases stored as made, the partner. */
void PcHubLodgeFrame(void);
/** SSX3_HUB_TEST's ctm:lodge: the career page opens the lodge. @return 1 once it opened */
int PcHubLodgeTestOpen(void);
/** The career page: 1 once after ctm:lodge asked (it opens the lodge as its Enter the lodge would). */
int PcHubLodgeTakeTestOpen(void);
/** Round K6: POST /v1/career/orders with body @p json (the lodge's order, pc/hub/hublodge.cpp). @return the request id,
 *  0 when it does not fit */
int PcHubCtmOrder(const char* json);
/** Round CTMDROP1: the lodge's last order's request (pc/hub/hublodge.cpp; 0: none): the career page shows its refusal. */
int PcHubLodgeOrderRequest(void);
/** Round CTMDROP1: the segment's server is lost to this client: the hub hands the same segment on again if it runs. */
void PcHubCtmLost(void);
/** Round CTMDROP1: why the last career event was cut short, for the loading screen of the segment after it, or 0. */
const char* PcHubCtmStoppedLine(void);
/** 1 while a CTM session is on for this player (waiting, starting, running, ending or parked). */
int PcHubCtmActive(void);
/** 1 while the CTM hand-off waits for or starts a segment (the career page shows the loading card). */
int PcHubCtmHandingOff(void);
/**
 * Round COOPLOAD: the session's next segment as the hub has it, newer than the one last ridden here: its PcHubCtmKind,
 * event (4-11, else 0) and place. @p page: the career page is up, so the segment handed on last is the next one too.
 * @return 1 when known
 */
int PcHubCtmNext(int page, int* kind, int* event, int* location);
/**
 * Each frame (PcHubUpdate): the CTM hand-off. A live segment (career.segment) brings its career file
 * (GET /v1/career/file, cached under the save folder's pc/ctm), gives it to pc/ctm (PcCtmProvide) and hands the
 * segment to the race hand-off (PcHubRaceReady), which connects and starts the game module.
 */
void PcHubCtmFrame(void);
/**
 * The career card of character @p character from career file @p hash (cached under the save folder; 0 when not
 * there): money, the seven attributes, each peak's medals. @return 1 with them filled
 */
struct PcHubCtmRider {
    int character;
    int money;
    int attributes[7];          ///< points (5 a level: levels of 11)
    int raceMedals[3], trickMedals[3];  ///< each peak's main-event medals (race, freestyle)
    int collectibles;
    bool peak2, peak3;
};
int PcHubCtmRiderFrom(const char* hash, int character, PcHubCtmRider* out);
/** Round COLODGE: ... of a record's bytes (kPcCtmRecordBytes). */
void PcHubCtmRiderRead(const unsigned char* record, int character, PcHubCtmRider* out);
// (between pc/hub/hub.cpp and hubctm.cpp)
/** A request's reply (the client's sink): the career file's download. */
void PcHubCtmReply(const PcHubRequest& req, int error);
/** Round COSCREEN: the ready call for segment @p segment. @return the request id */
int PcHubCtmReadySend(int segment);
/** Round COLODGE: this player is at @p menu of the shared lodge, @p ready to go back; @p alone: on without the partner.
 *  @return the request id */
int PcHubCtmLodgeSend(int menu, int ready, int alone);
/** A session heard (the client's sink, before the model takes it): a live segment's token for the hand-off. */
void PcHubCtmHeard(const PcHubCtm& s);
/** The career file download of @p hash into @p file (kPcHubReqCareerFile). @return the request id */
int PcHubCareerFileGet(const char* hash, const char* file);
/** SSX3_HUB_TEST's ctm:open: the hub's Play tab opens the career page. @return 1 once it did */
int PcHubCtmTestOpen(void);
/** hub_return (pc/hub/hubrace.cpp): a segment's game module came back. @return 1: the career page opens instead */
int PcHubCtmReturn(void);
/**
 * Round COSCREEN: a co-op event's results wait for both players. PcHubCtmReady: this player is done with them: the hub
 * told. PcHubCtmReadyState: 0 no session with a partner here (nobody to wait for: away, no hub, the call refused),
 * 1 the partner still looks at them, 2 the partner is done.
 */
void PcHubCtmReady(void);
int PcHubCtmReadyState(void);
/** Round K16 (PcHubRaceGone): 1 while a career's segment runs here, @p over: the session as heard says it is over. */
int PcHubCtmSegmentOver(int* over);
/** The hub's Play tab: 1 once after SSX3_HUB_TEST's ctm:open (it opens the career page). */
int PcHubCtmTakeTestOpen(void);
/** The segments this process rode and came back from (SSX3_HUB_TEST's ctm:segments:N). */
int PcHubCtmSegmentsBack(void);
/**
 * SSX3_CTM_SAVE_TEST=DIR (a test): the game's own save of the offline profile and options (cBESaveInterface's
 * generateSaveProfile(0) and generateSaveGame(): the bytes Save game writes to the card) into DIR/save_N_profile.bin
 * and save_N_game.bin, N counting up, with a log line of their hashes (@p why: where). No-op without it.
 */
void PcHubCtmSaveDump(const char* why);
/** The ridden record pinned in this game (profile 0's career character) as a card. @return 1 in a career segment */
int PcHubCtmRiderPinned(PcHubCtmRider* out);
/**
 * Round K13: rider @p slot's pinned record (a co-op segment's slot 1: profile 1, the partner's career) as a card.
 * @return 1 in a career segment with that rider
 */
int PcHubCtmRiderOf(int slot, PcHubCtmRider* out);

// ---- round K7: looks, uber tricks and cheat characters from the online career (HUB.md 76; CTM3_DESIGN.md 10.4) ----
/** 1 when online looks come from the online career: the hub offers CTM and this player is signed in. */
int PcHubCtmLooksOnline(void);
/** The online career's record of @p character (its file cached), or 0 (no career yet, or not here yet). */
const unsigned char* PcHubCtmOnlineRecord(int character);
/** The online career's chosen cheat character for @p character (its ext's "cheats"; 0 none). */
int PcHubCtmOnlineCheat(int character);
/** The online career's uber tricks of @p character (the six grabs' chosen second-tier variants; all 0: the defaults,
 *  when there is no career or it is not here yet) into @p out. */
void PcHubCtmUbersOf(int character, unsigned char out[kPcHubUberGrabs]);
/** Round K7: DELETE /v1/me/notice (the one-time notice shown). @return the request id */
int PcHubNoticeSeen(void);
/** POST /v1/me/career (the online career made when there is none). @return the request id */
int PcHubCtmCareerMake(void);
/**
 * Customize on the online record (pc/hub/hublodge.cpp): player 1's offline profile, staged uber tricks and choices
 * put aside byte for byte, the online career pinned into profile 0, player 1 rides @p character. @return 1, or 0
 * with @p why (a career not made or not here yet)
 */
int PcHubOnlineCustomizeOpen(struct cUIEngine* engine, int character, char* why, int whySize);
/** 1 while an online Customize is up. */
int PcHubOnlineCustomizeOn(void);
/**
 * While the lodge or an online Customize holds a scratch copy of the online career in profile 0: the player's own
 * profile 0 put aside (its ten records' bytes, player 1's player row) for a save made meanwhile (pc/ctm/ctm.cpp's
 * career_save: the online career never reaches the card). @return 1 then
 */
int PcHubScratchOwn(const unsigned char** records, const unsigned char** player);
/** Leaves an online Customize: the equip order (worn, ubers, cheat) when something changed, then everything put back. */
void PcHubOnlineCustomizeLeave(void);

/** Round H7: 1 when the lobby code is hidden (the lobby's Show / Hide; pc/hub.txt's code_hidden, every start). */
int PcHubCodeHidden(void);
/** Round H7: hides (1) or shows (0) the lobby code, saved at once. */
void PcHubSetCodeHidden(int hidden);

#endif /* PC_HUB_HUB_H */
