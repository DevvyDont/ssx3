#include "common.h"
#include "ealib/filesys.h"
#include "ealib/netgamelink.h"
#include "seg/dirtynet.h"
#include "libc.h"

//100%
INCLUDE_ASM("dirtysock/pingrpc", PingRpc_create);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern int NetLib_callService_7340(int *, int, int, int, int, int, int, int, int, char *) __asm__("NetLib_callService");
extern int NetLib_resolveService_7340(int *, int, int) __asm__("NetLib_resolveService");
extern char *RpcAlloc_7340(int) __asm__("RpcAlloc");

/**
 * Creates a ping object on the IOP and returns its EE-side block.
 *
 * Allocates and zeroes 2132 bytes with RpcAlloc, stores the 64-byte-aligned address of its 2 KB response buffer at
 * +0x10 (block + 0x53 & ~0x3F) and sends 'ping'/'crea', waiting for the IOP reference into +0xC. The lobby
 * (LobbyApi_create) keeps one at +4 and cGameComm one at +0x140; PingRpc_destroy destroys it.
 *
 * @return the ping block
 */
char *PingRpc_create(void) {
    int buf[4];
    char *block = RpcAlloc_7340(2132);
    memset(block, 0, 2132);
    *(unsigned int *)(block + 0x10) = (unsigned int)(block + 0x53) & 0xFFFFFFC0;
    NetLib_resolveService_7340(buf, 'ping', 'crea');
    NetLib_callService_7340(buf, 1, 0, 0, 0, 0, 0, 0, 1, block + 0xC);
    return block;
}
#endif

//100%
INCLUDE_ASM("dirtysock/pingrpc", PingRpc_destroy);
#ifdef SKIP_ASM
extern void RpcFree_73E0(void *) __asm__("RpcFree");
extern int NetLib_callService_73E0(void *, int, int, int, int, int, int, int, int, int) __asm__("NetLib_callService");
extern void NetLib_resolveService_73E0(void *, int, int) __asm__("NetLib_resolveService");
struct S_73E0 { int a[4]; };

/**
 * Destroys a ping object made by PingRpc_create.
 *
 * Sends 'ping'/'dest' with its IOP reference (+0xC) without waiting, then frees the block with RpcFree.
 *
 * @param block  the ping block
 */
void PingRpc_destroy(void *block) {
    struct S_73E0 msg;

    NetLib_resolveService_73E0(&msg, 'ping', 'dest');
    NetLib_callService_73E0(&msg, 0, *(int *)((char*)block + 0xC), 0, 0, 0, 0, 0, 1, 0);
    RpcFree_73E0(block);
}
#endif

