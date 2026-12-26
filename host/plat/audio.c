// Host platform layer: plat/audio, the snd library's platform layer (docs/port/PLATFORM.md plat/audio, AUDIO.md).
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
// - The SPU2 voices (render kind 8: the FE's menu sounds) play on a software SPU2 (spu2.c) at its own 48 kHz, from
//   the RAM image the banks were downloaded into, driven as SNDDRV.IRX's SNDIOP_updatevoices drives them (RunVoices).
//   Its reverb takes libsd's presets, read at start from LIBSD.IRX on the user's disc (LoadReverbPresets).
// - The IOP-CPU voices (render kind 0x100: the board's sounds on surfaces above 3) play on iopcpu.c, SNDDRV.IRX's
//   software mixer, at 24 kHz, driven as its SNDIOP_updateiopvoices drives them (RunIopVoices).
// - The output is 48 kHz like the PS2's: the EE mixer's PCM (36 kHz) and the IOP-CPU mix (24 kHz) are resampled up
//   to it (Upsample), as the IOP does. TODO(plat/audio): DTS output (spdif mode 2) is not supported; the IOP-CPU
//   voices' effect (RPC 2) is not modelled (SSX 3 sends none).
// SNDPLATFORM_download / _downloadcomplete copy bank data at once: kind 8 into an SPU2 RAM image (gSpuRam), kind
// 0x100 into IOP RAM (plat/iop's image: the address is an IOP heap address).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _FILE_OFFSET_BITS 64        // the disc image passes 2 GB (LoadReverbPresets reads it)
#include "audioout.h"
#include "eekernel.h"
#include "hostlog.h"
#include "iop.h"
#include "iopcpu.h"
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

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>

void SNDDRV_buildIopCommandBuffer(void);
void* SNDMEMI_alloc(int size);
void SNDMEMI_free(void* block);
void MIX_create(struct MIXCONFIG* cfg);
void MIX_destroy(void);
void SNDDRV_mixvoicefree_view(void) __asm__("SNDDRV_mixvoicefree");     // the mixer's channel-over callback (the real init's choice)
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
extern unsigned int sndmixfastramleft;     // the mixer's share of the fast RAM (scratchpad), MIX_create
extern int SNDDRV_reverbWorkSizeTable[10];  // bytes of SPU2 RAM the reverb modes take (both cores' work areas)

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

/**
 * SPU2 sound RAM: the PS2's is 2 MB; the host's is raised to 4 MB (round R2C2, memory pc-raise-hardware-limits:
 * an imported track's course bank needs more than a race leaves free). SNDPLATFORM_memalloc hands out kind-8 memory
 * in 64-byte units counted in unsigned 16-bit fields (SNDDRV_state +0x1A98..+0x1A9E, the segment table), so the
 * allocator's end is unit 0xFFFF, the last 64 bytes unused; a voice key carries 23 address bits (8 MB). The game's
 * allocations are first fit from the bottom, so every one that fit in 2 MB keeps its address (AUDIO.md).
 */
#define SPU_RAM_SIZE 0x400000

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
 * the game units' views of it, src/ealib/snd/snddrv.c).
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

/** The SPU2 range, in 64-byte units: the real init's first usable unit and the end of the RAM (u16: 0xFFFF at most). */
#define SPU_FIRST_UNIT 321
#define SPU_END_UNIT ((SPU_RAM_SIZE >> 6) > 0xFFFF ? 0xFFFF : (SPU_RAM_SIZE >> 6))

#define SNDDRV_PRIORITY 6               // the real init's thread priority (above main 100, the CD reader 12)
#define HSYNC_NS 63556ull               // an EE alarm tick (plat/eekernel.c)
#define MAX_FRAMES 0x200                // one buffer at 48 kHz (the output rate), whatever the game's rate
#define SAFE_LOOP 0x5000                // the driver's silent self-looping blocks, below the banks (SPU_FIRST_UNIT)
#define SAFE_LOOP_END 0x5040            // a voice reading below this has ended (SNDIOP_updatevoices' reply)
#define VOICE_ADSR1 0x000F              // SNDDRV.IRX's envelope for every key-on: the fastest linear attack, sustain
#define VOICE_ADSR2 0x0005              // level 0xF held at the top, a linear release of 64 samples (1.3 ms)
#define EVOL_STEP 2048                  // the reverb return volume's ramp per tick (SNDIOP_checkspueffect)
#define RS_TAPS 32                      // the EE PCM upsampler's taps per phase (Upsample)
#define RS_PHASES 4                     // its phases: 48 kHz / gcd(48 kHz, 36 kHz)
#define PI 3.14159265358979323846
#define LATE_NS 100000000ull            // a tick this late resynchronises the clock instead of catching up

