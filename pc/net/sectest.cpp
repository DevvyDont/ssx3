// pc/net/sectest.cpp: the self-test of connect tokens and sealed packets (round N3A; pc/net/secure.h,
// docs/online/TOKENS.md). Host build only; tools/pc/net_selftest.sh links it with pc/net/nettest.cpp.
//
// PcSecUnitTest: tokens (issue, parse, files), the handshake in memory, the seal and the replay window, every byte of
// a DATA modified, each refusal. PcSecRejectTest: a secure server (the real session) over loopback UDP with clients
// behind a relay that records and replays: a replayed packet, a modified byte, a source without a connection, a
// response from another address, a plain packet, a forged token, an expired token, tokens for another race and
// another server, another build id and data hash: each refused and counted, the server still serving a good client.
// PcSecFuzz: random and mutated packets for N seconds, into the decoders and the secure functions in memory and into
// a secure and a plain server over UDP; then a good client must still connect.
#include "session.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

int gSecFails;

#define SCHECK(cond, ...)                                                                                             \
    do {                                                                                                              \
        if (!(cond)) {                                                                                                \
            gSecFails++;                                                                                              \
            fprintf(stderr, "[selftest] FAIL %s:%d: ", __FILE__, __LINE__);                                           \
            fprintf(stderr, __VA_ARGS__);                                                                             \
            fprintf(stderr, "\n");                                                                                    \
        }                                                                                                             \
    } while (0)

uint32_t gRng = 0x12345678u;

/** The tests' random stream (xorshift32: deterministic, never the keys': those come from PcSecRandom). */
uint32_t Rnd()
{
    gRng ^= gRng << 13;
    gRng ^= gRng >> 17;
    gRng ^= gRng << 5;
    return gRng;
}

/** A token sealed with @p key for 127.0.0.1:@p port, slot @p slot (-1 a spectator), race @p race, @p secs valid. */
int Token(const uint8_t* key, int port, int slot, uint64_t race, int64_t secs, uint8_t* out)
{
    PcSecTokenSpec sp;
    memset(&sp, 0, sizeof sp);
    sp.playerId = 500 + (slot < 0 ? 9 : slot);
    sp.raceId = race;
    sp.validSeconds = secs;
    sp.slot = slot;
    sp.numAddrs = 1;
    PlatNetResolve("127.0.0.1", port, &sp.addr[0]);
    return PcSecTokenIssue(key, &sp, out);
}

/** A server's secret state for tests: a fresh key and challenge key, race @p race, 127.0.0.1:@p port, 2 slots. */
void TestServer(PcSecServer* sv, uint64_t race, int port)
{
    memset(sv, 0, sizeof *sv);
    PcSecRandom(sv->key, kSecKeyBytes);
    PcSecRandom(sv->chKey, kSecKeyBytes);
    sv->raceId = race;
    sv->numSlots = 2;
    PlatNetResolve("127.0.0.1", port, &sv->pub);
}

/** The handshake in memory: client @p cli (token @p tok) with server @p sv. @return 0 and both sides' keys */
int Handshake(PcSecServer* sv, PcSecStats* st, const uint8_t* tok, const PlatNetAddr* from, PcSecPeer* cp,
              PcSecPeer* sp, uint8_t* reqOut, uint8_t* rspOut)
{
    PcSecClient cli;
    PcSecToken t;
    uint8_t req[kSecRequestBytes], ch[kSecChallengeBytes], rsp[kSecResponseBytes], salt[kSecSaltBytes];
    uint64_t now = PlatNetNowNs();
    int n, r;
    memset(cp, 0, sizeof *cp);
    if (PcSecClientInit(&cli, tok) < 0 || (n = PcSecClientHandshake(&cli, req)) != kSecRequestBytes) {
        return -1;
    }
    if ((r = PcSecServerRequest(sv, st, req, n, from, &t, salt)) != 0) {
        return r;
    }
    if (PcSecServerChallenge(sv, &t, salt, from, now, ch) != kSecChallengeBytes
        || !PcSecClientTake(&cli, cp, ch, kSecChallengeBytes) || cli.state != kSecCliResponse
        || PcSecClientHandshake(&cli, rsp) != kSecResponseBytes
        || PcSecServerResponse(sv, st, rsp, kSecResponseBytes, from, now, sp) != 0) {
        return -1;
    }
    if (reqOut) {
        memcpy(reqOut, req, sizeof req);
    }
    if (rspOut) {
        memcpy(rspOut, rsp, sizeof rsp);
    }
    return 0;
}

