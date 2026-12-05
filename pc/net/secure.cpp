// pc/net/secure.cpp: connect tokens and authenticated encryption for the online session (round N3A; pc/net/secure.h,
// notes/online/TOKENS.md). Host build only. Every byte layout here is TOKENS.md's; all integers little-endian.
#include "secure.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

#ifndef HOST_MONOCYPHER
#define HOST_MONOCYPHER 0       // host_build.py sets it to 1 when refs/toolchains/monocypher is there
#endif
#if HOST_MONOCYPHER
#include <monocypher.h>
#endif

namespace {

const char kTokenMagic[8] = {'S', 'S', 'X', '3', 'T', 'O', 'K', '1'};
const char kChallengeMagic[8] = {'S', 'S', 'X', '3', 'C', 'H', 'L', '1'};

/** Little-endian stores and loads (the wire and token formats), and an address as 6 bytes. */
void Put16(uint8_t* p, unsigned int v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

void Put32(uint8_t* p, uint32_t v)
{
    Put16(p, v & 0xFFFFu);
    Put16(p + 2, v >> 16);
}

void Put64(uint8_t* p, uint64_t v)
{
    Put32(p, (uint32_t)v);
    Put32(p + 4, (uint32_t)(v >> 32));
}

unsigned int Get16(const uint8_t* p)
{
    return p[0] | (p[1] << 8);
}

uint32_t Get32(const uint8_t* p)
{
    return Get16(p) | ((uint32_t)Get16(p + 2) << 16);
}

uint64_t Get64(const uint8_t* p)
{
    return Get32(p) | ((uint64_t)Get32(p + 4) << 32);
}

/** An address as 6 bytes: the IPv4 number (127.0.0.1 = 0x7F000001), then the port. */
void PutAddr(uint8_t* p, const PlatNetAddr* a)
{
    Put32(p, a->ip);
    Put16(p + 4, a->port);
}

void GetAddr(const uint8_t* p, PlatNetAddr* a)
{
    a->ip = Get32(p);
    a->port = (unsigned short)Get16(p + 4);
}

/** The associated data of every handshake and DATA packet: the kind byte and the protocol id. */
void PacketAd(uint8_t kind, uint8_t ad[9])
{
    ad[0] = kind;
    Put64(ad + 1, kSecProtocolId);
}

/** The private part's associated data: the magic, the protocol id and the expiry (so neither can be changed). */
void TokenAd(uint64_t protocolId, uint64_t expiry, uint8_t ad[24])
{
    memcpy(ad, kTokenMagic, 8);
    Put64(ad + 8, protocolId);
    Put64(ad + 16, expiry);
}

/** A DATA nonce: the sequence, the direction (0 c2s, 1 s2c), zeros. */
void DataNonce(uint64_t seq, uint8_t dir, uint8_t n[kSecNonceBytes])
{
    memset(n, 0, kSecNonceBytes);
    Put64(n, seq);
    n[8] = dir;
}

#if HOST_MONOCYPHER
void Seal(const uint8_t key[32], const uint8_t nonce[24], const uint8_t* ad, int adLen, const uint8_t* in, int n,
          uint8_t* out, uint8_t mac[16])
{
    crypto_aead_lock(out, mac, key, nonce, ad, (size_t)adLen, in, (size_t)n);
}

int Open(const uint8_t key[32], const uint8_t nonce[24], const uint8_t* ad, int adLen, const uint8_t* in, int n,
         const uint8_t mac[16], uint8_t* out)
{
    return crypto_aead_unlock(out, mac, key, nonce, ad, (size_t)adLen, in, (size_t)n);
}

void Wipe(void* p, int n)
{
    crypto_wipe(p, (size_t)n);
}

/** A connection key: BLAKE2b-256 keyed with the token's key over the label and both salts. */
void Derive(const uint8_t key[32], const char label[8], const uint8_t cSalt[16], const uint8_t sSalt[16],
            uint8_t out[32])
{
    uint8_t m[8 + 2 * kSecSaltBytes];
    memcpy(m, label, 8);
    memcpy(m + 8, cSalt, kSecSaltBytes);
    memcpy(m + 8 + kSecSaltBytes, sSalt, kSecSaltBytes);
    crypto_blake2b_keyed(out, 32, key, 32, m, sizeof m);
}
#else
void Seal(const uint8_t*, const uint8_t*, const uint8_t*, int, const uint8_t*, int, uint8_t*, uint8_t*)
{
}

int Open(const uint8_t*, const uint8_t*, const uint8_t*, int, const uint8_t*, int, const uint8_t*, uint8_t*)
{
    return -1;
}

void Wipe(void* p, int n)
{
    volatile uint8_t* v = (volatile uint8_t*)p;
    while (n-- > 0)
        *v++ = 0;
}

void Derive(const uint8_t*, const char*, const uint8_t*, const uint8_t*, uint8_t out[32])
{
    memset(out, 0, 32);
}
#endif

/** The connection keys from the token's keys and both salts; @p server: this side seals s2c. */
void SetKeys(PcSecPeer* p, const uint8_t c2s[32], const uint8_t s2c[32], const uint8_t cSalt[16],
             const uint8_t sSalt[16], int server)
{
    uint8_t kc[32], ks[32];
    Derive(c2s, "SSX3c2s1", cSalt, sSalt, kc);
    Derive(s2c, "SSX3s2c1", cSalt, sSalt, ks);
    memcpy(server ? p->tx : p->rx, ks, 32);
    memcpy(server ? p->rx : p->tx, kc, 32);
    p->txDir = (uint8_t)(server ? 1 : 0);
    memcpy(p->cSalt, cSalt, kSecSaltBytes);
    memcpy(p->sSalt, sSalt, kSecSaltBytes);
    // a monotonic start: a later connection of this process (other keys, or the same after a forgotten peer) never
    // seals under a sequence an earlier one used (a few packets a tick against a nanosecond clock)
    p->txSeq = PlatNetNowNs();
    p->rxMost = 0;
    memset(p->rxSeen, 0, sizeof p->rxSeen);
    p->on = 1;
    Wipe(kc, 32);
    Wipe(ks, 32);
}

/** A hex digit's value, or -1. */
int HexVal(int c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10
           : -1;
}

/** Reads @p n bytes written as 2n hex digits from @p s (stops at the first non-hex). @return 0, or -1 */
int FromHex(const char* s, uint8_t* out, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        int a = HexVal((unsigned char)s[2 * i]), b = a < 0 ? -1 : HexVal((unsigned char)s[2 * i + 1]);
        if (a < 0 || b < 0) {
            return -1;
        }
        out[i] = (uint8_t)(a << 4 | b);
    }
    return HexVal((unsigned char)s[2 * n]) < 0 ? 0 : -1;
}

/** @p n bytes as lowercase hex into @p out (2n + 1 chars). */
void ToHex(const uint8_t* in, int n, char* out)
{
    static const char kHex[] = "0123456789abcdef";
    int i;
    for (i = 0; i < n; i++) {
        out[2 * i] = kHex[in[i] >> 4];
        out[2 * i + 1] = kHex[in[i] & 15];
    }
    out[2 * n] = 0;
}

/** A whole small text file into @p buf (NUL-terminated). @return its length, or -1 */
int ReadSmall(const char* path, char* buf, int cap)
{
    FILE* f = path ? fopen(path, "rb") : NULL;
    int n;
    if (!f) {
        return -1;
    }
    n = (int)fread(buf, 1, (size_t)cap - 1, f);
    fclose(f);
    buf[n < 0 ? 0 : n] = 0;
    return n;
}

/** @p s past spaces, tabs and line ends. */
const char* SkipSpace(const char* s)
{
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') {
        s++;
    }
    return s;
}

} // namespace

