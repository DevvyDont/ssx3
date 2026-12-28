#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "dirtysock/netlib.h"
#include "libc.h"
#include "sce/eekernel.h"
#include "sce/sifdev.h"

// DirtySock's queue of requests to its other half on the IOP (dirtysock/netlib.h). Most of these functions were matched
// in peak3project's fork (github.com/peak3project/ssx3).
//
// The queue is a block of main memory with a copy on the IOP. A request goes there by DMA, and the IOP writes its
// answer into the answer of the same place by DMA; an answer is there when it has the request's key.

// PORT: PS2-only COP0 (the Count register, the interrupts) and the memory barrier.
#if EE_INLINE_ASM
#define READ_COUNT(v) __asm__ volatile("mfc0 %0, $9" : "=r"(v))
#define ENABLE_INTERRUPTS() __asm__ volatile("ei")
#define SYNC_MEMORY() __asm__ volatile("sync")
#else
#define READ_COUNT(v) ((v) = PlatCycleCount())
#define ENABLE_INTERRUPTS() PlatEnableInterrupts()
#define SYNC_MEMORY() PlatSyncMemory()
#endif /* EE_INLINE_ASM */

#define QUEUE_REQUESTS 16
#define QUEUE_SERVICES 128
#define QUEUE_PAYLOAD 0x4000

#define PAYLOAD_ALIGN(size) (((size) + 0x3F) & ~0x3F)      // a DMA moves 64 bytes at least

#define CYCLES_PER_MS 0x48000

enum { INTC_VBLANK_S = 2 };     // Sony's name

// How the IOP's addresses are written for itself, past its cache.
#define IOP_UNCACHED(address) (((address) & 0x0FFFFFFF) | 0xA0000000)

// (names ours)
typedef struct NetLibServiceT {
    int index;                      // its place in the directory
    int library;                    // the two names
    int function;
    int id;                         // what the IOP knows it by; 0: there is no such service
} NetLibServiceT;

typedef struct NetLibRequestT {
    int payloadAddr;                // 0x00 on the IOP
    int payloadSize;                // 0x04
    int receiveAddr;                // 0x08 here
    int receiveSize;                // 0x0C
    int ref;                        // 0x10
    int arg;                        // 0x14
    int service;                    // 0x18
    int key;                        // 0x1C
} NetLibRequestT;

typedef struct NetLibAnswerT {
    int unk_00[2];
    int receiveAddr;                // 0x08 the request's, it seems
    int receiveSize;                // 0x0C how much has come
    int ref;                        // 0x10 the request's, it seems
    int result;                     // 0x14
    int unk_18;
    int key;                        // 0x1C
} NetLibAnswerT;

typedef int (*NetLibDoneT)(int key, int mode, int ref, int result, void* payload, int payloadSize, int receiveAddr,
                           int receiveSize, void* context);

// What happens when the answer comes.
typedef struct NetLibCompletionT {
    NetLibDoneT done;               // 0, NETLIB_WAIT or a routine
    int* result;                    // the routine's context
    int mode;
    int thread;                     // the one that asked, to wake with NETLIB_WAIT
} NetLibCompletionT;

