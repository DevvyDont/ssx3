#ifndef EALIB_SNDDRV_H
#define EALIB_SNDDRV_H

// EA SND's PS2 driver (snddrv.c): the EE's side of the sound driver that runs on the IOP (SNDDRV.IRX). Once a buffer
// the sound thread fills a command buffer (tagged blocks: the voices' keys, pitches and volumes, the mixed PCM) and
// sends it by SIF DMA; the IOP answers with where each voice plays. On the PC host/plat/audio.c plays the IOP's part.
//
// The names are ours, from the functions of snddrv.c and the IOP module's reading of the same blocks
// (docs/port/AUDIO.md).
// On Tour's driver is the PSP's.

#include "layout.h"
#include "ealib/snd.h"
#include "sce/eekernel.h"
#include "sce/sifdev.h"

#ifndef __cplusplus
typedef struct SpuVoiceCmd SpuVoiceCmd;
typedef struct IopVoiceCmd IopVoiceCmd;
typedef struct VoiceBlock VoiceBlock;
typedef struct IopReply IopReply;
typedef struct SpuTransfer SpuTransfer;
typedef struct VoiceSpeakers VoiceSpeakers;
typedef struct SpuSegment SpuSegment;
typedef struct SndDrvState SndDrvState;
typedef struct SndIopInit SndIopInit;
typedef struct SndTransferCmd SndTransferCmd;
typedef struct SndIopCmd SndIopCmd;
#endif

// The first word of each block in the command buffer.
enum {
    kSNDDRVBLOCK_HEADER = 0,        // {tick, length of the whole buffer, ?}
    kSNDDRVBLOCK_PCM = 1,           // {bytes, ...}, then one run of samples per output channel
    kSNDDRVBLOCK_FXSEND = 2,        // the software mixer's effect send, for the IOP's effect
    kSNDDRVBLOCK_VOICES = 3,        // {bytes}, then VoiceBlock
    kSNDDRVBLOCK_DTS = 4,           // the encoded DTS frame
    kSNDDRVBLOCK_TRAILER = 5,       // {tick, ...}: the IOP compares it with the header's
    kSNDDRVBLOCK_END = 6
};

enum { kSNDDRV_COMMANDBUFFERSIZE = 0x2C00 };

// A voice's key: the sample's address in the low 23 bits, a number above that makes every start a new key.
enum { kKEY_ADDRESS = 0x7FFFFF, kKEY_STEP = 0x800000 };

// SNDDRV.IRX's RPC functions (SNDDRV_callIopRpc).
enum { kSNDDRVRPC_INIT = 0, kSNDDRVRPC_RESTORE = 1, kSNDDRVRPC_EFFECT = 2 };

// The SPU2 has 48 voices. With DTS output, which takes a pair of channels on each of its cores, a voice plays twice:
// once more on the voice this much further on.
enum { kSPUVOICES = 48, kDTSTWIN = 24, kIOPVOICES = 16 };

// SPU2 RAM is counted in units of 64 bytes. The driver's own silent blocks lie below the first usable unit.
enum { kSPUUNITSHIFT = 6, kSPUFIRSTUNIT = 321, kSPUENDUNIT = 0x8000 };

// One SPU2 voice in the voice block.
struct SpuVoiceCmd {
    int key;                        // 0x0 0: off; else the sample's SPU2 address, from bit 23 the key-on's number
    short pitch;                    // 0x4 4.12, at 48 kHz
    signed char vol[2];             // 0x6 left, right
};

// One voice of the IOP's own mixer.
struct IopVoiceCmd {
    int key;                        // 0x0 as SpuVoiceCmd's, the sample in IOP memory
    short pitch;                    // 0x4 4.12, at outputrateiopcpu
    signed char vol[6];             // 0x6 per output channel, the dry level in it
    signed char fxsend[4];          // 0xC per effect bus
};

struct VoiceBlock {
    int64_t fxMask;                 // 0x000 the SPU2 voices that go to the reverb
    int64_t dryMask;                // 0x008 the SPU2 voices heard dry
    signed char reverbMode;         // 0x010 the SPU2's reverb type, 0..9
    signed char reverbDepth;        // 0x011
    signed char reverbDelay;        // 0x012
    unsigned char iopResampleQuality; // 0x013
    short reverbVol[2];             // 0x014 the reverb's output levels
    char pad18[8];                  // 0x018
    struct SpuVoiceCmd spu[kSPUVOICES]; // 0x020
    struct IopVoiceCmd iop[kIOPVOICES]; // 0x1A0
};

CHECK_OFFSET(VoiceBlock, dryMask, 0x008);
CHECK_OFFSET(VoiceBlock, reverbVol, 0x014);
CHECK_OFFSET(VoiceBlock, spu, 0x020);
CHECK_OFFSET(VoiceBlock, iop, 0x1A0);
CHECK_SIZE(VoiceBlock, 0x2A0);

