// Host platform layer: plat/audio's IOP-CPU voices: render kind 0x100 (notes/port/AUDIO.md, "The IOP-CPU voices").
//
// On the PS2, SNDDRV.IRX runs a copy of EA's MIX_ library on the IOP for these voices. Per key-on,
// SNDIOP_updateiopvoices calls MIX_playinit with the sample's 16-byte header, MIX_setpitch, the gains
// (SNDMIX_setdrygain) and MIX_play. The IOP's integer mixer decodes the sample (SFILTER_unpackf / unpacklf: 8-bit
// samples << 8, 16-bit as they are), resamples it at the pitch (SFILTER_rs: nearest or linear by the resample
// quality), applies the gains with a ramp per slice and sums the voices at 24 kHz; SNDIOP_ee36_iop24_spu48 then adds
// that mix to the EE's PCM on the way to the SPU2's 48 kHz input. A voice whose sample runs out frees itself
// (SNDIOP_mixvoicefree: position -1 in the reply); MIX_stop fades the stopped voice's last level out instead of
// cutting it.
//
// Here the same steps run in floating point. SSX 3's only IOP-CPU bank is the board's zboard.bnk (BANKS.INF "BOARD",
// the surfaces above 3: cSSXAudio_GetBoardBank): six 8-bit samples, five of them sustain loops. EA-XA (format 10) has
// no decoder here (no bank on the disc uses it on the IOP); such a voice is logged and ends at once.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#include "iopcpu.h"
#include "hostlog.h"

#include <stdint.h>
#include <string.h>

#define PITCH_MAX 0x40000           // MIX_setpitch caps the 16.16 step at 4.0
#define LINEAR_QUALITY 25           // MIX_setpitch: a resample quality from 25 up interpolates linearly

/** One IOP-CPU voice: the sample, the decoder's place in it, the resampler and the gains. */
typedef struct IopVoice {
    const unsigned char* data;      // the samples (after the header)
    int bits16;                     // 16-bit samples (format 8), else 8-bit (format 9)
    unsigned int total;             // frames in the sample
    int loop;                       // a sustain loop: loopStart..loopEnd for ever
    unsigned int loopStart, loopEnd;
    unsigned long long pos;         // the resampler's place in the decoded stream, 32.16 frames (loops unrolled)
    unsigned int step;              // 16.16 frames per output frame
    float gain[IOPCPU_CHANNELS];    // the gains now (ramped toward want)
    float want[IOPCPU_CHANNELS];    // the gains SNDMIX_setdrygain last set
    float last[2];                  // the last output frame (left, right), for the fade at a stop
    int playing;                    // keyed and not ended
    int ended;                      // ended or stopped since its key-on (position -1)
} IopVoice;

static IopVoice gVoice[IOPCPU_VOICES];
static int gLinear = 1;             // linear interpolation (quality >= 25), else nearest
static float gFade[2];              // the stopped voices' last levels, faded to 0 over the next render

void IopCpuSetQuality(int quality)
{
    gLinear = quality >= LINEAR_QUALITY;
}

/** The voice's sample frame for frame @p n of its decoded stream (the loop unrolled), 16-bit scale; 0 past the end. */
static int SampleAt(const IopVoice* v, unsigned long long n)
{
    unsigned int i;

    if (v->loop && n > v->loopEnd)
        n = v->loopStart + (n - v->loopStart) % (v->loopEnd - v->loopStart + 1);
    if (n >= v->total)
        return 0;
    i = (unsigned int)n;
    if (v->bits16)
        return (short)(v->data[2 * i] | v->data[2 * i + 1] << 8);
    return (signed char)v->data[i] * 256;      // SNDI_decode8to32: the byte << 8
}

/** Reads a little-endian 32-bit word of the sample header. */
static int HeaderWord(const unsigned char* p)
{
    return (int)(p[0] | p[1] << 8 | p[2] << 16 | (unsigned int)p[3] << 24);
}

