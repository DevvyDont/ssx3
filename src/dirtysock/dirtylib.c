#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "seg/dirtynet.h"
#include "seg/kbreader.h"
#include "libc.h"
#include "sce/eekernel.h"
#include "sce/sifdev.h"

#ifdef SKIP_ASM
extern int NetLib_resolveService(char *, int, int);
extern int NetLib_callService(char *, int, int, int, int, int, int, int, int, int);
extern int NetTick(void);
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_getTick);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns the millisecond tick (NetTick).
 *
 * LobbyApi code (LobbyApi_onServerPing) uses it to time its pings.
 *
 * @return milliseconds since the IOP queue's timer started
 */
int NetLib_getTick(void) { return NetTick(); }
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetCompare);
#ifdef SKIP_ASM
/**
 * Compares two byte strings: @p n bytes, or up to the NUL of @p lhs when @p n is negative.
 *
 * Nothing in retail calls it.
 *
 * @param lhs  first string
 * @param rhs  second string
 * @param n  byte count, or negative for C strings
 * @return the difference of the first differing bytes, or 0 when equal
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int NetCompare(unsigned char *lhs, unsigned char *rhs, int n) {
    int diff;
    if (n < 0) {
        while (*lhs) {
            if (*lhs != *rhs)
                return *lhs - *rhs;
            lhs++;
            rhs++;
        }
        return 0;
    }
    while (n > 0) { diff = *lhs++ - *rhs; if (diff) return diff; n--; rhs++; }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetPrintfCode);
#ifdef SKIP_ASM
/**
 * Does nothing and returns 1 (a printf-style debug stub; nothing in retail calls it).
 *
 * @param format  first argument (ignored)
 * @return 1
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int NetPrintfCode(int format, ...) { return 1; }
#endif

/* NetLib_queue: the SIF request queue (layout from every user in this unit). Requests a[] are sent, results b[] come
   back with the same key; c[] holds the completion callback (fn 0 = none, 1 = store result and wake th). */
struct sSifReq {                        /* one request record (0x20 bytes, DMAed to the IOP); names ours,
        [U] NetLib_queueRequest
                                           fills every word from its arguments */
    int payloadAddr;                    /* 0x00: IOP address of the payload (iopPayload + its offset) */
    int payloadSize;                    /* 0x04: payload byte count */
    int replyAddr;                      /* 0x08: the reply buffer (dst) */
    int replySize;                      /* 0x0C: its size (dstsize) */
    int objectId;                       /* 0x10: target object id on the IOP (fno) */
    int callArg;                        /* 0x14: call argument word */
    int serviceId;                      /* 0x18: the service's IOP id (handle +0xC) */
    int key;                            /* 0x1C */
};

/* One reply record (0x20 bytes, written by the IOP). Names ours: [U] NetLib_completeReplies stores result in a blocking
   request's result pointer and passes the other words to a callback completion; NetSession_onRecvDone ('sess'/'recv') reads
   replySize as the received byte count. replyAddr / objectId are named after the request words at the same offsets
   (guess: the IOP echoes the record back; no reader in retail). */
struct sSifRes { int pad0[2]; int replyAddr; int replySize; int objectId; int result; int pad18; int key; };

/* A request's completion: SIF_DONE_NONE, SIF_DONE_WAIT (the sender sleeps until the reply's result is stored), or a
   callback run with the reply (sentinel function pointers, as signal()'s SIG_DFL / SIG_IGN). */
typedef int (*SifDoneFn)(int, int, int, int, char *, int, int, int, int *);
#define SIF_DONE_NONE ((SifDoneFn)0)
#define SIF_DONE_WAIT ((SifDoneFn)1)

struct sSifCb { SifDoneFn fn; int *out; int arg; int th; };

/* A service handle / service directory entry (16 bytes): [U] NetLib_resolveService matches moduleTag and funcTag (names ours:
   the 'netw' / 'sess' ... and 'crea' / 'look' ... tags it is called with) and copies idx and v (the IOP id). */
struct sSifEnt { int idx; int moduleTag; int funcTag; int v; };

/* The areas NetLib_startQueue lays out in buf (each used through the EE's uncached segment, and mirrored on the IOP at
   iopBase + 0x40): service directory 0x0 (0x800 bytes; byte 0 is also NetLib_pingIop's answer flag), requests a[]
   0x800, replies b[] 0xA00, payloads 0xC00 (0x4000 bytes), DMA ids 0x4C00 and completions c[] 0x4C40. Addresses named
   iop* are IOP addresses. */
