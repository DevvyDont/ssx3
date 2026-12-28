#ifndef DIRTYSOCK_PINGRPC_H
#define DIRTYSOCK_PINGRPC_H

// DirtySock's pings, which the network library on the IOP sends (its 'ping' service).

#include "layout.h"

#ifndef __cplusplus
typedef struct PingRpcT PingRpcT;
#endif

// (names ours, from use)
struct PingRpcT {
    volatile int recvLen;           // 0x00 the bytes of the answer in respBuf; -1: the buffer is fresh
    volatile int busy;              // 0x04 the IOP has been asked for an answer
    int sendTick;                   // 0x08 when
    int iopRef;                     // 0x0C the IOP's side
    char* respBuf;                  // 0x10 2 KB in the memory behind, aligned for the DMA
    char data[0x840];               // 0x14
};

CHECK_OFFSET(PingRpcT, respBuf, 0x10);
CHECK_SIZE(PingRpcT, 0x854);

#ifdef __cplusplus
extern "C" {
#endif
extern int PingRpc_responseService[];

struct PingRpcT* PingRpc_create(void);
void PingRpc_destroy(struct PingRpcT* ping);
int PingRpc_request(struct PingRpcT* ping, int address, char* payload, int payloadLen);
int PingRpc_pollResponse(struct PingRpcT* ping, char* payload, int* payloadLen, int* header);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_PINGRPC_H
