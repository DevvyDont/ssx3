// Host platform layer: UDP sockets for the online session (round N1B, notes/online/SESSION.md). Never compiled by the
// PS2 build. The session (pc/net/transport.cpp) adds sequence numbers, acks and the network conditioner on top.
#include "udp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET tSock;
#define BAD_SOCK INVALID_SOCKET
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
typedef int tSock;
#define BAD_SOCK (-1)
#endif

enum {
    kMaxSockets = 8         ///< open sockets at once (a client or server uses one; the self-test three)
};

static tSock gSock[kMaxSockets];
static int gUsed[kMaxSockets];

/** Winsock's start-up, once (Windows); nothing elsewhere. @return 0 when sockets can be used */
static int NetInit(void)
{
#ifdef _WIN32
    static int sDone, sOk;
    if (!sDone) {
        WSADATA d;
        sDone = 1;
        sOk = WSAStartup(MAKEWORD(2, 2), &d) == 0;
        if (!sOk)
            fprintf(stderr, "[net] WSAStartup failed\n");
    }
    return sOk ? 0 : -1;
#else
    return 0;
#endif
}

/** The last socket error code (errno / WSAGetLastError). */
static int LastError(void)
{
#ifdef _WIN32
    return WSAGetLastError();
#else
    return errno;
#endif
}

/** True for the error codes of "nothing to receive now" and transient reports that leave the socket usable. */
static int Transient(int e)
{
#ifdef _WIN32
    return e == WSAEWOULDBLOCK || e == WSAECONNRESET || e == WSAEMSGSIZE || e == WSAENETRESET || e == WSAEINTR;
#else
    return e == EAGAIN || e == EWOULDBLOCK || e == EINTR || e == ECONNREFUSED;
#endif
}

/** @p a as a sockaddr_in. */
static void ToSockaddr(const PlatNetAddr* a, struct sockaddr_in* sa)
{
    memset(sa, 0, sizeof *sa);
    sa->sin_family = AF_INET;
    sa->sin_addr.s_addr = htonl(a->ip);
    sa->sin_port = htons(a->port);
}

int PlatNetResolve(const char* host, int port, PlatNetAddr* out)
{
    struct addrinfo hints, *res = NULL;
    out->ip = 0;
    out->port = (unsigned short)port;
    if (!host || !*host)
        return 0;
    if (NetInit())
        return -1;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(host, NULL, &hints, &res) != 0 || !res)
        return -1;
    out->ip = ntohl(((struct sockaddr_in*)res->ai_addr)->sin_addr.s_addr);
    freeaddrinfo(res);
    return 0;
}

int PlatNetParse(const char* hostPort, const char* defaultHost, PlatNetAddr* out)
{
    char host[128];
    const char* colon;
    char* end;
    long port;
    if (!hostPort || !*hostPort)
        return -1;
    colon = strrchr(hostPort, ':');
    if (colon) {
        size_t n = (size_t)(colon - hostPort);
        if (n >= sizeof host)
            return -1;
        memcpy(host, hostPort, n);
        host[n] = 0;
        hostPort = colon + 1;
    } else {
        snprintf(host, sizeof host, "%s", defaultHost ? defaultHost : "");
    }
    port = strtol(hostPort, &end, 10);
    if (*end || port < 0 || port > 65535)
        return -1;
    return PlatNetResolve(host, (int)port, out);
}

const char* PlatNetAddrStr(const PlatNetAddr* a, char* buf)
{
    snprintf(buf, 24, "%u.%u.%u.%u:%u", a->ip >> 24, (a->ip >> 16) & 255u, (a->ip >> 8) & 255u, a->ip & 255u,
             (unsigned)a->port);
    return buf;
}