static int gThread;                     // SNDDRV_thread's id (0: none)
static int gTickOn;                     // the alarm chain runs
static uint64_t gClock0;                // host ns at buffer 0
static uint64_t gBufferNs;              // one buffer's duration
static unsigned long long gBuffers;     // buffers the IOP has received since gClock0
static int gRequested;                  // a request is out (signalled, not yet received)
static volatile int gHold;              // online rollback re-simulates: no request (PlatAudioHold)
static unsigned int gHeldTicks;         // driver ticks postponed by holds
// Round RJ (fork issue #17): an online client's catch-up out of sight plays no sound effects (PlatAudioMuteEffects)
static volatile int gFxMute;            // the effects' target: 1 muted
static volatile int gFxKeep[3] = {-1, -1, -1};  // the music's channels: their EE mixer voices play on (-1: none)
static float gFxBus = 1.0f;             // the SPU2 / IOP-CPU voices' gain at the last buffer's end (ramped)
static volatile float gFxEe = 1.0f;     // the other EE mixer voices' gain for the next slice (stepped a buffer)
static int gFx[MAX_FRAMES * 2];         // the SPU2 and IOP-CPU voices' mix of the buffer, before that gain
static double gFxSq, gOutSq;            // while not at full gain: the effects' squares (left out), the output's
static unsigned long long gFxN, gFxBufs;    // samples summed (per channel), buffers below full gain
static unsigned int gFxKept, gFxMuted;  // EE mixer voices seen playing while below full gain: kept, muted (masks)
static uint64_t gRequestedAt;           // when (host ns)
static uint64_t gTurnSum, gTurnMax;     // request -> received: the thread's latency plus its tick (the log)
static unsigned long long gLow;         // requests made because the device ran low (SDL)
static unsigned long long gDry;         // alarms that found the device's queue empty: an underrun (SDL)
static unsigned long long gFullEe;      // EE mixer PCM samples at full scale since the last 30 s report (the log)
static unsigned long long gFullOut;     // output samples at full scale since then (the log)
static unsigned long long gSent;        // buffers received in all (the log)
static long long gFirstSound = -1;      // the first buffer that was not silent
static int gOutFrames;                  // frames per buffer at the output rate (SPU2_RATE)
static short gOut[MAX_FRAMES * 2];      // interleaved stereo for the sink
static int gAcc[MAX_FRAMES * 2];        // the mix: the EE mixer's PCM (upsampled) plus the SPU2 voices
static int gSoloScratch[MAX_FRAMES * 2];    // where an engine SSX3_AUDIO_SOLO leaves out renders to
static int gSpu2 = -1;                  // the SPU2 voice engine is on (SSX3_SPU2=0: null; -1: not read yet)
static int gVoiceKey[SPU2_VOICES];      // the key each SPU2 voice was last keyed with (the driver's shadow)
static short gVoicePitch[SPU2_VOICES];  // the pitch and gain bytes last written (the driver's shadows)
static signed char gVoiceVol[SPU2_VOICES][2];
static uint64_t gDryMask, gWetMask;     // the dry / wet switches last written
static int gMixSet;                     // they have been written once
static int gReverbOk = -1;              // the presets were found on the disc (-1: not looked yet)
static short gReverbRegs[10][SPU2_REVERB_REGS];     // libsd's preset per reverb mode, from LIBSD.IRX
static unsigned int gReverbWords[10];   // each mode's work area in 16-bit words
static int gReverbMode;                 // the mode the reverb runs (the driver's shadow)
static int gReverbChanging;             // a new mode waits for the return volume to reach 0
static int gEvolNow[2];                 // the return volume now (ramped toward the block's levels)
static int gForceReverb = -2;           // SSX3_AUDIO_REVERB=mode: every voice wet, that mode (-1: off; -2: not read)
/** A polyphase upsampler to SPU2_RATE (UpsampleInit): the EE mixer's PCM, and the IOP-CPU voices' 24 kHz mix. */
typedef struct Upsampler {
    float kernel[RS_PHASES][RS_TAPS];   // the windowed-sinc taps per phase
    int l, m;                           // output / input rate ratio, reduced (36 kHz: 4 / 3; 24 kHz: 2 / 1)
    float hist[2][RS_TAPS + MAX_FRAMES];    // the input's last RS_TAPS samples, then this buffer's
} Upsampler;
static Upsampler gUpEe, gUpIop;         // the EE mixer's PCM; the IOP-CPU mix
static int gIopFrames;                  // the IOP-CPU mix's frames per buffer (256 at 24 kHz)
static int gIopMix[MAX_FRAMES * 2];     // the IOP-CPU voices at 24 kHz, interleaved left / right
static short gIopPcm[2][MAX_FRAMES];    // ... clamped and planar for the upsampler (left, right)
static int gIopKey[IOPCPU_VOICES];      // the key each IOP-CPU voice was last keyed with (the driver's shadow)
static short gIopPitch[IOPCPU_VOICES];  // the pitch, gain and send bytes last seen (the driver's shadows)
static signed char gIopVol[IOPCPU_VOICES][IOPCPU_CHANNELS];
static signed char gIopSend[IOPCPU_VOICES];
static int gIopActive[IOPCPU_VOICES];   // keyed and not seen ended (SNDDRV.IRX's per-voice flag)
static int gIopQuality = -1;            // the resample quality last set
static unsigned long long gIopOnAt[IOPCPU_VOICES];  // the buffer it was keyed in (the log)
static int gIopSendLogged;              // an effect send was logged once
static unsigned int gReplyAddr[SPU2_VOICES];        // the address last replied (the log)
static unsigned long long gVoiceOnAt[SPU2_VOICES];  // the buffer it was keyed in (the log)
static int gSolo = -1;                  // SSX3_AUDIO_SOLO: 1 only the EE mixer, 2 the SPU2 voices, 3 the IOP-CPU ones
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

/**
 * The host clock in ns (CLOCK_MONOTONIC, as plat/eekernel.c's). With SSX3_LOCKSTEP (round D1), the EE clock instead:
 * the buffer requests, and so the sound driver's runs, then come at fixed points of the game's work.
 */