struct sSifQueue {
    char buf[0x4D80];                   /* 0x0000 */
    int headerWord0;                    /* 0x4D80: 0x10, the first word of the header sent to the IOP */
    int keyLimit;                       /* 0x4D84: 0x7FFFFFFF: request keys wrap at it (also sent in the header) */
    struct sSifEnt *beg;                /* 0x4D88 */
    struct sSifEnt *end;
    int iopDir;                         /* 0x4D90: IOP address of the directory */
    struct sSifReq *a;                  /* 0x4D94 */
    struct sSifReq *aEnd;               /* 0x4D98 */
    int iopReqs;                        /* 0x4D9C: IOP address of the request ring */
    struct sSifRes *b;                  /* 0x4DA0 */
    struct sSifRes *bEnd;               /* 0x4DA4 */
    int iopRes;                         /* 0x4DA8: IOP address of the reply ring */
    char *payload;                      /* 0x4DAC: the payload area */
    char *payloadEnd;                   /* 0x4DB0 */
    int iopPayload;                     /* 0x4DB4: IOP address of the payload area */
    int *dmaIds;                        /* 0x4DB8: sceSifSetDma_view id of each request's DMA */
    int *dmaIdsEnd;                     /* 0x4DBC */
    int iopBase;                        /* 0x4DC0: the IOP-side copy (sceSifAllocIopHeap) */
    struct sSifCb *c;                   /* 0x4DC4 */
    char *area4D40;                     /* 0x4DC8: &buf[0x4D40] (not read on the EE) */
    int nextKey;                        /* 0x4DCC */
    int head;                           /* 0x4DD0 */
    int tail;
    int cnt;
    int writeOff;                       /* 0x4DDC: payload offset of the next request */
    int pos;                            /* 0x4DE0 */
    int payloadSize;                    /* 0x4DE4 */
    int threadId;                       /* 0x4DE8: the queue thread (CreateThread_view; NetLib_onPollAlarm wakes it) */
    int sendAlarmId;                    /* 0x4DEC: the wake alarm NetLib_queueRequest arms for a blocking request, -1 none */
    int pollAlarmId;                    /* 0x4DF0: the alarm NetLib_onPollAlarm re-arms itself with, -1 none */
    int intcHandlerId;                  /* 0x4DF4: the Count interrupt handler (AddIntcHandler2_view,
                                                                                NetLib_onCountInterrupt) */
    volatile unsigned last;             /* 0x4DF8: Count at the last update */
    int pad4DFC;
    volatile ulong total;               /* 0x4E00 */
    int sema;                           /* 0x4E08 */
};

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_onCountInterrupt);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only COP0 (read the Count register, enable interrupts) and memory barrier.
#if EE_INLINE_ASM
#define MFC0_COUNT_2F41(v) __asm__ volatile("mfc0 %0, $9" : "=r"(v))
#define EI_2F41() __asm__ volatile("ei")
#define SYNC_2F41() __asm__ volatile("sync")
#else
#define MFC0_COUNT_2F41(v) ((v) = PlatCycleCount())
#define EI_2F41() PlatEnableInterrupts()
#define SYNC_2F41() PlatSyncMemory()
#endif /* EE_INLINE_ASM */

/**
 * Interrupt handler that extends the COP0 Count register into the IOP queue's 64-bit cycle total.
 *
 * Installed by NetLib_startQueue for interrupt cause 2 with the queue NetLib_queue as its argument: adds the Count cycles
 * since the last update (+0x4DF8) to the total (+0x4E00), stores the new Count, then syncs and re-enables interrupts.
 * NetTick turns the total into milliseconds.
 *
 * @param cause  interrupt cause (unused)
 * @param handlerArg  the queue
 * @return 0
 */
// FAKEMATCH: the Count read is wrapped in `do { ... } while (0)`; its loop notes make sched1 treat the next insn as a
// barrier, so the volatile `total` load issues before `c - last` as in retail; plain form 84.62%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
int NetLib_onCountInterrupt(int cause, void *handlerArg) {
    struct sSifQueue *timing = (struct sSifQueue *)handlerArg;
    unsigned c;
    unsigned last = timing->last;
    unsigned long total;
    do {
        MFC0_COUNT_2F41(c);
    } while (0);
    total = timing->total;
    timing->total = total + (unsigned)(c - last);
    timing->last = c;
    SYNC_2F41();
    EI_2F41();
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_onPollAlarm);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern int f3B80(int, void *, void *) __asm__("iSetAlarm");
/**
 * Alarm handler that wakes the IOP queue thread when a reply has arrived, re-arming itself while requests are pending.
 *
 * Forgets the alarm id that fired (+0x4DEC, armed by NetLib_queueRequest; +0x4DF0, its own). While requests are outstanding,
 * wakes the queue thread (+0x4DE8, iWakeupThread) when the oldest one's reply key matches, and sets a new 16-tick alarm
 * (iSetAlarm) when none is armed.
 *
 * @param alarmId  id of the alarm that fired
 * @param alarmTime  alarm time (unused)
 * @param queue  the queue (NetLib_queue)
 */