struct NetLibQueueT {
    NetLibServiceT services[QUEUE_SERVICES];            // 0x0000 what the IOP offers
    NetLibRequestT requests[QUEUE_REQUESTS];            // 0x0800
    NetLibAnswerT answers[QUEUE_REQUESTS];              // 0x0A00
    char payload[QUEUE_PAYLOAD];                        // 0x0C00 what the requests send, a ring
    int dmaIds[QUEUE_REQUESTS];                         // 0x4C00
    NetLibCompletionT completions[QUEUE_REQUESTS];      // 0x4C40
    char unk_4D40[0x40];
    int unk_4D80;
    int keyLimit;                   // 0x4D84
    // The same blocks, uncached, and where they are on the IOP.
    NetLibServiceT* pServices;      // 0x4D88
    NetLibServiceT* pServicesEnd;
    int iopServices;                // 0x4D90
    NetLibRequestT* pRequests;      // 0x4D94
    NetLibRequestT* pRequestsEnd;
    int iopRequests;                // 0x4D9C
    NetLibAnswerT* pAnswers;        // 0x4DA0
    NetLibAnswerT* pAnswersEnd;
    int iopAnswers;                 // 0x4DA8
    char* pPayload;                 // 0x4DAC
    char* pPayloadEnd;
    int iopPayload;                 // 0x4DB4
    int* pDmaIds;                   // 0x4DB8
    int* pDmaIdsEnd;
    int iopBase;                    // 0x4DC0
    NetLibCompletionT* pCompletions;// 0x4DC4
    char* pUnk_4D40;                // 0x4DC8
    int nextKey;                    // 0x4DCC
    int head;                       // 0x4DD0 the next request's place
    int tail;                       // 0x4DD4 the oldest one that waits
    int size;                       // 0x4DD8 how many places there are
    int payloadHead;                // 0x4DDC
    int payloadTail;                // 0x4DE0
    int payloadSize;                // 0x4DE4
    int thread;                     // 0x4DE8 takes the answers
    int sendAlarm;                  // 0x4DEC the alarms that wake it, -1: not set
    int pollAlarm;                  // 0x4DF0
    int intcHandler;                // 0x4DF4
    volatile unsigned int lastCount;// 0x4DF8 the clock: Count, and the cycles up to then
    int unk_4DFC;
    volatile ulong cycles;          // 0x4E00
    int sema;                       // 0x4E08
};

// What the IOP gets to know of the queue.
typedef struct NetLibHeaderT {
    int unk_00;
    int keyLimit;
    int iopServices;
    int iopServicesEnd;
    int services;
    int iopRequests;
    int iopRequestsEnd;
    int requests;
    int iopAnswers;
    int iopAnswersEnd;
    int answers;
    int iopPayload;
    int iopPayloadEnd;
    int payload;
    int iopDmaIds;
    int iopDmaIdsEnd;
} NetLibHeaderT;