static uint64_t NowNs(void)
{
    struct timespec ts;
    if (HostLockstep())
        return HostEeNowNs();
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
    int queued = HostLockstep() ? -1 : AudioOutQueued(), frames = gOutFrames;   // lockstep: no device clock
    struct { int pad[3]; int value; int mode; } command;    // the SIF command packet SNDDRV_handleSifCommand reads

    (void)id;
    (void)ticks;
    if (!gTickOn)
        return;
    if (gHold) {                        // the rollback re-simulates: look again in about 1 ms
        gHeldTicks++;
        iSetAlarm(16, TickAlarm, arg);
        return;
    }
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

int PlatAudioHold(int hold)
{
    if (hold && gRequested)
        return 0;                       // the thread has a tick to finish (interrupts come only at kernel calls)
    gHold = hold;
    return 1;
}

unsigned int PlatAudioHeldTicks(void)
{
    return gHeldTicks;
}

/**
 * The allocator's end of SPU2 RAM, in 64-byte units (SPU_END_UNIT). The game's SNDDRV_setupSpuReverb puts the reverb
 * work area at the top of the PS2's 2 MB and SNDDRV_clipFreeGap keeps every allocation below it; the host's reverb
 * runs in its own buffer (spu2.c), so hook spu_reverb_area moves that start to this end and the raised RAM is usable.
 */
unsigned int PlatAudioSpuEndUnit(void)
{
    return SPU_END_UNIT;
}

/** Reads @p size bytes at byte @p offset of the disc image @p f; 0 on success. */
static int ReadIso(FILE* f, unsigned char* buf, unsigned int size, unsigned long long offset)
{
    return fseeko(f, (off_t)offset, SEEK_SET) != 0 || fread(buf, 1, size, f) != size;
}

/**
 * Reads the file at ISO 9660 path @p path ("DIR/DIR/NAME", no version) from the user's disc image (SSX3_ISO); returns
 * a malloc'ed copy and its size in @p size, or NULL with @p why set.
 */
static unsigned char* ReadDiscFile(const char* path, unsigned int* size, const char** why)
{
    const char* iso = getenv("SSX3_ISO");
    FILE* f = iso ? fopen(iso, "rb") : NULL;
    unsigned char pvd[2048], *dir = NULL, *data = NULL;
    unsigned int lsn, len;

    *why = "the disc image (SSX3_ISO) does not open";
    if (!f)
        return NULL;
    *why = "no ISO 9660 volume";
    if (ReadIso(f, pvd, sizeof pvd, 16ull * 2048) || memcmp(pvd + 1, "CD001", 5))
        goto done;
    lsn = pvd[156 + 2] | pvd[156 + 3] << 8 | pvd[156 + 4] << 16 | (unsigned int)pvd[156 + 5] << 24;
    len = pvd[156 + 10] | pvd[156 + 11] << 8 | pvd[156 + 12] << 16 | (unsigned int)pvd[156 + 13] << 24;
    while (*path) {
        const char* end = strchr(path, '/');
        size_t n = end ? (size_t)(end - path) : strlen(path);
        unsigned int at = 0, found = 0;

        *why = "a directory does not read";
        free(dir);
        dir = len && len < (1u << 20) ? malloc(len) : NULL;
        if (!dir || ReadIso(f, dir, len, (unsigned long long)lsn * 2048))
            goto done;
        while (at + 33 < len && !found) {
            unsigned int rec = dir[at], nameLen = rec ? dir[at + 32] : 0;
            if (!rec) {                 // records never cross a sector: on to the next one
                at = (at / 2048 + 1) * 2048;
                continue;
            }
            if (nameLen >= n && !memcmp(dir + at + 33, path, n) && (nameLen == n || dir[at + 33 + n] == ';')) {
                lsn = dir[at + 2] | dir[at + 3] << 8 | dir[at + 4] << 16 | (unsigned int)dir[at + 5] << 24;
                len = dir[at + 10] | dir[at + 11] << 8 | dir[at + 12] << 16 | (unsigned int)dir[at + 13] << 24;
                found = 1;
            }
            at += rec;
        }
        *why = "not on the disc";
        if (!found)
            goto done;
        path += n + (end ? 1 : 0);
    }
    *why = "does not read";
    data = len && len < (1u << 20) ? malloc(len) : NULL;
    if (data && ReadIso(f, data, len, (unsigned long long)lsn * 2048)) {
        free(data);
        data = NULL;
    }
    *size = len;
done:
    free(dir);
    fclose(f);
    return data;
}

/** Little-endian 16 / 32-bit reads. */
static unsigned int Le16(const unsigned char* p)
{
    return p[0] | p[1] << 8;
}
static unsigned int Le32(const unsigned char* p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (unsigned int)p[3] << 24;
}

/**
 * Whether @p p (inside @p end) holds libsd's reverb table: 10 work-area sizes (words, in 8-byte units), then 10
 * records of 0x44 bytes, one per mode: a register mask word (0: all), then the 32 registers in preset order. Mode 0
 * has no input volume; modes 1..9 take the input at 0x8000 (vLIN / vRIN), have every address register inside their
 * work area, and their sizes match the EE driver's own table (SNDDRV_reverbWorkSizeTable: the size in bytes, plus
 * 0x20000 for the second core's area from mode 1 on).
 */
static int IsReverbTable(const unsigned char* p, const unsigned char* end)
{
    static const unsigned char addrRegs[] = { 0, 1, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
                                              26, 27, 28, 29 };
    int m, i;

    if (p + 40 + 10 * 0x44 > end)
        return 0;
    for (m = 0; m < 10; m++) {
        const unsigned char* rec = p + 40 + m * 0x44;
        unsigned int size = Le32(p + 4 * m);
        if (Le32(rec) != 0 || size * 8 + (m ? 0x20000u : 0) != (unsigned int)SNDDRV_reverbWorkSizeTable[m])
            return 0;
        if (Le16(rec + 4 + 2 * 30) != (m ? 0x8000u : 0) || Le16(rec + 4 + 2 * 31) != (m ? 0x8000u : 0))
            return 0;
        for (i = 0; m && i < (int)sizeof addrRegs; i++)
            if (Le16(rec + 4 + 2 * addrRegs[i]) >= size)
                return 0;
    }
    return 1;
}

/**
 * The SPU2 reverb's presets: SNDDRV.IRX sets the reverb with libsd's sceSdSetEffectAttr, whose per-mode register
 * table lives in LIBSD.IRX (not in the ELF). It is read here from the user's disc at start, found by its shape in
 * the module's .data (IsReverbTable; LIBSD.IRX of SLUS_207.72 holds it at .data + 0x38). Anything else turns the
 * reverb off, logged.
 */
static void LoadReverbPresets(void)
{
    const char* why = NULL;
    unsigned int size = 0, i, found = 0;
    unsigned char* irx = ReadDiscFile("DATA/MODULES/LIBSD.IRX", &size, &why);
    const unsigned char *data = NULL, *dataEnd = NULL, *p, *at = NULL;

    gReverbOk = 0;
    if (irx && size > 0x34 && !memcmp(irx, "\177ELF", 4)) {
        unsigned int shoff = Le32(irx + 0x20), shentsize = Le16(irx + 0x2E), shnum = Le16(irx + 0x30);
        unsigned int shstr = Le16(irx + 0x32), strOff = 0, strLen = 0;
        why = "no .data section";
        if (shoff + shnum * shentsize <= size && shstr < shnum) {
            strOff = Le32(irx + shoff + shstr * shentsize + 16);
            strLen = Le32(irx + shoff + shstr * shentsize + 20);
        }
        for (i = 0; strOff + strLen <= size && strLen && i < shnum; i++) {
            const unsigned char* sh = irx + shoff + i * shentsize;
            unsigned int name = Le32(sh), off = Le32(sh + 16), len = Le32(sh + 20);
            if (off + len <= size && name + 6 <= strLen && !memcmp(irx + strOff + name, ".data", 6))
                data = irx + off, dataEnd = irx + off + len, why = "no reverb table in its .data";
        }
    } else if (irx) {
        why = "not an IOP module";
    }
    for (p = data; p && p + 40 <= dataEnd; p += 4)
        if (IsReverbTable(p, dataEnd))
            found++, at = p;
    if (found == 1) {
        for (i = 0; i < 10; i++) {
            unsigned int r;
            gReverbWords[i] = Le32(at + 4 * i) * 4;
            for (r = 0; r < SPU2_REVERB_REGS; r++)
                gReverbRegs[i][r] = (short)Le16(at + 40 + i * 0x44 + 4 + 2 * r);
        }
        gReverbOk = 1;
        HostLog("audio", "SPU2 reverb: libsd's presets from the disc's LIBSD.IRX (.data + 0x%x)",
                (unsigned int)(at - data));
    } else {
        HostLog("audio", "SPU2 reverb: off: LIBSD.IRX %s", found > 1 ? "has more than one reverb table" : why);
    }
    free(irx);
}

/**
 * Applies reverb mode @p mode to both cores as SNDDRV.IRX does through libsd's sceSdSetEffectAttr: the mode's preset
 * and work area (cleared); echo (7) and delay (8) instead rewrite only the delay-dependent registers from @p delay
 * and vWALL from @p feedback (libsd writes just those, the mask 0x0C011C80; the others keep their values).
 */
static void ApplyReverbMode(int mode, int delay, int feedback)
{
    short regs[SPU2_REVERB_REGS];
    unsigned int mask = 0;
    int c, d;

    if (mode < 0 || mode > 9)
        return;
    memcpy(regs, gReverbRegs[mode], sizeof regs);
    if (mode == 7 || mode == 8) {
        d = (delay + 1) << 5;
        regs[10] = (short)((d << 1) - regs[0]);     // mLSAME = (delay + 1) * 64 - dAPF1
        regs[11] = (short)(d - regs[1]);            // mRSAME = (delay + 1) * 32 - dAPF2
        regs[16] = (short)(regs[17] + d);           // dLSAME = dRSAME + (delay + 1) * 32
        regs[12] = (short)(regs[13] + d);           // mLCOMB1 = mRCOMB1 + ...
        regs[26] = (short)(regs[28] + d);           // mLAPF1 = mLAPF2 + ...
        regs[27] = (short)(regs[29] + d);           // mRAPF1 = mRAPF2 + ...
        regs[7] = (short)(feedback * 258);          // vWALL
        mask = 0x0C011C80;
    }
    for (c = 0; c < 2; c++)
        Spu2SetReverb(c, regs, mask, gReverbWords[mode], 1);
}

/** Moves @p now toward @p target by at most @p step. */
static int Toward(int now, int target, int step)
{
    return now < target ? (now + step < target ? now + step : target) : (now - step > target ? now - step : target);
}

/**
 * The reverb's part of a tick (SNDIOP_checkspueffect): the return volume follows the block's levels by 2048 a tick;
 * a new mode first takes it down to 0, then the mode is applied (its work area cleared) and the volume comes back.
 */
static void UpdateReverb(const struct VoiceBlock* vb)
{
    int mode = (signed char)vb->reverbMode, level[2] = { vb->reverbVol[0], vb->reverbVol[1] };

    if (gReverbOk < 0)
        LoadReverbPresets();
    if (gForceReverb >= 0) {
        mode = gForceReverb;
        level[0] = level[1] = 0x4000;
    }
    if (!gReverbOk)
        return;
    if (mode != gReverbMode) {
        gReverbMode = mode;
        gReverbChanging = 1;
    }
    if (gReverbChanging) {
        gEvolNow[0] = Toward(gEvolNow[0], 0, EVOL_STEP);
        gEvolNow[1] = Toward(gEvolNow[1], 0, EVOL_STEP);
        if (!gEvolNow[0] && !gEvolNow[1]) {
            ApplyReverbMode(mode, (signed char)vb->reverbDepth, (signed char)vb->reverbDelay);
            gReverbChanging = 0;
            if (gLogVoices > 0)
                HostLog("audio", "SPU2 reverb mode %d (delay %d, feedback %d)", mode, (signed char)vb->reverbDepth,
                        (signed char)vb->reverbDelay);
        }
    } else {
        gEvolNow[0] = Toward(gEvolNow[0], level[0], EVOL_STEP);
        gEvolNow[1] = Toward(gEvolNow[1], level[1], EVOL_STEP);
    }
    Spu2SetReverbVolume(gEvolNow[0], gEvolNow[1]);
}

/** A gain byte (SNDDRV_applyVolume's speakerGain * volume * 127) as the SPU2 volume the driver writes for it. */
static int SpuVolume(signed char b)
{
    return b >= 0 ? b * 258 : b * 256;      // the register's 15-bit field: b * 129, or (b << 7) & 0x7F80; times 2
}

/**
 * SNDDRV.IRX's part for the SPU2 voices, once per buffer, as its SNDIOP_updatevoices does it:
 * - the dry / wet masks set the voices' routing when they change; a changed pitch or gain byte is written (a gain
 *   change ramps over the buffer, as the driver's volume sweep takes about a tick);
 * - a new key keys the voice on: start address the key's, loop address the safe loop, the driver's fixed ADSR, the
 *   gains at once. A voice still sounding (envelope above 0) is keyed off instead and keyed on next tick;
 * - a cleared key keys the voice off.
 * Then the voices render into @p acc, and the reply echoes each key with its voice's address: the key's address on
 * the tick it was keyed, else 0 once the voice reads the safe loop (it has ended), else where it reads.
 * Without the engine (SSX3_SPU2=0) every keyed voice is reported ended at once.
 */
static void RunVoices(const struct VoiceBlock* vb, int* acc, int frames)
{
    int keyed[SPU2_VOICES], i;

    if (gSpu2 < 0) {
        gSpu2 = !getenv("SSX3_SPU2") || atoi(getenv("SSX3_SPU2")) != 0;
        if (gSpu2)
            Spu2Init(gSpuRam, SPU_RAM_SIZE);
        HostLog("audio", "SPU2 voices: %s", gSpu2 ? "software SPU2 (spu2.c)" : "null (SSX3_SPU2=0: ended at once)");
        gForceReverb = getenv("SSX3_AUDIO_REVERB") ? atoi(getenv("SSX3_AUDIO_REVERB")) : -1;
        if (gForceReverb > 9)
            gForceReverb = -1;
        if (gForceReverb >= 0)
            HostLog("audio", "SSX3_AUDIO_REVERB: every SPU2 voice sent to reverb mode %d", gForceReverb);
    }
    if (gSpu2 && (!gMixSet || vb->dryMask != gDryMask || (gForceReverb >= 0 ? ~0ull : vb->fxMask) != gWetMask)) {
        gMixSet = 1;
        gDryMask = vb->dryMask;
        gWetMask = gForceReverb >= 0 ? ~0ull : vb->fxMask;
        for (i = 0; i < SPU2_VOICES; i++)
            Spu2SetMix(i, (int)(gDryMask >> i) & 1, (int)(gWetMask >> i) & 1);
    }
    if (gSpu2)
        UpdateReverb(vb);
    for (i = 0; i < SPU2_VOICES; i++) {
        const struct SpuVoiceCmd* c = &vb->spu[i];
        unsigned int addr = (unsigned int)c->key & 0x7FFFFF;

        keyed[i] = 0;
        if (!gSpu2) {
            gVoiceKey[i] = c->key;
            continue;
        }
        if (c->pitch != gVoicePitch[i]) {
            Spu2SetPitch(i, (unsigned short)c->pitch);
            gVoicePitch[i] = c->pitch;
        }
        if (c->vol[0] != gVoiceVol[i][0] || c->vol[1] != gVoiceVol[i][1]) {
            // +6 is speaker 1's gain (left), +7 speaker 0's (right); AUDIO.md, "Channel order"
            Spu2SetVolume(i, SpuVolume(c->vol[0]), SpuVolume(c->vol[1]), 1);
            gVoiceVol[i][0] = c->vol[0];
            gVoiceVol[i][1] = c->vol[1];
        }
        if (c->key == gVoiceKey[i])
            continue;
        if (!addr) {
            Spu2KeyOff(i);
            gVoiceKey[i] = 0;
        } else if (Spu2Envelope(i)) {
            Spu2KeyOff(i);              // still sounding: off now, on next tick (the key stays unseen)
            keyed[i] = 1;
        } else {
            Spu2SetAdsr(i, VOICE_ADSR1, VOICE_ADSR2);
            Spu2SetVolume(i, SpuVolume(c->vol[0]), SpuVolume(c->vol[1]), 0);
            Spu2KeyOn(i, addr, SAFE_LOOP);
            gVoiceKey[i] = c->key;
            keyed[i] = 1;
        }
    }
    if (gSpu2)
        Spu2Render(acc, frames);
    for (i = 0; i < SPU2_VOICES; i++) {
        int key = vb->spu[i].key;
        unsigned int nax = gSpu2 ? Spu2Address(i) : 0;
        unsigned int addr = keyed[i] ? (unsigned int)key & 0x7FFFFF : nax < SAFE_LOOP_END ? 0 : nax;
        if (key && key != SNDDRV_state.replyIn.spu[i].key)
            gVoiceOnAt[i] = gSent;
        if (gLogVoices > 0 && key && !addr && gReplyAddr[i])
            HostLog("audio", "%7.2f s SPU2 voice %d: ended after %llu buffers", (double)gSent * frames / SPU2_RATE,
                    i, gSent - gVoiceOnAt[i] + 1);
        gReplyAddr[i] = key ? addr : 0;
        SNDDRV_state.replyIn.spu[i].key = key;
        SNDDRV_state.replyIn.spu[i].addr = (int)addr;
    }
}

/**
 * The IOP-CPU sample at IOP address @p addr (its 16-byte header, then the data), or NULL when the header or the data
 * it describes is not inside IOP RAM.
 */
static const unsigned char* IopSample(unsigned int addr)
{
    const unsigned char* h = IopRamPtr(addr, 16);
    int frames = h ? *(const int*)(h + 12) : 0;
    unsigned int bytes = !h ? 0 : h[1] == 8 ? 2u * frames : h[1] == 9 ? (unsigned int)frames : (frames + 27u) / 28 * 15;

    if (!h || frames < 0 || !IopRamPtr(addr, 16 + bytes))
        return NULL;
    return h;
}

/**
 * SNDDRV.IRX's part for the IOP-CPU voices, once per buffer, as its SNDIOP_updateiopvoices does it, then their mix:
 * - a new resample quality (the block's +0x13) is set; each voice's key is echoed in the reply;
 * - a changed pitch is set, and changed gain bytes set every channel's gain (b * 258, or b << 8 when negative), on a
 *   voice that plays;
 * - a new key stops the voice if it plays, then starts it on the sample at the key's IOP address (MIX_playinit,
 *   MIX_setpitch, the gains, MIX_play) with its position 0. A cleared key stops the voice: position -1;
 * - a voice that plays reports its position (MIX_getframe).
 * Then the voices render at 24 kHz into @p mix (@p frames frames, interleaved left / right). A voice whose one-shot
 * sample ran out frees itself as SNDIOP_mixvoicefree does: position -1.
 */
static void RunIopVoices(const struct VoiceBlock* vb, int* mix, int frames)
{
    const struct SNDSYSSET* set = &sndgs.sso.set;
    int channels = set->outputchannels + set->outputlfe, i, c;

    if (vb->iopResampleQuality != gIopQuality) {
        gIopQuality = vb->iopResampleQuality;
        IopCpuSetQuality(gIopQuality);
        HostLog("audio", "IOP-CPU voices: resample quality %d (%s)", gIopQuality, gIopQuality >= 25 ? "linear" :
                "nearest");
    }
    if (channels > IOPCPU_CHANNELS)
        channels = IOPCPU_CHANNELS;
    for (i = 0; i < set->voicesiopcpu && i < IOPCPU_VOICES; i++) {
        const struct IopVoiceCmd* cmd = &vb->iop[i];
        int changed = 0;

        SNDDRV_state.replyIn.iop[i].key = cmd->key;
        if (cmd->pitch != gIopPitch[i]) {
            gIopPitch[i] = cmd->pitch;
            if (gIopActive[i])
                IopCpuSetPitch(i, (unsigned short)cmd->pitch);
        }
        for (c = 0; c < channels; c++) {
            changed |= cmd->vol[c] != gIopVol[i][c];
            gIopVol[i][c] = cmd->vol[c];
        }
        if (changed && gIopActive[i])
            for (c = 0; c < channels; c++)
                IopCpuSetGain(i, c, SpuVolume(gIopVol[i][c]));
        if (cmd->fxsend[0] != gIopSend[i]) {
            gIopSend[i] = cmd->fxsend[0];
            if (gIopSend[i] && !gIopSendLogged++)
                HostLog("audio", "IOP-CPU voice %d: effect send %d: no IOP effect (RPC 2) here, dry only", i,
                        gIopSend[i]);
        }
        if (cmd->key != gIopKey[i]) {
            gIopKey[i] = cmd->key;
            if (gIopActive[i])
                IopCpuStop(i);
            gIopActive[i] = 0;
            if ((unsigned int)cmd->key & 0x7FFFFF) {
                const unsigned char* sample = IopSample((unsigned int)cmd->key & 0x7FFFFF);
                for (c = 0; c < channels; c++)
                    IopCpuSetGain(i, c, SpuVolume(gIopVol[i][c]));
                IopCpuSetPitch(i, (unsigned short)cmd->pitch);
                gIopActive[i] = sample && IopCpuKeyOn(i, sample);
                gIopOnAt[i] = gSent;
                if (gLogVoices > 0 && gIopActive[i])
                    HostLog("audio", "%7.2f s IOP-CPU voice %d: sample at IOP 0x%06x: format %d, %d frames, sustain "
                            "%d..%d", (double)gSent * gOutFrames / SPU2_RATE, i, (unsigned int)cmd->key & 0x7FFFFF,
                            sample[1], *(const int*)(sample + 12), *(const int*)(sample + 4),
                            *(const int*)(sample + 8));
                SNDDRV_state.replyIn.iop[i].pos = 0;
            } else {
                SNDDRV_state.replyIn.iop[i].pos = -1;
            }
        }
        if (gIopActive[i])
            SNDDRV_state.replyIn.iop[i].pos = IopCpuPosition(i) > 0 ? IopCpuPosition(i) : 0;
    }
    IopCpuRender(mix, frames);
    for (i = 0; i < set->voicesiopcpu && i < IOPCPU_VOICES; i++) {
        if (gIopActive[i] && IopCpuPosition(i) < 0) {
            gIopActive[i] = 0;
            SNDDRV_state.replyIn.iop[i].pos = -1;
            if (gLogVoices > 0)
                HostLog("audio", "%7.2f s IOP-CPU voice %d: ended after %llu buffers",
                        (double)gSent * gOutFrames / SPU2_RATE, i, gSent - gIopOnAt[i] + 1);
        }
    }
}

/**
 * Sets up @p u from @p rate (24 / 36 / 48 kHz) to SPU2_RATE: a polyphase windowed sinc (Blackman, RS_TAPS taps per
 * phase, cut off at 0.45 of the input rate), one phase per output position between input samples.
 */
static void UpsampleInit(Upsampler* u, int rate)
{
    int a = SPU2_RATE, b = rate, p, k;

    while (b) {
        int t = a % b;
        a = b;
        b = t;
    }
    u->l = SPU2_RATE / a;
    u->m = rate / a;
    if (u->l > RS_PHASES)
        HostFatal("audio", "output rate %d: the upsampler takes 24 / 36 / 48 kHz", rate);
    for (p = 0; p < u->l; p++) {
        double sum = 0;
        for (k = 0; k < RS_TAPS; k++) {
            double d = k + 1 - RS_TAPS / 2 - (double)p / u->l, x = 0.9 * d, h = d / (RS_TAPS / 2);
            double w = fabs(h) < 1 ? 0.42 + 0.5 * cos(PI * h) + 0.08 * cos(2 * PI * h) : 0;
            u->kernel[p][k] = (float)((x == 0 ? 1 : sin(PI * x) / (PI * x)) * w);
            sum += u->kernel[p][k];
        }
        for (k = 0; k < RS_TAPS; k++)
            u->kernel[p][k] = (float)(u->kernel[p][k] / sum);
    }
    memset(u->hist, 0, sizeof u->hist);
}

/**
 * Upsamples @p l / @p r (@p frames frames at @p u's input rate) to SPU2_RATE and adds the result into @p acc
 * (gOutFrames frames, interleaved), as the IOP resamples the EE's PCM and its own mix for the SPU2; it lags by
 * RS_TAPS / 2 input samples.
 */
static void Upsample(Upsampler* u, const short* l, const short* r, int frames, int* acc)
{
    int c, n, k;

    for (c = 0; c < 2; c++) {
        float* h = u->hist[c];
        const short* in = c ? r : l;
        for (n = 0; n < frames; n++)
            h[RS_TAPS + n] = in[n];
        for (n = 0; n < gOutFrames; n++) {
            int base = n * u->m / u->l, p = n * u->m % u->l;
            const float* w = u->kernel[p];
            const float* x = &h[base + 1];
            float s = 0;
            for (k = 0; k < RS_TAPS; k++)
                s += w[k] * x[k];
            acc[2 * n + c] += (int)lrintf(s);
        }
        memmove(h, h + frames, RS_TAPS * sizeof *h);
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
 * Counts the samples of @p pcm (@p n of them) at full scale, -32768 or 32767. The EE mixer's PCM is clamped there by
 * the game's own float-to-16-bit stage (SFILTER_ft16), as on a PS2: AUDIO.md, "The race mix's clipping".
 */
static unsigned FullScale(const short* pcm, int n)
{
    unsigned count = 0;
    int i;

    for (i = 0; i < n; i++)
        count += pcm[i] == 32767 || pcm[i] == -32768;
    return count;
}

/** The bits set in @p m. */
static int Bits(unsigned int m)
{
    int n = 0;
    for (; m; m &= m - 1)
        n++;
    return n;
}

/** dBFS of a mean square @p sq over @p n samples (-200 for none). */
static double Dbfs(double sq, unsigned long long n)
{
    return n && sq > 0.0 ? 10.0 * log10(sq / (double)n / (32768.0 * 32768.0)) : -200.0;
}

void PlatAudioMuteEffects(int on, const int* keep)
{
    int i, same = 1;

    for (i = 0; i < 3; i++)
        same &= gFxKeep[i] == (on ? keep[i] : -1);
    if (on && !same)
        HostLog("audio", "the sound effects' mute keeps the channels 0x%x (the song), 0x%x (its overlay) and 0x%x "
                "(the loading screen's loop)", (unsigned)keep[0], (unsigned)keep[1], (unsigned)keep[2]);
    for (i = 0; i < 3; i++)
        gFxKeep[i] = on ? keep[i] : -1;
    if (on == gFxMute)
        return;
    gFxMute = on;
    if (on)
        HostLog("audio", "the sound effects muted: the SPU2 and IOP-CPU voices, and the EE mixer's but the music's, "
                "fade out over 43 ms; the voices run on");
    else
        HostLog("audio", "the sound effects restored: they fade in over 43 ms");
}

int PlatAudioEffectsMuted(void)
{
    return gFxMute;
}

/**
 * Round RJ: EE mixer voice @p voice plays the music: a channel with the kept handle has it among its platform voices
 * (the EE mixer's follow the SPU2's and the IOP-CPU's).
 */
static int IsMusicVoice(int voice)
{
    const struct SNDSYSSET* set = &sndgs.sso.set;
    const int v = set->voicesspu + set->voicesiopcpu + voice;
    int k, j;

    if ((gFxKeep[0] < 0 && gFxKeep[1] < 0 && gFxKeep[2] < 0) || voice < 0 || voice >= set->voicesmaincpu
        || !sndgs.chan)
        return 0;
    for (k = 0; k < sndgs.voicestotal; k++) {
        const struct CHANPUB* c = &sndgs.chan[k];
        if (c->handle < 0 || (c->handle != gFxKeep[0] && c->handle != gFxKeep[1] && c->handle != gFxKeep[2]))
            continue;
        for (j = 0; j < c->numchan && j < 6; j++) {
            if (c->voices[j] == v)
                return 1;
        }
    }
    return 0;
}

extern struct {
    float f0000[0x600];
    int f1800;
} MIX_fxSendBuffer;                     // the EE mixer's effect send (its slice clears the idle count at +0x1800)

int PlatAudioMixVoice(int voice, int frames, int offset)
{
    const float g = gFxEe;
    struct SNDMIXVOICE* v;
    int i;

    if (g >= 1.0f || IsMusicVoice(voice))
        return 0;                       // mixed as always
    v = &sndmix.smv[voice];
    v->lastmixed *= g > 0.0f ? g : 0.0f;    // round AU: a muted voice's stop fades out no level it never had
    if (g <= 0.0f || !sndmix.mix)
        return 1;                       // muted: the frames are pulled (the voice runs on), none is added
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        if (v->drybusgain[i] != 0.0f)
            sndmix.mix(frames, sndmix.ptempbuf[1], sndmix.pmixbuf[i] + offset, v->drybusgain[i] * g);
    }
    if (sndmix.unk_0F[0] != 0 && v->wetbusgain[0] != 0.0f) {
        sndmix.mix(frames, sndmix.ptempbuf[1], MIX_fxSendBuffer.f0000 + offset, v->wetbusgain[0] * g);
        MIX_fxSendBuffer.f1800 = 0;
    }
    return 1;
}

extern void MIXI_interpolatemix(float* input, float* accum, float from, float to);

/**
 * SNDMIXI_volramp's adds (its 16 pulled frames in the temp buffer: each bus from its last gain to its target, or at
 * the target when unchanged) at @p g times those gains.
 */
static void RampAdd(struct SNDMIXVOICE* v, float g)
{
    float* in = sndmix.ptempbuf[1];
    int i;

    if (sndmix.unk_0F[0] != 0) {
        if (v->wetbusgainprev[0] != v->wetbusgain[0])
            MIXI_interpolatemix(in, MIX_fxSendBuffer.f0000, v->wetbusgainprev[0] * g, v->wetbusgain[0] * g);
        else if (v->wetbusgain[0] != 0.0f)
            sndmix.mix(16, in, MIX_fxSendBuffer.f0000, v->wetbusgain[0] * g);
    }
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        if (v->drybusgainprev[i] != v->drybusgain[i])
            MIXI_interpolatemix(in, sndmix.pmixbuf[i], v->drybusgainprev[i] * g, v->drybusgain[i] * g);
        else if (v->drybusgain[i] != 0.0f)
            sndmix.mix(16, in, sndmix.pmixbuf[i], v->drybusgain[i] * g);
    }
}

int PlatAudioMixRamp(struct SNDMIXVOICE* v)
{
    const float g = gFxEe;
    int i;

    if (g >= 1.0f || !sndmix.smv || IsMusicVoice((int)(v - sndmix.smv)))
        return 0;                       // ramped as always
    if (g > 0.0f && sndmix.mix)
        RampAdd(v, g);
    if (sndmix.unk_0F[0] != 0)
        v->wetbusgainprev[0] = v->wetbusgain[0];    // the gains where the ramp leaves them
    for (i = 0; i < sndmix.mc.outputchannels; i++)
        v->drybusgainprev[i] = v->drybusgain[i];
    v->lastmixed *= g > 0.0f ? g : 0.0f;
    return 1;
}

/**
 * Round RJ: adds the SPU2 and IOP-CPU voices' mix (gFx) to the output at the effects' gain, ramped a quarter a buffer
 * toward PlatAudioMuteEffects' target, linearly over the buffer's @p frames; the EE mixer's other voices take the
 * buffer's end gain at the next slice (PlatAudioMixVoice). @return 1 while below full gain (the levels are summed)
 */
static int MixEffects(int frames)
{
    const float target = gFxMute ? 0.0f : 1.0f, from = gFxBus;
    const float to = from < target ? (from + 0.25f < target ? from + 0.25f : target)
                                   : (from - 0.25f > target ? from - 0.25f : target);
    const struct SNDSYSSET* set = &sndgs.sso.set;
    int i;

    if (from >= 1.0f && to >= 1.0f) {
        for (i = 0; i < 2 * frames; i++)
            gAcc[i] += gFx[i];
        return 0;
    }
    if (!gFxBufs)
        gFxKept = gFxMuted = 0;         // the EE mixer's voices the mute meets (the log line at its end)
    for (i = 0; i < sndmix.mc.inputchannels && i < set->voicesmaincpu && i < 32; i++) {
        if (sndmix.smv && sndmix.smv[i].status == 2) {
            if (IsMusicVoice(i))
                gFxKept |= 1u << i;
            else
                gFxMuted |= 1u << i;
        }
    }
    for (i = 0; i < frames; i++) {
        const float g = from + (to - from) * (float)(i + 1) / (float)frames;
        gFxSq += (double)gFx[2 * i] * gFx[2 * i] + (double)gFx[2 * i + 1] * gFx[2 * i + 1];
        gAcc[2 * i] += (int)lrintf((float)gFx[2 * i] * g);
        gAcc[2 * i + 1] += (int)lrintf((float)gFx[2 * i + 1] * g);
    }
    gFxN += 2u * (unsigned)frames;
    gFxBufs++;
    gFxBus = to;
    gFxEe = to;
    return 1;
}

/**
 * The IOP's side of one tick: the command buffer SNDDRV_thread has just sent. Answers the voice block and hands the
 * PCM blocks to the sink as left / right. Block i is speaker i of the speaker layout, and the stereo layout's
 * speaker 0 is the right one (AUDIO.md, "Channel order"): block 1 is left, block 0 right.
 */
static void IopReceive(void)
{
    int frames = gOutFrames, i, loud = 0, summing;
    const short* r = SNDDRV_state.pcm[0];
    const short* l = SNDDRV_state.pcm[1] ? SNDDRV_state.pcm[1] : r;
    uint64_t turn = gRequested ? NowNs() - gRequestedAt : 0;

    LogVoiceStarts(SNDDRV_state.voiceBlock);
    gFullEe += FullScale(r, SNDDRV_state.frameLength) + (l != r ? FullScale(l, SNDDRV_state.frameLength) : 0);
    if (gSolo < 0) {
        const char* solo = getenv("SSX3_AUDIO_SOLO");
        gSolo = !solo ? 0 : !strcmp(solo, "ee") ? 1 : !strcmp(solo, "spu2") ? 2 : !strcmp(solo, "iop") ? 3 : 0;
    }
    memset(gAcc, 0, sizeof gAcc);
    memset(gSoloScratch, 0, sizeof gSoloScratch);
    memset(gFx, 0, sizeof gFx);
    Upsample(&gUpEe, l, r, SNDDRV_state.frameLength, gSolo && gSolo != 1 ? gSoloScratch : gAcc);
    memset(gIopMix, 0, sizeof gIopMix);
    RunIopVoices(SNDDRV_state.voiceBlock, gIopMix, gIopFrames);
    for (i = 0; i < gIopFrames; i++) {
        gIopPcm[0][i] = (short)(gIopMix[2 * i] > 32767 ? 32767 : gIopMix[2 * i] < -32768 ? -32768 : gIopMix[2 * i]);
        gIopPcm[1][i] = (short)(gIopMix[2 * i + 1] > 32767 ? 32767 : gIopMix[2 * i + 1] < -32768 ? -32768
                                : gIopMix[2 * i + 1]);
    }
    Upsample(&gUpIop, gIopPcm[0], gIopPcm[1], gIopFrames, gSolo && gSolo != 3 ? gSoloScratch : gFx);
    RunVoices(SNDDRV_state.voiceBlock, gSolo && gSolo != 2 ? gSoloScratch : gFx, frames);
    summing = MixEffects(frames);       // round RJ: the effects' voices at the mute's gain
    for (i = 0; i < 2 * frames; i++) {
        int v = gAcc[i] > 32767 ? 32767 : gAcc[i] < -32768 ? -32768 : gAcc[i];
        gOut[i] = (short)v;
        loud |= v;
        if (summing)
            gOutSq += (double)v * v;
    }
    if (summing && gFxBus >= 1.0f) {
        HostLog("audio", "the sound effects back after %.2f s below full gain (%llu buffers): meanwhile the SPU2 and "
                "IOP-CPU voices %.1f dBFS (left out), the output %.1f dBFS (the music played on); the EE mixer's "
                "voices that played: %d kept (the music's), %d muted", (double)gFxBufs * frames / SPU2_RATE, gFxBufs,
                Dbfs(gFxSq, gFxN), Dbfs(gOutSq, gFxN), Bits(gFxKept), Bits(gFxMuted));
        gFxSq = gOutSq = 0.0;
        gFxN = gFxBufs = 0;
    }
    gFullOut += FullScale(gOut, 2 * frames);
    AudioOutWrite(gOut, frames);
    if (loud && gFirstSound < 0) {
        gFirstSound = (long long)gSent;
        HostLog("audio", "first sound in buffer %llu (%.2f s of output)", gSent, (double)gSent * frames / SPU2_RATE);
    }
    gSent++;
    gBuffers++;
    gRequested = 0;
    gTurnSum += turn;
    if (turn > gTurnMax)
        gTurnMax = turn;
    if (gSent % 2812 == 0) {            // every 30 s of output (93.75 buffers a second)
        HostLog("audio", "%llu buffers; request to receipt: mean %.2f ms, max %.2f ms; device: %llu early (low), "
                "%llu underrun checks", gSent, gTurnSum / 1e6 / (double)gSent, gTurnMax / 1e6, gLow, gDry);
        if (gFullEe || gFullOut)
            HostLog("audio", "full scale in the last 30 s: %llu samples of the EE mixer's PCM (the game's own clamp, "
                    "as on a PS2), %llu of the output", gFullEe, gFullOut);
        gFullEe = gFullOut = 0;
    }
}

/**
 * plat/iop's sceSifSetDma hands every transfer here first. The sound driver's per-tick command buffer (SNDDRV_thread's
 * descriptor D_0050C800) is "received" at once by the stand-in IOP (IopReceive): 1. Any other transfer: 0.
 */
int AudioSifDma(const void* descriptors)
{
    if (descriptors != (const void*)D_0050C800)
        return 0;
    if (!SNDDRV_state.started)
        HostFatal("audio", "the sound driver's SIF DMA before SNDPLATFORM_init");
    IopReceive();
    return 1;
}

/**
 * SNDDRV_callIopRpc(function, data, size): a SIF RPC call to SNDDRV.IRX. Function 0 (start, the init's 20-byte
 * parameters) and 1 (stop) belong to the real init / restore, which the host replaces; function 2 carries the IOP-CPU
 * voices' effect (SNDDRV_setupIopEffect: "FX" off, or a custom effect's data), which is not modelled (SSX 3 never
 * calls it in the FE or a race), so the call is logged and dropped instead of reaching the SIF RPC stub.
 */
void SNDDRV_callIopRpc(int rpcFunction, void* sendData, int sendSize)
{
    (void)sendData;
    HostLog("audio", "SNDDRV_callIopRpc(%d, %d bytes): no IOP effect engine; dropped", rpcFunction, sendSize);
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
    for (i = 0; i < SAFE_LOOP_END - SAFE_LOOP; i += 16)
        gSpuRam[SAFE_LOOP + i + 1] = 7;     // the driver's safe loop: silent blocks, loop start + end + repeat
    SNDDRV_state.scratchSave = 0;
    SNDSYS_entercritical();
    SNDDRV_state.segments = SNDMEMI_alloc(set->maxbanks * 4);
    if (set->outputspdifmode & 2) {     // cPS2SoundManager::SetMode(3): DTS, 4 channels, 24 SPU2 voices
        HostLog("audio", "SNDPLATFORM_init: DTS output (spdif mode %d, %d channels) is not supported: PCM stereo "
                "instead", set->outputspdifmode, set->outputchannels + set->outputlfe);
        set->outputspdifmode = 1;
        set->outputchannels = 2;
        set->outputlfe = 0;
    }
    SNDDRV_state.frameLength = rate == 24000 ? 0x100 : rate == 36000 ? 0x180 : 0x200;
    SNDDRV_buildIopCommandBuffer();     // the real init passes the output rate, which the builder reads from sndgs
    UseCachedCommandBuffer();
    SNDDRV_state.voiceBlock->dryMask = 0xFFFFFFFFFFFFull;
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
            mc.chanovercallback = SNDDRV_mixvoicefree_view;
            MIX_create(&mc);
            break;
        }
    }
    if (set->fastramaddr && set->fastramsize - (int)sndmixfastramleft > SNDDRV_state.scratchSave)
        SNDDRV_state.scratchSave = (unsigned short)(set->fastramsize - (int)sndmixfastramleft);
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

    gOutFrames = SNDDRV_state.frameLength * SPU2_RATE / rate;  // 512: a buffer is 512 SPU2 samples at any rate
    UpsampleInit(&gUpEe, rate);
    gIopFrames = SNDDRV_state.frameLength * IOPCPU_RATE / rate;    // 256: the IOP mixes 24 kHz for the same span
    UpsampleInit(&gUpIop, IOPCPU_RATE);
    AudioOutOpen(SPU2_RATE, 2);
    gBufferNs = 1000000000ull * (uint64_t)SNDDRV_state.frameLength / (uint64_t)rate;
    gClock0 = NowNs();
    gBuffers = 0;
    gRequested = 0;
    gTickOn = 1;
    SetAlarm(1, TickAlarm, NULL);
    HostLog("audio", "SNDPLATFORM_init: %d Hz (output %d Hz), %d frames per buffer, %d output channels, voices %d EE "
            "mixer / %d IOP-CPU / %d SPU2, fast RAM save %d, update tick %s", rate, SPU2_RATE,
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
 * destination is an SPU2 address), kind 0x100 into IOP RAM (an IOP heap address, plat/iop's image).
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
        void* dst = byteCount >= 0 ? IopRamPtr((unsigned int)dstAddr, (unsigned int)byteCount) : NULL;
        if (!dst) {
            HostLog("audio", "SNDPLATFORM_download: IOP range 0x%x + 0x%x is outside its RAM; dropped",
                    dstAddr, byteCount);
            return 1;
        }
        memcpy(dst, (const void*)srcAddr, (size_t)byteCount);
    }
    return 1;
}

/** SNDPLATFORM_downloadcomplete: nonzero once an upload has finished, which with the copy done at once is always. */
int SNDPLATFORM_downloadcomplete(int key)
{
    (void)key;
    return 1;
}
