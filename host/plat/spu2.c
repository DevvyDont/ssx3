// Host platform layer: plat/audio's software SPU2: the PS2 sound chip's voices (notes/port/AUDIO.md, "SPU2 voices").
//
// audio.c plays SNDDRV.IRX's part: each tick it reads the game's voice block and writes the voices' registers here
// (key on / off, start and loop address, ADSR, pitch, volumes, the dry / reverb switches, the reverb registers), then
// renders one buffer and reads each voice's envelope and address back for the reply. This file is the chip, at its
// own 48 kHz:
// - PS-ADPCM sample data in the SPU2 RAM image, decoded 16-byte block by block (a shift / filter byte, a flag byte,
//   28 4-bit samples), and the block flags: bit 2 loop start (the block's address becomes the loop address), bit 0
//   end (jump to the loop address) and bit 1 repeat (without it the end also mutes: release, envelope 0);
// - the pitch counter (a 4.12 step) and the 4-point Gaussian interpolation from the chip's 512-entry table;
// - the ADSR envelope (attack / decay / sustain / release, linear and exponential, the shift / step rates);
// - per-voice volumes (fixed, or a linear ramp across one buffer standing in for the driver's volume sweeps);
// - each core's reverb: the documented SPU reverb at half rate (24 kHz) in a work-area ring, with the chip's 39-tap
//   half-band filter down and back up.
// Sources: nocash's psx-spx, "SPU ADPCM Samples", "SPU Volume and ADSR", "SPU Gaussian Interpolation", "SPU Reverb
// Formula" (the PS2's SPU2 cores run the same voice and reverb logic at 48 kHz). Not done: noise, pitch modulation,
// the core-to-core routing (both cores' outputs are summed), the IRQ address.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "spu2.h"

#include <stdlib.h>
#include <string.h>

#define BLOCK_BYTES 16
#define BLOCK_SAMPLES 28
#define ENV_MAX 0x7FFF
#define CORES 2
#define CORE_VOICES (SPU2_VOICES / CORES)
#define RB_HIST 64              // the reverb filters' histories (power of 2, > 39)
#define MAX_FRAMES 512          // the longest render (one driver tick at 48 kHz)

/** The envelope's phases. */
enum { ENV_OFF, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };

/** One voice: its registers, where it reads, its decoder and envelope state. */
typedef struct Spu2Voice {
    int keyed;                      ///< keyed on at least once (an idle voice is skipped)
    unsigned int block;             ///< the block being played (byte address: NAX)
    unsigned int loop;              ///< the loop address (LSAX)
    unsigned int flags;             ///< the playing block's flag byte
    int hist[2];                    ///< the ADPCM filter's last two outputs
    short dec[3 + BLOCK_SAMPLES];   ///< [0..2] the previous block's last three samples, [3..30] this block's
    unsigned int counter;           ///< the pitch counter: sample (counter >> 12) of the block, fraction below
    int pitch;                      ///< 4.12 at 48 kHz
    unsigned short adsr1, adsr2;
    int phase;                      ///< ENV_*
    int level;                      ///< ENVX, 0..0x7FFF
    int envWait;                    ///< samples left before the envelope's next step
    float vol[2], target[2];        ///< left / right volume now, and at the end of the next buffer
    int dry, wet;                   ///< VMIXL/R and VMIXEL/R
} Spu2Voice;

/** One core's reverb: its registers, the work-area ring, the half-band filters' histories. */
typedef struct Spu2Reverb {
    short regs[SPU2_REVERB_REGS];
    short* ring;                    ///< the work area, size samples
    unsigned int size, pos;         ///< the ring's length and the current buffer address in it
    int in[2][RB_HIST];             ///< the wet input at 48 kHz (left, right)
    int out[2][RB_HIST];            ///< the reverb's output at 24 kHz
    unsigned int inPos, outPos;     ///< write positions (48 kHz samples, 24 kHz ticks)
} Spu2Reverb;

