// pc/net/secure.h: connect tokens and authenticated encryption for the online session (round N3A;
// notes/online/TOKENS.md, DESIGN.md 7.2, 8). Host build only; independent of the game (the self-test links it alone).
//
// The netcode.io pattern. The backend (a stand-in: PcSecIssueMain) gives each player a connect token: a private part
// sealed with a key the backend and the game servers share (the player, the race, the slot, the servers it is valid
// for, two session keys) and a public part the client reads (the same keys, the expiry, the server addresses). The
// server accepts only tokens it can open, for its own race and address, unexpired; it never calls the backend.
//
// The handshake (the server keeps no state until it is answered; no reply is larger than its request):
//   REQUEST   c -> s  256 B: the token's private part, its nonce and expiry, a client salt; padded
//   CHALLENGE s -> c  233 B: sealed with the token's s2c key: a server salt and a challenge token (sealed with a key
//                     only this server process knows: the token's facts, the client's address, the time, the salts)
//   RESPONSE  c -> s  177 B: the challenge token, as received (only the token's holder could read it)
//   DENIED    s -> c   49 B: sealed with the s2c key: why the token is refused (expired, another server or race, ...)
//   DATA      both    1 + 8 + n + 16 B: a 64-bit sequence, the datagram sealed with the connection's key for its
//                     direction (BLAKE2b of the token's key and both salts: fresh keys for each handshake, so a
//                     rejoin with the same token never reuses a nonce); a 256-entry replay window. An empty DATA from
//                     the server completes the handshake.
// Every seal is XChaCha20-Poly1305 (Monocypher's crypto_aead_lock: RFC 8439 with XChaCha20, as libsodium's
// crypto_aead_xchacha20poly1305_ietf), so a backend can issue tokens with standard libraries.
//
// Without Monocypher (refs/toolchains/monocypher missing: tools/port/fetch_deps.sh) the build has no crypto:
// PcSecAvailable() is 0, and a key file or a token turns the session off with a message.
#ifndef PC_NET_SECURE_H
#define PC_NET_SECURE_H

#include <stdint.h>

#include "../../host/plat/udp.h"

enum {
    kSecKeyBytes = 32,
    kSecMacBytes = 16,
    kSecNonceBytes = 24,
    kSecSaltBytes = 16,
    kSecMaxAddrs = 4,           ///< server addresses a token may name
    kSecPrivPlain = 128,        ///< the private part, before sealing
    kSecPrivBytes = kSecPrivPlain + kSecMacBytes,
    kSecTokenBytes = 308,       ///< the public token (the client's file, as hex)
    kSecChallengePlain = 136,
    kSecChallengeTokenBytes = kSecNonceBytes + kSecChallengePlain + kSecMacBytes,     ///< 176
    kSecRequestBytes = 256,
    kSecChallengeBytes = 1 + kSecNonceBytes + kSecSaltBytes + kSecChallengeTokenBytes + kSecMacBytes,   ///< 233
    kSecResponseBytes = 1 + kSecChallengeTokenBytes,                                    ///< 177
    kSecDeniedBytes = 1 + kSecNonceBytes + 8 + kSecMacBytes,                           ///< 49
    kSecDataOverhead = 1 + 8 + kSecMacBytes,                                           ///< 25
    kSecReplayWindow = 256,
    kSecChallengeMs = 10000,    ///< a challenge token is good this long
    kSecTokenVersion = 1
};

/** The protocol id every token and packet carries: "SSX3", the token format's version. */
#define kSecProtocolId 0x0000000133585353ull

/** The first byte of a secure datagram. */
enum PcSecKind {
    kSecRequest = 0xA1,
    kSecChallenge = 0xA2,
    kSecResponse = 0xA3,
    kSecDenied = 0xA4,
    kSecData = 0xA5
};

/** Why a server refuses a token it could open (the DENIED packet; the client shows it). */
enum PcSecDeny {
    kSecDenyExpired = 1,        ///< past its expiry by the server's clock
    kSecDenyServer = 2,         ///< made for another server (address or port)
    kSecDenyRace = 3,           ///< made for another race
    kSecDenySlot = 4,           ///< a slot the race does not have
    kSecDenyFull = 5            ///< no connection left on the server
};

/** Token flags. */
enum {
    kSecTokenSpectate = 1       ///< a spectator's token (slot 0xFF)
};