extern "C" {

int PcSecAvailable(void)
{
    return HOST_MONOCYPHER ? 1 : 0;
}

int PcSecRandom(void* buf, int n)
{
#ifdef _WIN32
    return BCryptGenRandom(NULL, (PUCHAR)buf, (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0 ? 0 : -1;
#else
    int fd = open("/dev/urandom", O_RDONLY), got = 0;
    if (fd < 0) {
        return -1;
    }
    while (got < n) {
        ssize_t r = read(fd, (char*)buf + got, (size_t)(n - got));
        if (r <= 0) {
            break;
        }
        got += (int)r;
    }
    close(fd);
    return got == n ? 0 : -1;
#endif
}

uint64_t PcSecUnixNow(void)
{
    return (uint64_t)time(NULL);
}

int PcSecKeyLoad(const char* path, uint8_t key[kSecKeyBytes])
{
    char buf[256];
    if (ReadSmall(path, buf, sizeof buf) < 2 * kSecKeyBytes) {
        return -1;
    }
    return FromHex(SkipSpace(buf), key, kSecKeyBytes);
}

int PcSecKeyGenerate(const char* path)
{
    uint8_t key[kSecKeyBytes];
    char hex[2 * kSecKeyBytes + 1];
    FILE* f;
    if (PcSecRandom(key, sizeof key) < 0 || !(f = fopen(path, "wb"))) {
        return -1;
    }
    ToHex(key, kSecKeyBytes, hex);
    fprintf(f, "%s\n", hex);
    Wipe(key, sizeof key);
    Wipe(hex, sizeof hex);
    return fclose(f) == 0 ? 0 : -1;
}

int PcSecTokenIssue(const uint8_t key[kSecKeyBytes], const PcSecTokenSpec* spec, uint8_t out[kSecTokenBytes])
{
    uint8_t plain[kSecPrivPlain], ad[24], keys[2 * kSecKeyBytes], nonce[kSecNonceBytes];
    uint64_t now = PcSecUnixNow(), expiry, tokenId;
    int i;
    if (!PcSecAvailable() || spec->numAddrs < 1 || spec->numAddrs > kSecMaxAddrs || spec->slot < -1
        || spec->slot > 5 || PcSecRandom(keys, sizeof keys) < 0 || PcSecRandom(nonce, sizeof nonce) < 0
        || PcSecRandom(&tokenId, sizeof tokenId) < 0) {
        return -1;
    }
    expiry = (uint64_t)((int64_t)now + spec->validSeconds);
    memset(plain, 0, sizeof plain);
    Put64(plain, tokenId);
    Put64(plain + 8, spec->playerId);
    Put64(plain + 16, spec->raceId);
    plain[24] = (uint8_t)(spec->slot < 0 ? 0xFF : spec->slot);
    plain[25] = (uint8_t)(spec->slot < 0 ? kSecTokenSpectate : 0);
    plain[26] = (uint8_t)spec->numAddrs;
    for (i = 0; i < spec->numAddrs; i++) {
        PutAddr(plain + 28 + 6 * i, &spec->addr[i]);
    }
    memcpy(plain + 52, keys, 2 * kSecKeyBytes);
    memset(out, 0, kSecTokenBytes);
    memcpy(out, kTokenMagic, 8);
    Put64(out + 8, kSecProtocolId);
    Put64(out + 16, now);
    Put64(out + 24, expiry);
    memcpy(out + 32, nonce, kSecNonceBytes);
    TokenAd(kSecProtocolId, expiry, ad);
    Seal(key, nonce, ad, sizeof ad, plain, kSecPrivPlain, out + 56, out + 56 + kSecPrivPlain);
    out[200] = plain[26];
    out[201] = plain[24];
    out[202] = plain[25];
    out[203] = kSecTokenVersion;
    memcpy(out + 204, plain + 28, 6 * kSecMaxAddrs);
    memcpy(out + 228, keys, 2 * kSecKeyBytes);
    Put64(out + 292, spec->raceId);
    Put64(out + 300, spec->playerId);
    Wipe(plain, sizeof plain);
    Wipe(keys, sizeof keys);
    return 0;
}

int PcSecTokenParse(const uint8_t in[kSecTokenBytes], PcSecToken* t)
{
    int i;
    memset(t, 0, sizeof *t);
    if (memcmp(in, kTokenMagic, 8) || Get64(in + 8) != kSecProtocolId || in[203] != kSecTokenVersion
        || in[200] < 1 || in[200] > kSecMaxAddrs) {
        return -1;
    }
    t->protocolId = Get64(in + 8);
    t->createTime = Get64(in + 16);
    t->expiry = Get64(in + 24);
    memcpy(t->nonce, in + 32, kSecNonceBytes);
    memcpy(t->priv, in + 56, kSecPrivBytes);
    t->numAddrs = in[200];
    t->slot = in[201];
    t->flags = in[202];
    for (i = 0; i < t->numAddrs; i++) {
        GetAddr(in + 204 + 6 * i, &t->addr[i]);
    }
    memcpy(t->c2s, in + 228, kSecKeyBytes);
    memcpy(t->s2c, in + 260, kSecKeyBytes);
    t->raceId = Get64(in + 292);
    t->playerId = Get64(in + 300);
    return 0;
}

int PcSecTokenSave(const char* path, const uint8_t tok[kSecTokenBytes])
{
    char hex[2 * kSecTokenBytes + 1];
    FILE* f = fopen(path, "wb");
    if (!f) {
        return -1;
    }
    ToHex(tok, kSecTokenBytes, hex);
    fprintf(f, "ssx3-token %d %s\n", kSecTokenVersion, hex);
    return fclose(f) == 0 ? 0 : -1;
}

int PcSecTokenLoad(const char* path, uint8_t tok[kSecTokenBytes])
{
    char buf[2 * kSecTokenBytes + 64];
    const char* p;
    int v;
    if (ReadSmall(path, buf, sizeof buf) < 0) {
        return -1;
    }
    p = SkipSpace(buf);
    if (sscanf(p, "ssx3-token %d ", &v) != 1 || v != kSecTokenVersion) {
        return -1;
    }
    p = strchr(p + 11, ' ');
    return p ? FromHex(SkipSpace(p), tok, kSecTokenBytes) : -1;
}

int PcSecIssueMain(const char* spec)
{
    char buf[1024], keyPath[512] = "", outPath[512] = "";
    char* tok;
    uint8_t key[kSecKeyBytes], out[kSecTokenBytes];
    PcSecTokenSpec s;
    memset(&s, 0, sizeof s);
    s.validSeconds = 3600;
    snprintf(buf, sizeof buf, "%s", spec ? spec : "");
    for (tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        char* eq = strchr(tok, '=');
        const char* v = eq ? eq + 1 : "";
        if (eq) {
            *eq = 0;
        }
        if (!strcmp(tok, "key")) {
            snprintf(keyPath, sizeof keyPath, "%s", v);
        } else if (!strcmp(tok, "out")) {
            snprintf(outPath, sizeof outPath, "%s", v);
        } else if (!strcmp(tok, "race")) {
            s.raceId = strtoull(v, NULL, 0);
        } else if (!strcmp(tok, "player")) {
            s.playerId = strtoull(v, NULL, 0);
        } else if (!strcmp(tok, "expire")) {
            s.validSeconds = strtoll(v, NULL, 0);
        } else if (!strcmp(tok, "slot")) {
            s.slot = !strcmp(v, "spectate") ? -1 : atoi(v);
        } else if (!strcmp(tok, "server") && s.numAddrs < kSecMaxAddrs) {
            if (PlatNetParse(v, "127.0.0.1", &s.addr[s.numAddrs]) < 0) {
                fprintf(stderr, "[net] issue: bad server address '%s'\n", v);
                return 1;
            }
            s.numAddrs++;
        } else {
            fprintf(stderr, "[net] issue: unknown field '%s' (want key, race, server, slot, player, expire, out)\n",
                    tok);
            return 1;
        }
    }
    if (!PcSecAvailable()) {
        fprintf(stderr, "[net] issue: this build has no crypto (tools/port/fetch_deps.sh: Monocypher)\n");
        return 1;
    }
    if (PcSecKeyLoad(keyPath, key) < 0) {
        fprintf(stderr, "[net] issue: no key in '%s' (64 hex digits)\n", keyPath);
        return 1;
    }
    if (!*outPath || PcSecTokenIssue(key, &s, out) < 0 || PcSecTokenSave(outPath, out) < 0) {
        fprintf(stderr, "[net] issue: could not make the token (out=FILE, 1-4 server=, slot 0-5 or spectate)\n");
        Wipe(key, sizeof key);
        return 1;
    }
    Wipe(key, sizeof key);
    fprintf(stderr, "[net] issue: a token for race %llu, slot %d, player %llu, %d server(s), valid %lld s -> %s\n",
            (unsigned long long)s.raceId, s.slot, (unsigned long long)s.playerId, s.numAddrs,
            (long long)s.validSeconds, outPath);
    return 0;
}

int PcSecServerRequest(PcSecServer* s, PcSecStats* st, const uint8_t* d, int n, const PlatNetAddr* from,
                       PcSecToken* t, uint8_t cSalt[kSecSaltBytes])
{
    uint8_t ad[24], plain[kSecPrivPlain];
    int i, ok = 0;
    (void)from;
    if (n != kSecRequestBytes || d[0] != kSecRequest || Get64(d + 1) != kSecProtocolId) {
        st->badRequest++;
        return -1;
    }
    memset(t, 0, sizeof *t);
    t->protocolId = kSecProtocolId;
    t->expiry = Get64(d + 9);
    TokenAd(kSecProtocolId, t->expiry, ad);
    if (Open(s->key, d + 17, ad, sizeof ad, d + 41, kSecPrivPlain, d + 41 + kSecPrivPlain, plain) != 0
        || plain[26] < 1 || plain[26] > kSecMaxAddrs || (plain[24] > 5 && plain[24] != 0xFF)) {
        st->badToken++;
        return -1;
    }
    t->tokenId = Get64(plain);
    t->playerId = Get64(plain + 8);
    t->raceId = Get64(plain + 16);
    t->slot = plain[24];
    t->flags = plain[25];
    t->numAddrs = plain[26];
    for (i = 0; i < t->numAddrs; i++) {
        GetAddr(plain + 28 + 6 * i, &t->addr[i]);
        ok |= t->addr[i].port == s->pub.port && (s->portOnly || t->addr[i].ip == s->pub.ip);
    }
    memcpy(t->c2s, plain + 52, kSecKeyBytes);
    memcpy(t->s2c, plain + 84, kSecKeyBytes);
    memcpy(cSalt, d + 185, kSecSaltBytes);
    Wipe(plain, sizeof plain);
    if (t->expiry <= PcSecUnixNow()) {
        return kSecDenyExpired;
    }
    if (!ok) {
        return kSecDenyServer;
    }
    if (t->raceId != s->raceId) {
        return kSecDenyRace;
    }
    if (t->slot == 0xFF ? !(t->flags & kSecTokenSpectate) : t->slot >= s->numSlots) {
        return kSecDenySlot;
    }
    return 0;
}

int PcSecServerChallenge(PcSecServer* s, const PcSecToken* t, const uint8_t cSalt[kSecSaltBytes],
                         const PlatNetAddr* from, uint64_t nowNs, uint8_t* out)
{
    uint8_t ch[kSecChallengePlain], body[kSecSaltBytes + kSecChallengeTokenBytes], ad[16], pad[9];  // pad: the AD
    uint8_t* tokOut = body + kSecSaltBytes;
    memset(ch, 0, sizeof ch);
    Put64(ch, t->tokenId);
    Put64(ch + 8, t->playerId);
    Put64(ch + 16, t->raceId);
    ch[24] = t->slot;
    ch[25] = t->flags;
    Put16(ch + 26, from->port);
    Put32(ch + 28, from->ip);
    Put64(ch + 32, nowNs / 1000000ull);
    memcpy(ch + 40, cSalt, kSecSaltBytes);
    if (PcSecRandom(ch + 56, kSecSaltBytes) < 0 || PcSecRandom(tokOut, kSecNonceBytes) < 0
        || PcSecRandom(out + 1, kSecNonceBytes) < 0) {
        return 0;
    }
    memcpy(ch + 72, t->c2s, kSecKeyBytes);
    memcpy(ch + 104, t->s2c, kSecKeyBytes);
    memcpy(ad, kChallengeMagic, 8);
    Put64(ad + 8, kSecProtocolId);
    Seal(s->chKey, tokOut, ad, sizeof ad, ch, kSecChallengePlain, tokOut + kSecNonceBytes,
         tokOut + kSecNonceBytes + kSecChallengePlain);
    memcpy(body, ch + 56, kSecSaltBytes);
    Wipe(ch, sizeof ch);
    out[0] = kSecChallenge;
    PacketAd(kSecChallenge, pad);
    Seal(t->s2c, out + 1, pad, sizeof pad, body, sizeof body, out + 1 + kSecNonceBytes,
         out + 1 + kSecNonceBytes + sizeof body);
    return kSecChallengeBytes;
}

int PcSecServerDenied(const PcSecToken* t, int reason, uint8_t* out)
{
    uint8_t body[8], ad[9];
    memset(body, 0, sizeof body);
    body[0] = (uint8_t)reason;
    out[0] = kSecDenied;
    if (PcSecRandom(out + 1, kSecNonceBytes) < 0) {
        return 0;
    }
    PacketAd(kSecDenied, ad);
    Seal(t->s2c, out + 1, ad, sizeof ad, body, sizeof body, out + 1 + kSecNonceBytes, out + 1 + kSecNonceBytes + 8);
    return kSecDeniedBytes;
}

int PcSecServerResponse(PcSecServer* s, PcSecStats* st, const uint8_t* d, int n, const PlatNetAddr* from,
                        uint64_t nowNs, PcSecPeer* p)
{
    uint8_t ch[kSecChallengePlain], ad[16];
    const uint8_t* tok = d + 1;
    uint64_t issued, nowMs = nowNs / 1000000ull;
    if (n != kSecResponseBytes || d[0] != kSecResponse) {
        st->badChallenge++;
        return -1;
    }
    memcpy(ad, kChallengeMagic, 8);
    Put64(ad + 8, kSecProtocolId);
    if (Open(s->chKey, tok, ad, sizeof ad, tok + kSecNonceBytes, kSecChallengePlain,
             tok + kSecNonceBytes + kSecChallengePlain, ch) != 0
        || Get16(ch + 26) != from->port || Get32(ch + 28) != from->ip) {
        st->badChallenge++;     // forged, or answered from another address than the request's (a spoofed source)
        return -1;
    }
    issued = Get64(ch + 32);
    if (issued > nowMs || nowMs - issued > kSecChallengeMs) {
        st->staleChallenge++;
        Wipe(ch, sizeof ch);
        return -1;
    }
    memset(p, 0, sizeof *p);
    p->tokenId = Get64(ch);
    p->playerId = Get64(ch + 8);
    p->slot = ch[24];
    p->flags = ch[25];
    SetKeys(p, ch + 72, ch + 104, ch + 40, ch + 56, 1);
    Wipe(ch, sizeof ch);
    return 0;
}

int PcSecClientInit(PcSecClient* c, const uint8_t tok[kSecTokenBytes])
{
    memset(c, 0, sizeof *c);
    if (PcSecTokenParse(tok, &c->tok) < 0 || PcSecRandom(c->cSalt, kSecSaltBytes) < 0) {
        return -1;
    }
    c->state = kSecCliRequest;
    return 0;
}

int PcSecClientHandshake(PcSecClient* c, uint8_t* out)
{
    if (c->state == kSecCliRequest) {
        memset(out, 0, kSecRequestBytes);
        out[0] = kSecRequest;
        Put64(out + 1, c->tok.protocolId);
        Put64(out + 9, c->tok.expiry);
        memcpy(out + 17, c->tok.nonce, kSecNonceBytes);
        memcpy(out + 41, c->tok.priv, kSecPrivBytes);
        memcpy(out + 185, c->cSalt, kSecSaltBytes);
        return kSecRequestBytes;
    }
    if (c->state == kSecCliResponse) {
        out[0] = kSecResponse;
        memcpy(out + 1, c->chTok, kSecChallengeTokenBytes);
        return kSecResponseBytes;
    }
    return 0;
}

int PcSecClientTake(PcSecClient* c, PcSecPeer* p, const uint8_t* d, int n)
{
    uint8_t ad[9], body[kSecSaltBytes + kSecChallengeTokenBytes];
    if (n == kSecChallengeBytes && d[0] == kSecChallenge) {
        PacketAd(kSecChallenge, ad);
        if (c->state == kSecCliRequest
            && Open(c->tok.s2c, d + 1, ad, sizeof ad, d + 1 + kSecNonceBytes, sizeof body,
                    d + 1 + kSecNonceBytes + sizeof body, body) == 0) {
            memcpy(c->sSalt, body, kSecSaltBytes);
            memcpy(c->chTok, body + kSecSaltBytes, kSecChallengeTokenBytes);
            SetKeys(p, c->tok.c2s, c->tok.s2c, c->cSalt, c->sSalt, 0);
            c->state = kSecCliResponse;
        }
        return 1;
    }
    if (n == kSecDeniedBytes && d[0] == kSecDenied) {
        uint8_t r[8];
        PacketAd(kSecDenied, ad);
        if (c->state != kSecCliConnected
            && Open(c->tok.s2c, d + 1, ad, sizeof ad, d + 1 + kSecNonceBytes, 8, d + 1 + kSecNonceBytes + 8, r) == 0) {
            c->state = kSecCliDenied;
            c->deny = r[0];
        }
        return 1;
    }
    return 0;
}

int PcSecSeal(PcSecPeer* p, PcSecStats* st, const void* plain, int n, uint8_t* out)
{
    uint8_t nonce[kSecNonceBytes], ad[9];
    uint64_t t0 = PlatNetNowNs();
    out[0] = kSecData;
    Put64(out + 1, p->txSeq);
    DataNonce(p->txSeq, p->txDir, nonce);
    p->txSeq++;
    PacketAd(kSecData, ad);
    Seal(p->tx, nonce, ad, sizeof ad, (const uint8_t*)plain, n, out + 9, out + 9 + n);
    st->sealed++;
    st->sealNs += PlatNetNowNs() - t0;
    return n + kSecDataOverhead;
}

int PcSecOpen(PcSecPeer* p, PcSecStats* st, const uint8_t* d, int n, uint8_t* plain)
{
    uint8_t nonce[kSecNonceBytes], ad[9];
    uint64_t seq, t0;
    int len = n - kSecDataOverhead, idx;
    if (len < 0 || d[0] != kSecData) {
        st->plain++;
        return -1;
    }
    seq = Get64(d + 1);
    idx = (int)(seq % kSecReplayWindow);
    if ((p->rxMost >= kSecReplayWindow && seq <= p->rxMost - kSecReplayWindow)
        || (p->rxSeen[idx] && p->rxSeen[idx] >= seq + 1)) {
        st->replayed++;         // seen already, or older than the window
        return -1;
    }
    t0 = PlatNetNowNs();
    DataNonce(seq, (uint8_t)(p->txDir ^ 1), nonce);
    PacketAd(kSecData, ad);
    if (Open(p->rx, nonce, ad, sizeof ad, d + 9, len, d + 9 + len, plain) != 0) {
        st->badMac++;
        return -1;
    }
    st->opened++;
    st->openNs += PlatNetNowNs() - t0;
    p->rxSeen[idx] = seq + 1;
    if (seq > p->rxMost) {
        p->rxMost = seq;
    }
    return len;
}

void PcSecPeerClear(PcSecPeer* p)
{
    Wipe(p, sizeof *p);
}

void PcSecWipe(void* p, int n)
{
    Wipe(p, n);
}

void PcSecStatsLine(const PcSecStats* st, char* buf, int cap)
{
    snprintf(buf, (size_t)cap, "handshakes %u (challenges %u); refused: bad token %u, bad request %u, expired %u, "
             "other server %u, other race %u, bad slot %u, full %u, bad challenge %u, stale challenge %u; dropped: "
             "unknown address %u, bad MAC %u, replayed %u, plain %u; sealed %u (%.2f us each), opened %u (%.2f us)",
             st->connects, st->challenges, st->badToken, st->badRequest, st->denied[kSecDenyExpired],
             st->denied[kSecDenyServer], st->denied[kSecDenyRace], st->denied[kSecDenySlot],
             st->denied[kSecDenyFull], st->badChallenge, st->staleChallenge, st->unknownAddr, st->badMac,
             st->replayed, st->plain, st->sealed, st->sealed ? (double)st->sealNs / st->sealed / 1000.0 : 0.0,
             st->opened, st->opened ? (double)st->openNs / st->opened / 1000.0 : 0.0);
}

} // extern "C"