// The reverb registers in preset order (psx-spx "SPU Reverb Registers", 1F801DC0h..1F801DFEh; libsd's presets keep
// this order). The address ones count 8-byte units; the SPU2 takes them << 2 as 16-bit words, i.e. samples.
enum {
    R_DAPF1, R_DAPF2, R_VIIR, R_VCOMB1, R_VCOMB2, R_VCOMB3, R_VCOMB4, R_VWALL, R_VAPF1, R_VAPF2,
    R_MLSAME, R_MRSAME, R_MLCOMB1, R_MRCOMB1, R_MLCOMB2, R_MRCOMB2, R_DLSAME, R_DRSAME, R_MLDIFF, R_MRDIFF,
    R_MLCOMB3, R_MRCOMB3, R_MLCOMB4, R_MRCOMB4, R_DLDIFF, R_DRDIFF, R_MLAPF1, R_MRAPF1, R_MLAPF2, R_MRAPF2,
    R_VLIN, R_VRIN
};

static const unsigned char* gRam;
static unsigned int gRamSize;
static Spu2Voice gVoice[SPU2_VOICES];
static Spu2Reverb gReverb[CORES];
static int gEvol[2];                // the reverb return volume, both cores
static int gWet[CORES][MAX_FRAMES * 2];

/** The PS-ADPCM prediction filters (in 1/64): new = sample + (f0 * old + f1 * older) / 64. */
static const int kFilter[5][2] = { { 0, 0 }, { 60, 0 }, { 115, -52 }, { 98, -55 }, { 122, -60 } };

/**
 * The SPU's Gaussian interpolation table, a hardware constant (the PS1 SPU's and the PS2 SPU2's are the same ROM):
 * as nocash's psx-spx documents it ("SPU Gaussian Interpolation"), cross-checked against an independent copy. It
 * rises from -1 to 0x59B3; phase i (the pitch counter's bits 4..11) weighs the samples 3, 2, 1 and 0 back from the
 * current one by entries 0xFF - i, 0x1FF - i, 0x100 + i and i, which sum to 0x7F7F..0x7F81.
 */