extern struct NetLibQueueT NetLib_queue;
extern struct sceSifCmdHdr NetLib_noWaitCmdPacket;
extern struct sceSifCmdHdr NetLib_addressCmdPacket;
extern char NetLib_queueThreadStack[];
extern int NetLib_queueStartedFlag;
// What the threads wait for, for a debugger: nothing reads these.
extern volatile int NetLib_queueSleepingFlag;
extern volatile int NetLib_queueSemaWaitCode;
extern volatile int NetLib_replyWaitCode;
extern int _gp;                     // the linker script's

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_getTick);
#ifdef SKIP_ASM
int NetLib_getTick(void) {
    return NetTick();
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetCompare);
#ifdef SKIP_ASM
// Compares n bytes, or for n below 0 up to the end of the text lhs.
int NetCompare(unsigned char* lhs, unsigned char* rhs, int n) {
    int diff;

    if (n < 0) {
        while (*lhs) {
            if (*lhs != *rhs) return *lhs - *rhs;
            lhs++;
            rhs++;
        }
        return 0;
    }
    while (n > 0) {
        diff = *lhs++ - *rhs;
        if (diff) return diff;
        n--;
        rhs++;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetPrintfCode);
#ifdef SKIP_ASM
// The debug version prints.
int NetPrintfCode(const char* format, ...) {
    return 1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_onCountInterrupt);
#ifdef SKIP_ASM
// FAKEMATCH: the Count read is wrapped in `do { ... } while (0)`; its loop notes make sched1 treat the next insn as a
// barrier, so the volatile `cycles` load issues before `count - last` as in retail; plain form 84.62%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
int NetLib_onCountInterrupt(int cause, void* arg) {
    struct NetLibQueueT* queue = arg;
    unsigned int count;
    unsigned int last = queue->lastCount;
    ulong cycles;

    do {
        READ_COUNT(count);
    } while (0);
    cycles = queue->cycles;
    queue->cycles = cycles + (unsigned int)(count - last);
    queue->lastCount = count;
    SYNC_MEMORY();
    ENABLE_INTERRUPTS();
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_onPollAlarm);
#ifdef SKIP_ASM
// Wakes the thread when an answer is there, and comes back while requests wait.
void NetLib_onPollAlarm(int alarm, int time, struct NetLibQueueT* queue) {
    if (alarm == queue->sendAlarm) queue->sendAlarm = -1;
    if (alarm == queue->pollAlarm) queue->pollAlarm = -1;
    if (queue->tail != queue->head) {
        if (queue->pAnswers[queue->tail].key == queue->pRequests[queue->tail].key) iWakeupThread(queue->thread);
        if (queue->sendAlarm < 0 && queue->pollAlarm < 0) {
            queue->pollAlarm = iSetAlarm(16, (int (*)(int, int, int*))NetLib_onPollAlarm, (int*)queue);
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_queueThread);
#ifdef SKIP_ASM
void NetLib_queueThread(void) {
    while (1) {
        NetLib_completeReplies();
        NetLib_queueSleepingFlag = 1;
        SleepThread();
        NetLib_queueSleepingFlag = 0;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_queueRequest);
#ifdef SKIP_ASM
// Copies what the request sends into the queue, starts the DMA and, with NETLIB_WAIT, sleeps until the answer is there.
// arg comes a second time from NetLib_callService.
int NetLib_queueRequest(NetLibServiceT* service, int mode, int ref, int arg, const void* send, int sendSize,
                        int receive, int receiveSize, NetLibDoneT done, int* result, int sameArg) {
    struct NetLibQueueT* queue = &NetLib_queue;
    struct sceSifDmaData dma[2];
    const NetLibPieceT* pieces;
    int i;
    int offset;
    int room;
    int key;
    int tick;
    int wake;
    int writeBack;
    int dmaSize;

    if (service == 0 || service->id == 0) return -1;
    receiveSize &= 0xFFFFFFF0;
    if (receive & 0xF) return -1;
    if (sendSize < 0) sendSize = strlen(send) + 1;
    pieces = (mode & kNETLIB_GATHER) ? send : 0;
    if (pieces != 0) {
        sendSize = 0;
        for (i = 0; pieces[i].len > 0; i++) sendSize += pieces[i].len;
    }
    NetLib_queueSemaWaitCode = 2;
    WaitSema(queue->sema);
    NetLib_queueSemaWaitCode = 0;
    if ((queue->head + 1) % queue->size == queue->tail) {
        while ((queue->head + 1) % queue->size == queue->tail) {
            SignalSema(queue->sema);
            NetLib_completeReplies();
            WaitSema(queue->sema);
        }
    }
    // The room behind the last request's payload, or else at the start of the ring.
    if (queue->payloadHead < queue->payloadTail) {
        offset = queue->payloadHead;
        room = queue->payloadTail - offset - 0x40;
    } else if (queue->payloadSize - queue->payloadHead - 0x40 >= sendSize) {
        offset = queue->payloadHead;
        room = queue->payloadSize - queue->payloadHead;
    } else {
        offset = 0;
        room = queue->payloadTail - 0x40;
    }
    if (room < sendSize) {
        SignalSema(queue->sema);
        return -1;
    }
    wake = mode & kNETLIB_SEND;
    writeBack = mode & kNETLIB_RECV;
    dmaSize = sendSize + 0x3F;
    queue->pCompletions[queue->head].done = done;
    queue->pCompletions[queue->head].result = result;
    queue->pCompletions[queue->head].mode = mode;
    queue->pCompletions[queue->head].thread = GetThreadId();
    if (sendSize > 0) {
        if (pieces != 0) {
            char* dst = queue->pPayload + offset;
            for (i = 0; pieces[i].len > 0; i++) {
                memcopy(dst, pieces[i].data, pieces[i].len);
                dst += pieces[i].len;
            }
        } else {
            memcopy(queue->pPayload + offset, send, sendSize);
        }
    }
    queue->pRequests[queue->head].payloadAddr = queue->iopPayload + offset;
    queue->pRequests[queue->head].payloadSize = sendSize;
    queue->pRequests[queue->head].receiveAddr = receive;
    queue->pRequests[queue->head].receiveSize = receiveSize;
    queue->pRequests[queue->head].ref = ref;
    queue->pRequests[queue->head].arg = arg;
    queue->pRequests[queue->head].service = service->id;
    queue->pRequests[queue->head].key = queue->nextKey;
    if (writeBack) SyncDCache((void*)receive, (char*)receive + (receiveSize + 0x80));
    dma[0].data = (unsigned int)(queue->pPayload + offset);
    dma[0].addr = queue->iopPayload + offset;
    dma[0].size = dmaSize & ~0x3F;
    dma[0].mode = 0;
    dma[1].data = (unsigned int)&queue->pRequests[queue->head];
    dma[1].addr = queue->iopRequests + queue->head * sizeof(NetLibRequestT);
    dma[1].size = sizeof(NetLibRequestT);
    dma[1].mode = 0;
    queue->pDmaIds[queue->head] = dma[0].size != 0 ? sceSifSetDma(&dma[0], 2) : sceSifSetDma(&dma[1], 1);
    while (queue->pDmaIds[queue->head] == 0) {          // the DMA's own queue is full: again in a millisecond
        tick = NetTick();
        while (tick == NetTick()) {
        }
        queue->pDmaIds[queue->head] = dma[0].size != 0 ? sceSifSetDma(&dma[0], 2) : sceSifSetDma(&dma[1], 1);
    }
    if (wake) sceSifSendCmd(1, &NetLib_noWaitCmdPacket, NetLib_noWaitCmdPacket.psize, 0, 0, 0);
    key = queue->nextKey;
    if (sendSize > 0) queue->payloadHead = offset + (dmaSize & ~0x3F);
    queue->nextKey = (queue->nextKey + 1) % queue->keyLimit;
    queue->head = (queue->head + 1) % queue->size;
    SignalSema(queue->sema);
    if (queue->sendAlarm < 0 && done == (NetLibDoneT)NETLIB_WAIT) {
        queue->sendAlarm = SetAlarm(8, (void (*)(int, int, int))NetLib_onPollAlarm, (int)queue);
    }
    if (done == (NetLibDoneT)NETLIB_WAIT) {
        NetLib_replyWaitCode = 2;
        SleepThread();
        NetLib_replyWaitCode = 0;
    }
    return key;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_completeReplies);
#ifdef SKIP_ASM
int NetLib_completeReplies(void) {
    struct NetLibQueueT* queue = &NetLib_queue;
    int n = 0;

    while (queue->tail != queue->head && queue->pAnswers[queue->tail].key == queue->pRequests[queue->tail].key) {
        int thread, key, mode, ref, result, payloadSize, receiveAddr, receiveSize;
        NetLibDoneT done;
        char* payload;

        NetLib_queueSemaWaitCode = 1;
        WaitSema(queue->sema);
        NetLib_queueSemaWaitCode = 0;
        key = queue->pAnswers[queue->tail].key;
        if (key != queue->pRequests[queue->tail].key) {     // another thread has taken it
            SignalSema(queue->sema);
            return n;
        }
        thread = 0;
        payload = queue->pPayload + (queue->pRequests[queue->tail].payloadAddr - queue->iopPayload);
        receiveAddr = queue->pAnswers[queue->tail].receiveAddr;
        receiveSize = queue->pAnswers[queue->tail].receiveSize;
        ref = queue->pAnswers[queue->tail].ref;
        result = queue->pAnswers[queue->tail].result;
        done = queue->pCompletions[queue->tail].done;
        mode = queue->pCompletions[queue->tail].mode;
        payloadSize = queue->pRequests[queue->tail].payloadSize;
        if (done != 0) {
            if (done == (NetLibDoneT)NETLIB_WAIT) {
                if (queue->pCompletions[queue->tail].result != 0) *queue->pCompletions[queue->tail].result = result;
                thread = queue->pCompletions[queue->tail].thread;
            } else {
                queue->pCompletions[queue->tail].done(key, mode, ref, result, payload, payloadSize, receiveAddr,
                                                      receiveSize, queue->pCompletions[queue->tail].result);
                SYNC_MEMORY();
            }
        }
        if (queue->pRequests[queue->tail].payloadSize > 0) {
            queue->payloadTail = queue->pRequests[queue->tail].payloadAddr - queue->iopPayload;
            queue->payloadTail += PAYLOAD_ALIGN(queue->pRequests[queue->tail].payloadSize);
        }
        queue->tail = (queue->tail + 1) % queue->size;
        SignalSema(queue->sema);
        if (thread != 0) WakeupThread(thread);
        n++;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_callService);
#ifdef SKIP_ASM
// FAKEMATCH: an unused `int unused[12]` gives the 0x60 frame (perhaps a compiled-out debug buffer); plain form 99.50%.
// Byte-identical and behaves like the plain form; landed marked under the 2026-11-14 ruling (portable,
// behaviour-preserving steering only); replace it when an honest spelling matches.
int NetLib_callService(int* service, int mode, int ref, int arg, const void* send, int sendSize, void* receive,
                       int receiveSize, void* complete, void* result) {
    int unused[12];

    return NetLib_queueRequest((NetLibServiceT*)service, mode, ref, arg, send, sendSize, (int)receive, receiveSize,
                               (NetLibDoneT)complete, result, arg);
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_resolveService);
#ifdef SKIP_ASM
// Looks the service up, unless it is there from the last time (0). Returns 1, or -1 when the IOP doesn't have it.
int NetLib_resolveService(int* service, int library, int function) {
    NetLibServiceT* wanted = (NetLibServiceT*)service;
    struct NetLibQueueT* queue = &NetLib_queue;
    NetLibServiceT* entry;

    if (library == wanted->library && function == wanted->function) {
        int i = wanted->index;
        if (i >= 0) {
            if (i <= QUEUE_SERVICES) {
                // &queue->pServices[i] adds in another order than retail.
                NetLibServiceT* known = (NetLibServiceT*)(i * sizeof(NetLibServiceT) + (int)queue->pServices);
                if (known->id == wanted->id && known->library == library) return 0;
            }
        }
    }
    wanted->function = function;
    wanted->library = library;
    for (entry = queue->pServices; entry != queue->pServicesEnd; entry++) {
        if (entry->library == wanted->library && entry->function == wanted->function) {
            wanted->index = entry->index;
            wanted->id = entry->id;
            return 1;
        }
    }
    wanted->index = 0;
    wanted->id = 0;
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_fetchServiceDirectory);
#ifdef SKIP_ASM
int NetLib_fetchServiceDirectory(void) {
    NetLibServiceT directory;

    directory.id = 1;
    NetLib_callService((int*)&directory, kNETLIB_SEND, 0, 0, 0, 0, NetLib_queue.pServices,
                       (char*)NetLib_queue.pServicesEnd - (char*)NetLib_queue.pServices, NETLIB_WAIT, 0);
    while (NetLib_queue.head != NetLib_queue.tail) NetLib_completeReplies();
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetTick);
#ifdef SKIP_ASM
// FAKEMATCH: `t = cnt; t = last;` (a dead read of the volatile local cnt into t, which then carries last into the
// test) reproduces retail's `lw v1,0(sp); lw v1,4(sp)`; plain form 96.97% (volatile locals kept: retail stores each
// snapshot to the stack and reloads it; without them 43.24%).
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
int NetTick(void) {
    volatile unsigned int count;
    volatile unsigned int last;
    volatile ulong cycles;
    volatile ulong now;
    unsigned int c, t;

    do {                            // again when the interrupt came in between
        last = NetLib_queue.lastCount;
        cycles = NetLib_queue.cycles;
        READ_COUNT(c);
        count = c;
        t = count;
        t = last;
    } while (t != NetLib_queue.lastCount || cycles != NetLib_queue.cycles);
    now = cycles + (unsigned int)(count - last);
    return now / CYCLES_PER_MS;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_writeBackRange);
#ifdef SKIP_ASM
void NetLib_writeBackRange(void* data, int size) {
    SyncDCache(data, (char*)data + size);
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_checkSharedBlock);
#ifdef SKIP_ASM
// A block: where the next one starts, a word, its number and its size, then the data. The IOP links it to the next
// block, which it links back, once the data are complete.
int NetLib_checkSharedBlock(unsigned int blockAddr, int* size) {
    unsigned int* block = NETLIB_UNCACHED(blockAddr);
    unsigned int link = block[0];
    int dataSize;
    int blockSize;
    unsigned int* next;
    unsigned int number;

    if (link == 0 || (dataSize = block[3]) < 0 || dataSize > 0x8000) return -1;
    blockSize = ((dataSize + 0xF) & 0x7FFFFFF0) + 0x10;
    next = NETLIB_UNCACHED(link);
    number = block[2];
    if (next != (unsigned int*)((char*)block + blockSize)) return -2;
    if (NETLIB_UNCACHED(next[0]) != block) return -2;
    if (number != next[2]) return -3;
    if (size) *size = dataSize;
    return number;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_pingIop);
#ifdef SKIP_ASM
// Returns whether the IOP's side is there: it sets the byte whose address (and 1) it gets, within 0.17 s.
int NetLib_pingIop(void) {
    int answered;
    unsigned int start;
    unsigned int now;
    char* flag = (char*)&NetLib_queue;
    unsigned int limit = 50000000;

    *flag = 0;
    NetLib_addressCmdPacket.opt = (int)flag + 1;
    FlushCache(0);
    sceSifSendCmd(1, &NetLib_addressCmdPacket, NetLib_addressCmdPacket.psize, 0, 0, 0);
    answered = 1;
    READ_COUNT(start);
    while (*flag == 0) {
        READ_COUNT(now);
        if (now - start > limit) {
            answered = 0;
            break;
        }
        FlushCache(0);
    }
    return answered;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/dirtylib", NetLib_startQueue);
#ifdef SKIP_ASM
// Lays the queue out twice, here and in the IOP's memory, tells the IOP where, and starts the thread that takes the
// answers.
int NetLib_startQueue(int arg) {
    struct NetLibQueueT* queue = &NetLib_queue;
    NetLibHeaderT header;
    struct sceSifDmaData dma;
    struct SemaParam sema;
    struct ThreadParam thread;
    int iop;
    int size;
    int id;

    if (NetLib_pingIop() == 0) return -1;
    memset(queue, 0, 0x4E40);
    queue->unk_4D80 = 0x10;
    queue->keyLimit = 0x7FFFFFFF;
    queue->pServices = NETLIB_UNCACHED(&queue->services[0]);
    queue->pServicesEnd = NETLIB_UNCACHED(&queue->services[QUEUE_SERVICES]);
    queue->pRequests = NETLIB_UNCACHED(&queue->requests[0]);
    queue->pRequestsEnd = NETLIB_UNCACHED(&queue->requests[QUEUE_REQUESTS]);
    queue->pAnswers = NETLIB_UNCACHED(&queue->answers[0]);
    queue->pAnswersEnd = NETLIB_UNCACHED(&queue->answers[QUEUE_REQUESTS]);
    queue->pPayload = NETLIB_UNCACHED(&queue->payload[0]);
    queue->pPayloadEnd = NETLIB_UNCACHED(&queue->payload[QUEUE_PAYLOAD]);
    queue->pDmaIds = &queue->dmaIds[0];
    queue->pDmaIdsEnd = &queue->dmaIds[QUEUE_REQUESTS];
    queue->pCompletions = queue->completions;
    queue->pUnk_4D40 = queue->unk_4D40;
    size = sizeof(NetLibHeaderT);
    size += (queue->pServicesEnd - queue->pServices) * sizeof(NetLibServiceT);
    size += (queue->pRequestsEnd - queue->pRequests) * sizeof(NetLibRequestT);
    size += (queue->pAnswersEnd - queue->pAnswers) * sizeof(NetLibAnswerT);
    size += queue->pPayloadEnd - queue->pPayload;
    size += (queue->pDmaIdsEnd - queue->pDmaIds) * sizeof(int);
    queue->iopBase = sceSifAllocIopHeap(size);
    if (queue->iopBase == 0) return -2;
    iop = IOP_UNCACHED(queue->iopBase);
    queue->iopBase = iop;
    header.unk_00 = queue->unk_4D80;
    header.keyLimit = queue->keyLimit;
    header.iopServices = iop + sizeof(NetLibHeaderT);
    header.iopServicesEnd = header.iopServices + (queue->pServicesEnd - queue->pServices) * sizeof(NetLibServiceT);
    header.services = (int)queue->pServices;
    header.iopRequests = header.iopServicesEnd;
    header.iopRequestsEnd = header.iopRequests + (queue->pRequestsEnd - queue->pRequests) * sizeof(NetLibRequestT);
    header.requests = (int)queue->pRequests;
    header.iopAnswers = header.iopRequestsEnd;
    header.iopAnswersEnd = header.iopAnswers + (queue->pAnswersEnd - queue->pAnswers) * sizeof(NetLibAnswerT);
    header.answers = (int)queue->pAnswers;
    header.iopPayload = header.iopAnswersEnd;
    header.iopPayloadEnd = header.iopPayload + (queue->pPayloadEnd - queue->pPayload);
    header.payload = (int)queue->pPayload;
    header.iopDmaIds = header.iopPayloadEnd;
    header.iopDmaIdsEnd = header.iopDmaIds + (queue->pDmaIdsEnd - queue->pDmaIds) * sizeof(int);
    queue->iopServices = header.iopServices;
    queue->iopRequests = header.iopRequests;
    queue->iopAnswers = header.iopAnswers;
    queue->iopPayload = header.iopPayload;
    FlushCache(0);
    dma.data = (unsigned int)&header;
    dma.addr = queue->iopBase;
    dma.size = sizeof(NetLibHeaderT);
    dma.mode = 0;
    id = sceSifSetDma(&dma, 1);
    if (id == 0) return -3;
    while (sceSifDmaStat(id) >= 0) {
    }
    dma.data = (unsigned int)queue->pRequests;
    dma.addr = queue->iopRequests;
    dma.size = sizeof(queue->requests);
    dma.mode = 0;
    id = sceSifSetDma(&dma, 1);
    if (id == 0) return -4;
    while (sceSifDmaStat(id) >= 0) {
    }
    sceSifInitCmd();
    NetLib_addressCmdPacket.opt = queue->iopBase;
    FlushCache(0);
    sceSifSendCmd(1, &NetLib_addressCmdPacket, NetLib_addressCmdPacket.psize, 0, 0, 0);
    queue->nextKey = 1;
    queue->size = queue->pRequestsEnd - queue->pRequests;
    queue->tail = 1;
    queue->head = 1;
    queue->payloadSize = queue->pPayloadEnd - queue->pPayload;
    memset(&sema, 0, sizeof(sema));
    sema.initCount = 1;
    sema.maxCount = 1;
    sema.option = 0;
    queue->sema = CreateSema(&sema);
    queue->sendAlarm = -1;
    queue->pollAlarm = -1;
    thread.entry = NetLib_queueThread;
    thread.initPriority = 10;
    thread.stack = NetLib_queueThreadStack;
    thread.stackSize = 0x2000;
    thread.gpReg = &_gp;
    thread.option = 0;
    queue->thread = CreateThread(&thread);
    if (queue->thread <= 0) return -5;
    queue->intcHandler = AddIntcHandler2(INTC_VBLANK_S, (void (*)())NetLib_onCountInterrupt, -1, (void (*)())queue);
    EnableIntc(INTC_VBLANK_S);
    StartThread(queue->thread, queue);
    NetLib_queueStartedFlag = 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_stopQueue);
#ifdef SKIP_ASM
int NetLib_stopQueue(void) {
    struct NetLibQueueT* queue = &NetLib_queue;

    if (queue->sendAlarm >= 0) ReleaseAlarm(queue->sendAlarm);
    if (queue->pollAlarm >= 0) ReleaseAlarm(queue->pollAlarm);
    RemoveIntcHandler(INTC_VBLANK_S, queue->intcHandler);
    TerminateThread(queue->thread);
    DeleteThread(queue->thread);
    DeleteSema(queue->sema);
    NetLib_queueStartedFlag = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_isQueueStarted);
#ifdef SKIP_ASM
int NetLib_isQueueStarted(void) {
    return NetLib_queueStartedFlag;
}
#endif
