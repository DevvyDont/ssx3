#include "common.h"
#include "ealib/filesys.h"
#include "ealib/netgamelink.h"
#include "seg/dirtynet.h"
#include "libc.h"

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkCreate);
#ifdef SKIP_ASM
extern void *RpcAlloc_66F0(int) __asm__("RpcAlloc");
extern void NetLib_callService_66F0(int *, int, int, int, int, int, int, int, int, int) __asm__("NetLib_callService");
extern int NetLib_resolveService_66F0(int *, int, int) __asm__("NetLib_resolveService");
extern void NetLib_writeBackRange_66F0(void *, int) __asm__("NetLib_writeBackRange");

/**
 * Creates a DirtySock game link on the IOP and returns its EE-side block.
 *
 * Allocates @p n + 916 bytes with RpcAlloc and zeroes them: the 0x180-byte NetGameLinkRefT followed by three
 * 64-byte-aligned buffers, the receive buffer (@p n bytes; recvbuf, recvsize), the 336-byte status area (statbuf) and
 * a 4-byte word (sendreadpos) where the IOP reports its send-buffer read position. Sets statstate to -1 (no status
 * read yet) and the sendwindow to @p n, passes the three buffers to NetLib_writeBackRange, then sends 'gmlk'/'crea'
 * (NetLib_resolveService binds the request to that command, NetLib_callService sends it) with @p commRef, @p n and the address of
 * sendreadpos, waiting for the IOP's link reference, which lands in iopref. The channel (cDSockChannel) keeps the
 * block as mGameLink; @p owner is not sent.
 *
 * @param commRef  the connection (comm ref) from NetGameUtilComplete
 * @param owner  owner value (unused)
 * @param n  the receive buffer size in bytes (the channel passes 9084)
 * @return the link block
 */
// `buf` is advanced in place, so the statbuf store is not forwarded to the first call (it reloads the field).
NetGameLinkRefT *NetGameLinkCreate(int commRef, int owner, int n) {
    int msg[4];
    int size;
    int buf;
    NetGameLinkRefT *block;
    size = n + 916;
    block = RpcAlloc_66F0(size);
    memset(block, 0, size);
    /* PORT: the buffer addresses are aligned in int */
    buf = ((int)block + 0x1BF) & ~0x3F;
    block->recvbuf = (char *)buf;
    block->statstate = -1;
    block->recvsize = n;
    buf += n;
    buf += 0x3F;
    buf &= ~0x3F;
    block->sendwindow = n;
    block->statbuf = (char *)buf;
    buf += 399;
    buf &= ~0x3F;
    block->sendreadpos = (int *)buf;
    NetLib_writeBackRange_66F0(block->statbuf, 336);
    NetLib_writeBackRange_66F0(block->recvbuf, block->recvsize);
    NetLib_writeBackRange_66F0(block->sendreadpos, 4);
    NetLib_resolveService_66F0(msg, 'gmlk', 'crea');
    NetLib_callService_66F0(msg, 1, commRef, n, (int)&block->sendreadpos, 4, 0, 0, 1, (int)block);
    return block;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkDestroy);
#ifdef SKIP_ASM
extern void RpcFree(int *);
extern void NetLib_callService(int *, int, int, int, int, int, int, int, int, int);
extern void NetLib_resolveService(int *, int, int);

/**
 * Destroys a DirtySock game link (EE-side stub of the IOP call).
 *
 * Builds the 'gmlk'/'dest' request in NetGameLink_destroyService with NetLib_resolveService, sends it with NetLib_callService carrying the
 * link's IOP reference (*@p linkRef), then releases the EE-side ref with RpcFree.
 *
 * @param linkRef  the game link ref
 */
void NetGameLinkDestroy(int *linkRef) {
    NetLib_resolveService(NetGameLink_destroyService, 'gmlk', 'dest');
    NetLib_callService(NetGameLink_destroyService, 0, *linkRef, 0, 0, 0, 0, 0, 1, 0);
    RpcFree(linkRef);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLink_completeStatus);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* NetGameLinkRefT (ealib/netgamelink.h): its member names at these offsets. */
struct S_6878 { int iopref; int statstate; char pad[0x158 - 8]; int statbuf; };

/**
 * Completion routine of the asynchronous game-link status request (NetGameLinkStatus).
 *
 * Copies the 336-byte status the IOP wrote into the block's status area (+0x158, read through the uncached mirror
 * 0x20000000) to the block's +8 and clears the busy flag +4. The SIF reply dispatcher passes it the request key, its
 * argument, the reply words and the reply data; only the block (the last argument) is used.
 *
 * @param requestKey  the request key (unused)
 * @param requestFlags  the request flags (unused; as NetSession_onRecvDone's)
 * @param replyWord10  reply word +0x10 (unused)
 * @param result  the reply's result word (unused)
 * @param replyData  the reply data address (unused)
 * @param replyLen  the reply data length (unused)
 * @param replyWord8  reply word +0x8 (unused)
 * @param replyWordC  reply word +0xC (unused)
 * @return 0
 */
