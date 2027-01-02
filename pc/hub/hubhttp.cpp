// pc/hub/hubhttp.cpp: the online hub's Http back end (round H2; docs/online/HUB.md sections 5, 6 and 14). Host
// build only.
//
// The client side of the service's /v1 API (today tools/online/hub_stub.py on loopback, plain HTTP) behind
// PcHubBackend:
//   - a worker thread runs the requests in order: REST + JSON; each reply's body may carry any of the model's objects
//     (status, me, queue, lobby, match, vote), which update the model as events do;
//   - round H5's sign-in, on the worker: a call that needs the account first renews the session from the refresh
//     token (POST /v1/auth/refresh: a silent sign-in; rotated, so each answer's new token is stored again, protected:
//     pc/hub/hubstore.cpp); none stored: the sign-in screen (the device flow: POST /v1/auth/device for a code, then
//     the client's timer polls /v1/auth/device/token until it is confirmed on the web page); a 401 renews once, and a
//     refused renewal (expired, revoked) forgets the stored token and signs out with the service's words. The test
//     setting online_name keeps the stand-in POST /v1/auth/dev {name} instead (no refresh token, no sign-out).
//     Tokens live here only (never in the model, settings.ini or a log);
//   - an events thread holds GET /v1/events open (server-sent events, text/event-stream: `event:` and `data:` lines,
//     a blank line ends one) and turns each event into model updates; it reconnects after a drop and asks for the
//     status and you again (HUB.md section 5: state is fetched again, not replayed);
//   - pump() (the main thread, once a frame) hands what both threads produced to the client's sink, in order.
// The transport: WinHTTP on Windows (winhttp.dll, linked since round DF: it was loaded at the first call before, and
// LoadLibrary with GetProcAddress weighs with antivirus heuristics; docs/port/WIN32.md), BSD sockets on Linux (loopback
// only). Every call sends X-SSX3-Build (the build id), and (round TV2) X-SSX3-Features: the screens this build has
// (HUB.md 63.1: `trackvote`, matchmaking's track vote and the match lobby; round SV2: `spectate`, lobby spectators;
// round BC1: `packkinds`, the events of the Track Packs courses that are backcountry or Big Air courses, HUB.md 88).
// Round AH (notes/online/ALPHA.md 3.6): online_service = https://host[:port] is the alpha hub behind Caddy: WinHTTP's
// TLS (WINHTTP_FLAG_SECURE; the certificate checked against Windows' roots, a bad one refused); http://host:port and
// host:port stay plain HTTP (loopback, the two-PC test). Linux has no TLS here: an https address is unreachable.
// Round LB3: the records' three reads (LEADERBOARDS.md section 9); the boards' index goes without the sign-in, so the
// service's ETag holds: the worker keeps the last one and sends it back as If-None-Match (304: unchanged).
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

#include "hub.h"
#include "hubach.h"
#include "hubstore.h"
#include "../launcher.h"
#include "../trails.h"
#include "hubui.h"
#include "../net/nethub.h"
#include "../tracks/packs.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"

namespace {
unsigned int gDataHash;         ///< round H3: the game data's hash (pc/net/datahash, PcNetHubDataHash) once known
int gDataKnown;                 ///< set (atomically) once gDataHash holds it; the worker threads read both
} // namespace

#ifndef SSX3_BUILD_REV
#define SSX3_BUILD_REV "unknown"
#endif

namespace {

/** Round COLODGE: PcHubLodgeMenu's names in the hub's API. */
const char* const kLodgeMenus[kPcHubLodgeMenus] = {"lodge", "equip", "buy", "attributes", "details", "riders"};

/** A growing byte buffer (malloc: the host's C++ is gnu++98 without the standard library's containers). */
struct Buf {
    char* p;
    int len, cap;
    Buf() : p(0), len(0), cap(0) {}
    ~Buf() { free(p); }
    void add(const char* d, int n)
    {
        if (len + n + 1 > cap) {
            int c = cap ? cap : 256;
            while (c < len + n + 1)
                c *= 2;
            char* q = (char*)realloc(p, (size_t)c);
            if (!q)
                return;
            p = q, cap = c;
        }
        memcpy(p + len, d, (size_t)n);
        len += n;
        p[len] = 0;
    }
    void add(const char* z) { add(z, (int)strlen(z)); }
    void clear() { len = 0; if (p) p[0] = 0; }
    const char* c_str() const { return p ? p : ""; }
};

// ======== JSON: a small reader (the service's replies and events) ========

/** A parsed value: a node of Doc's pool; children by index (first, next). */
struct Node {
    enum Type { kNull, kBool, kNum, kStr, kArr, kObj } type;
    double num;
    const char* str;            ///< a string's text (in the document's arena)
    const char* key;            ///< its key, as an object's member ("" otherwise)
    int first, next;
};

/** A parsed document (node 0 is the root); strings unescaped into an arena as long as the text. */
struct Doc {
    Node* n;
    int count, cap;
    char* arena;
    int used;
    const char* p;

    Doc() : n(0), count(0), cap(0), arena(0), used(0), p(0) {}
    ~Doc() { free(n); free(arena); }

    bool parse(const char* text)
    {
        count = used = 0;
        free(arena);
        arena = (char*)malloc(strlen(text) + 1);
        p = text;
        return arena && value() == 0 && (ws(), *p == 0);
    }
    void ws()
    {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
            p++;
    }
    int add(Node::Type type)
    {
        if (count == cap) {
            int c = cap ? 2 * cap : 64;
            Node* q = (Node*)realloc(n, sizeof(Node) * (size_t)c);
            if (!q)
                return -1;
            n = q, cap = c;
        }
        Node& x = n[count];
        x.type = type;
        x.num = 0;
        x.str = x.key = "";
        x.first = x.next = -1;
        return count++;
    }
    /** A string at p into the arena. @return it, or 0 */
    const char* string()
    {
        if (*p != '"')
            return 0;
        char* out = arena + used;
        int k = 0;
        for (p++; *p && *p != '"'; p++) {
            if (*p != '\\') {
                out[k++] = *p;
                continue;
            }
            p++;
            switch (*p) {
            case 'n': out[k++] = '\n'; break;
            case 't': out[k++] = '\t'; break;
            case 'r': out[k++] = '\r'; break;
            case 'b': out[k++] = '\b'; break;
            case 'f': out[k++] = '\f'; break;
            case 'u': {         // ASCII only: a non-ASCII character becomes '?'
                unsigned int c = 0;
                if (sscanf(p + 1, "%4x", &c) != 1)
                    return 0;
                out[k++] = c < 0x80 ? (char)c : '?';
                p += 4;
                break;
            }
            case 0: return 0;
            default: out[k++] = *p; break;
            }
        }
        if (*p != '"')
            return 0;
        p++;
        out[k] = 0;
        used += k + 1;
        return out;
    }
    /** Parses a value at p. @return its node, or -1 */
    int value()
    {
        ws();
        int me;
        if (*p == '{' || *p == '[') {
            bool obj = *p == '{';
            if ((me = add(obj ? Node::kObj : Node::kArr)) < 0)
                return -1;
            p++;
            int last = -1;
            for (ws(); *p && *p != (obj ? '}' : ']');) {
                const char* key = "";
                if (obj) {
                    if (!(key = string()))
                        return -1;
                    ws();
                    if (*p++ != ':')
                        return -1;
                }
                int c = value();
                if (c < 0)
                    return -1;
                n[c].key = key;
                if (last < 0)
                    n[me].first = c;
                else
                    n[last].next = c;
                last = c;
                ws();
                if (*p == ',')
                    p++, ws();
            }
            if (!*p)
                return -1;
            p++;
            return me;
        }
        if (*p == '"') {
            const char* t = string();
            if (!t || (me = add(Node::kStr)) < 0)
                return -1;
            n[me].str = t;
            return me;
        }
        if (!strncmp(p, "true", 4) || !strncmp(p, "false", 5)) {
            if ((me = add(Node::kBool)) < 0)
                return -1;
            n[me].num = *p == 't';
            p += *p == 't' ? 4 : 5;
            return me;
        }
        if (!strncmp(p, "null", 4)) {
            p += 4;
            return add(Node::kNull);
        }
        char* end;
        double v = strtod(p, &end);
        if (end == p || (me = add(Node::kNum)) < 0)
            return -1;
        p = end;
        n[me].num = v;
        return me;
    }

    // the accessors: an absent member reads as the fallback
    int get(int obj, const char* key) const
    {
        if (obj < 0 || n[obj].type != Node::kObj)
            return -1;
        for (int c = n[obj].first; c >= 0; c = n[c].next)
            if (!strcmp(n[c].key, key))
                return c;
        return -1;
    }
    int num(int obj, const char* key, int fallback) const
    {
        int c = get(obj, key);
        return c >= 0 && (n[c].type == Node::kNum || n[c].type == Node::kBool) ? (int)n[c].num : fallback;
    }
    bool flag(int obj, const char* key) const { return num(obj, key, 0) != 0; }
    void str(int obj, const char* key, char* out, int size) const
    {
        int c = get(obj, key);
        snprintf(out, size, "%s", c >= 0 && n[c].type == Node::kStr ? n[c].str : "");
    }
    int at(int arr, int i) const
    {
        int c = arr >= 0 && n[arr].type == Node::kArr ? n[arr].first : -1;
        for (; c >= 0 && i > 0; i--)
            c = n[c].next;
        return c;
    }
};

// ======== the transport ========

#ifdef _WIN32
/** The WinHTTP session (winhttp.dll, linked: round DF), opened once. */
struct WinHttp {
    bool tried, ok;
    HINTERNET session;
} gWin;
pthread_mutex_t gWinMu = PTHREAD_MUTEX_INITIALIZER;

/** @p s (ASCII) as UTF-16 into @p w (@p n wide characters). */
const wchar_t* Wide(const char* s, wchar_t* w, int n)
{
    int i = 0;
    for (; s[i] && i < n - 1; i++)
        w[i] = (wchar_t)(unsigned char)s[i];
    w[i] = 0;
    return w;
}

bool WinLoad()
{
    pthread_mutex_lock(&gWinMu);
    if (!gWin.tried) {
        gWin.tried = true;
        // The product and its version, as the launcher's agent; the proxy is the PC's own setting (Windows 8.1 on).
        char agent[96];
        wchar_t wide[96];
        snprintf(agent, sizeof agent, "SSX3Plus-Game/%s", HostBuildLabel());
        gWin.session = WinHttpOpen(Wide(agent, wide, 96), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                                   WINHTTP_NO_PROXY_BYPASS, 0);
        gWin.ok = gWin.session != 0;
        HostLog("hub", "http: WinHTTP %s", gWin.ok ? "ready" : "not available");
    }
    pthread_mutex_unlock(&gWinMu);
    return gWin.ok;
}
#endif

/** One HTTP exchange: open() sends the request and reads the status; read() the body as it comes. */
struct Conn {
#ifdef _WIN32
    HINTERNET con, req;
#else
    int fd;
    Buf pending;                ///< body bytes read with the headers
    int pendingAt;
#endif
    int status;

    Conn() : status(-1)
    {
#ifdef _WIN32
        con = req = 0;
#else
        fd = -1;
        pendingAt = 0;
#endif
    }
    ~Conn() { close(); }

    /**
     * Sends @p method @p path to @p host:@p port with @p auth (a bearer, or "") and @p body (JSON, or 0); over TLS
     * when @p secure (round AH). @p recvMs: the receive timeout (an event stream's keep-alive comes every 10 s).
     * @return the HTTP status, or -1
     */
    int open(const char* host, int port, bool secure, const char* method, const char* path, const char* auth,
             const char* body, int recvMs, const char* extra = "")
    {
        char headers[kPcHubTokenMax + 384], data[40] = "";
        int blen = body ? (int)strlen(body) : 0;
        if (__atomic_load_n(&gDataKnown, __ATOMIC_ACQUIRE))
            snprintf(data, sizeof data, "X-SSX3-Data: %08x\r\n", gDataHash);   // round H3: TOKENS.md 5's check
        // (round TV2, HUB.md 63.1: the capability; a match votes only when every human's client sends it)
        snprintf(headers, sizeof headers, "X-SSX3-Build: %s\r\n"
                 "X-SSX3-Features: trackvote, spectate, packkinds, achlive\r\n%s%s%s%s%s%s",
                 SSX3_BUILD_REV, data,
                 auth[0] ? "Authorization: Bearer " : "", auth, auth[0] ? "\r\n" : "",
                 body ? "Content-Type: application/json\r\n" : "", extra ? extra : "");
#ifdef _WIN32
        if (!WinLoad())
            return status = -1;
        wchar_t wh[128], wm[16], wp[128], wx[kPcHubTokenMax + 384];
        con = WinHttpConnect(gWin.session, Wide(host, wh, 128), (INTERNET_PORT)port, 0);
        req = con ? WinHttpOpenRequest(con, Wide(method, wm, 16), Wide(path, wp, 128), NULL, WINHTTP_NO_REFERER,
                                     WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0) : 0;
        if (!req)
            return status = -1;
        WinHttpSetTimeouts(req, 2000, 2000, 5000, recvMs);
        DWORD code = 0, size = sizeof code;
        if (!WinHttpSendRequest(req, Wide(headers, wx, kPcHubTokenMax + 384), (DWORD)-1L, (LPVOID)body, (DWORD)blen,
                              (DWORD)blen, 0)
            || !WinHttpReceiveResponse(req, NULL)
            || !WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                  WINHTTP_HEADER_NAME_BY_INDEX, &code, &size, WINHTTP_NO_HEADER_INDEX))
            return status = -1;
        return status = (int)code;
#else
        if (secure) {                   // round AH: no TLS on Linux (its hub calls are loopback tests)
            static int told;
            if (!__atomic_exchange_n(&told, 1, __ATOMIC_RELAXED))
                HostLog("hub", "http: https is Windows-only (WinHTTP); use http://127.0.0.1:PORT on Linux");
            return status = -1;
        }
        sockaddr_in a;
        memset(&a, 0, sizeof a);
        a.sin_family = AF_INET;
        a.sin_port = htons((unsigned short)port);
        if (inet_pton(AF_INET, host, &a.sin_addr) != 1 || (fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
            return status = -1;
        timeval tv = {recvMs / 1000, (recvMs % 1000) * 1000};
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        if (connect(fd, (sockaddr*)&a, sizeof a) < 0)
            return status = -1;
        Buf out;
        char line[256];
        snprintf(line, sizeof line, "%s %s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\nContent-Length: %d\r\n", method,
                 path, host, blen);
        out.add(line);
        out.add(headers);
        out.add("\r\n");
        if (body)
            out.add(body);
        for (int off = 0; off < out.len;) {
            ssize_t k = ::send(fd, out.p + off, (size_t)(out.len - off), 0);
            if (k <= 0)
                return status = -1;
            off += (int)k;
        }
        char buf[1024];                 // the status line and headers, up to the blank line
        const char* end;
        while (!(end = strstr(pending.c_str(), "\r\n\r\n"))) {
            ssize_t k = recv(fd, buf, sizeof buf, 0);
            if (k <= 0)
                return status = -1;
            pending.add(buf, (int)k);
        }
        int code = -1;
        if (sscanf(pending.c_str(), "HTTP/%*s %d", &code) != 1)
            return status = -1;
        pendingAt = (int)(end + 4 - pending.p);
        return status = code;
#endif
    }
    /**
     * Round LB3: response header @p name's value (ASCII) into @p out (@p size bytes; "" when absent), after open().
     * @return 1 when present
     */
    int header(const char* name, char* out, int size)
    {
        out[0] = 0;
#ifdef _WIN32
        wchar_t wn[64], wv[128];
        DWORD bytes = sizeof wv;
        if (!req || !WinHttpQueryHeaders(req, WINHTTP_QUERY_CUSTOM, Wide(name, wn, 64), wv, &bytes,
                                       WINHTTP_NO_HEADER_INDEX))
            return 0;
        int k = 0;
        for (int i = 0; i < (int)(bytes / sizeof(wchar_t)) && wv[i] && k < size - 1; i++)
            out[k++] = wv[i] < 0x80 ? (char)wv[i] : '?';
        out[k] = 0;
        return k > 0;
#else
        int len = (int)strlen(name);
        for (const char* l = strstr(pending.c_str(), "\r\n"); l && l + 2 < pending.p + pendingAt;
             l = strstr(l + 2, "\r\n")) {
            const char* h = l + 2;
            if (strncasecmp(h, name, (size_t)len) != 0 || h[len] != ':')
                continue;
            h += len + 1;
            while (*h == ' ')
                h++;
            int k = (int)strcspn(h, "\r\n");
            snprintf(out, size, "%.*s", k, h);
            return 1;
        }
        return 0;
#endif
    }
    /** Up to @p n body bytes. @return the count, 0 at the end, -1 on an error or a time-out */
    int read(char* buf, int n)
    {
#ifdef _WIN32
        // what has arrived, no more: a synchronous WinHttpReadData waits to fill its buffer (an event stream's
        // short event would sit there); WinHttpQueryDataAvailable waits for some data, or the end (0)
        DWORD avail = 0, got = 0;
        if (!req || !WinHttpQueryDataAvailable(req, &avail))
            return -1;
        if (!avail)
            return 0;
        if (!WinHttpReadData(req, buf, avail < (DWORD)n ? avail : (DWORD)n, &got))
            return -1;
        return (int)got;
#else
        if (pendingAt < pending.len) {
            int k = pending.len - pendingAt < n ? pending.len - pendingAt : n;
            memcpy(buf, pending.p + pendingAt, (size_t)k);
            pendingAt += k;
            return k;
        }
        ssize_t k = fd >= 0 ? recv(fd, buf, (size_t)n, 0) : -1;
        return k < 0 ? -1 : (int)k;
#endif
    }
    void close()
    {
#ifdef _WIN32
        if (req)
            WinHttpCloseHandle(req);
        if (con)
            WinHttpCloseHandle(con);
        req = con = 0;
#else
        if (fd >= 0)
            ::close(fd);
        fd = -1;
#endif
    }
};

// ======== the back end ========

enum { kItemMax = 64, kRequestMax = 32 };

/** What the threads hand to pump(): a reply, or one model update. */
struct Item {
    enum Kind { kReply = 1, kStatus, kMe, kQueue, kMatch, kRace, kLobby, kGone, kResults, kVote, kAuth, kBoards,
                kBoard, kBests, kProfile, kSocialMark, kPartyMark, kRecent, kReplay, kReplays, kMatchVote,
                kMatchCancelled, kCareer, kCtm, kCareerOrder, kCareerInvite, kAchNews } kind;
    PcHubRequest req;
    int error;
    char text[kPcHubTextMax];
    union {
        PcHubStatus status;
        PcHubMe me;
        PcHubQueue queue;
        PcHubMatch match;
        PcHubRace race;
        PcHubLobby lobby;
        PcHubLastRace results;
        PcHubVote vote;
        PcHubAuth auth;
        int goneType;
        PcHubBoards boards;         ///< round LB3: the records' reads
        PcHubBoard board;
        PcHubBests bests;
        PcHubProfile profile;       ///< round R3 (smaller than PcHubBoards: the items keep their size)
        PcHubRecent recent;         ///< round S3: Recent riders (the snapshot and the party ride in slots: markers)
        PcHubReplay replay;         ///< round RP3: a replay's info
        PcHubReplays replays;       ///< round RP3: your replays (smaller than PcHubBoards)
        PcHubCareer career;         ///< round K5: the online career
        PcHubAchNews achNews;       ///< round ACGAME: achievements.new
        PcHubCtm ctm;               ///< round K5: the CTM session (its connect token: wiped once handed on)
    } u;
    int yesIds[kPcHubSlots];        ///< kVote: the accounts voting yes
    int yesCount;
    int matchKind;                  ///< round TV2: kMatchVote's event (kPcHubMatchVoted, kPcHubMatchDecided);
                                    ///< kMatchCancelled's match id
};

/** The service's error words (the body's "error") as PcHubError. */
int ErrorKind(int status, const char* word)
{
    static const struct {
        const char* word;
        int error;
    } kWords[] = {
        {"maintenance", kPcHubMaintenance}, {"signed_out", kPcHubSignedOut}, {"banned", kPcHubBanned},
        {"old_build", kPcHubOldBuild},      {"data_mismatch", kPcHubDataMismatch}, {"full", kPcHubLobbyFull},
        {"not_found", kPcHubLobbyNotFound}, {"not_allowed", kPcHubNotAllowed}, {"no_server", kPcHubNoServer},
        {"name_taken", kPcHubNameTaken},    {"name_invalid", kPcHubNameInvalid}, {"name_reserved", kPcHubNameInvalid},
        {"expired_token", kPcHubCodeExpired}, {"access_denied", kPcHubDeclined},
        {"records_off", kPcHubRecordsOff},
        {"locked", kPcHubRankedLocked},     {"cooldown", kPcHubRankedCooldown}, {"no_ranked", kPcHubRankedOff},
        {"party_cooldown", kPcHubRankedCooldown},   // round URC (RANKED.md 19.3): a party member's Quick Match one
        {"partner_locked", kPcHubDuoRefused}, {"partner_cooldown", kPcHubDuoRefused},
        {"partner_build", kPcHubDuoRefused}, {"partner_busy", kPcHubDuoRefused},
        {"partner_no_ranked", kPcHubDuoRefused},
        {"busy", kPcHubDuoRefused},         {"too_far", kPcHubDuoRefused},    {"solo_only", kPcHubDuoRefused},
        {"gone", kPcHubGone},               {"social_off", kPcHubSocialOff},  {"rate_limited", kPcHubRateLimited},
        {"party", kPcHubPartyRefused},      // round S3
    };
    for (unsigned i = 0; i < sizeof kWords / sizeof kWords[0]; i++)
        if (!strcmp(word, kWords[i].word))
            return kWords[i].error;
    if (status < 0)
        return kPcHubUnreachable;
    return status == 401 ? kPcHubSignedOut : status == 403 ? kPcHubBanned : status == 426 ? kPcHubOldBuild
           : status == 404 ? kPcHubLobbyNotFound : status == 503 ? kPcHubMaintenance : status == 410 ? kPcHubGone
           : status == 429 ? kPcHubRateLimited : kPcHubNotAllowed;
}

struct HttpBackend : public PcHubBackend {
    char host[128];
    int port;
    bool secure;                    ///< round AH: https (TLS through WinHTTP)
    char name_[kPcHubNameMax];
    pthread_mutex_t mu;
    pthread_cond_t cv;
    pthread_t worker, events;
    bool threads;
    PcHubRequest requests[kRequestMax];
    int reqHead, reqCount;
    Item* items;                    ///< a ring of kItemMax (heap: a few KB each)
    int itemHead, itemCount;
    // the worker's and the events thread's view of the session (under mu)
    char access[kPcHubTokenMax];
    char refresh[kPcHubTokenMax];   ///< round H5: the refresh token (the stored one; rotated by each renewal)
    char device[96];                ///< round H5: the device code being confirmed ("": none)
    char service[160];              ///< "host:port" (round AH: "https://host:port"): the stored token's service
    PcHubAuth authNow;              ///< round H5: the sign-in as last pushed
    bool dev;                       ///< online_name: the stand-in sign-in (POST /v1/auth/dev)
    /** Round AV3: the SSX3+ launcher holds the sign-in (pc/launcher.h): it renews, this game asks it for access
     *  tokens and never sees the refresh token (a release has no other way in). */
    bool viaLauncher;
    bool launcherIn;                ///< ... and it had a sign-in at its last answer (under mu)
    bool nameSet;                   ///< the account has its rider name (the last me)
    int session;                    ///< bumps when the account signed in changes: an older event stream is dropped
    int myId;
    int lobbyId, ticket, raceId;
    int signIns;
    /** Round HL (fork issue #6): a sign-in went through since the game started (the worker's). The first one says
     *  "boot": the service drops what the account was in before (a lobby or a search of a game that closed). */
    bool booted;
    char recordsTag[80];            ///< round LB3: the boards' index's last ETag (the worker's own)
    /**
     * Round S3 (SOCIAL.md 6.6, 7.3): the newest social snapshot and party in latest-wins slots (under mu), each with
     * one small marker in the ring at most (never two pending), so a burst of presence can never push a race.results
     * out of the ring. A marker the full ring drops clears its pending flag (the drop path); pump() hands over a slot
     * that is fresh with no marker left too.
     */
    PcHubSocial* socialSlot;
    PcHubParty* partySlot;
    PcHubSocial* socialOut;         ///< pump()'s copy (main thread)
    PcHubParty* partyOut;
    bool socialFresh, socialMarked, partyFresh, partyMarked;
    /** Round ACLIVE: steps earned in the ride under way, outside the ring: nothing pumps it during a ride, and what it
     *  holds must wait for the ride's end. Under mu; rideWaits without it. */
    PcHubAchNews rideNews;
    int rideWaits;
    bool socialOn;                  ///< the last status named "social" (the stream's open fetches friends and party)
    /**
     * Round VC: the vote handed on once (voteOnce). The hub answers your vote call with the ballot and sends the same
     * ballot to every rider of the match, you too, as match.vote. Under mu.
     */
    PcHubMatch voteLast;            ///< the last vote handed on, as parsed
    bool voteLastKnown;
    int voteEvents;                 ///< the events stream's match.vote and match.decided so far
    int voteEventMatch, voteEventMine;  ///< ... the last one's match and your option on it
    int voteCallFrom;               ///< voteEvents when the vote call being answered went out (the worker's)

