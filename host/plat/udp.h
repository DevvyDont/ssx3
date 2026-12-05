// Host platform layer: UDP sockets for the online session (round N1B, notes/online/SESSION.md). IPv4, non-blocking,
// one socket per process side; Linux (BSD sockets) and Windows (Winsock 2). Never compiled by the PS2 build.
#ifndef HOST_PLAT_UDP_H
#define HOST_PLAT_UDP_H

#ifdef __cplusplus
extern "C" {
#endif

/** An IPv4 address and port, both in host byte order (0.0.0.0:0 is "none"). */
typedef struct PlatNetAddr {
    unsigned int ip;        ///< the address, e.g. 0x7F000001 for 127.0.0.1
    unsigned short port;    ///< the UDP port
} PlatNetAddr;

/**
 * Resolves @p host (a dotted address or a name; "" or null means 0.0.0.0) and @p port into @p out (IPv4 only).
 * @return 0 on success, -1 if the name has no IPv4 address
 */
int PlatNetResolve(const char* host, int port, PlatNetAddr* out);

/**
 * Parses "host:port" or a bare "port" (then @p defaultHost) into @p out.
 * @return 0 on success, -1 on a malformed string or an unknown host
 */
int PlatNetParse(const char* hostPort, const char* defaultHost, PlatNetAddr* out);

/** Formats @p a as "a.b.c.d:port" into @p buf (at least 24 bytes). @return buf */
const char* PlatNetAddrStr(const PlatNetAddr* a, char* buf);

/**
 * Opens a non-blocking UDP socket bound to @p bindAddr (port 0: any free port). On Windows the "connection reset"
 * reports of ICMP port-unreachable replies are switched off (a closed peer must not break the socket).
 * @return a socket handle (>= 0), or -1 (the reason is logged)
 */
int PlatUdpOpen(const PlatNetAddr* bindAddr);

/** The local port socket @p s is bound to (0 on error). */
int PlatUdpLocalPort(int s);

/**
 * Sends one datagram of @p len bytes to @p to. Never blocks: a full send buffer drops the datagram, as a network would.
 * @return the bytes sent, or -1
 */
int PlatUdpSend(int s, const PlatNetAddr* to, const void* buf, int len);

/**
 * Receives one datagram, if one is waiting, into @p buf (at most @p cap bytes; a longer one is cut), the sender into
 * @p from.
 * @return its length, 0 when none is waiting (or a transient error such as a reset report), -1 on a socket error
 */
int PlatUdpRecv(int s, PlatNetAddr* from, void* buf, int cap);

/** Closes socket @p s (a handle from PlatUdpOpen; -1 is ignored). */
void PlatUdpClose(int s);

/** The host's monotonic clock in ns (the session's clock: independent of the EE clock and of SSX3_SPEED). */
unsigned long long PlatNetNowNs(void);

/** Sleeps about @p us microseconds (the server's and the self-test's idle waits). */
void PlatNetSleepUs(unsigned int us);

#ifdef __cplusplus
}
#endif

#endif // HOST_PLAT_UDP_H
