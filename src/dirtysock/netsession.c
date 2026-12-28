#include "common.h"
#include "dirtysock/netlib.h"
#include "dirtysock/netsession.h"
#include "libc.h"
#include "sce/eekernel.h"

// DirtySock's packet session (dirtysock/netsession.h). Most of these functions were matched in peak3project's fork
// (github.com/peak3project/ssx3).

// A packet starts with its kind, its code and its whole length, high bytes first.
#define PACKET_HEADER 12
#define PACKET_WORD(p) ((p)[0] << 24 | (p)[1] << 16 | (p)[2] << 8 | (p)[3])

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_create);
#ifdef SKIP_ASM
NetSessionT* NetSession_create(int recvSize) {
    NetSessionT* session;

    if (recvSize < 0x1000) recvSize = 0x1000;
    if (recvSize > 0x2000) recvSize = 0x2000;

    session = RpcAlloc(recvSize + sizeof(NetSessionT));
    if (session == 0) return 0;
    memset(session, 0, sizeof(NetSessionT));
    session->addr = (NetSessionAddrT*)((int)&session->space[0x3F] & ~0x3F);
    session->recvSize = recvSize;
    session->recvBuf = (unsigned char*)&session->addr[2];
    memset(session->addr, 0, sizeof(NetSessionAddrT));
    memset(session->recvBuf, 0, session->recvSize);
    SyncDCache(session->addr, session->addr + 1);
    SyncDCache(session->recvBuf, session->recvBuf + session->recvSize);
    FlushCache(0);
    NetLib_resolveService(NetSession_createService, 'sess', 'crea');
    NetLib_callService(NetSession_createService, kNETLIB_SEND, 0, recvSize, 0, 0, 0, 0, NETLIB_WAIT, &session->id);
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
void NetSession_destroy(NetSessionT* session) {
    NetLib_resolveService(NetSession_destroyService, 'sess', 'dest');
    NetLib_callService(NetSession_destroyService, kNETLIB_SEND, session->id, 0, 0, 0, 0, 0, NETLIB_WAIT, 0);
    RpcFree(session);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_connect);
#ifdef SKIP_ASM
// Returns -1 when the session is connected already. The state of the connection comes as a packet of kind -1.
int NetSession_connect(NetSessionT* session, unsigned int addr, int port) {
    unsigned int rest;

    if (((struct sockaddr_in*)session->addr)->sin_family != 0) return -1;
    ((struct sockaddr_in*)session->addr)->sin_family = AF_INET;
    ((struct sockaddr_in*)session->addr)->sin_port = 0;
    ((struct sockaddr_in*)session->addr)->sin_addr = 0;
    ((struct sockaddr_in*)session->addr)->sin_zero[0] = 0;
    ((struct sockaddr_in*)session->addr)->sin_zero[1] = 0;
    session->addr->peer.sa_data[0] = port >> 8;
    session->addr->peer.sa_data[1] = port;
    rest = addr;
    session->addr->peer.sa_data[5] = rest;
    rest >>= 8;
    session->addr->peer.sa_data[4] = rest;
    rest >>= 8;
    session->addr->peer.sa_data[3] = rest;
    rest >>= 8;
    session->addr->peer.sa_data[2] = rest;
    SyncDCache(session->addr, session->addr + 1);
    NetLib_resolveService(NetSession_connectService, 'sess', 'conn');
    NetLib_callService(NetSession_connectService, 0, session->id, 0, session->addr, sizeof(struct sockaddr), 0, 0, 0,
                       0);
    session->recvLength = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_disconnect);
#ifdef SKIP_ASM
int NetSession_disconnect(NetSessionT* session) {
    NetLib_resolveService(NetSession_disconnectService, 'sess', 'disc');
    NetLib_callService(NetSession_disconnectService, 0, session->id, 0, 0, 0, 0, 0, 0, 0);
    memset(session->addr, 0, sizeof(NetSessionAddrT));
    session->recvLength = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_getStatus);
#ifdef SKIP_ASM
int NetSession_getStatus(NetSessionT* session, int what) {
    NetLib_resolveService(NetSession_statusService, 'sess', 'stat');
    NetLib_callService(NetSession_statusService, 0, session->id, 0, 0, 0, session->addr, sizeof(NetSessionAddrT),
                       NETLIB_WAIT, 0);
    if (what == 'port') {
        return SockaddrInGetPort(&session->addr->peer);
    }
    if (what == 'addr') {
        return SockaddrInGetAddr(&session->addr->peer);
    }
    if (what == 'ladr') {
        return SockaddrInGetAddr(&session->addr->local);
    }
    if (what == 'lprt') {
        return SockaddrInGetPort(&session->addr->local);
    }
    if (what == 'ibuf') {
        return session->recvLength;
    }
    return 0;
}
#endif

void NetSession_update(NetSessionT* session) {
}

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_send);
#ifdef SKIP_ASM
// The packet's header is big-endian: kind, code and the length with the header.
int NetSession_send(NetSessionT* session, int kind, int code, const char* data, int len) {
    unsigned char header[PACKET_HEADER];
    struct {
        NetLibPieceT header;
        NetLibPieceT data;
        int end;
    } packet;

    NetSession_update(session);
    if (len < 0) {
        len = strlen(data) + 1;
    }
    len += PACKET_HEADER;
    header[8] = len >> 24;
    header[9] = len >> 16;
    header[10] = len >> 8;
    header[11] = len;
    header[0] = kind >> 24;
    header[1] = kind >> 16;
    header[2] = kind >> 8;
    header[3] = kind;
    header[4] = code >> 24;
    header[5] = code >> 16;
    header[6] = code >> 8;
    header[7] = code;
    packet.header.len = PACKET_HEADER;
    packet.header.data = header;
    packet.data.len = len - PACKET_HEADER;
    packet.data.data = data;
    packet.end = 0;
    NetLib_resolveService(NetSession_sendService, 'sess', 'send');
    NetLib_callService(NetSession_sendService, kNETLIB_GATHER, session->id, 0, &packet, 0, 0, 0, 0, 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_onRecvDone);
#ifdef SKIP_ASM
// The IOP's answer: len more bytes stand in recvBuf.
int NetSession_onRecvDone(int key, int flags, int word10, int result, void* data, int size, int word8, int len,
                          NetSessionT* session) {
    session->recvLength = len;
    session->readOffset = 0;
    session->recvPending = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_peek);
#ifdef SKIP_ASM
// When everything received is read, this asks the IOP for more; it arrives by the next calls.
int NetSession_peek(NetSessionT* session, int* kind, int* code, char** data) {
    int len;

    if (session->readOffset >= session->recvLength) {
        if (session->recvPending == 0 && session->readOffset >= session->recvLength) {
            session->recvPending = 1;
            if (session->recvLength > 0) {
                InvalidDCache(session->recvBuf, session->recvBuf + session->recvSize - 1);
                session->recvLength = 0;
                session->readOffset = session->recvLength;
            }
            NetLib_resolveService(NetSession_peekService, 'sess', 'recv');
            NetLib_callService(NetSession_peekService, 0, session->id, 0, 0, 0, session->recvBuf, session->recvSize,
                               NetSession_onRecvDone, session);
        }
        return -1;
    } else {
        unsigned char* header = session->recvBuf + session->readOffset;
        char* text = (char*)(session->recvBuf + session->readOffset) + PACKET_HEADER;

        len = PACKET_WORD(header + 8);
        len -= PACKET_HEADER;
        if (len < 1) text = "";
        else text[len - 1] = 0;
        if (kind) *kind = PACKET_WORD(header);
        if (code) *code = PACKET_WORD(header + 4);
        if (data) *data = text;
        return len;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_recv);
#ifdef SKIP_ASM
int NetSession_recv(NetSessionT* session, int* kind, int* code, void* data, int size) {
    int start;
    int len = NetSession_peek(session, kind, code, 0);

    if (len >= 0) {
        if (len < size) size = len;
        if (data) memcopy(data, session->recvBuf + session->readOffset + PACKET_HEADER, size);
        start = session->readOffset + PACKET_HEADER;
        session->readOffset = start + len;
        if (session->readOffset >= session->recvLength && session->recvPending == 0 &&
            session->readOffset >= session->recvLength) {
            session->recvPending = 1;
            if (session->recvLength > 0) {
                InvalidDCache(session->recvBuf, session->recvBuf + session->recvSize - 1);
                session->recvLength = 0;
                session->readOffset = session->recvLength;
            }
            NetLib_resolveService(NetSession_recvService, 'sess', 'recv');
            NetLib_callService(NetSession_recvService, 0, session->id, 0, 0, 0, session->recvBuf, session->recvSize,
                               NetSession_onRecvDone, session);
        }
    }
    return len;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netsession", NetSession_getTick);
#ifdef SKIP_ASM
int NetSession_getTick(NetSessionT* session) {
    return NetTick();
}
#endif