    HttpBackend(const char* address, const char* name)
        : port(0), threads(false), reqHead(0), reqCount(0), itemHead(0), itemCount(0), dev(false), viaLauncher(false),
          launcherIn(false), nameSet(true),
          session(0), myId(0), lobbyId(0), ticket(0), raceId(0), signIns(0), booted(false), voteLastKnown(false),
          voteEvents(0), voteEventMatch(0), voteEventMine(-1), voteCallFrom(0)
    {
        memset(&voteLast, 0, sizeof voteLast);
        memset(&rideNews, 0, sizeof rideNews);
        rideWaits = 0;
        // round AH: an optional scheme (https://: TLS, port 443 by default), host[:port], a trailing path ignored
        const char* at = address ? address : "";
        secure = !strncmp(at, "https://", 8);
        at += secure ? 8 : !strncmp(at, "http://", 7) ? 7 : 0;
        int len = (int)strcspn(at, "/");
        const char* colon = 0;
        for (int i = 0; i < len; i++)
            if (at[i] == ':')
                colon = at + i;
        snprintf(host, sizeof host, "127.0.0.1");
        if ((colon ? (int)(colon - at) : len) > 0)
            snprintf(host, sizeof host, "%.*s", colon ? (int)(colon - at) : len, at);
        port = colon ? atoi(colon + 1) : 0;
        if (port <= 0 || port > 65535)
            port = secure ? 443 : 47800;
        snprintf(name_, sizeof name_, "%s", name ? name : "");
        snprintf(service, sizeof service, "%s%s:%d", secure ? "https://" : "", host, port);
        access[0] = refresh[0] = device[0] = recordsTag[0] = 0;
        memset(&authNow, 0, sizeof authNow);
        dev = name_[0] != 0;
        authNow.dev = dev;
        // round AV3: the launcher's sign-in when it started this game, for this service (a release has no other)
        char lsvc[160];
        int lin = 0;
        viaLauncher = !dev && PcLauncherSignIn(lsvc, sizeof lsvc, &lin);
        if (viaLauncher && strcmp(lsvc, service) != 0) {
            HostLog("hub", "http: the launcher signs in to %s, not this game's %s: not used", lsvc, service);
            viaLauncher = false;
        }
        launcherIn = viaLauncher && lin;
        authNow.launcher = viaLauncher;
        // round H5: a stored sign-in renews at the first call (Checking); none: the sign-in screen at once
        authNow.state = dev || launcherIn || (!viaLauncher && PcHubStoreLoad(service, refresh, sizeof refresh))
                        ? kPcHubAuthChecking : kPcHubAuthSignedOut;
        if (!dev && !viaLauncher && !PC_HUB_OWN_SIGNIN)
            authNow.why = kPcHubWhyNoLauncher;      // a release started by hand: "start from the launcher"
        items = new Item[kItemMax];
        socialSlot = new PcHubSocial;
        partySlot = new PcHubParty;
        socialOut = new PcHubSocial;
        partyOut = new PcHubParty;
        socialFresh = socialMarked = partyFresh = partyMarked = socialOn = false;
        pthread_mutex_init(&mu, NULL);
        pthread_cond_init(&cv, NULL);
    }

    virtual void startAuth(PcHubAuth* a)
    {
        pthread_mutex_lock(&mu);
        *a = authNow;
        pthread_mutex_unlock(&mu);
    }

    /** Round H5: the sign-in's new state, pushed when it changed (or @p always: new suggestions). Under mu. */
    void setAuth(int state, int why, const char* text, bool always = false)
    {
        static const char* const kStates[] = {"unknown", "checking", "signed out", "starting", "waiting for the code",
                                              "needs a rider name", "signed in"};
        text = text ? text : "";
        if (!always && authNow.state == state && authNow.why == why && !strcmp(authNow.text, text))
            return;
        authNow.state = state;
        authNow.why = why;
        snprintf(authNow.text, sizeof authNow.text, "%s", text);
        if (state != kPcHubAuthWaiting)
            authNow.expiresInMs = 0;
        Item& it = push(Item::kAuth);
        it.u.auth = authNow;
        snprintf(it.text, sizeof it.text, "%s", text);
        HostLog("hub", "http: sign-in: %s%s%s", kStates[state], text[0] ? ": " : "", text);
    }

    /** Round H5: signed out: the tokens and the waiting code dropped (and the stored token, @p forget). Under mu. */
    void signedOut(int why, const char* text)
    {
        PcHubWipe(access, sizeof access);
        PcHubWipe(refresh, sizeof refresh);
        device[0] = 0;
        lobbyId = ticket = raceId = 0;
        session++;
        socialFresh = partyFresh = false;   // round S3: no snapshot of this account's passed on after it
        setAuth(kPcHubAuthSignedOut, why, text);
    }

    virtual const char* name() const { return "http"; }

    // ---- the queues ----

    /** A new item at the ring's end (the oldest dropped when full: the client polls every frame). Under mu. */
    Item& push(int kind)
    {
        if (itemCount == kItemMax) {
            HostLog("hub", "http: the event queue is full: the oldest dropped");
            if (items[itemHead].kind == Item::kSocialMark)
                socialMarked = false;       // round S3: the drop path (the slot is handed over without it)
            else if (items[itemHead].kind == Item::kPartyMark)
                partyMarked = false;
            itemHead = (itemHead + 1) % kItemMax;
            itemCount--;
        }
        Item& it = items[(itemHead + itemCount++) % kItemMax];
        memset(&it, 0, sizeof it);
        it.kind = (Item::Kind)kind;
        return it;
    }

    virtual void send(const PcHubRequest& r)
    {
        pthread_mutex_lock(&mu);
        if (!threads) {
            threads = true;
            pthread_create(&worker, NULL, WorkerMain, this);
            pthread_create(&events, NULL, EventsMain, this);
        }
        if (reqCount == kRequestMax) {
            Item& it = push(Item::kReply);
            it.req = r;
            it.error = kPcHubUnreachable;
            snprintf(it.text, sizeof it.text, "Too many requests at once.");
        } else {
            requests[(reqHead + reqCount++) % kRequestMax] = r;
            pthread_cond_broadcast(&cv);    // round H5: the events thread waits on cv too (signed out: no access)
        }
        pthread_mutex_unlock(&mu);
    }

    virtual bool achRide(PcHubAchNews* out)
    {
        if (!__atomic_load_n(&rideWaits, __ATOMIC_ACQUIRE))
            return false;
        pthread_mutex_lock(&mu);
        *out = rideNews;
        rideNews.count = 0;
        __atomic_store_n(&rideWaits, 0, __ATOMIC_RELEASE);
        pthread_mutex_unlock(&mu);
        return out->count > 0;
    }
    virtual void pump(unsigned int nowMs, PcHubSink& out)
    {
        (void)nowMs;
        unsigned int dh;
        if (!gDataKnown && PcNetHubDataHash(&dh)) {
            gDataHash = dh;                     // round H3: the game data's hash rides on every call from now on
            __atomic_store_n(&gDataKnown, 1, __ATOMIC_RELEASE);
            HostLog("hub", "http: the game data's hash %08x goes with each call (X-SSX3-Data)", dh);
        }
        for (;;) {
            Item it;
            pthread_mutex_lock(&mu);
            if (!itemCount) {
                pthread_mutex_unlock(&mu);
                slotsLeft(out);             // round S3
                return;
            }
            it = items[itemHead];
            itemHead = (itemHead + 1) % kItemMax;
            itemCount--;
            if (it.kind == Item::kSocialMark || it.kind == Item::kPartyMark) {
                takeSlot(it.kind == Item::kSocialMark, out);    // round S3 (unlocks mu)
                continue;
            }
            pthread_mutex_unlock(&mu);
            switch (it.kind) {
            case Item::kReply: out.reply(it.req, it.error, it.text); break;
            case Item::kStatus: out.status(it.u.status); break;
            case Item::kMe: out.me(it.u.me); break;
            case Item::kQueue: out.queue(it.u.queue); break;
            case Item::kMatch: out.match(it.u.match); break;
            case Item::kRace: out.race(it.u.race); memset(&it.u.race, 0, sizeof it.u.race); break;
            case Item::kLobby: out.lobby(it.u.lobby); break;
            case Item::kGone: out.lobbyGone(it.u.goneType, it.text); break;
            case Item::kResults: out.results(it.u.results); break;
            case Item::kVote: out.vote(it.u.vote, it.yesIds, it.yesCount); break;
            case Item::kAuth: out.auth(it.u.auth); break;
            case Item::kBoards: out.boards(it.u.boards); break;
            case Item::kBoard: out.board(it.u.board); break;
            case Item::kBests: out.bests(it.u.bests); break;
            case Item::kProfile: out.profile(it.u.profile); break;
            case Item::kRecent: out.recent(it.u.recent); break;
            case Item::kReplay: out.replay(it.u.replay); break;        // round RP3
            case Item::kReplays: out.replays(it.u.replays); break;
            case Item::kMatchVote: out.matchVote(it.u.match, it.matchKind); break;     // round TV2
            case Item::kMatchCancelled: out.matchCancelled(it.matchKind, it.text); break;
            case Item::kCareer: out.career(it.u.career); break;        // round K5
            case Item::kAchNews: out.achNews(it.u.achNews); break;      // round ACGAME
            case Item::kCareerOrder: out.careerOrder(); break;          // round K7
            case Item::kCareerInvite: out.careerInvite(it.text); break; // round K12
            case Item::kCtm: out.ctm(it.u.ctm); memset(&it.u.ctm, 0, sizeof it.u.ctm); break;
            default: break;
            }
        }
    }

    /**
     * Round S3: the social (@p social) or party slot to the client, its marker consumed. Called under mu (from pump),
     * unlocks it.
     */
    void takeSlot(bool social, PcHubSink& out)
    {
        bool fresh = social ? socialFresh : partyFresh;
        if (social) {
            socialMarked = socialFresh = false;
            if (fresh)
                *socialOut = *socialSlot;
        } else {
            partyMarked = partyFresh = false;
            if (fresh)
                *partyOut = *partySlot;
        }
        pthread_mutex_unlock(&mu);
        if (fresh && social)
            out.social(*socialOut);
        else if (fresh)
            out.party(*partyOut);
    }

    /** Round S3: a fresh slot whose marker the ring dropped is handed over at the pump's end. */
    void slotsLeft(PcHubSink& out)
    {
        for (int k = 0; k < 2; k++) {
            pthread_mutex_lock(&mu);
            bool left = k == 0 ? socialFresh && !socialMarked : partyFresh && !partyMarked;
            if (!left) {
                pthread_mutex_unlock(&mu);
                continue;
            }
            HostLog("hub", "http: the %s slot handed over without its marker (dropped)", k == 0 ? "social" : "party");
            takeSlot(k == 0, out);
        }
    }

    // ---- JSON to the model (under mu: the ids the requests' paths need) ----

