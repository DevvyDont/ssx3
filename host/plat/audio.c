// Host platform layer: plat/audio, the snd library's platform layer (notes/port/PLATFORM.md plat/audio, AUDIO.md).
//
// On the PS2, SNDPLATFORM_* drive EA's SNDDRV.IRX on the IOP (SIF RPC, IOP heap, SPU2 voices). The host replaces
// them at that seam (host/replaced_functions.txt). The driver here is the PS2 one minus the IOP:
// - SNDPLATFORM_init does the EE half of the real init: the EE-to-IOP command buffer (SNDDRV_buildIopCommandBuffer)
//   with the frame length, the reverb and speaker defaults, the sound-memory bookkeeping (the SPU2 segment table and
//   its limits, so banks load), the EE software mixer (MIX_create) that packet streams play on, the vblank update
//   tick, and the game's own sound thread SNDDRV_thread at its retail priority. It loads no IOP module, binds no RPC.
// - The IOP's half is played here. On the PS2 the IOP asks for the next buffer with a SIF command (mode 0: the
//   game's SNDDRV_handleSifCommand signals the thread's semaphore) whenever its output needs one; here an EE kernel
//   alarm does, at the output rate (the host clock, or the SDL device's queue on Windows). The thread then runs its
//   retail tick unchanged (the 94 Hz SNDSYSI_timerservice, the variable timer clients, the reply copy, ended voices,
//   MIX_audio into the buffer's PCM blocks) and ends with sceSifSetDma of the command buffer, which lands here:
//   IopReceive takes the voice block (the SPU2 / IOP-CPU voices' key, pitch and volume), answers with the 576-byte
//   reply the next tick reads, mixes the SPU2 voices into the PCM and sends it to the output sink (audioout.c:
//   null, WAV, SDL3).
// - The SPU2 voices (render kind 8: the FE's menu sounds) play on a software SPU2 (spu2.c) from the RAM image the
//   banks were downloaded into. TODO(plat/audio): the IOP-CPU voices (render kind 0x100; reported ended at once), the
//   SPU2 reverb (the fx mask), the SPU2's ADSR; DTS output (spdif mode 2) is not supported.
// SNDPLATFORM_download / _downloadcomplete copy bank data at once: kind 8 into an SPU2 RAM image (gSpuRam), kind
// 0x100 into the IOP heap block (host memory).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "audioout.h"
#include "hostlog.h"
#include "spu2.h"

// The game's declarations (sndgs, MIXCONFIG), seen as the game's host units see them (host_compile.py: -DSKIP_ASM
// -DHOST, warnings off).
#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ealib/snd.h"
#include "ealib/sfilter.h"
#pragma clang diagnostic pop

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void SNDDRV_buildIopCommandBuffer(void);
void* SNDMEMI_alloc(int size);
void SNDMEMI_free(void* block);
void MIX_create(struct MIXCONFIG* cfg);
void MIX_destroy(void);
void SNDDRV_mixvoicefree(void);     // the mixer's channel-over callback (the real init's choice)
void SNDDRV_thread(void);
int SNDDRV_vblankHandler(void);
void SNDDRV_handleSifCommand(void* command);
void SNDDRV_setSpuReverbLevels(int busIndex, int flags);
void SNDDRV_applyFxBus(int renderKind);
void SNDI_setDefaultSpeakerLayouts(void);
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
void* sceSifAllocIopHeap(unsigned int size);
extern char D_0050C800[];           // the SIF DMA descriptor of the command buffer, SNDDRV_thread's per-tick send
extern unsigned int D_00515D24;     // the mixer's share of the fast RAM (scratchpad), MIX_create

// The EE kernel (plat/eekernel.c; Sony's eekernel.h records, the fields used here).
typedef struct ThreadParam {
    int status;
    void (*entry)(void*);
    void* stack;
    int stackSize;
    void* gpReg;
    int initPriority;
    int currentPriority;
    unsigned int attr;
    unsigned int option;
    int waitType;
    int waitId;
    int wakeupCount;
} ThreadParam;
typedef struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    unsigned int attr;
    unsigned int option;
} SemaParam;
int CreateThread(ThreadParam* p);
int StartThread(int id, void* arg);
int TerminateThread(int id);
int DeleteThread(int id);
int GetThreadId(void);
int ChangeThreadPriority(int id, int priority);
int CreateSema(SemaParam* p);
int DeleteSema(int id);
int SetAlarm(unsigned short ticks, void (*handler)(int, unsigned short, void*), void* arg);
int iSetAlarm(unsigned short ticks, void (*handler)(int, unsigned short, void*), void* arg);
int AddIntcHandler(int cause, int (*handler)(int), int next);
int RemoveIntcHandler(int cause, int id);
int EnableIntc(int cause);
int DisableIntc(int cause);

