#include "common.h"
#include "ealib/netgamelink.h"
#include "dirtysock/netlib.h"
#include "seg/dirtynet.h"
#include "ealib/ealib.h"
#include "libc.h"

// DirtySock's NetGameLink, the EE's side (ealib/netgamelink.h). Several functions were matched in peak3project's
// (github.com/peak3project/ssx3) and candidtheartist's (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkCreate);
#ifdef SKIP_ASM
#define ALIGN64(address) (((address) + 0x3F) & ~0x3F)

// comm: from NetGameUtilComplete. size: of the buffers on both sides.
NetGameLinkRefT *NetGameLinkCreate(void *comm, int owner, int size) {
    int call[4];
    int blockSize;
    int buffer;
    NetGameLinkRefT *link;

    blockSize = size + sizeof(NetGameLinkRefT) + sizeof(NetGameLinkStatT) + sizeof(int) + 3 * 0x40;
    link = RpcAlloc(blockSize);
    memset(link, 0, blockSize);
    buffer = ALIGN64((int)(link + 1));
    link->recvbuf = (char *)buffer;
    link->statstate = -1;
    link->recvsize = size;
    buffer += size;
    buffer += 0x3F;
    buffer &= ~0x3F;
    link->sendwindow = size;
    link->statbuf = (NetGameLinkStatT *)buffer;
    buffer += sizeof(NetGameLinkStatT) + 0x3F;
    buffer &= ~0x3F;
    link->sendreadpos = (int *)buffer;
    NetLib_writeBackRange(link->statbuf, sizeof(NetGameLinkStatT));
    NetLib_writeBackRange(link->recvbuf, link->recvsize);
    NetLib_writeBackRange(link->sendreadpos, sizeof(int));
    NetLib_resolveService(call, 'gmlk', 'crea');
    NetLib_callService(call, kNETLIB_SEND, (int)comm, size, &link->sendreadpos, 4, 0, 0, NETLIB_WAIT, link);
    return link;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkDestroy);
#ifdef SKIP_ASM
void NetGameLinkDestroy(NetGameLinkRefT *link) {
    NetLib_resolveService(NetGameLink_destroyService, 'gmlk', 'dest');
    NetLib_callService(NetGameLink_destroyService, 0, link->iopref, 0, 0, 0, 0, 0, NETLIB_WAIT, 0);
    RpcFree(link);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLink_completeStatus);
#ifdef SKIP_ASM
// The IOP has written the status.
int NetGameLink_completeStatus(int key, int flags, int word10, int result, int data, int size, int word8, int wordC,
                               NetGameLinkRefT *link) {
    NetGameLinkStatT *status = NETLIB_UNCACHED(link->statbuf);

    link->stat = *status;
    link->statstate = 0;
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkStatus);
#ifdef SKIP_ASM
// Returns the last status there is and asks the IOP for the next; the first time it waits for it.
NetGameLinkStatT *NetGameLinkStatus(NetGameLinkRefT *link) {
    int first = 0;

    if (link->statstate == -1) {
        link->statstate = 0;
        first = 1;
    }
    if (link->statstate == 0) {
        link->statstate = 1;
        NetLib_resolveService(NetGameLink_statusService, 'gmlk', 'stat');
        if (first == 0) {
            NetLib_callService(NetGameLink_statusService, 0, link->iopref, 0, 0, 0, link->statbuf,
                               sizeof(NetGameLinkStatT), NetGameLink_completeStatus, link);
        } else {
            NetLib_callService(NetGameLink_statusService, kNETLIB_SEND, link->iopref, 0, 0, 0, link->statbuf,
                               sizeof(NetGameLinkStatT), NETLIB_WAIT, 0);
            NetGameLink_completeStatus(0, 0, 0, 0, 0, 0, 0, 0, link);
        }
    }
    return &link->stat;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkPeek);
#ifdef SKIP_ASM
// Copies the next packet to *packet, which becomes 0 when there is none, and returns the bytes that are waiting.
int NetGameLinkPeek(NetGameLinkRefT *link, short **packet) {
    if (packet != 0) {
        if (link->readpos < link->readend) {
            *(NetGameLinkPacketHead *)*packet =
                *(NetGameLinkPacketHead *)NETLIB_UNCACHED(link->recvbuf + link->readpos);
            func_0041605C(*packet, NETLIB_UNCACHED(link->recvbuf + link->readpos), **packet);       // memcpy
        } else {
            *packet = 0;
        }
    }
    return link->readend - link->readpos;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkRecv);
#ifdef SKIP_ASM
// Reads one packet (size 1) or all that have come, if they fit, and returns the bytes. When the buffer is empty the IOP
// is asked to fill it.
int NetGameLinkRecv(NetGameLinkRefT *link, short *packet, int size) {
    int fillSize;
    int read = 0;
    int fill;

    if (link->readend < 0) {
        fill = NetLib_checkSharedBlock((unsigned int)link->recvbuf, &fillSize);
        if (fill >= 0) {
            if (fill != link->fillid) {
                link->readpos = 0x10;           // behind the fill's head
                link->fillid = fill;
                link->readend = fillSize + 0x10;
            }
        }
    }
    if (link->readpos < link->readend) {
        if (size == 1) {
            NetGameLinkPeek(link, &packet);
            read = *packet;
            link->readpos += read;
        } else {
            int waiting = link->readend - link->readpos;
            if (size >= waiting) {
                read = waiting;
                func_0041605C(packet, NETLIB_UNCACHED(link->recvbuf + link->readpos), read);        // memcpy
                link->readpos = link->readend;
            }
        }
    }
    if (link->readpos == link->readend) {
        link->readpos = 0;
        link->readend = -1;
        link->recvtick = NetTick();
        NetLib_resolveService(NetGameLink_recvService, 'gmlk', 'recv');
        NetLib_callService(NetGameLink_recvService, kNETLIB_SEND, link->iopref, (int)link->recvbuf, 0, 0, 0, 0, 0, 0);
    }
    return read;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkSend);
#ifdef SKIP_ASM
// Sends a packet; size 1: as its head says (the body's length is its byte 3). 0: the IOP's buffer is full.
int NetGameLinkSend(NetGameLinkRefT *link, void *packet, int size) {
    unsigned char *head = packet;
    NetGameLinkWord readpos;
    int sendpos;

    if (size == 1) {
        size = (head[3] + 0x17) & 0x7FFC;
        *(short *)head = size;
    }
    readpos = *(NetGameLinkWord *)NETLIB_UNCACHED(link->sendreadpos);
    sendpos = link->sendpos;
    if (link->sendwindow - (sendpos - *(int *)&readpos) < size) {
        return 0;
    }
    link->sendpos = sendpos + size;
    NetLib_resolveService(NetGameLink_sendService, 'gmlk', 'send');
    NetLib_callService(NetGameLink_sendService, kNETLIB_SEND, link->iopref, 0, head, size, 0, 0, 0, 0);
    return 1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgamelink", NetGameLinkControl);
#ifdef SKIP_ASM
// Nothing calls it.
int NetGameLinkControl(NetGameLinkRefT *link, int which, int value) {
    int result;

    NetLib_resolveService(NetGameLink_controlService, 'gmlk', 'ctrl');
    NetLib_callService(NetGameLink_controlService, kNETLIB_SEND, link->iopref, which, &value, 4, 0, 0, NETLIB_WAIT,
                       &result);
    return result;
}
#endif