//100%
INCLUDE_ASM("dirtysock/pingrpc", PingRpc_request);
#ifdef SKIP_ASM
extern int NetLib_callService_7450(int *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
extern void NetLib_resolveService_7450(int *, int, int) __asm__("NetLib_resolveService");

int PingRpc_request_impl(char *o, int a, int b, int c) __asm__("PingRpc_request");
/**
 * Sends a ping request through a ping object.
 *
 * Sends 'ping'/'requ' with the block's IOP reference (+0xC), @p address, @p payload and @p payloadLen, and waits for the result. The lobby
 * pings servers and players with a tag payload (LobbyApi_ping), cGameComm::update and the pause-overlay check
 * (cGameComm::startServerPing) use it too; replies are collected with PingRpc_pollResponse.
 *
 * @param block  the ping block
 * @param address  the address to ping
 * @param payload  the payload
 * @param payloadLen  the payload length in bytes
 * @return the IOP's result
 */
int PingRpc_request_impl(char *block, int address, int payload, int payloadLen) {
    int msg[4];
    int result;

    NetLib_resolveService_7450(msg, 'ping', 'requ');
    NetLib_callService_7450(msg, 1, *(int *)(block + 0xC), address, payload, payloadLen, 0, 0, 1, &result);
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/pingrpc", PingRpc_completeResponse);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* The ping block (names ours, from use): recvLen the reply length and busy the request-in-flight flag (set by this
   RPC callback), sendTick the NetTick of the last request, iopref the IOP-side reference, respBuf the 2 KB reply
   buffer. */
struct S_7500 { volatile int recvLen; volatile int busy; int sendTick; int iopref; char *respBuf; };

/**
 * Completion routine of the ping-response request sent by PingRpc_pollResponse.
 *
 * Stores @p recvBytes (the byte count the IOP wrote into the response buffer) in the block's +0 and clears its busy flag +4.
 * The SIF reply dispatcher passes it the request key, its argument, the reply words and the reply data; the rest is
 * unused.
 *
 * @param requestKey  the request key (unused)
 * @param requestFlags  the request flags (unused; as NetSession_onRecvDone's)
 * @param replyWord10  reply word +0x10 (unused)
 * @param result  the reply's result word (unused)
 * @param replyData  the reply data address (unused)
 * @param replyLen  the reply data length (unused)
 * @param replyWord8  reply word +0x8 (unused)
 * @param recvBytes  the number of response bytes received
 * @param out  the ping block
 * @return 0
 */
int PingRpc_completeResponse(int requestKey, int requestFlags, int replyWord10, int result, int replyData, int replyLen,
        int replyWord8, int recvBytes, struct S_7500 *out)
{
    out->recvLen = recvBytes;
    out->busy = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/pingrpc", PingRpc_pollResponse);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
typedef struct { char b[4]; } U4_7500;
extern void InvalidDCache_7500(char *, char *) __asm__("InvalidDCache");
extern void func_0041605C_7500(char *, char *, int) __asm__("func_0041605C");
extern int NetLib_resolveService_7500(int *, int, int) __asm__("NetLib_resolveService");
extern void NetLib_callService_7500(int *, int, int, int, int, int, char *, int, void *, void *) __asm__("NetLib_callService");
extern char PingRpc_completeResponse_7500[] __asm__("PingRpc_completeResponse");

int PingRpc_pollResponse_impl(struct S_7500 *self, char *buf, int *a2, int *a3) __asm__("PingRpc_pollResponse");
/**
 * Collects a ping reply, if one has arrived, and keeps a response request outstanding.
 *
 * When the block holds a reply (+0 > 0 bytes in the 2 KB buffer +0x10): the result is its first word; the 16-byte
 * header is copied to @p response and the payload (up to *@p bufLen bytes, *@p bufLen updated) to @p buf; then the count and the time
 * stamp +8 are cleared. Then, when no request is in flight (+4 == 0) and no reply waits, it sends a new 'ping'/'resp'
 * request (into PingRpc_responseService) with the 2 KB buffer and PingRpc_completeResponse as completion, at most once per 6 units of
 * NetTick (+8 holds the last send) and, for a fresh buffer, after passing it to InvalidDCache and marking the
 * count -1.
 *
 * @param buf  receives the reply payload, or 0
 * @param bufLen  in: the size of @p buf; out: the payload bytes copied (or 0 to skip the payload)
 * @param response  receives the 16-byte reply header (round-trip time, address, ...), or 0
 * @return the reply's first word (the round-trip time), 0 when no reply was waiting
 */
int PingRpc_pollResponse_impl(struct S_7500 *self, char *buf, int *bufLen, int *response) {
    int res = 0;

    if (self->recvLen > 0) {
        *(U4_7500 *)&res = *(U4_7500 *)self->respBuf;
        if (response != 0) {
            *response = res;
            *(U4_7500 *)(response + 1) = *(U4_7500 *)(self->respBuf + 4);
            *(U4_7500 *)(response + 2) = *(U4_7500 *)(self->respBuf + 8);
            *(U4_7500 *)(response + 3) = *(U4_7500 *)(self->respBuf + 12);
        }
        if (bufLen != 0) {
            if (self->recvLen - 0x10 < *bufLen) {
                *bufLen = self->recvLen - 0x10;
            }
            func_0041605C_7500(buf, self->respBuf + 0x10, *bufLen);
        }
        self->recvLen = 0;
        self->sendTick = 0;
    }
    if (self->busy == 0 && self->recvLen <= 0) {
        if (self->sendTick != 0) {
            if (NetTick() - self->sendTick < 6) return res;
        }
        self->sendTick = NetTick();
        self->busy = 1;
        if (self->recvLen == 0) {
            InvalidDCache_7500(self->respBuf, self->respBuf + 0x7FF);
            self->recvLen = -1;
        }
        NetLib_resolveService_7500(PingRpc_responseService, 'ping', 'resp');
        NetLib_callService_7500(PingRpc_responseService, 1, self->iopref, 0, 0, 0, self->respBuf, 0x800,
                                PingRpc_completeResponse_7500, self);
    }
    return res;
}
#endif