static const short kGauss[512] = {
    -0x001, -0x001, -0x001, -0x001, -0x001, -0x001, -0x001, -0x001,
    -0x001, -0x001, -0x001, -0x001, -0x001, -0x001, -0x001, -0x001,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0001,
    0x0001, 0x0001, 0x0001, 0x0002, 0x0002, 0x0002, 0x0003, 0x0003,
    0x0003, 0x0004, 0x0004, 0x0005, 0x0005, 0x0006, 0x0007, 0x0007,
    0x0008, 0x0009, 0x0009, 0x000A, 0x000B, 0x000C, 0x000D, 0x000E,
    0x000F, 0x0010, 0x0011, 0x0012, 0x0013, 0x0015, 0x0016, 0x0018,
    0x0019, 0x001B, 0x001C, 0x001E, 0x0020, 0x0021, 0x0023, 0x0025,
    0x0027, 0x0029, 0x002C, 0x002E, 0x0030, 0x0033, 0x0035, 0x0038,
    0x003A, 0x003D, 0x0040, 0x0043, 0x0046, 0x0049, 0x004D, 0x0050,
    0x0054, 0x0057, 0x005B, 0x005F, 0x0063, 0x0067, 0x006B, 0x006F,
    0x0074, 0x0078, 0x007D, 0x0082, 0x0087, 0x008C, 0x0091, 0x0096,
    0x009C, 0x00A1, 0x00A7, 0x00AD, 0x00B3, 0x00BA, 0x00C0, 0x00C7,
    0x00CD, 0x00D4, 0x00DB, 0x00E3, 0x00EA, 0x00F2, 0x00FA, 0x0101,
    0x010A, 0x0112, 0x011B, 0x0123, 0x012C, 0x0135, 0x013F, 0x0148,
    0x0152, 0x015C, 0x0166, 0x0171, 0x017B, 0x0186, 0x0191, 0x019C,
    0x01A8, 0x01B4, 0x01C0, 0x01CC, 0x01D9, 0x01E5, 0x01F2, 0x0200,
    0x020D, 0x021B, 0x0229, 0x0237, 0x0246, 0x0255, 0x0264, 0x0273,
    0x0283, 0x0293, 0x02A3, 0x02B4, 0x02C4, 0x02D6, 0x02E7, 0x02F9,
    0x030B, 0x031D, 0x0330, 0x0343, 0x0356, 0x036A, 0x037E, 0x0392,
    0x03A7, 0x03BC, 0x03D1, 0x03E7, 0x03FC, 0x0413, 0x042A, 0x0441,
    0x0458, 0x0470, 0x0488, 0x04A0, 0x04B9, 0x04D2, 0x04EC, 0x0506,
    0x0520, 0x053B, 0x0556, 0x0572, 0x058E, 0x05AA, 0x05C7, 0x05E4,
    0x0601, 0x061F, 0x063E, 0x065C, 0x067C, 0x069B, 0x06BB, 0x06DC,
    0x06FD, 0x071E, 0x0740, 0x0762, 0x0784, 0x07A7, 0x07CB, 0x07EF,
    0x0813, 0x0838, 0x085D, 0x0883, 0x08A9, 0x08D0, 0x08F7, 0x091E,
    0x0946, 0x096F, 0x0998, 0x09C1, 0x09EB, 0x0A16, 0x0A40, 0x0A6C,
    0x0A98, 0x0AC4, 0x0AF1, 0x0B1E, 0x0B4C, 0x0B7A, 0x0BA9, 0x0BD8,
    0x0C07, 0x0C38, 0x0C68, 0x0C99, 0x0CCB, 0x0CFD, 0x0D30, 0x0D63,
    0x0D97, 0x0DCB, 0x0E00, 0x0E35, 0x0E6B, 0x0EA1, 0x0ED7, 0x0F0F,
    0x0F46, 0x0F7F, 0x0FB7, 0x0FF1, 0x102A, 0x1065, 0x109F, 0x10DB,
    0x1116, 0x1153, 0x118F, 0x11CD, 0x120B, 0x1249, 0x1288, 0x12C7,
    0x1307, 0x1347, 0x1388, 0x13C9, 0x140B, 0x144D, 0x1490, 0x14D4,
    0x1517, 0x155C, 0x15A0, 0x15E6, 0x162C, 0x1672, 0x16B9, 0x1700,
    0x1747, 0x1790, 0x17D8, 0x1821, 0x186B, 0x18B5, 0x1900, 0x194B,
    0x1996, 0x19E2, 0x1A2E, 0x1A7B, 0x1AC8, 0x1B16, 0x1B64, 0x1BB3,
    0x1C02, 0x1C51, 0x1CA1, 0x1CF1, 0x1D42, 0x1D93, 0x1DE5, 0x1E37,
    0x1E89, 0x1EDC, 0x1F2F, 0x1F82, 0x1FD6, 0x202A, 0x207F, 0x20D4,
    0x2129, 0x217F, 0x21D5, 0x222C, 0x2282, 0x22DA, 0x2331, 0x2389,
    0x23E1, 0x2439, 0x2492, 0x24EB, 0x2545, 0x259E, 0x25F8, 0x2653,
    0x26AD, 0x2708, 0x2763, 0x27BE, 0x281A, 0x2876, 0x28D2, 0x292E,
    0x298B, 0x29E7, 0x2A44, 0x2AA1, 0x2AFF, 0x2B5C, 0x2BBA, 0x2C18,
    0x2C76, 0x2CD4, 0x2D33, 0x2D91, 0x2DF0, 0x2E4F, 0x2EAE, 0x2F0D,
    0x2F6C, 0x2FCC, 0x302B, 0x308B, 0x30EA, 0x314A, 0x31AA, 0x3209,
    0x3269, 0x32C9, 0x3329, 0x3389, 0x33E9, 0x3449, 0x34A9, 0x3509,
    0x3569, 0x35C9, 0x3629, 0x3689, 0x36E8, 0x3748, 0x37A8, 0x3807,
    0x3867, 0x38C6, 0x3926, 0x3985, 0x39E4, 0x3A43, 0x3AA2, 0x3B00,
    0x3B5F, 0x3BBD, 0x3C1B, 0x3C79, 0x3CD7, 0x3D35, 0x3D92, 0x3DEF,
    0x3E4C, 0x3EA9, 0x3F05, 0x3F62, 0x3FBD, 0x4019, 0x4074, 0x40D0,
    0x412A, 0x4185, 0x41DF, 0x4239, 0x4292, 0x42EB, 0x4344, 0x439C,
    0x43F4, 0x444C, 0x44A3, 0x44FA, 0x4550, 0x45A6, 0x45FC, 0x4651,
    0x46A6, 0x46FA, 0x474E, 0x47A1, 0x47F4, 0x4846, 0x4898, 0x48E9,
    0x493A, 0x498A, 0x49D9, 0x4A29, 0x4A77, 0x4AC5, 0x4B13, 0x4B5F,
    0x4BAC, 0x4BF7, 0x4C42, 0x4C8D, 0x4CD7, 0x4D20, 0x4D68, 0x4DB0,
    0x4DF7, 0x4E3E, 0x4E84, 0x4EC9, 0x4F0E, 0x4F52, 0x4F95, 0x4FD7,
    0x5019, 0x505A, 0x509A, 0x50DA, 0x5118, 0x5156, 0x5194, 0x51D0,
    0x520C, 0x5247, 0x5281, 0x52BA, 0x52F3, 0x532A, 0x5361, 0x5397,
    0x53CC, 0x5401, 0x5434, 0x5467, 0x5499, 0x54CA, 0x54FA, 0x5529,
    0x5558, 0x5585, 0x55B2, 0x55DE, 0x5609, 0x5632, 0x565B, 0x5684,
    0x56AB, 0x56D1, 0x56F6, 0x571B, 0x573E, 0x5761, 0x5782, 0x57A3,
    0x57C3, 0x57E2, 0x57FF, 0x581C, 0x5838, 0x5853, 0x586D, 0x5886,
    0x589E, 0x58B5, 0x58CB, 0x58E0, 0x58F4, 0x5907, 0x5919, 0x592A,
    0x593A, 0x5949, 0x5958, 0x5965, 0x5971, 0x597C, 0x5986, 0x598F,
    0x5997, 0x599E, 0x59A4, 0x59A9, 0x59AD, 0x59B0, 0x59B2, 0x59B3,
};