    void track(const Doc& d, int o, PcHubTrack* t)
    {
        memset(t, 0, sizeof *t);
        t->pack = d.num(o, "pack", -1);
        t->location = d.num(o, "location", 0);
        d.str(o, "engine", t->engine, sizeof t->engine);
        d.str(o, "title", t->title, sizeof t->title);
        t->mode = d.num(o, "mode", 0);
        char type[16] = "";             // round TB: an SSX 3 track's type (its track table row); none: the location's
        d.str(o, "type", type, sizeof type);
        t->type = PcHubTypeOfKey(type);
        if (t->pack < 0 && t->type < 0 && PcHubCourseIndex(*t) >= 0)
            t->type = PcHubCourseAt(PcHubCourseIndex(*t))->type;
        t->type = t->type < 0 ? kPcHubTypeRace : t->type;
        if (t->pack < 0)                // round H3: an SSX 3 track's name is the game's own (TB: or its table row's)
            snprintf(t->title, sizeof t->title, "%s", PcHubCourseTitle(*t));
    }
    /** Round ACTRAIL: a rider's row's `look` (ACHIEVEMENTS.md 14): what it wears noted under @p name (the trail for
     *  the ride; round ACGAME: the rest for the lists); no `look`: nothing. @p out a copy (0: none). @p ride false: not
     *  the trail (a friends list would push the event's riders out of the trails' 96 names) */
    static void look(const Doc& d, int o, const char* name, PcHubWorn* out = 0, bool ride = true)
    {
        const int l = d.get(o, "look");
        if (l < 0 || d.n[l].type != Node::kObj)
            return;
        PcHubWorn w;
        memset(&w, 0, sizeof w);
        for (int k = 0; k < kPcHubRewardKinds; k++)
            d.str(l, PcHubRewardKey(k), w.id[k], sizeof w.id[k]);
        if (ride)
            PcTrailHeard(name, w.id[kPcHubRewardTrail]);
        PcHubWornHeard(name, w);
        if (out)
            *out = w;
    }
    /** Round ACGAME: a profile's `achievements` (the hub's achievements_json). */
    static void achievements(const Doc& d, int o, PcHubAchievements* a)
    {
        static const char* const kBars[3] = {"main", "tricky", "ssx"};
        memset(a, 0, sizeof *a);
        if (o < 0 || d.n[o].type != Node::kObj)
            return;
        a->known = true;
        for (int b = 0; b < 3; b++) {
            const int x = d.get(d.get(o, "bars"), kBars[b]);
            a->done[b] = d.num(x, "done", 0), a->of[b] = d.num(x, "of", 0);
            a->steps[b] = d.num(x, "steps", 0), a->ofSteps[b] = d.num(x, "of_steps", 0);
        }
        const int list = d.get(o, "list"), special = d.get(o, "special");
        for (int i = 0; i < PcHubAchCount(); i++) {
            const int x = d.get(list, PcHubAchAt(i).id);
            PcHubAchState& s = a->list[i];
            if (x < 0)
                continue;
            s.n = Clamped(d, x, "n"), s.of = Clamped(d, x, "of"), s.step = d.num(x, "step", 0);
            int k = 0;
            for (int c = d.at(d.get(x, "at"), 0); c >= 0 && k < kPcHubAchStepsMax; c = d.n[c].next)
                s.at[k++] = (unsigned int)d.n[c].num;
        }
        for (int i = 0; i < PcHubAchSpecialCount(); i++) {
            const int x = d.get(special, PcHubAchSpecialAt(i).id);
            a->special[i] = x >= 0;
            a->specialAt[i] = x >= 0 ? (unsigned int)d.n[x].num : 0;
        }
        for (int c = d.at(d.get(o, "shown"), 0); c >= 0 && a->shownCount < kPcHubAchShownMax; c = d.n[c].next) {
            const int i = d.n[c].type == Node::kStr ? PcHubAchOf(d.n[c].str) : -1;
            if (i >= 0)
                a->shown[a->shownCount++] = i;
        }
    }
    /** A count that may pass 2^31 (Point Machine's points). */
    static int Clamped(const Doc& d, int o, const char* key)
    {
        const int x = d.get(o, key);
        const double v = x >= 0 && d.n[x].type == Node::kNum ? d.n[x].num : 0.0;
        return v < 0.0 ? 0 : v > 2e9 ? 2000000000 : (int)v;
    }
    /** Round ACGAME: achievements.new {items: [{id, step, xp}], history}; an id this build doesn't know is left for a
     *  later one (never told here, so never marked seen). Round ACLIVE: `ride`: earned in the ride under way. Under
     *  mu. */
    void achNews(const Doc& d)
    {
        const bool ride = d.flag(0, "ride");
        PcHubAchNews& w = ride ? rideNews : push(Item::kAchNews).u.achNews;
        w.history = d.flag(0, "history");
        for (int c = d.at(d.get(0, "items"), 0); c >= 0 && w.count < kPcHubAchNewsMax; c = d.n[c].next) {
            char id[40];
            d.str(c, "id", id, sizeof id);
            PcHubAchItem& x = w.items[w.count];
            x.ach = (short)PcHubAchOf(id);
            x.step = (short)d.num(c, "step", 0);
            x.xp = d.num(c, "xp", 0);
            w.count += x.ach >= 0 && x.step > 0;
        }
        if (ride)
            __atomic_store_n(&rideWaits, 1, __ATOMIC_RELEASE);
    }
    void member(const Doc& d, int o, PcHubMember* m)
    {
        memset(m, 0, sizeof *m);
        m->id = d.num(o, "id", 0);
        d.str(o, "name", m->name, sizeof m->name);
        look(d, o, m->name);
        m->level = d.num(o, "level", 0);
        m->progress = d.num(o, "progress", 0);
        int r = d.get(o, "riders");
        for (int k = 0; k < kPcHubSlots; k++) {
            int c = d.at(r, k);
            m->riders.rank[k].character = (signed char)(c >= 0 ? (int)d.n[c].num : -1);
        }
        int looks = d.get(o, "looks");     // round H4: each rank's look (bolt ids; PcHubLook keeps id + 1)
        for (int k = 0; k < kPcHubSlots; k++) {
            int j = 0;
            for (int c = d.at(d.at(looks, k), 0); c >= 0 && j < kPcHubLookItems; c = d.n[c].next) {
                int id = (int)d.n[c].num;
                if (id >= 0 && id < 65535)
                    m->riders.rank[k].items[j++] = (unsigned short)(id + 1);
            }
        }
        m->order = d.num(o, "order", 0);
        m->assigned = (signed char)d.num(o, "assigned", -1);
        m->host = d.flag(o, "host");
        m->ready = d.flag(o, "ready");
        m->again = d.flag(o, "again");
        m->you = m->id > 0 && m->id == myId;
        d.str(o, "rank", m->rank, sizeof m->rank);      // round R3: a ranked match's line-up badge
        char needs[12] = "";            // round TO: what they lack for the lobby's Track Packs track
        d.str(o, "needs", needs, sizeof needs);
        m->needs = (signed char)(!strcmp(needs, "pack") ? kPcHubNeedsPack : !strcmp(needs, "update") ? kPcHubNeedsUpdate
                                 : kPcHubNeedsNothing);
        char where[12] = "";            // round TV2: a match lobby's rider (HUB.md 63.4)
        d.str(o, "where", where, sizeof where);
        m->where = (signed char)(!strcmp(where, "results") ? kPcHubWhereResults : !strcmp(where, "back")
                                 ? kPcHubWhereBack : !strcmp(where, "again") ? kPcHubWhereAgain
                                 : !strcmp(where, "left") ? kPcHubWhereLeft : !strcmp(where, "watching")
                                 ? kPcHubWhereWatching : kPcHubWhereNone);
    }
    /** Round TV2: match.found's `vote` (HUB.md 63.3) into @p b. */
    void ballot(const Doc& d, int o, PcHubBallot* b)
    {
        memset(b, 0, sizeof *b);
        b->mine = b->winner = -1;
        if (o < 0 || d.n[o].type != Node::kObj)
            return;
        b->known = true;
        b->id = d.num(o, "id", 0);
        char st[16] = "", drawn[8] = "";
        d.str(o, "state", st, sizeof st);
        b->decided = !strcmp(st, "decided");
        b->format = FormatOf(d, o);
        for (int c = d.at(d.get(o, "options"), 0); c >= 0 && b->count < kPcHubBallotMax; c = d.n[c].next) {
            PcHubBallotOption& p = b->options[b->count++];
            p.option = d.num(c, "option", b->count - 1);
            p.random = d.flag(c, "random");
            p.marathon = d.flag(c, "marathon");
            int tk = d.get(c, "track");
            if (tk >= 0 && d.n[tk].type == Node::kObj)
                track(d, tk, &p.track);
            char ev[16] = "";
            d.str(c, "event", ev, sizeof ev);
            p.event = -1;
            for (int e = 0; ev[0] && e < kPcHubEventCount; e++)
                if (!strcmp(ev, PcHubEventKey(e)))
                    p.event = e;
            p.count = d.num(c, "count", 0);
            for (int v = d.at(d.get(c, "voters"), 0); v >= 0 && p.voterCount < kPcHubSlots; v = d.n[v].next)
                p.voters[p.voterCount++] = (int)d.n[v].num;
        }
        b->endsInMs = d.num(o, "ends_in_ms", 0);
        b->seconds = d.num(o, "seconds", 15);
        b->mine = d.num(o, "mine", -1);
        b->openSlots = d.num(o, "open_slots", 0);
        b->full = d.flag(o, "full");
        if (b->decided) {
            b->winner = d.num(o, "winner", -1);
            int tk = d.get(o, "track");
            if (tk >= 0 && d.n[tk].type == Node::kObj)
                track(d, tk, &b->drawnTrack);
            d.str(o, "drawn", drawn, sizeof drawn);
            b->drawn = !strcmp(drawn, "tie") ? 1 : !strcmp(drawn, "none") ? 2 : 0;
        }
    }
    int members(const Doc& d, int arr, PcHubMember* out)
    {
        int n = 0;
        for (int c = d.at(arr, 0); c >= 0 && n < kPcHubSlots; c = d.n[c].next)
            member(d, c, &out[n++]);
        return n;
    }
    /**
     * Round VS: a refusal's words for the player, into @p text: for old_build (426, Update needed) the game's own
     * "You have X; the server needs Y." from the reply's "need" (PcHubUpdateText); any other refusal as the service
     * worded it.
     */
    static void RefusalText(const Doc& d, const char* word, char* text, int size)
    {
        if (strcmp(word, "old_build"))
            return;
        char need[kPcHubBuildMax] = "";
        d.str(0, "need", need, sizeof need);
        PcHubUpdateText(need, text, size);
    }
    void status(const Doc& d, int o)
    {
        Item& it = push(Item::kStatus);
        PcHubStatus& s = it.u.status;
        s.known = true;
        s.error = d.flag(o, "maintenance") ? kPcHubMaintenance : kPcHubOk;
        d.str(o, "message", s.message, sizeof s.message);
        d.str(o, "region", s.region, sizeof s.region);
        s.pingMs = d.num(o, "ping_ms", 1);
        int on = d.get(o, "online");
        s.ridersOnline = d.num(on, "riders", 0);
        s.racesRunning = d.num(on, "races", 0);
        s.searching = d.num(on, "searching", 0);
        int f = d.get(o, "features");       // round S3: "social" (SOCIAL.md 7.7) and the hub's instance
        for (int c = d.at(f, 0); c >= 0; c = d.n[c].next) {
            s.social = s.social || (d.n[c].type == Node::kStr && !strcmp(d.n[c].str, "social"));
            s.spectate = s.spectate || (d.n[c].type == Node::kStr && !strcmp(d.n[c].str, "spectate"));  // round SV2
            s.ctm = s.ctm || (d.n[c].type == Node::kStr && !strcmp(d.n[c].str, "ctm"));     // round K5
        }
        d.str(o, "instance", s.instance, sizeof s.instance);
        socialOn = s.social;
    }
    void me(const Doc& d, int o)
    {
        Item& it = push(Item::kMe);
        it.u.me.known = true;
        it.u.me.id = myId = d.num(o, "id", myId);
        d.str(o, "name", it.u.me.name, sizeof it.u.me.name);
        look(d, o, it.u.me.name);
        it.u.me.level = d.num(o, "level", 0);
        it.u.me.progress = d.num(o, "progress", 0);
        it.u.me.activeRace = d.num(o, "active_race", 0);
        it.u.me.activeSpectate = d.flag(o, "active_spectate");     // round SV2: Watch again
        it.u.me.nameSet = nameSet = d.num(o, "name_set", 1) != 0;  // round H5 (a stub without it: named)
        d.str(o, "notice", it.u.me.notice, sizeof it.u.me.notice);  // round K7: the looks' migration's notice
        d.str(o, "account", it.u.me.account, sizeof it.u.me.account);
        snprintf(it.text, sizeof it.text, "%s", it.u.me.name);
        int pt = d.get(o, "party");         // round S3: your party (null: none; SOCIAL.md 7.2)
        if (pt >= 0)
            party(d, pt, "");
        int tracks = d.get(o, "tracks");   // round TO: the hub's Track Packs tracks (GET /v1/me, PUT /v1/me/tracks)
        if (tracks >= 0) {
            PcHubMe& m = it.u.me;
            m.packsKnown = true;
            for (int c = d.at(tracks, 0); c >= 0 && m.packCount < kPcHubPackTracksMax; c = d.n[c].next) {
                PcHubPackTrack& p = m.packs[m.packCount];
                char game[12] = "", needs[12] = "";
                d.str(c, "game", game, sizeof game);
                p.pack = !strcmp(game, "ssx") ? kPcPackSsx : !strcmp(game, "tricky") ? kPcPackTricky : -1;
                d.str(c, "engine", p.engine, sizeof p.engine);
                d.str(c, "title", p.title, sizeof p.title);
                d.str(c, "hash", p.hash, sizeof p.hash);
                d.str(c, "needs", needs, sizeof needs);
                p.needs = !strcmp(needs, "pack") ? kPcHubNeedsPack : !strcmp(needs, "update") ? kPcHubNeedsUpdate
                          : kPcHubNeedsNothing;
                for (int k = d.at(d.get(c, "modes"), 0); k >= 0; k = d.n[k].next) {
                    char mode[16] = "";
                    snprintf(mode, sizeof mode, "%s", d.n[k].type == Node::kStr ? d.n[k].str : "");
                    for (int x = 0; x < kPcHubModeCount; x++)
                        if (!strcmp(mode, PcHubModeKey(x)))
                            p.modes |= 1u << x;
                }
                if (p.pack >= 0 && p.engine[0] && p.modes)
                    m.packCount++;
                else
                    memset(&p, 0, sizeof p);
            }
        }
    }
    void queue(const Doc& d, int o)
    {
        Item& it = push(Item::kQueue);
        PcHubQueue& q = it.u.queue;
        char st[16];
        d.str(o, "state", st, sizeof st);
        q.state = !strcmp(st, "searching") ? kPcHubQueueSearching : !strcmp(st, "found") ? kPcHubQueueFound
                  : kPcHubQueueIdle;
        q.ticket = ticket = q.state == kPcHubQueueIdle ? 0 : d.num(o, "ticket", ticket);
        q.found = d.num(o, "found", 0);
        q.needed = d.num(o, "needed", kPcHubSlots);
        q.elapsedMs = d.num(o, "elapsed_ms", 0);
        q.aiFillInMs = d.num(o, "ai_fill_in_ms", -1);
        q.waitingServer = d.flag(o, "waiting_server");
        q.count = members(d, d.get(o, "members"), q.members);
        char lad[16] = "";                          // round R3: a ranked search (RANKED.md 13: R2's fields)
        d.str(o, "ranked", lad, sizeof lad);
        q.ranked = lad[0] != 0;
        q.ladder = PcHubLadderOf(lad) == kPcHubLadderFreestyle ? kPcHubLadderFreestyle
                                                               : kPcHubLadderRace;     // (round URC)
        int w = d.get(o, "window");
        q.windowRp = w >= 0 && d.n[w].type == Node::kNum ? (int)d.n[w].num : -1;
        q.earlyStartInMs = d.num(o, "early_start_in_ms", -1);
        q.unrankedOffer = d.flag(o, "unranked_offer");
        q.duo = d.flag(o, "duo");
        int rk = d.get(o, "rank");
        if (rk >= 0 && d.n[rk].type == Node::kObj) {
            d.str(rk, "label", q.rankLabel, sizeof q.rankLabel);
            int pl = d.get(rk, "placement");
            q.rankPlayed = d.num(pl, "played", 0);
            q.rankOf = d.num(pl, "of", 0);
        }
        d.str(o, "reason", q.reason, sizeof q.reason);
        d.str(o, "message", q.message, sizeof q.message);
        int ps = d.get(o, "picks");                 // round MM (HUB.md 57): every queue the search waits in
        for (int c = ps >= 0 ? d.at(ps, 0) : -1; c >= 0 && q.pickCount < kPcHubPicksMax; c = d.n[c].next)
            pick(d, c, &q.picks[q.pickCount++]);
        int pk = d.get(o, "pick");                  // ... and a found answer's, the one that matched
        q.matchedKnown = pk >= 0 && d.n[pk].type == Node::kObj;
        if (q.matchedKnown)
            pick(d, pk, &q.matched);
    }
    /** Round MM: one of queue.status's picks (or its `pick`): a ranked ladder, or a Quick Match event and format. */
    static void pick(const Doc& d, int o, PcHubQueuePick* p)
    {
        char lad[16] = "", fmt[16] = "";
        d.str(o, "ranked", lad, sizeof lad);
        d.str(o, "format", fmt, sizeof fmt);
        p->ranked = lad[0] != 0;
        p->ladder = PcHubLadderOf(lad) == kPcHubLadderFreestyle ? kPcHubLadderFreestyle : kPcHubLadderRace;
        p->mode = d.num(o, "mode", 0);
        p->format = !strcmp(fmt, "showoff") ? kPcHubFormatShowoff : !strcmp(fmt, "jam") ? kPcHubFormatJam
                    : kPcHubFormatNone;
        p->found = d.num(o, "found", 0);
        p->needed = d.num(o, "needed", 0);
        p->aiFillInMs = d.num(o, "ai_fill_in_ms", -1);
        p->earlyStartInMs = d.num(o, "early_start_in_ms", -1);
        int w = d.get(o, "window");
        p->windowRp = w >= 0 && d.n[w].type == Node::kNum ? (int)d.n[w].num : -1;
        p->unrankedOffer = d.flag(o, "unranked_offer");
    }
    void lobby(const Doc& d, int o)
    {
        Item& it = push(Item::kLobby);
        PcHubLobby& l = it.u.lobby;
        char st[16];
        d.str(o, "state", st, sizeof st);
        l.state = !strcmp(st, "open") ? kPcHubLobbyOpen : !strcmp(st, "starting") ? kPcHubLobbyStarting
                  : !strcmp(st, "racing") ? kPcHubLobbyRacing : kPcHubLobbyNone;
        l.id = lobbyId = l.state == kPcHubLobbyNone ? 0 : d.num(o, "id", 0);
        d.str(o, "code", l.code, sizeof l.code);
        int s = d.get(o, "settings");
        track(d, d.get(s, "track"), &l.settings.track);
        l.settings.emptySlots = d.num(s, "empty_slots", 0);
        l.settings.visibility = d.num(s, "visibility", 0);
        l.settings.region = d.num(s, "region", 0);
        rules(d, d.get(s, "rules"), &l.settings);       // round OL1b
        l.count = members(d, d.get(o, "members"), l.members);
        // round SV2 (SPECTATORS.md 4.2): the spectators beside the riders (an older hub: none)
        for (int c = d.at(d.get(o, "spectators"), 0); c >= 0 && l.spectatorCount < kPcHubSpectatorsMax;
             c = d.n[c].next) {
            member(d, c, &l.spectators[l.spectatorCount]);
            l.spectators[l.spectatorCount++].spectator = true;
        }
        l.spectatorPlaces = d.num(o, "spectator_places", 0);
        l.matchmade = d.flag(o, "matchmade");           // round TV2 (HUB.md 63.4): a match lobby
        l.format = FormatOf(d, o);
        l.lastRace = d.num(o, "last_race", 0);
        l.nextInMs = d.num(o, "next_in_ms", -1);
        if (l.state == kPcHubLobbyNone)
            it.kind = Item::kGone, it.u.goneType = kPcHubLobbyClosed;
    }
    /**
     * Round OL1b: settings.rules (HUB.md section 25): format ("jam", "showoff" or ""), heats, heat_score ("best",
     * "total"), race_score ("points", "time"), contact, ai (round PM: a race's AI riders, 1 or 0), and Free Ride's
     * start, session, finish; missing ones are the event's defaults, then fitted to the event.
     */
    void rules(const Doc& d, int o, PcHubLobbySettings* s)
    {
        int event = PcHubTrackEvent(s->track);
        PcHubRules& r = s->rules;
        char f[16] = "", hs[16] = "", rs[16] = "";
        d.str(o, "format", f, sizeof f);
        PcHubRulesDefault(&r, event, !strcmp(f, "showoff") ? kPcHubFormatShowoff : kPcHubFormatJam);
        if (o < 0)
            return;
        d.str(o, "heat_score", hs, sizeof hs);
        d.str(o, "race_score", rs, sizeof rs);
        r.heats = d.num(o, "heats", r.heats);
        r.heatScore = !strcmp(hs, "total") ? kPcHubHeatTotal : kPcHubHeatBest;
        r.raceScore = !strcmp(rs, "time") ? kPcHubRaceTime : kPcHubRacePoints;
        r.contact = d.num(o, "contact", r.contact);
        r.start = d.num(o, "start", r.start);
        r.session = d.num(o, "session", r.session);
        r.finish = d.num(o, "finish", r.finish);
        // round PM (fork issue #49): absent (an older service): the default (round HUI: the track's, fork issue #83)
        r.ai = d.num(o, "ai", PcHubRulesAiDefault(s->track));
        PcHubRulesFit(&r, event, s->track.location);
    }
    enum { kVoteAnswer = -1 };      ///< round VC: match()'s @p kind for a vote call's answer
    /**
     * match.found's `match` (round TV2: @p kind 0; or match.vote's, match.decided's: kPcHubMatchVoted, ...; round VC:
     * kVoteAnswer, a vote call's answer: match.vote's, or match.decided's when your vote decided it).
     */
    void match(const Doc& d, int o, int kind = 0)
    {
        Item& it = push(kind ? Item::kMatchVote : Item::kMatch);
        it.matchKind = kind;
        PcHubMatch& m = it.u.match;
        m.known = true;
        m.id = d.num(o, "id", 0);
        m.fromLobby = d.flag(o, "from_lobby");
        track(d, d.get(o, "track"), &m.track);
        d.str(o, "server", m.server, sizeof m.server);
        m.pingMs = d.num(o, "ping_ms", 1);
        m.startsInMs = d.num(o, "starts_in_ms", 5000);
        m.count = members(d, d.get(o, "riders"), m.riders);
        char lad[16] = "";                          // round R3: the separate ranked queue's match
        d.str(o, "ranked", lad, sizeof lad);
        m.ranked = lad[0] != 0;
        m.ladder = PcHubLadderOf(lad) == kPcHubLadderFreestyle ? kPcHubLadderFreestyle : kPcHubLadderRace;
        char rl[16] = "";                           // round URC (RANKED.md 19): the ladder any rated match counts
        d.str(o, "ladder", rl, sizeof rl);          // toward (an older hub: the queue's only)
        m.ratedLadder = PcHubLadderOf(rl[0] ? rl : lad);
        m.rated = m.ratedLadder >= 0;
        m.ratedLadder = m.rated ? m.ratedLadder : kPcHubLadderRace;
        m.matchmade = d.flag(o, "matchmade");       // round TV2 (HUB.md 63.3): the vote, the match lobby after
        m.spectate = d.flag(o, "spectate");         // round SV2: you watch it; how many do
        m.spectators = d.num(o, "spectators", 0);
        m.format = FormatOf(d, o);
        ballot(d, d.get(o, "vote"), &m.ballot);
        if (m.ballot.known && d.get(o, "track") >= 0 && d.n[d.get(o, "track")].type != Node::kObj)
            memset(&m.track, 0, sizeof m.track);    // (track null while it votes: no title, no location)
        if (kind == kVoteAnswer)
            it.matchKind = m.ballot.decided ? kPcHubMatchDecided : kPcHubMatchVoted;
        if (kind)
            voteOnce(kind == kVoteAnswer);
        else
            voteLastKnown = false;                  // (match.found: the next vote is handed on whatever it holds)
    }
    /** Round VC: @p a and @p b hold the same vote: the times left aside (within half a second: each as of its sending,
     *  the answer just after the event). Both as parsed into a zeroed item (or voteLast). */
    static bool SameVote(const PcHubMatch& a, const PcHubMatch& b)
    {
        int de = a.ballot.endsInMs - b.ballot.endsInMs, ds = a.startsInMs - b.startsInMs;
        if (de < -500 || de > 500 || ds < -500 || ds > 500)
            return false;
        PcHubMatch x, y;
        memcpy(&x, &a, sizeof x);
        memcpy(&y, &b, sizeof y);
        x.ballot.endsInMs = y.ballot.endsInMs = x.startsInMs = y.startsInMs = 0;
        return !memcmp(&x, &y, sizeof x);
    }
    /**
     * Round VC: the vote just parsed (the ring's last item) handed on once. Your vote's call answers with the ballot
     * and the hub sends you the same ballot as match.vote (match.decided when your vote decided it): whichever comes
     * first is handed on and the other dropped as the same vote. An answer is dropped too when the events stream
     * brought a vote of that match with your option on it since the call went out: the hub's ballot after your vote,
     * as new as the answer or newer (never rolled back to it). Either path alone (the stream down, an answer without
     * its match) still hands every vote on. Under mu.
     */
    void voteOnce(bool answer)
    {
        Item& it = items[(itemHead + itemCount - 1) % kItemMax];
        const PcHubMatch& m = it.u.match;
        bool same = voteLastKnown && SameVote(voteLast, m);
        bool older = answer && voteEvents != voteCallFrom && voteEventMatch == m.id
                     && voteEventMine == m.ballot.mine;
        if (!answer) {
            voteEvents++;
            voteEventMatch = m.id, voteEventMine = m.ballot.mine;
        }
        if (same || older) {
            HostLog("hub", "http: vote %d: %s: handed on once", m.ballot.id, !answer ? "the hub's event after the "
                    "call's answer" : same ? "the call's answer after the hub's event" : "the call's answer after "
                    "newer events");
            itemCount--;
            return;
        }
        memcpy(&voteLast, &m, sizeof voteLast);
        voteLastKnown = true;
    }
    void race(const Doc& d, int o)
    {
        char hex[2 * kPcHubTokenBytes + 2];
        Item& it = push(Item::kRace);
        PcHubRace& r = it.u.race;
        r.known = true;
        r.raceId = raceId = d.num(o, "race_id", 0);
        r.slot = d.num(o, "slot", 0);
        r.spectate = d.flag(o, "spectate");         // round SV2: a spectator's (slot 0xFF), and how many watch
        r.spectators = d.num(o, "spectators", 0);
        d.str(o, "server", r.server, sizeof r.server);
        r.expiresMs = d.num(o, "expires_ms", 0);
        d.str(o, "token", hex, sizeof hex);
        if ((int)strlen(hex) == 2 * kPcHubTokenBytes) {
            for (int i = 0; i < kPcHubTokenBytes; i++) {
                unsigned int b;
                sscanf(hex + 2 * i, "%2x", &b);
                r.token[i] = (unsigned char)b;
            }
            r.tokenBytes = kPcHubTokenBytes;
        }
        memset(hex, 0, sizeof hex);
    }
    /** Round K5: GET /v1/me/career's `career` (null before the first session). */
    void career(const Doc& d, int o, int root)
    {
        Item& it = push(Item::kCareer);
        PcHubCareer& c = it.u.career;
        c.known = true;
        c.completion = -1;
        c.rider = -1;
        c.making = d.flag(root, "making");      // round K7: the career being made; the last equip order
        int eo = d.get(root, "order");
        if (eo >= 0 && d.n[eo].type == Node::kObj) {
            char st[16] = "";
            c.equipId = d.num(eo, "id", 0);
            d.str(eo, "state", st, sizeof st);
            c.equipState = !strcmp(st, "running") ? kPcHubCtmOrderRunning : !strcmp(st, "done") ? kPcHubCtmOrderDone
                           : !strcmp(st, "refused") ? kPcHubCtmOrderRefused : kPcHubCtmOrderNone;
            d.str(eo, "why", c.equipWhy, sizeof c.equipWhy);
        }
        if (d.n[o].type != Node::kObj)
            return;                             // (null: no career yet)
        c.has = true;
        c.seq = d.num(o, "seq", 0);
        d.str(o, "hash", c.hash, sizeof c.hash);
        c.rider = Change(d, o, "rider");            // (null: none yet)
        c.rider = c.rider >= 0 && c.rider < kPcHubCharacters ? c.rider : -1;
        int k = d.get(d.get(d.get(o, "summary"), "account"), "completion");     // (round K18: one per account)
        if (k >= 0 && d.n[k].type == Node::kNum)
            c.completion = (int)(d.n[k].num * 10.0 + 0.5);
        const int won = d.get(o, "medals_won");     // round K19: a row per rider with a medal
        c.wonKnown = won >= 0 && d.n[won].type == Node::kArr;
        for (int r = d.at(won, 0); r >= 0; r = d.n[r].next) {
            static const char* const kKinds[kPcHubMedalKinds] = {"race", "freestyle", "rivals", "peak_runs"};
            static const char* const kMedals[kPcHubMedals] = {"platinum", "gold", "silver", "bronze"};
            const int ch = d.num(r, "character", -1);
            for (int i = 0; ch >= 0 && ch < kPcHubCharacters && i < kPcHubMedalKinds; i++)
                for (int m = 0; m < kPcHubMedals; m++)
                    c.won[ch].n[i][m] = d.num(d.get(r, kKinds[i]), kMedals[m], 0);
        }
    }
    /** Round K5: a CTM session (career.segment, career.session, the session calls' `session`; null: none). */
    void ctm(const Doc& d, int o)
    {
        static const char* const kStates[] = {"", "waiting", "starting", "running", "ending", "parked", "ended"};
        Item& it = push(Item::kCtm);
        PcHubCtm& c = it.u.ctm;
        c.known = true;
        if (d.n[o].type != Node::kObj)
            return;                             // (null: no session)
        char word[16];
        c.id = d.num(o, "id", 0);
        d.str(o, "state", word, sizeof word);
        for (int i = 1; i < (int)(sizeof kStates / sizeof kStates[0]); i++)
            if (!strcmp(word, kStates[i]))
                c.state = i;
        c.character = d.num(o, "character", 0);
        d.str(o, "career", c.career, sizeof c.career);
        c.segments = d.num(o, "segments", 0);
        d.str(o, "why", c.why, sizeof c.why);
        d.str(o, "note", c.note, sizeof c.note);    // round K15
        int co = d.get(o, "coop");              // round K12: the partner, who is away
        if (co >= 0 && d.n[co].type == Node::kObj) {
            d.str(co, "partner", c.partner, sizeof c.partner);
            look(d, co, c.partner);             // (the partner's)
            d.str(co, "away", c.away, sizeof c.away);
            d.str(co, "partner_away", c.partnerAway, sizeof c.partnerAway);
            c.coopSlot = d.num(co, "slot", 0) == 1;
            c.partnerCharacter = d.num(co, "character", -1);
            c.runs = d.num(co, "runs", -1);     // round CTMDROP1
            c.partnerReady = d.num(co, "partner_ready", 0);
            const int lo = d.get(co, "lodge");  // round COLODGE: both in the lodge
            c.lodge.on = lo >= 0 && d.n[lo].type == Node::kObj;
            for (int i = 0; c.lodge.on && i < 2; i++) {
                const int side = d.get(lo, i ? "partner" : "you");
                d.str(side, "menu", word, sizeof word);
                c.lodge.menu[i] = -1;
                for (int k = 0; k < kPcHubLodgeMenus; k++)
                    if (!strcmp(word, kLodgeMenus[k]))
                        c.lodge.menu[i] = k;
                c.lodge.ready[i] = d.flag(side, "ready");
                d.str(side, "from", c.lodge.from[i], sizeof c.lodge.from[i]);
                if (i) {
                    c.lodge.partnerHere = d.flag(side, "here");
                    d.str(side, "career", c.lodge.partnerCareer, sizeof c.lodge.partnerCareer);
                }
            }
        }
        int nx = d.get(o, "next");
        if (nx >= 0 && d.n[nx].type == Node::kObj) {
            d.str(nx, "kind", word, sizeof word);
            c.nextKind = !strcmp(word, "event") ? kPcHubCtmEvent : kPcHubCtmWorld;
            c.nextEvent = d.num(nx, "event", 0);
            c.nextLocation = d.num(nx, "location", -1);
            c.nextStart = d.num(nx, "start", -1);
        } else {
            c.nextLocation = -1;
        }
        int st = d.get(o, "station");           // round K6: parked at a station; the lodge's last order
        c.stationLocation = st >= 0 && d.n[st].type == Node::kObj ? d.num(st, "location", -1) : -1;
        c.stationArg = c.stationLocation >= 0 ? d.num(st, "arg", 0) : 0;
        if (c.stationLocation >= 0)
            d.str(st, "from", c.stationFrom, sizeof c.stationFrom);
        int od = d.get(o, "order");
        if (od >= 0 && d.n[od].type == Node::kObj) {
            c.orderId = d.num(od, "id", 0);
            d.str(od, "state", word, sizeof word);
            c.orderState = !strcmp(word, "running") ? kPcHubCtmOrderRunning : !strcmp(word, "done")
                ? kPcHubCtmOrderDone : !strcmp(word, "refused") ? kPcHubCtmOrderRefused : kPcHubCtmOrderNone;
            d.str(od, "why", c.orderWhy, sizeof c.orderWhy);
        }
        int sg = d.get(o, "segment");
        if (sg < 0 || d.n[sg].type != Node::kObj)
            return;
        c.number = d.num(sg, "number", 0);
        c.joins = d.num(sg, "joins", 0);
        d.str(sg, "kind", word, sizeof word);
        c.kind = !strcmp(word, "event") ? kPcHubCtmEvent : kPcHubCtmWorld;
        c.event = d.num(sg, "event", 0);        // (round K15: a backcountry's event, 4-11)
        c.location = d.num(sg, "location", -1);
        c.start = d.num(sg, "start", -1);
        d.str(sg, "career", c.segCareer, sizeof c.segCareer);
        int cs = d.get(sg, "careers"), c0 = d.at(cs, 0), c1 = d.at(cs, 1);  // round K9: co-op's careers by slot
        c.segCareer2[0] = 0;
        if (c0 >= 0 && c1 >= 0 && d.n[c0].type == Node::kStr && d.n[c1].type == Node::kStr) {
            snprintf(c.segCareer, sizeof c.segCareer, "%s", d.n[c0].str);
            snprintf(c.segCareer2, sizeof c.segCareer2, "%s", d.n[c1].str);
        }
        d.str(sg, "result", c.result, sizeof c.result);
        int b = d.get(sg, "boundary");
        if (b >= 0 && d.n[b].type == Node::kObj) {
            d.str(b, "kind", c.boundary, sizeof c.boundary);
            c.boundaryLocation = d.num(b, "location", -1);
        }
        d.str(sg, "state", word, sizeof word);
        char hex[2 * kPcHubTokenBytes + 2];
        d.str(sg, "token", hex, sizeof hex);
        if (!strcmp(word, "running") && (int)strlen(hex) == 2 * kPcHubTokenBytes) {
            for (int i = 0; i < kPcHubTokenBytes; i++) {
                unsigned int v;
                sscanf(hex + 2 * i, "%2x", &v);
                c.token[i] = (unsigned char)v;
            }
            c.tokenBytes = kPcHubTokenBytes;
            c.live = true;
            d.str(sg, "server", c.server, sizeof c.server);
            c.slot = d.num(sg, "slot", 0);
            c.wireId = d.num(sg, "wire_id", 0);
        }
        memset(hex, 0, sizeof hex);
    }
    /** Round R3: an int member that may be null (kPcHubNoChange). */
    static int Change(const Doc& d, int o, const char* key)
    {
        int c = d.get(o, key);
        return c >= 0 && d.n[c].type == Node::kNum ? (int)d.n[c].num : kPcHubNoChange;
    }
    /** Round R3: race.results' `ladder` on a human's row (RANKED.md 6.2). */
    static void LadderLine(const Doc& d, int o, PcHubLadderLine* l)
    {
        memset(l, 0, sizeof *l);
        l->known = true;
        l->noShow = d.flag(o, "no_show");
        d.str(o, "label", l->label, sizeof l->label);
        d.str(o, "before", l->before, sizeof l->before);
        l->rp = d.num(o, "rp", -1);
        l->change = Change(d, o, "change");
        l->place = Change(d, o, "place");
        l->catchUp = Change(d, o, "catch_up");
        int pl = d.get(o, "placement");
        l->played = d.num(pl, "played", 0);
        l->of = d.num(pl, "of", 0);
        l->promoted = d.flag(o, "promoted");
        l->demoted = d.flag(o, "demoted");
        l->placedNow = d.flag(o, "placed_now");
    }
    /** Round R3: your row's `xp` (RANKED.md 6.2). */
    static void XpGain(const Doc& d, int o, PcHubXpGain* x)
    {
        memset(x, 0, sizeof *x);
        x->known = true;
        x->gained = d.num(o, "gained", 0);
        x->level = d.num(o, "level", 1);
        x->levelUp = d.flag(o, "level_up");
        x->intoLevel = d.num(o, "into_level", 0);
        x->levelXp = d.num(o, "level_xp", 0);
        for (int c = d.at(d.get(o, "lines"), 0); c >= 0 && x->lineCount < kPcHubXpLines; c = d.n[c].next) {
            PcHubXpLine& l = x->lines[x->lineCount++];
            d.str(c, "why", l.why, sizeof l.why);
            l.xp = d.num(c, "xp", 0);
        }
        for (int c = d.at(d.get(o, "unlocked"), 0); c >= 0 && x->unlockCount < kPcHubUnlocksMax; c = d.n[c].next) {
            PcHubUnlock& u = x->unlocked[x->unlockCount++];
            d.str(c, "kind", u.kind, sizeof u.kind);
            d.str(c, "name", u.name, sizeof u.name);
        }
    }
    /** Round R3: an ISO time's seconds from now on this PC's clock ("2026-12-16T10:00:00Z"; 0: none or past). */
    static int SecondsTo(const char* iso)
    {
        int y, mo, dd, h, mi, s;
        if (!iso || sscanf(iso, "%d-%d-%dT%d:%d:%d", &y, &mo, &dd, &h, &mi, &s) != 6)
            return 0;
        y -= mo <= 2;                           // days from the civil date (Howard Hinnant's)
        long long era = (y >= 0 ? y : y - 399) / 400;
        long long yoe = y - era * 400, doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + dd - 1;
        long long days = era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
        long long at = days * 86400 + h * 3600 + mi * 60 + s, left = at - (long long)time(0);
        return left > 0 ? (int)(left < 86400 * 7 ? left : 86400 * 7) : 0;
    }
    /** Round R3: one ladder's block of a profile (RANKED.md 6.2: ranked_ladder_state). */
    static void Rank(const Doc& d, int o, PcHubRank* r)
    {
        memset(r, 0, sizeof *r);
        char st[16] = "";
        d.str(o, "state", st, sizeof st);
        r->state = !strcmp(st, "locked") ? kPcHubRankLocked : !strcmp(st, "unranked") ? kPcHubRankUnranked
                   : !strcmp(st, "placement") ? kPcHubRankPlacement : !strcmp(st, "ranked") ? kPcHubRankRanked
                   : kPcHubRankNone;
        d.str(o, "label", r->label, sizeof r->label);
        r->rp = d.num(o, "rp", -1);
        r->inDivision = d.num(o, "in_division", 0);
        int pl = d.get(o, "placement");
        r->played = d.num(pl, "played", 0);
        r->of = d.num(pl, "of", 0);
        r->matches = d.num(o, "matches", 0);
        r->wins = d.num(o, "wins", 0);
        r->championPlace = d.num(o, "champion_place", 0);
        int g = d.get(o, "champion_gate");
        r->gateOpponents = d.num(g, "opponents", 0);
        r->gateOf = d.num(g, "of", 0);
        r->gateMatches = d.num(g, "matches", 0);
        r->gateMatchesOf = d.num(g, "matches_of", 0);
        d.str(d.get(o, "peak"), "label", r->peak, sizeof r->peak);
    }
    /** Round R3: GET /v1/me/profile or /v1/riders/{name}/profile (RANKED.md 6.2: profile_json). Under mu. */
    void profile(const Doc& d)
    {
        Item& it = push(Item::kProfile);
        PcHubProfile& p = it.u.profile;
        p.known = true;
        int rider = d.get(0, "rider");
        d.str(rider, "name", p.name, sizeof p.name);
        p.you = d.flag(rider, "you");
        p.hidden = d.flag(rider, "hidden");
        d.str(d.get(rider, "title"), "name", p.title, sizeof p.title);
        d.str(rider, "frame", p.frame, sizeof p.frame);
        p.banner = d.num(rider, "banner", 0);
        look(d, rider, p.name, &p.worn);                // round ACGAME
        achievements(d, d.get(0, "achievements"), &p.ach);
        p.mainCharacter = d.num(rider, "main_character", -1);
        char since[32] = "";
        d.str(rider, "member_since", since, sizeof since);
        snprintf(p.memberSince, sizeof p.memberSince, "%.10s", since);
        int lv = d.get(0, "level");
        p.level = d.num(lv, "level", 1);
        p.xp = d.num(lv, "xp", 0);
        p.intoLevel = d.num(lv, "into_level", 0);
        p.levelXp = d.num(lv, "level_xp", 0);
        int nu = d.get(lv, "next_unlock");
        p.nextLevel = d.num(nu, "level", 0);
        d.str(nu, "name", p.nextUnlock, sizeof p.nextUnlock);
        int rk = d.get(0, "ranked");
        p.ranksKnown = rk >= 0 && d.n[rk].type == Node::kObj;
        if (p.ranksKnown) {
            int s = d.get(rk, "season");
            d.str(s, "label", p.season, sizeof p.season);
            int riders = d.get(s, "riders");
            // round URC (RANKED.md 19): the second rating; round LM: `freestyle` (0.9.0's hub: `trick`; older:
            // `showoff`)
            const char* tk = d.get(rk, "freestyle") >= 0 ? "freestyle" : d.get(rk, "trick") >= 0 ? "trick" : "showoff";
            const char* tr = d.get(riders, "freestyle") >= 0 ? "freestyle"
                             : d.get(riders, "trick") >= 0   ? "trick" : "showoff";
            p.seasonRiders[kPcHubLadderRace] = d.num(riders, "race", 0);
            p.seasonRiders[kPcHubLadderFreestyle] = d.num(riders, tr, 0);
            Rank(d, d.get(rk, "race"), &p.ranks[kPcHubLadderRace]);
            Rank(d, d.get(rk, tk), &p.ranks[kPcHubLadderFreestyle]);
        }
        int tot = d.get(0, "totals");
        p.statsKnown = tot >= 0 && d.n[tot].type == Node::kObj;
        if (p.statsKnown) {
            p.races = d.num(tot, "races", 0);
            p.heats = d.num(tot, "heats", 0);
            p.finished = d.num(tot, "finished", 0);
            p.wins = d.num(tot, "wins", 0);
            p.podiums = d.num(tot, "podiums", 0);
            p.rideMinutes = d.num(tot, "ride_minutes", 0);
            p.freeRideMinutes = d.num(tot, "free_ride_minutes", 0);
            p.courses = d.num(tot, "courses", 0);
            int fav = d.get(tot, "favourite");
            char title[32] = "", ev[16] = "";
            d.str(fav, "title", title, sizeof title);
            d.str(fav, "event", ev, sizeof ev);
            if (title[0])
                snprintf(p.favourite, sizeof p.favourite, "%s (%s)", title, ev);
        }
        int recs = d.get(0, "records");
        p.recordsTotal = d.num(recs, "total", 0);
        for (int c = d.at(d.get(recs, "top"), 0); c >= 0 && p.recordCount < kPcHubProfileTop; c = d.n[c].next) {
            PcHubProfileRecord& r = p.records[p.recordCount++];
            d.str(c, "board", r.board, sizeof r.board);
            r.rank = d.num(c, "rank", 0);
            r.entries = d.num(c, "entries", 0);
            r.value = d.num(c, "value", -1);
            char kind[16] = "";
            d.str(c, "kind", kind, sizeof kind);
            r.time = !strcmp(kind, "time_ms");
        }
        for (int c = d.at(d.get(0, "courses"), 0); c >= 0 && p.courseCount < kPcHubProfileCourses;
             c = d.n[c].next) {
            PcHubProfileCourse& k = p.courseList[p.courseCount++];
            d.str(c, "title", k.title, sizeof k.title);
            d.str(c, "event", k.event, sizeof k.event);
            d.str(c, "board", k.board, sizeof k.board);
            k.location = d.num(c, "location", 0);
            k.pack = d.num(c, "pack", -1);
            k.races = d.num(c, "races", 0);
            k.finished = d.num(c, "finished", 0);
            k.wins = d.num(c, "wins", 0);
            k.podiums = d.num(c, "podiums", 0);
            int mc = d.get(c, "minutes");
            k.minutes = mc >= 0 && d.n[mc].type == Node::kNum ? (int)(d.n[mc].num + 0.5) : 0;
            int b = d.get(c, "best");
            k.best = b >= 0 && d.n[b].type == Node::kObj ? d.num(b, "value", -1) : -1;
            char kind[16] = "";
            d.str(b, "kind", kind, sizeof kind);
            k.bestTime = !strcmp(kind, "time_ms");
            k.bestRank = d.num(b, "rank", 0);
            k.bestEntries = d.num(b, "entries", 0);
        }
        for (int c = d.at(d.get(0, "recent"), 0); c >= 0 && p.matchCount < kPcHubProfileMatches; c = d.n[c].next) {
            PcHubProfileMatch& m = p.matches[p.matchCount++];
            d.str(c, "title", m.title, sizeof m.title);
            d.str(c, "event", m.event, sizeof m.event);
            d.str(c, "format", m.format, sizeof m.format);
            char at[32] = "";
            d.str(c, "at", at, sizeof at);
            snprintf(m.at, sizeof m.at, "%.10s", at);
            d.str(c, "run_key", m.runKey, sizeof m.runKey);
            char rl[16] = "";               // round URC: the ladder the match was rated on (null: unrated)
            d.str(c, "ranked", rl, sizeof rl);
            m.ladder = PcHubLadderOf(rl);
            m.ranked = m.ladder >= 0 || d.flag(c, "ranked");
            m.ladder = m.ladder >= 0 ? m.ladder : kPcHubLadderRace;
            m.place = d.num(c, "place", 0);
            m.humans = d.num(c, "humans", 0);
            m.riders = d.num(c, "riders", 0);
            m.value = d.num(c, "value", -1);
            char kind[16] = "";
            d.str(c, "kind", kind, sizeof kind);
            m.time = !strcmp(kind, "time_ms");
            m.rpChange = Change(d, c, "rp_change");
            m.rpPlace = Change(d, c, "rp_place");
            m.rpCatchUp = Change(d, c, "rp_catch_up");
            m.xp = d.num(c, "xp", -1);
        }
        int pv = d.get(0, "private");
        if (pv >= 0 && d.n[pv].type == Node::kObj) {
            int cd = d.get(pv, "cooldowns");
            char until[40] = "";
            d.str(cd, "until", until, sizeof until);
            p.cooldownS = SecondsTo(until);
            d.str(cd, "reason", p.cooldownWhy, sizeof p.cooldownWhy);
            int own = d.get(pv, "owned");
            for (int k = 0; k < kPcHubRewardKinds; k++) {       // round ACGAME: every kind ("titles", "trails" ...)
                char key[20];
                const int pass = k == kPcHubRewardBanner ? 2 : 1;   // (the levels' are numbers, the others' "banner_ids")
                for (int i = 0; i < pass; i++) {
                    snprintf(key, sizeof key, i ? "%s_ids" : "%ss", PcHubRewardKey(k));
                    for (int c = d.at(d.get(own, key), 0); c >= 0 && p.ownedCount < kPcHubOwnedMax; c = d.n[c].next) {
                        PcHubOwned& w = p.owned[p.ownedCount++];
                        w.kind = (signed char)k;
                        if (d.n[c].type == Node::kStr)
                            snprintf(w.id, sizeof w.id, "%s", d.n[c].str);
                        else
                            snprintf(w.id, sizeof w.id, "%d", (int)d.n[c].num);
                    }
                }
            }
            int prefs = d.get(pv, "prefs");
            p.prefHidden = d.flag(prefs, "hidden");
            for (int k = 0; k < kPcHubRewardKinds; k++)
                if (k != kPcHubRewardBanner)
                    d.str(prefs, PcHubRewardKey(k), p.pref.id[k], sizeof p.pref.id[k]);
            d.str(prefs, "banner_id", p.pref.id[kPcHubRewardBanner], sizeof p.pref.id[0]);
            if (!p.pref.id[kPcHubRewardBanner][0])
                snprintf(p.pref.id[kPcHubRewardBanner], sizeof p.pref.id[0], "%d", d.num(prefs, "banner", 0));
        }
    }
    void results(const Doc& d, int o)
    {
        Item& it = push(Item::kResults);
        PcHubLastRace& r = it.u.results;
        r.known = true;
        r.raceId = raceId = d.num(o, "race_id", 0);
        r.fromLobby = d.flag(o, "from_lobby");
        r.matchmade = d.flag(o, "matchmade");       // round TV2: its match lobby follows (no Race Again)
        char outcome[16];           // round H6: how it ended ("finished"; "called_off", "failed": no standings;
        d.str(o, "outcome", outcome, sizeof outcome);   // round N10: "crashed", the server crashed)
        r.outcome = !strcmp(outcome, "called_off") ? kPcHubRaceCalledOff
                    : !strcmp(outcome, "failed")   ? kPcHubRaceFailed
                    : !strcmp(outcome, "crashed")  ? kPcHubRaceCrashed
                    : !strcmp(outcome, "ended")    ? kPcHubRaceEnded      // round OL1b: the host ended it
                                                   : kPcHubRaceFinished;
        d.str(o, "reason", r.reason, sizeof r.reason);  // round SJ: a failed race's reason (optional; "": none)
        d.str(o, "replay", r.replay, sizeof r.replay);  // round RP3: the match's replay code (null: none)
        track(d, d.get(o, "track"), &r.track);
        int arr = d.get(o, "riders");
        for (int c = d.at(arr, 0); c >= 0 && r.count < kPcHubSlots; c = d.n[c].next) {
            PcHubStanding& s = r.riders[r.count++];
            s.place = d.num(c, "place", r.count);
            s.id = d.num(c, "id", -1);
            d.str(c, "name", s.name, sizeof s.name);
            s.character = (signed char)d.num(c, "character", -1);
            s.you = s.id > 0 && s.id == myId;
            s.autoRode = d.flag(c, "auto");
            s.finished = d.flag(c, "finished");
            s.timeMs = d.num(c, "time_ms", -1);
            s.slot = d.num(c, "slot", -1);
            s.score = d.num(c, "score", -1);        // round OM1a: a Showoff's points, its frozen (AUTO) mark
            s.scoreFrozen = d.flag(c, "frozen");
            s.boardRank = d.num(c, "rank", 0);      // round LB1: the leaderboard's badges (a human's eligible run)
            s.boardBest = d.num(c, "best", -1);
            s.newBest = d.flag(c, "new_best");
            s.matchTotal = d.num(c, "match_total", 0);      // round LU (fork issue #73): a match's total
            r.matchTotals = (r.count == 1 || r.matchTotals) && d.get(c, "match_total") >= 0;
            s.bestHeat = d.num(c, "best_heat", -1);         // round LM: the BEST HEAT column (null: -1)
            s.level = d.num(c, "level", 0);         // round R3: the level, the rank line, your XP
            int lad = d.get(c, "ladder");
            if (lad >= 0 && d.n[lad].type == Node::kObj)
                LadderLine(d, lad, &s.ladder);
            int xp = d.get(c, "xp");
            if (s.you && xp >= 0 && d.n[xp].type == Node::kObj)
                XpGain(d, xp, &r.xp);
        }
        int rk = d.get(o, "ranked");                // round R3: the block of a match that counts (URC: any rated)
        if (rk >= 0 && d.n[rk].type == Node::kObj) {
            char lad[16] = "";
            d.str(rk, "ladder", lad, sizeof lad);
            r.ranked = true;
            r.ladder = PcHubLadderOf(lad) == kPcHubLadderFreestyle ? kPcHubLadderFreestyle : kPcHubLadderRace;
            r.rated = d.flag(rk, "rated");
            d.str(rk, "why", r.why, sizeof r.why);
        }
        char format[16];                            // round OM1a: the trick format and the 1v1's result
        d.str(o, "format", format, sizeof format);
        r.format = !strcmp(format, "showoff") ? kPcHubFormatShowoff : kPcHubFormatNone;
        int match = d.get(o, "match");
        char result[16] = "", scoring[16] = "";
        if (match >= 0) {
            d.str(match, "result", result, sizeof result);
            d.str(match, "scoring", scoring, sizeof scoring);   // round LU: a race match's points or time (a trick
        }                                                       // format's `match` is its outcome: never time)
        r.matchTime = !strcmp(scoring, "time");
        r.scoring = !strcmp(scoring, "time") ? kPcHubScoringTime : !strcmp(scoring, "points") ? kPcHubScoringPoints
                    : !strcmp(scoring, "best") ? kPcHubScoringBest : !strcmp(scoring, "total") ? kPcHubScoringTotal
                                                                                               : kPcHubScoringNone;
        r.heatsPlayed = match >= 0 ? d.num(match, "played", 0) : 0;     // round LM (the hub keeps it for Jam / Showoff)
        r.matchResult = !strcmp(result, "win") ? kPcHubMatchWin : !strcmp(result, "draw") ? kPcHubMatchDraw
                                                                                            : kPcHubMatchNone;
        r.winnerSlot = match >= 0 ? d.num(match, "winner_slot", -1) : -1;
        int board = d.get(o, "board");          // round LB3: the leaderboard its runs went on (an older hub: the
        if (board >= 0)                         // track's, when a rider has a rank there)
            d.str(board, "id", r.board, sizeof r.board);
        for (int i = 0; !r.board[0] && i < r.count; i++)
            if (r.riders[i].boardRank > 0)
                PcHubBoardIdOf(r.track, r.format, r.board, sizeof r.board);
    }
    void vote(const Doc& d, int o)
    {
        Item& it = push(Item::kVote);
        PcHubVote& v = it.u.vote;
        v.open = d.flag(o, "open");
        v.yes = d.num(o, "yes", 0);
        v.needed = d.num(o, "needed", 0);
        v.voters = d.num(o, "voters", 0);
        v.leftMs = d.num(o, "left_ms", 0);
        int ids = d.get(o, "yes_ids");
        it.yesCount = 0;
        for (int c = d.at(ids, 0); c >= 0; c = d.n[c].next) {
            v.mine = v.mine || (myId > 0 && (int)d.n[c].num == myId);
            if (it.yesCount < kPcHubSlots)
                it.yesIds[it.yesCount++] = (int)d.n[c].num;
        }
    }
    /** Round LB3: a board's row or a best (LEADERBOARDS.md 9.3, 9.4) into @p row. */
    static void RecordRow(const Doc& d, int o, PcHubRecordRow* row)
    {
        memset(row, 0, sizeof *row);
        row->rank = d.num(o, "rank", 0);
        d.str(o, "name", row->name, sizeof row->name);
        row->character = (signed char)d.num(o, "character", -1);
        row->value = d.num(o, "value", 0);
        row->you = d.flag(o, "you");
        char format[16];                            // round LE: race | jam | showoff (an older hub: none)
        d.str(o, "format", format, sizeof format);
        row->showoff = !strcmp(format, "showoff");
        d.str(o, "career", format, sizeof format);  // round K15 (HUB.md 77): solo | coop (a hub with CTM)
        row->career = !strcmp(format, "coop") ? kPcHubRunCoop : !strcmp(format, "solo") ? kPcHubRunCareer
                      : kPcHubRunOpen;
    }
    /** Round LB3: a records read's answer (@p r: which) into the model. Under mu. */
    void records(const PcHubRequest& r, const Doc& d)
    {
        if (r.kind == kPcHubReqRecords) {           // GET /v1/records (9.2)
            Item& it = push(Item::kBoards);
            PcHubBoards& b = it.u.boards;
            b.known = true;
            d.str(0, "epoch", b.epoch, sizeof b.epoch);
            int epochs = d.get(0, "epochs");
            for (int c = d.at(epochs, 0); c >= 0; c = d.n[c].next) {
                char id[33];
                d.str(c, "id", id, sizeof id);
                if (!strcmp(id, b.epoch))
                    d.str(c, "label", b.epochLabel, sizeof b.epochLabel);
            }
            if (!b.epochLabel[0])
                snprintf(b.epochLabel, sizeof b.epochLabel, "%s", b.epoch);
            int arr = d.get(0, "boards");
            for (int c = d.at(arr, 0); c >= 0 && b.count < kPcHubBoardsMax; c = d.n[c].next) {
                char game[16], kind[16], type[16];
                d.str(c, "game", game, sizeof game);
                // round TO: a Track Packs track's boards (its game's own "peak" in the picker); an older conversion's
                // (`current` false) left out
                int pack = !strcmp(game, "ssx3") ? -1 : !strcmp(game, "ssx") ? kPcPackSsx
                           : !strcmp(game, "tricky") ? kPcPackTricky : -2;
                int cur = d.get(c, "current");
                if (pack == -2 || (pack < 0) != (d.num(c, "pack", -1) < 0)
                    || (cur >= 0 && d.n[cur].type == Node::kBool && !d.n[cur].num))
                    continue;
                PcHubBoardInfo& x = b.boards[b.count++];
                memset(&x, 0, sizeof x);
                x.pack = pack;
                x.current = true;
                d.str(c, "engine", x.engine, sizeof x.engine);
                d.str(c, "id", x.id, sizeof x.id);
                d.str(c, "name", x.name, sizeof x.name);
                d.str(c, "title", x.title, sizeof x.title);
                d.str(c, "event_name", x.eventName, sizeof x.eventName);
                d.str(c, "kind", kind, sizeof kind);
                d.str(c, "type", type, sizeof type);
                x.location = d.num(c, "location", 0);
                x.type = pack >= 0 ? kPcHubTypePack : PcHubTypeOfKey(type);
                x.type = x.type < 0 ? kPcHubTypeRace : x.type;
                x.peak = pack >= 0 ? kPcHubRecordsPackPeak + pack : d.num(c, "peak", 1);
                x.time = !strcmp(kind, "time_ms");
                x.entries = d.num(c, "entries", 0);
            }
        } else if (r.kind == kPcHubReqBoard) {      // GET /v1/records/{board}?limit=10&around=me (9.3)
            Item& it = push(Item::kBoard);
            PcHubBoard& b = it.u.board;
            snprintf(b.id, sizeof b.id, "%s", r.board);
            b.total = d.num(0, "total", 0);
            int arr = d.get(0, "rows");
            for (int c = d.at(arr, 0); c >= 0 && b.count < kPcHubBoardTop; c = d.n[c].next)
                RecordRow(d, c, &b.rows[b.count++]);
            arr = d.get(0, "around");               // null: not asked; []: no row of yours
            for (int c = d.at(arr, 0); c >= 0 && b.aroundCount < kPcHubAroundMax; c = d.n[c].next)
                RecordRow(d, c, &b.around[b.aroundCount++]);
            int you = d.get(0, "viewer_row");
            b.hasYou = you >= 0 && d.n[you].type == Node::kObj;
            if (b.hasYou)
                RecordRow(d, you, &b.you);
        } else {                                    // GET /v1/me/records (9.4)
            Item& it = push(Item::kBests);
            PcHubBests& b = it.u.bests;
            b.known = true;
            int arr = d.get(0, "bests");
            for (int c = d.at(arr, 0); c >= 0 && b.count < kPcHubBoardsMax; c = d.n[c].next) {
                PcHubBest& x = b.bests[b.count++];
                d.str(c, "board", x.board, sizeof x.board);
                x.entries = d.num(c, "entries", 0);
                RecordRow(d, c, &x.row);
            }
        }
    }
    // ---- round S3: the social snapshot, the party, Recent riders (SOCIAL.md 7.2; latest-wins slots: 6.6) ----