int NetGameLink_completeStatus(int requestKey, int requestFlags, int replyWord10, int result, int replyData, int replyLen,
        int replyWord8, int replyWordC, struct S_6878 *self) {
    char *src = (char *)((self->statbuf & 0x0FFFFFFF) | 0x20000000);
    __builtin_memcpy((char *)self + 8, src, 336);
    self->statstate = 0;
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkStatus);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/* NetGameLinkRefT (ealib/netgamelink.h): its member names at these offsets. */
typedef struct { int iopref; int statstate; char pad8[0x150]; int statbuf; } G_6958;
extern int NetLib_callService_6958(int *, int, int, int, int, int, int, int, void *, void *) __asm__("NetLib_callService");
extern int NetLib_resolveService_6958(int *, int, int) __asm__("NetLib_resolveService");
extern int NetGameLink_completeStatus_6958(int, int, int, int, int, int, int, int, G_6958 *) __asm__("NetGameLink_completeStatus");

/**
 * Returns the game link's latest status, starting a refresh when none is in flight.
 *
 * The status is the 336-byte copy at the block's +8. The busy flag +4 is -1 on a new link: then the first 'gmlk'/'stat'
 * request is sent and waited for (mode 1, completion 1) and copied in with NetGameLink_completeStatus at once. When it is 0 (idle),
 * it is set to 1 and an asynchronous request goes out (into NetGameLink_statusService) with NetGameLink_completeStatus as completion, which copies
 * the status and clears the flag; the caller gets the previous copy meanwhile.
 *
 * @return the link's status copy (block +8)
 */
char *NetGameLinkStatus(G_6958 *self) {
    int was = 0;
    if (self->statstate == -1) {
        self->statstate = 0;
        was = 1;
    }
    if (self->statstate == 0) {
        self->statstate = 1;
        NetLib_resolveService_6958(NetGameLink_statusService, 'gmlk', 'stat');
        if (was == 0) {
            NetLib_callService_6958(NetGameLink_statusService, 0, self->iopref, 0, 0, 0, self->statbuf, 336,
                                    NetGameLink_completeStatus_6958, self);
        } else {
            NetLib_callService_6958(
                    NetGameLink_statusService, 1, self->iopref, 0, 0, 0, self->statbuf, 336, (void *)1, 0);
            NetGameLink_completeStatus_6958(0, 0, 0, 0, 0, 0, 0, 0, self);
        }
    }
    return (char *)self + 8;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkPeek);
#ifdef SKIP_ASM
extern void func_0041605C_6A70(short *, int, int) __asm__("func_0041605C");

/**
 * Looks at the next packet in the game link's receive buffer without consuming it.
 *
 * When @p outPacket is not null: if the read position (readpos) is before the end of the received data (readend) it
 * copies the packet's 4-byte head from the uncached receive buffer (recvbuf) into the buffer *@p outPacket points to,
 * then the whole packet (its length is the head's first halfword) with func_0041605C; otherwise it sets *@p outPacket
 * to 0. NetGameLinkRecv uses it for single-packet reads.
 *
 * @param block  the link block
 * @param outPacket  points to the destination packet buffer pointer, or 0 to only ask for the count
 * @return the number of received bytes not yet read
 */