/**
 * The reverb's 39-tap half-band filter (psx-spx "SPU Reverb Formula": the 48 kHz input is filtered down to the
 * reverb's half rate and its output back up with it): the centre tap is 0x4000, these are the taps at odd distances
 * 1, 3, .. 19 from it (the even ones are 0).
 */
static const int kHalfBand[10] = {
    0x2806, -0x0B90, 0x0534, -0x0268, 0x010A, -0x0067, 0x0023, -0x000A, 0x0002, -0x0001,
};

void Spu2Init(const unsigned char* ram, unsigned int ramSize)
{
    int i;

    gRam = ram;
    gRamSize = ramSize;
    memset(gVoice, 0, sizeof gVoice);
    for (i = 0; i < CORES; i++) {
        free(gReverb[i].ring);
        memset(&gReverb[i], 0, sizeof gReverb[i]);
    }
}

/** Clamps @p v to int16. */
static int Clamp16(int v)
{
    return v > 32767 ? 32767 : v < -32768 ? -32768 : v;
}

/** Decodes @p v's block at v->block into dec[3..30] (dec[0..2] keep the previous last three); notes a loop start. */
static void DecodeBlock(Spu2Voice* v)
{
    const unsigned char* b = gRam + (v->block % gRamSize & ~(BLOCK_BYTES - 1u));
    int shift = b[0] & 0xF, filter = b[0] >> 4, i;

    if (shift > 12)
        shift = 9;                  // 13..15 are reserved and act as 9
    if (filter > 4)
        filter = 0;
    v->flags = b[1];
    if (v->flags & 4)
        v->loop = v->block;
    v->dec[0] = v->dec[BLOCK_SAMPLES];
    v->dec[1] = v->dec[BLOCK_SAMPLES + 1];
    v->dec[2] = v->dec[BLOCK_SAMPLES + 2];
    for (i = 0; i < BLOCK_SAMPLES; i++) {
        int nibble = (b[2 + i / 2] >> ((i & 1) * 4)) & 0xF;
        int s = (int)(short)(nibble << 12) >> shift;
        s = Clamp16(s + ((v->hist[0] * kFilter[filter][0] + v->hist[1] * kFilter[filter][1] + 32) >> 6));
        v->hist[1] = v->hist[0];
        v->hist[0] = s;
        v->dec[3 + i] = (short)s;
    }
}

