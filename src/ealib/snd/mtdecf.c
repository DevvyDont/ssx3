#include "common.h"
#include "ealib/shape.h"
#include "ealib/mtdecf.h"
#include "ealib/ealib.h"
#include "ealib/pathlib.h"
#include "ealib/refpack.h"
#include "ealib/system.h"

#ifdef SKIP_ASM
extern void CMTBLKDecf_operator_delete(struct CMTBLKDecf *);
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_operator_new);
#ifdef SKIP_ASM
/**
 * Allocates memory for a MicroTalk decoder through the decoder library's allocator (CODANew); the size is passed on.
 *
 * The MicroTalk inits call it with 3432, then construct the decoder with CMTBLKDecf_CMTBLKDecf.
 *
 * @param size  the size in bytes
 * @return the memory
 */
int CMTBLKDecf_operator_new(int size) {
    return CODANew[0](size);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_operator_delete);
#ifdef SKIP_ASM
void CMTBLKDecf_operator_delete_D1D0(int) __asm__("CMTBLKDecf_operator_delete");
/**
 * Frees a MicroTalk decoder through the decoder library's deallocator (CODADelete).
 *
 * Called by the MicroTalk release functions.
 *
 * @param decoder  the decoder
 */
void CMTBLKDecf_operator_delete_D1D0(int decoder) {
    CODADelete[0](decoder);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", getbits);
#ifdef SKIP_ASM
/**
 * Reads bits from a MicroTalk bit stream, least significant first.
 *
 * Returns the low n bits of the bit buffer (shiftreg; masks bitmask), shifts them out and, when fewer than 8 bits
 * remain (bitcount), appends the next byte (dataptr).
 *
 * @param bitReader  the codec state whose bit reader is read
 * @param n  the number of bits
 * @return the bits
 */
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
/**
 * Drops bits from a MicroTalk bit stream: shifts out k bits and appends the next byte when fewer than 8 remain.
 *
 * Called by readsamples after a table lookup.
 *
 * @param reader  the stream state
 * @param k  the number of bits
 */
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
struct Hc_D2B0 { int next; int bits; float val; };
extern unsigned char index_table_D2B0[][256] __asm__("index_table");
extern struct Hc_D2B0 decode_table_D2B0[] __asm__("decode_table");

/**
 * Decodes the excitation of one MicroTalk subframe (108 samples, every stride-th one).
 *
 * Voiced frames use the variable-length code of tables index_table / decode_table: symbols 4 and up are values, 2-3 a run
 * of 7 to 70 zeros (6-bit length), 0-1 an escape (7 plus a unary count, then a sign bit). Unvoiced frames use 2-bit
 * codes: -2, +2, or 0 in a single bit.
 *
 * @param bs  the stream state
 * @param flag  non-zero for a voiced frame
 * @param out  the samples
 * @param stride  1, or 2 for the reduced-bandwidth mode
 */
void readsamples(char *bs, int flag, float *out, int stride) {
    int state, pos, sym, n, i, p;

    if (flag != 0) {
        state = 0;
        pos = 0;
        do {
        sym = index_table_D2B0[state][*(int *)(bs + 4) & 0xFF];
        state = (decode_table_D2B0 + sym)->next;
        discardbits(bs, decode_table_D2B0[sym].bits);
        if (sym >= 4) {
            out[pos] = decode_table_D2B0[sym].val;
            pos += stride;
        } else if (sym >= 2) {
            n = getbits(bs, 6) + 7;
            if (stride * n + pos > 108) {
                n = (108 - pos) / stride;
            }
            for (i = 0; i < n; i++) {
                out[pos] = 0.0f;
                pos += stride;
            }
        } else {
            i = 7;
            while (getbits(bs, 1) == 1) {
                i++;
            }
            if (getbits(bs, 1) == 1) {
                out[pos] = (float)i;
            } else {
                out[pos] = (float)-i;
            }
            pos += stride;
        }
        } while (pos < 108);
    } else {
        for (i = 0; i < 108; i += stride) {
            pos = *(int *)(bs + 4) & 3;
            if (pos == 1) {
                out[i] = -2.0f;
                discardbits(bs, 2);
            } else if (pos == 3) {
                out[i] = 2.0f;
                discardbits(bs, 2);
            } else {
                out[i] = 0.0f;
                discardbits(bs, 1);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", interpolate);
#ifdef SKIP_ASM
/**
 * Fills in the skipped samples of a half-rate MicroTalk subframe.
 *
 * Every second sample becomes 0.5974 * (x[-1] + x[+1]) - 0.1146 * (x[-3] + x[+3]) + 0.0180 * (x[-5] + x[+5]), for 54
 * samples. Called by decodemut.
 *
 * @param samples  the first sample to fill
 */
void interpolate(float *samples) {
    int count;
    float *sample;

    sample = samples;
    count = 106;
    do {
        count -= 2;
        sample[0] = (float) (((sample[-1] + sample[1]) * 0.59738594f) + ((sample[-3] + sample[3]) * -0.11459156f)
                             + ((sample[-5] + sample[5]) * 0.01803268f));
        sample += 2;
    } while (count >= 0);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", reftolpc);
#ifdef SKIP_ASM
/**
 * Converts MicroTalk's 12 reflection coefficients into the 12 coefficients of the synthesis filter (lattice to direct
 * form, done through the impulse response).
 *
 * Called by filter.
 *
 * @param a_  the reflection coefficients
 * @param out_  the filter coefficients
 */
void reftolpc(char *a_, void *out_) {
    float *coeffs = (float *)a_;
    float *out = (float *)out_;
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
/**
 * Runs the MicroTalk synthesis filter over decoded samples.
 *
 * Converts the current reflection coefficients (+0x114) to filter coefficients (reftolpc) and filters count blocks
 * of 12 samples of the decoded buffer (+0x684) from the index on, with the filter history at +0x144 (lpcSynthesisFilter).
 * Called by decodemut.
 *
 * @param utkState  the decoder state
 * @param sampleIndex  the first sample
 * @param blockCount  the number of 12-sample blocks
 */
void filter(UTALKSTATE_CODA* utkState, int sampleIndex, int blockCount) {
    char buf[0x30];

    reftolpc((char*)&utkState->coeff[0], buf);
    lpcSynthesisFilter(blockCount, buf, (char*)&utkState->output[0], (char*)&utkState->data[sampleIndex]);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_initmut);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Starts a MicroTalk decoder on new data.
 *
 * Points the bit reader at the data with its first byte loaded. For a whole init it also reads the stream header: the
 * reduced-bandwidth flag (1 bit), the voiced threshold (32 minus 4 bits) and the 64-entry fixed-gain table (base (4
 * bits + 1) * 8, each entry 1.04 + (6 bits) * 0.001 times the last); and it clears the reflection coefficients, filter
 * history and adaptive codebook.
 *
 * @param decoder  the decoder (unused)
 * @param data  the data
 * @param stateMem  the decoder state
 * @param wholeInit  non-zero for a whole init
 */
void CMTBLKDecf_initmut(char *decoder, unsigned char *data, char *stateMem, int wholeInit) {
    UTALKSTATE_CODA *utkState = (UTALKSTATE_CODA *)stateMem;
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
/* EA MicroTalk (UTK) frame decoder: reflection-coefficient deltas, 4 subframes
   of 108 samples, adaptive codebook shift and per-subframe synthesis. */

/**
 * Decodes one MicroTalk frame (432 samples) into the decoder's output buffer.
 *
 * Reads the targets of the 12 reflection coefficients (4 of 6 bits, 8 of 5 bits, table coeff_table); the first index
 * decides whether the frame is voiced. Each of the 4 subframes of 108 samples has a pitch lag (8 bits), pitch gain (4
 * bits / 15) and fixed gain (6-bit index); its excitation (readsamples, at half rate with interpolate or zeros in
 * the reduced-bandwidth mode) plus the adaptive codebook gives the samples. The codebook then shifts, and the filter
 * coefficients move to their targets in 4 steps while filter synthesises 12, 12, 12 and 396 samples.
 *
 * @param ctx  the decoder state
 */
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
/**
 * Constructs a MicroTalk decoder: clears its position (+0xD44), frame and byte counts (+0xD54, +0xD58), +0xD50 /
 * +0xD52, +0xD5C and +0xD60, and sets the codec version (+0xD64) to 1.
 *
 * @param decoder  the decoder
 * @return the decoder
 */
void *CMTBLKDecf_CMTBLKDecf(CMTBLKDecf* decoder) {
    decoder->mbufframes = 0;
    decoder->mCodecVersion = 1;
    decoder->mRemainingSamples = 0;
    decoder->mSampleDataSize = 0;
    decoder->mRawframes = 0;
    decoder->mOffset = 0;
    decoder->mdoWholeInit = 0;
    decoder->mHasPCMData = 0;
    return ((void*)decoder);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_Feed);
#ifdef SKIP_ASM
/**
 * Gives a MicroTalk decoder data to decode and starts it (CMTBLKDecf_initmut).
 *
 * Stores the frame count (+0xD54), size (+0xD58) and data (+0xD48) and rewinds (+0xD44). With codec version 1 (+0xD64)
 * the first byte is a marker skipped before decoding (0xEE sets +0xD60); the whole-init flag comes from +0xD5C.
 *
 * @param decoder  the decoder
 * @param data  the MicroTalk data
 * @param byteSize  its size
 * @param sampleCount  the frames it holds
 * @return 0, or -1 for null data or while the decoder still has frames left
 */
int CMTBLKDecf_Feed(CMTBLKDecf* decoder, unsigned char *data, int byteSize, int sampleCount) {
    int temp_8;

    if (data == 0) return -1;
    if (decoder->mRemainingSamples != 0) return -1;
    temp_8 = decoder->mCodecVersion;
    decoder->mRemainingSamples = sampleCount;
    decoder->mSampleDataSize = byteSize;
    decoder->mbufframes = 0;
    decoder->mpSrc = data;
    if (temp_8 == 1) {
        if (*data == 238) {
            decoder->mHasPCMData = temp_8;
        } else {
            decoder->mHasPCMData = 0;
        }
        CMTBLKDecf_initmut(((char*)decoder), data + 1, ((char*)decoder), decoder->mdoWholeInit);
    } else {
        CMTBLKDecf_initmut(((char*)decoder), data, ((char*)decoder), decoder->mdoWholeInit);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_Decode);
#ifdef SKIP_ASM
extern int func_0041605C_DE68(void *, void *, int) __asm__("func_0041605C");
/**
 * Decodes up to @p max samples of a fed MicroTalk (UTK) stream into a float buffer and advances the caller's pointer.
 *
 * The decoder (0xD68 bytes, made by CMTBLKDecf_CMTBLKDecf and fed by CMTBLKDecf_Feed) keeps one decoded 432-sample frame at
 * +0x684; +0xD44 counts the samples of it not yet handed out and +0xD54 the samples left in the whole fed block.
 * Returns 0 when +0xD54 is 0. Otherwise copies min(max, +0xD54) floats out (func_0041605C, a memcpy) to *@p dstBuf
 * (+0xD4C is the write cursor), decoding the next frame with decodemut whenever the current one runs out. With
 * codec version 1 (+0xD64, set by CMTBLKDecf_SetCodecVersion) the stream is the revision with raw PCM patches: after each frame the
 * bit reader is backed up one byte, and when the previous frame's marker byte was 0xEE (+0xD60) a big-endian offset
 * (+0xD52) and count (+0xD50) follow, then that many big-endian 16-bit samples that overwrite the decoded frame from
 * that offset; the next byte is checked for 0xEE again and the bit reader restarts after it. Quirk: *@p dstBuf itself is
 * not advanced; the caller adds the returned count.
 *
 * @param decoder  the decoder
 * @param dstBuf  points to the float output pointer (read once into +0xD4C)
 * @param max  the most samples to produce
 * @return the number of samples written (0 at the end of the fed data)
 */
int CMTBLKDecf_Decode(struct CMTBLKDecf *decoder, char **dstBuf, int max) {
    int chunk = ((int)decoder->mbufframes);
    int n, rem;
    if (decoder->mRemainingSamples == 0) {
        return 0;
    }
    n = decoder->mRemainingSamples;
    if (max < n) n = max;
    (*(char**)&decoder->mpDst) = *dstBuf;
    rem = n;
    while (rem > 0) {
        int bytes;
        if (rem < chunk) chunk = rem;
        bytes = chunk * 4;
        rem -= chunk;
        func_0041605C_DE68(((char*)decoder->mpDst), (char *)((0x1B0 - ((int)decoder->mbufframes)) * 4 + (int)decoder) + 0x684, bytes);
        (*(char**)&decoder->mpDst) += bytes;
        (*(int*)&decoder->mbufframes) -= chunk;
        if (rem > 0) {
            decodemut(decoder);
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
/**
 * Returns a snapshot of a MicroTalk decoder's resumable state.
 *
 * The 12-byte result holds the bit-reader shift register (+0x4), the samples left in the decoded frame (+0xD44) and the
 * whole-init flag (+0xD5C, which makes the next CMTBLKDecf_Feed re-read the codec header). CMTBLKDecf_SetState restores it;
 * SFILTER_unpackmtfinit and SFILTER_unpackmtlfinit take one, set the flag and put it back.
 *
 * @return the snapshot {shift register, frames left, whole-init flag}
 */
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
/**
 * Restores a MicroTalk decoder's resumable state from a snapshot.
 *
 * Copies the shift register to +0x4, the frames-left count to +0xD44 and the whole-init flag to +0xD5C (the layout
 * CMTBLKDecf_GetState returns). The third argument the callers pass (0) is not declared or used here.
 *
 * @param decoder  the decoder
 * @param snapshot  the 12-byte state from CMTBLKDecf_GetState
 */
void CMTBLKDecf_SetState(CMTBLKDecf* decoder, MTFSTATE* snapshot) {
    decoder->mutstate.shiftreg = snapshot->shiftreg;
    decoder->mdoWholeInit = (int) (snapshot->doWholeInit);
    decoder->mbufframes = snapshot->bufframes;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/mtdecf", CMTBLKDecf_SetCodecVersion);
#ifdef SKIP_ASM
/**
 * Sets a MicroTalk decoder's codec version (+0xD64): 1 enables the revision with 0xEE-marked raw PCM patches.
 *
 * SFILTER_unpackmtfinit passes 0 for stream revisions below 3 and 1 otherwise; CMTBLKDecf_CMTBLKDecf defaults it to 1.
 *
 * @param decoder  the decoder
 * @param codecVersion  the codec version (0 or 1)
 */
void CMTBLKDecf_SetCodecVersion(CMTBLKDecf* decoder, int codecVersion) {
    decoder->mCodecVersion = codecVersion;
}
#endif
