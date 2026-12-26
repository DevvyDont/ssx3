#include "common.h"
#include "seg/dirtynet.h"
#include "libc.h"
#include "sce/eekernel.h"
#include "sce/libusbkb.h"

#ifdef SKIP_ASM
extern void RpcFree(void *);
extern void *RpcAlloc(int);
extern int NetLib_resolveService(char *, int, int);
extern int NetLib_callService(char *, int, int, int, int, int, int, int, int, int);
extern int NetTick(void);
/* One piece of a gathered SIF payload (flag 2 of NetLib_queueRequest): a list of these ends with a 0 length. */
struct sSifSeg { int len; void *ptr; };
#endif

/* DirtySock's socket address ([O] SSX On Tour's DWARF: struct sockaddr {unsigned short sa_family; unsigned char
   sa_data[14];}, 0x10 bytes). An IPv4 address keeps its big-endian port in sa_data[0..1] and the address in
   sa_data[2..5]. */
struct sockaddr {
    unsigned short sa_family;           /* 0x00 */
    unsigned char sa_data[14];          /* 0x02 */
};

/* A network session's 0x20-byte address block: [U] NetSession_connect writes the peer for 'sess'/'conn'; the IOP's
   'sess'/'stat' reply fills both (NetSession_getStatus reads them). */
struct sSessAddr {
    struct sockaddr peer;               /* 0x00 */
    struct sockaddr local;              /* 0x10 */
};

/* Network session handle (0x9C bytes, created by NetSession_create). The receive callback NetSession_onRecvDone (an RPC
   completion) writes recvPending / readOffset / recvLength, so they are volatile in every accessor. Member names are
   ours, from that use. */
struct sSess {
    int id;                             /* 0x00: the IOP session id */
    struct sSessAddr *addr;             /* 0x04: the address block, 64-byte aligned inside space */
    volatile int recvPending;           /* 0x08: [U] NetSession_peek sets it when it sends 'sess'/'recv', the callback
                                           clears it */
    volatile int readOffset;            /* 0x0C: [U] offset of the next unread packet in recvBuf (NetSession_recv
                                           advances it) */
    volatile int recvLength;            /* 0x10: [U] bytes received ('ibuf' of NetSession_getStatus) */
    int recvSize;                       /* 0x14: receive buffer size */
    unsigned char *recvBuf;             /* 0x18: receive buffer, 0x40 bytes after the address block */
    unsigned char space[0x80];          /* 0x1C: room for the aligned address block (the receive buffer starts in it
                                           and runs on into the allocation) */
};

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_create);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int f5478_4C68(char *, int, int, int, int, int, int, int, int, struct sSess *) __asm__("NetLib_callService");
/**
 * Creates a network packet session on the IOP ('sess'/'crea').
 *
 * Clamps @p size to 0x1000..0x2000 and allocates a 156-byte header plus the buffers with RpcAlloc: a 64-byte-aligned
 * 0x20-byte address block (+0x4) and, 0x40 bytes after it, the receive buffer (+0x18) of @p size bytes (+0x14). Zeroes
 * both and writes them back from the cache, then waits for the IOP session id into +0x0; with id 0 the block is freed
 * and 0 returned. BuddyApi (BuddyApi_create) creates its session with 0x8000, clamped to 0x2000.
 *
 * @param size  receive buffer size
 * @return the session, or 0
 */
struct sSess *NetSession_create(int size) {
    struct sSess *session;

    if (size < 0x1000) size = 0x1000;
    if (size > 0x2000) size = 0x2000;

    session = RpcAlloc(size + 156);
    if (session == 0) return 0;
    memset(session, 0, 156);
    session->addr = (struct sSessAddr *)((int)&session->space[0x3F] & ~0x3F);
    session->recvSize = size;
    session->recvBuf = (unsigned char *)&session->addr[2];
    memset(session->addr, 0, 0x20);
    memset(session->recvBuf, 0, session->recvSize);
    SyncDCache(session->addr, session->addr + 1);
    SyncDCache(session->recvBuf, session->recvBuf + session->recvSize);
    FlushCache(0);
    NetLib_resolveService(NetSession_createService, 'sess', 'crea');
    f5478_4C68(NetSession_createService, 1, 0, size, 0, 0, 0, 0, 1, session);
    if (session->id == 0) {
        RpcFree(session);
        session = 0;
    }
    return session;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_destroy);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Destroys a network packet session: sends 'sess'/'dest' for its id and waits, then frees it (RpcFree).
 *
 * @param session  the session
 */
