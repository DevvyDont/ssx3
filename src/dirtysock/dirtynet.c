#include "common.h"
#include "seg/dirtynet.h"
#include "libc.h"

//100%
INCLUDE_ASM("dirtysock/dirtynet", _SocketLookupDone);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int NetLib_resolveService(char *, int, int);
extern int f4C68g(char *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
/**
 * Polls a host-name lookup made by DirtyNet_startHostLookup (its "done" function, slot +0x8).
 *
 * Asks the IOP 'name'/'done' for the lookup id at +0x58 and waits for the answer into +0x0; when that is positive
 * (resolved) it also fetches 'name'/'addr' into +0x4.
 *
 * @return 0 while pending, positive when resolved, negative on failure
 */
int _SocketLookupDone(int *self) {
    int id = self[88 / 4];
    NetLib_resolveService(DirtyNet_lookupDoneService, 'name', 'done');
    f4C68g(DirtyNet_lookupDoneService, 1, id, 0, 0, 0, 0, 0, 1, self);
    if (self[0] > 0) {
        NetLib_resolveService(DirtyNet_lookupDoneService, 'name', 'addr');
        f4C68g(DirtyNet_lookupDoneService, 1, id, 0, 0, 0, 0, 0, 1, self + 1);
    }
    return self[0];
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtynet", _SocketLookupFree);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void RpcFree(void *);
/**
 * Frees a host-name lookup made by DirtyNet_startHostLookup (its "free" function, slot +0xC).
 *
 * Sends 'name'/'free' for the lookup id at +0x58 without waiting, then frees the object with RpcFree.
 */
void _SocketLookupFree(int *self) {
    int lookupId = self[88 / 4];
    NetLib_resolveService(DirtyNet_lookupFreeService, 'name', 'free');
    NetLib_callService(DirtyNet_lookupFreeService, 1, lookupId, 0, 0, 0, 0, 0, 0, 0);
    RpcFree(self);
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtynet", DirtyNet_startHostLookup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void *RpcAlloc(int);
extern int f4C68k(char *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
int *f39C8impl(int a, int b) __asm__("DirtyNet_startHostLookup");
/**
 * Starts an asynchronous host-name lookup on the IOP and returns its lookup object.
 *
 * Allocates a zeroed 92-byte object with RpcAlloc, installs _SocketLookupDone as its done function (+0x8) and _SocketLookupFree
 * as its free function (+0xC), and sends 'name'/'look' with the host name and the timeout, waiting for the IOP's lookup
 * id into +0x58. The caller polls the done function until it is nonzero, then reads the address at +0x4 and calls the
 * free function.
 *
 * @param hostName  host name text
 * @param timeout  timeout (passed through to the IOP)
 * @return the lookup object, or 0 when the allocation fails
 */
int *f39C8impl(int hostName, int timeout) {
    int word;
    int *lookup = RpcAlloc(92);
    if (lookup) {
        memset(lookup, 0, 92);
        word = (int)_SocketLookupDone;
        lookup[3] = (int)_SocketLookupFree;
        lookup[2] = word;
        NetLib_resolveService(DirtyNet_lookupService, 'name', 'look');
        word = 1;
        f4C68k(DirtyNet_lookupService, word, 0, timeout, hostName, -word, 0, 0, word, lookup + 88 / 4);
    }
    return lookup;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtynet", SocketLookup);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern HostentT *DirtyNet_startHostLookup(void *hostName, int timeout);
/**
 * Starts a host-name lookup: forwards both arguments to DirtyNet_startHostLookup and returns its lookup object.
 *
 * Used by BuddyApi's connect (BuddyApi_connect) and by LobbyMan; both poll the object's done function (slot +0x8) and free
 * it through slot +0xC.
 *
 * @param hostName  host name text
 * @param timeoutMs  timeout
 * @return the lookup object, or 0
 */
HostentT *SocketLookup(void* hostName, int timeoutMs) { return DirtyNet_startHostLookup(hostName, timeoutMs); }
#endif

//100%
INCLUDE_ASM("dirtysock/dirtynet", DirtyNet_lookupHostBlocking);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Resolves a host name synchronously: starts a lookup (DirtyNet_startHostLookup), spins on its done function until it
 * is nonzero, frees it and returns the address.
 *
 * Nothing in retail calls it.
 *
 * @param hostName  host name text
 * @param timeout  timeout
 * @return the resolved address, or 0 when the lookup could not be started (also 0 when the lookup failed)
 */
int DirtyNet_lookupHostBlocking(void *hostName, int timeout) {
    HostentT *hostLookup;
    int resolvedAddr = 0;
    hostLookup = DirtyNet_startHostLookup(hostName, timeout);
    if (hostLookup) {
        while (hostLookup->Done(hostLookup) == 0)
            ;
        resolvedAddr = hostLookup->addr;
        hostLookup->Free(hostLookup);
    }
    return resolvedAddr;
}
#endif
