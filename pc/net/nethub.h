// pc/net/nethub.h: an online race started from the front end by the online hub (round H2; notes/online/HUB.md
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
 * 1 when the settings and the environment ask for an armed boot: online 1 (classic off), online_hub http, and neither
 * SSX3_SERVER nor SSX3_CONNECT / SSX3_NET_TOKEN. A pure function of them, so the units that must decide before the
 * game runs (netgame's Boot, the sound seam's install) agree whatever their static initialisation order.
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

/** pc/net/race.cpp: writes the requested race's descriptor into the back end from the real front end (1), else 0. */
int PcRaceFrontEndSubmit(void);

#ifdef __cplusplus
}
#endif

#endif /* PC_NET_NETHUB_H */