void NetSession_destroy(struct sSess *sess) {
    int *session = (int *)sess;

    NetLib_resolveService(NetSession_destroyService, 'sess', 'dest');
    NetLib_callService(NetSession_destroyService, 1, *session, 0, 0, 0, 0, 0, 1, 0);
    RpcFree(session);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_connect);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int f5638_4C68(char *, int, int, int, struct sSessAddr *, int, int, int, int, int) __asm__("NetLib_callService");
/* the address block's peer as a BSD sockaddr_in; sin_zero (8 bytes) is cleared as two words */
typedef struct { unsigned short family; unsigned short port; int addr; int sin_zero0; int sin_zero1; } SA5638;
/**
 * Connects a network packet session to an IPv4 address and port ('sess'/'conn', not waited for).
 *
 * Returns -1 when the session's address block (+0x4) is already in use (family set). Otherwise fills it as a
 * sockaddr_in (family 2, big-endian port and address), writes it back from the cache, sends it and clears the
 * received-byte count (+0x10). NetSession_disconnect disconnects.
 *
 * @param addr  IPv4 address (host order)
 * @param port  port
 * @return 0, or -1 when already connected
 */
int NetSession_connect(struct sSess *self, unsigned addr, int port) {
    unsigned addrShift;
    if (((SA5638 *)self->addr)->family != 0) return -1;
    ((SA5638 *)self->addr)->family = 2;
    ((SA5638 *)self->addr)->port = 0;
    ((SA5638 *)self->addr)->addr = 0;
    ((SA5638 *)self->addr)->sin_zero0 = 0;
    ((SA5638 *)self->addr)->sin_zero1 = 0;
    self->addr->peer.sa_data[0] = port >> 8;
    self->addr->peer.sa_data[1] = port;
    addrShift = addr;
    self->addr->peer.sa_data[5] = addrShift;
    addrShift >>= 8;
    self->addr->peer.sa_data[4] = addrShift;
    addrShift >>= 8;
    self->addr->peer.sa_data[3] = addrShift;
    addrShift >>= 8;
    self->addr->peer.sa_data[2] = addrShift;
    SyncDCache(self->addr, self->addr + 1);
    NetLib_resolveService(NetSession_connectService, 'sess', 'conn');
    f5638_4C68(NetSession_connectService, 0, self->id, 0, self->addr, 0x10, 0, 0, 0, 0);
    self->recvLength = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_disconnect);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Disconnects a network packet session ('sess'/'disc', not waited for), zeroes its address block (+0x4) and clears the
 * received-byte count (+0x10).
 *
 * @return 0
 */
int NetSession_disconnect(struct sSess *self) {
    NetLib_resolveService(NetSession_disconnectService, 'sess', 'disc');
    NetLib_callService(NetSession_disconnectService, 0, self->id, 0, 0, 0, 0, 0, 0, 0);
    memset(self->addr, 0, 0x20);
    self->recvLength = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_getStatus);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int c57_4C68(char *, int, int, int, int, int, struct sSessAddr *, int, int, int) __asm__("NetLib_callService");
/**
 * Returns one field of a network packet session's status.
 *
 * Fetches the 0x20-byte status from the IOP ('sess'/'stat', waiting) into the address block (+0x4), then returns by
 * @p key: 'port' / 'addr' the peer's port and address (bytes 2-3 / 4-7, big-endian), 'lprt' / 'ladr' the local port and
 * address (bytes 0x12-0x13 / 0x14-0x17), 'ibuf' the bytes received and not yet read (+0x10); 0 for anything else.
 * LobbyApi_update calls it twice, for 'lprt' and 'ladr', to record the session's local address.
 *
 * @param key  selector ('port', 'addr', 'lprt', 'ladr', 'ibuf')
 * @return the selected value
 */
int NetSession_getStatus(struct sSess *self, int key) {
    NetLib_resolveService(NetSession_statusService, 'sess', 'stat');
    c57_4C68(NetSession_statusService, 0, self->id, 0, 0, 0, self->addr, 0x20, 1, 0);
    if (key == 'port') {
        return (self->addr->peer.sa_data[0] << 8) | self->addr->peer.sa_data[1];
    }
    if (key == 'addr') {
        return (((self->addr->peer.sa_data[2] << 8 | self->addr->peer.sa_data[3]) << 8 |
                 self->addr->peer.sa_data[4]) << 8) |
               self->addr->peer.sa_data[5];
    }
    if (key == 'ladr') {
        return (((self->addr->local.sa_data[2] << 8 | self->addr->local.sa_data[3]) << 8 | self->addr->local.sa_data[4])
                << 8) | self->addr->local.sa_data[5];
    }
    if (key == 'lprt') {
        return (self->addr->local.sa_data[0] << 8) | self->addr->local.sa_data[1];
    }
    if (key == 'ibuf') {
        return self->recvLength;
    }
    return 0;
}
#endif