/**
 * @p v has played its block: follows its flags and decodes the next one. An end flag jumps to the loop address; an
 * end without repeat also mutes the voice (release, envelope 0), which keeps reading from there.
 */
static void NextBlock(Spu2Voice* v)
{
    if (v->flags & 1) {
        v->block = v->loop;
        if (!(v->flags & 2)) {
            v->phase = ENV_RELEASE;
            v->level = 0;
        }
    } else {
        v->block += BLOCK_BYTES;
    }
    DecodeBlock(v);
}

/**
 * One envelope step (psx-spx "SPU Volume and ADSR"): a rate is a shift (rate >> 2) and a step (rate & 3: +7..+4 up,
 * -8..-5 down); the step is step << (11 - shift) every sample, or the step every 1 << (shift - 11) samples. An
 * exponential decrease scales the step by the level; an exponential increase above 0x6000 waits 4 times longer.
 */
static void EnvelopeTick(Spu2Voice* v)
{
    int rate, down, expo, target = 0, shift, step, wait;

    switch (v->phase) {
    case ENV_ATTACK:
        rate = (v->adsr1 >> 8) & 0x7F, down = 0, expo = v->adsr1 >> 15, target = ENV_MAX;
        break;
    case ENV_DECAY:
        rate = ((v->adsr1 >> 4) & 0xF) << 2, down = 1, expo = 1;
        target = ((v->adsr1 & 0xF) + 1) * 0x800;
        if (v->level < target) {        // already at the sustain level (0xF: 0x8000, above any level): no decay step
            v->phase = ENV_SUSTAIN;
            EnvelopeTick(v);
            return;
        }
        break;
    case ENV_SUSTAIN:
        rate = (v->adsr2 >> 6) & 0x7F, down = (v->adsr2 >> 14) & 1, expo = v->adsr2 >> 15;
        break;
    case ENV_RELEASE:
        if (v->level == 0)
            return;
        rate = (v->adsr2 & 0x1F) << 2, down = 1, expo = (v->adsr2 >> 5) & 1;
        break;
    default:
        return;
    }
    if (v->envWait > 0) {
        v->envWait--;
        return;
    }
    shift = rate >> 2;
    step = down ? -8 + (rate & 3) : 7 - (rate & 3);
    step = shift < 11 ? step << (11 - shift) : step;
    wait = shift > 11 ? 1 << (shift - 11) : 1;
    if (expo && down)
        step = step * v->level >> 15;
    else if (expo && v->level > 0x6000)
        wait *= 4;
    v->level += step;
    if (v->level > ENV_MAX)
        v->level = ENV_MAX;
    else if (v->level < 0)
        v->level = 0;
    v->envWait = wait - 1;
    if (v->phase == ENV_ATTACK && v->level >= target)
        v->phase = ENV_DECAY, v->envWait = 0;
    else if (v->phase == ENV_DECAY && v->level < target)
        v->phase = ENV_SUSTAIN, v->envWait = 0;
}