/** The secure layer in memory: tokens, the handshake, DATA, the replay window, every refusal. */
void UnitTests()
{
    PcSecServer sv;
    PcSecStats st;
    PcSecPeer cp, sp, tmp;
    PcSecToken pt, t;
    PcSecClient cli;
    PlatNetAddr from, other;
    uint8_t tok[kSecTokenBytes], tok2[kSecTokenBytes], req[kSecRequestBytes], rsp[kSecResponseBytes];
    uint8_t buf[kNetWireMax], plain[kNetWireMax], copy[kNetWireMax], salt[kSecSaltBytes], den[kSecDeniedBytes];
    const char msg[] = "the quick brown fox";
    int n, i, bad = 0;
    uint64_t now = PlatNetNowNs();
    TestServer(&sv, 7, 7777);
    memset(&st, 0, sizeof st);
    PlatNetResolve("127.0.0.1", 40000, &from);
    PlatNetResolve("127.0.0.1", 40001, &other);
    SCHECK(kSecChallengeBytes <= kSecRequestBytes && kSecDeniedBytes <= kSecRequestBytes,
           "a reply larger than the request: challenge %d, denied %d, request %d", (int)kSecChallengeBytes,
           (int)kSecDeniedBytes, (int)kSecRequestBytes);
    // tokens: issue, parse, the file form
    SCHECK(Token(sv.key, 7777, 1, 7, 60, tok) == 0 && PcSecTokenParse(tok, &pt) == 0 && pt.slot == 1
           && pt.raceId == 7 && pt.numAddrs == 1 && pt.addr[0].port == 7777 && pt.expiry > PcSecUnixNow(),
           "token issue / parse");
    SCHECK(PcSecKeyGenerate("sectest_key.txt") == 0 && PcSecKeyLoad("sectest_key.txt", tmp.tx) == 0
           && PcSecTokenSave("sectest_token.txt", tok) == 0 && PcSecTokenLoad("sectest_token.txt", tok2) == 0
           && !memcmp(tok, tok2, sizeof tok), "key / token files");
    remove("sectest_key.txt");
    remove("sectest_token.txt");
    // the handshake, then DATA both ways
    SCHECK(Handshake(&sv, &st, tok, &from, &cp, &sp, req, rsp) == 0 && sp.slot == 1 && sp.playerId == 501,
           "handshake");
    n = PcSecSeal(&cp, &st, msg, sizeof msg, buf);
    SCHECK(n == (int)sizeof msg + kSecDataOverhead && PcSecOpen(&sp, &st, buf, n, plain) == (int)sizeof msg
           && !memcmp(plain, msg, sizeof msg), "c2s DATA");
    SCHECK(PcSecOpen(&sp, &st, buf, n, plain) < 0 && st.replayed == 1, "a replayed DATA");
    n = PcSecSeal(&sp, &st, msg, sizeof msg, buf);
    SCHECK(PcSecOpen(&cp, &st, buf, n, plain) == (int)sizeof msg, "s2c DATA");
    SCHECK(PcSecOpen(&sp, &st, buf, n, plain) < 0, "a DATA opened with the other direction's key");
    // every byte of a DATA modified: refused, and the original still opens
    n = PcSecSeal(&cp, &st, msg, sizeof msg, buf);
    for (i = 0; i < n; i++) {
        memcpy(copy, buf, (size_t)n);
        copy[i] ^= (uint8_t)(1u << (Rnd() & 7));
        bad += PcSecOpen(&sp, &st, copy, n, plain) >= 0;
    }
    SCHECK(bad == 0 && PcSecOpen(&sp, &st, buf, n, plain) == (int)sizeof msg, "%d modified DATA opened", bad);
    // older than the window
    n = PcSecSeal(&cp, &st, msg, sizeof msg, buf);
    memcpy(copy, buf, (size_t)n);
    for (i = 0; i < kSecReplayWindow + 4; i++) {
        int m = PcSecSeal(&cp, &st, msg, sizeof msg, buf);
        PcSecOpen(&sp, &st, buf, m, plain);
    }
    SCHECK(PcSecOpen(&sp, &st, copy, n, plain) < 0, "a DATA older than the replay window");
    // the response: from another address, late, forged
    SCHECK(PcSecServerResponse(&sv, &st, rsp, sizeof rsp, &other, now, &tmp) < 0 && st.badChallenge == 1,
           "a response from another address");
    SCHECK(PcSecServerResponse(&sv, &st, rsp, sizeof rsp, &from, now + 11000000000ull, &tmp) < 0
           && st.staleChallenge == 1, "a late response");
    rsp[60] ^= 4;
    SCHECK(PcSecServerResponse(&sv, &st, rsp, sizeof rsp, &from, now, &tmp) < 0 && st.badChallenge == 2,
           "a forged response");
    // the request: refusals
    SCHECK(Token(sv.key, 7777, 0, 7, -5, tok2) == 0 && Handshake(&sv, &st, tok2, &from, &cp, &sp, 0, 0)
           == kSecDenyExpired, "an expired token");
    SCHECK(Token(sv.key, 7778, 0, 7, 60, tok2) == 0 && Handshake(&sv, &st, tok2, &from, &cp, &sp, 0, 0)
           == kSecDenyServer, "a token for another server");
    SCHECK(Token(sv.key, 7777, 0, 8, 60, tok2) == 0 && Handshake(&sv, &st, tok2, &from, &cp, &sp, 0, 0)
           == kSecDenyRace, "a token for another race");
    SCHECK(Token(sv.key, 7777, 4, 7, 60, tok2) == 0 && Handshake(&sv, &st, tok2, &from, &cp, &sp, 0, 0)
           == kSecDenySlot, "a token for a slot the race lacks");
    SCHECK(Token(sv.key, 7777, -1, 7, 60, tok2) == 0 && Handshake(&sv, &st, tok2, &from, &cp, &sp, 0, 0) == 0
           && sp.slot == 0xFF, "a spectator's token");
    {
        uint8_t k2[kSecKeyBytes];
        PcSecRandom(k2, sizeof k2);
        SCHECK(Token(k2, 7777, 0, 7, 60, tok2) == 0 && Handshake(&sv, &st, tok2, &from, &cp, &sp, 0, 0) < 0
               && st.badToken == 1, "a token sealed with another key");
    }
    memcpy(copy, req, sizeof req);
    copy[100] ^= 1;
    SCHECK(PcSecServerRequest(&sv, &st, copy, sizeof req, &from, &t, salt) < 0 && st.badToken == 2,
           "a modified token");
    memcpy(copy, req, sizeof req);
    copy[10] ^= 1;              // the expiry (in the private part's associated data)
    SCHECK(PcSecServerRequest(&sv, &st, copy, sizeof req, &from, &t, salt) < 0 && st.badToken == 3,
           "a token with its expiry changed");
    SCHECK(PcSecServerRequest(&sv, &st, req, 200, &from, &t, salt) < 0 && st.badRequest == 1, "a short request");
    // a denial reaches the client
    SCHECK(Token(sv.key, 7777, 0, 9, 60, tok2) == 0 && PcSecClientInit(&cli, tok2) == 0
           && PcSecClientHandshake(&cli, req) == kSecRequestBytes
           && PcSecServerRequest(&sv, &st, req, kSecRequestBytes, &from, &t, salt) == kSecDenyRace
           && PcSecServerDenied(&t, kSecDenyRace, den) == kSecDeniedBytes
           && PcSecClientTake(&cli, &tmp, den, sizeof den) && cli.state == kSecCliDenied && cli.deny == kSecDenyRace,
           "the client reads a denial");
    fprintf(stderr, "[selftest] secure unit tests: %s\n", gSecFails ? "FAILED" : "OK");
}

