// pc/net/nethub.h: an online race started from the front end by the online hub (round H2; docs/online/HUB.md
// section 14, SESSION.md). Host build only.
//
// Without SSX3_SERVER / SSX3_CONNECT, a process whose hub talks to a service (online = 1, online_hub = http) boots
// "armed": the session's frame hook is in place and the presentation pool is on from the arena's set-up (every peer
// of an online race runs with it), but no session runs. The hub's race.ready then starts a client session with its
// connect token (PcNetHubConnect); the hub's page frames pump it (PcNetHubPoll) through the data hash, the connect
// and the accept; the accept's descriptor asks for the race (PcRaceLoad), and the hub starts the game module from the
// front end (PcRaceFrontEndSubmit, then the front end's own cPreGameLoadScreen). From the barrier on the race runs as
// a .bat client's does; at its end the session ends, the results show, and the front end comes back (pc/hub).
#ifndef PC_NET_NETHUB_H
#define PC_NET_NETHUB_H

#ifdef __cplusplus
extern "C" {
#endif

/** PcNetHubPoll's states. */
enum PcNetHubState {
    kPcNetHubFailed = -1,       ///< the session ended before the race loaded (PcNetHubFailText says why)
    kPcNetHubIdle = 0,          ///< no hub session
    kPcNetHubConnecting,        ///< the data hash, the connect, the token handshake, waiting for the accept
    kPcNetHubLoad,              ///< accepted: the race is asked for (PcRaceLoad); the front end starts the game
    kPcNetHubRacing             ///< the race module runs the session (the frame hook)
};

/** 1 when this process booted armed for hub races (see above), else 0 (a .bat client or server, or offline). */
int PcNetHubArmed(void);

/**
 * 1 when the settings and the environment ask for an armed boot: online 1 (classic off), online_hub http (round RP3,
 * tests: or fake with SSX3_HUB_FAKE_ARMED=1), and neither SSX3_SERVER nor SSX3_CONNECT / SSX3_NET_TOKEN. A pure
 * function of them, so the units that must decide before the game runs (netgame's Boot, the sound seam's install)
 * agree whatever their static initialisation order.
 */
int PcNetHubWanted(void);

/**
 * Starts a client session for a hub race: @p server "ip:port", @p token the 308-byte connect token, @p slot the
 * human slot the token names. The previous hub session, if any, must have ended (its race over).
 * @return 1 when the session starts, 0 when not armed, a session runs, or the token is not one
 */
int PcNetHubConnect(const char* server, const unsigned char* token, int tokenBytes, int slot);

/** Once a front-end frame while a hub session connects: the session's frame (the hook's, with no game). */
int PcNetHubPoll(void);

/** Why the hub session failed (kPcNetHubFailed), for the log and the hub's message. */
const char* PcNetHubFailText(void);

/** Clears a failed hub session's state (back to kPcNetHubIdle). */
void PcNetHubReset(void);

/**
 * Round RP3 (docs/online/REPLAYS.md 14; pc/hub/hubreplays.cpp): the hub's Replays page watches replay @p log in this
 * process: RP1's viewer, as `--replay` starts it in its own (@p names: the riders' names' file, "name <slot> <text>"
 * lines, or 0; @p slot: the rider the view starts on, -1: the first human to finish). The armed process's session is
 * the replay's: the hub's page frames pump it (PcNetHubReplayPoll) through the data hash and the log's checks to the
 * race's ask; then the front end starts the game module (PcRaceFrontEndSubmit) as for a hub race. A leave ends the
 * race to the front end (no exit); the hub then ends the view (PcNetHubReplayEnd).
 * @return 1 when the view starts, 0 when not armed, a session runs, or no log
 */
int PcNetHubReplayOpen(const char* log, const char* names, int slot);
/**
 * Once a front-end frame while the view opens (and again when it restarts from the front end): @return
 * kPcNetHubConnecting (the data hash, the log's open), kPcNetHubLoad (the race is asked for: start the game module),
 * kPcNetHubRacing, kPcNetHubFailed (refused: PcNetHubFailText says why), kPcNetHubIdle (no view)
 */
int PcNetHubReplayPoll(void);
/** Round RP3: 1 from PcNetHubReplayOpen to PcNetHubReplayEnd. */
int PcNetHubReplaying(void);
/** Round RP3: 1 when the view is to load its race again (Watch again: the viewer's restart, back at the front end). */
int PcNetHubReplayAgain(void);
struct PcRaceDesc;
/** Round RP3: the view's race (its descriptor as loaded: the names, the conversion it rides) into @p out. @return 1,
 *  or 0 without a view that opened */
int PcNetHubReplayDesc(struct PcRaceDesc* out);
/** Round RP3: the slot the view started on (the loaded race's local slot), -1 without a view. */
int PcNetHubReplaySlot(void);
/**
 * Round RP3: the view is over (back at the front end): the session's end, the viewer off, the input live again.
 * @return how it ended: 0 (left, watched), 7 (the race changed), -1 (no view, or it never ran: refused)
 */
int PcNetHubReplayEnd(void);

/** pc/net/race.cpp: writes the requested race's descriptor into the back end from the real front end (1), else 0. */
int PcRaceFrontEndSubmit(void);

/**
 * Round H3: the game data's hash (pc/net/datahash: what a race connect is checked against) for the hub's calls
 * (X-SSX3-Data, TOKENS.md section 5). An armed process starts it on a thread at the first call.
 * @return 1 with @p hash set once it is done, else 0 (not armed, or still hashing)
 */
int PcNetHubDataHash(unsigned int* hash);

/**
 * Round H3: the loading screen's frame: this client's load percentage (0 .. 100), sent to the race server every
 * 250 ms by the session's pump (kNetMsgLoading) until the race starts. No-op without a client session.
 */
void PcNetLoadProgress(int percent);

/**
 * Round H3: every slot's load as the race server last said (kNetMsgLoadState: 0 .. 100, kNetLoadReady 101,
 * kNetLoadAuto 0xFE, kNetLoadNone 0xFF) into @p state[0 .. return - 1].
 * @param deadlineMs  out: the ms left before the late riders start on AUTO, or -1 when no deadline runs
 * @param pingMs      out: this client's round trip to the server, or -1
 * @return the slots (0: nothing heard yet, or no client session)
 */
int PcNetLoadState(unsigned char* state, int maxSlots, int* deadlineMs, int* pingMs);
/**
 * Round OL4: the race server's go, once it came: its reason (kNetGoAll 0, kNetGoDeadline 1, kNetGoCap 2, kNetGoStall
 * 3: pc/net/protocol.h), or -1 before it (or without a client session).
 */
int PcNetLoadGo(void);
/**
 * Round LS (HUB.md section 35): the race server's go came and its time is still ahead: this client's loading screen
 * shows SYNCING until then (kNetGoSyncMs and the go's lead). @p leftMs: the ms to the go, @p spanMs: from the GO's
 * arrival to the go. @return 1 while syncing, 0 otherwise (before the go, once it is due, or without a client session)
 */
int PcNetLoadSyncing(int* leftMs, int* spanMs);
/**
 * Round LS: each slot's round trip to the race server as it last said (kNetMsgLoadState's, protocol 13) into
 * @p pingMs[0 .. return - 1], -1 where not known. @return the slots (0: nothing heard yet)
 */
int PcNetLoadPings(int* pingMs, int maxSlots);
/**
 * Round OL3 (SESSION.md section 32): the race's load is done and the game load screen would leave (pc/hub/hubload.cpp's
 * game_load_hold, every frame from then): nonzero holds it there until the race server's go, so every client starts its
 * intro together. The first call reports this client loaded. 0 (no hold) without a client session, for a spectator, a
 * rejoin or a resynchronising load, once the go is due, or when the session has failed (its own way out follows).
 * SSX3_NET_LOAD_DELAY=MS (a test: a slow loader) holds it, not yet reported loaded, until MS after the load began.
 */
int PcNetLoadHold(void);
/**
 * Round RJ (fork issue #17; SESSION.md section 36): this client's race was under way when it loaded (a rejoin, a start
 * that said late, a load done after the go): it catches up to the server's present. 0 without a client session, for
 * a spectator or a resynchronising load.
 */
int PcNetLateJoin(void);
/**
 * Round RJ: the loading screen leaves for a late join's race (pc/hub/hubload.cpp's game_load_hold, with pc/ui's
 * screen): its catch-up runs behind the screen (SYNCING; a picture every 33 ms, the screen whole over it) with the
 * sound effects muted (the music plays on), until the race runs at the server's present (PcNetCatchUpCover then 0,
 * and the screen dissolves). SSX3_NET_CATCHUP_COVER=0 leaves it out (RECONNECTING... as before).
 * @return 1 when it starts
 */
int PcNetCoverCatchUp(void);
/**
 * Round RJ: 1 while PcNetCoverCatchUp's catch-up runs; @p percent: the race's tick against the server's as estimated
 * (0 .. 99), -1 before the race's ticks begin.
 */
int PcNetCatchUpCover(int* percent);
/**
 * Round N10 (pc/hub/hubrace.cpp; SESSION.md section 25): the session of the hub race under way failed after its load
 * (the race server silent, crashed or gone; @p over: the server had ended the race while this client was not racing).
 * pc/net leaves the race (no exit) and the hub, back after it, shows why (PcHubTakeRaceFailure: kPcHubFailLost, or
 * kPcHubFailCrashed when the service's race.results says the server crashed; kPcHubFailOver for @p over).
 */
void PcHubRaceLost(const char* why, int over);
/**
 * Round K16 (pc/hub/hubrace.cpp): a hub session's link is lost: whether the service says what it rides is over (an
 * event: its race.results; a career's segment: the session parked, over, or on its next segment), so its server is
 * gone. The service's news come in with the call (no hub page asks for them during a race).
 */
int PcHubRaceGone(void);
/** Round CTMDROP1 (pc/net/race.cpp): a co-op career's event was cut short: the hub's page says so. */
void PcHubCtmEventStopped(void);

#ifdef __cplusplus
}
#endif

#endif /* PC_NET_NETHUB_H */