// What the IOP answers.
struct IopReply {
    int status[15];                 // 0x000 not read on the EE
    struct { int key; int addr; } spu[kSPUVOICES]; // 0x03C the key it plays; its address now, 0 once it ended
    struct { int key; int pos; } iop[kIOPVOICES];  // 0x1BC the key it plays; its sample now, -1 once it ended
    int tail;                       // 0x23C
};

CHECK_OFFSET(IopReply, spu, 0x03C);
CHECK_OFFSET(IopReply, iop, 0x1BC);
CHECK_SIZE(IopReply, 0x240);

// A piece of sample data on its way to SPU2 RAM, at most 4 KB.
struct SpuTransfer {
    unsigned int id;                // 0x0 0: a free slot
    int src;                        // 0x4 in main memory
    int dst;                        // 0x8 in SPU2 RAM
    unsigned short size;            // 0xC
    unsigned char priority;         // 0xE
    char pad0F;                     // 0xF
};

// A voice's gains at the outputs, and where its sample starts.
struct VoiceSpeakers {
    float gain[6];                  // 0x00
    int start;                      // 0x18
    int unk_1C;                     // 0x1C
};

// An allocated piece of SPU2 RAM, in units.
struct SpuSegment {
    unsigned short start;
    unsigned short size;
};

struct SndDrvState {
    char rpcSend[0x800];            // 0x000 what SNDDRV_callIopRpc sends
    struct IopReply reply;          // 0x800 this tick's copy of the reply
    struct IopReply replyIn;        // 0xA40 where the IOP writes it
    struct sceSifClientData rpcClient; // 0xC80
    int padCA8[2];                  // 0xCA8
    struct VoiceBlock* voiceBlock;  // 0xCB0 in the command buffer, as the two below
    int* header;                    // 0xCB4
    int* trailer;                   // 0xCB8
    volatile int lastTransferId;    // 0xCBC
    volatile signed char numTransfers; // 0xCC0 in the queue
    volatile signed char curTransfer; // 0xCC1 the slot of the one that runs
    volatile unsigned char transferRuns; // 0xCC2
    char padCC3;                    // 0xCC3
    int transferTick;               // 0xCC4 when it was started
    struct SpuTransfer transfers[28]; // 0xCC8
    struct { int unk_0; int iopBlock; int unk_8; int unk_C; } port[1]; // 0xE88 a 4 KB block the pieces pass through
    struct VoiceSpeakers speakers[96]; // 0xE98
    unsigned short numSegments;     // 0x1A98
    unsigned short low;             // 0x1A9A the first unit that may be used
    unsigned short high;            // 0x1A9C the end of what may be used
    unsigned short reverbStart;     // 0x1A9E the reverb's work area lies from here to the end of the RAM
    struct SpuSegment* segments;    // 0x1AA0 in the order of their addresses
    int sema;                       // 0x1AA4 the thread waits for it, once a buffer
    int vblankHandler;              // 0x1AA8 or -1: the thread counts the ticks itself
    char pad1AAC;                   // 0x1AAC
    signed char started;            // 0x1AAD
    unsigned short scratchSave;     // 0x1AAE bytes of scratchpad the thread puts back after its work
    short frameLength;              // 0x1AB0 frames in a buffer
    unsigned short pos;             // 0x1AB2 where SNDDRV_buildIopCommandBuffer writes next
    char* buf;                      // 0x1AB4 the command buffer, uncached
    int keySeq;                     // 0x1AB8 the last key-on's number, from bit 23
    short* pcm[6];                  // 0x1ABC in the command buffer, per output channel
    char* dtsInputMem;              // 0x1AD4 the DTS encoder's input as allocated
    char* dtsInputBase;             // 0x1AD8 aligned
    char* dtsInput[6];              // 0x1ADC per channel
    char* dtsBlock;                 // 0x1AF4 in the command buffer
    char* dtsState;                 // 0x1AF8
    char* dtsWork;                  // 0x1AFC
    struct sceSifDmaData bufDma;    // 0x1B00 sends the command buffer
    volatile int mutexSema;         // 0x1B10 SNDI_mutexlock: the semaphore, its owner's thread, how often that holds it
    volatile int mutexOwner;        // 0x1B14
    volatile int mutexDepth;        // 0x1B18
    int scratchDma[7];              // 0x1B1C the scratchpad channels' registers, kept while the thread uses them
    void* scratchBuf;               // 0x1B38
};