int NetGameLinkPeek(NetGameLinkRefT *block, short **outPacket) {
    if (outPacket != 0) {
        int readPos = block->readpos;
        if (readPos < block->readend) {
            // ORIGINAL-PTR: a hardware address: the IOP fills the receive buffer, so the EE reads it through the
            // uncached alias of its address ((address & 0x0FFFFFFF) | 0x20000000).
            *(NetGameLinkPacketHead *)*outPacket =
                *(NetGameLinkPacketHead *)((((int)block->recvbuf + readPos) & 0x0FFFFFFF) | 0x20000000);
            func_0041605C_6A70(*outPacket, (((int)block->recvbuf + block->readpos) & 0x0FFFFFFF) | 0x20000000,
                               **outPacket);
        } else {
            *outPacket = 0;
        }
    }
    return block->readend - block->readpos;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkRecv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int NetLib_resolveService_6B10(int *, int, int) __asm__("NetLib_resolveService");
extern int NetLib_callService_6B10(int *, int, int, int, int, int, int, int, int, int) __asm__("NetLib_callService");
extern void *func_0041605C_6B10(short *, int, int) __asm__("func_0041605C");

/**
 * Reads packets from the game link's receive buffer, asking the IOP for more once it is drained.
 *
 * When nothing is buffered (end +0x164 negative) it asks NetLib_checkSharedBlock whether the IOP filled the receive buffer
 * (+0x16C); a fill with a new id (compared with +0x15C) sets the read position +0x160 to 0x10 (past the fill header)
 * and the end to the fill length + 0x10. With data waiting, @p n of 1 copies one packet into @p out (NetGameLinkPeek) and
 * advances by its length; any other @p n copies all the waiting bytes when they fit in @p n (nothing otherwise). Once
 * the buffer is consumed it resets the positions (0, -1), stamps +0x170 with NetTick and sends 'gmlk'/'recv'
 * (into NetGameLink_recvService) for the next fill.
 *
 * @param out  the destination buffer
 * @param n  1 to read one packet, otherwise the buffer size in bytes
 * @return the number of bytes copied (0 when nothing was read)
 */
int NetGameLinkRecv(char *self, short *out, int n) {
    int loc;
    int ret = 0;
    int fillId;

    if (*(int *)(self + 0x164) < 0) {
        fillId = NetLib_checkSharedBlock(*(int *)(self + 0x16C), &loc);
        if (fillId >= 0) {
            if (fillId != *(int *)(self + 0x15C)) {
                *(int *)(self + 0x160) = 0x10;
                *(int *)(self + 0x15C) = fillId;
                *(int *)(self + 0x164) = loc + 0x10;
            }
        }
    }
    if (*(int *)(self + 0x160) < *(int *)(self + 0x164)) {
        if (n == 1) {
            NetGameLinkPeek((NetGameLinkRefT *)self, &out);
            ret = *out;
            *(int *)(self + 0x160) += ret;
        } else {
            int rem = *(int *)(self + 0x164) - *(int *)(self + 0x160);
            if (n >= rem) {
                ret = rem;
                func_0041605C_6B10(out, ((*(int *)(self + 0x16C) + *(int *)(self + 0x160)) & 0x0FFFFFFF) | 0x20000000, ret);
                *(int *)(self + 0x160) = *(int *)(self + 0x164);
            }
        }
    }
    if (*(int *)(self + 0x160) == *(int *)(self + 0x164)) {
        *(int *)(self + 0x160) = 0;
        *(int *)(self + 0x164) = -1;
        *(int *)(self + 0x170) = NetTick();
        NetLib_resolveService_6B10(NetGameLink_recvService, 'gmlk', 'recv');
        NetLib_callService_6B10(NetGameLink_recvService, 1, *(int *)self, *(int *)(self + 0x16C), 0, 0, 0, 0, 0, 0);
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkSend);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
typedef struct { char b[4]; } U4_6C80;
/* NetGameLinkRefT (ealib/netgamelink.h): its member names at these offsets. */
typedef struct { int id; char pad[0x170]; int sendwindow; int sendpos; unsigned int sendreadpos; } S_6C80;
extern int NetLib_callService_6C80(int *, int, int, int, char *, int, int, int, int, int) __asm__("NetLib_callService");
extern int NetLib_resolveService_6C80(int *, int, int) __asm__("NetLib_resolveService");

/**
 * Queues a packet on a game link's (@p self) IOP send buffer and tells the IOP side ("gmlk" "send") to send
 * it.
 *
 * A length of 1 means "work it out from the packet header" (rounded up to 4 bytes).
 *
 * @param msg  the packet (On Tour NetGamePacketT* pkt)
 * @param len  packet length in bytes, or 1
 * @return 1 when queued, 0 when the send buffer is full
 */
int NetGameLinkSend(S_6C80 *self, unsigned char *msg, int len) {
    U4_6C80 readPos;
    int w;
    if (len == 1) {
        len = (msg[3] + 0x17) & 0x7FFC;
        *(short *)msg = len;
    }
    readPos = *(U4_6C80 *)((self->sendreadpos & 0x0FFFFFFF) | 0x20000000);
    w = self->sendpos;
    if (self->sendwindow - (w - *(int *)&readPos) < len) return 0;
    self->sendpos = w + len;
    NetLib_resolveService_6C80(NetGameLink_sendService, 'gmlk', 'send');
    NetLib_callService_6C80(NetGameLink_sendService, 1, self->id, 0, (char *)msg, len, 0, 0, 0, 0);
    return 1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkControl);
#ifdef SKIP_ASM
extern int NetLib_callService_6D78(int *, int, int, int, int *, int, int, int, int, int *) __asm__("NetLib_callService");
extern void NetLib_resolveService_6D78(int *, int, int) __asm__("NetLib_resolveService");

/**
 * Sends a control request to the game link on the IOP and returns its answer.
 *
 * Sends 'gmlk'/'ctrl' (into NetGameLink_controlService) with the link's IOP reference (*@p link), @p selector and the 4 bytes of @p value, and waits
 * for the result. Nothing in the build calls it.
 *
 * @param link  the link block (its +0 is the IOP reference)
 * @param selector  the control selector
 * @param value  the value
 * @return the IOP's result
 */
int NetGameLinkControl(int *link, int selector, int value) {
    int out;

    NetLib_resolveService_6D78(NetGameLink_controlService, 'gmlk', 'ctrl');
    NetLib_callService_6D78(NetGameLink_controlService, 1, *link, selector, &value, 4, 0, 0, 1, &out);
    return out;
}
#endif