void Spu2KeyOn(int v, unsigned int start, unsigned int loop)
{
    Spu2Voice* p = &gVoice[v];

    if (!gRam || v < 0 || v >= SPU2_VOICES)
        return;
    p->keyed = 1;
    p->block = start & ~(BLOCK_BYTES - 1u);
    p->loop = loop & ~(BLOCK_BYTES - 1u);
    p->hist[0] = p->hist[1] = 0;
    memset(p->dec, 0, sizeof p->dec);
    p->counter = 0;
    p->phase = ENV_ATTACK;
    p->level = 0;
    p->envWait = 0;
    DecodeBlock(p);
}

void Spu2KeyOff(int v)
{
    if (v >= 0 && v < SPU2_VOICES && gVoice[v].phase != ENV_OFF) {
        gVoice[v].phase = ENV_RELEASE;
        gVoice[v].envWait = 0;
    }
}

void Spu2SetAdsr(int v, unsigned short adsr1, unsigned short adsr2)
{
    if (v >= 0 && v < SPU2_VOICES) {
        gVoice[v].adsr1 = adsr1;
        gVoice[v].adsr2 = adsr2;
    }
}

void Spu2SetPitch(int v, int pitch)
{
    if (v >= 0 && v < SPU2_VOICES)
        gVoice[v].pitch = pitch < 0 ? 0 : pitch > 0x3FFF ? 0x3FFF : pitch;
}

void Spu2SetVolume(int v, int left, int right, int ramp)
{
    if (v >= 0 && v < SPU2_VOICES) {
        gVoice[v].target[0] = (float)left;
        gVoice[v].target[1] = (float)right;
        if (!ramp) {
            gVoice[v].vol[0] = (float)left;
            gVoice[v].vol[1] = (float)right;
        }
    }
}

void Spu2SetMix(int v, int dry, int wet)
{
    if (v >= 0 && v < SPU2_VOICES) {
        gVoice[v].dry = dry;
        gVoice[v].wet = wet;
    }
}

int Spu2Envelope(int v)
{
    return v >= 0 && v < SPU2_VOICES ? gVoice[v].level : 0;
}

unsigned int Spu2Address(int v)
{
    return v >= 0 && v < SPU2_VOICES ? gVoice[v].block : 0;
}

void Spu2SetReverb(int core, const short* regs, unsigned int mask, unsigned int size, int clear)
{
    Spu2Reverb* r;
    int i;

    if (core < 0 || core >= CORES)
        return;
    r = &gReverb[core];
    for (i = 0; i < SPU2_REVERB_REGS; i++)
        if (!mask || (mask >> i & 1))
            r->regs[i] = regs[i];
    if (size != r->size) {
        free(r->ring);
        r->ring = size ? calloc(size, sizeof *r->ring) : NULL;
        r->size = r->ring ? size : 0;
        r->pos = 0;
    } else if (clear && r->ring) {
        memset(r->ring, 0, size * sizeof *r->ring);
    }
}

void Spu2SetReverbVolume(int left, int right)
{
    gEvol[0] = left;
    gEvol[1] = right;
}

/** The work-area word at @p offset samples from the reverb's buffer address (offsets may be -1). */
static short* Rb(Spu2Reverb* r, int offset)
{
    return &r->ring[(r->pos + r->size + (unsigned int)offset) % r->size];
}

/** An address register in samples: the preset's 8-byte units << 2, as the SPU2 takes them (16-bit words). */
static int Ra(const Spu2Reverb* r, int reg)
{
    return (unsigned short)r->regs[reg] << 2;
}

/** (a * b) >> 15, the reverb's fixed-point product. */
static int Mul(int a, int b)
{
    return a * b >> 15;
}

/**
 * One reverb step at 24 kHz (psx-spx "SPU Reverb Formula"): the same-side and cross reflections into the work area,
 * the four comb taps, two all-pass filters. @p in is the (half-band filtered) wet input, @p out gets the output
 * before the return volume.
 */