// ---- over UDP: the real session as a secure server, clients behind a relay ----------------------------------------

/** A relay between one client and the server: records the client's newest DATA and RESPONSE, can hold one. */
struct Relay {
    int sock;
    PlatNetAddr srv, cli;
    int haveCli;
    uint8_t lastData[kNetWireMax], lastResp[kSecResponseBytes], held[kNetWireMax];
    int lastDataN, haveResp, hold, heldN;
};

/** Forwards what arrived at relay @p r (client <-> server), recording, or holding back, the client's packets. */
void RelayPump(Relay* r)
{
    uint8_t d[kNetWireMax];
    PlatNetAddr a;
    int n;
    while ((n = PlatUdpRecv(r->sock, &a, d, sizeof d)) > 0) {
        if (a.ip == r->srv.ip && a.port == r->srv.port) {
            if (r->haveCli) {
                PlatUdpSend(r->sock, &r->cli, d, n);
            }
            continue;
        }
        r->cli = a;
        r->haveCli = 1;
        if (d[0] == kSecData && n > kSecDataOverhead) {
            if (r->hold && !r->heldN) {
                memcpy(r->held, d, (size_t)n);
                r->heldN = n;
                continue;           // held back: the test sends it later
            }
            memcpy(r->lastData, d, (size_t)n);
            r->lastDataN = n;
        } else if (d[0] == kSecResponse && n == kSecResponseBytes) {
            memcpy(r->lastResp, d, (size_t)n);
            r->haveResp = 1;
        }
        PlatUdpSend(r->sock, &r->srv, d, n);
    }
}

/** Polls the server, the clients and the relays for @p ms (or until @p until says so). */
void Pump(PcNetServer* s, PcNetClient** c, int nc, Relay** r, int nr, int ms, int (*until)(PcNetClient**, int))
{
    uint64_t end = PlatNetNowNs() + (uint64_t)ms * 1000000ull;
    int i;
    while (PlatNetNowNs() < end) {
        PcNetServerPoll(s, PlatNetNowNs());
        for (i = 0; i < nc; i++) {
            PcNetClientPoll(c[i], PlatNetNowNs());
        }
        for (i = 0; i < nr; i++) {
            RelayPump(r[i]);
        }
        if (until && until(c, nc)) {
            return;
        }
        PlatNetSleepUs(500);
    }
}