/** SPU2 sound RAM is 2 MB; SNDPLATFORM_memalloc hands out kind-8 memory in 64-byte units below it. */
#define SPU_RAM_SIZE 0x200000

/**
 * The SPU2 RAM image: kind-8 sample data the banks upload (SNDPLATFORM_download). Heap, not .bss: the host image must
 * stay below the game arena (plat/mem.c).
 */
static unsigned char* gSpuRam;

/** One SPU2 voice's entry in the voice block (48 of them): written by the game's voice calls, read by the IOP. */
struct SpuVoiceCmd {
    int key;                        // 0x0 0: off; else the sample's SPU2 address | key-on sequence << 23
    short pitch;                    // 0x4 4.12 step at 48 kHz (SNDPLATFORM_setpitch, capped at 0x3FFF)
    signed char vol[2];             // 0x6 speaker 1 / speaker 0 gain * 127 (SNDDRV_applyVolume)
};

/** One IOP-CPU voice's entry (16 of them; render kind 0x100). */
struct IopVoiceCmd {
    int key;                        // 0x0 as SpuVoiceCmd.key, with the sample in the IOP heap
    short pitch;                    // 0x4 4.12 step at outputrateiopcpu (24 kHz)
    signed char vol[6];             // 0x6 per output channel, dry level folded in (SNDDRV_applyVolume)
    signed char fxsend[4];          // 0xC per effect bus (SNDPLATFORM_setfxlevel)
};

/** The command buffer's voice block (tag 3, 672 bytes; SNDDRV_state.voiceBlock). */
struct VoiceBlock {
    uint64_t fxMask;                // 0x000 SPU2 voices sent to the reverb (SNDPLATFORM_setfxlevel)
    uint64_t dryMask;               // 0x008 SPU2 voices heard dry (SNDDRV_applyDryLevel; init: all 48)
    unsigned char reverbMode;       // 0x010 SPU2 reverb type 0..9 (SNDDRV_setupSpuReverb)
    unsigned char reverbDepth;      // 0x011
    unsigned char reverbDelay;      // 0x012
    unsigned char iopResampleQuality; // 0x013 sndgs.sso.set.iopcpuresamplequality (the real init)
    short reverbVol[2];             // 0x014 the reverb's output levels (SNDDRV_setSpuReverbLevels)
    char pad18[8];
    struct SpuVoiceCmd spu[48];     // 0x020
    struct IopVoiceCmd iop[16];     // 0x1A0
};

/** The IOP's reply (576 bytes): SNDDRV_thread copies replyIn to reply at the start of each tick. */
struct IopReply {
    int status[15];                 // 0x000 not read on the EE side (found so far)
    struct { int key; int addr; } spu[48];  // 0x03C key echo; the voice's current SPU2 address, 0 once it ended
    struct { int key; int pos; } iop[16];   // 0x1BC key echo; the play position in samples, -1 once it ended
    int tail;                       // 0x23C
};

/**
 * SNDDRV_state, the fields plat/audio uses (a plain C struct, so the retail layout holds on the host; the offsets are
 * the game units' views of it, src/ealib/seg_2B4578.c).
 */