CHECK_OFFSET(SndDrvState, reply, 0x800);
CHECK_OFFSET(SndDrvState, replyIn, 0xA40);
CHECK_OFFSET(SndDrvState, rpcClient, 0xC80);
CHECK_OFFSET(SndDrvState, voiceBlock, 0xCB0);
CHECK_OFFSET(SndDrvState, lastTransferId, 0xCBC);
CHECK_OFFSET(SndDrvState, transferTick, 0xCC4);
CHECK_OFFSET(SndDrvState, transfers, 0xCC8);
CHECK_OFFSET(SndDrvState, port, 0xE88);
CHECK_OFFSET(SndDrvState, speakers, 0xE98);
CHECK_OFFSET(SndDrvState, numSegments, 0x1A98);
CHECK_OFFSET(SndDrvState, segments, 0x1AA0);
CHECK_OFFSET(SndDrvState, started, 0x1AAD);
CHECK_OFFSET(SndDrvState, buf, 0x1AB4);
CHECK_OFFSET(SndDrvState, pcm, 0x1ABC);
CHECK_OFFSET(SndDrvState, dtsInputMem, 0x1AD4);
CHECK_OFFSET(SndDrvState, dtsBlock, 0x1AF4);
CHECK_OFFSET(SndDrvState, bufDma, 0x1B00);
CHECK_OFFSET(SndDrvState, mutexSema, 0x1B10);
CHECK_OFFSET(SndDrvState, scratchDma, 0x1B1C);
CHECK_OFFSET(SndDrvState, scratchBuf, 0x1B38);

extern struct SndDrvState SNDDRV_state;

enum { INTC_VBLANK_S = 2 };         // the EE's interrupt at the start of the vertical blank (Sony's name)

// What kSNDDRVRPC_INIT sends.
struct SndIopInit {
    int version;                    // 0x00
    struct IopReply* reply;         // 0x04
    char* dtsInput;                 // 0x08
    unsigned short outputRate;      // 0x0C
    unsigned short outputRateIop;   // 0x0E
    unsigned char outputChannels;   // 0x10
    unsigned char outputLfe;        // 0x11
    unsigned char numIopVoices;     // 0x12
    unsigned char routeSpuFx;       // 0x13
};

// The SIF command that asks the IOP to take a piece into SPU2 RAM (SNDDRV_startNextTransfer), and the one it answers
// with.
struct SndTransferCmd {
    struct sceSifCmdHdr hdr;        // 0x00
    int mode;                       // 0x10 1
    int id;                         // 0x14
    int iopBlock;                   // 0x18
    int dst;                        // 0x1C
    unsigned short size;            // 0x20
    unsigned short priority;        // 0x22
    int unk_24[3];                  // 0x24
};

// mode: what value is.
enum { kSNDDRVCMD_TICK = 0, kSNDDRVCMD_TRANSFERDONE = 2, kSNDDRVCMD_NONE = 3 };

struct SndIopCmd {
    int unk_0[3];                   // 0x00
    int value;                      // 0x0C TICK: where in IOP memory the next buffer goes; TRANSFERDONE: its id
    int mode;                       // 0x10
};

// The driver's own data (the symbols' names are ours).
extern char* SNDDRV_defaultModulePath;
extern int SNDDRV_iopStarted;               // the IOP's modules stay when the sound system is restored
extern int SNDDRV_lastIopTransfer;          // the last copy's DMA
extern short SNDDRV_panGainTable[256][2];
extern struct ThreadParam SNDDRV_threadParam;
extern struct SemaParam SNDDRV_threadSemaParam;
extern struct SndIopInit SNDDRV_iopInit;
extern struct SemaParam SNDDRV_mutexSemaParam;
extern char SNDDRV_cmdHandlers[0x80];       // sceSifSetCmdBuffer's 16 entries
extern char SNDDRV_cmdHandlerData[];
extern char SNDDRV_vu0Save[0x210];
extern char SNDDRV_threadStack[0x6000];
extern int SNDDRV_threadId;
extern char SNDDRV_noEffect[4];             // "FX": an effect's data without an effect
extern char SNDDRV_commandBuffer[0x2C00];
extern struct SndTransferCmd SNDDRV_transferCmd;

void SNDDRV_buildIopCommandBuffer(void);
void SNDDRV_callIopRpc(int rpcFunction, void* sendData, int sendSize);
void SNDDRV_copyToIop(int srcAddr, int iopAddr, int byteCount, int inInterrupt);
void SNDDRV_dmaFromScratchpad(void* scratch, void* mem, int quadwords, int flags);
void SNDDRV_dmaToScratchpad(void* mem, void* scratch, int quadwords, int flags);
void SNDDRV_handleSifCommand(struct SndIopCmd* command);
void SNDDRV_lookupPanGains(unsigned int azimuth, float* gains);
void SNDDRV_mirrorGains(int azimuth, float* x, float* y, int dx, int dy);
void SNDDRV_mixvoicefree(int mixerVoice);
void SNDDRV_setSpuReverbLevels(int busIndex, int renderModes);
void SNDDRV_setupIopEffect(int type);
void SNDDRV_setupSpuReverb(unsigned int type);
void SNDDRV_thread(void);
int SNDDRV_vblankHandler(void);

#endif /* EALIB_SNDDRV_H */