/** Pump's stop: no client of @p c (@p n) still connecting. */
int AllSettled(PcNetClient** c, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        if (c[i]->state == kNetConnecting) {
            return 0;
        }
    }
    return 1;
}

/** A client of the test server at @p addr with token @p tok, build / data @p b / @p d. */
PcNetClient* NewClient(const char* addr, const uint8_t* tok, uint32_t b, uint32_t d)
{
    PcNetClient* c = (PcNetClient*)calloc(1, sizeof(PcNetClient));
    if (!c || PcNetClientOpen(c, addr, b, d, -1, NULL) < 0 || (tok && PcNetClientSecure(c, tok) < 0)) {
        free(c);
        return NULL;
    }
    return c;
}

/** Shuts client @p c down and frees it (NULL: nothing). */
void FreeClient(PcNetClient* c)
{
    if (c) {
        PcNetClientShutdown(c);
        free(c);
    }
}

/** The real session as a secure server over loopback UDP: each attack and refusal counted, good clients served. */
void RejectTests()
{
    PcSecServer sv;
    PcNetServerCfg cfg;
    PcNetServer* s = (PcNetServer*)calloc(1, sizeof(PcNetServer));
    PcNetSimCfg none;
    Relay rel;
    Relay* rp = &rel;
    PcNetClient* c[8];
    uint8_t tok[8][kSecTokenBytes], d[kNetWireMax];
    char addr[32], relAddr[32], why[160];
    PlatNetAddr any;
    const PcSecStats* st;
    int port, x, i, fails0 = gSecFails;
    uint32_t before;
    memset(&none, 0, sizeof none);
    memset(&cfg, 0, sizeof cfg);
    memset(c, 0, sizeof c);
    PlatNetResolve("127.0.0.1", 0, &cfg.bind);
    TestServer(&sv, 42, 0);
    cfg.numSlots = 2;
    cfg.slotRider[1] = 1;
    cfg.buildId = 0xB1Du;
    cfg.dataHash = 0xDA7Au;
    cfg.raceId = 42;
    cfg.desc = "selftest race\n";
    cfg.sim = &none;
    cfg.sec = &sv;
    if (!s || PcNetServerOpen(s, &cfg) < 0) {
        SCHECK(0, "secure server open");
        return;
    }
    st = &s->tr.secSt;
    port = PlatUdpLocalPort(s->tr.sock);
    PlatNetResolve("127.0.0.1", port, &s->tr.secSrv->pub);
    snprintf(addr, sizeof addr, "127.0.0.1:%d", port);
    memset(&rel, 0, sizeof rel);
    any.ip = 0x7F000001u;
    any.port = 0;
    rel.sock = PlatUdpOpen(&any);
    rel.srv = s->tr.secSrv->pub;
    snprintf(relAddr, sizeof relAddr, "127.0.0.1:%d", PlatUdpLocalPort(rel.sock));
    x = PlatUdpOpen(&any);      // another source: a socket with no connection on the server
    for (i = 0; i < 8; i++) {
        Token(sv.key, port, i == 1 ? 1 : 0, i == 4 ? 43 : 42, i == 3 ? -30 : 600, tok[i]);
    }
    Token(sv.key, port + 1, 0, 42, 600, tok[5]);   // another server's port
    // a good client behind the relay
    c[0] = NewClient(relAddr, tok[0], 0xB1Du, 0xDA7Au);
    Pump(s, c, 1, &rp, 1, 3000, AllSettled);
    SCHECK(c[0] && c[0]->state == kNetAccepted && c[0]->acc.slot == 0, "the good client: state %d",
           c[0] ? c[0]->state : -1);
    Pump(s, c, 1, &rp, 1, 300, NULL);
    // a replayed packet
    before = st->replayed;
    PlatUdpSend(rel.sock, &rel.srv, rel.lastData, rel.lastDataN);
    Pump(s, c, 1, &rp, 1, 50, NULL);
    SCHECK(rel.lastDataN > 0 && st->replayed == before + 1, "a replayed DATA: replayed %u -> %u", before,
           st->replayed);
    // a modified byte (a datagram held back, sent modified, then as it was)
    rel.hold = 1;
    Pump(s, c, 1, &rp, 1, 400, NULL);
    before = st->badMac;
    memcpy(d, rel.held, (size_t)rel.heldN);
    d[9 + rel.heldN / 3] ^= 0x10;
    PlatUdpSend(rel.sock, &rel.srv, d, rel.heldN);
    Pump(s, c, 1, &rp, 1, 50, NULL);
    SCHECK(rel.heldN > 0 && st->badMac == before + 1, "a modified DATA: bad MAC %u -> %u", before, st->badMac);
    PlatUdpSend(rel.sock, &rel.srv, rel.held, rel.heldN);
    rel.hold = 0;
    // a spoofed source: the client's DATA and its response from another address
    before = st->unknownAddr;
    PlatUdpSend(x, &rel.srv, rel.lastData, rel.lastDataN);
    Pump(s, c, 1, &rp, 1, 50, NULL);
    SCHECK(st->unknownAddr == before + 1, "DATA from a source with no connection: %u -> %u", before, st->unknownAddr);
    before = st->badChallenge;
    PlatUdpSend(x, &rel.srv, rel.lastResp, kSecResponseBytes);
    Pump(s, c, 1, &rp, 1, 50, NULL);
    SCHECK(rel.haveResp && st->badChallenge == before + 1, "a response from another address: %u -> %u", before,
           st->badChallenge);
    // a plain packet, a forged token
    before = st->plain;
    memset(d, 0, 64);
    memcpy(d, "S3N1", 4);
    PlatUdpSend(x, &rel.srv, d, 40);
    before = st->badToken;
    d[0] = kSecRequest;
    for (i = 1; i < kSecRequestBytes; i++) {
        d[i] = (uint8_t)Rnd();
    }
    memcpy(d + 1, "\x53\x53\x58\x33\x01\x00\x00\x00", 8);
    PlatUdpSend(x, &rel.srv, d, kSecRequestBytes);
    Pump(s, c, 1, &rp, 1, 50, NULL);
    SCHECK(st->plain >= 1 && st->badToken == before + 1, "a plain packet / a forged token: plain %u, bad token %u",
           st->plain, st->badToken);
    // refused tokens and connects: each client fails with its reason
    c[1] = NewClient(addr, tok[3], 0xB1Du, 0xDA7Au);    // expired
    c[2] = NewClient(addr, tok[4], 0xB1Du, 0xDA7Au);    // another race
    c[3] = NewClient(addr, tok[5], 0xB1Du, 0xDA7Au);    // another server
    c[4] = NewClient(addr, tok[1], 0xBADu, 0xDA7Au);    // another build
    Pump(s, c, 5, &rp, 1, 4000, AllSettled);
    SCHECK(c[1]->state == kNetFailed && c[1]->denied == kSecDenyExpired, "expired: state %d, denied %d", c[1]->state,
           c[1]->denied);
    SCHECK(c[2]->state == kNetFailed && c[2]->denied == kSecDenyRace, "another race: %d", c[2]->denied);
    SCHECK(c[3]->state == kNetFailed && c[3]->denied == kSecDenyServer, "another server: %d", c[3]->denied);
    SCHECK(c[4]->state == kNetFailed && c[4]->rejectReason == kNetRejectBuild && c[4]->rej.buildId == 0xB1Du,
           "another build: state %d, reason %d", c[4]->state, c[4]->rejectReason);
    for (i = 1; i <= 4; i++) {
        fprintf(stderr, "[selftest]   refused client %d: %s\n", i, PcNetClientFailText(c[i], why, sizeof why));
        FreeClient(c[i]);
        c[i] = NULL;
    }
    c[1] = NewClient(addr, tok[1], 0xB1Du, 0xBADu);     // other data
    Pump(s, c, 2, &rp, 1, 4000, AllSettled);
    SCHECK(c[1]->state == kNetFailed && c[1]->rejectReason == kNetRejectData && c[1]->rej.dataHash == 0xDA7Au,
           "other data: state %d, reason %d", c[1]->state, c[1]->rejectReason);
    fprintf(stderr, "[selftest]   refused client 5: %s\n", PcNetClientFailText(c[1], why, sizeof why));
    FreeClient(c[1]);
    // a plain client never gets in
    c[1] = NewClient(addr, NULL, 0xB1Du, 0xDA7Au);
    Pump(s, c, 2, &rp, 1, 600, NULL);
    SCHECK(c[1]->state == kNetConnecting, "a plain client against a secure server: state %d", c[1]->state);
    FreeClient(c[1]);
    // the second slot's good client still gets in, and the first is still served
    c[1] = NewClient(addr, tok[1], 0xB1Du, 0xDA7Au);
    Pump(s, c, 2, &rp, 1, 3000, AllSettled);
    SCHECK(c[1]->state == kNetAccepted && c[1]->acc.slot == 1 && c[0]->state == kNetAccepted,
           "the good clients after the refusals: %d, %d", c[1]->state, c[0]->state);
    {
        char line[2000];
        PcNetServerReport(s, line, sizeof line);
        fprintf(stderr, "[selftest]   server %s\n", line);
    }
    FreeClient(c[0]);
    FreeClient(c[1]);
    PlatUdpClose(x);
    PlatUdpClose(rel.sock);
    PcNetServerShutdown(s);
    free(s);
    fprintf(stderr, "[selftest] secure rejection tests: %s\n", gSecFails == fails0 ? "OK" : "FAILED");
}