struct SndDrvState {
    char rpcSend[0x800];            // 0x000 the RPC send buffer (SNDDRV_callIopRpc)
    struct IopReply reply;          // 0x800 this tick's copy of the reply
    struct IopReply replyIn;        // 0xA40 where the IOP writes its reply (the init RPC passes this address)
    char rpcClient[0x30];           // 0xC80
    struct VoiceBlock* voiceBlock;  // 0xCB0 inside the command buffer
    int* header;                    // 0xCB4 tag 0: word 0 the tick stamp, word 1 the buffer's length
    int* trailer;                   // 0xCB8 tag 5: word 0 the tick stamp (the IOP's torn-read check)
    char padCBC[0xE88 - 0xCBC];
    struct { int iopBlock; int pad04; int f08; int pad0C; } port[1];  // 0xE88 a 4 KB IOP heap block
    char speakers[0x1A98 - 0xE98];  // 0xE98 96 x 0x20: per-voice speaker gains, sample start
    unsigned short numSegments;     // 0x1A98 SNDPLATFORM_memalloc's segment table in use
    unsigned short low;             // 0x1A9A first usable unit (64 bytes; the real init: 321)
    unsigned short high;            // 0x1A9C end of RAM (0x8000 units, 2 MB)
    unsigned short reverbStart;     // 0x1A9E start of the reverb work area (SNDDRV_setupSpuReverb)
    void* segments;                 // 0x1AA0 {start, size} pairs, maxbanks of them
    int sema;                       // 0x1AA4 SNDDRV_thread waits on it, once per buffer
    int vblankHandler;              // 0x1AA8 the vblank tick's handler id, or -1 (the thread counts instead)
    char pad1AAC;
    unsigned char started;          // 0x1AAD the thread mixes only when set
    unsigned short scratchSave;     // 0x1AAE bytes of fast RAM (scratchpad) the thread saves around its mix
    short frameLength;              // 0x1AB0 frames per buffer (0x100 / 0x180 / 0x200 at 24 / 36 / 48 kHz)
    unsigned short pos;             // 0x1AB2 SNDDRV_buildIopCommandBuffer's fill offset
    char* buf;                      // 0x1AB4 the command buffer (uncached view)
    int keySeq;                     // 0x1AB8 the key-on sequence (+= 0x800000 per voice)
    short* pcm[6];                  // 0x1ABC one PCM block per output channel, inside the command buffer
    char pad1AD4[0x1AF4 - 0x1AD4];
    char* dtsBlock;                 // 0x1AF4 tag 4 (DTS output only)
    char pad1AF8[0x1B38 - 0x1AF8];
    void* scratchBuf;               // 0x1B38 the fast-RAM save area
};
_Static_assert(offsetof(struct SndDrvState, voiceBlock) == 0xCB0, "SNDDRV_state layout");
_Static_assert(offsetof(struct SndDrvState, numSegments) == 0x1A98, "SNDDRV_state layout");
_Static_assert(offsetof(struct SndDrvState, pcm) == 0x1ABC, "SNDDRV_state layout");
_Static_assert(offsetof(struct SndDrvState, dtsBlock) == 0x1AF4, "SNDDRV_state layout");
_Static_assert(offsetof(struct SndDrvState, scratchBuf) == 0x1B38, "SNDDRV_state layout");
_Static_assert(sizeof(struct VoiceBlock) == 672 && sizeof(struct IopReply) == 576, "voice block / reply");
extern struct SndDrvState SNDDRV_state;

/** The real init's SPU2 range, in 64-byte units: the first usable unit and the end of the 2 MB RAM. */
#define SPU_FIRST_UNIT 321
#define SPU_END_UNIT (SPU_RAM_SIZE >> 6)

#define SNDDRV_PRIORITY 6               // the real init's thread priority (above main 100, the CD reader 12)
#define HSYNC_NS 63556ull               // an EE alarm tick (plat/eekernel.c)
#define MAX_FRAMES 0x200                // the longest buffer (48 kHz)
#define LATE_NS 100000000ull            // a tick this late resynchronises the clock instead of catching up

static int gThread;                     // SNDDRV_thread's id (0: none)
static int gTickOn;                     // the alarm chain runs
static uint64_t gClock0;                // host ns at buffer 0
static uint64_t gBufferNs;              // one buffer's duration
static unsigned long long gBuffers;     // buffers the IOP has received since gClock0
static int gRequested;                  // a request is out (signalled, not yet received)
static uint64_t gRequestedAt;           // when (host ns)
static uint64_t gTurnSum, gTurnMax;     // request -> received: the thread's latency plus its tick (the log)
static unsigned long long gLow;         // requests made because the device ran low (SDL)
static unsigned long long gDry;         // alarms that found the device's queue empty: an underrun (SDL)
static unsigned long long gSent;        // buffers received in all (the log)
static long long gFirstSound = -1;      // the first buffer that was not silent
static short gOut[MAX_FRAMES * 2];      // interleaved stereo for the sink
static int gAcc[MAX_FRAMES * 2];        // the mix: the EE mixer's PCM plus the SPU2 voices
static int gSoloScratch[MAX_FRAMES * 2];    // where the voices go when SSX3_AUDIO_SOLO=ee leaves them out
static int gSpu2 = -1;                  // the SPU2 voice engine is on (SSX3_SPU2=0: null; -1: not read yet)
static int gVoiceKey[SPU2_VOICES];      // the key each SPU2 voice was last keyed with
static unsigned long long gVoiceOnAt[SPU2_VOICES];  // the buffer it was keyed in (the log)
static int gSolo = -1;                  // SSX3_AUDIO_SOLO: 1 only the EE mixer, 2 only the SPU2 voices (0: both)
static int gLogVoices = -1;             // SSX3_AUDIO_LOG=1: log each voice start (-1: not read yet)
static int gPrevSpuKey[48], gPrevIopKey[16];
static char gPrevMixStatus[64];