    /** A presence state's word as PcHubPresenceState. */
    static int PresenceOf(const char* w)
    {
        return !strcmp(w, "hub") ? kPcHubPresHub : !strcmp(w, "searching") ? kPcHubPresSearching
               : !strcmp(w, "lobby") ? kPcHubPresLobby : !strcmp(w, "racing") ? kPcHubPresRacing : kPcHubPresOffline;
    }
    /** A date's first ten characters ("2026-12-16") of string @p key of @p o into @p out (11). */
    static void Date(const Doc& d, int o, const char* key, char* out)
    {
        char at[40];
        d.str(o, key, at, sizeof at);
        snprintf(out, 11, "%.10s", at);
    }
    /** GET /v1/friends' `social` (or friends.updated's) into the social slot and its marker. Under mu. */
    void social(const Doc& d, int o)
    {
        if (o < 0 || d.n[o].type != Node::kObj)
            return;
        PcHubSocial& s = *socialSlot;
        memset(&s, 0, sizeof s);
        s.known = true;
        for (int c = d.at(d.get(o, "friends"), 0); c >= 0 && s.friendCount < kPcHubFriendsMax; c = d.n[c].next) {
            PcHubFriend& f = s.friends[s.friendCount++];
            d.str(c, "name", f.name, sizeof f.name);
            f.level = d.num(c, "level", 0);
            look(d, c, f.name, 0, false);               // round ACGAME
            Date(d, c, "since", f.since);
            f.inParty = d.flag(c, "in_party");
            f.invited = d.flag(c, "invited");
            int pr = d.get(c, "presence");
            char st[16];
            d.str(pr, "state", st, sizeof st);
            PcHubPresence& p = f.presence;
            p.state = PresenceOf(st);
            d.str(pr, "event", p.event, sizeof p.event);
            d.str(pr, "format", p.format, sizeof p.format);
            d.str(pr, "course", p.course, sizeof p.course);
            p.riders = d.num(pr, "riders", 0);
            p.of = d.num(pr, "of", 0);
            p.ranked = d.flag(pr, "ranked");
            p.party = d.num(pr, "party", 0);
            p.joinable = d.flag(pr, "joinable");
            d.str(pr, "why", p.why, sizeof p.why);
            p.spectating = d.flag(pr, "spectating");    // round SV2
            p.spectators = d.num(pr, "spectators", 0);
        }
        for (int c = d.at(d.get(o, "requests_in"), 0); c >= 0 && s.inCount < kPcHubRequestsInMax; c = d.n[c].next) {
            PcHubRequestRow& r = s.in[s.inCount++];
            d.str(c, "name", r.name, sizeof r.name);
            r.level = d.num(c, "level", 0);
            Date(d, c, "at", r.at);
            r.quiet = d.flag(c, "quiet");
        }
        for (int c = d.at(d.get(o, "requests_out"), 0); c >= 0 && s.outCount < kPcHubRequestsOutMax;
             c = d.n[c].next) {
            PcHubRequestRow& r = s.out[s.outCount++];
            d.str(c, "name", r.name, sizeof r.name);
            Date(d, c, "at", r.at);
        }
        unsigned int now = PcHubNowMs();
        for (int c = d.at(d.get(o, "invites"), 0); c >= 0 && s.inviteCount < kPcHubInvitesMax; c = d.n[c].next) {
            PcHubInvite& v = s.invites[s.inviteCount++];
            char kind[8];
            d.str(c, "id", v.id, sizeof v.id);
            d.str(c, "kind", kind, sizeof kind);
            v.kind = !strcmp(kind, "lobby") ? kPcHubInviteLobby : kPcHubInviteParty;
            d.str(c, "from", v.from, sizeof v.from);
            v.expiresInMs = d.num(c, "expires_in_ms", 0);
            v.expiresAt = now + (unsigned int)(v.expiresInMs > 0 ? v.expiresInMs : 0);
            int x = d.get(c, v.kind == kPcHubInviteLobby ? "lobby" : "party");
            v.riders = d.num(x, "riders", 0);
            d.str(x, "event", v.event, sizeof v.event);
            d.str(x, "format", v.format, sizeof v.format);
            d.str(x, "course", v.course, sizeof v.course);
        }
        for (int c = d.at(d.get(o, "blocked"), 0); c >= 0 && s.blockedCount < kPcHubBlockedMax; c = d.n[c].next) {
            PcHubBlockedRow& b = s.blocked[s.blockedCount++];
            d.str(c, "name", b.name, sizeof b.name);
            Date(d, c, "at", b.at);
        }
        int pf = d.get(o, "prefs");
        char from[24];
        d.str(pf, "requests", from, sizeof from);
        s.requestsFrom = !strcmp(from, "nobody") ? kPcHubFromNobody
                         : !strcmp(from, "friends_of_friends") ? kPcHubFromFriendsOfFriends : kPcHubFromAnyone;
        s.appearOffline = d.flag(pf, "appear_offline");
        s.partyOpen = d.num(pf, "party_open", 1) != 0;
        int lim = d.get(o, "limits");
        s.limitFriends = d.num(lim, "friends", kPcHubFriendsMax);
        s.limitOut = d.num(lim, "requests_out", kPcHubRequestsOutMax);
        socialFresh = true;
        if (!socialMarked) {
            push(Item::kSocialMark);        // (a full ring drops its oldest first: maybe our old marker)
            socialMarked = true;
        }
    }
    /** A `party` (null: none) with @p reason into the party slot and its marker. Under mu. */
    void party(const Doc& d, int o, const char* reason)
    {
        PcHubParty& p = *partySlot;
        char keep[kPcHubTextMax];           // a reason not passed on yet holds when a newer party brings none
        snprintf(keep, sizeof keep, "%s", partyFresh && !reason[0] ? p.reason : reason);
        memset(&p, 0, sizeof p);
        p.known = true;
        snprintf(p.reason, sizeof p.reason, "%s", keep);
        if (o >= 0 && d.n[o].type == Node::kObj) {
            p.in = true;
            d.str(o, "leader", p.leader, sizeof p.leader);
            p.open = d.flag(o, "open");
            char st[16];
            d.str(o, "state", st, sizeof st);
            p.state = PresenceOf(st);
            for (int c = d.at(d.get(o, "members"), 0); c >= 0 && p.count < kPcHubSlots; c = d.n[c].next) {
                PcHubPartyMember& m = p.members[p.count++];
                PcHubMember row;            // (the riders and looks as a lobby member's)
                member(d, c, &row);
                snprintf(m.name, sizeof m.name, "%s", row.name);
                m.level = row.level;
                m.riders = row.riders;
                m.leader = d.flag(c, "leader");
                m.you = d.flag(c, "you");
                m.away = d.flag(c, "away");
                d.str(c, "busy", m.busy, sizeof m.busy);
            }
        }
        partyFresh = true;
        if (!partyMarked) {
            push(Item::kPartyMark);
            partyMarked = true;
        }
    }
    /** GET /v1/riders/recent's answer (status @p st) as an item. Under mu. */
    void recent(const Doc& d, int st, bool json)
    {
        Item& it = push(Item::kRecent);
        PcHubRecent& r = it.u.recent;
        r.known = true;
        char word[32] = "";
        if (json)
            d.str(0, "error", word, sizeof word);
        r.error = st >= 200 && st < 300 ? kPcHubOk : ErrorKind(st, word);
        for (int c = d.at(d.get(0, "riders"), 0); json && c >= 0 && r.count < kPcHubRecentMax; c = d.n[c].next) {
            PcHubRecentRow& x = r.rows[r.count++];
            d.str(c, "name", x.name, sizeof x.name);
            x.level = d.num(c, "level", 0);
            Date(d, c, "last_raced", x.lastRaced);
            d.str(c, "course", x.course, sizeof x.course);
            x.isFriend = d.flag(c, "friend");
            x.sent = d.flag(c, "sent");
            x.wantsYou = d.flag(c, "wants_you");
            x.blocked = d.flag(c, "blocked");
        }
    }
    /** A reply's or an event's objects into the model, in a fixed order. Under mu. */
    /** Round RP3: a replay's or a row's `plays` (true, false, null) as PcHubReplayPlays. */
    static int Plays(const Doc& d, int o)
    {
        int c = d.get(o, "plays");
        return c < 0 || d.n[c].type != Node::kBool ? kPcHubPlaysUnknown : d.n[c].num ? kPcHubPlaysYes : kPcHubPlaysNo;
    }
    /** Round RP3: an ISO time's date ("2026-12-17T10:00:00Z" -> "2026-12-17"). */
    static void DateOf(const Doc& d, int o, const char* key, char* out)
    {
        char iso[40];
        d.str(o, key, iso, sizeof iso);
        snprintf(out, 11, "%.10s", iso);
    }
    /** Round RP3: a format's word as PcHubFormat. */
    static int FormatOf(const Doc& d, int o)
    {
        char f[12];
        d.str(o, "format", f, sizeof f);
        return !strcmp(f, "showoff") ? kPcHubFormatShowoff : !strcmp(f, "jam") ? kPcHubFormatJam : kPcHubFormatNone;
    }
    /** Round RP3: GET /v1/replays/{code} (or a save's answer): `replay`. Under mu. */
    void replayInfo(const Doc& d)
    {
        int o = d.get(0, "replay");
        if (o < 0)
            return;
        Item& it = push(Item::kReplay);
        PcHubReplay& r = it.u.replay;
        r.known = true;
        d.str(o, "code", r.code, sizeof r.code);
        track(d, d.get(o, "track"), &r.track);
        d.str(o, "track_hash", r.trackHash, sizeof r.trackHash);
        d.str(o, "event", r.event, sizeof r.event);
        d.str(o, "event_name", r.eventName, sizeof r.eventName);
        r.format = FormatOf(d, o);
        r.heats = d.num(o, "heats", 1);
        DateOf(d, o, "at", r.at);
        char kind[12];
        d.str(o, "kind", kind, sizeof kind);
        r.time = !strcmp(kind, "time_ms");
        int arr = d.get(o, "riders");
        for (int c = d.at(arr, 0); c >= 0 && r.count < kPcHubSlots; c = d.n[c].next) {
            PcHubReplayRider& x = r.riders[r.count++];
            x.slot = d.num(c, "slot", r.count - 1);
            d.str(c, "name", x.name, sizeof x.name);
            look(d, c, x.name);
            x.character = (signed char)d.num(c, "character", -1);
            x.ai = d.flag(c, "ai");
            x.deleted = d.flag(c, "deleted");
            x.you = d.flag(c, "you");
            x.finished = d.flag(c, "finished");
            x.dnf = d.flag(c, "dnf");
            x.autoRode = d.flag(c, "auto");
            x.place = d.num(c, "place", 0);
            x.value = d.num(c, "value", -1);
        }
        d.str(o, "build", r.build, sizeof r.build);
        r.plays = Plays(d, o);
        d.str(o, "changed_in", r.changedIn, sizeof r.changedIn);
        r.ready = d.flag(o, "ready");
        r.bytes = d.num(o, "bytes", 0);
        d.str(o, "sha256", r.sha256, sizeof r.sha256);
        r.saved = d.flag(o, "saved");
        r.canSave = d.flag(o, "can_save");
        r.kept = d.flag(o, "kept");
    }
    /** Round RP3: GET /v1/me/replays. Under mu. */
    void replaysList(const Doc& d)
    {
        Item& it = push(Item::kReplays);
        PcHubReplays& r = it.u.replays;
        r.known = true;
        r.savedMax = d.num(0, "saved_max", kPcHubReplaysMax);
        for (int k = 0; k < 2; k++) {
            int arr = d.get(0, k ? "saved" : "recent");
            PcHubReplayRow* rows = k ? r.saved : r.recent;
            int& n = k ? r.savedCount : r.recentCount;
            for (int c = d.at(arr, 0); c >= 0 && n < kPcHubReplaysMax; c = d.n[c].next) {
                PcHubReplayRow& x = rows[n++];
                d.str(c, "code", x.code, sizeof x.code);
                track(d, d.get(c, "track"), &x.track);
                d.str(c, "event", x.event, sizeof x.event);
                d.str(c, "event_name", x.eventName, sizeof x.eventName);
                x.format = FormatOf(d, c);
                x.heats = d.num(c, "heats", 1);
                DateOf(d, c, "at", x.at);
                x.place = d.num(c, "place", 0);
                x.value = d.num(c, "value", -1);
                char kind[12];
                d.str(c, "kind", kind, sizeof kind);
                x.time = !strcmp(kind, "time_ms");
                x.plays = Plays(d, c);
                d.str(c, "changed_in", x.changedIn, sizeof x.changedIn);
                x.ready = d.flag(c, "ready");
                x.saved = d.flag(c, "saved");
                x.kept = d.flag(c, "kept");
            }
        }
    }
    /** Round RP3: the replay calls' refusals in their own kinds (the generic map reads not_found as a lobby's). */
    static int ReplayError(int error, const char* word)
    {
        return !strcmp(word, "not_found") ? kPcHubReplayGone : !strcmp(word, "not_ready") ? kPcHubReplayNotReady
               : !strcmp(word, "save_limit") ? kPcHubReplaySaveLimit : !strcmp(word, "not_a_rider")
               ? kPcHubReplayNotRider : !strcmp(word, "replays_off") ? kPcHubReplaysOff
               : error == kPcHubLobbyNotFound ? kPcHubReplayGone : error;
    }