int PlatUdpOpen(const PlatNetAddr* bindAddr)
{
    struct sockaddr_in sa;
    tSock s;
    int i, size = 1 << 20;
    char b[24];
    if (NetInit())
        return -1;
    for (i = 0; i < kMaxSockets && gUsed[i]; i++) {
    }
    if (i == kMaxSockets)
        return -1;
    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == BAD_SOCK) {
        fprintf(stderr, "[net] socket() failed (%d)\n", LastError());
        return -1;
    }
    ToSockaddr(bindAddr, &sa);
    if (bind(s, (struct sockaddr*)&sa, sizeof sa) != 0) {
        fprintf(stderr, "[net] bind %s failed (%d)\n", PlatNetAddrStr(bindAddr, b), LastError());
#ifdef _WIN32
        closesocket(s);
#else
        close(s);
#endif
        return -1;
    }
    setsockopt(s, SOL_SOCKET, SO_RCVBUF, (const char*)&size, sizeof size);
    setsockopt(s, SOL_SOCKET, SO_SNDBUF, (const char*)&size, sizeof size);
#ifdef _WIN32
    {
        u_long nb = 1;
        BOOL off = FALSE;
        DWORD got = 0;
        ioctlsocket(s, FIONBIO, &nb);
        WSAIoctl(s, SIO_UDP_CONNRESET, &off, sizeof off, NULL, 0, &got, NULL, NULL);
    }
#else
    fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#endif
    gSock[i] = s;
    gUsed[i] = 1;
    return i;
}

int PlatUdpLocalPort(int s)
{
    struct sockaddr_in sa;
    socklen_t n = sizeof sa;
    if (s < 0 || s >= kMaxSockets || !gUsed[s] || getsockname(gSock[s], (struct sockaddr*)&sa, &n) != 0)
        return 0;
    return ntohs(sa.sin_port);
}

int PlatUdpSend(int s, const PlatNetAddr* to, const void* buf, int len)
{
    struct sockaddr_in sa;
    int r;
    if (s < 0 || s >= kMaxSockets || !gUsed[s])
        return -1;
    ToSockaddr(to, &sa);
    r = (int)sendto(gSock[s], (const char*)buf, len, 0, (struct sockaddr*)&sa, sizeof sa);
    if (r < 0 && Transient(LastError()))
        return 0;
    return r;
}

int PlatUdpRecv(int s, PlatNetAddr* from, void* buf, int cap)
{
    struct sockaddr_in sa;
    socklen_t n = sizeof sa;
    int r;
    if (s < 0 || s >= kMaxSockets || !gUsed[s])
        return -1;
    r = (int)recvfrom(gSock[s], (char*)buf, cap, 0, (struct sockaddr*)&sa, &n);
    if (r < 0)
        return Transient(LastError()) ? 0 : -1;
    from->ip = ntohl(sa.sin_addr.s_addr);
    from->port = ntohs(sa.sin_port);
    return r;
}

void PlatUdpClose(int s)
{
    if (s < 0 || s >= kMaxSockets || !gUsed[s])
        return;
#ifdef _WIN32
    closesocket(gSock[s]);
#else
    close(gSock[s]);
#endif
    gUsed[s] = 0;
}

unsigned long long PlatNetNowNs(void)
{
#ifdef _WIN32
    static LARGE_INTEGER sFreq;
    LARGE_INTEGER c;
    if (!sFreq.QuadPart)
        QueryPerformanceFrequency(&sFreq);
    QueryPerformanceCounter(&c);
    return (unsigned long long)(c.QuadPart / sFreq.QuadPart) * 1000000000ull
           + (unsigned long long)(c.QuadPart % sFreq.QuadPart) * 1000000000ull / (unsigned long long)sFreq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long long)ts.tv_sec * 1000000000ull + (unsigned long long)ts.tv_nsec;
#endif
}

void PlatNetSleepUs(unsigned int us)
{
#ifdef _WIN32
    unsigned long long until = PlatNetNowNs() + us * 1000ull;
    if (us >= 2000)
        Sleep(us / 1000 - 1);       // whole milliseconds, up to one late: the rest is yielded away
    while (PlatNetNowNs() < until)
        SwitchToThread();
#else
    struct timespec ts = { (time_t)(us / 1000000u), (long)(us % 1000000u) * 1000L };
    nanosleep(&ts, NULL);
#endif
}