/** @p p in the EE's cached view: the uncached mirror bit (0x20000000) cleared. */
static void* Cached(void* p)
{
    uintptr_t a = (uintptr_t)p;
    return (a & 0xF0000000u) == 0x20000000u ? (void*)(a & ~(uintptr_t)0x20000000u) : p;
}

/**
 * SNDDRV_buildIopCommandBuffer lays the command buffer out in the EE's uncached view (D_00512B80 | 0x20000000), so the
 * IOP's DMA sees the thread's writes without a cache flush. The host is coherent, and on Windows that view of .data /
 * .bss is emulated page by page (plat/mem.c: every access trapped, far too slow for a buffer the mixer writes 94
 * times a second), so the pointers into the buffer move to the cached view. Tag 2 (routemaincpufxtoiopcpu, unused
 * here: MIX_setFxSendOutput keeps its own pointer) stays where it is.
 */
static void UseCachedCommandBuffer(void)
{
    int i;

    SNDDRV_state.buf = Cached(SNDDRV_state.buf);
    SNDDRV_state.voiceBlock = Cached(SNDDRV_state.voiceBlock);
    SNDDRV_state.header = Cached(SNDDRV_state.header);
    SNDDRV_state.trailer = Cached(SNDDRV_state.trailer);
    SNDDRV_state.dtsBlock = Cached(SNDDRV_state.dtsBlock);
    for (i = 0; i < 6; i++)
        SNDDRV_state.pcm[i] = Cached(SNDDRV_state.pcm[i]);
}