// ---- the fuzz -------------------------------------------------------------------------------------------------------

/** A random length: mostly the seed's, sometimes anything up to kNetWireMax. */
int FuzzLen(int seedLen)
{
    uint32_t r = Rnd() % 10;
    return r < 6 ? seedLen : r < 8 ? (int)(Rnd() % (seedLen + 1)) : (int)(Rnd() % kNetWireMax);
}

/** @p out: a mutation of @p seed (bit flips, byte sets, a splice of random bytes) or random bytes. */
int Mutate(const uint8_t* seed, int seedLen, uint8_t* out)
{
    int n = FuzzLen(seedLen), i, k;
    if (Rnd() % 8 == 0) {
        for (i = 0; i < n; i++) {
            out[i] = (uint8_t)Rnd();
        }
        return n;
    }
    for (i = 0; i < n; i++) {
        out[i] = i < seedLen ? seed[i] : (uint8_t)Rnd();
    }
    for (k = 1 + (int)(Rnd() % 4); k > 0 && n > 0; k--) {
        int at = (int)(Rnd() % (uint32_t)n);
        uint32_t how = Rnd() % 3;
        out[at] = how == 0 ? (uint8_t)(out[at] ^ (1u << (Rnd() & 7))) : how == 1 ? (uint8_t)Rnd()
                  : (uint8_t)(how == 2 ? 0xFF : 0);
    }
    return n;
}