/** A connect token's facts: the public part (a client's), or the opened private part (the server's view). */
struct PcSecToken {
    uint64_t protocolId, createTime, expiry;    ///< times: Unix seconds
    uint64_t tokenId, playerId, raceId;
    uint8_t slot, flags, numAddrs;              ///< slot 0..5, or 0xFF (a spectator)
    PlatNetAddr addr[kSecMaxAddrs];             ///< the servers it is valid for
    uint8_t c2s[kSecKeyBytes], s2c[kSecKeyBytes];
    uint8_t nonce[kSecNonceBytes];              ///< public part only: the private part's nonce
    uint8_t priv[kSecPrivBytes];                ///< public part only: the sealed private part
};

/** What a token is made from (the issuer's input). */
struct PcSecTokenSpec {
    uint64_t playerId, raceId;
    int64_t validSeconds;       ///< expiry = now + this (negative: already expired, for the rejection tests)
    int slot;                   ///< 0..5, or -1 for a spectator
    int numAddrs;
    PlatNetAddr addr[kSecMaxAddrs];
};

/** The refusals and drops a secure transport counted (the rejection tests and the server's report). */
struct PcSecStats {
    uint32_t badToken;          ///< a request whose token did not open (forged, modified, another key)
    uint32_t badRequest;        ///< a request of the wrong size or protocol id
    uint32_t denied[6];         ///< tokens refused, by PcSecDeny
    uint32_t challenges;        ///< challenges sent
    uint32_t badChallenge;      ///< a response whose challenge token did not open, or from another address
    uint32_t staleChallenge;    ///< a response older than kSecChallengeMs
    uint32_t connects;          ///< handshakes completed
    uint32_t unknownAddr;       ///< DATA from an address with no connection (a spoofed or forgotten source)
    uint32_t badMac;            ///< DATA that did not open (a modified byte, the wrong key)
    uint32_t replayed;          ///< DATA whose sequence was seen already or is older than the window
    uint32_t plain;             ///< unsealed datagrams (a plain client, or junk) on a secure transport
    uint32_t sealed, opened;    ///< DATA sealed and opened (for the cost)
    uint64_t sealNs, openNs;    ///< time spent sealing and opening DATA
};

/** One connection's keys and replay window (a transport peer). */
struct PcSecPeer {
    int on;                     ///< keys are set (the handshake completed)
    uint8_t tx[kSecKeyBytes], rx[kSecKeyBytes];
    uint8_t txDir;              ///< the direction byte of the nonces this side seals (0 c2s, 1 s2c)
    uint64_t txSeq;
    uint64_t rxMost;            ///< the newest sequence opened
    uint64_t rxSeen[kSecReplayWindow];   ///< seq + 1 of the newest opened at each index (0: none)
    uint64_t tokenId, playerId;
    uint8_t slot, flags;
    uint8_t cSalt[kSecSaltBytes], sSalt[kSecSaltBytes];
};

/** The server's secret state. */
struct PcSecServer {
    uint8_t key[kSecKeyBytes];  ///< shared with the backend: opens the tokens' private parts
    uint8_t chKey[kSecKeyBytes];    ///< this process's own: seals the challenge tokens
    uint64_t raceId;
    PlatNetAddr pub;            ///< the address tokens must name
    int portOnly;               ///< pub.ip unknown (bound to 0.0.0.0, no SSX3_NET_PUBLIC): the port is checked only
    int numSlots;
};

/** The client's handshake state. */
enum PcSecClientState {
    kSecCliRequest = 0,         ///< sending requests
    kSecCliResponse,            ///< has a challenge: sending responses
    kSecCliConnected,           ///< the server's first DATA came
    kSecCliDenied               ///< refused (deny holds why)
};

/** The client's secret state. */
struct PcSecClient {
    PcSecToken tok;
    int state, deny;
    uint8_t cSalt[kSecSaltBytes], sSalt[kSecSaltBytes];
    uint8_t chTok[kSecChallengeTokenBytes];
    uint64_t lastHandshakeNs;
};