void NetLib_onPollAlarm(int alarmId, int alarmTime, struct sSifQueue *queue) {
    if (alarmId == queue->sendAlarmId) queue->sendAlarmId = -1;
    if (alarmId == queue->pollAlarmId) queue->pollAlarmId = -1;
    if (queue->tail != queue->head) {
        if (queue->b[queue->tail].key == queue->a[queue->tail].key) iWakeupThread(queue->threadId);
        if (queue->sendAlarmId < 0 && queue->pollAlarmId < 0) queue->pollAlarmId = f3B80(0x10, (void *)NetLib_onPollAlarm,
                queue);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_queueThread);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int SleepThread_view(void) __asm__("SleepThread");
extern volatile int NetLib_queueSleepingFlag;
/**
 * Entry point of the IOP queue thread (created by NetLib_startQueue): forever processes arrived replies (NetLib_completeReplies) and
 * sleeps, with NetLib_queueSleepingFlag set while it sleeps.
 */
void NetLib_queueThread(void) {
    while (1) {
        NetLib_completeReplies();
        NetLib_queueSleepingFlag = 1;
        SleepThread_view();
        NetLib_queueSleepingFlag = 0;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_queueRequest);
#ifdef SKIP_ASM
/* NetLib_queue: the SIF request queue (layout from every user in this unit). */
extern struct sSifQueue NetLib_queue;

/* One piece of a gathered SIF payload (flag 2 of NetLib_queueRequest): a list of these ends with a 0 length. */
struct sSifSeg { int len; void *ptr; };
/* Sony SDK sif.h: one EE-to-IOP DMA transfer for sceSifSetDma (addresses are words). */
typedef struct { unsigned int data; unsigned int addr; unsigned int size; unsigned int mode; } sceSifDmaData;
extern struct { unsigned char b; char pad[11]; int w; } NetLib_noWaitCmdPacket;
extern volatile int NetLib_queueSemaWaitCode;
extern volatile int NetLib_replyWaitCode;
extern int SignalSema_view(int) __asm__("SignalSema");
extern void func_0041605C(char *, char *, int);
extern void SyncDCache_view(int, int) __asm__("SyncDCache");
extern int sceSifSetDma_view(sceSifDmaData *, int) __asm__("sceSifSetDma");
extern void sceSifSendCmd(int, void *, int, int, int, int);
extern int SetAlarm_view(int, void *, void *) __asm__("SetAlarm");

/* Writes back the D-cache over [a, a + n). */
static __inline__ void f4528_wb(int a, int n) { SyncDCache_view(a, a + n); }

/**
 * Queues a request to an IOP service and sends it over SIF DMA; optionally blocks until the reply.
 *
 * @p cl is a service handle resolved by NetLib_resolveService (+0xC is the service's IOP id; -1 without one). @p dst must be
 * 16-byte aligned (its size is rounded down to 16). A negative @p size means @p data is a C string; flag 2 makes
 * @p data a {len, ptr} list ending with len 0, gathered into one payload. Under the queue semaphore, while the ring is
 * full it pumps replies (NetLib_completeReplies). It takes room in the 64-byte-aligned payload area (-1 when none), records the
 * completion (@p fn, @p out, flags, thread id) in the callback ring, copies the payload, fills the request record
 * (payload address and size, reply buffer and size, @p fno, @p callArg, service id, key) and DMAs payload and record to the
 * IOP (sceSifSetDma, retried every tick until accepted). Flag 4 writes the reply buffer back from the cache first; flag
 * 1 sends SIF command 1 to kick the IOP. With @p fn == 1 it arms the wake alarm (NetLib_onPollAlarm) and sleeps until
 * NetLib_completeReplies stores the reply's result in *@p out and wakes it.
 *
 * @param cl  service handle
 * @param flags  1 kick the IOP, 2 gather list, 4 write back the reply buffer
 * @param fno  target object id on the IOP (module or session handle)
 * @param callArg  call argument word
 * @param data  payload
 * @param size  payload size, or negative for a C string
 * @param dst  reply buffer (IOP writes it by DMA)
 * @param dstsize  reply buffer size
 * @param fn  completion: 0 none, 1 block and store the result, else a callback
 * @param out  result pointer (or the callback's last argument)
 * @return the request's key, or -1 on error
 */
int NetLib_queueRequest(struct sSifEnt *cl, int flags, int fno, int callArg, char *data, int size, int dst, int dstsize,
                  SifDoneFn fn, int *out) {
    struct sSifQueue *queue = &NetLib_queue;
    sceSifDmaData dma[2];
    struct sSifSeg *seg;
    int i;
    int off;
    int avail;
    int key;
    int tickNow;
    int nowait;
    int wb;
    int asize;

    if (cl == 0 || cl->v == 0) return -1;
    dstsize &= 0xFFFFFFF0;
    if (dst & 0xF) return -1;
    if (size < 0) size = strlen(data) + 1;
    seg = (flags & 2) ? (struct sSifSeg *)data : 0;
    if (seg != 0) {
        size = 0;
        for (i = 0; seg[i].len > 0; i++) size += seg[i].len;
    }
    NetLib_queueSemaWaitCode = 2;
    WaitSema(queue->sema);
    NetLib_queueSemaWaitCode = 0;
    if ((queue->head + 1) % queue->cnt == queue->tail) {
        while ((queue->head + 1) % queue->cnt == queue->tail) {
            SignalSema_view(queue->sema);
            NetLib_completeReplies();
            WaitSema(queue->sema);
        }
    }
    if (queue->writeOff < queue->pos) {
        off = queue->writeOff;
        avail = queue->pos - off - 0x40;
    } else if (queue->payloadSize - queue->writeOff - 0x40 >= size) {
        off = queue->writeOff;
        avail = queue->payloadSize - queue->writeOff;
    } else {
        off = 0;
        avail = queue->pos - 0x40;
    }
    if (avail < size) {
        SignalSema_view(queue->sema);
        return -1;
    }
    nowait = flags & 1;
    wb = flags & 4;
    asize = size + 0x3F;
    queue->c[queue->head].fn = fn;
    queue->c[queue->head].out = out;
    queue->c[queue->head].arg = flags;
    queue->c[queue->head].th = GetThreadId();
    if (size > 0) {
        if (seg != 0) {
            char *copyDst = queue->payload + off;
            for (i = 0; seg[i].len > 0; i++) {
                func_0041605C(copyDst, seg[i].ptr, seg[i].len);
                copyDst += seg[i].len;
            }
        } else {
            func_0041605C(queue->payload + off, data, size);
        }
    }
    queue->a[queue->head].payloadAddr = queue->iopPayload + off;
    queue->a[queue->head].payloadSize = size;
    queue->a[queue->head].replyAddr = dst;
    queue->a[queue->head].replySize = dstsize;
    queue->a[queue->head].objectId = fno;
    queue->a[queue->head].callArg = callArg;
    queue->a[queue->head].serviceId = cl->v;
    queue->a[queue->head].key = queue->nextKey;
    if (wb) f4528_wb(dst, dstsize + 0x80);
    // ORIGINAL-PTR: Sony SDK sceSifDmaData holds the transfer's EE source address as an unsigned int word
    dma[0].data = (int)(queue->payload + off);
    dma[0].addr = queue->iopPayload + off;
    dma[0].size = asize & ~0x3F;
    dma[0].mode = 0;
    dma[1].data = (int)&queue->a[queue->head];
    dma[1].addr = queue->iopReqs + queue->head * sizeof(struct sSifReq);
    dma[1].size = 0x20;
    dma[1].mode = 0;
    queue->dmaIds[queue->head] = dma[0].size != 0 ? sceSifSetDma_view(&dma[0], 2) : sceSifSetDma_view(&dma[1], 1);
    while (queue->dmaIds[queue->head] == 0) {
        tickNow = NetTick();
        while (tickNow == NetTick()) {
        }
        queue->dmaIds[queue->head] = dma[0].size != 0 ? sceSifSetDma_view(&dma[0], 2) : sceSifSetDma_view(&dma[1], 1);
    }
    if (nowait) sceSifSendCmd(1, &NetLib_noWaitCmdPacket, NetLib_noWaitCmdPacket.b, 0, 0, 0);
    key = queue->nextKey;
    if (size > 0) queue->writeOff = off + (asize & ~0x3F);
    queue->nextKey = (queue->nextKey + 1) % queue->keyLimit;
    queue->head = (queue->head + 1) % queue->cnt;
    SignalSema_view(queue->sema);
    if (queue->sendAlarmId < 0 && fn == SIF_DONE_WAIT) queue->sendAlarmId = SetAlarm_view(8,
            (void *)NetLib_onPollAlarm, queue);
    if (fn == SIF_DONE_WAIT) {
        NetLib_replyWaitCode = 2;
        SleepThread_view();
        NetLib_replyWaitCode = 0;
    }
    return key;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_completeReplies);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
#if EE_INLINE_ASM
#define SYNC_2F41() __asm__ volatile("sync")
#else
#define SYNC_2F41() PlatSyncMemory()
#endif /* EE_INLINE_ASM */

/* NetLib_queue: the SIF request queue (layout from every user in this unit). Requests a[] are sent, results b[] come
   back with the same key; c[] holds the completion callback (fn 0 = none, 1 = store result and wake th). */

/**
 * Completes every IOP request whose reply has arrived, in order.
 *
 * While the oldest request's reply key matches its request key (checked again under the queue semaphore): a blocking
 * request (completion 1) gets the reply's result word (+0x14) in its result pointer and its thread is woken after the
 * semaphore is released; a callback completion is called with the key, flags, the reply words +0x10 and +0x14, the
 * payload address and size, the reply words +0x8 and +0xC and the result pointer. The payload area up to that request
 * is freed and the tail advances. Called by the queue thread, NetConnIdle and senders waiting for room.
 *
 * @return the number of requests completed
 */
int NetLib_completeReplies(void) {
    struct sSifQueue *queue = &NetLib_queue;
    int n = 0;
    while (queue->tail != queue->head && queue->b[queue->tail].key == queue->a[queue->tail].key) {
        int th, key, reqFlags, replyWord10, replyResult, len, replyWord8, pC;
        SifDoneFn done;
        char *addr;
        NetLib_queueSemaWaitCode = 1;
        WaitSema(queue->sema);
        NetLib_queueSemaWaitCode = 0;
        key = queue->b[queue->tail].key;
        if (key != queue->a[queue->tail].key) {
            SignalSema_view(queue->sema);
            return n;
        }
        th = 0;
        addr = queue->payload + (queue->a[queue->tail].payloadAddr - queue->iopPayload);
        replyWord8 = queue->b[queue->tail].replyAddr;
        pC = queue->b[queue->tail].replySize;
        replyWord10 = queue->b[queue->tail].objectId;
        replyResult = queue->b[queue->tail].result;
        done = queue->c[queue->tail].fn;
        reqFlags = queue->c[queue->tail].arg;
        len = queue->a[queue->tail].payloadSize;
        if (done != SIF_DONE_NONE) {
            if (done == SIF_DONE_WAIT) {
                if (queue->c[queue->tail].out != 0) *queue->c[queue->tail].out = replyResult;
                th = queue->c[queue->tail].th;
            } else {
                queue->c[queue->tail].fn(key, reqFlags, replyWord10, replyResult, addr, len, replyWord8, pC, queue->c[queue->tail].out);
                SYNC_2F41();
            }
        }
        if (queue->a[queue->tail].payloadSize > 0) {
            queue->pos = queue->a[queue->tail].payloadAddr - queue->iopPayload;
            queue->pos += (queue->a[queue->tail].payloadSize + 0x3F) & ~0x3F;
        }
        queue->tail = (queue->tail + 1) % queue->cnt;
        SignalSema_view(queue->sema);
        if (th != 0) WakeupThread(th);
        n++;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_callService);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: an unused `int unused[12]` gives the 0x60 frame (perhaps a compiled-out debug buffer); plain form 99.50%. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern int NetLib_queueRequest_4C68(int, int, int, int, int, int, int, int, int, int, int) __asm__("NetLib_queueRequest");
int NetLib_callService_impl(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9) __asm__("NetLib_callService");
/**
 * Sends an IOP request: forwards its ten arguments to NetLib_queueRequest (passing the call argument a second time as an
 * eleventh).
 *
 * @param handle  service handle (from NetLib_resolveService)
 * @param flags  flags (1 kick, 2 gather list, 4 write back the reply buffer)
 * @param objectId  target object id on the IOP
 * @param callArg  call argument word
 * @param payload  payload
 * @param payloadSize  payload size, or negative for a C string
 * @param replyBuf  reply buffer
 * @param replySize  reply buffer size
 * @param completion  completion: 0 none, 1 block, else a callback
 * @param resultOut  result pointer
 * @return the request's key, or -1
 */
int NetLib_callService_impl(int handle, int flags, int objectId, int callArg, int payload, int payloadSize, int replyBuf, int replySize, int completion, int resultOut) {
    int stackPad[12];
    return NetLib_queueRequest_4C68(handle, flags, objectId, callArg, payload, payloadSize, replyBuf, replySize, completion, resultOut, callArg);
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_resolveService);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* NetLib_queue: the SIF request queue (layout from every user in this unit). Requests a[] are sent, results b[] come
   back with the same key; c[] holds the completion callback (fn 0 = none, 1 = store result and wake th). */

int f4C98impl(struct sSifEnt *c, int k1, int k2) __asm__("NetLib_resolveService");
/**
 * Resolves an IOP service by its module and function tags into a 16-byte handle, caching the result.
 *
 * When the handle already holds the same tags and its cached index still names a directory entry (index < 129) with the
 * same id and module tag, returns 0. Otherwise stores the tags and searches the service directory (+0x4D88 .. +0x4D8C
 * of NetLib_queue, fetched by NetLib_fetchServiceDirectory) for the pair: found, it copies the entry's index and IOP id and returns 1;
 * not found, it clears both and returns -1.
 *
 * @param handle  the handle: index, module tag, function tag, IOP id
 * @param moduleTag  module tag ('netw', 'name', 'sess', ...)
 * @param funcTag  function tag ('crea', 'look', 'send', ...)
 * @return 0 cached, 1 found, -1 unknown service
 */
int f4C98impl(struct sSifEnt *handle, int moduleTag, int funcTag) {
    struct sSifQueue *queue = &NetLib_queue;
    struct sSifEnt *dirEntry;
    if (moduleTag == handle->moduleTag && funcTag == handle->funcTag) {
        int i = handle->idx;
        if (i >= 0) {
            if (i < 129) {
                struct sSifEnt *ent = (struct sSifEnt *)(i * 16 + (int)queue->beg);
                if (ent->v == handle->v && ent->moduleTag == moduleTag) return 0;
            }
        }
    }
    handle->funcTag = funcTag;
    handle->moduleTag = moduleTag;
    for (dirEntry = queue->beg; dirEntry != queue->end; dirEntry++) {
        if (dirEntry->moduleTag == handle->moduleTag && dirEntry->funcTag == handle->funcTag) {
            handle->idx = dirEntry->idx;
            handle->v = dirEntry->v;
            return 1;
        }
    }
    handle->idx = 0;
    handle->v = 0;
    return -1;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_fetchServiceDirectory);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* NetLib_queue: the SIF request queue (layout from every user in this unit). Requests a[] are sent, results b[] come
   back with the same key; c[] holds the completion callback (fn 0 = none, 1 = store result and wake th). */

extern int func_003F4C68d(int *, int, int, int, int, int, int, int, int, int) __asm__("NetLib_callService");
/**
 * Fetches the IOP's service directory into the queue and waits until every queued request has completed.
 *
 * Sends a blocking request to the fixed directory service (a handle whose IOP id is 1) with the directory area of
 * NetLib_queue (+0x4D88 .. +0x4D8C, 0x800 bytes) as the reply buffer, then pumps replies (NetLib_completeReplies) until the ring
 * is empty. NetLib_resolveService searches that directory. Called by NetConnStartup right after starting the queue.
 *
 * @return 0
 */
int NetLib_fetchServiceDirectory(void) {
    int dirHandle[4];
    dirHandle[3] = 1;
    func_003F4C68d(dirHandle, 1, 0, 0, 0, 0, (int)NetLib_queue.beg, (char *)NetLib_queue.end - (char *)NetLib_queue.beg, 1, 0);
    while (NetLib_queue.head != NetLib_queue.tail) NetLib_completeReplies();
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetTick);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only COP0 (read the Count register).
#if EE_INLINE_ASM
#define MFC0_COUNT_2F41(v) __asm__ volatile("mfc0 %0, $9" : "=r"(v))
#else
#define MFC0_COUNT_2F41(v) ((v) = PlatCycleCount())
#endif /* EE_INLINE_ASM */

extern long __udivdi3_4DE8(long, long) __asm__("__udivdi3");
/**
 * Returns the time in milliseconds since the IOP queue's timer started.
 *
 * Reads a consistent snapshot of the last Count value (+0x4DF8) and the 64-bit cycle total (+0x4E00) kept by the
 * interrupt handler NetLib_onCountInterrupt (re-reading while either changes), adds the Count cycles since that update and
 * divides by 0x48000 (294,912 cycles per millisecond at the EE's 294.912 MHz) with __udivdi3.
 *
 * @return the tick in milliseconds
 */
// FAKEMATCH: `t = cnt; t = last;` (a dead read of the volatile local cnt into t, which then carries last into the
// test) reproduces retail's `lw v1,0(sp); lw v1,4(sp)`; plain form 96.97% (volatile locals kept: retail stores each
// snapshot to the stack and reloads it; without them 43.24%).
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
int NetTick(void) {
    volatile unsigned cnt;
    volatile unsigned last;
    volatile unsigned long total;
    volatile unsigned long sum;
    unsigned c, lastSeen;
    do {
        last = NetLib_queue.last;
        total = NetLib_queue.total;
        MFC0_COUNT_2F41(c);
        cnt = c;
        lastSeen = cnt;
        lastSeen = last;
    } while (lastSeen != NetLib_queue.last || total != NetLib_queue.total);
    sum = total + (unsigned)(cnt - last);
    return (int)__udivdi3_4DE8(sum, 0x48000);
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_writeBackRange);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Writes a memory range back from the data cache (SyncDCache over @p start .. @p start + @p size).
 *
 * @param start  first address
 * @param size  byte count
 */
void NetLib_writeBackRange(int start, int size) { SyncDCache_view(start, start + size); }
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_checkSharedBlock);
#ifdef SKIP_ASM
/**
 * Checks a block in shared memory written by the IOP and returns its tag and size.
 *
 * Reads the 16-byte header through the uncached mapping: +0x0 link, +0x8 tag, +0xC payload size. Returns -1 when the
 * link is 0 or the size is outside 0..0x8000; -2 when the link does not point just past the 16-byte-rounded payload or
 * the linked block's own link does not point back; -3 when the linked block's tag differs. NetGameLinkRecv uses it.
 *
 * @param blockAddr  address of the block header
 * @param out  receives the payload size (may be 0)
 * @return the block's tag, or -1, -2 or -3
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int NetLib_checkSharedBlock(unsigned blockAddr, int *out) {
    // ORIGINAL-PTR: the IOP writes these blocks to EE memory by DMA, so they are read through the EE's uncached
    // segment (address & 0x0FFFFFFF | 0x20000000, a hardware address segment), and each block's link holds the next
    // block's address, 16 + its rounded payload size bytes on (variable-length records)
    unsigned *header = (unsigned *)((blockAddr & 0xFFFFFFF) | 0x20000000);
    unsigned x = header[0];
    int sz;
    int n;
    unsigned *nextHeader;
    unsigned blockTag;
    if (x == 0 || (sz = header[3]) < 0 || sz > 0x8000) return -1;
    n = ((sz + 0xF) & 0x7FFFFFF0) + 0x10;
    nextHeader = (unsigned *)((x & 0xFFFFFFF) | 0x20000000);
    blockTag = header[2];
    if (nextHeader != (unsigned *)((char *)header + n)) return -2;
    if ((((nextHeader[0]) & 0xFFFFFFF) | 0x20000000) != (unsigned)header) return -2;
    if (blockTag != nextHeader[2]) return -3;
    if (out) *out = sz;
    return blockTag;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_pingIop);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only COP0 (read the Count register).
#if EE_INLINE_ASM
#define MFC0_COUNT_2F41(v) __asm__ volatile("mfc0 %0, $9" : "=r"(v))
#else
#define MFC0_COUNT_2F41(v) ((v) = PlatCycleCount())
#endif /* EE_INLINE_ASM */

/* NetLib_queue: the SIF request queue (layout from every user in this unit). Requests a[] are sent, results b[] come
   back with the same key; c[] holds the completion callback (fn 0 = none, 1 = store result and wake th). */

extern struct { unsigned char b; char pad[11]; int w; } NetLib_addressCmdPacket;
/**
 * Checks that the IOP side of the request queue answers.
 *
 * Clears the flag byte at the start of NetLib_queue, sends SIF command 1 (sceSifSendCmd) carrying the flag's address + 1,
 * and spins (flushing the cache) until the IOP sets the flag or 50,000,000 Count cycles (about 170 ms) pass.
 *
 * @return 1 when the IOP answered, 0 on timeout
 */
int NetLib_pingIop(void) {
    int answered;
    unsigned start;
    unsigned now;
    char *flag = NetLib_queue.buf;
    unsigned limit = 0x2FAF080;
    // ORIGINAL-PTR: the IOP gets the flag's EE address as a word of the SIF command packet (Sony SDK sceSifCmdHdr's
    // opt word is an unsigned int) and writes the flag there
    *flag = 0;
    NetLib_addressCmdPacket.w = (int)flag + 1;
    FlushCache(0);
    sceSifSendCmd(1, &NetLib_addressCmdPacket, NetLib_addressCmdPacket.b, 0, 0, 0);
    answered = 1;
    MFC0_COUNT_2F41(start);
    while (*flag == 0) {
        MFC0_COUNT_2F41(now);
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
/* NetLib_queue: the SIF request queue (layout from every user in this unit). Requests a[] are sent, results b[] come
   back with the same key; c[] holds the completion callback (fn 0 = none, 1 = store result and wake th). */

extern int _gp;   /* the linker-script $gp value (0x4A30F0, D_004A30F0); gas never addresses _gp off $gp */

/* What NetLib_startQueue DMAs to the IOP buffer's first 0x40 bytes: per region, its IOP start / end and EE address. */
/* (names ours: [U] NetLib_startQueue copies the queue's headerWord0 and keyLimit into the first two words) */
struct sSifQueueHdr { int firstWord; int keyLimit; int v[14]; };
/* The kernel's CreateSema / CreateThread parameter blocks (Sony eekernel.h SemaParam / ThreadParam), as far as this
   call fills them. */
struct sSemaParam {
    int count;
    int max_count;
    int init_count;
    int wait_threads;
    unsigned int attr;
    unsigned int option;
};
struct sThreadParam {
    int status;
    void (*func)(void);
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority;
    int currentPriority;
    unsigned int attr;
    unsigned int option;
};

/* sceSifSendCmd (sceSifSendCmd) returns its packet id; the unit declares it void. */
extern int f5000_61B0(int, void *, int, int, int, int) __asm__("sceSifSendCmd");
extern int CreateSema_view(struct sSemaParam *) __asm__("CreateSema");
extern int CreateThread_view(struct sThreadParam *) __asm__("CreateThread");
extern int AddIntcHandler2_view(int, int (*)(int, void *), int, void *) __asm__("AddIntcHandler2");
extern void StartThread_view(int, void *) __asm__("StartThread");

/**
 * Starts the EE-IOP request queue NetLib_queue.
 *
 * Fails (-1) when the IOP does not answer (NetLib_pingIop). Zeroes the queue and lays out its uncached areas: service
 * directory (0x800 bytes), request ring and reply ring (0x200 each), payload area (0x4000), DMA-id words and the
 * completion ring. Allocates the IOP-side copy (sceSifAllocIopHeap, -2 on failure), DMAs a 0x40-byte header describing the
 * areas and then the request ring (sceSifSetDma, -3 / -4 on failure), initialises SIF commands (sceSifInitCmd) and
 * sends command 1 with the IOP address. Creates the queue semaphore and the queue thread (NetLib_queueThread, priority 10,
 * 0x2000-byte stack NetLib_queueThreadStack; -5 on failure), installs the Count handler NetLib_onCountInterrupt on interrupt 2 and enables it,
 * starts the thread and sets the started flag NetLib_queueStartedFlag.
 *
 * @return 0, or -1 .. -5 on failure
 */
int NetLib_startQueue(void) {
    struct sSifQueue *queue = &NetLib_queue;
    struct sSifQueueHdr hdr;
    sceSifDmaData dma;
    struct sSemaParam sema;
    struct sThreadParam tp;
    int iop;
    int size;
    int id;

    if (NetLib_pingIop() == 0) return -1;
    // ORIGINAL-PTR: the queue's areas are shared with the IOP, so the EE uses them through its uncached segment
    // (address & 0x0FFFFFFF | 0x20000000, a hardware address segment); their EE addresses go to the IOP as words of
    // the header, and Sony SDK sceSifDmaData holds the DMA source address as an unsigned int
    memset(queue, 0, 20032);
    queue->headerWord0 = 0x10;
    queue->keyLimit = 0x7FFFFFFF;
    queue->beg = (struct sSifEnt *)(((int)&queue->buf[0] & 0xFFFFFFF) | 0x20000000);
    queue->end = (struct sSifEnt *)(((int)&queue->buf[0x800] & 0xFFFFFFF) | 0x20000000);
    queue->a = (struct sSifReq *)(((int)&queue->buf[0x800] & 0xFFFFFFF) | 0x20000000);
    queue->aEnd = (struct sSifReq *)(((int)&queue->buf[0xA00] & 0xFFFFFFF) | 0x20000000);
    queue->b = (struct sSifRes *)(((int)&queue->buf[0xA00] & 0xFFFFFFF) | 0x20000000);
    queue->bEnd = (struct sSifRes *)(((int)&queue->buf[0xC00] & 0xFFFFFFF) | 0x20000000);
    queue->payload = (char *)(((int)&queue->buf[0xC00] & 0xFFFFFFF) | 0x20000000);
    queue->payloadEnd = (char *)(((int)&queue->buf[0x4C00] & 0xFFFFFFF) | 0x20000000);
    queue->dmaIds = (int *)&queue->buf[19456];
    queue->dmaIdsEnd = (int *)&queue->buf[19520];
    queue->c = (struct sSifCb *)&queue->buf[19520];
    queue->area4D40 = &queue->buf[19776];
    size = 0x40;
    size += (queue->end - queue->beg) * sizeof(struct sSifEnt);
    size += (queue->aEnd - queue->a) * sizeof(struct sSifReq);
    size += (queue->bEnd - queue->b) * sizeof(struct sSifRes);
    size += queue->payloadEnd - queue->payload;
    size += (queue->dmaIdsEnd - queue->dmaIds) * sizeof(int);
    queue->iopBase = sceSifAllocIopHeap(size);
    if (queue->iopBase == 0) return -2;
    iop = (queue->iopBase & 0xFFFFFFF) | 0xA0000000;
    queue->iopBase = iop;
    hdr.firstWord = queue->headerWord0;
    hdr.keyLimit = queue->keyLimit;
    hdr.v[0] = iop + 0x40;
    hdr.v[1] = hdr.v[0] + (queue->end - queue->beg) * sizeof(struct sSifEnt);
    hdr.v[2] = (int)queue->beg;
    hdr.v[3] = hdr.v[1];
    hdr.v[4] = hdr.v[3] + (queue->aEnd - queue->a) * sizeof(struct sSifReq);
    hdr.v[5] = (int)queue->a;
    hdr.v[6] = hdr.v[4];
    hdr.v[7] = hdr.v[6] + (queue->bEnd - queue->b) * sizeof(struct sSifRes);
    hdr.v[8] = (int)queue->b;
    hdr.v[9] = hdr.v[7];
    hdr.v[10] = hdr.v[9] + (queue->payloadEnd - queue->payload);
    hdr.v[11] = (int)queue->payload;
    hdr.v[12] = hdr.v[10];
    hdr.v[13] = hdr.v[12] + (queue->dmaIdsEnd - queue->dmaIds) * sizeof(int);
    queue->iopDir = hdr.v[0];
    queue->iopReqs = hdr.v[3];
    queue->iopRes = hdr.v[6];
    queue->iopPayload = hdr.v[9];
    FlushCache(0);
    dma.data = (int)&hdr;
    dma.addr = queue->iopBase;
    dma.size = 0x40;
    dma.mode = 0;
    id = sceSifSetDma_view(&dma, 1);
    if (id == 0) return -3;
    while (sceSifDmaStat(id) >= 0) {
    }
    dma.data = (int)queue->a;
    dma.addr = queue->iopReqs;
    dma.size = 0x200;
    dma.mode = 0;
    id = sceSifSetDma_view(&dma, 1);
    if (id == 0) return -4;
    while (sceSifDmaStat(id) >= 0) {
    }
    sceSifInitCmd();
    NetLib_addressCmdPacket.w = queue->iopBase;
    FlushCache(0);
    f5000_61B0(1, &NetLib_addressCmdPacket, NetLib_addressCmdPacket.b, 0, 0, 0);
    queue->nextKey = 1;
    queue->cnt = (queue->aEnd - queue->a);
    queue->tail = 1;
    queue->head = 1;
    queue->payloadSize = queue->payloadEnd - queue->payload;
    memset(&sema, 0, sizeof(sema));
    sema.init_count = 1;
    sema.max_count = 1;
    sema.option = 0;
    queue->sema = CreateSema_view(&sema);
    queue->sendAlarmId = -1;
    queue->pollAlarmId = -1;
    tp.func = NetLib_queueThread;
    tp.initPriority = 10;
    tp.stack = NetLib_queueThreadStack;
    tp.stackSize = 0x2000;
    tp.gpReg = &_gp;
    tp.option = 0;
    queue->threadId = CreateThread_view(&tp);
    if (queue->threadId <= 0) return -5;
    queue->intcHandlerId = AddIntcHandler2_view(2, NetLib_onCountInterrupt, -1, queue);
    EnableIntc(2);
    StartThread_view(queue->threadId, queue);
    NetLib_queueStartedFlag = 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_stopQueue);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* NetLib_queue: the SIF request queue (layout from every user in this unit). Requests a[] are sent, results b[] come
   back with the same key; c[] holds the completion callback (fn 0 = none, 1 = store result and wake th). */

/**
 * Stops the EE-IOP request queue: releases its alarms, removes the interrupt handler, terminates and deletes the queue
 * thread, deletes the semaphore and clears the started flag NetLib_queueStartedFlag.
 *
 * Nothing in retail calls it.
 *
 * @return 0
 */
int NetLib_stopQueue(void) {
    struct sSifQueue *queue = &NetLib_queue;
    if (queue->sendAlarmId >= 0) ReleaseAlarm(queue->sendAlarmId);
    if (queue->pollAlarmId >= 0) ReleaseAlarm(queue->pollAlarmId);
    RemoveIntcHandler(2, queue->intcHandlerId);
    TerminateThread(queue->threadId);
    DeleteThread(queue->threadId);
    DeleteSema(queue->sema);
    NetLib_queueStartedFlag = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/dirtylib", NetLib_isQueueStarted);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns whether the EE-IOP request queue has been started (NetLib_queueStartedFlag, set by NetLib_startQueue).
 *
 * @return the started flag
 */
int NetLib_isQueueStarted(void) {
    return NetLib_queueStartedFlag;
}
#endif
