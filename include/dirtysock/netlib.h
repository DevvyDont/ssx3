#ifndef DIRTYSOCK_NETLIB_H
#define DIRTYSOCK_NETLIB_H

// How DirtySock's EE side calls its other half on the IOP: a service is a pair of four-letter names, its library and
// the function. For C only: dirtysock/dirtylib defines these.

// mode of NetLib_callService.
enum { kNETLIB_SEND = 1, kNETLIB_SENDRECV = 5 };

int NetLib_checkSharedBlock(unsigned int blockAddr, int* size);     // is there something new for us in it: its number
int NetLib_resolveService(int* service, int library, int function);
// ref: the object on the IOP. sendSize -1: a string. complete: 1 to wait for the answer (result: where its word goes,
// or
// 0), or a routine to be called with it (result: its last argument), or 0.
int NetLib_callService(int* service, int mode, int ref, int arg, const void* send, int sendSize, void* receive,
                       int receiveSize, void* complete, void* result);
void NetLib_writeBackRange(void* data, int size);
void* RpcAlloc(int size);
void RpcFree(void* block);

#define NETLIB_WAIT ((void*)1)

// The IOP writes into main memory behind the cache's back: what it has written is read through the uncached mirror.
#define NETLIB_UNCACHED(address) ((void*)(((int)(address) & 0x0FFFFFFF) | 0x20000000))

#endif // DIRTYSOCK_NETLIB_H