int IopCpuKeyOn(int v, const unsigned char* sample)
{
    IopVoice* s = &gVoice[v];
    int format = sample[1], sustainStart = HeaderWord(sample + 4), sustainEnd = HeaderWord(sample + 8);
    int total = HeaderWord(sample + 12), ch;

    s->playing = 0;
    s->ended = 1;
    if ((format != 8 && format != 9) || total <= 0) {
        HostLog("audio", "IOP-CPU voice %d: sample format %d (%d frames) has no decoder here; ended", v, format, total);
        return 0;
    }
    s->data = sample + 16;
    s->bits16 = format == 8;
    s->total = (unsigned int)total;
    // MIX_playinit's looping variant (SFILTER_unpacklf) when the sustain end is 1 or more
    s->loop = sustainEnd >= 1 && sustainStart >= 0 && sustainStart <= sustainEnd && sustainEnd < total;
    s->loopStart = (unsigned int)sustainStart;
    s->loopEnd = (unsigned int)sustainEnd;
    s->pos = 0;
    for (ch = 0; ch < IOPCPU_CHANNELS; ch++)
        s->gain[ch] = s->want[ch];  // MIX_play makes the wanted gains current
    s->last[0] = s->last[1] = 0;
    s->playing = 1;
    s->ended = 0;
    return 1;
}

void IopCpuStop(int v)
{
    IopVoice* s = &gVoice[v];

    if (s->playing) {
        gFade[0] += s->last[0];
        gFade[1] += s->last[1];
    }
    s->playing = 0;
    s->ended = 1;
}

void IopCpuSetPitch(int v, int pitch)
{
    unsigned int step = (unsigned int)(pitch & 0xFFFF) << 4;    // MIX_setpitch(voice, pitch << 4): 16.16

    gVoice[v].step = step > PITCH_MAX ? PITCH_MAX : step;
}

void IopCpuSetGain(int v, int ch, int gain)
{
    gVoice[v].want[ch] = gain / 32768.0f;
}

int IopCpuPosition(int v)
{
    const IopVoice* s = &gVoice[v];
    unsigned long long n = s->pos >> 16;

    if (s->ended)
        return -1;
    if (s->loop && n > s->loopEnd)
        n = s->loopStart + (n - s->loopStart) % (s->loopEnd - s->loopStart + 1);
    return (int)n;
}

/** Adds voice @p s into @p acc (@p frames frames, interleaved left / right); ends a one-shot sample at its end. */
static void RenderVoice(IopVoice* s, float* acc, int frames)
{
    float g0 = s->gain[0], g1 = s->gain[1];
    float d0 = (s->want[0] - g0) / frames, d1 = (s->want[1] - g1) / frames;
    int n;

    for (n = 0; n < frames; n++) {
        unsigned long long i = s->pos >> 16;
        float x;
        if (!s->loop && i >= s->total) {        // the decoder has run out: the voice frees itself
            s->playing = 0;
            s->ended = 1;
            gFade[0] += s->last[0];
            gFade[1] += s->last[1];
            break;
        }
        x = (float)SampleAt(s, i);
        if (gLinear)
            x += (float)(SampleAt(s, i + 1) - SampleAt(s, i)) * (float)(s->pos & 0xFFFF) / 65536.0f;
        g0 += d0;
        g1 += d1;
        s->last[0] = x * g1;                    // channel 1 is the left speaker, channel 0 the right
        s->last[1] = x * g0;
        acc[2 * n] += s->last[0];
        acc[2 * n + 1] += s->last[1];
        s->pos += s->step;
    }
    memcpy(s->gain, s->want, sizeof s->gain);
}

void IopCpuRender(int* acc, int frames)
{
    static float mix[2 * 512];
    int v, n;

    if (frames > 512)
        frames = 512;
    memset(mix, 0, (size_t)frames * 2 * sizeof *mix);
    for (n = 0; n < frames && (gFade[0] != 0 || gFade[1] != 0); n++) {   // MIXI_interpolateto0
        float k = 1.0f - (float)(n + 1) / frames;
        mix[2 * n] = gFade[0] * k;
        mix[2 * n + 1] = gFade[1] * k;
    }
    gFade[0] = gFade[1] = 0;
    for (v = 0; v < IOPCPU_VOICES; v++)
        if (gVoice[v].playing)
            RenderVoice(&gVoice[v], mix, frames);
    for (n = 0; n < 2 * frames; n++)
        acc[n] += (int)(mix[n] >= 0 ? mix[n] + 0.5f : mix[n] - 0.5f);
}