static void ReverbStep(Spu2Reverb* r, const int in[2], int out[2])
{
    const short* g = r->regs;
    int lin = Mul(g[R_VLIN], in[0]), rin = Mul(g[R_VRIN], in[1]);
    int iir = g[R_VIIR], wall = g[R_VWALL], l, rr;
    short *a, *b;

    a = Rb(r, Ra(r, R_MLSAME)), b = Rb(r, Ra(r, R_MLSAME) - 1);
    *a = (short)Clamp16(Mul(lin + Mul(*Rb(r, Ra(r, R_DLSAME)), wall) - *b, iir) + *b);
    a = Rb(r, Ra(r, R_MRSAME)), b = Rb(r, Ra(r, R_MRSAME) - 1);
    *a = (short)Clamp16(Mul(rin + Mul(*Rb(r, Ra(r, R_DRSAME)), wall) - *b, iir) + *b);
    a = Rb(r, Ra(r, R_MLDIFF)), b = Rb(r, Ra(r, R_MLDIFF) - 1);
    *a = (short)Clamp16(Mul(lin + Mul(*Rb(r, Ra(r, R_DRDIFF)), wall) - *b, iir) + *b);
    a = Rb(r, Ra(r, R_MRDIFF)), b = Rb(r, Ra(r, R_MRDIFF) - 1);
    *a = (short)Clamp16(Mul(rin + Mul(*Rb(r, Ra(r, R_DLDIFF)), wall) - *b, iir) + *b);

    l = Mul(g[R_VCOMB1], *Rb(r, Ra(r, R_MLCOMB1))) + Mul(g[R_VCOMB2], *Rb(r, Ra(r, R_MLCOMB2)))
        + Mul(g[R_VCOMB3], *Rb(r, Ra(r, R_MLCOMB3))) + Mul(g[R_VCOMB4], *Rb(r, Ra(r, R_MLCOMB4)));
    rr = Mul(g[R_VCOMB1], *Rb(r, Ra(r, R_MRCOMB1))) + Mul(g[R_VCOMB2], *Rb(r, Ra(r, R_MRCOMB2)))
        + Mul(g[R_VCOMB3], *Rb(r, Ra(r, R_MRCOMB3))) + Mul(g[R_VCOMB4], *Rb(r, Ra(r, R_MRCOMB4)));

    b = Rb(r, Ra(r, R_MLAPF1) - Ra(r, R_DAPF1));
    l = Clamp16(l - Mul(g[R_VAPF1], *b));
    *Rb(r, Ra(r, R_MLAPF1)) = (short)l;
    l = Clamp16(Mul(l, g[R_VAPF1]) + *b);
    b = Rb(r, Ra(r, R_MRAPF1) - Ra(r, R_DAPF1));
    rr = Clamp16(rr - Mul(g[R_VAPF1], *b));
    *Rb(r, Ra(r, R_MRAPF1)) = (short)rr;
    rr = Clamp16(Mul(rr, g[R_VAPF1]) + *b);

    b = Rb(r, Ra(r, R_MLAPF2) - Ra(r, R_DAPF2));
    l = Clamp16(l - Mul(g[R_VAPF2], *b));
    *Rb(r, Ra(r, R_MLAPF2)) = (short)l;
    l = Clamp16(Mul(l, g[R_VAPF2]) + *b);
    b = Rb(r, Ra(r, R_MRAPF2) - Ra(r, R_DAPF2));
    rr = Clamp16(rr - Mul(g[R_VAPF2], *b));
    *Rb(r, Ra(r, R_MRAPF2)) = (short)rr;
    rr = Clamp16(Mul(rr, g[R_VAPF2]) + *b);

    out[0] = l;
    out[1] = rr;
    r->pos = (r->pos + 1) % r->size;
}

/**
 * Runs core @p core's reverb over @p frames 48 kHz frames of wet input @p wet and adds its output, times the return
 * volume, into @p acc. The input is filtered down to 24 kHz with the half-band filter (every other sample runs a
 * step) and the output back up with it; together they delay the reverb by about 20 samples at 48 kHz.
 */