/** The host clock in ns (CLOCK_MONOTONIC, as plat/eekernel.c's). */
static uint64_t NowNs(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

/**
 * The alarm chain: the IOP's "next buffer" request (SIF command mode 0) at the output rate. A buffer is due when the
 * host clock passes its time, or, with a device clock (SDL), when the device runs low; a device that has plenty
 * queued postpones the schedule instead. The handler signals through the game's SNDDRV_handleSifCommand and re-arms
 * itself for the next due time.
 */
static void TickAlarm(int id, unsigned short ticks, void* arg)
{
    uint64_t now = NowNs(), due;
    int queued = AudioOutQueued(), frames = SNDDRV_state.frameLength;
    struct { int pad[3]; int value; int mode; } command;    // the SIF command packet SNDDRV_handleSifCommand reads

    (void)id;
    (void)ticks;
    if (!gTickOn)
        return;
    due = gClock0 + gBuffers * gBufferNs;
    if (now > due + LATE_NS) {          // a long stall (a load, a breakpoint): drop the backlog
        gClock0 = now - gBuffers * gBufferNs;
        due = now;
    }
    if (queued == 0 && gSent > 0)
        gDry++;
    if (queued >= 0 && queued > 8 * frames && now >= due) {
        gClock0 += gBufferNs;           // the device is well ahead: wait one buffer
        due += gBufferNs;
    }
    if (!gRequested && (now >= due || (queued >= 0 && queued < 2 * frames))) {
        if (now < due)
            gLow++;
        command.value = (int)gBuffers;
        command.mode = 0;
        SNDDRV_handleSifCommand(&command);
        gRequested = 1;
        gRequestedAt = now;
        due += gBufferNs;
    }
    // a request the thread has not taken yet (it waits on the sound lock): look again in about 1 ms
    iSetAlarm(due > now + HSYNC_NS ? (unsigned short)((due - now) / HSYNC_NS) : gRequested ? 16 : 1, TickAlarm, arg);
}

/**
 * SNDDRV.IRX's part for the voices, once per buffer: the SPU2 voices follow the block (a new key keys the voice on
 * at the key's address, a cleared key keys it off; pitch and the dry gains every tick) and render into @p acc, and
 * the reply echoes each key with the voice's address, 0 once it has ended, so the next tick's SNDDRV_getEndedVoices
 * frees it. Without the engine (SSX3_SPU2=0) every keyed voice is reported ended at once. The IOP-CPU voices (render
 * kind 0x100) have no engine yet: reported ended at once (position -1).
 */
static void RunVoices(const struct VoiceBlock* vb, int* acc, int frames)
{
    int i;

    if (gSpu2 < 0) {
        gSpu2 = !getenv("SSX3_SPU2") || atoi(getenv("SSX3_SPU2")) != 0;
        if (gSpu2)
            Spu2Init(gSpuRam, SPU_RAM_SIZE);
        HostLog("audio", "SPU2 voices: %s", gSpu2 ? "software SPU2 (spu2.c)" : "null (SSX3_SPU2=0: ended at once)");
    }
    for (i = 0; i < SPU2_VOICES; i++) {
        int key = vb->spu[i].key, dry = (int)(vb->dryMask >> i) & 1;
        if (gSpu2) {
            if (key) {
                // the gain bytes: +6 is speaker 1's (left), +7 speaker 0's (right); AUDIO.md, "Channel order"
                Spu2SetPitch(i, (unsigned short)vb->spu[i].pitch);
                Spu2SetVolume(i, dry ? vb->spu[i].vol[0] / 127.0f : 0.0f, dry ? vb->spu[i].vol[1] / 127.0f : 0.0f);
            }
            if (key != gVoiceKey[i]) {
                if (key)
                    Spu2KeyOn(i, (unsigned int)key & 0x7FFFFF);
                else
                    Spu2KeyOff(i);
            }
        }
        gVoiceKey[i] = key;
    }
    if (gSpu2)
        Spu2Render(acc, frames, sndgs.sso.set.outputrate);
    for (i = 0; i < SPU2_VOICES; i++) {
        int key = vb->spu[i].key, addr = gSpu2 && key ? (int)Spu2Address(i) : 0;
        if (key && key != SNDDRV_state.replyIn.spu[i].key)
            gVoiceOnAt[i] = gSent;
        if (gLogVoices > 0 && key && !addr && SNDDRV_state.replyIn.spu[i].addr)
            HostLog("audio", "%7.2f s SPU2 voice %d: ended after %llu buffers", (double)gSent * frames /
                    sndgs.sso.set.outputrate, i, gSent - gVoiceOnAt[i] + 1);
        SNDDRV_state.replyIn.spu[i].key = key;
        SNDDRV_state.replyIn.spu[i].addr = addr;
    }
    for (i = 0; i < 16; i++) {
        SNDDRV_state.replyIn.iop[i].key = vb->iop[i].key;
        SNDDRV_state.replyIn.iop[i].pos = vb->iop[i].key ? -1 : 0;
    }
}

/**
 * SSX3_AUDIO_LOG=1: logs each voice that starts, per engine: an SPU2 or IOP-CPU key the block has not sent before
 * (its sample address, pitch, gains and the channel's rate), an EE mixer voice that has begun to play.
 */
static void LogVoiceStarts(const struct VoiceBlock* vb)
{
    const struct SNDSYSSET* set = &sndgs.sso.set;
    double t = (double)gSent * SNDDRV_state.frameLength / set->outputrate;
    int i;

    if (gLogVoices < 0)
        gLogVoices = getenv("SSX3_AUDIO_LOG") && atoi(getenv("SSX3_AUDIO_LOG")) > 0;
    if (!gLogVoices)
        return;
    for (i = 0; i < 48; i++) {
        if (vb->spu[i].key && vb->spu[i].key != gPrevSpuKey[i])
            HostLog("audio", "%7.2f s SPU2 voice %d: key on 0x%06x pitch 0x%04x vol %d/%d (%s%s), %d Hz", t, i,
                    vb->spu[i].key & 0x7FFFFF, (unsigned short)vb->spu[i].pitch, vb->spu[i].vol[0], vb->spu[i].vol[1],
                    (vb->dryMask >> i) & 1 ? "dry" : "", (vb->fxMask >> i) & 1 ? " fx" : "", sndgs.chan[i].samplerate);
        gPrevSpuKey[i] = vb->spu[i].key;
    }
    for (i = 0; i < 16; i++) {
        if (vb->iop[i].key && vb->iop[i].key != gPrevIopKey[i])
            HostLog("audio", "%7.2f s IOP-CPU voice %d: key on 0x%06x pitch 0x%04x, %d Hz", t, i,
                    vb->iop[i].key & 0x7FFFFF, (unsigned short)vb->iop[i].pitch,
                    sndgs.chan[set->voicesspu + i].samplerate);
        gPrevIopKey[i] = vb->iop[i].key;
    }
    for (i = 0; i < sndmix.mc.inputchannels && i < 64; i++) {
        int voice = set->voicesspu + set->voicesiopcpu + i;
        if (sndmix.smv[i].status == 2 && gPrevMixStatus[i] != 2)
            HostLog("audio", "%7.2f s EE mixer voice %d: plays, channel %d Hz, %d channel(s), render mode 0x%x", t, i,
                    sndgs.chan[voice].samplerate, sndgs.chan[voice].numchan, sndgs.chan[voice].rendermode);
        else if (sndmix.smv[i].status != 2 && gPrevMixStatus[i] == 2)
            HostLog("audio", "%7.2f s EE mixer voice %d: stops", t, i);
        gPrevMixStatus[i] = sndmix.smv[i].status;
    }
}

/**
 * The IOP's side of one tick: the command buffer SNDDRV_thread has just sent. Answers the voice block and hands the
 * PCM blocks to the sink as left / right. Block i is speaker i of the speaker layout, and the stereo layout's
 * speaker 0 is the right one (AUDIO.md, "Channel order"): block 1 is left, block 0 right.
 */
static void IopReceive(void)
{
    int frames = SNDDRV_state.frameLength, i, loud = 0;
    const short* r = SNDDRV_state.pcm[0];
    const short* l = SNDDRV_state.pcm[1] ? SNDDRV_state.pcm[1] : r;
    uint64_t turn = gRequested ? NowNs() - gRequestedAt : 0;

    if (frames > MAX_FRAMES)
        frames = MAX_FRAMES;
    LogVoiceStarts(SNDDRV_state.voiceBlock);
    if (gSolo < 0) {
        const char* solo = getenv("SSX3_AUDIO_SOLO");
        gSolo = !solo ? 0 : !strcmp(solo, "ee") ? 1 : !strcmp(solo, "spu2") ? 2 : 0;
    }
    for (i = 0; i < frames; i++) {
        gAcc[2 * i] = gSolo == 2 ? 0 : l[i];
        gAcc[2 * i + 1] = gSolo == 2 ? 0 : r[i];
    }
    if (gSolo == 1)
        memset(gSoloScratch, 0, sizeof gSoloScratch);
    RunVoices(SNDDRV_state.voiceBlock, gSolo == 1 ? gSoloScratch : gAcc, frames);
    for (i = 0; i < 2 * frames; i++) {
        int v = gAcc[i] > 32767 ? 32767 : gAcc[i] < -32768 ? -32768 : gAcc[i];
        gOut[i] = (short)v;
        loud |= v;
    }
    AudioOutWrite(gOut, frames);
    if (loud && gFirstSound < 0) {
        gFirstSound = (long long)gSent;
        HostLog("audio", "first sound in buffer %llu (%.2f s of output)", gSent,
                (double)gSent * frames / sndgs.sso.set.outputrate);
    }
    gSent++;
    gBuffers++;
    gRequested = 0;
    gTurnSum += turn;
    if (turn > gTurnMax)
        gTurnMax = turn;
    if (gSent % 2812 == 0)              // every 30 s of output at 36 kHz
        HostLog("audio", "%llu buffers; request to receipt: mean %.2f ms, max %.2f ms; device: %llu early (low), "
                "%llu underrun checks", gSent, gTurnSum / 1e6 / (double)gSent, gTurnMax / 1e6, gLow, gDry);
}

/**
 * sceSifSetDma(descriptors, count): an EE-to-IOP SIF DMA. The only transfer the host's IOP takes is the sound driver's
 * per-tick command buffer (SNDDRV_thread); it is "received" at once and returns a transfer id. Any other transfer has
 * no IOP behind it yet and stops the run with its name (the stub's behaviour).
 */
unsigned int sceSifSetDma(void* descriptors, int count)
{
    if (descriptors != (void*)D_0050C800 || !SNDDRV_state.started)
        HostFatal("iop", "sceSifSetDma(%p, %d): no IOP module takes this transfer", descriptors, count);
    IopReceive();
    return 1;
}

/**
 * SNDDRV_callIopRpc(function, data, size): a SIF RPC call to SNDDRV.IRX. Function 0 (start, the init's 20-byte
 * parameters) and 1 (stop) belong to the real init / restore, which the host replaces; function 2 carries the IOP-CPU
 * voices' effect (SNDDRV_setupIopEffect: "FX" off, or a custom effect's data), which has no engine yet, so the call
 * is logged and dropped instead of reaching the SIF RPC stub.
 */
void SNDDRV_callIopRpc(int rpcFunction, void* sendData, int sendSize)
{
    (void)sendData;
    HostLog("audio", "SNDDRV_callIopRpc(%d, %d bytes): no IOP effect engine yet; dropped", rpcFunction, sendSize);
}

/**
 * SNDPLATFORM_init: starts the platform sound driver; 0 is success. The real init's EE half (see the file comment),
 * in its order: buffers, reverb, sound-memory range, the thread's semaphore, the IOP heap block, the thread, the
 * effect buses, the EE mixer when a render mode mixes on the EE (rendermode bit 2), the fast-RAM save area, the
 * update tick (vblank, 16.68 ms on NTSC, unless an update period is set), the speaker layouts; then the host's
 * request clock and the output sink.
 */
int SNDPLATFORM_init(void)
{
    struct SNDSYSSET* set = &sndgs.sso.set;
    static SemaParam sema;
    static ThreadParam thread;
    int i, rate = set->outputrate;

    if (!gSpuRam)
        gSpuRam = calloc(1, SPU_RAM_SIZE);
    SNDDRV_state.scratchSave = 0;
    SNDSYS_entercritical();
    SNDDRV_state.segments = SNDMEMI_alloc(set->maxbanks * 4);
    SNDDRV_state.frameLength = rate == 24000 ? 0x100 : rate == 36000 ? 0x180 : 0x200;
    SNDDRV_buildIopCommandBuffer();     // the real init passes the output rate, which the builder reads from sndgs
    UseCachedCommandBuffer();
    SNDDRV_state.voiceBlock->dryMask = 0xFFFFFFFFFFFFull;
    if (set->outputspdifmode & 2) {
        HostLog("audio", "SNDPLATFORM_init: DTS output (spdif mode %d) is not supported: PCM stereo instead",
                set->outputspdifmode);
        set->outputspdifmode = 1;
    }
    SNDDRV_setSpuReverbLevels(0, 8);
    SNDDRV_state.voiceBlock->iopResampleQuality = set->iopcpuresamplequality;
    SNDDRV_state.low = SPU_FIRST_UNIT;
    SNDDRV_state.high = SPU_END_UNIT;
    SNDSYS_leavecritical();
    sema.maxCount = 1;
    sema.initCount = 0;
    SNDDRV_state.sema = CreateSema(&sema);
    if (!SNDDRV_state.port[0].iopBlock)
        SNDDRV_state.port[0].iopBlock = (int)(intptr_t)sceSifAllocIopHeap(0x1000);
    SNDDRV_state.port[0].f08 = 0;
    thread.entry = (void (*)(void*))SNDDRV_thread;
    thread.stackSize = 0x6000;
    thread.initPriority = SNDDRV_PRIORITY;
    gThread = CreateThread(&thread);
    StartThread(gThread, NULL);
    ChangeThreadPriority(GetThreadId(), 100);
    SNDDRV_applyFxBus(8);
    SNDDRV_applyFxBus(4);
    for (i = 0; i < set->numrendermodes; i++) {
        if (set->rendermode[i] & 4) {
            struct MIXCONFIG mc;
            mc.outputrate = rate;
            mc.inputchannels = set->voicesmaincpu;
            mc.outputchannels = set->outputchannels + set->outputlfe;
            mc.outputinterleaved = 0;
            mc.chanovercallback = SNDDRV_mixvoicefree;
            MIX_create(&mc);
            break;
        }
    }
    if (set->fastramaddr && set->fastramsize - (int)D_00515D24 > SNDDRV_state.scratchSave)
        SNDDRV_state.scratchSave = (unsigned short)(set->fastramsize - (int)D_00515D24);
    if (SNDDRV_state.scratchSave) {
        SNDSYS_entercritical();
        SNDDRV_state.scratchBuf = SNDMEMI_alloc(SNDDRV_state.scratchSave + 0x10);
        SNDSYS_leavecritical();
    }
    if (set->updateperiod == -1.0f) {
        sndgs.unk_1C4 = 16.683349609375f;   // NTSC (sceGsGetGParam's mode 2): the host is always NTSC
        DisableIntc(2);
        SNDDRV_state.vblankHandler = AddIntcHandler(2, (int (*)(int))SNDDRV_vblankHandler, 0);
        EnableIntc(2);
    } else {
        sndgs.unk_1C4 = 10.666666984558105f;
        SNDDRV_state.vblankHandler = -1;
    }
    SNDDRV_state.started = 1;
    SNDI_setDefaultSpeakerLayouts();

    AudioOutOpen(rate, 2);
    gBufferNs = 1000000000ull * (uint64_t)SNDDRV_state.frameLength / (uint64_t)rate;
    gClock0 = NowNs();
    gBuffers = 0;
    gRequested = 0;
    gTickOn = 1;
    SetAlarm(1, TickAlarm, NULL);
    HostLog("audio", "SNDPLATFORM_init: %d Hz, %d frames per buffer, %d output channels, voices %d EE mixer / %d "
            "IOP-CPU (null) / %d SPU2, fast RAM save %d, update tick %s", rate,
            SNDDRV_state.frameLength, set->outputchannels + set->outputlfe, set->voicesmaincpu, set->voicesiopcpu,
            set->voicesspu, SNDDRV_state.scratchSave, SNDDRV_state.vblankHandler >= 0 ? "vblank" : "per buffer");
    return 0;
}

/**
 * SNDPLATFORM_restore: shuts the platform sound driver down; 0 is success. Stops the request clock, the vblank tick
 * and the thread, then frees what the init allocated, as the real one does (without its wait for 10 more ticks).
 */
int SNDPLATFORM_restore(void)
{
    gTickOn = 0;
    if (SNDDRV_state.vblankHandler >= 0) {
        DisableIntc(2);
        if (RemoveIntcHandler(2, SNDDRV_state.vblankHandler) > 0)
            EnableIntc(2);
        SNDDRV_state.vblankHandler = -1;
    }
    if (gThread > 0) {
        TerminateThread(gThread);
        DeleteThread(gThread);
        gThread = 0;
    }
    DeleteSema(SNDDRV_state.sema);
    SNDDRV_state.started = 0;
    SNDSYS_entercritical();
    if (SNDDRV_state.scratchBuf) {
        SNDMEMI_free(SNDDRV_state.scratchBuf);
        SNDDRV_state.scratchBuf = NULL;
    }
    MIX_destroy();
    SNDMEMI_free(SNDDRV_state.segments);
    SNDSYS_leavecritical();
    HostLog("audio", "SNDPLATFORM_restore: %llu buffers sent", gSent);
    return 0;
}

/**
 * SNDPLATFORM_download: uploads sample data to sound memory; returns the transfer's handle. The real one queues it
 * for the driver thread (SNDDRV_queueUpload); here the copy is done at once: kind 8 into the SPU2 RAM image (the
 * destination is an SPU2 address), kind 0x100 into the IOP heap block (host memory, the destination is a pointer).
 */
int SNDPLATFORM_download(int playLoc, int srcAddr, int dstAddr, int byteCount)
{
    if (playLoc == 8) {
        if (!gSpuRam || dstAddr < 0 || byteCount < 0 || dstAddr + byteCount > SPU_RAM_SIZE) {
            HostLog("audio", "SNDPLATFORM_download: SPU2 range 0x%x + 0x%x is outside its RAM; dropped",
                    dstAddr, byteCount);
            return 1;
        }
        memcpy(gSpuRam + dstAddr, (const void*)srcAddr, (size_t)byteCount);
    } else {
        memcpy((void*)dstAddr, (const void*)srcAddr, (size_t)byteCount);
    }
    return 1;
}

/** SNDPLATFORM_downloadcomplete: nonzero once an upload has finished, which with the copy done at once is always. */
int SNDPLATFORM_downloadcomplete(int key)
{
    (void)key;
    return 1;
}