extern "C" {

/** 1 when the build has Monocypher (the secure mode exists). */
int PcSecAvailable(void);

/** Fills @p buf with @p n bytes from the OS's random number generator. @return 0, or -1 */
int PcSecRandom(void* buf, int n);

/** Reads a 32-byte key written as 64 hex digits (whitespace around it allowed). @return 0, or -1 */
int PcSecKeyLoad(const char* path, uint8_t key[kSecKeyBytes]);

/** Writes a new random key to @p path as 64 hex digits. @return 0, or -1 */
int PcSecKeyGenerate(const char* path);

/** Makes a token (its public form, kSecTokenBytes) from @p spec, sealed with @p key. @return 0, or -1 */
int PcSecTokenIssue(const uint8_t key[kSecKeyBytes], const PcSecTokenSpec* spec, uint8_t out[kSecTokenBytes]);

/** Reads a public token. @return 0, or -1 when malformed (magic, protocol id, counts) */
int PcSecTokenParse(const uint8_t in[kSecTokenBytes], PcSecToken* t);

/** Writes a public token to @p path as one text line ("ssx3-token 1 <hex>"). @return 0, or -1 */
int PcSecTokenSave(const char* path, const uint8_t tok[kSecTokenBytes]);

/** Reads a token file written by PcSecTokenSave. @return 0, or -1 */
int PcSecTokenLoad(const char* path, uint8_t tok[kSecTokenBytes]);

/**
 * The issuer's command line, as one string: "key=FILE,race=N,server=IP:PORT[,server=...],slot=N|spectate,
 * player=N,expire=SECONDS,out=FILE" (expire may be negative). The stand-in for the backend in tests.
 * @return 0 when the token was written
 */
int PcSecIssueMain(const char* spec);

/** Opens a REQUEST: the server's checks. @return 0 and the token's facts, or a PcSecDeny, or -1 (no reply) */
int PcSecServerRequest(PcSecServer* s, PcSecStats* st, const uint8_t* d, int n, const PlatNetAddr* from,
                       PcSecToken* t, uint8_t cSalt[kSecSaltBytes]);

/** Writes a CHALLENGE for @p t (from @p from, its client salt) into @p out. @return its length */
int PcSecServerChallenge(PcSecServer* s, const PcSecToken* t, const uint8_t cSalt[kSecSaltBytes],
                         const PlatNetAddr* from, uint64_t nowNs, uint8_t* out);

/** Writes a DENIED for @p reason, sealed with @p t's s2c key, into @p out. @return its length */
int PcSecServerDenied(const PcSecToken* t, int reason, uint8_t* out);

/**
 * Opens a RESPONSE: the challenge token's facts into @p p (keys derived, the server's side). @return 0, or -1
 */
int PcSecServerResponse(PcSecServer* s, PcSecStats* st, const uint8_t* d, int n, const PlatNetAddr* from,
                        uint64_t nowNs, PcSecPeer* p);

/** Starts a client: reads its token's facts and a fresh salt. @return 0, or -1 */
int PcSecClientInit(PcSecClient* c, const uint8_t tok[kSecTokenBytes]);

/** The client's next handshake packet (a REQUEST or a RESPONSE) into @p out. @return its length (0: none) */
int PcSecClientHandshake(PcSecClient* c, uint8_t* out);

/**
 * A packet for a client that is not connected yet (a CHALLENGE, a DENIED, or the server's first DATA): the state
 * moves on; @p p takes the connection's keys on a challenge. @return 1 when it was a handshake packet
 */
int PcSecClientTake(PcSecClient* c, PcSecPeer* p, const uint8_t* d, int n);

/** Seals datagram @p plain (@p n bytes) for peer @p p into @p out (n + kSecDataOverhead). @return its length */
int PcSecSeal(PcSecPeer* p, PcSecStats* st, const void* plain, int n, uint8_t* out);

/**
 * Opens a DATA datagram from peer @p p into @p plain (the replay window, then the MAC).
 * @return the plain length (0: an empty DATA), or -1 (refused and counted)
 */
int PcSecOpen(PcSecPeer* p, PcSecStats* st, const uint8_t* d, int n, uint8_t* plain);

/** Forgets a connection's keys (wiped). */
void PcSecPeerClear(PcSecPeer* p);

/** Zeroes @p n bytes of secrets (not optimised away). */
void PcSecWipe(void* p, int n);

/** One line of the counters into @p buf. */
void PcSecStatsLine(const PcSecStats* st, char* buf, int cap);

/** Unix seconds now (the tokens' clock). */
uint64_t PcSecUnixNow(void);
}

#endif // PC_NET_SECURE_H
