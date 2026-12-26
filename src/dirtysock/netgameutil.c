#include "common.h"
#include "ealib/netgamelink.h"
#include "dirtysock/netlib.h"
#include "libc.h"

// DirtySock's NetGameUtil: finds the other side of a game and connects to it. The work is done on the IOP ('gmut'); a
// NetGameUtilRefT* is the IOP's own.

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilCreate);
#ifdef SKIP_ASM
struct NetGameUtilRefT *NetGameUtilCreate(void) {
    int call[4];
    struct NetGameUtilRefT *result;

    NetLib_resolveService(call, 'gmut', 'crea');
    NetLib_callService(call, kNETLIB_SEND, 0, 0, 0, 0, 0, 0, NETLIB_WAIT, &result);
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilDestroy);
#ifdef SKIP_ASM
void NetGameUtilDestroy(struct NetGameUtilRefT *util) {
    int call[4];

    NetLib_resolveService(call, 'gmut', 'dest');
    NetLib_callService(call, kNETLIB_SEND, (int)util, 0, 0, 0, 0, 0, NETLIB_WAIT, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilReset);
#ifdef SKIP_ASM
// Nothing calls it.
void NetGameUtilReset(struct NetGameUtilRefT *util) {
    int call[4];

    NetLib_resolveService(call, 'gmut', 'rset');
    NetLib_callService(call, kNETLIB_SEND, (int)util, 0, 0, 0, 0, 0, NETLIB_WAIT, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilConnect);
#ifdef SKIP_ASM
// address: "host:port:port".
int NetGameUtilConnect(struct NetGameUtilRefT *util, int mode, char *address) {
    int call[4];
    int result;

    NetLib_resolveService(call, 'gmut', 'conn');
    NetLib_callService(call, kNETLIB_SEND, (int)util, mode, address, -1, 0, 0, NETLIB_WAIT, &result);
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilComplete);
#ifdef SKIP_ASM
// Returns the connection, for NetGameLinkCreate, or 0 while there is none yet.
void *NetGameUtilComplete(struct NetGameUtilRefT *util) {
    struct { int call[4]; void *comm; } request;

    NetLib_resolveService(request.call, 'gmut', 'comp');
    NetLib_callService(request.call, kNETLIB_SEND, (int)util, 0, 0, 0, 0, 0, NETLIB_WAIT, &request.comm);
    return request.comm;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtil_queryStatus);
#ifdef SKIP_ASM
// Nothing calls it, nor the one below.
int NetGameUtil_queryStatus(struct NetGameUtilRefT *util, int which) {
    int call[4];
    int result;

    NetLib_resolveService(call, 'gmut', 'stat');
    NetLib_callService(call, kNETLIB_SEND, (int)util, which, 0, 0, 0, 0, NETLIB_WAIT, &result);
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtil_postStatus);
#ifdef SKIP_ASM
void NetGameUtil_postStatus(struct NetGameUtilRefT *util) {
    int call[4];

    NetLib_resolveService(call, 'gmut', 'stat');
    NetLib_callService(call, kNETLIB_SEND, (int)util, 0, 0, 0, 0, 0, NETLIB_WAIT, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtil_advertise);
#ifdef SKIP_ASM
// Tells the local network that name is here.
void NetGameUtil_advertise(struct NetGameUtilRefT *util, const char *kind, const char *name) {
    char advert[256];
    int call[4];

    sprintf(advert, "%s\t%s", kind, name);
    NetLib_resolveService(call, 'gmut', 'advt');
    NetLib_callService(call, kNETLIB_SEND, (int)util, 0, advert, -1, 0, 0, NETLIB_WAIT, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilWithdraw);
#ifdef SKIP_ASM
// Nothing calls it.
void NetGameUtilWithdraw(struct NetGameUtilRefT *util) {
    int call[4];

    NetLib_resolveService(call, 'gmut', 'with');
    NetLib_callService(call, kNETLIB_SEND, (int)util, 0, 0, 0, 0, 0, NETLIB_WAIT, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtil_locate);
#ifdef SKIP_ASM
// The address of who advertises this name, 0 if nobody does. The kind is not looked at.
int NetGameUtil_locate(struct NetGameUtilRefT *util, const char *kind, const char *name) {
    int call[4];
    int result;

    if (name == 0) {
        name = "";
    }
    NetLib_resolveService(call, 'gmut', 'loca');
    NetLib_callService(call, kNETLIB_SEND, (int)util, 0, name, -1, 0, 0, NETLIB_WAIT, &result);
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilQuery);
#ifdef SKIP_ASM
// Returns how many adverts there are. Nothing calls it.
int NetGameUtilQuery(struct NetGameUtilRefT *util, const char *kind, char *adverts, int size) {
    int call[4];
    int result;

    if (kind == 0) {
        kind = "";
    }
    NetLib_resolveService(call, 'gmut', 'quer');
    NetLib_callService(call, kNETLIB_SENDRECV, (int)util, 0, kind, -1, adverts, size, NETLIB_WAIT, &result);
    return result;
}
#endif
