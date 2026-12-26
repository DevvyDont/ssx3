#include "common.h"
#include "ealib/ealib.h"
#include "dirtysock/netlib.h"
#include "dirtysock/pingrpc.h"
#include "seg/dirtynet.h"
#include "sce/eekernel.h"
#include "libc.h"

// DirtySock's pings (dirtysock/pingrpc.h). Two of these functions were matched in peak3project's
// (github.com/peak3project/ssx3), one in candidtheartist's (github.com/candidtheartist/ssx3) fork.

//100%
INCLUDE_ASM("dirtysock/pingrpc", PingRpc_create);
#ifdef SKIP_ASM
PingRpcT *PingRpc_create(void) {
    int call[4];
    PingRpcT *ping = RpcAlloc(sizeof(PingRpcT));

    memset(ping, 0, sizeof(PingRpcT));
    ping->respBuf = (char *)((unsigned int)&ping->data[0x3F] & ~0x3F);
    NetLib_resolveService(call, 'ping', 'crea');
    NetLib_callService(call, kNETLIB_SEND, 0, 0, 0, 0, 0, 0, NETLIB_WAIT, &ping->iopRef);
    return ping;
}
#endif

//100%
INCLUDE_ASM("dirtysock/pingrpc", PingRpc_destroy);
#ifdef SKIP_ASM
void PingRpc_destroy(PingRpcT *ping) {
    int call[4];

    NetLib_resolveService(call, 'ping', 'dest');
    NetLib_callService(call, 0, ping->iopRef, 0, 0, 0, 0, 0, NETLIB_WAIT, 0);
    RpcFree(ping);
}
#endif

//100%
INCLUDE_ASM("dirtysock/pingrpc", PingRpc_request);
#ifdef SKIP_ASM
int PingRpc_request(PingRpcT *ping, int address, char *payload, int payloadLen) {
    int call[4];
    int result;

    NetLib_resolveService(call, 'ping', 'requ');
    NetLib_callService(call, kNETLIB_SEND, ping->iopRef, address, payload, payloadLen, 0, 0, NETLIB_WAIT, &result);
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/pingrpc", PingRpc_completeResponse);
#ifdef SKIP_ASM
int PingRpc_completeResponse(int key, int flags, int word10, int result, int data, int size, int word8, int recvLen,
                             PingRpcT *ping) {
    ping->recvLen = recvLen;
    ping->busy = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/pingrpc", PingRpc_pollResponse);
#ifdef SKIP_ASM
typedef struct { char b[4]; } Bytes4;       // a word of the answer, which nothing aligns

// Takes the next answer and returns the time it took, 0 when there is none. header gets its first four words (that
// time, the address ...), payload what is behind them. Then the IOP is asked for the next, at most every 6 ticks.
int PingRpc_pollResponse(PingRpcT *ping, char *payload, int *payloadLen, int *header) {
    int time = 0;

    if (ping->recvLen > 0) {
        *(Bytes4 *)&time = *(Bytes4 *)ping->respBuf;
        if (header != 0) {
            *header = time;
            *(Bytes4 *)(header + 1) = *(Bytes4 *)(ping->respBuf + 4);
            *(Bytes4 *)(header + 2) = *(Bytes4 *)(ping->respBuf + 8);
            *(Bytes4 *)(header + 3) = *(Bytes4 *)(ping->respBuf + 12);
        }
        if (payloadLen != 0) {
            if (ping->recvLen - 0x10 < *payloadLen) {
                *payloadLen = ping->recvLen - 0x10;
            }
            func_0041605C(payload, ping->respBuf + 0x10, *payloadLen);      // memcpy
        }
        ping->recvLen = 0;
        ping->sendTick = 0;
    }
    if (ping->busy == 0 && ping->recvLen <= 0) {
        if (ping->sendTick != 0) {
            if (NetTick() - ping->sendTick < 6) {
                return time;
            }
        }
        ping->sendTick = NetTick();
        ping->busy = 1;
        if (ping->recvLen == 0) {
            InvalidDCache(ping->respBuf, ping->respBuf + 0x7FF);
            ping->recvLen = -1;
        }
        NetLib_resolveService(PingRpc_responseService, 'ping', 'resp');
        NetLib_callService(PingRpc_responseService, kNETLIB_SEND, ping->iopRef, 0, 0, 0, ping->respBuf, 0x800,
                           PingRpc_completeResponse, ping);
    }
    return time;
}
#endif