/** The session decoders on @p d (as PcNetServerPoll and PcNetClientPoll read a message). */
void Decode(const uint8_t* d, int n)
{
    static PcNetAcceptMsg acc;
    static PcNetInputMsg in;
    static PcNetFrameMsg fr;
    static PcNetDesyncMsg ds;
    PcNetLoadStateMsg ls;
    PcNetGoMsg go;                  // round OL3
    uint8_t watchers[kNetRiders];   // round SV1
    PcNetBuf b;
    memset(&ls, 0, sizeof ls);
    PcNetClock k;
    PcNetConnectMsg cm;
    PcNetRejectMsg rj;
    PcNetStartMsg sm;
    int32_t t;
    int r;
    PcNetBufInit(&b, (void*)d, n, n);
    switch (PcNetReadHead(&b, &k)) {
    case kNetMsgConnect: PcNetReadConnect(&b, &cm); break;
    case kNetMsgAccept: PcNetReadAccept(&b, &acc); break;
    case kNetMsgReject: PcNetReadReject(&b, &rj); break;
    case kNetMsgStart: PcNetReadStart(&b, &sm); break;
    case kNetMsgInput: PcNetReadInput(&b, &in); break;
    case kNetMsgFrame: PcNetReadFrame(&b, &fr); break;
    case kNetMsgBye: PcNetReadBye(&b, &r); break;
    case kNetMsgCaughtUp: PcNetReadCaughtUp(&b, &t); break;
    case kNetMsgDesync: PcNetReadDesync(&b, &ds); break;
    case kNetMsgLoading: PcNetReadLoading(&b, &r); break;
    case kNetMsgLoadState: PcNetReadLoadState(&b, &ls); break;
    case kNetMsgGo: PcNetReadGo(&b, &go); break;
    case kNetMsgWatch: PcNetReadWatch(&b, &r); break;           // round SV1
    case kNetMsgWatchers: PcNetReadWatchers(&b, watchers); break;
    case kNetMsgRestartReq: PcNetReadRestartReq(&b, &r); break;  // round SR1
    case kNetMsgJoin: {                                         // round K12b
        static PcNetJoinMsg jm;
        PcNetReadJoin(&b, &jm);
        break;
    }
    default: break;
    }
}

} // namespace

/** The secure layer's unit and rejection tests. @return the failed checks */
int PcSecSelfTest(void)
{
    gSecFails = 0;
    if (!PcSecAvailable()) {
        fprintf(stderr, "[selftest] secure tests: no crypto in this build (Monocypher): skipped\n");
        return 0;
    }
    UnitTests();
    RejectTests();
    return gSecFails;
}

/**
 * The parser fuzz for @p seconds: random and mutated packets (seeds: a real handshake, DATA and every session
 * message) into the decoders and the secure functions in memory, then into a secure and a plain server over UDP.
 * @return the failed checks (a crash is the failure the fuzz looks for; ASan / UBSan builds see more)
 */
