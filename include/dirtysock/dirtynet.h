#ifndef DIRTYSOCK_DIRTYNET_H
#define DIRTYSOCK_DIRTYNET_H

// DirtySock's addresses, and its lookups of a host's name, which the IOP does (its 'name' service).

#include "layout.h"

#ifndef __cplusplus
typedef struct HostentT HostentT;
#endif

// A lookup under way: poll Done until it is not 0, read addr, then call Free. The names are EA's, from SSX On Tour's
// debug information.
struct HostentT {
    int done;                           // 0x00 above 0: found, below 0: failed
    unsigned int addr;                  // 0x04
    int (*Done)(struct HostentT* host); // 0x08
    void (*Free)(struct HostentT* host);// 0x0C
    char unk_10[0x48];                  // 0x10 On Tour's PSP version keeps the name and its thread here
    int iopRef;                         // 0x58 the IOP's side (name ours)
};

CHECK_OFFSET(HostentT, iopRef, 0x58);
CHECK_SIZE(HostentT, 0x5C);

#ifdef __cplusplus
extern "C" {
#endif
extern int DirtyNet_lookupService[];
extern int DirtyNet_lookupDoneService[];
extern int DirtyNet_lookupFreeService[];

struct HostentT* SocketLookup(const char* name, int timeout);       // ms
struct HostentT* DirtyNet_startHostLookup(const char* name, int timeout);
int DirtyNet_lookupHostBlocking(const char* name, int timeout);     // the address, 0 when there is none
int _SocketLookupDone(struct HostentT* host);
void _SocketLookupFree(struct HostentT* host);
#ifdef __cplusplus
}
#else

// An IPv4 address: the port in sa_data[0..1] and the address in sa_data[2..5], high byte first.
struct sockaddr {
    unsigned short sa_family;
    unsigned char sa_data[14];
};

// The same as BSD spells it.
struct sockaddr_in {
    unsigned short sin_family;
    unsigned short sin_port;
    int sin_addr;
    int sin_zero[2];
};

#define AF_INET 2

#define SockaddrInGetPort(addr) (((addr)->sa_data[0] << 8) | (addr)->sa_data[1])
#define SockaddrInGetAddr(addr) \
    (((((addr)->sa_data[2] << 8 | (addr)->sa_data[3]) << 8 | (addr)->sa_data[4]) << 8) | (addr)->sa_data[5])
#endif

#endif // DIRTYSOCK_DIRTYNET_H