static void RunReverb(Spu2Reverb* r, const int* wet, int* acc, int frames)
{
    int n, c, j;

    if (!r->size)
        return;
    for (n = 0; n < frames; n++) {
        for (c = 0; c < 2; c++)
            r->in[c][r->inPos % RB_HIST] = wet[2 * n + c];
        if (r->inPos & 1) {             // a 24 kHz step, centred 19 samples back
            int in[2], out[2];
            for (c = 0; c < 2; c++) {
                const int* h = r->in[c];
                unsigned int m = r->inPos - 19;
                int s = 0x4000 * h[m % RB_HIST];
                for (j = 0; j < 10; j++)
                    s += kHalfBand[j] * (h[(m - 2 * j - 1) % RB_HIST] + h[(m + 2 * j + 1) % RB_HIST]);
                in[c] = Clamp16(s >> 15);
            }
            ReverbStep(r, in, out);
            r->out[0][r->outPos % RB_HIST] = out[0];
            r->out[1][r->outPos % RB_HIST] = out[1];
            r->outPos++;
        }
        for (c = 0; c < 2; c++) {       // back up to 48 kHz, 10 steps behind: a step, or the half-band midpoint
            const int* h = r->out[c];
            unsigned int m = r->outPos - 11;
            int s;
            if (r->inPos & 1) {
                s = h[m % RB_HIST];
            } else {
                s = 0;
                for (j = 0; j < 10; j++)
                    s += kHalfBand[j] * (h[(m - j) % RB_HIST] + h[(m + 1 + j) % RB_HIST]);
                s = Clamp16(s >> 14);
            }
            acc[2 * n + c] += Mul(s, gEvol[c]);
        }
        r->inPos++;
    }
}

/** Renders voice @p v's next @p frames frames: dry into @p acc, wet into @p wet. */
static void RenderVoice(Spu2Voice* v, int* acc, int* wet, int frames)
{
    float dl = (v->target[0] - v->vol[0]) / frames, dr = (v->target[1] - v->vol[1]) / frames;
    int n;

    for (n = 0; n < frames; n++) {
        if (v->level || v->phase == ENV_ATTACK) {
            unsigned int k = v->counter >> 12, i = (v->counter >> 4) & 0xFF;
            const short* s = &v->dec[k];        // s[0..3]: the samples 3, 2, 1 and 0 back from the current one
            int out = (kGauss[0x0FF - i] * s[0] >> 15) + (kGauss[0x1FF - i] * s[1] >> 15)
                      + (kGauss[0x100 + i] * s[2] >> 15) + (kGauss[i] * s[3] >> 15);
            int l, r;

            out = out * v->level >> 15;
            l = out * (int)v->vol[0] >> 15;
            r = out * (int)v->vol[1] >> 15;
            if (v->dry) {
                acc[2 * n] += l;
                acc[2 * n + 1] += r;
            }
            if (v->wet) {
                wet[2 * n] += l;
                wet[2 * n + 1] += r;
            }
        } else if (v->phase == ENV_RELEASE && (v->flags & 7) == 7 && v->loop == v->block) {
            break;                      // silent in a block that loops on itself (the driver's safe loop): parked
        }
        EnvelopeTick(v);
        v->vol[0] += dl;
        v->vol[1] += dr;
        v->counter += (unsigned int)v->pitch;
        while ((v->counter >> 12) >= BLOCK_SAMPLES) {
            v->counter -= BLOCK_SAMPLES << 12;
            NextBlock(v);
        }
    }
    v->vol[0] = v->target[0];
    v->vol[1] = v->target[1];
}

void Spu2Render(int* acc, int frames)
{
    int i;

    if (frames > MAX_FRAMES)
        frames = MAX_FRAMES;
    memset(gWet, 0, sizeof gWet);
    for (i = 0; i < SPU2_VOICES; i++)
        if (gVoice[i].keyed)
            RenderVoice(&gVoice[i], acc, gWet[i / CORE_VOICES], frames);
    for (i = 0; i < CORES; i++)
        RunReverb(&gReverb[i], gWet[i], acc, frames);
}