    void apply(const Doc& d, int root, int matchKind = 0)
    {
        int o;
        if ((o = d.get(root, "status")) >= 0)
            status(d, o);
        if ((o = d.get(root, "me")) >= 0)
            me(d, o);
        if ((o = d.get(root, "queue")) >= 0)
            queue(d, o);
        if ((o = d.get(root, "lobby")) >= 0)
            lobby(d, o);
        if ((o = d.get(root, "match")) >= 0)
            match(d, o, matchKind);
        if ((o = d.get(root, "results")) >= 0)
            results(d, o);
        if ((o = d.get(root, "vote")) >= 0)
            vote(d, o);
        if ((o = d.get(root, "race")) >= 0)
            race(d, o);
        if ((o = d.get(root, "social")) >= 0)      // round S3: friends.updated, a social call's snapshot
            social(d, o);
        if ((o = d.get(root, "career")) >= 0)      // round K5: GET /v1/me/career
            career(d, o, root);
        else if (d.get(root, "order") >= 0 && d.get(root, "session") < 0)
            push(Item::kCareerOrder);               // round K7: an equip order's answer (running): ask again
        if ((o = d.get(root, "session")) >= 0)     // round K5: career.segment, career.session, the session calls'
            ctm(d, o);
        if ((o = d.get(root, "party")) >= 0) {     // round S3: party.updated, a party call's, a join's
            char why[kPcHubTextMax];
            d.str(root, "reason", why, sizeof why);
            party(d, o, why);
        }
    }

