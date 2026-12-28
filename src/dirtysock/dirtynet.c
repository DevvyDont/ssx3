#include "common.h"
#include "dirtysock/dirtynet.h"
#include "dirtysock/netlib.h"
#include "libc.h"

// DirtySock's lookups of a host's name (dirtysock/dirtynet.h). These functions were matched in peak3project's fork
// (github.com/peak3project/ssx3).

//100%
INCLUDE_ASM("dirtysock/dirtynet", _SocketLookupDone);
#ifdef SKIP_ASM
int _SocketLookupDone(HostentT* host) {
    int ref = host->iopRef;

    NetLib_resolveService(DirtyNet_lookupDoneService, 'name', 'done');
    NetLib_callService(DirtyNet_lookupDoneService, kNETLIB_SEND, ref, 0, 0, 0, 0, 0, NETLIB_WAIT, &host->done);
    if (host->done > 0) {
        NetLib_resolveService(DirtyNet_lookupDoneService, 'name', 'addr');
        NetLib_callService(DirtyNet_lookupDoneService, kNETLIB_SEND, ref, 0, 0, 0, 0, 0, NETLIB_WAIT, &host->addr);
    }
    return host->done;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtynet", _SocketLookupFree);
#ifdef SKIP_ASM
void _SocketLookupFree(HostentT* host) {
    int ref = host->iopRef;

    NetLib_resolveService(DirtyNet_lookupFreeService, 'name', 'free');
    NetLib_callService(DirtyNet_lookupFreeService, kNETLIB_SEND, ref, 0, 0, 0, 0, 0, 0, 0);
    RpcFree(host);
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtynet", DirtyNet_startHostLookup);
#ifdef SKIP_ASM
HostentT* DirtyNet_startHostLookup(const char* name, int timeout) {
    HostentT* host = RpcAlloc(sizeof(HostentT));

    if (host) {
        memset(host, 0, sizeof(HostentT));
        host->Done = _SocketLookupDone;
        host->Free = _SocketLookupFree;
        NetLib_resolveService(DirtyNet_lookupService, 'name', 'look');
        NetLib_callService(DirtyNet_lookupService, kNETLIB_SEND, 0, timeout, name, -1, 0, 0, NETLIB_WAIT,
                           &host->iopRef);
    }
    return host;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtynet", SocketLookup);
#ifdef SKIP_ASM
HostentT* SocketLookup(const char* name, int timeout) {
    return DirtyNet_startHostLookup(name, timeout);
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtynet", DirtyNet_lookupHostBlocking);
#ifdef SKIP_ASM
int DirtyNet_lookupHostBlocking(const char* name, int timeout) {
    HostentT* host;
    int addr = 0;

    host = DirtyNet_startHostLookup(name, timeout);
    if (host) {
        while (host->Done(host) == 0) {
        }
        addr = host->addr;
        host->Free(host);
    }
    return addr;
}
#endif
