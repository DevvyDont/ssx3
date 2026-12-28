#ifndef DIRTYSOCK_NETSESSION_H
#define DIRTYSOCK_NETSESSION_H

// DirtySock's packet session: a TCP connection of the network library on the IOP (its 'sess' service) that carries
// packets of a kind (four letters), a number and a text. The lobby and the buddy client each have one.

#include "layout.h"

struct NetSessionAddrT;

#ifndef __cplusplus
#include "dirtysock/dirtynet.h"

typedef struct NetSessionAddrT NetSessionAddrT;
typedef struct NetSessionT NetSessionT;

struct NetSessionAddrT {
    struct sockaddr peer;
    struct sockaddr local;
};
#endif

// (names ours, from use)
struct NetSessionT {
    int id;                         // 0x00 the IOP's side
    struct NetSessionAddrT* addr;   // 0x04 in space
    volatile int recvPending;       // 0x08 the IOP has been asked for more bytes
    volatile int readOffset;        // 0x0C where the next packet starts in recvBuf
    volatile int recvLength;        // 0x10 the bytes in recvBuf
    int recvSize;                   // 0x14
    unsigned char* recvBuf;         // 0x18
    unsigned char space[0x80];      // 0x1C both buffers start here, aligned for the DMA; recvBuf runs on behind it
};

CHECK_SIZE(NetSessionT, 0x9C);

#ifdef __cplusplus
extern "C" {
#endif
extern int NetSession_createService[];
extern int NetSession_destroyService[];
extern int NetSession_connectService[];
extern int NetSession_disconnectService[];
extern int NetSession_statusService[];
extern int NetSession_sendService[];
extern int NetSession_peekService[];
extern int NetSession_recvService[];

struct NetSessionT* NetSession_create(int recvSize);
void NetSession_destroy(struct NetSessionT* session);
int NetSession_connect(struct NetSessionT* session, unsigned int addr, int port);
int NetSession_disconnect(struct NetSessionT* session);
int NetSession_getStatus(struct NetSessionT* session, int what);    // 'port', 'addr', 'lprt', 'ladr' or 'ibuf'
void NetSession_update(struct NetSessionT* session);
int NetSession_send(struct NetSessionT* session, int kind, int code, const char* data, int len);    // len -1: a text
int NetSession_onRecvDone(int key, int flags, int word10, int result, void* data, int size, int word8, int len,
                          struct NetSessionT* session);
// The next packet: its length, or -1 when there is none. peek leaves it there; recv takes it, with what fits in data.
int NetSession_peek(struct NetSessionT* session, int* kind, int* code, char** data);
int NetSession_recv(struct NetSessionT* session, int* kind, int* code, void* data, int size);
int NetSession_getTick(struct NetSessionT* session);                // ms
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_NETSESSION_H