    // ---- the worker ----

    /** One call: @return the status (-1 unreachable); @p out the body. */
    int call(const char* method, const char* path, const char* body, Buf* out)
    {
        char auth[kPcHubTokenMax];
        pthread_mutex_lock(&mu);
        snprintf(auth, sizeof auth, "%s", access);
        pthread_mutex_unlock(&mu);
        Conn c;
        int st = c.open(host, port, secure, method, path, auth, body, 5000);
        PcHubWipe(auth, sizeof auth);
        char buf[2048];
        int k;
        while (st >= 0 && (k = c.read(buf, sizeof buf)) > 0)
            out->add(buf, k);
        return st;
    }

    /**
     * Round LB3: a public GET of @p path without the sign-in (the boards' index: so its ETag holds), with
     * If-None-Match @p tag when it is not "" (304: unchanged); the reply's ETag into @p etag. @return the status
     */
    int callPublic(const char* path, const char* tag, char* etag, int etagSize, Buf* out)
    {
        char extra[128] = "";
        if (tag[0])
            snprintf(extra, sizeof extra, "If-None-Match: %s\r\n", tag);
        Conn c;
        int st = c.open(host, port, secure, "GET", path, "", 0, 5000, extra);
        if (st >= 0)
            c.header("ETag", etag, etagSize);
        char buf[2048];
        int k;
        while (st >= 0 && (k = c.read(buf, sizeof buf)) > 0)
            out->add(buf, k);
        return st;
    }

    /**
     * Round H5: a reply's tokens (access, and a rotated refresh token: stored again) and its objects; then the
     * sign-in's state from the account's name. @p fresh: a new sign-in (the device flow), not a renewal.
     */
    void takeTokens(const Doc& d, bool fresh)
    {
        char rt[kPcHubTokenMax];
        pthread_mutex_lock(&mu);
        d.str(0, "access", access, sizeof access);
        d.str(0, "refresh", rt, sizeof rt);
        if (rt[0])
            snprintf(refresh, sizeof refresh, "%s", rt);
        if (fresh)
            session++, lobbyId = ticket = raceId = 0;
        booted = true;                      // round HL: the game signed in (later renewals are not its boot)
        apply(d, 0);
        setAuth(nameSet ? kPcHubAuthSignedIn : kPcHubAuthNeedName, kPcHubWhyNone, "");
        pthread_cond_broadcast(&cv);
        pthread_mutex_unlock(&mu);
        if (rt[0] && !viaLauncher && !PcHubStoreSave(service, rt))
            HostLog("hub", "http: the sign-in works for this run only (not stored)");
        PcHubWipe(rt, sizeof rt);
    }

    /**
     * Round H5: the account's session for a call: the access token; else the test name's sign-in, or a renewal from
     * the refresh token (the silent sign-in). @return 1 when in; else @p failSt the status (401: signed out)
     */
    bool signIn(int* failSt = 0, Buf* failReply = 0)
    {
        pthread_mutex_lock(&mu);
        bool in = access[0] != 0, test = dev, have = viaLauncher ? launcherIn : refresh[0] != 0;
        int state = authNow.state;
        if (!in && !test && !have && state != kPcHubAuthStarting && state != kPcHubAuthWaiting)
            setAuth(kPcHubAuthSignedOut, authNow.why, authNow.text);    // nothing to renew: the sign-in screen
        pthread_mutex_unlock(&mu);
        if (in)
            return true;
        if (!test) {
            if (!have) {
                if (failSt)
                    *failSt = 401;
                return false;
            }
            return renew(failSt, failReply);
        }
        char body[112];
        Buf own;
        Buf& reply = failReply ? *failReply : own;  // round H3: a refusal's body goes back to the caller
        reply.clear();
        snprintf(body, sizeof body, "{\"name\":\"%s\"%s}", name_, booted ? "" : ",\"boot\":true");   // round HL
        int st = call("POST", "/v1/auth/dev", body, &reply);
        Doc d;
        if (st != 200 || !d.parse(reply.c_str())) {
            if (failSt)
                *failSt = st == 200 ? -1 : st;  // round H3: the refusal's own status (426 Update needed), not -1
            return false;
        }
        pthread_mutex_lock(&mu);
        d.str(0, "access", access, sizeof access);
        apply(d, 0);
        signIns++;
        booted = true;
        setAuth(kPcHubAuthSignedIn, kPcHubWhyNone, "");
        pthread_cond_broadcast(&cv);
        pthread_mutex_unlock(&mu);
        HostLog("hub", "http: signed in to %s:%d as %s (account %d)", host, port, name_[0] ? name_ : "(the service's "
                "pick)", myId);
        reply.clear();                      // the caller's call goes in the same buffer
        return access[0] != 0;
    }

    /**
     * Round AV3: the launcher's renewal (pc/launcher.h "renew"): it spends its stored refresh token, keeps the rotated
     * one and answers with the hub's reply without it. @return the hub's status (-1: the hub unreached, or the channel
     * gone: then @p gone), the reply's body in @p reply
     */
    int renewByLauncher(Buf& reply, bool* gone)
    {
        pthread_mutex_lock(&mu);    // round HL (fork issue #6): the game's first renewal is its sign-in ("boot")
        bool boot = !booted;
        pthread_mutex_unlock(&mu);
        char* body = (char*)malloc(kPcLauncherLineMax);
        if (!body)
            return -1;
        int st = PcLauncherAsk(boot ? "renew boot" : "renew", body, kPcLauncherLineMax, 30000);
        *gone = st < 0;
        reply.add(body, (int)strlen(body));
        PcHubWipe(body, kPcLauncherLineMax);
        free(body);
        return st > 0 ? st : -1;
    }

    /** Round H5: POST /v1/auth/refresh {refresh}: the silent sign-in, or a 401's renewal. @return 1 when in */
    bool renew(int* failSt, Buf* failReply)
    {
        Buf own;
        Buf& reply = failReply ? *failReply : own;
        reply.clear();
        int st;
        bool gone = false;
        if (viaLauncher || !PC_HUB_OWN_SIGNIN) {     // round AV3: a release renews only through the launcher
            st = viaLauncher ? renewByLauncher(reply, &gone) : -1;
        } else {
#if PC_HUB_OWN_SIGNIN
            char* body = (char*)malloc(kPcHubTokenMax + 48);
            if (!body)
                return false;
            pthread_mutex_lock(&mu);    // round HL (fork issue #6): the game's first renewal is its sign-in ("boot")
            snprintf(body, kPcHubTokenMax + 48, "{\"refresh\":\"%s\"%s}", refresh, booted ? "" : ",\"boot\":true");
            pthread_mutex_unlock(&mu);
            st = call("POST", "/v1/auth/refresh", body, &reply);
            PcHubWipe(body, kPcHubTokenMax + 48);
            free(body);
#endif
        }
        if (gone) {                 // round AV3: the launcher closed (or stopped answering): no renewal any more
            pthread_mutex_lock(&mu);
            launcherIn = false;
            signedOut(kPcHubWhyNoLauncher, "The SSX3+ launcher closed. Start SSX 3 from it to play online.");
            pthread_mutex_unlock(&mu);
            if (failSt)
                *failSt = 401;
            return false;
        }
        Doc d;
        bool json = st >= 0 && d.parse(reply.c_str());
        if (st == 200 && json) {
            takeTokens(d, false);
            HostLog("hub", "http: the session renewed (account %d)", myId);
            reply.clear();
            return true;
        }
        if (failSt)
            *failSt = st == 200 ? -1 : st;
        if (st == 400 || st == 401 || st == 403) {  // refused: expired, revoked, or unknown to this service
            char text[kPcHubTextMax] = "";
            if (json)
                d.str(0, "message", text, sizeof text);
            pthread_mutex_lock(&mu);
            launcherIn = false;     // round AV3: the launcher forgot it already (or had none)
            signedOut(kPcHubWhyEnded, text[0] ? text : "Your sign-in ended. Sign in again.");
            pthread_mutex_unlock(&mu);
            if (!viaLauncher)
                PcHubStoreForget();
            if (failSt)
                *failSt = 401;
        }
        return false;
    }

