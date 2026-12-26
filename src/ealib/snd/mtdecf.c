#include "common.h"
#include "ealib/shape.h"
#include "ealib/mtdecf.h"
#include "ealib/ealib.h"
#include "ealib/pathlib.h"
#include "ealib/refpack.h"
#include "ealib/system.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_operator_new);
#ifdef SKIP_ASM
void *CMTBLKDecf_operator_new(int size) {
    return CODANew(size);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_operator_delete);
#ifdef SKIP_ASM
void CMTBLKDecf_operator_delete(void *decoder) {
    CODADelete(decoder);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", getbits);
#ifdef SKIP_ASM
// Reads bits from a MicroTalk bit stream, least significant first.
int getbits(UTALKSTATE_CODA *bitReader, int n) {
    unsigned int bitBuffer = bitReader->shiftreg;
    int ret = bitBuffer & bitmask[n];
    bitReader->shiftreg >>= n;
    bitReader->bitcount -= n;
    if (bitReader->bitcount < 8) {
        bitReader->shiftreg |= *bitReader->dataptr++ << bitReader->bitcount;
        bitReader->bitcount += 8;
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", discardbits);
#ifdef SKIP_ASM
// Drops bits from a MicroTalk bit stream: shifts out k bits and appends the next byte when fewer than 8 remain.
void discardbits(UTALKSTATE_CODA *reader, int k) {
    unsigned int shifted = reader->shiftreg >> k;
    int n = reader->bitcount - k;
    reader->shiftreg = shifted;
    reader->bitcount = n;
    if (n < 8) {
        unsigned char *cursor = reader->dataptr;
        unsigned int nextByte = *cursor;
        reader->bitcount = n + 8;
        reader->dataptr = cursor + 1;
        reader->shiftreg = shifted | (nextByte << n);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", readsamples);
#ifdef SKIP_ASM
// Decodes the excitation of one MicroTalk subframe (108 samples, every stride-th one).
void readsamples(UTALKSTATE_CODA *state, int flag, float *out, int stride) {
    int node, pos, sym, n, i;

    if (flag != 0) {
        node = 0;
        pos = 0;
        do {
            sym = index_table[node][state->shiftreg & 0xFF];
            node = (decode_table + sym)->next;
            discardbits(state, decode_table[sym].bits);
            if (sym >= 4) {
                out[pos] = decode_table[sym].val;
                pos += stride;
            } else if (sym >= 2) {
                n = getbits(state, 6) + 7;
                if (stride * n + pos > 108) {
                    n = (108 - pos) / stride;
                }
                for (i = 0; i < n; i++) {
                    out[pos] = 0.0f;
                    pos += stride;
                }
            } else {
                i = 7;
                while (getbits(state, 1) == 1) {
                    i++;
                }
                if (getbits(state, 1) == 1) {
                    out[pos] = (float)i;
                } else {
                    out[pos] = (float)-i;
                }
                pos += stride;
            }
        } while (pos < 108);
    } else {
        for (i = 0; i < 108; i += stride) {
            pos = state->shiftreg & 3;
            if (pos == 1) {
                out[i] = -2.0f;
                discardbits(state, 2);
            } else if (pos == 3) {
                out[i] = 2.0f;
                discardbits(state, 2);
            } else {
                out[i] = 0.0f;
                discardbits(state, 1);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", interpolate);
#ifdef SKIP_ASM
// Fills in the skipped samples of a half-rate MicroTalk subframe.
void interpolate(float *samples) {
    int count;
    float *sample;

    sample = samples;
    count = 106;
    do {
        count -= 2;
        sample[0] = (sample[-1] + sample[1]) * 0.59738594f + (sample[-3] + sample[3]) * -0.11459156f
                    + (sample[-5] + sample[5]) * 0.01803268f;
        sample += 2;
    } while (count >= 0);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", reftolpc);
#ifdef SKIP_ASM
// Converts MicroTalk's 12 reflection coefficients into the 12 coefficients of the synthesis filter (lattice to direct
// form, done through the impulse response).
void reftolpc(float *coeffs, float *out) {
    float work[12];
    float y[12];
    int i, j;
    float sum;
    for (j = 10; j >= 0; j--)
        work[j + 1] = coeffs[j];
    work[0] = 1.0f;
    for (i = 0; i < 12; i++) {
        sum = -coeffs[11] * work[11];
        for (j = 10; j >= 0; j--) {
            sum -= coeffs[j] * work[j];
            work[j + 1] = coeffs[j] * sum + work[j];
        }
        work[0] = sum;
        y[i] = sum;
        { int k; for (k = 0; k < i; k++) sum -= out[k] * y[i - k - 1]; }
        out[i] = sum;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/mtdecf", filter);
#ifdef SKIP_ASM
// Runs the MicroTalk synthesis filter over decoded samples.
void filter(UTALKSTATE_CODA* utkState, int sampleIndex, int blockCount) {
    float lpc[12];

    reftolpc(utkState->coeff, lpc);
    lpcSynthesisFilter(blockCount, lpc, utkState->output, &utkState->data[sampleIndex]);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_initmut);
#ifdef SKIP_ASM
// Starts a MicroTalk decoder on new data.
void CMTBLKDecf_initmut(CMTBLKDecf *decoder, unsigned char *data, UTALKSTATE_CODA *utkState, int wholeInit) {
    int n;
    float gainStep;
    int i;

    utkState->bitcount = 8;
    utkState->dataptr = data + 1;
    utkState->shiftreg = *data;
    if (wholeInit != 0) {
        utkState->mode = getbits(utkState, 1);
        utkState->voicing_threshold = 0x20 - getbits(utkState, 4);
        n = getbits(utkState, 4);
        utkState->stepval[0] = (float)(unsigned)(n + 1) * 8.0f;
        i = getbits(utkState, 6);
        gainStep = (float)(unsigned)i * 0.001f + 1.04f;
        for (i = 1; i < 64; i++) {
            utkState->stepval[i] = utkState->stepval[i - 1] * gainStep;
        }
        for (i = 0; i < 12; i++) {
            utkState->coeff[i] = 0;
            utkState->output[i] = 0;
        }
        for (i = 323; i >= 0; i--) {
            utkState->history[i] = 0;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/mtdecf", decodemut);
#ifdef SKIP_ASM
// Decodes one frame, 432 samples in 4 subframes, into data: each subframe is a stretch of what was decoded before, by a
// pitch, plus noise, run through a filter that moves towards the frame's own.
void decodemut(UTALKSTATE_CODA *ctx) {
    float exc[118];
    float delta[12];
    int i;
    int j;
    int idx;
    int voiced;
    int pos;
    float pitchGain;
    float fixedGain;
    int align;
    int zero;
    int base;

    idx = getbits(ctx, 6);
    voiced = idx < ctx->voicing_threshold;
    delta[0] = (coeff_table[idx] - ctx->coeff[0]) * 0.25f;
    for (j = 1; j < 4; j++)
        delta[j] = (coeff_table[getbits(ctx, 6)] - ctx->coeff[j]) * 0.25f;
    for (j = 4; j < 12; j++)
        delta[j] = (coeff_table[getbits(ctx, 5) + 16] - ctx->coeff[j]) * 0.25f;

    for (i = 0; i < 4; i++) {
        pos = (i + 2) * 108 - getbits(ctx, 8);
        pitchGain = (float)(unsigned int)getbits(ctx, 4) * (1.0f / 15.0f);
        fixedGain = ctx->stepval[getbits(ctx, 6)];
        if (ctx->mode == 0) {
            readsamples(ctx, voiced, &exc[5], 1);
        } else {
            align = getbits(ctx, 1);
            zero = getbits(ctx, 1);
            readsamples(ctx, voiced, &exc[5 + align], 2);
            if (zero) {
                for (j = 0; j < 108; j += 2)
                    exc[j + 6 - align] = 0.0f;
            } else {
                for (j = 0; j < 5; j++)
                    exc[j] = 0.0f;
                for (j = 113; j < 118; j++)
                    exc[j] = 0.0f;
                interpolate(exc + 6 - align);
                fixedGain *= 0.5f;
            }
        }
        base = i * 108;
        for (j = 0; j < 108; j++)
            ctx->data[base + j] = pitchGain * ctx->history[pos + j] + fixedGain * exc[5 + j];
    }

    __builtin_memcpy(ctx->history, &ctx->data[108], sizeof(ctx->history));

    for (j = 0; j < 12; j++)
        ctx->coeff[j] += delta[j];
    filter(ctx, 0, 1);
    for (j = 0; j < 12; j++)
        ctx->coeff[j] += delta[j];
    filter(ctx, 12, 1);
    for (j = 0; j < 12; j++)
        ctx->coeff[j] += delta[j];
    filter(ctx, 24, 1);
    for (j = 0; j < 12; j++)
        ctx->coeff[j] += delta[j];
    filter(ctx, 36, 33);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_CMTBLKDecf);
#ifdef SKIP_ASM
void *CMTBLKDecf_CMTBLKDecf(CMTBLKDecf* decoder) {
    decoder->mbufframes = 0;
    decoder->mCodecVersion = 1;
    decoder->mRemainingSamples = 0;
    decoder->mSampleDataSize = 0;
    decoder->mRawframes = 0;
    decoder->mOffset = 0;
    decoder->mdoWholeInit = 0;
    decoder->mHasPCMData = 0;
    return decoder;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_Feed);
#ifdef SKIP_ASM
// Gives a MicroTalk decoder data to decode and starts it (CMTBLKDecf_initmut).
int CMTBLKDecf_Feed(CMTBLKDecf* decoder, unsigned char *data, int byteSize, int sampleCount) {
    int codecVersion;

    if (data == 0) return -1;
    if (decoder->mRemainingSamples != 0) return -1;
    codecVersion = decoder->mCodecVersion;
    decoder->mRemainingSamples = sampleCount;
    decoder->mSampleDataSize = byteSize;
    decoder->mbufframes = 0;
    decoder->mpSrc = data;
    if (codecVersion == 1) {
        if (*data == 238) {
            decoder->mHasPCMData = codecVersion;
        } else {
            decoder->mHasPCMData = 0;
        }
        CMTBLKDecf_initmut(decoder, data + 1, &decoder->mutstate, decoder->mdoWholeInit);
    } else {
        CMTBLKDecf_initmut(decoder, data, &decoder->mutstate, decoder->mdoWholeInit);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_Decode);
#ifdef SKIP_ASM
// Decodes up to max samples of a fed MicroTalk (UTK) stream into a float buffer and advances the caller's pointer.
int CMTBLKDecf_Decode(struct CMTBLKDecf *decoder, float **dstBuf, int max) {
    int chunk = decoder->mbufframes;
    int n, rem;
    if (decoder->mRemainingSamples == 0) {
        return 0;
    }
    n = decoder->mRemainingSamples;
    if (max < n) n = max;
    decoder->mpDst = *dstBuf;
    rem = n;
    while (rem > 0) {
        int bytes;
        if (rem < chunk) chunk = rem;
        bytes = chunk * 4;
        rem -= chunk;
        func_0041605C(decoder->mpDst, (char *)((0x1B0 - decoder->mbufframes) * 4 + (int)decoder) + 0x684, bytes);
        *(char **)&decoder->mpDst += bytes;
        decoder->mbufframes -= chunk;
        if (rem > 0) {
            decodemut(&decoder->mutstate);
            decoder->mbufframes = 432;
            chunk = 432;
            if (decoder->mCodecVersion == 1) {
                unsigned char *src = decoder->mutstate.dataptr;
                unsigned char *pcmSrc;
                pcmSrc = decoder->mpSrc = src - 1;
                if (decoder->mHasPCMData != 0) {
                    unsigned char *pi = (unsigned char *)&decoder->mOffset;
                    unsigned char *pn = (unsigned char *)&decoder->mRawframes;
                    float *pcmDst;
                    short j;
                    char swapped[2];
                    pi[0] = pcmSrc[1];
                    pi[1] = pcmSrc[0];
                    pn[0] = src[2];
                    pn[1] = src[1];
                    pcmSrc += 4;
                    decoder->mpSrc = decoder->mpSrc + decoder->mRawframes * 2 + 4;
                    pcmDst = &decoder->mutstate.data[decoder->mOffset];
                    decoder->mutstate.dataptr = decoder->mpSrc + 1;
                    for (j = 0; j < decoder->mRawframes; j++) {
                        swapped[0] = pcmSrc[1];
                        swapped[1] = pcmSrc[0];
                        pcmSrc += 2;
                        *pcmDst++ = (float)*(short *)swapped;
                    }
                    decoder->mHasPCMData = 0;
                }
                if (*decoder->mpSrc == 238) decoder->mHasPCMData = 1;
                decoder->mutstate.bitcount = 8;
                decoder->mutstate.shiftreg = *decoder->mutstate.dataptr;
                decoder->mutstate.dataptr++;
            }
        }
    }
    decoder->mRemainingSamples -= n;
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_GetState);
#ifdef SKIP_ASM
// Returns a snapshot of a MicroTalk decoder's resumable state.
struct MTFSTATE CMTBLKDecf_GetState(CMTBLKDecf* self) {
    struct MTFSTATE snapshot;
    snapshot.shiftreg = self->mutstate.shiftreg;
    snapshot.doWholeInit = self->mdoWholeInit;
    snapshot.bufframes = self->mbufframes;
    return snapshot;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_SetState);
#ifdef SKIP_ASM
// Restores a MicroTalk decoder's resumable state from a snapshot.
void CMTBLKDecf_SetState(CMTBLKDecf *decoder, MTFSTATE *snapshot, int unused) {
    decoder->mutstate.shiftreg = snapshot->shiftreg;
    decoder->mdoWholeInit = snapshot->doWholeInit;
    decoder->mbufframes = snapshot->bufframes;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_SetCodecVersion);
#ifdef SKIP_ASM
// Sets a MicroTalk decoder's codec version: 1 enables the revision with 0xEE-marked raw PCM patches.
void CMTBLKDecf_SetCodecVersion(CMTBLKDecf* decoder, int codecVersion) {
    decoder->mCodecVersion = codecVersion;
}
#endif