int PcSecFuzz(int seconds)
{
    enum { kSeeds = 18 };           // (round OL3: the GO's seed; K12b: JOIN's)
    static uint8_t seed[kSeeds][kNetWireMax];
    static int seedLen[kSeeds];
    PcSecServer sv;
    PcSecStats st;
    PcSecPeer cp, sp, tmp;
    PcSecClient cli;
    PcSecToken t;
    PlatNetAddr from;
    uint8_t tok[kSecTokenBytes], d[kNetWireMax], plain[kNetWireMax], salt[kSecSaltBytes];
    uint64_t end, inMem = 0, overUdp = 0, t0 = PlatNetNowNs();
    int ns = 0, i;
    gSecFails = 0;
    gRng = (uint32_t)t0 | 1u;
    fprintf(stderr, "[selftest] fuzz: %d s, random seed %08x\n", seconds, gRng);
    memset(&st, 0, sizeof st);
    PlatNetResolve("127.0.0.1", 40000, &from);
    TestServer(&sv, 7, 7777);
    if (PcSecAvailable()) {
        Token(sv.key, 7777, 0, 7, 600, tok);
        Handshake(&sv, &st, tok, &from, &cp, &sp, seed[0], seed[1]);
        seedLen[0] = kSecRequestBytes;
        seedLen[1] = kSecResponseBytes;
        PcSecClientInit(&cli, tok);
        PcSecClientHandshake(&cli, d);
        PcSecServerRequest(&sv, &st, d, kSecRequestBytes, &from, &t, salt);
        seedLen[2] = PcSecServerChallenge(&sv, &t, salt, &from, PlatNetNowNs(), seed[2]);
        seedLen[3] = PcSecServerDenied(&t, kSecDenyRace, seed[3]);
        ns = 4;
    }
    {
        // the session's messages (plain): every kind, encoded as the session does
        PcNetBuf b;
        PcNetClock k = {1, 2, 3};
        PcNetConnectMsg cm = {kNetProtocolVersion, 1, 2, 3, -1, 0, 0};
        static PcNetAcceptMsg acc;
        static PcNetInputMsg in;
        static PcNetFrameMsg fr;
        static PcNetDesyncMsg ds;
        PcNetRejectMsg rj = {1, 2, 3, 4};
        PcNetStartMsg sm = {5, 16683333, 0};
        PcNetLoadStateMsg ls;
        memset(&ls, 0, sizeof ls);
        acc.descLen = 20;
        acc.partLen = 20;           // round N8: the whole descriptor in this accept's part
        memcpy(acc.desc, "ssx3race 1\nlocation 0", 20);
        acc.numSlots = 2;
        in.count = 5;
        in.firstTick = 10;
        fr.numSlots = 2;
        fr.count = 6;
        fr.numHashes = 2;
        ds.numGroups = 58;
#define SEED(expr)                                                                                                    \
        PcNetBufInit(&b, seed[ns] + kNetHeaderBytes, kNetMaxPacket, 0);                                              \
        memcpy(seed[ns], "S3N1", 4);                                                                                  \
        seedLen[ns] = kNetHeaderBytes + (expr);                                                                       \
        ns++;
        SEED(PcNetWriteConnect(&b, &k, &cm))
        SEED(PcNetWriteAccept(&b, &k, &acc))
        SEED(PcNetWriteReject(&b, &k, &rj))
        SEED(PcNetWriteStart(&b, &k, &sm))
        SEED(PcNetWriteInput(&b, &k, &in))
        SEED(PcNetWriteFrame(&b, &k, &fr))
        SEED(PcNetWriteDesync(&b, &k, &ds))
        SEED(PcNetWriteReady(&b, &k))
        SEED(PcNetWriteEndReq(&b, &k))
        SEED(PcNetWriteRestartReq(&b, &k, 2))
        {
            static PcNetJoinMsg jm;
            jm.kind = kNetJoinData;
            jm.stream = 2;
            jm.a = 3000;
            jm.len = 40;
            SEED(PcNetWriteJoin(&b, &k, &jm))
        }
        SEED(PcNetWriteLoading(&b, &k, 50))
        ls.numSlots = 6;
        ls.deadlineMs = 9000;
        SEED(PcNetWriteLoadState(&b, &k, &ls))
        PcNetGoMsg gm = {123456789u, kNetGoAll};
        SEED(PcNetWriteGo(&b, &k, &gm))
#undef SEED
    }
    if (PcSecAvailable()) {
        seedLen[ns] = PcSecSeal(&cp, &st, seed[5] + kNetHeaderBytes, seedLen[5] - kNetHeaderBytes, seed[ns]);
        ns++;
    }
    // in memory, two thirds of the time
    end = t0 + (uint64_t)seconds * 666666666ull;
    while (PlatNetNowNs() < end) {
        for (i = 0; i < 2000; i++, inMem++) {
            int k = (int)(Rnd() % (uint32_t)ns), n = Mutate(seed[k], seedLen[k], d);
            if (n > kNetHeaderBytes) {
                Decode(d + kNetHeaderBytes, n - kNetHeaderBytes);
            }
            Decode(d, n);
            if (PcSecAvailable() && n > 0) {
                PcSecServerRequest(&sv, &st, d, n, &from, &t, salt);
                PcSecServerResponse(&sv, &st, d, n, &from, PlatNetNowNs(), &tmp);
                PcSecOpen(&sp, &st, d, n, plain);
                PcSecOpen(&cp, &st, d, n, plain);
                if (PcSecClientTake(&cli, &tmp, d, n) && cli.state == kSecCliDenied) {
                    PcSecClientInit(&cli, tok);     // (a lucky denial: start again)
                }
            }
        }
    }
    SCHECK(st.opened < 64 + 4, "fuzz: %u mutated DATA opened", (unsigned)st.opened);
    // over UDP: a secure and a plain server, then good clients
    {
        PcNetServerCfg cfg;
        PcNetServer* s[2];
        PcNetSimCfg none;
        PcNetClient* c[2];
        PlatNetAddr any, to[2];
        int sock[4], j, port[2];
        uint8_t tk[kSecTokenBytes];
        char addr[32], line[2400];
        memset(&none, 0, sizeof none);
        any.ip = 0x7F000001u;
        any.port = 0;
        for (j = 0; j < 2; j++) {
            s[j] = (PcNetServer*)calloc(1, sizeof(PcNetServer));
            memset(&cfg, 0, sizeof cfg);
            PlatNetResolve("127.0.0.1", 0, &cfg.bind);
            cfg.numSlots = 2;
            cfg.slotRider[1] = 1;
            cfg.buildId = 0xB1Du;
            cfg.dataHash = 0xDA7Au;
            cfg.raceId = 7;
            cfg.desc = "selftest race\n";
            cfg.sim = &none;
            cfg.sec = j == 0 && PcSecAvailable() ? &sv : NULL;
            if (!s[j] || PcNetServerOpen(s[j], &cfg) < 0) {
                SCHECK(0, "fuzz: server open");
                return gSecFails;
            }
            port[j] = PlatUdpLocalPort(s[j]->tr.sock);
            PlatNetResolve("127.0.0.1", port[j], &to[j]);
            if (cfg.sec) {
                s[j]->tr.secSrv->pub = to[j];
            }
        }
        for (j = 0; j < 4; j++) {
            sock[j] = PlatUdpOpen(&any);
        }
        end = PlatNetNowNs() + (uint64_t)seconds * 333333333ull;
        while (PlatNetNowNs() < end) {
            for (i = 0; i < 200; i++, overUdp++) {
                int k = (int)(Rnd() % (uint32_t)ns), n = Mutate(seed[k], seedLen[k], d);
                if (n > 0) {
                    PlatUdpSend(sock[Rnd() & 3], &to[Rnd() & 1], d, n);
                }
            }
            for (j = 0; j < 2; j++) {
                PcNetServerPoll(s[j], PlatNetNowNs());
            }
            for (j = 0; j < 4; j++) {
                while (PlatUdpRecv(sock[j], &from, d, sizeof d) > 0) {
                }
            }
        }
        for (j = 0; j < 2; j++) {
            snprintf(addr, sizeof addr, "127.0.0.1:%d", port[j]);
            if (j == 0 && PcSecAvailable()) {
                Token(sv.key, port[0], 1, 7, 600, tk);
            }
            c[j] = NewClient(addr, j == 0 && PcSecAvailable() ? tk : NULL, 0xB1Du, 0xDA7Au);
            for (i = 0; i < 3000 && c[j] && c[j]->state == kNetConnecting; i++) {
                PcNetServerPoll(s[j], PlatNetNowNs());
                PcNetClientPoll(c[j], PlatNetNowNs());
                PlatNetSleepUs(1000);
            }
            SCHECK(c[j] && c[j]->state == kNetAccepted, "fuzz: a good client of the %s server after the fuzz: %d",
                   j ? "plain" : "secure", c[j] ? c[j]->state : -1);
            PcNetServerReport(s[j], line, sizeof line);
            fprintf(stderr, "[selftest]   fuzzed %s server: %.300s\n", j ? "plain" : "secure", line);
            FreeClient(c[j]);
            PcNetServerShutdown(s[j]);
            free(s[j]);
        }
        for (j = 0; j < 4; j++) {
            PlatUdpClose(sock[j]);
        }
    }
    fprintf(stderr, "[selftest] fuzz: %llu packets in memory, %llu over UDP in %.1f s: %s\n",
            (unsigned long long)inMem, (unsigned long long)overUdp, (PlatNetNowNs() - t0) / 1e9,
            gSecFails ? "FAILED" : "OK (no crash)");
    return gSecFails;
}