    /** Round H5: the device flow's calls and sign-out (no account needed). @p text, @p error: the reply's. */
    int runAuth(const PcHubRequest& r, char* text, int size)
    {
        Buf reply;
        Doc d;
        int st = -1, error = kPcHubOk;
        char body[160], word[32] = "", dc[96];
        if (r.kind == kPcHubReqSignInCancel) {
            pthread_mutex_lock(&mu);
            device[0] = 0;
            if (authNow.state == kPcHubAuthStarting || authNow.state == kPcHubAuthWaiting)
                setAuth(kPcHubAuthSignedOut, r.flag ? r.flag : kPcHubWhyCancelled,
                        r.flag == kPcHubWhyCodeExpired ? "The code expired. Start again for a new one." : "");
            pthread_mutex_unlock(&mu);
            return kPcHubOk;
        }
        if (r.kind == kPcHubReqSignOut && viaLauncher) {     // round AV3: the launcher signs out (and forgets)
            st = PcLauncherAsk("logout", 0, 0, 30000);
            pthread_mutex_lock(&mu);
            launcherIn = false;
            signedOut(kPcHubWhyPlayer, "");
            pthread_mutex_unlock(&mu);
            HostLog("hub", "http: signed out through the launcher (the service said %d)", st);
            return kPcHubOk;
        }
        if (r.kind == kPcHubReqSignOut) {
#if PC_HUB_OWN_SIGNIN
            char* out = (char*)malloc(kPcHubTokenMax + 32);
            if (out) {
                pthread_mutex_lock(&mu);
                snprintf(out, kPcHubTokenMax + 32, "{\"refresh\":\"%s\"}", refresh);
                pthread_mutex_unlock(&mu);
                st = call("POST", "/v1/auth/logout", out, &reply);  // revoked there; forgotten here either way
                PcHubWipe(out, kPcHubTokenMax + 32);
                free(out);
            }
#endif
            pthread_mutex_lock(&mu);
            signedOut(kPcHubWhyPlayer, "");
            pthread_mutex_unlock(&mu);
            PcHubStoreForget();
            HostLog("hub", "http: signed out (the service said %d)", st);
            return kPcHubOk;
        }
        if (r.kind == kPcHubReqSignIn && (viaLauncher || !PC_HUB_OWN_SIGNIN)) {
            // round AV3: the launcher holds the sign-in: ask it again (the player signed in there meanwhile)
            pthread_mutex_lock(&mu);
            launcherIn = viaLauncher;
            if (viaLauncher)
                setAuth(kPcHubAuthChecking, kPcHubWhyNone, "");
            else
                setAuth(kPcHubAuthSignedOut, kPcHubWhyNoLauncher, "");
            pthread_mutex_unlock(&mu);
            if (viaLauncher && renew(&st, 0))
                HostLog("hub", "http: signed in through the launcher (account %d)", myId);
            return kPcHubOk;
        }
#if PC_HUB_OWN_SIGNIN
        if (r.kind == kPcHubReqSignIn) {
            pthread_mutex_lock(&mu);
            device[0] = 0;
            authNow.provider = r.flag;
            authNow.userCode[0] = authNow.verifyUrl[0] = 0;
            setAuth(kPcHubAuthStarting, kPcHubWhyNone, "");
            pthread_mutex_unlock(&mu);
            snprintf(body, sizeof body, "{\"provider\":\"%s\"}", r.flag == kPcHubEmail ? "email" : "discord");
            st = call("POST", "/v1/auth/device", body, &reply);
            bool json = st >= 0 && d.parse(reply.c_str());
            if (json)
                d.str(0, "error", word, sizeof word), d.str(0, "message", text, size), RefusalText(d, word, text, size);
            pthread_mutex_lock(&mu);
            if (st == 200 && json) {
                d.str(0, "device_code", device, sizeof device);
                d.str(0, "user_code", authNow.userCode, sizeof authNow.userCode);
                d.str(0, "verify_url_complete", authNow.verifyUrl, sizeof authNow.verifyUrl);
                if (!authNow.verifyUrl[0])
                    d.str(0, "verify_url", authNow.verifyUrl, sizeof authNow.verifyUrl);
                int interval = d.num(0, "interval", 5);
                authNow.intervalMs = 1000 * (interval < 1 ? 1 : interval > 30 ? 30 : interval);
                authNow.expiresInMs = 1000 * d.num(0, "expires_in", 600);
                setAuth(kPcHubAuthWaiting, kPcHubWhyNone, "");
                HostLog("hub", "http: sign-in code %s (%s), %d s", authNow.userCode,
                        r.flag == kPcHubEmail ? "email" : "Discord", authNow.expiresInMs / 1000);
            } else {
                error = st < 0 ? kPcHubUnreachable : ErrorKind(st, word);
                setAuth(kPcHubAuthSignedOut, kPcHubWhyFailed, text[0] ? text : PcHubErrorText(error));
            }
            pthread_mutex_unlock(&mu);
            return error;
        }
        // kPcHubReqSignInPoll: POST /v1/auth/device/token {device_code}
        if (viaLauncher)
            return kPcHubOk;
        pthread_mutex_lock(&mu);
        snprintf(dc, sizeof dc, "%s", device);
        pthread_mutex_unlock(&mu);
        if (!dc[0])
            return kPcHubOk;
        snprintf(body, sizeof body, "{\"device_code\":\"%s\"}", dc);
        st = call("POST", "/v1/auth/device/token", body, &reply);
        PcHubWipe(body, sizeof body);
        bool json = st >= 0 && d.parse(reply.c_str());
        if (json)
            d.str(0, "error", word, sizeof word), d.str(0, "message", text, size), RefusalText(d, word, text, size);
        pthread_mutex_lock(&mu);
        bool current = !strcmp(device, dc);         // not cancelled meanwhile
        if (current && st == 200 && json)
            device[0] = 0;
        pthread_mutex_unlock(&mu);
        if (!current)
            return kPcHubOk;
        if (st == 200 && json) {
            takeTokens(d, true);
            HostLog("hub", "http: signed in to %s (account %d%s)", service, myId, nameSet ? "" : ", no rider name yet");
            return kPcHubOk;
        }
        if (st == 428 || (st >= 0 && !strcmp(word, "authorization_pending")))
            return kPcHubOk;                        // not yet: the client polls again after the interval
        if (st < 0)
            return kPcHubUnreachable;               // the client keeps polling; the screen says so
        error = ErrorKind(st, word);
        pthread_mutex_lock(&mu);
        device[0] = 0;
        setAuth(kPcHubAuthSignedOut, error == kPcHubCodeExpired ? kPcHubWhyCodeExpired
                                     : error == kPcHubDeclined ? kPcHubWhyDeclined : kPcHubWhyFailed,
                text[0] ? text : PcHubErrorText(error));
        pthread_mutex_unlock(&mu);
        return error;
#else
        (void)reply, (void)d, (void)body, (void)word, (void)dc, (void)error;
        return kPcHubOk;            // round AV3: a release has no device flow (no code is ever polled)
#endif
    }

    /** Round H5: a name reply's suggestions (a taken name) into the sign-in's model. Under mu. */
    void suggestions(const Doc& d)
    {
        int arr = d.get(0, "suggestions");
        if (arr < 0)
            return;
        memset(authNow.suggest, 0, sizeof authNow.suggest);
        for (int i = 0; i < 3; i++) {
            int c = d.at(arr, i);
            if (c >= 0 && d.n[c].type == Node::kStr)
                snprintf(authNow.suggest[i], sizeof authNow.suggest[i], "%s", d.n[c].str);
        }
        setAuth(authNow.state, authNow.why, authNow.text, true);
    }

    /** The Riders list as the value of "riders", then round H4's "looks" (each rank's shown bolt ids) and round DS's
     *  "ubers" (each rank's career uber tricks, the second-tier variants; [] for the character's defaults). */
    void riders(const PcHubRiders& r, const unsigned char (*ubers)[kPcHubUberGrabs], char* out, int size)
    {
        int n = snprintf(out, size, "[%d,%d,%d,%d,%d,%d],\"looks\":[", r.rank[0].character, r.rank[1].character,
                         r.rank[2].character, r.rank[3].character, r.rank[4].character, r.rank[5].character);
        for (int k = 0; k < kPcHubSlots && n < size; k++) {
            n += snprintf(out + n, size - n, "%s[", k ? "," : "");
            for (int j = 0; j < kPcHubLookItems && r.rank[k].items[j] && n < size; j++)
                n += snprintf(out + n, size - n, "%s%d", j ? "," : "", r.rank[k].items[j] - 1);
            if (n < size)
                n += snprintf(out + n, size - n, "]");
        }
        if (n < size)
            n += snprintf(out + n, size - n, "],\"ubers\":[");
        for (int k = 0; k < kPcHubSlots && n < size; k++) {
            const unsigned char* u = ubers[k];
            n += u[0] ? snprintf(out + n, size - n, "%s[%d,%d,%d,%d,%d,%d]", k ? "," : "", u[0], u[1], u[2], u[3],
                                 u[4], u[5])
                      : snprintf(out + n, size - n, "%s[]", k ? "," : "");
        }
        if (n < size)
            snprintf(out + n, size - n, "]");
    }
    void settings(const PcHubLobbySettings& s, char* out, int size)
    {
        const PcHubRules& r = s.rules;      // round OL1b: the rules (the service fits them to the event too)
        // round HL2: `event`, the event the host picked; the service refuses it on a course of another event
        // round TB: the track's `type` (its track table row, with the location)
        snprintf(out, size, "{\"track\":{\"pack\":%d,\"location\":%d,\"engine\":\"%s\",\"title\":\"%s\",\"mode\":%d,"
                 "\"type\":\"%s\"},\"event\":\"%s\",\"empty_slots\":%d,\"visibility\":%d,\"region\":%d,"
                 "\"rules\":{\"format\":\"%s\",\"heats\":%d,"
                 "\"heat_score\":\"%s\",\"race_score\":\"%s\",\"contact\":%d,\"start\":%d,\"session\":%d,"
                 "\"finish\":%d,\"ai\":%d}}",
                 s.track.pack, s.track.location, s.track.engine, s.track.title, s.track.mode,
                 PcHubTypeKey(s.track.type), PcHubEventKey(PcHubTrackEvent(s.track)), s.emptySlots,
                 s.visibility, s.region, r.format == kPcHubFormatShowoff ? "showoff" : r.format ? "jam" : "",
                 r.heats, r.heatScore == kPcHubHeatTotal ? "total" : "best",
                 r.raceScore == kPcHubRaceTime ? "time" : "points", r.contact, r.start, r.session, r.finish, r.ai);
    }

