#ifndef DIRTYSOCK_NETLIB_H
#define DIRTYSOCK_NETLIB_H

// How DirtySock's EE side calls its other half on the IOP: a service is a pair of four-letter names, its library and
// the function. The requests go through a queue in dirtysock/dirtylib.

// mode of NetLib_callService.
enum {
    kNETLIB_SEND = 1,               // wake the IOP now
    kNETLIB_GATHER = 2,             // send is a list of NetLibPieceT
    kNETLIB_RECV = 4,               // clear the cache of the buffer the IOP writes
    kNETLIB_SENDRECV = kNETLIB_SEND | kNETLIB_RECV
};

#ifndef __cplusplus
typedef struct NetLibPieceT NetLibPieceT;
#endif

// A piece of what kNETLIB_GATHER sends; one with len 0 ends the list.
struct NetLibPieceT {
    int len;
    const void* data;
};

#ifdef __cplusplus
extern "C" {
#endif
int NetTick(void);                                                  // ms since the queue was started
int NetLib_getTick(void);                                           // the same
int NetLib_checkSharedBlock(unsigned int blockAddr, int* size);     // is there something new for us in it: its number
int NetLib_resolveService(int* service, int library, int function);
// ref: the object on the IOP. sendSize -1: a text. complete: 1 to wait for the answer (result: where its word goes, or
// 0), or a routine to be called with it (result: its last argument), or 0. Returns the request's number, -1: refused.
int NetLib_callService(int* service, int mode, int ref, int arg, const void* send, int sendSize, void* receive,
                       int receiveSize, void* complete, void* result);
void NetLib_writeBackRange(void* data, int size);
int NetLib_startQueue(int arg);                                     // arg is not used
int NetLib_stopQueue(void);
int NetLib_isQueueStarted(void);
int NetLib_fetchServiceDirectory(void);
int NetLib_completeReplies(void);                                   // how many answers there were
#ifdef __cplusplus
}
#else
void* RpcAlloc(int size);
void RpcFree(void* block);
#endif

#define NETLIB_WAIT ((void*)1)

// The IOP writes into main memory behind the cache's back: what it has written is read through the uncached mirror.
#define NETLIB_UNCACHED(address) ((void*)(((int)(address) & 0x0FFFFFFF) | 0x20000000))

#endif // DIRTYSOCK_NETLIB_H