/**
 * Does nothing (an empty per-session update hook; BuddyApi_update and NetSession_send call it).
 */
void NetSession_update(void) {
}

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_send);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* The gathered payload NetSession_send sends: the 12-byte header, the data and the 0-length end of the list. */
typedef struct { struct sSifSeg header; struct sSifSeg data; int end; } sSessSendList;
extern int c59_4C68(char *, int, int, int, sSessSendList *, int, int, int, int, int) __asm__("NetLib_callService");
extern void c59_5908(int *) __asm__("NetSession_update");
/**
 * Sends one packet on a network packet session ('sess'/'send', not waited for).
 *
 * The packet is a 12-byte big-endian header (kind, argument, total length = data length + 12) followed by the data,
 * sent as a two-piece gather list. A negative @p len means @p str is a C string sent with its NUL. BuddyApi sends its
 * tag-text commands this way (kind 'AUTH', 'PSET', ...).
 *
 * @param packetKind  packet kind (four characters)
 * @param packetArg  packet argument word
 * @param str  packet data
 * @param len  data length, or negative for a C string
 * @return 0
 */
int NetSession_send(struct sSess *sess, int packetKind, int packetArg, char *str, int len) {
    int *self = (int *)sess;
    unsigned char hdr[12];
    sSessSendList io;
    c59_5908(self);
    if (len < 0) {
        len = strlen(str) + 1;
    }
    len += 0xC;
    hdr[8] = len >> 24;
    hdr[9] = len >> 16;
    hdr[10] = len >> 8;
    hdr[11] = len;
    hdr[0] = packetKind >> 24;
    hdr[1] = packetKind >> 16;
    hdr[2] = packetKind >> 8;
    hdr[3] = packetKind;
    hdr[4] = packetArg >> 24;
    hdr[5] = packetArg >> 16;
    hdr[6] = packetArg >> 8;
    hdr[7] = packetArg;
    io.header.len = 0xC;
    io.header.ptr = hdr;
    io.data.len = len - 0xC;
    io.data.ptr = str;
    io.end = 0;
    NetLib_resolveService(NetSession_sendService, 'sess', 'send');
    c59_4C68(NetSession_sendService, 2, self[0], 0, &io, 0, 0, 0, 0, 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_onRecvDone);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* A network session (NetSession_peek / NetSession_recv read from its receive buffer f18). */

int NetSession_onRecvDone_cb(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int len, struct sSess *self) __asm__("NetSession_onRecvDone");
/**
 * Completion callback of a session's 'sess'/'recv' request: records how many bytes arrived.
 *
 * Called by NetLib_completeReplies with the reply's words; stores the received length (the eighth argument, reply word +0xC) in
 * +0x10 and clears the read offset (+0xC) and the receive-pending flag (+0x8).
 *
 * @param requestKey  request key (unused)
 * @param requestFlags  request flags (unused)
 * @param replyWord10  reply word +0x10 (unused)
 * @param replyResult  reply result word (unused)
 * @param payloadAddr  payload address (unused)
 * @param payloadSize  payload size (unused)
 * @param replyWord8  reply word +0x8 (unused)
 * @param len  number of bytes received
 * @return 0
 */
int NetSession_onRecvDone_cb(int requestKey, int requestFlags, int replyWord10, int replyResult, int payloadAddr, int payloadSize, int replyWord8, int len, struct sSess *self) {
    self->recvLength = len;
    self->readOffset = 0;
    self->recvPending = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_peek);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* A network session (NetSession_peek / NetSession_recv read from its receive buffer f18). */

extern char NetSession_peekService[];
extern void a70_47D8(unsigned char *, unsigned char *) __asm__("InvalidDCache");
extern int a70_4C68(char *, int, int, int, int, int, unsigned char *, int, int (*)(void), struct sSess *)
    __asm__("NetLib_callService");
extern int NetSession_onRecvDone(void);
/**
 * Peeks at the next received packet of a network packet session, starting a new receive when all are read.
 *
 * When every received byte has been read (+0xC >= +0x10) and no receive is pending (+0x8), it marks one pending,
 * invalidates the cache over the receive buffer, resets the counts and sends 'sess'/'recv' with the receive buffer and
 * NetSession_onRecvDone as completion; then returns -1. Otherwise it parses the 12-byte header at the read offset: kind and
 * argument (big-endian) go to *@p kindOut / *@p argOut, and *@p dataOut points at the data, NUL-terminated by overwriting its last
 * byte (or at an empty string when there is none). The packet stays unread; NetSession_recv consumes it.
 *
 * @param kindOut  receives the packet kind (may be 0)
 * @param argOut  receives the packet argument (may be 0)
 * @param dataOut  receives the data pointer (may be 0)
 * @return the data length, or -1 when no packet is waiting
 */
int NetSession_peek(struct sSess *self, unsigned *kindOut, unsigned *argOut, char **dataOut) {
    int n;
    if (self->readOffset >= self->recvLength) {
        if (self->recvPending == 0 && self->readOffset >= self->recvLength) {
            self->recvPending = 1;
            if (self->recvLength > 0) {
                a70_47D8(self->recvBuf, self->recvBuf + self->recvSize - 1);
                self->recvLength = 0;
                self->readOffset = self->recvLength;
            }
            NetLib_resolveService(NetSession_peekService, 'sess', 'recv');
            a70_4C68(NetSession_peekService, 0, self->id, 0, 0, 0, self->recvBuf, self->recvSize, NetSession_onRecvDone, self);
        }
        return -1;
    } else {
        unsigned char *header = self->recvBuf + self->readOffset;
        // ORIGINAL-PTR: the receive buffer is a byte stream of variable-length packets (a 12-byte big-endian header,
        // then the payload), so the payload is reached by a byte offset from the packet
        char *payload = (char *)(self->recvBuf + self->readOffset) + 0xC;
        n = header[8] << 24 | header[9] << 16 | header[10] << 8 | header[11];
        n -= 0xC;
        if (n < 1) payload = "";
        else payload[n - 1] = 0;
        if (kindOut) *kindOut = header[0] << 24 | header[1] << 16 | header[2] << 8 | header[3];
        if (argOut) *argOut = header[4] << 24 | header[5] << 16 | header[6] << 8 | header[7];
        if (dataOut) *dataOut = payload;
        return n;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_recv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* A network session (NetSession_peek / NetSession_recv read from its receive buffer f18). */

extern char NetSession_recvService[];
extern int c38_5A70(struct sSess *, int, int, int) __asm__("NetSession_peek");
extern void c38_605C(char *, void *, int) __asm__("func_0041605C");
extern void c38_47D8(unsigned char *, unsigned char *) __asm__("InvalidDCache");
extern int c38_4C68(char *, int, int, int, int, int, unsigned char *, int, int (*)(void), struct sSess *)
    __asm__("NetLib_callService");
/**
 * Reads and consumes the next received packet of a network packet session.
 *
 * Peeks with NetSession_peek (kind and argument to @p kindOut / @p argOut), copies up to @p max data bytes into @p buf when given,
 * and advances the read offset past the packet. When that empties the buffer and no receive is pending it starts the
 * next 'sess'/'recv' as NetSession_peek does. BuddyApi passes no outputs, just to drop the packet it peeked.
 *
 * @param kindOut  receives the packet kind (may be 0)
 * @param argOut  receives the packet argument (may be 0)
 * @param buf  data output (may be 0)
 * @param max  data output size
 * @return the data length, or -1 when no packet is waiting
 */
int NetSession_recv(struct sSess *self, int kindOut, int argOut, char *buf, int max) {
    int dataStart;
    int n = c38_5A70(self, kindOut, argOut, 0);
    if (n >= 0) {
        if (n < max) max = n;
        if (buf) c38_605C(buf, self->recvBuf + self->readOffset + 0xC, max);
        dataStart = self->readOffset + 0xC;
        self->readOffset = dataStart + n;
        if (self->readOffset >= self->recvLength && self->recvPending == 0 && self->readOffset >= self->recvLength) {
            self->recvPending = 1;
            if (self->recvLength > 0) {
                c38_47D8(self->recvBuf, self->recvBuf + self->recvSize - 1);
                self->recvLength = 0;
                self->readOffset = self->recvLength;
            }
            NetLib_resolveService(NetSession_recvService, 'sess', 'recv');
            c38_4C68(NetSession_recvService, 0, self->id, 0, 0, 0, self->recvBuf, self->recvSize, NetSession_onRecvDone, self);
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_getTick);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns the millisecond tick (NetTick); the session argument its callers pass is ignored.
 *
 * @return milliseconds since the IOP queue's timer started
 */
int NetSession_getTick(struct sSess *self) { return NetTick(); }
#endif
