// Host platform layer: plat/audio's software SPU2: the PS2 sound chip's voices (notes/port/AUDIO.md, "SPU2 voices").
//
// audio.c plays SNDDRV.IRX's part: it reads the game's voice block each tick and keys, pitches and pans the voices
// here, then renders them into the same buffer as the EE mixer's PCM and reports each voice's address back (0 once
// it has ended). This file is the chip: PS-ADPCM sample data in the SPU2 RAM image, decoded 16-byte block by block
// (a shift / filter byte, a flag byte, 28 4-bit samples), the block flags (bit 0 end, bit 1 repeat to the loop
// address, bit 2 loop start), a 4.12 pitch step at 48 kHz, and per-voice left / right gains.
// Simplified against the hardware, on purpose (TODO plat/audio): linear interpolation (the SPU2 uses a 4-point
// Gaussian), no ADSR (the IOP driver's envelope settings are not on the EE side: a voice starts at full level and
// releases in about 5 ms), no noise, pitch modulation or reverb, and voices are rendered at the output rate.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "spu2.h"

#include <string.h>

#define BLOCK_BYTES 16
#define BLOCK_SAMPLES 28
#define RELEASE_MS 5

/** One voice: where it reads, its decoder state, its level. */
typedef struct Spu2Voice {
    int on;                         ///< sounding (keyed and not ended)
    int releasing;                  ///< keyed off: fading out
    unsigned int block;             ///< the block being played (byte address)
    unsigned int loop;              ///< the loop address (a loop-start flag, else the key-on address)
    unsigned int flags;             ///< the playing block's flag byte
    int hist[2];                    ///< the ADPCM filter's last two outputs
    short dec[BLOCK_SAMPLES + 1];   ///< [0] the previous block's last sample, [1..28] this block's
    unsigned int pos;               ///< 16.16 position in dec (0 .. 28 << 16)
    int pitch;                      ///< 4.12 at 48 kHz
    float env;                      ///< 0..1: 1 while held, falling during the release
    float gain[2], target[2];       ///< left / right: now, and at the end of the next buffer
} Spu2Voice;

static const unsigned char* gRam;
static unsigned int gRamSize;
static Spu2Voice gVoice[SPU2_VOICES];

/** The PS-ADPCM prediction filters (in 1/64): new = sample + (f0 * old + f1 * older) / 64. */
static const int kFilter[5][2] = { { 0, 0 }, { 60, 0 }, { 115, -52 }, { 98, -55 }, { 122, -60 } };

void Spu2Init(const unsigned char* ram, unsigned int ramSize)
{
    gRam = ram;
    gRamSize = ramSize;
    memset(gVoice, 0, sizeof gVoice);
}

/** Decodes @p v's block at v->block into dec[1..28] (dec[0] keeps the previous last sample); notes a loop start. */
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
    for (i = 0; i < BLOCK_SAMPLES; i++) {
        int nibble = (b[2 + i / 2] >> ((i & 1) * 4)) & 0xF;
        int s = (int)(short)(nibble << 12) >> shift;
        s += (v->hist[0] * kFilter[filter][0] + v->hist[1] * kFilter[filter][1] + 32) >> 6;
        if (s > 32767)
            s = 32767;
        else if (s < -32768)
            s = -32768;
        v->hist[1] = v->hist[0];
        v->hist[0] = s;
        v->dec[1 + i] = (short)s;
    }
}

/** @p v has played its block: follows the flags (end: loop or stop) and decodes the next one. 0 once it ended. */
static int NextBlock(Spu2Voice* v)
{
    if (v->flags & 1) {
        if (!(v->flags & 2)) {
            v->on = 0;              // end without repeat: the hardware mutes the voice (ENDX)
            return 0;
        }
        v->block = v->loop;
    } else {
        v->block += BLOCK_BYTES;
    }
    DecodeBlock(v);
    return 1;
}

void Spu2KeyOn(int v, unsigned int addr)
{
    Spu2Voice* p = &gVoice[v];
    if (!gRam || v < 0 || v >= SPU2_VOICES)
        return;
    p->on = 1;
    p->releasing = 0;
    p->block = p->loop = addr & ~(BLOCK_BYTES - 1u);
    p->hist[0] = p->hist[1] = 0;
    p->dec[BLOCK_SAMPLES] = 0;
    p->pos = 0;
    p->env = 1.0f;
    p->gain[0] = p->target[0];
    p->gain[1] = p->target[1];
    DecodeBlock(p);
}

void Spu2KeyOff(int v)
{
    if (v >= 0 && v < SPU2_VOICES && gVoice[v].on)
        gVoice[v].releasing = 1;
}

void Spu2SetPitch(int v, int pitch)
{
    if (v >= 0 && v < SPU2_VOICES)
        gVoice[v].pitch = pitch;
}

void Spu2SetVolume(int v, float left, float right)
{
    if (v >= 0 && v < SPU2_VOICES) {
        gVoice[v].target[0] = left;
        gVoice[v].target[1] = right;
    }
}

void Spu2Render(int* acc, int frames, int rate)
{
    float release = 1000.0f / (RELEASE_MS * (float)rate);
    int i, n;

    for (i = 0; i < SPU2_VOICES; i++) {
        Spu2Voice* v = &gVoice[i];
        // the position step per output frame: pitch / 4096 samples at 48 kHz, in 16.16
        unsigned int step = (unsigned int)((unsigned long long)(unsigned int)v->pitch * 16u * 48000u / (unsigned)rate);
        float dl = (v->target[0] - v->gain[0]) / frames, dr = (v->target[1] - v->gain[1]) / frames;

        if (!v->on)
            continue;
        for (n = 0; n < frames && v->on; n++) {
            unsigned int k = v->pos >> 16;
            float f = (float)(v->pos & 0xFFFF) / 65536.0f;
            float s = (v->dec[k] + (v->dec[k + 1] - v->dec[k]) * f) * v->env;

            v->gain[0] += dl;
            v->gain[1] += dr;
            acc[2 * n] += (int)(s * v->gain[0]);
            acc[2 * n + 1] += (int)(s * v->gain[1]);
            if (v->releasing) {
                v->env -= release;
                if (v->env <= 0.0f) {
                    v->on = 0;
                    break;
                }
            }
            v->pos += step;
            while ((v->pos >> 16) >= BLOCK_SAMPLES) {
                v->pos -= BLOCK_SAMPLES << 16;
                if (!NextBlock(v))
                    break;
            }
        }
        v->gain[0] = v->target[0];
        v->gain[1] = v->target[1];
    }
}

unsigned int Spu2Address(int v)
{
    if (v < 0 || v >= SPU2_VOICES || !gVoice[v].on)
        return 0;
    return gVoice[v].block ? gVoice[v].block : BLOCK_BYTES;     // never 0 while sounding
}