    void run(const PcHubRequest& r)
    {
        if (r.kind == kPcHubReqSignIn || r.kind == kPcHubReqSignInPoll || r.kind == kPcHubReqSignInCancel
            || r.kind == kPcHubReqSignOut) {
            char text[kPcHubTextMax] = "";
            int error = runAuth(r, text, sizeof text);      // round H5: the device flow and sign-out
            pthread_mutex_lock(&mu);
            Item& it = push(Item::kReply);
            it.req = r;
            it.error = error;
            snprintf(it.text, sizeof it.text, "%s", text);
            pthread_mutex_unlock(&mu);
            return;
        }
        char path[96], body[6400], rid[3072], set[512];
        const char* method = "POST";
        bool hasBody = true;
        int lid, tk, race;
        pthread_mutex_lock(&mu);
        lid = lobbyId, tk = ticket, race = raceId;
        pthread_mutex_unlock(&mu);
        riders(r.riders, r.ubers, rid, sizeof rid);
        snprintf(body, sizeof body, "{}");
        const char* nm = PcHubNameValid(r.name, 0, 0) ? r.name : "-";      // round S3: a rider's name in a call
        if (r.kind == kPcHubReqQueue || r.kind == kPcHubReqLobbyCreate || r.kind == kPcHubReqLobbyJoin
            || r.kind == kPcHubReqFriendJoin || r.kind == kPcHubReqInviteAccept) {
            // round H3: these carry the data hash (TOKENS.md 5): wait for it (the hub's first pump starts it), 30 s
            for (int i = 0; i < 600 && !__atomic_load_n(&gDataKnown, __ATOMIC_ACQUIRE); i++) {
#ifdef _WIN32
                Sleep(50);
#else
                usleep(50000);
#endif
            }
        }
        switch (r.kind) {
        case kPcHubReqStatus: method = "GET", hasBody = false; snprintf(path, sizeof path, "/v1/status"); break;
        case kPcHubReqMe: method = "GET", hasBody = false; snprintf(path, sizeof path, "/v1/me"); break;
        case kPcHubReqRiders:
            method = "PUT";
            snprintf(path, sizeof path, "/v1/me/riders");
            snprintf(body, sizeof body, "{\"riders\":%s}", rid);
            break;
        case kPcHubReqQueue:
            snprintf(path, sizeof path, "/v1/queue");
            if (r.search) {                 // round MM (HUB.md 57): every pick of the tab at once
                PcHubQueuePick picks[kPcHubPicksMax];
                int n = PcHubPicksOf(r.queue, r.search == 2, picks, kPcHubPicksMax);
                int k = snprintf(body, sizeof body, "{\"picks\":[");
                for (int i = 0; i < n; i++) {
                    if (picks[i].ranked)
                        k += snprintf(body + k, sizeof body - k, "%s{\"ranked\":\"%s\"}", i ? "," : "",
                                      PcHubLadderKey(picks[i].ladder));
                    else
                        k += snprintf(body + k, sizeof body - k, "%s{\"mode\":%d,\"format\":\"%s\"}", i ? "," : "",
                                      picks[i].mode, picks[i].format == kPcHubFormatShowoff ? "showoff"
                                      : picks[i].format == kPcHubFormatJam ? "jam" : "");
                }
                snprintf(body + k, sizeof body - k, "],\"region\":%d,\"riders\":%s}", r.queue.region, rid);
                break;
            }
            if (r.ranked) {                 // round R3: a ranked search (a duo's partner by name: RANKED.md 13.2)
                char duo[kPcHubNameMax + 12] = "";
                if (r.name[0] && PcHubNameValid(r.name, 0, 0))
                    snprintf(duo, sizeof duo, ",\"duo\":\"%s\"", r.name);
                snprintf(body, sizeof body, "{\"ranked\":\"%s\"%s,\"region\":%d,\"riders\":%s}",
                         PcHubLadderKey(r.ranked - 1), duo, r.queue.region, rid);
                break;
            }
            snprintf(body, sizeof body, "{\"mode\":%d,\"format\":\"%s\",\"pool\":%d,\"region\":%d,\"riders\":%s}",
                     r.queue.mode, !PcHubEventTrick(r.queue.mode) ? ""         // round OL1b: the event and format
                     : r.queue.format == kPcHubFormatShowoff ? "showoff" : "jam", r.queue.pool, r.queue.region, rid);
            break;
        case kPcHubReqQueueUnranked: snprintf(path, sizeof path, "/v1/queue/unranked"); break;     // round R3
        case kPcHubReqProfile:              // round R3 (names keep to [A-Za-z0-9_-]: nothing to escape)
            method = "GET", hasBody = false;
            if (r.name[0])
                snprintf(path, sizeof path, "/v1/riders/%s/profile", PcHubNameValid(r.name, 0, 0) ? r.name : "-");
            else
                snprintf(path, sizeof path, "/v1/me/profile");
            break;
        case kPcHubReqProfilePrefs: {       // round R3: only what changes (ids keep to a-z, 0-9 and -)
            method = "PUT";
            snprintf(path, sizeof path, "/v1/me/profile/prefs");
            int k = snprintf(body, sizeof body, "{");
            if (r.flag >= 0)
                k += snprintf(body + k, sizeof body - k, "\"hidden\":%s", r.flag ? "true" : "false");
            if (r.rewardKind >= 0) {            // round ACGAME: a level's banner is a number, the others' an id
                bool safe = true, number = r.rewardKind == kPcHubRewardBanner && (!r.rewardId[0] || !r.rewardId[1]);
                for (const char* q = r.rewardId; *q; q++)
                    safe = safe && ((*q >= 'a' && *q <= 'z') || (*q >= '0' && *q <= '9') || *q == '-');
                if (safe && number)
                    k += snprintf(body + k, sizeof body - k, "%s\"banner\":%d", k > 1 ? "," : "", atoi(r.rewardId));
                else if (safe)
                    k += snprintf(body + k, sizeof body - k, r.rewardId[0] ? "%s\"%s%s\":\"%s\"" : "%s\"%s%s\":null",
                                  k > 1 ? "," : "", PcHubRewardKey(r.rewardKind),
                                  r.rewardKind == kPcHubRewardBanner ? "_id" : "", r.rewardId);
            }
            if (r.achCount >= 0) {
                k += snprintf(body + k, sizeof body - k, "%s\"shown\":[", k > 1 ? "," : "");
                for (int i = 0; i < r.achCount && i < kPcHubAchShownMax; i++)
                    k += snprintf(body + k, sizeof body - k, "%s\"%s\"", i ? "," : "", PcHubAchId(r.ach[i].ach));
                k += snprintf(body + k, sizeof body - k, "]");
            }
            snprintf(body + k, sizeof body - k, "}");
            break;
        }
        case kPcHubReqQueueCancel:
            method = "DELETE", hasBody = false;
            snprintf(path, sizeof path, "/v1/queue/%d", tk);
            break;
        case kPcHubReqLobbyCreate:
            settings(r.settings, set, sizeof set);
            snprintf(path, sizeof path, "/v1/lobbies");
            snprintf(body, sizeof body, "{\"settings\":%s,\"riders\":%s}", set, rid);
            break;
        case kPcHubReqLobbyJoin:
            snprintf(path, sizeof path, "/v1/lobbies/%s/join", r.code);
            snprintf(body, sizeof body, "{\"riders\":%s}", rid);
            break;
        case kPcHubReqLobbyLeave: snprintf(path, sizeof path, "/v1/lobbies/%d/leave", lid); break;
        case kPcHubReqLobbyReady:
            snprintf(path, sizeof path, "/v1/lobbies/%d/ready", lid);
            snprintf(body, sizeof body, "{\"ready\":%s}", r.flag ? "true" : "false");
            break;
        case kPcHubReqLobbySettings:
            method = "PATCH";
            settings(r.settings, set, sizeof set);
            snprintf(path, sizeof path, "/v1/lobbies/%d/settings", lid);
            snprintf(body, sizeof body, "%s", set);
            break;
        case kPcHubReqLobbyKick:
            snprintf(path, sizeof path, "/v1/lobbies/%d/kick", lid);
            snprintf(body, sizeof body, "{\"member\":%d}", r.member);
            break;
        case kPcHubReqLobbySpectate:        // round SV2: yourself (no member), or the host's move of a member
            snprintf(path, sizeof path, "/v1/lobbies/%d/spectate", lid);
            if (r.member > 0)
                snprintf(body, sizeof body, "{\"on\":%s,\"member\":%d}", r.flag ? "true" : "false", r.member);
            else
                snprintf(body, sizeof body, "{\"on\":%s}", r.flag ? "true" : "false");
            break;
        case kPcHubReqLobbyStart: snprintf(path, sizeof path, "/v1/lobbies/%d/start", lid); break;
        case kPcHubReqLobbyEnd: snprintf(path, sizeof path, "/v1/lobbies/%d/end", lid); break;     // round OL1b
        case kPcHubReqRejoin: snprintf(path, sizeof path, "/v1/races/%d/rejoin", r.race); break;
        case kPcHubReqNameCheck:            // round H5 (names keep to [A-Za-z0-9_-]: PcHubNameValid, nothing to escape)
            method = "GET", hasBody = false;
            snprintf(path, sizeof path, "/v1/names/%s", PcHubNameValid(r.name, 0, 0) ? r.name : "-");
            break;
        case kPcHubReqSetName:
            method = "PUT";
            snprintf(path, sizeof path, "/v1/me/name");
            snprintf(body, sizeof body, "{\"name\":\"%s\"}", PcHubNameValid(r.name, 0, 0) ? r.name : "-");
            break;
        case kPcHubReqVote:
            snprintf(path, sizeof path, "/v1/races/%d/vote", race);
            snprintf(body, sizeof body, "{\"again\":%s}", r.flag ? "true" : "false");
            break;
        case kPcHubReqMatchVote:            // round TV2 (HUB.md 63.3, 63.4): the vote, the match lobby
            snprintf(path, sizeof path, "/v1/matches/%d/vote", r.race);
            snprintf(body, sizeof body, "{\"option\":%d}", r.flag);
            break;
        case kPcHubReqMatchLeave: snprintf(path, sizeof path, "/v1/matches/%d/leave", r.race); break;
        case kPcHubReqLobbyBack:            // (round ML: watching the replay, or back from it)
            snprintf(path, sizeof path, "/v1/lobbies/%d/back", lid);
            snprintf(body, sizeof body, "{\"watching\":%s}", r.flag ? "true" : "false");
            break;
        case kPcHubReqLobbyAgain:
            snprintf(path, sizeof path, "/v1/lobbies/%d/again", lid);
            snprintf(body, sizeof body, "{\"yes\":%s}", r.flag ? "true" : "false");
            break;
        case kPcHubReqRecords:              // round LB3: the records (LEADERBOARDS.md section 9)
            method = "GET", hasBody = false;
            snprintf(path, sizeof path, "/v1/records");
            break;
        case kPcHubReqBoard: {              // (board ids keep to a-z, 0-9 and -: nothing to escape)
            method = "GET", hasBody = false;
            bool safe = r.board[0] != 0;
            for (const char* q = r.board; *q; q++)
                safe = safe && ((*q >= 'a' && *q <= 'z') || (*q >= '0' && *q <= '9') || *q == '-');
            snprintf(path, sizeof path, "/v1/records/%s?limit=%d&around=me", safe ? r.board : "-", kPcHubBoardTop);
            break;
        }
        case kPcHubReqBests:
            method = "GET", hasBody = false;
            snprintf(path, sizeof path, "/v1/me/records");
            break;
        case kPcHubReqTracks:               // round TO: this PC's Track Packs tracks (PcHubInstalledTracks)
            method = "PUT";
            snprintf(path, sizeof path, "/v1/me/tracks");
            snprintf(body, sizeof body, "{\"tracks\":{%s}}", r.tracks);
            break;
        // round S3: friends, blocks, the party and invites (names keep to [A-Za-z0-9_-]: nothing to escape)
        case kPcHubReqFriends: method = "GET", hasBody = false; snprintf(path, sizeof path, "/v1/friends"); break;
        case kPcHubReqParty: method = "GET", hasBody = false; snprintf(path, sizeof path, "/v1/party"); break;
        case kPcHubReqRecent:
            method = "GET", hasBody = false;
            snprintf(path, sizeof path, "/v1/riders/recent");
            break;
        case kPcHubReqFriendAdd:
            snprintf(path, sizeof path, "/v1/friends/requests");
            snprintf(body, sizeof body, "{\"name\":\"%s\"}", nm);
            break;
        case kPcHubReqFriendAccept: snprintf(path, sizeof path, "/v1/friends/requests/%s/accept", nm); break;
        case kPcHubReqFriendDecline: snprintf(path, sizeof path, "/v1/friends/requests/%s/decline", nm); break;
        case kPcHubReqFriendCancel:
            method = "DELETE", hasBody = false;
            snprintf(path, sizeof path, "/v1/friends/requests/%s", nm);
            break;
        case kPcHubReqFriendRemove:
            method = "DELETE", hasBody = false;
            snprintf(path, sizeof path, "/v1/friends/%s", nm);
            break;
        case kPcHubReqFriendJoin:
            snprintf(path, sizeof path, "/v1/friends/%s/join", nm);
            snprintf(body, sizeof body, "{\"riders\":%s}", rid);
            break;
        case kPcHubReqBlock:
            snprintf(path, sizeof path, "/v1/blocks");
            snprintf(body, sizeof body, "{\"name\":\"%s\"}", nm);
            break;
        case kPcHubReqUnblock:
            method = "DELETE", hasBody = false;
            snprintf(path, sizeof path, "/v1/blocks/%s", nm);
            break;
        case kPcHubReqSocialPrefs: {        // only what changes
            static const char* const kFrom[3] = {"anyone", "friends_of_friends", "nobody"};
            method = "PUT";
            snprintf(path, sizeof path, "/v1/me/social");
            int k = snprintf(body, sizeof body, "{");
            if (r.prefs[0] >= 0 && r.prefs[0] < 3)
                k += snprintf(body + k, sizeof body - k, "\"requests\":\"%s\"", kFrom[r.prefs[0]]);
            if (r.prefs[1] >= 0)
                k += snprintf(body + k, sizeof body - k, "%s\"appear_offline\":%s", k > 1 ? "," : "",
                              r.prefs[1] ? "true" : "false");
            if (r.prefs[2] >= 0)
                k += snprintf(body + k, sizeof body - k, "%s\"party_open\":%s", k > 1 ? "," : "",
                              r.prefs[2] ? "true" : "false");
            snprintf(body + k, sizeof body - k, "}");
            break;
        }
        case kPcHubReqPartyInvite:
            snprintf(path, sizeof path, "/v1/party/invite");
            snprintf(body, sizeof body, "{\"name\":\"%s\"}", nm);
            break;
        case kPcHubReqLobbyInvite:
            snprintf(path, sizeof path, "/v1/lobbies/%d/invite", lid);
            snprintf(body, sizeof body, "{\"name\":\"%s\"}", nm);
            break;
        case kPcHubReqInviteAccept:
        case kPcHubReqInviteDecline: {      // (invite ids keep to letters and digits)
            bool safe = r.invite[0] != 0;
            for (const char* q = r.invite; *q; q++)
                safe = safe && ((*q >= 'A' && *q <= 'Z') || (*q >= 'a' && *q <= 'z') || (*q >= '0' && *q <= '9'));
            snprintf(path, sizeof path, "/v1/invites/%s/%s", safe ? r.invite : "-",
                     r.kind == kPcHubReqInviteAccept ? "accept" : "decline");
            if (r.kind == kPcHubReqInviteAccept)
                snprintf(body, sizeof body, "{\"riders\":%s}", rid);
            break;
        }
        case kPcHubReqPartyLeave: snprintf(path, sizeof path, "/v1/party/leave"); break;
        case kPcHubReqPartyKick:
            snprintf(path, sizeof path, "/v1/party/kick");
            snprintf(body, sizeof body, "{\"name\":\"%s\"}", nm);
            break;
        case kPcHubReqPartyPromote:
            snprintf(path, sizeof path, "/v1/party/promote");
            snprintf(body, sizeof body, "{\"name\":\"%s\"}", nm);
            break;
        case kPcHubReqReplay:               // round RP3 (codes keep to the codes' alphabet: nothing to escape)
        case kPcHubReqReplayLog:
            method = "GET", hasBody = false;
            snprintf(path, sizeof path, "/v1/replays/%s%s", PcHubReplayCodeFrom(r.replay, set) ? set : "-",
                     r.kind == kPcHubReqReplayLog ? "/log" : "");
            break;
        case kPcHubReqReplaySave:
            method = r.flag ? "PUT" : "DELETE", hasBody = false;
            snprintf(path, sizeof path, "/v1/replays/%s/save", PcHubReplayCodeFrom(r.replay, set) ? set : "-");
            break;
        case kPcHubReqReplays: method = "GET", hasBody = false; snprintf(path, sizeof path, "/v1/me/replays"); break;
        // round K5: online Conquer the Mountain (HUB.md 73)
        case kPcHubReqCareer: method = "GET", hasBody = false; snprintf(path, sizeof path, "/v1/me/career"); break;
        case kPcHubReqCtmStart:
            snprintf(path, sizeof path, "/v1/career/sessions");
            snprintf(body, sizeof body, "{\"character\":%d%s}", (r.flag & 0xFF) < kPcHubCharacters ? r.flag & 0xFF
                     : 4, r.flag & 0x100 ? ",\"party\":true" : "");      // (round K12: 0x100 ride together)
            break;
        case kPcHubReqCtmSession:
            method = "GET", hasBody = false;
            snprintf(path, sizeof path, "/v1/career/session");
            break;
        case kPcHubReqCtmContinue:
            snprintf(path, sizeof path, "/v1/career/session/continue");
            if (r.flag >= 0 && r.flag < 23)     // (a test's place: SSX3_HUB_TEST ctm:continue:LOC)
                snprintf(body, sizeof body, "{\"location\":%d}", r.flag);
            break;
        case kPcHubReqCtmReady:             // round COSCREEN
            snprintf(path, sizeof path, "/v1/career/session/ready");
            snprintf(body, sizeof body, "{\"segment\":%d}", r.flag);
            break;
        case kPcHubReqCtmLodge:             // round COLODGE
            snprintf(path, sizeof path, "/v1/career/session/lodge");
            snprintf(body, sizeof body, "{\"menu\":\"%s\",\"ready\":%s%s}",
                     kLodgeMenus[(r.flag & 0xFF) < kPcHubLodgeMenus ? r.flag & 0xFF : 0],
                     r.flag & 0x100 ? "true" : "false", r.flag & 0x200 ? ",\"alone\":true" : "");
            break;
        case kPcHubReqCtmRider:             // round K18
            snprintf(path, sizeof path, "/v1/career/session/rider");
            snprintf(body, sizeof body, "{\"character\":%d}", r.flag);
            break;
        case kPcHubReqCtmEnd:
            method = "DELETE", hasBody = false;
            snprintf(path, sizeof path, "/v1/career/session");
            break;
        case kPcHubReqCtmOrder:             // round K6 (the lodge's JSON: numbers and a hex hash, nothing to escape)
            snprintf(path, sizeof path, "/v1/career/orders");
            snprintf(body, sizeof body, "%s", r.order[0] == '{' ? r.order : "{}");
            break;
        case kPcHubReqCareerMake: snprintf(path, sizeof path, "/v1/me/career"); break;     // round K7
        case kPcHubReqNoticeSeen:
            method = "DELETE", hasBody = false;
            snprintf(path, sizeof path, "/v1/me/notice");
            break;
        case kPcHubReqAchSeen: {            // round ACGAME: (ids are the tables': nothing to escape)
            method = "POST";
            snprintf(path, sizeof path, "/v1/me/achievements/seen");
            int k = snprintf(body, sizeof body, "{\"items\":[");
            for (int i = 0; i < r.achCount && i < kPcHubAchNewsMax && k < (int)sizeof body - 80; i++)
                k += snprintf(body + k, sizeof body - k, "%s{\"id\":\"%s\",\"step\":%d}", i ? "," : "",
                              PcHubAchId(r.ach[i].ach), r.ach[i].step);
            snprintf(body + k, sizeof body - k, "]}");
            break;
        }
        case kPcHubReqCareerFile: {         // (a hash keeps to hex digits: nothing to escape)
            method = "GET", hasBody = false;
            bool hex = strlen(r.career) == 64;
            for (const char* q = r.career; *q && hex; q++)
                hex = (*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'f');
            snprintf(path, sizeof path, "/v1/career/file?hash=%s", hex ? r.career : "-");
            break;
        }
        case kPcHubReqBusy:
            method = "PUT";
            snprintf(path, sizeof path, "/v1/me/busy");
            snprintf(body, sizeof body, "{\"busy\":\"%s\"}", r.flag ? "customizing" : "");
            break;
        default:
            snprintf(path, sizeof path, "/v1/unknown");
            break;
        }
        Buf reply;
        int st = -1;
        char etag[80] = "";
        if (r.kind == kPcHubReqMatchVote) {     // round VC: the hub's events from here on are as new as its answer
            pthread_mutex_lock(&mu);
            voteCallFrom = voteEvents;
            pthread_mutex_unlock(&mu);
        }
        if (r.kind == kPcHubReqStatus)          // round H5: the status needs no account (the sign-in screen's too)
            st = call(method, path, 0, &reply);
        else if (r.kind == kPcHubReqRecords)    // round LB3: public, so the service's ETag holds
            st = callPublic(path, r.flag ? recordsTag : "", etag, sizeof etag, &reply);
        else if (signIn(&st, &reply))
            st = call(method, path, hasBody ? body : 0, &reply);
        if (st == 401 && r.kind != kPcHubReqStatus && r.kind != kPcHubReqRecords) {
            // the access token ran out (or the stub restarted): renew (or the test name signs in again), once
            pthread_mutex_lock(&mu);
            PcHubWipe(access, sizeof access);
            pthread_mutex_unlock(&mu);
            reply.clear();
            st = -1;
            if (signIn(&st, &reply))
                st = call(method, path, hasBody ? body : 0, &reply);
        }
        if (r.kind == kPcHubReqCareerFile && st == 200) {
            // round K5: the career file (application/octet-stream) into its file, whole
            int ok = reply.len > 0 && SaveFsWriteAtomic(r.file, reply.p, (unsigned int)reply.len) == 0;
            HostLog("hub", "http: career %.12s: the file (%d bytes) %s", r.career, reply.len,
                    ok ? "saved" : "could not be saved");
            pthread_mutex_lock(&mu);
            Item& it = push(Item::kReply);
            it.req = r;
            it.error = ok ? kPcHubOk : kPcHubNotAllowed;
            snprintf(it.text, sizeof it.text, "%s", ok ? "" : "The career could not be saved on this PC.");
            pthread_mutex_unlock(&mu);
            return;
        }
        if (r.kind == kPcHubReqReplayLog && st == 200) {
            // round RP3: the log (application/octet-stream) into its file, whole (a reader never sees half of it)
            int ok = reply.len > 0 && SaveFsWriteAtomic(r.file, reply.p, (unsigned int)reply.len) == 0;
            HostLog("hub", "http: replay %.4s-%.4s: the log (%d bytes) %s", r.replay, r.replay + 4, reply.len,
                    ok ? "saved" : "could not be saved");
            pthread_mutex_lock(&mu);
            Item& it = push(Item::kReply);
            it.req = r;
            it.error = ok ? kPcHubOk : kPcHubNotAllowed;
            snprintf(it.text, sizeof it.text, "%s", ok ? "" : "The replay could not be saved on this PC.");
            pthread_mutex_unlock(&mu);
            return;
        }
        Doc d;
        bool json = st >= 0 && d.parse(reply.c_str());
        bool records = r.kind == kPcHubReqRecords || r.kind == kPcHubReqBoard || r.kind == kPcHubReqBests;
        bool unchanged = r.kind == kPcHubReqRecords && st == 304;     // round LB3: the index the client holds
        if (r.kind == kPcHubReqRecords && st == 200 && json)
            snprintf(recordsTag, sizeof recordsTag, "%s", etag);
        if (unchanged)
            HostLog("hub", "http: records: the boards unchanged (304)");
        pthread_mutex_lock(&mu);
        if (json && st >= 200 && st < 300 && records)
            this->records(r, d);
        else if (json && st >= 200 && st < 300 && r.kind == kPcHubReqProfile)
            profile(d);                         // round R3
        else if (r.kind == kPcHubReqRecent)
            recent(d, st, json);                // round S3 (its refusal too: records off)
        else if (json && st >= 200 && st < 300 && (r.kind == kPcHubReqReplay || r.kind == kPcHubReqReplaySave))
            replayInfo(d);                      // round RP3
        else if (json && st >= 200 && st < 300 && r.kind == kPcHubReqReplays)
            replaysList(d);
        else if (json && st >= 200 && st < 300)     // (round TV2: a vote's answer is the vote as it stands)
            apply(d, 0, r.kind == kPcHubReqMatchVote ? (int)kVoteAnswer : 0);
        if (json && (r.kind == kPcHubReqNameCheck || r.kind == kPcHubReqSetName))
            suggestions(d);                     // round H5: a taken name's three free ones
        if (r.kind == kPcHubReqSetName && st >= 200 && st < 300 && authNow.state == kPcHubAuthNeedName && nameSet)
            setAuth(kPcHubAuthSignedIn, kPcHubWhyNone, "");
        Item& it = push(Item::kReply);
        it.req = r;
        char word[32] = "";
        if (json)
            d.str(0, "error", word, sizeof word), d.str(0, "message", it.text, sizeof it.text);
        it.error = (st >= 200 && st < 300) || unchanged ? kPcHubOk : ErrorKind(st, word);
        if (it.error && r.kind >= kPcHubReqReplay && r.kind <= kPcHubReqReplays)
            it.error = ReplayError(it.error, word);     // round RP3
        if (json)
            RefusalText(d, word, it.text, sizeof it.text);
        if ((r.kind == kPcHubReqStatus && st < 0) || it.error == kPcHubOldBuild || it.error == kPcHubDataMismatch) {
            // the status row: unreachable; round H3: any call's 426 (Update needed) or data_mismatch (S17) too
            Item& s = push(Item::kStatus);
            s.u.status.known = true;
            s.u.status.error = st < 0 ? kPcHubUnreachable : it.error;
            snprintf(s.u.status.message, sizeof s.u.status.message, "%s", it.text);
            if (json && it.error == kPcHubOldBuild)
                d.str(0, "need", s.u.status.need, sizeof s.u.status.need);     // round VS
        }
        pthread_mutex_unlock(&mu);
    }

    static void* WorkerMain(void* arg)
    {
        HttpBackend* b = (HttpBackend*)arg;
        for (;;) {
            pthread_mutex_lock(&b->mu);
            while (!b->reqCount)
                pthread_cond_wait(&b->cv, &b->mu);
            PcHubRequest r = b->requests[b->reqHead];
            b->reqHead = (b->reqHead + 1) % kRequestMax;
            b->reqCount--;
            pthread_mutex_unlock(&b->mu);
            b->run(r);
        }
        return NULL;
    }

    // ---- the event stream ----

    /** One event of the stream opened in session @p from. @return 0 when the stream is not this session's any more */
    bool dispatch(const char* type, const Buf& data, int from)
    {
        Doc d;
        if (!d.parse(data.c_str())) {
            HostLog("hub", "http: event %s: not JSON", type);
            return true;
        }
        pthread_mutex_lock(&mu);
        if (session != from) {                  // round H5: signed out (or another account) since it opened
            pthread_mutex_unlock(&mu);
            return false;
        }
        if (!strcmp(type, "auth.revoked")) {    // round H5: the service ended this account's sign-ins
            char why[kPcHubTextMax];
            d.str(0, "reason", why, sizeof why);
            launcherIn = false;
            signedOut(kPcHubWhyEnded, why[0] ? why : "You were signed out. Sign in again.");
            pthread_mutex_unlock(&mu);
            if (viaLauncher)
                PcLauncherAsk("forget", 0, 0, 5000);   // round AV3: the launcher forgets the revoked sign-in
            else
                PcHubStoreForget();
            return false;
        }
        if (!strcmp(type, "lobby.closed") || !strcmp(type, "lobby.kicked") || !strcmp(type, "lobby.left")) {
            Item& it = push(Item::kGone);       // round S3: lobby.left, a party move or a time-out (a toast)
            it.u.goneType = type[6] == 'k' ? kPcHubLobbyKicked : type[6] == 'l' ? kPcHubLobbyLeft : kPcHubLobbyClosed;
            d.str(0, "reason", it.text, sizeof it.text);
            lobbyId = 0;
        } else if (!strcmp(type, "career.order")) {        // round K7: an equip order ended, or the career made
            push(Item::kCareerOrder);
        } else if (!strcmp(type, "achievements.new")) {    // round ACGAME
            achNews(d);
        } else if (!strcmp(type, "career.invite")) {       // round K12: the party's other rider: ride together
            Item& it = push(Item::kCareerInvite);
            d.str(0, "from", it.text, kPcHubNameMax);
        } else if (!strcmp(type, "match.cancelled")) {     // round TV2 (HUB.md 63.3): the vote closed
            Item& it = push(Item::kMatchCancelled);
            it.matchKind = d.num(0, "match_id", 0);
            d.str(0, "reason", it.text, sizeof it.text);
        } else {
            // queue.status {queue}, match.found {match}, race.ready {race} ...; round TV2: match.vote and
            // match.decided carry the vote's match
            apply(d, 0, !strcmp(type, "match.vote") ? kPcHubMatchVoted : !strcmp(type, "match.decided")
                        ? kPcHubMatchDecided : 0);
        }
        pthread_mutex_unlock(&mu);
        return true;
    }

    static void* EventsMain(void* arg)
    {
        HttpBackend* b = (HttpBackend*)arg;
        int drops = 0;
        for (;;) {
            pthread_mutex_lock(&b->mu);
            while (!b->access[0])
                pthread_cond_wait(&b->cv, &b->mu);
            char auth[kPcHubTokenMax];
            snprintf(auth, sizeof auth, "%s", b->access);
            int from = b->session;
            pthread_mutex_unlock(&b->mu);
            Conn c;
            int st = c.open(b->host, b->port, b->secure, "GET", "/v1/events", auth, 0, 30000);
            PcHubWipe(auth, sizeof auth);
            if (st == 200) {
                if (drops)
                    HostLog("hub", "http: the event stream is back (drop %d): the status and you again", drops);
                PcHubRequest r;
                memset(&r, 0, sizeof r);
                if (drops) {
                    r.kind = kPcHubReqStatus;
                    b->send(r);
                    r.kind = kPcHubReqMe;
                    b->send(r);
                }
                r.kind = kPcHubReqFriends;      // round S3 (SOCIAL.md 7.3): on every stream open, the snapshots
                b->send(r);                     // (a hub without social answers 503 social_off: nothing changes)
                r.kind = kPcHubReqParty;
                b->send(r);
                Buf line, data;
                char type[32] = "message", buf[1024];
                int k;
                bool mine = true;
                while (mine && (k = c.read(buf, sizeof buf)) > 0) {
                    for (int i = 0; i < k && mine; i++) {
                        if (buf[i] != '\n') {
                            if (buf[i] != '\r')
                                line.add(buf + i, 1);
                            continue;
                        }
                        const char* l = line.c_str();
                        if (!line.len) {            // the event's end
                            if (data.len)
                                mine = b->dispatch(type, data, from);
                            data.clear();
                            snprintf(type, sizeof type, "message");
                        } else if (!strncmp(l, "event:", 6)) {
                            snprintf(type, sizeof type, "%s", l + 6 + (l[6] == ' '));
                        } else if (!strncmp(l, "data:", 5)) {
                            data.add(l + 5 + (l[5] == ' '));
                        }                           // ":" comments: the keep-alive
                        line.clear();
                    }
                }
            } else if (st == 401) {
                pthread_mutex_lock(&b->mu);
                bool same = b->session == from;
                if (same)
                    PcHubWipe(b->access, sizeof b->access);
                pthread_mutex_unlock(&b->mu);
                if (same) {                         // round H5: the worker renews (or signs the test name in) now
                    PcHubRequest r;
                    memset(&r, 0, sizeof r);
                    r.kind = kPcHubReqMe;
                    b->send(r);
                }
            }
            c.close();
            drops++;
#ifdef _WIN32
            Sleep(1000);
#else
            usleep(1000000);
#endif
        }
        return NULL;
    }
};

} // namespace

PcHubBackend* PcHubNewHttp(const char* address, const char* name)
{
    return new HttpBackend(address, name);
}
