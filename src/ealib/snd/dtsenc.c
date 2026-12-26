#include "common.h"
#include "eeasm.h"
#include "ealib/sst.h"
#include "ealib/dtsenc.h"
#include "ealib/eedma.h"
#include "fakematch.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_install);
#ifdef SKIP_ASM
// Installs the output effect hooks: DTSENC_getBufferSizes, DTSENC_init and DTSENC_encodeFrame.
void DTSENC_install(void) {
    SNDDRV_dtsGetBufferSizes = DTSENC_getBufferSizes;
    SNDDRV_dtsInit = DTSENC_init;
    SNDDRV_dtsEncodeFrame = DTSENC_encodeFrame;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_dmaToScratchpad);
#ifdef SKIP_ASM
// Copies quadwords from main memory to the scratchpad with DMA channel 9 (to SPR).
void DTSENC_dmaToScratchpad(void *mem, void *spr, int qwordCount, int flags) {
    if (*D9_CHCR & CHCR_STR) {
        do {
        } while (*D9_CHCR & CHCR_STR);
    }
    *D9_MADR = (int)mem;
    *D9_SADR = (int)spr;
    *D9_QWC = qwordCount;
    *D9_CHCR = CHCR_STR;
    if ((flags & kSCRATCHDMA_WAIT) && (*D9_CHCR & CHCR_STR)) {
        do {
        } while (*D9_CHCR & CHCR_STR);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_dmaFromScratchpad);
#ifdef SKIP_ASM
// Copies quadwords from the scratchpad to main memory with DMA channel 8 (from SPR).
void DTSENC_dmaFromScratchpad(void *spr, void *mem, int qwordCount, int flags) {
    if (*D8_CHCR & CHCR_STR) {
        do {
        } while (*D8_CHCR & CHCR_STR);
    }
    *D8_MADR = (int)mem;
    *D8_SADR = (int)spr;
    *D8_QWC = qwordCount;
    *D8_CHCR = CHCR_STR;
    if ((flags & kSCRATCHDMA_WAIT) && (*D8_CHCR & CHCR_STR)) {
        do {
        } while (*D8_CHCR & CHCR_STR);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_writeBits);
#ifdef SKIP_ASM
// Appends the low n bits of a value, most significant first, to the DTS encoder's output frame.
void DTSENC_writeBits(int value, int n) {
    unsigned int fieldBits = value << (0x20 - n);
    int byte;
    int room;
    int take;
    int rem;
    fieldBits = fieldBits >> (0x20 - n);
    while (n > 0) {
        byte = DTSENC_state->bitpos >> 3;
        if (byte & 1)
            byte = byte - 1;
        else
            byte = byte + 1;
        room = 8 - (DTSENC_state->bitpos & 7);
        if (room == 8)
            DTSENC_state->frame[byte] = 0;
        take = (room >= n) ? n : room;
        rem = n - take;
        DTSENC_state->frame[byte] |= (fieldBits >> rem) << (room - take);
        n = rem;
        DTSENC_state->bitpos += take;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_writeFrameHeader);
#ifdef SKIP_ASM
// Writes the fixed header of a DTS frame into the encoder's output buffer.
void DTSENC_writeFrameHeader(void) {
    int i;
    int j;

    DTSENC_state->bitpos = 0;
    DTSENC_writeBits(0xF8724E1F, 0x20);
    DTSENC_writeBits(0xB3EE8, 0x20);
    DTSENC_writeBits(0x7FFE8001, 0x20);
    DTSENC_writeBits(0x0FC3C7DC, 0x1C);
    if (DTSENC_state->mode == kDTS_4_0) {
        DTSENC_writeBits(8, 6);
    } else {
        DTSENC_writeBits(9, 6);
    }
    DTSENC_writeBits(0x6E000, 19);
    DTSENC_writeBits((DTSENC_state->channels - 1) | 0x021C0000, 26);
    for (i = 0; i < DTSENC_state->channels; i++) DTSENC_writeBits(22, 5);
    for (i = 0; i < DTSENC_state->channels; i++) DTSENC_writeBits(23, 5);
    for (i = 0; i < DTSENC_state->channels; i++) DTSENC_writeBits(0, 3);
    for (i = 0; i < DTSENC_state->channels; i++) DTSENC_writeBits(3, 2);
    for (i = 0; i < DTSENC_state->channels; i++) DTSENC_writeBits(6, 3);
    for (i = 0; i < DTSENC_state->channels; i++) DTSENC_writeBits(6, 3);
    for (i = 0; i < DTSENC_state->channels; i++) DTSENC_writeBits(1, 1);
    for (j = 0; j < 4; j++) {
        for (i = 0; i < DTSENC_state->channels; i++) DTSENC_writeBits(3, 2);
    }
    for (j = 6; j < 11; j++) {
        for (i = 0; i < DTSENC_state->channels; i++) DTSENC_writeBits(7, 3);
    }
    DTSENC_writeBits(8, 5);
    for (i = 0; i < DTSENC_state->channels; i++) DTSENC_writeBits(0, 0x18);
    for (i = 0; i < DTSENC_state->channels; i++) {
        j = 0;
        switch (DTSENC_state->mode) {
        case kDTS_4_0:
            for (; j < 14; j++) DTSENC_writeBits(13, 5);
            for (; j < 24; j++) DTSENC_writeBits(11, 5);
            break;
        case kDTS_5_1:
        default:
            for (; j < 5; j++) DTSENC_writeBits(13, 5);
            for (; j < 14; j++) DTSENC_writeBits(11, 5);
            for (; j < 24; j++) DTSENC_writeBits(8, 5);
            break;
        }
    }
    for (i = 0; i < DTSENC_state->channels; i++) {
        DTSENC_writeBits(0, 0x18);
        DTSENC_writeBits(0, 0x18);
    }
    if (DTSENC_state->mode == kDTS_4_0) {
        DTSENC_state->frame[0xE8] = 0;
        DTSENC_state->frame[0x7CB] = 0xFF;
        DTSENC_state->frame[0x7CA] = 0xFF;
    } else {
        DTSENC_state->frame[0x7D5] |= 7;
        DTSENC_state->frame[0x7D4] = 0xFF;
        DTSENC_state->frame[0x7D7] = 0xF8;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_encodeLfe);
#ifdef SKIP_ASM
// Encodes a frame of the LFE channel: 8 decimated samples as 8-bit codes plus their scale-factor index.
void DTSENC_encodeLfe(short *lfeInput, signed char *out, signed char *out8) {
    float buf[8];
    float max;
    float min;
    float scale;
    int i;
    int n;
    int idx;

    max = 0.0f;
    min = 0.0f;
    DTSENC_decimateLfe(lfeInput, buf, DTSENC_state->lfehistory, DTSENC_lfeFilter);
    for (i = 0; i < 8; i++) {
        if (max < buf[i]) {
            max = buf[i];
        } else if (buf[i] < min) {
            min = buf[i];
        }
    }
    min = -min;
    if (max < min) {
        max = min;
    }
    if (max < 4.0f) {
        idx = DTSENC_smallScaleIndex[(int)max];
    } else {
        n = (int)((float)*(int *)&max * 6.524646e-7f) - 696;
        idx = n + 1;
        if (max < (float)DTSENC_scaleFactors[n]) {
            idx = n;
        }
    }
    *out = idx;
    scale = 1.0f / (float)DTSENC_scaleFactors[idx] * 28.571428f;
    for (i = 0; i < 8; i++) {
        out8[i] = (int)(buf[i] * scale);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_analyzeChannel);
#ifdef SKIP_ASM
// Runs one channel's 512 input samples through the DTS encoder's subband analysis filterbank.
void DTSENC_analyzeChannel(short *pcmInput, DTSVEC *bandSamples, float *history) {
    short useSprDma;
    int i;
    if (!(DTSENC_work->onscratchpad == 0)) {
        useSprDma = 0;
        if (((unsigned int)pcmInput & 0x70000000) != 0x70000000) {
            useSprDma = ((unsigned int)history & 0x70000000) != 0x70000000;
        }
    } else {
        useSprDma = 0;
    }
    if (useSprDma) {
        DTSENC_dmaToScratchpad(history, DTSENC_work->input, DTSENC_state->history >> 2, 0);
        DTSENC_convertPcmToFloat((long *)pcmInput, (DTSVEC *)(DTSENC_work->input + DTSENC_state->history), 0x200);
        if (*D9_CHCR & CHCR_STR) {
            do {
            } while (*D9_CHCR & CHCR_STR);
        }
    } else {
        DTSENC_copyBlock((DTSVEC *)history, (DTSVEC *)DTSENC_work->input, DTSENC_state->history);
    }
    i = 0;
    do {
        if (useSprDma) {
            if (DTSENC_state->history == 0xE0) {
                DTSENC_windowBlock4Tap((DTSVEC *)(DTSENC_work->input + i * 0x80), DTSENC_work->window,
                                       DTSENC_work->block1);
            } else if (DTSENC_state->history == 352) {
                DTSENC_windowBlock6Tap((DTSVEC *)(DTSENC_work->input + i * 0x80), DTSENC_work->window,
                                       DTSENC_work->block1);
            } else {
                DTSENC_windowBlock8Tap((DTSVEC *)(DTSENC_work->input + i * 0x80), DTSENC_work->window,
                                       DTSENC_work->block1);
            }
        } else {
            DTSENC_convertPcmToFloat((long *)pcmInput, (DTSVEC *)(DTSENC_work->input + DTSENC_state->history), 0x80);
            if (DTSENC_state->history == 0xE0) {
                DTSENC_windowBlock4Tap((DTSVEC *)DTSENC_work->input, DTSENC_work->window, DTSENC_work->block1);
            } else if (DTSENC_state->history == 352) {
                DTSENC_windowBlock6Tap((DTSVEC *)DTSENC_work->input, DTSENC_work->window, DTSENC_work->block1);
            } else {
                DTSENC_windowBlock8Tap((DTSVEC *)DTSENC_work->input, DTSENC_work->window, DTSENC_work->block1);
            }
            DTSENC_copyBlock((DTSVEC *)(DTSENC_work->input + 0x80), (DTSVEC *)DTSENC_work->input,
                             DTSENC_state->history);
        }
        i++;
        pcmInput += 0x80;
        DTSENC_transformStage1(DTSENC_work->block1);
        DTSENC_transformStage2(DTSENC_work->block1, DTSENC_work->block2);
        DTSENC_transformStage3(DTSENC_work->block2, DTSENC_work->block1);
        DTSENC_transformStage4(DTSENC_work->block1, DTSENC_work->block2);
        DTSENC_transformStage5(DTSENC_work->block2, DTSENC_work->block1);
        DTSENC_transformStage6(DTSENC_work->block1, DTSENC_work->coefs6);
        DTSENC_transformStage7(DTSENC_work->block1, DTSENC_work->coefs7, DTSENC_work->block2);
        DTSENC_transformStage8(DTSENC_work->block2, DTSENC_work->coefs8, DTSENC_work->block1);
        DTSENC_transformStage9(DTSENC_work->block1, DTSENC_work->coefs9, DTSENC_work->block2);
        DTSENC_transformStage10(DTSENC_work->block2, DTSENC_work->coefs10, bandSamples, 0x40);
        bandSamples += 1;
    } while (i < 4);
    if (useSprDma) {
        DTSENC_dmaFromScratchpad(DTSENC_work->input + 0x200, history, DTSENC_state->history >> 2, kSCRATCHDMA_WAIT);
    } else {
        DTSENC_copyBlock((DTSVEC *)DTSENC_work->input, (DTSVEC *)history, DTSENC_state->history);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_quantizeChannel40);
#ifdef SKIP_ASM
// Quantizes and packs one channel's subband samples for a DTS 4.0 frame (mode 1).
void DTSENC_quantizeChannel40(int ch) {
    DTSENCCHANNEL *blk;
    unsigned char *sf;
    unsigned char *out;
    unsigned short *quantized;
    unsigned char *codeBytes;
    float x;
    int i;
    int n;
    int idx;

    blk = DTSENC_state->channel[ch];
    DTSENC_findBandPeaks(DTSENC_work->subbands, DTSENC_work->input);
    sf = blk->scalefactors;
    for (i = 0; i < 24; i++) {
        x = DTSENC_work->input[i] * DTSENC_state->peakscale[i];
        if (x < 4.0f) {
            idx = DTSENC_smallScaleIndex[(int)x];
        } else {
            n = (int)((float)*(int *)&x * 6.524646e-7f) - 696;
            idx = n + 1;
            if (x < (float)DTSENC_scaleFactors[n]) {
                idx = n;
            }
        }
        blk->scalefactors[i] = idx;
    }
    out = DTSENC_state->frame + (ch * 220 + 234);
    quantized = DTSENC_work->codes;
    for (i = 0; i < 14; i++) {
        DTSENC_quantize10Bit(DTSENC_work->subbands[i], quantized, 1.0f / (float)DTSENC_scaleFactors[sf[i]]);
        out[1] = quantized[0] >> 2;
        out[0] = (quantized[0] << 6) | (quantized[1] >> 4);
        out[3] = (quantized[1] << 4) | (quantized[2] >> 6);
        out[2] = (quantized[2] << 2) | (quantized[3] >> 8);
        out[5] = quantized[3];
        out[4] = quantized[4] >> 2;
        out[7] = (quantized[4] << 6) | (quantized[5] >> 4);
        out[6] = (quantized[5] << 4) | (quantized[6] >> 6);
        out[9] = (quantized[6] << 2) | (quantized[7] >> 8);
        out[8] = quantized[7];
        out[0x371] = quantized[8] >> 2;
        out[0x370] = (quantized[8] << 6) | (quantized[9] >> 4);
        out[0x373] = (quantized[9] << 4) | (quantized[10] >> 6);
        out[0x372] = (quantized[10] << 2) | (quantized[11] >> 8);
        out[0x375] = quantized[11];
        out[0x374] = quantized[12] >> 2;
        out[0x377] = (quantized[12] << 6) | (quantized[13] >> 4);
        out[0x376] = (quantized[13] << 4) | (quantized[14] >> 6);
        out[0x379] = (quantized[14] << 2) | (quantized[15] >> 8);
        out[0x378] = quantized[15];
        out += 10;
    }
    for (; i < 24; i++) {
        DTSENC_quantize8Bit(DTSENC_work->subbands[i], quantized, 1.0f / (float)DTSENC_scaleFactors[sf[i]]);
        codeBytes = (unsigned char *)quantized;
        out[1] = codeBytes[0];
        out[0] = codeBytes[1];
        out[3] = codeBytes[2];
        out[2] = codeBytes[3];
        out[5] = codeBytes[4];
        out[4] = codeBytes[5];
        out[7] = codeBytes[6];
        out[6] = codeBytes[7];
        out[0x371] = codeBytes[8];
        out[0x370] = codeBytes[9];
        out[0x373] = codeBytes[10];
        out[0x372] = codeBytes[11];
        out[0x375] = codeBytes[12];
        out[0x374] = codeBytes[13];
        out[0x377] = codeBytes[14];
        out[0x376] = codeBytes[15];
        out += 8;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_packScaleFactors40);
#ifdef SKIP_ASM
// Packs every channel's 24 scale-factor indices (7 bits each) into a DTS 4.0 frame.
void DTSENC_packScaleFactors40(void) {
    unsigned char *outCursor;
    unsigned char *sf;
    int i;

    outCursor = DTSENC_state->frame + 0x8D;
    for (i = 0; i < DTSENC_state->channels; i += 2) {
        sf = DTSENC_state->channel[i]->scalefactors;
        outCursor[-1] = (sf[0] << 1) | (sf[1] >> 6);
        outCursor[2] = (sf[1] << 2) | (sf[2] >> 5);
        outCursor[1] = (sf[2] << 3) | (sf[3] >> 4);
        outCursor[4] = (sf[3] << 4) | (sf[4] >> 3);
        outCursor[3] = (sf[4] << 5) | (sf[5] >> 2);
        outCursor[6] = (sf[5] << 6) | (sf[6] >> 1);
        outCursor[5] = sf[7] | (sf[6] << 7);
        outCursor[8] = (sf[8] << 1) | (sf[9] >> 6);
        outCursor[7] = (sf[9] << 2) | (sf[10] >> 5);
        outCursor[10] = (sf[10] << 3) | (sf[11] >> 4);
        outCursor[9] = (sf[11] << 4) | (sf[12] >> 3);
        outCursor[12] = (sf[12] << 5) | (sf[13] >> 2);
        outCursor[11] = (sf[13] << 6) | (sf[14] >> 1);
        outCursor[14] = sf[15] | (sf[14] << 7);
        outCursor[13] = (sf[16] << 1) | (sf[17] >> 6);
        outCursor[16] = (sf[17] << 2) | (sf[18] >> 5);
        outCursor[15] = (sf[18] << 3) | (sf[19] >> 4);
        outCursor[18] = (sf[19] << 4) | (sf[20] >> 3);
        outCursor[17] = (sf[20] << 5) | (sf[21] >> 2);
        outCursor[20] = (sf[21] << 6) | (sf[22] >> 1);
        outCursor[19] = sf[23] | (sf[22] << 7);
        sf = DTSENC_state->channel[i + 1]->scalefactors;
        outCursor[22] = (sf[0] << 1) | (sf[1] >> 6);
        outCursor[21] = (sf[1] << 2) | (sf[2] >> 5);
        outCursor[24] = (sf[2] << 3) | (sf[3] >> 4);
        outCursor[23] = (sf[3] << 4) | (sf[4] >> 3);
        outCursor[26] = (sf[4] << 5) | (sf[5] >> 2);
        outCursor[25] = (sf[5] << 6) | (sf[6] >> 1);
        outCursor[28] = sf[7] | (sf[6] << 7);
        outCursor[27] = (sf[8] << 1) | (sf[9] >> 6);
        outCursor[30] = (sf[9] << 2) | (sf[10] >> 5);
        outCursor[29] = (sf[10] << 3) | (sf[11] >> 4);
        outCursor[32] = (sf[11] << 4) | (sf[12] >> 3);
        outCursor[31] = (sf[12] << 5) | (sf[13] >> 2);
        outCursor[34] = (sf[13] << 6) | (sf[14] >> 1);
        outCursor[33] = sf[15] | (sf[14] << 7);
        outCursor[36] = (sf[16] << 1) | (sf[17] >> 6);
        outCursor[35] = (sf[17] << 2) | (sf[18] >> 5);
        outCursor[38] = (sf[18] << 3) | (sf[19] >> 4);
        outCursor[37] = (sf[19] << 4) | (sf[20] >> 3);
        outCursor[40] = (sf[20] << 5) | (sf[21] >> 2);
        outCursor[39] = (sf[21] << 6) | (sf[22] >> 1);
        outCursor[42] = sf[23] | (sf[22] << 7);
        outCursor += 42;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_quantizeChannel51);
#ifdef SKIP_ASM
// Quantizes and packs one channel's subband samples for a DTS 5.1 frame (mode 2).
void DTSENC_quantizeChannel51(int ch) {
    DTSENCCHANNEL *blk;
    unsigned char *sf;
    unsigned char *out;
    unsigned short *quantized;
    float x;
    int i;
    int n;
    int idx;

    blk = DTSENC_state->channel[ch];
    DTSENC_findBandPeaks(DTSENC_work->subbands, DTSENC_work->input);
    sf = blk->scalefactors;
    for (i = 0; i < 24; i++) {
        x = DTSENC_work->input[i] * DTSENC_state->peakscale[i];
        if (x < 4.0f) {
            idx = DTSENC_smallScaleIndex[(int)x];
        } else {
            n = (int)((float)*(int *)&x * 6.524646e-7f) - 696;
            idx = n + 1;
            if (x < (float)DTSENC_scaleFactors[n]) {
                idx = n;
            }
        }
        blk->scalefactors[i] = idx;
    }
    out = DTSENC_state->frame + (ch * 172 + 284);
    quantized = DTSENC_work->codes;
    for (i = 0; i < 5; i++) {
        DTSENC_quantize10Bit(DTSENC_work->subbands[i], quantized, 1.0f / (float)DTSENC_scaleFactors[sf[i]]);
        out[1] = (out[1] & 0xF8) | (quantized[0] >> 7);
        out[0] = (quantized[0] << 1) | (quantized[1] >> 9);
        out[3] = quantized[1] >> 1;
        out[2] = (quantized[1] << 7) | (quantized[2] >> 3);
        out[5] = (quantized[2] << 5) | (quantized[3] >> 5);
        out[4] = (quantized[3] << 3) | (quantized[4] >> 7);
        out[7] = (quantized[4] << 1) | (quantized[5] >> 9);
        out[6] = quantized[5] >> 1;
        out[9] = (quantized[5] << 7) | (quantized[6] >> 3);
        out[8] = (quantized[6] << 5) | (quantized[7] >> 5);
        out[0xB] = (out[0xB] & 7) | (quantized[7] << 3);
        out[0x35D] = (out[0x35D] & 0xF8) | (quantized[8] >> 7);
        out[0x35C] = (quantized[8] << 1) | (quantized[9] >> 9);
        out[0x35F] = quantized[9] >> 1;
        out[0x35E] = (quantized[9] << 7) | (quantized[10] >> 3);
        out[0x361] = (quantized[10] << 5) | (quantized[11] >> 5);
        out[0x360] = (quantized[11] << 3) | (quantized[12] >> 7);
        out[0x363] = (quantized[12] << 1) | (quantized[13] >> 9);
        out[0x362] = quantized[13] >> 1;
        out[0x365] = (quantized[13] << 7) | (quantized[14] >> 3);
        out[0x364] = (quantized[14] << 5) | (quantized[15] >> 5);
        out[0x367] = (out[0x367] & 7) | (quantized[15] << 3);
        out += 10;
    }
    for (; i < 14; i++) {
        DTSENC_quantize8Bit(DTSENC_work->subbands[i], quantized, 1.0f / (float)DTSENC_scaleFactors[sf[i]]);
        out[1] = (out[1] & 0xF8) | (((unsigned char *)quantized)[0] >> 5);
        out[0] = (((unsigned char *)quantized)[0] << 3) | (((unsigned char *)quantized)[1] >> 5);
        out[3] = (((unsigned char *)quantized)[1] << 3) | (((unsigned char *)quantized)[2] >> 5);
        out[2] = (((unsigned char *)quantized)[2] << 3) | (((unsigned char *)quantized)[3] >> 5);
        out[5] = (((unsigned char *)quantized)[3] << 3) | (((unsigned char *)quantized)[4] >> 5);
        out[4] = (((unsigned char *)quantized)[4] << 3) | (((unsigned char *)quantized)[5] >> 5);
        out[7] = (((unsigned char *)quantized)[5] << 3) | (((unsigned char *)quantized)[6] >> 5);
        out[6] = (((unsigned char *)quantized)[6] << 3) | (((unsigned char *)quantized)[7] >> 5);
        out[9] = (out[9] & 7) | (((unsigned char *)quantized)[7] << 3);
        out[0x35D] = (out[0x35D] & 0xF8) | (((unsigned char *)quantized)[8] >> 5);
        out[0x35C] = (((unsigned char *)quantized)[8] << 3) | (((unsigned char *)quantized)[9] >> 5);
        out[0x35F] = (((unsigned char *)quantized)[9] << 3) | (((unsigned char *)quantized)[10] >> 5);
        out[0x35E] = (((unsigned char *)quantized)[10] << 3) | (((unsigned char *)quantized)[11] >> 5);
        out[0x361] = (((unsigned char *)quantized)[11] << 3) | (((unsigned char *)quantized)[12] >> 5);
        out[0x360] = (((unsigned char *)quantized)[12] << 3) | (((unsigned char *)quantized)[13] >> 5);
        out[0x363] = (((unsigned char *)quantized)[13] << 3) | (((unsigned char *)quantized)[14] >> 5);
        out[0x362] = (((unsigned char *)quantized)[14] << 3) | (((unsigned char *)quantized)[15] >> 5);
        out[0x365] = (out[0x365] & 7) | (((unsigned char *)quantized)[15] << 3);
        out += 8;
    }
    for (; i < 24; i += 2) {
        DTSENC_quantize5Bit(DTSENC_work->subbands[i], quantized, 1.0f / (float)DTSENC_scaleFactors[sf[i]]);
        out[1] = (out[1] & 0xF8) | (((unsigned char *)quantized)[0] >> 2);
        out[0] = (((unsigned char *)quantized)[0] << 6) | (((unsigned char *)quantized)[1] << 1)
                | (((unsigned char *)quantized)[2] >> 4);
        out[3] = (((unsigned char *)quantized)[2] << 4) | (((unsigned char *)quantized)[3] >> 1);
        out[2] = (((unsigned char *)quantized)[3] << 7) | (((unsigned char *)quantized)[4] << 2)
                | (((unsigned char *)quantized)[5] >> 3);
        out[5] = ((unsigned char *)quantized)[6] | (((unsigned char *)quantized)[5] << 5);
        out[4] = (out[4] & 7) | (((unsigned char *)quantized)[7] << 3);
        out[0x35D] = (out[0x35D] & 0xF8) | (((unsigned char *)quantized)[8] >> 2);
        out[0x35C] = (((unsigned char *)quantized)[8] << 6) | (((unsigned char *)quantized)[9] << 1)
                | (((unsigned char *)quantized)[10] >> 4);
        out[0x35F] = (((unsigned char *)quantized)[10] << 4) | (((unsigned char *)quantized)[11] >> 1);
        out[0x35E] = (((unsigned char *)quantized)[11] << 7) | (((unsigned char *)quantized)[12] << 2)
                | (((unsigned char *)quantized)[13] >> 3);
        out[0x361] = ((unsigned char *)quantized)[14] | (((unsigned char *)quantized)[13] << 5);
        out[0x360] = (out[0x360] & 7) | (((unsigned char *)quantized)[15] << 3);
        DTSENC_quantize5Bit(DTSENC_work->subbands[i + 1], quantized,
                            1.0f / (float)DTSENC_scaleFactors[sf[i + 1]]);
        out[4] = (out[4] & 0xF8) | (((unsigned char *)quantized)[0] >> 2);
        out[7] = (((unsigned char *)quantized)[0] << 6) | (((unsigned char *)quantized)[1] << 1)
                | (((unsigned char *)quantized)[2] >> 4);
        out[6] = (((unsigned char *)quantized)[2] << 4) | (((unsigned char *)quantized)[3] >> 1);
        out[9] = (((unsigned char *)quantized)[3] << 7) | (((unsigned char *)quantized)[4] << 2)
                | (((unsigned char *)quantized)[5] >> 3);
        out[8] = ((unsigned char *)quantized)[6] | (((unsigned char *)quantized)[5] << 5);
        out[0xB] = (out[0xB] & 7) | (((unsigned char *)quantized)[7] << 3);
        out[0x360] = (out[0x360] & 0xF8) | (((unsigned char *)quantized)[8] >> 2);
        out[0x363] = (((unsigned char *)quantized)[8] << 6) | (((unsigned char *)quantized)[9] << 1)
                | (((unsigned char *)quantized)[10] >> 4);
        out[0x362] = (((unsigned char *)quantized)[10] << 4) | (((unsigned char *)quantized)[11] >> 1);
        out[0x365] = (((unsigned char *)quantized)[11] << 7) | (((unsigned char *)quantized)[12] << 2)
                | (((unsigned char *)quantized)[13] >> 3);
        out[0x364] = ((unsigned char *)quantized)[14] | (((unsigned char *)quantized)[13] << 5);
        out[0x367] = (out[0x367] & 7) | (((unsigned char *)quantized)[15] << 3);
        out += 10;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_packScaleFactors51);
#ifdef SKIP_ASM
// Packs the scale factors and the LFE channel into a DTS 5.1 frame (mode 2).
void DTSENC_packScaleFactors51(short **pcm) {
    signed char vals[8];
    signed char idx;
    unsigned char *outCursor;
    unsigned char *sf;
    DTSENCCHANNEL *blk;
    int i;

    outCursor = DTSENC_state->frame + 0xAA;
    for (i = 0; i < DTSENC_state->channels; i++) {
        blk = DTSENC_state->channel[i];
        sf = blk->scalefactors;
        if (i & 1) {
            outCursor[-1] = (outCursor[-1] & 0xF8) | (sf[0] >> 4);
            outCursor[2] = (sf[0] << 4) | (sf[1] >> 3);
            outCursor[1] = (sf[1] << 5) | (sf[2] >> 2);
            outCursor[4] = (sf[2] << 6) | (sf[3] >> 1);
            outCursor[3] = (sf[3] << 7) | sf[4];
            outCursor[6] = (sf[5] << 1) | (sf[6] >> 6);
            outCursor[5] = (sf[6] << 2) | (sf[7] >> 5);
            outCursor[8] = (sf[7] << 3) | (sf[8] >> 4);
            outCursor[7] = (sf[8] << 4) | (sf[9] >> 3);
            outCursor[10] = (sf[9] << 5) | (sf[10] >> 2);
            outCursor[9] = (sf[10] << 6) | (sf[11] >> 1);
            outCursor[12] = (sf[11] << 7) | sf[12];
            outCursor[11] = (sf[13] << 1) | (sf[14] >> 6);
            outCursor[14] = (sf[14] << 2) | (sf[15] >> 5);
            outCursor[13] = (sf[15] << 3) | (sf[16] >> 4);
            outCursor[16] = (sf[16] << 4) | (sf[17] >> 3);
            outCursor[15] = (sf[17] << 5) | (sf[18] >> 2);
            outCursor[18] = (sf[18] << 6) | (sf[19] >> 1);
            outCursor[17] = (sf[19] << 7) | sf[20];
            outCursor[20] = (sf[21] << 1) | (sf[22] >> 6);
            outCursor[19] = (sf[22] << 2) | (sf[23] >> 5);
            outCursor[21] = (outCursor[21] & 7) | (sf[23] << 3);
        } else {
            outCursor[1] = (outCursor[1] & 0xF8) | (sf[0] >> 4);
            outCursor[0] = (sf[0] << 4) | (sf[1] >> 3);
            outCursor[3] = (sf[1] << 5) | (sf[2] >> 2);
            outCursor[2] = (sf[2] << 6) | (sf[3] >> 1);
            outCursor[5] = (sf[3] << 7) | sf[4];
            outCursor[4] = (sf[5] << 1) | (sf[6] >> 6);
            outCursor[7] = (sf[6] << 2) | (sf[7] >> 5);
            outCursor[6] = (sf[7] << 3) | (sf[8] >> 4);
            outCursor[9] = (sf[8] << 4) | (sf[9] >> 3);
            outCursor[8] = (sf[9] << 5) | (sf[10] >> 2);
            outCursor[11] = (sf[10] << 6) | (sf[11] >> 1);
            outCursor[10] = (sf[11] << 7) | sf[12];
            outCursor[13] = (sf[13] << 1) | (sf[14] >> 6);
            outCursor[12] = (sf[14] << 2) | (sf[15] >> 5);
            outCursor[15] = (sf[15] << 3) | (sf[16] >> 4);
            outCursor[14] = (sf[16] << 4) | (sf[17] >> 3);
            outCursor[17] = (sf[17] << 5) | (sf[18] >> 2);
            outCursor[16] = (sf[18] << 6) | (sf[19] >> 1);
            outCursor[19] = (sf[19] << 7) | sf[20];
            outCursor[18] = (sf[21] << 1) | (sf[22] >> 6);
            outCursor[21] = (sf[22] << 2) | (sf[23] >> 5);
            outCursor[20] = (outCursor[20] & 7) | (sf[23] << 3);
        }
        outCursor += 21;
    }
    outCursor = DTSENC_state->frame + 0x113;
    DTSENC_encodeLfe(pcm[5], &idx, vals);
    outCursor[-1] = (outCursor[-1] & 0xF8) | (vals[0] >> 5);
    outCursor[2] = (vals[0] << 5) | (vals[1] >> 5);
    outCursor[1] = (vals[1] << 5) | (vals[2] >> 5);
    outCursor[4] = (vals[2] << 5) | (vals[3] >> 5);
    outCursor[3] = (vals[3] << 5) | (vals[4] >> 5);
    outCursor[6] = (vals[4] << 5) | (vals[5] >> 5);
    outCursor[5] = (vals[5] << 5) | (vals[6] >> 5);
    outCursor[8] = (vals[6] << 5) | (vals[7] >> 5);
    outCursor[7] = (vals[7] << 5) | ((unsigned char)idx >> 5);
    outCursor[10] = (outCursor[10] & 7) | (idx << 5);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_getBufferSizes);
#ifdef SKIP_ASM
// Returns the two buffer sizes the DTS encoder needs for a mode and quality.
int DTSENC_getBufferSizes(int mode, int quality, int *outStateSize, int *outWorkSize) {
    int w, channelCount;
    if (quality < 0) return -2;
    if (quality < 34) w = 0xE0;
    else if (quality < 67) w = 352;
    else if (quality < 101) w = 0x1E0;
    else return -2;
    if (mode == kDTS_4_0) channelCount = 4;
    else if (mode == kDTS_5_1) channelCount = 5;
    else return -1;
    *outStateSize = (w * 4 + 0x3C) * channelCount + 168;
    *outWorkSize = (w + (w + 0x200)) * 4 + 0xC00;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_init);
#ifdef SKIP_ASM
// Sets up the DTS encoder state in a buffer for a mode and quality.
int DTSENC_init(int mode, int rate, char *buf) {
    int i;
    int j;

    buf = (char *)((((int)buf - 1) | 0xF) + 1);
    DTSENC_state = (DTSENCSTATE *)buf;
    buf += 0x98;
    if (rate < 0) {
        return -2;
    }
    if (rate < 34) {
        DTSENC_state->history = 0xE0;
    } else if (rate < 67) {
        DTSENC_state->history = 352;
    } else if (rate < 101) {
        DTSENC_state->history = 0x1E0;
    } else {
        return -2;
    }
    if (mode == kDTS_4_0) {
        DTSENC_state->channels = 4;
    } else if (mode == kDTS_5_1) {
        DTSENC_state->channels = 5;
    } else {
        return -1;
    }
    DTSENC_state->frame = 0;
    DTSENC_state->mode = mode;
    for (i = 0; i < DTSENC_state->channels; i++) {
        DTSENCCHANNEL *blk;
        buf = (char *)((((int)buf - 1) | 0xF) + 1);
        blk = (DTSENCCHANNEL *)buf;
        DTSENC_state->channel[i] = blk;
        buf = (char *)((((int)buf + 0x1C - 1) | 0xF) + 1);
        blk->history = (float *)buf;
        buf += DTSENC_state->history * 4;
        for (j = 0; j < DTSENC_state->history; j++) {
            DTSENC_state->channel[i]->history[j] = 0;
        }
    }
    for (i = 0; i < 6; i++) {
        DTSENC_state->lfehistory[i] = 0;
    }
    i = 0;
    switch (mode) {
    case kDTS_4_0:
        for (; i < 14; i++) {
            DTSENC_state->peakscale[i] = 1.0f / 511.0f;
            DTSENC_scaledTransformCoefs[i] = DTSENC_transformCoefs[i] / 0.010999918f;
        }
        for (; i < 24; i++) {
            DTSENC_state->peakscale[i] = 1.0f / 127.0f;
            DTSENC_scaledTransformCoefs[i] = DTSENC_transformCoefs[i] / 0.035000086f;
        }
        break;
    case kDTS_5_1:
    default:
        for (; i < 5; i++) {
            DTSENC_state->peakscale[i] = 1.0f / 511.0f;
            DTSENC_scaledTransformCoefs[i] = DTSENC_transformCoefs[i] / 0.010999918f;
        }
        for (; i < 14; i++) {
            DTSENC_state->peakscale[i] = 1.0f / 127.0f;
            DTSENC_scaledTransformCoefs[i] = DTSENC_transformCoefs[i] / 0.035000086f;
        }
        for (; i < 24; i++) {
            DTSENC_state->peakscale[i] = 1.0f / 15.0f;
            DTSENC_scaledTransformCoefs[i] = DTSENC_transformCoefs[i] / 0.19000006f;
        }
        break;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_encodeFrame);
#ifdef SKIP_ASM
// Encodes one DTS frame from the channels' PCM input into an output buffer.
int DTSENC_encodeFrame(char **channels, char *out, char *work) {
    int i;

    if ((int)out & 1) {
        return -3;
    }
    work = (char *)((((int)work - 1) | 0xF) + 1);
    DTSENC_work = (DTSENCWORK *)work;
    DTSENC_work->onscratchpad = ((int)work & 0x70000000) == 0x70000000;
    if (DTSENC_work->onscratchpad) {
        work += sizeof(DTSENCWORK);
        DTSENC_work->window = (DTSVEC *)work;
        if (DTSENC_state->history == 0xE0) {
            DTSENC_dmaToScratchpad(DTSENC_window4Tap, work, 0x40, 0);
            work += 0x400;
        } else if (DTSENC_state->history == 352) {
            DTSENC_dmaToScratchpad(DTSENC_window6Tap, work, 0x60, 0);
            work += 0x600;
        } else {
            DTSENC_dmaToScratchpad(DTSENC_window8Tap, work, 0x80, 0);
            work += 0x800;
        }
        DTSENC_work->input = (float *)work;
        work += (DTSENC_state->history + 0x200) * 4;
        DTSENC_work->coefs6 = (DTSVEC *)work;
        DTSENC_work->coefs7 = (DTSVEC *)work + 1;
        DTSENC_work->coefs8 = (DTSVEC *)work + 3;
        DTSENC_work->coefs9 = (DTSVEC *)work + 6;
        DTSENC_work->coefs10 = (DTSVEC *)work + 12;
        DTSENC_dmaToScratchpad(DTSENC_coefs6, work, 18, kSCRATCHDMA_WAIT);
    } else {
        DTSENC_work->input = (float *)(work + sizeof(DTSENCWORK));
        if (DTSENC_state->history == 0xE0) {
            DTSENC_work->window = DTSENC_window4Tap;
        } else if (DTSENC_state->history == 352) {
            DTSENC_work->window = DTSENC_window6Tap;
        } else if (DTSENC_state->history == 0x1E0) {
            DTSENC_work->window = DTSENC_window8Tap;
        }
        DTSENC_work->coefs6 = DTSENC_coefs6;
        DTSENC_work->coefs7 = D_0044C990;
        DTSENC_work->coefs8 = D_0044C9B0;
        DTSENC_work->coefs9 = D_0044C9E0;
        DTSENC_work->coefs10 = (DTSVEC *)DTSENC_scaledTransformCoefs;
    }
    if (DTSENC_state->frame != (unsigned char *)out) {
        DTSENC_state->frame = (unsigned char *)out;
        DTSENC_state->bitpos = 0;
        DTSENC_writeFrameHeader();
    }
    for (i = 0; i < DTSENC_state->channels; i++) {
        if ((int)channels[i] & 0xF) {
            return -3;
        }
        DTSENC_analyzeChannel((short *)channels[i], (DTSVEC *)DTSENC_work->subbands, DTSENC_state->channel[i]->history);
        if (DTSENC_state->mode == kDTS_4_0) {
            DTSENC_quantizeChannel40(i);
        } else {
            DTSENC_quantizeChannel51(i);
        }
    }
    if (DTSENC_state->mode == kDTS_4_0) {
        DTSENC_packScaleFactors40();
    } else {
        DTSENC_packScaleFactors51((short **)channels);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_copyBlock);
#ifdef SKIP_ASM
#include "fakematch.h"
#if EE_INLINE_ASM
// PORT: PS2-only VU0 inline asm (load eight consecutive vec4 rows into vf1..vf8).
static inline void vu0Load8_F3E0(const DTSVEC *p) {
    __asm__ volatile(
        "lqc2       $vf1, 0x0(%0)\n"
        "lqc2       $vf2, 0x10(%0)\n"
        "lqc2       $vf3, 0x20(%0)\n"
        "lqc2       $vf4, 0x30(%0)\n"
        "lqc2       $vf5, 0x40(%0)\n"
        "lqc2       $vf6, 0x50(%0)\n"
        "lqc2       $vf7, 0x60(%0)\n"
        "lqc2       $vf8, 0x70(%0)\n"
        : : "r"(p) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf1..vf6 to rows 0..5).
static inline void vu0Store6_F3E0(DTSVEC *d) {
    __asm__ volatile(
        "sqc2       $vf1, 0x0(%0)\n"
        "sqc2       $vf2, 0x10(%0)\n"
        "sqc2       $vf3, 0x20(%0)\n"
        "sqc2       $vf4, 0x30(%0)\n"
        "sqc2       $vf5, 0x40(%0)\n"
        "sqc2       $vf6, 0x50(%0)\n"
        : : "r"(d) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf7 to row 6).
static inline void vu0StoreV7_F3E0(DTSVEC *d) {
    __asm__ volatile("sqc2       $vf7, 0x60(%0)\n" : : "r"(d) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf8 to row 7).
static inline void vu0StoreV8_F3E0(DTSVEC *d) {
    __asm__ volatile("sqc2       $vf8, 0x70(%0)\n" : : "r"(d) : "memory");
}
#endif /* EE_INLINE_ASM */

// FAKEMATCH: FM_REG("$2") pin on the block counter i (global.c's set_preference ties `i = n >> 5` to n's a2;
// retail counts in v0); plain form 99.13%.
// The goto loop has no loop notes, so gcc does not align its label (a do-while gets an alignment slot: 94.78).
// Copies a block of words through VU0 registers, 128 bytes (eight quadwords) per pass.
void DTSENC_copyBlock(DTSVEC *src, DTSVEC *dst, unsigned int n) {
#if EE_INLINE_ASM
    register int i FM_REG("$2") = n >> 5;
top:
    vu0Load8_F3E0(src);
    vu0Store6_F3E0(dst);
    i--;
    vu0StoreV7_F3E0(dst);
    src += 8;
    vu0StoreV8_F3E0(dst);
    dst += 8;
    if (i != 0) goto top;
#else
    int passes = n >> 5; /* the loop tests at the bottom: one pass at least */

    do {
        int row;
        for (row = 0; row < 8; row++)
            dst[row] = src[row];
        src += 8;
        dst += 8;
    } while (--passes != 0);
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_convertPcmToFloat);
#ifdef SKIP_ASM
#include "fakematch.h"
#if EE_INLINE_ASM
// PORT: hand-written MMI + VU0 asm (pextlh/psraw have no gcc 2.95 pattern; the fixed $7..$10 are registers no
// allocator picks here: gcc's own choice was v1/a0..a2, 87.74): loads 16 16-bit samples, widens each to a 32-bit
// lane as sample << 8 (pextlh with $0, then psraw 8), moves them to vf1..vf4 and converts them to float. A port
// writes dst[k] = (float)(src[k] * 256) in C.
static inline void mmiSamplesToFloat_F440(const long *s) {
    __asm__ volatile(
        "ld         $7, 0x0(%0)\n"
        "ld         $8, 0x8(%0)\n"
        "ld         $9, 0x10(%0)\n"
        "ld         $10, 0x18(%0)\n"
        "pextlh     $7, $7, $0\n"
        "pextlh     $8, $8, $0\n"
        "pextlh     $9, $9, $0\n"
        "pextlh     $10, $10, $0\n"
        "psraw      $7, $7, 8\n"
        "psraw      $8, $8, 8\n"
        "psraw      $9, $9, 8\n"
        "psraw      $10, $10, 8\n"
        "qmtc2.ni   $7, $vf1\n"
        "qmtc2.ni   $8, $vf2\n"
        "qmtc2.ni   $9, $vf3\n"
        "qmtc2.ni   $10, $vf4\n"
        "vitof0.xyzw $vf1, $vf1\n"
        "vitof0.xyzw $vf2, $vf2\n"
        "vitof0.xyzw $vf3, $vf3\n"
        "vitof0.xyzw $vf4, $vf4\n"
        : : "r"(s) : "$7", "$8", "$9", "$10", "memory");
}

// PORT: PS2-only VU0 inline asm (store vf1, vf2 to rows 0, 1).
static inline void vu0Store12_F440(DTSVEC *d) {
    __asm__ volatile(
        "sqc2       $vf1, 0x0(%0)\n"
        "sqc2       $vf2, 0x10(%0)\n"
        : : "r"(d) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf3 to row 2).
static inline void vu0StoreV3_F440(DTSVEC *d) {
    __asm__ volatile("sqc2       $vf3, 0x20(%0)\n" : : "r"(d) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf4 to row 3).
static inline void vu0StoreV4_F440(DTSVEC *d) {
    __asm__ volatile("sqc2       $vf4, 0x30(%0)\n" : : "r"(d) : "memory");
}
#endif /* EE_INLINE_ASM */

// PORT: hand-written MMI sample conversion (mmiSamplesToFloat_F440 above: pextlh/psraw, fixed $7..$10); a port
// replaces it with a C int16-to-float loop.
// FAKEMATCH: FM_REG("$2") pin on the block counter i (global.c's set_preference ties `i = n >> 4` to n's a2;
// retail counts in v0); plain form 99.35%.
// Converts 16-bit PCM samples to floats scaled by 256, sixteen samples per pass.
void DTSENC_convertPcmToFloat(long *src, DTSVEC *dst, unsigned int n) {
#if EE_INLINE_ASM
    register int i FM_REG("$2") = n >> 4;
top:
    mmiSamplesToFloat_F440(src);
    vu0Store12_F440(dst);
    i--;
    vu0StoreV3_F440(dst);
    src += 4;
    vu0StoreV4_F440(dst);
    dst += 4;
    if (i != 0) goto top;
#else
    const short *samples = (const short *)src;
    int passes = n >> 4; /* the loop tests at the bottom: one pass at least */

    do {
        int sample;
        for (sample = 0; sample < 16; sample++)
            dst[sample / 4].lanes[sample % 4] = (float)(samples[sample] * 256);
        samples += 16;
        dst += 4;
    } while (--passes != 0);
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_windowBlock4Tap);
#ifdef SKIP_ASM
// NOTE: retail pads this function's object with two nops up to the next 16-byte boundary; that padding is a pad
// segment in the yaml, not code, so nothing here emits it.
// Windows one block for the DTS analysis filterbank with the 0xE0-length prototype filter (4 taps per output).
// PORT: hand-written VU0 + MMI loop: each pass computes out_j = sum_t b[t] * a[j + 2t] (t < 4, j < 4; b rows at
// stride 0x100, a rows at stride 0x80) in ACC (vmula/vmadda), moves the four sums to $7..$10, transposes them with
// pextlw/pextuw/pcpyld/pcpyud (no gcc 2.95 pattern) and stores them with sq. The counter and pointer steps are
// hand-scheduled between the sq stores; a C loop gets there only by carrying $9/$11/$12 across separate asm
// statements behind gcc's back, so the loop stays one block. A port replaces it with a C multiply-accumulate
// loop and a 4x4 transpose.
void DTSENC_windowBlock4Tap(DTSVEC *input, DTSVEC *weights, DTSVEC *out) {
#if EE_INLINE_ASM
    int i = 16; /* 16 passes, four outputs each */
    __asm__ volatile(
        ".set noreorder\n"
        "1:\n"
        "lqc2       $vf1, 0x0(%2)\n"
        "lqc2       $vf2, 0x100(%2)\n"
        "lqc2       $vf3, 0x200(%2)\n"
        "lqc2       $vf4, 0x300(%2)\n"
        "lqc2       $vf5, 0x0(%1)\n"
        "lqc2       $vf6, 0x80(%1)\n"
        "lqc2       $vf7, 0x100(%1)\n"
        "lqc2       $vf8, 0x180(%1)\n"
        "lqc2       $vf9, 0x200(%1)\n"
        "lqc2       $vf10, 0x280(%1)\n"
        "lqc2       $vf11, 0x300(%1)\n"
        "lqc2       $vf12, 0x380(%1)\n"
        "lqc2       $vf13, 0x400(%1)\n"
        "lqc2       $vf14, 0x480(%1)\n"
        "vmula.xyzw ACC, $vf1, $vf5\n"
        "vmadda.xyzw ACC, $vf2, $vf7\n"
        "vmadda.xyzw ACC, $vf3, $vf9\n"
        "vmadd.xyzw $vf5, $vf4, $vf11\n"
        "vmula.xyzw ACC, $vf1, $vf6\n"
        "vmadda.xyzw ACC, $vf2, $vf8\n"
        "vmadda.xyzw ACC, $vf3, $vf10\n"
        "vmadd.xyzw $vf6, $vf4, $vf12\n"
        "vmula.xyzw ACC, $vf1, $vf7\n"
        "vmadda.xyzw ACC, $vf2, $vf9\n"
        "vmadda.xyzw ACC, $vf3, $vf11\n"
        "vmadd.xyzw $vf7, $vf4, $vf13\n"
        "vmula.xyzw ACC, $vf1, $vf8\n"
        "vmadda.xyzw ACC, $vf2, $vf10\n"
        "vmadda.xyzw ACC, $vf3, $vf12\n"
        "vmadd.xyzw $vf8, $vf4, $vf14\n"
        "qmfc2.ni   $7, $vf5\n"
        "qmfc2.ni   $8, $vf6\n"
        "qmfc2.ni   $9, $vf7\n"
        "qmfc2.ni   $10, $vf8\n"
        "pextlw     $11, $8, $7\n"
        "pextuw     $8, $8, $7\n"
        "pextlw     $12, $10, $9\n"
        "pextuw     $10, $10, $9\n"
        "pcpyld     $7, $12, $11\n"
        "pcpyud     $9, $11, $12\n"
        "pcpyld     $11, $10, $8\n"
        "pcpyud     $12, $8, $10\n"
        "sq         $7, 0x0(%3)\n"
        "addiu      %0, %0, -0x1\n"
        "sq         $9, 0x10(%3)\n"
        "addiu      %1, %1, 0x10\n"
        "sq         $11, 0x20(%3)\n"
        "addiu      %2, %2, 0x10\n"
        "sq         $12, 0x30(%3)\n"
        "bnez       %0, 1b\n"
        "addiu      %3, %3, 0x40\n"
        ".set reorder\n"
        : "+r"(i), "+r"(input), "+r"(weights), "+r"(out)
        :
        : "$7", "$8", "$9", "$10", "$11", "$12", "memory");
#else
    int pass, output, lane, tap;

    /* pass p: output j is the sum over the taps t of weights[p + 16 t] * input[p + 8 j + 16 t], stored transposed */
    for (pass = 0; pass < 16; pass++) {
        for (output = 0; output < 4; output++) {
            for (lane = 0; lane < 4; lane++) {
                float total = weights[pass].lanes[lane] * input[pass + 8 * output].lanes[lane];
                for (tap = 1; tap < 4; tap++)
                    total += weights[pass + 16 * tap].lanes[lane] * input[pass + 8 * output + 16 * tap].lanes[lane];
                out[4 * pass + lane].lanes[output] = total;
            }
        }
    }
#endif /* EE_INLINE_ASM */
}

// Retail pads two nops after this function (the next EA object file's .text starts 16-byte aligned);
// tools/gen/hybrid_src.py keeps it as asm in the hybrid build, whose .s carries the pad.
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_windowBlock6Tap);
#ifdef SKIP_ASM
// Windows one block for the DTS analysis filterbank with the 0x160-length prototype filter (6 taps per output).
// PORT: hand-written VU0 + MMI loop: each pass computes out_j = sum_t b[t] * a[j + 2t] (t < 6, j < 4; b rows at
// stride 0x100, a rows at stride 0x80) in ACC (vmula/vmadda), moves the four sums to $7..$10, transposes them with
// pextlw/pextuw/pcpyld/pcpyud (no gcc 2.95 pattern) and stores them with sq. The counter and pointer steps are
// hand-scheduled between the sq stores; a C loop gets there only by carrying $9/$11/$12 across separate asm
// statements behind gcc's back, so the loop stays one block. A port replaces it with a C multiply-accumulate
// loop and a 4x4 transpose.
void DTSENC_windowBlock6Tap(DTSVEC *input, DTSVEC *weights, DTSVEC *out) {
#if EE_INLINE_ASM
    int i = 16; /* 16 passes, four outputs each */
    __asm__ volatile(
        ".set noreorder\n"
        "1:\n"
        "lqc2       $vf1, 0x0(%2)\n"
        "lqc2       $vf2, 0x100(%2)\n"
        "lqc2       $vf3, 0x200(%2)\n"
        "lqc2       $vf4, 0x300(%2)\n"
        "lqc2       $vf5, 0x400(%2)\n"
        "lqc2       $vf6, 0x500(%2)\n"
        "lqc2       $vf7, 0x0(%1)\n"
        "lqc2       $vf8, 0x80(%1)\n"
        "lqc2       $vf9, 0x100(%1)\n"
        "lqc2       $vf10, 0x180(%1)\n"
        "lqc2       $vf11, 0x200(%1)\n"
        "lqc2       $vf12, 0x280(%1)\n"
        "lqc2       $vf13, 0x300(%1)\n"
        "lqc2       $vf14, 0x380(%1)\n"
        "lqc2       $vf15, 0x400(%1)\n"
        "lqc2       $vf16, 0x480(%1)\n"
        "lqc2       $vf17, 0x500(%1)\n"
        "lqc2       $vf18, 0x580(%1)\n"
        "lqc2       $vf19, 0x600(%1)\n"
        "lqc2       $vf20, 0x680(%1)\n"
        "vmula.xyzw ACC, $vf1, $vf7\n"
        "vmadda.xyzw ACC, $vf2, $vf9\n"
        "vmadda.xyzw ACC, $vf3, $vf11\n"
        "vmadda.xyzw ACC, $vf4, $vf13\n"
        "vmadda.xyzw ACC, $vf5, $vf15\n"
        "vmadd.xyzw $vf7, $vf6, $vf17\n"
        "vmula.xyzw ACC, $vf1, $vf8\n"
        "vmadda.xyzw ACC, $vf2, $vf10\n"
        "vmadda.xyzw ACC, $vf3, $vf12\n"
        "vmadda.xyzw ACC, $vf4, $vf14\n"
        "vmadda.xyzw ACC, $vf5, $vf16\n"
        "vmadd.xyzw $vf8, $vf6, $vf18\n"
        "vmula.xyzw ACC, $vf1, $vf9\n"
        "vmadda.xyzw ACC, $vf2, $vf11\n"
        "vmadda.xyzw ACC, $vf3, $vf13\n"
        "vmadda.xyzw ACC, $vf4, $vf15\n"
        "vmadda.xyzw ACC, $vf5, $vf17\n"
        "vmadd.xyzw $vf9, $vf6, $vf19\n"
        "vmula.xyzw ACC, $vf1, $vf10\n"
        "vmadda.xyzw ACC, $vf2, $vf12\n"
        "vmadda.xyzw ACC, $vf3, $vf14\n"
        "vmadda.xyzw ACC, $vf4, $vf16\n"
        "vmadda.xyzw ACC, $vf5, $vf18\n"
        "vmadd.xyzw $vf10, $vf6, $vf20\n"
        "qmfc2.ni   $7, $vf7\n"
        "qmfc2.ni   $8, $vf8\n"
        "qmfc2.ni   $9, $vf9\n"
        "qmfc2.ni   $10, $vf10\n"
        "pextlw     $11, $8, $7\n"
        "pextuw     $8, $8, $7\n"
        "pextlw     $12, $10, $9\n"
        "pextuw     $10, $10, $9\n"
        "pcpyld     $7, $12, $11\n"
        "pcpyud     $9, $11, $12\n"
        "pcpyld     $11, $10, $8\n"
        "pcpyud     $12, $8, $10\n"
        "sq         $7, 0x0(%3)\n"
        "addiu      %0, %0, -0x1\n"
        "sq         $9, 0x10(%3)\n"
        "addiu      %1, %1, 0x10\n"
        "sq         $11, 0x20(%3)\n"
        "addiu      %2, %2, 0x10\n"
        "sq         $12, 0x30(%3)\n"
        "bnez       %0, 1b\n"
        "addiu      %3, %3, 0x40\n"
        ".set reorder\n"
        : "+r"(i), "+r"(input), "+r"(weights), "+r"(out)
        :
        : "$7", "$8", "$9", "$10", "$11", "$12", "memory");
#else
    int pass, output, lane, tap;

    /* pass p: output j is the sum over the taps t of weights[p + 16 t] * input[p + 8 j + 16 t], stored transposed */
    for (pass = 0; pass < 16; pass++) {
        for (output = 0; output < 4; output++) {
            for (lane = 0; lane < 4; lane++) {
                float total = weights[pass].lanes[lane] * input[pass + 8 * output].lanes[lane];
                for (tap = 1; tap < 6; tap++)
                    total += weights[pass + 16 * tap].lanes[lane] * input[pass + 8 * output + 16 * tap].lanes[lane];
                out[4 * pass + lane].lanes[output] = total;
            }
        }
    }
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_windowBlock8Tap);
#ifdef SKIP_ASM
// NOTE: retail pads this function's object with two nops up to the next 16-byte boundary; that padding is a pad
// segment in the yaml, not code, so nothing here emits it.
// Windows one block for the DTS analysis filterbank with the 0x1E0-length prototype filter (8 taps per output).
// PORT: hand-written VU0 + MMI loop: each pass computes out_j = sum_t b[t] * a[j + 2t] (t < 8, j < 4; b rows at
// stride 0x100, a rows at stride 0x80) in ACC (vmula/vmadda), moves the four sums to $7..$10, transposes them with
// pextlw/pextuw/pcpyld/pcpyud (no gcc 2.95 pattern) and stores them with sq. The counter and pointer steps are
// hand-scheduled between the sq stores; a C loop gets there only by carrying $9/$11/$12 across separate asm
// statements behind gcc's back, so the loop stays one block. A port replaces it with a C multiply-accumulate
// loop and a 4x4 transpose.
void DTSENC_windowBlock8Tap(DTSVEC *input, DTSVEC *weights, DTSVEC *out) {
#if EE_INLINE_ASM
    int i = 16; /* 16 passes, four outputs each */
    __asm__ volatile(
        ".set noreorder\n"
        "1:\n"
        "lqc2       $vf1, 0x0(%2)\n"
        "lqc2       $vf2, 0x100(%2)\n"
        "lqc2       $vf3, 0x200(%2)\n"
        "lqc2       $vf4, 0x300(%2)\n"
        "lqc2       $vf5, 0x400(%2)\n"
        "lqc2       $vf6, 0x500(%2)\n"
        "lqc2       $vf7, 0x600(%2)\n"
        "lqc2       $vf8, 0x700(%2)\n"
        "lqc2       $vf9, 0x0(%1)\n"
        "lqc2       $vf10, 0x80(%1)\n"
        "lqc2       $vf11, 0x100(%1)\n"
        "lqc2       $vf12, 0x180(%1)\n"
        "lqc2       $vf13, 0x200(%1)\n"
        "lqc2       $vf14, 0x280(%1)\n"
        "lqc2       $vf15, 0x300(%1)\n"
        "lqc2       $vf16, 0x380(%1)\n"
        "lqc2       $vf17, 0x400(%1)\n"
        "lqc2       $vf18, 0x480(%1)\n"
        "lqc2       $vf19, 0x500(%1)\n"
        "lqc2       $vf20, 0x580(%1)\n"
        "lqc2       $vf21, 0x600(%1)\n"
        "lqc2       $vf22, 0x680(%1)\n"
        "lqc2       $vf23, 0x700(%1)\n"
        "lqc2       $vf24, 0x780(%1)\n"
        "lqc2       $vf25, 0x800(%1)\n"
        "lqc2       $vf26, 0x880(%1)\n"
        "vmula.xyzw ACC, $vf1, $vf9\n"
        "vmadda.xyzw ACC, $vf2, $vf11\n"
        "vmadda.xyzw ACC, $vf3, $vf13\n"
        "vmadda.xyzw ACC, $vf4, $vf15\n"
        "vmadda.xyzw ACC, $vf5, $vf17\n"
        "vmadda.xyzw ACC, $vf6, $vf19\n"
        "vmadda.xyzw ACC, $vf7, $vf21\n"
        "vmadd.xyzw $vf9, $vf8, $vf23\n"
        "vmula.xyzw ACC, $vf1, $vf10\n"
        "vmadda.xyzw ACC, $vf2, $vf12\n"
        "vmadda.xyzw ACC, $vf3, $vf14\n"
        "vmadda.xyzw ACC, $vf4, $vf16\n"
        "vmadda.xyzw ACC, $vf5, $vf18\n"
        "vmadda.xyzw ACC, $vf6, $vf20\n"
        "vmadda.xyzw ACC, $vf7, $vf22\n"
        "vmadd.xyzw $vf10, $vf8, $vf24\n"
        "vmula.xyzw ACC, $vf1, $vf11\n"
        "vmadda.xyzw ACC, $vf2, $vf13\n"
        "vmadda.xyzw ACC, $vf3, $vf15\n"
        "vmadda.xyzw ACC, $vf4, $vf17\n"
        "vmadda.xyzw ACC, $vf5, $vf19\n"
        "vmadda.xyzw ACC, $vf6, $vf21\n"
        "vmadda.xyzw ACC, $vf7, $vf23\n"
        "vmadd.xyzw $vf11, $vf8, $vf25\n"
        "vmula.xyzw ACC, $vf1, $vf12\n"
        "vmadda.xyzw ACC, $vf2, $vf14\n"
        "vmadda.xyzw ACC, $vf3, $vf16\n"
        "vmadda.xyzw ACC, $vf4, $vf18\n"
        "vmadda.xyzw ACC, $vf5, $vf20\n"
        "vmadda.xyzw ACC, $vf6, $vf22\n"
        "vmadda.xyzw ACC, $vf7, $vf24\n"
        "vmadd.xyzw $vf12, $vf8, $vf26\n"
        "qmfc2.ni   $7, $vf9\n"
        "qmfc2.ni   $8, $vf10\n"
        "qmfc2.ni   $9, $vf11\n"
        "qmfc2.ni   $10, $vf12\n"
        "pextlw     $11, $8, $7\n"
        "pextuw     $8, $8, $7\n"
        "pextlw     $12, $10, $9\n"
        "pextuw     $10, $10, $9\n"
        "pcpyld     $7, $12, $11\n"
        "pcpyud     $9, $11, $12\n"
        "pcpyld     $11, $10, $8\n"
        "pcpyud     $12, $8, $10\n"
        "sq         $7, 0x0(%3)\n"
        "addiu      %0, %0, -0x1\n"
        "sq         $9, 0x10(%3)\n"
        "addiu      %1, %1, 0x10\n"
        "sq         $11, 0x20(%3)\n"
        "addiu      %2, %2, 0x10\n"
        "sq         $12, 0x30(%3)\n"
        "bnez       %0, 1b\n"
        "addiu      %3, %3, 0x40\n"
        ".set reorder\n"
        : "+r"(i), "+r"(input), "+r"(weights), "+r"(out)
        :
        : "$7", "$8", "$9", "$10", "$11", "$12", "memory");
#else
    int pass, output, lane, tap;

    /* pass p: output j is the sum over the taps t of weights[p + 16 t] * input[p + 8 j + 16 t], stored transposed */
    for (pass = 0; pass < 16; pass++) {
        for (output = 0; output < 4; output++) {
            for (lane = 0; lane < 4; lane++) {
                float total = weights[pass].lanes[lane] * input[pass + 8 * output].lanes[lane];
                for (tap = 1; tap < 8; tap++)
                    total += weights[pass + 16 * tap].lanes[lane] * input[pass + 8 * output + 16 * tap].lanes[lane];
                out[4 * pass + lane].lanes[output] = total;
            }
        }
    }
#endif /* EE_INLINE_ASM */
}

// Retail pads two nops after this function (the next EA object file's .text starts 16-byte aligned);
// tools/gen/hybrid_src.py keeps it as asm in the hybrid build, whose .s carries the pad.
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_transformStage1);
#ifdef SKIP_ASM
#include "fakematch.h"
#if EE_INLINE_ASM
// PORT: PS2-only VU0 inline asm (lo: rows 0..3 to vf1..vf4 and rows 32..35 to vf9..vf12; hi = lo + 31: rows 28..31
// to vf5..vf8 and rows 60..63 to vf13..vf16).
static inline void vu0LoadButterfly_F800(const DTSVEC *lo, const DTSVEC *hi) {
    __asm__ volatile(
        "lqc2       $vf9, 0x200(%0)\n"
        "lqc2       $vf10, 0x210(%0)\n"
        "lqc2       $vf11, 0x220(%0)\n"
        "lqc2       $vf12, 0x230(%0)\n"
        "lqc2       $vf13, 0x1D0(%1)\n"
        "lqc2       $vf14, 0x1E0(%1)\n"
        "lqc2       $vf15, 0x1F0(%1)\n"
        "lqc2       $vf16, 0x200(%1)\n"
        "lqc2       $vf1, 0x0(%0)\n"
        "lqc2       $vf2, 0x10(%0)\n"
        "lqc2       $vf3, 0x20(%0)\n"
        "lqc2       $vf4, 0x30(%0)\n"
        "lqc2       $vf5, -0x30(%1)\n"
        "lqc2       $vf6, -0x20(%1)\n"
        "lqc2       $vf7, -0x10(%1)\n"
        "lqc2       $vf8, 0x0(%1)\n"
        : : "r"(lo), "r"(hi) : "memory");
}

// PORT: PS2-only VU0 inline asm (butterfly: sums and differences of the mirrored rows).
static inline void vu0Butterfly_F800(void) {
    __asm__ volatile(
        "vadd.xyzw  $vf16, $vf9, $vf16\n"
        "vadd.xyzw  $vf15, $vf10, $vf15\n"
        "vadd.xyzw  $vf14, $vf11, $vf14\n"
        "vadd.xyzw  $vf13, $vf12, $vf13\n"
        "vsub.xyzw  $vf9, $vf1, $vf8\n"
        "vsub.xyzw  $vf10, $vf2, $vf7\n"
        "vsub.xyzw  $vf11, $vf3, $vf6\n"
        "vsub.xyzw  $vf12, $vf4, $vf5\n"
        "vsub.xyzw  $vf8, $vf8, $vf1\n"
        "vsub.xyzw  $vf7, $vf7, $vf2\n"
        "vsub.xyzw  $vf6, $vf6, $vf3\n"
        "vsub.xyzw  $vf5, $vf5, $vf4\n"
        "vsub.xyzw  $vf1, $vf9, $vf16\n"
        "vsub.xyzw  $vf2, $vf10, $vf15\n"
        "vsub.xyzw  $vf3, $vf11, $vf14\n"
        "vsub.xyzw  $vf4, $vf12, $vf13\n"
        "vsub.xyzw  $vf8, $vf8, $vf16\n"
        "vsub.xyzw  $vf7, $vf7, $vf15\n"
        "vsub.xyzw  $vf6, $vf6, $vf14\n"
        "vsub.xyzw  $vf5, $vf5, $vf13\n");
}

// PORT: PS2-only VU0 inline asm (store vf1..vf4 to the front rows, vf5 and vf6 to the back rows).
static inline void vu0StoreFront4Back2_F800(DTSVEC *lo, DTSVEC *hi) {
    __asm__ volatile(
        "sqc2       $vf1, 0x0(%0)\n"
        "sqc2       $vf2, 0x10(%0)\n"
        "sqc2       $vf3, 0x20(%0)\n"
        "sqc2       $vf4, 0x30(%0)\n"
        "sqc2       $vf5, -0x30(%1)\n"
        "sqc2       $vf6, -0x20(%1)\n"
        : : "r"(lo), "r"(hi) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf7 to back row -1).
static inline void vu0StoreV7_F800(DTSVEC *hi) {
    __asm__ volatile("sqc2       $vf7, -0x10(%0)\n" : : "r"(hi) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf8 to back row 0).
static inline void vu0StoreV8_F800(DTSVEC *hi) {
    __asm__ volatile("sqc2       $vf8, 0x0(%0)\n" : : "r"(hi) : "memory");
}
#endif /* EE_INLINE_ASM */

// FAKEMATCH: FM_REG("$5") pin on the back pointer q (global-alloc gives it v0, the highest-priority free register,
// and the counter v1; retail keeps q in a1 and the counter in v0); plain form 98.17%.
/* In-place butterfly over 64 vec4 rows: front rows p[0..15], p[32..47] against mirrored back rows, four per pass. */
// Runs the first butterfly stage of the DTS encoder's subband transform in place on 64 vec4 rows.
void DTSENC_transformStage1(DTSVEC *front) {
#if EE_INLINE_ASM
    int i = 4;
    register DTSVEC *back FM_REG("$5") = front + 31;
top:
    vu0LoadButterfly_F800(front, back);
    vu0Butterfly_F800();
    vu0StoreFront4Back2_F800(front, back);
    i--;
    vu0StoreV7_F800(back);
    front += 4;
    vu0StoreV8_F800(back);
    back -= 4;
    if (i != 0) goto top;
#else
    int row, lane;

    /* rows 0..15 against their mirrors 31..16, less the sum of rows 32 + row and 63 - row */
    for (row = 0; row < 16; row++) {
        for (lane = 0; lane < 4; lane++) {
            float head = front[row].lanes[lane];
            float tail = front[31 - row].lanes[lane];
            float farSum = front[32 + row].lanes[lane] + front[63 - row].lanes[lane];
            front[row].lanes[lane] = (head - tail) - farSum;
            front[31 - row].lanes[lane] = (tail - head) - farSum;
        }
    }
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_transformStage2);
#ifdef SKIP_ASM
// NOTE: retail pads this function's object with nops up to the next 16-byte boundary; that padding comes from the build
// (a file-boundary .align 4 after the body, or a pad segment in the yaml), not from code: nothing here emits it.
// VU0 pieces of the transform's stages 2 to 10.
#if EE_INLINE_ASM
// PORT: PS2-only VU0 inline asm (clear running-sum register vf1).
static inline void vu0ClearSum(void) {
    __asm__ volatile("vsub.xyzw  $vf1, $vf0, $vf0\n");
}

// PORT: PS2-only VU0 inline asm (load eight vec4 rows into vf2..vf9).
static inline void vu0LoadRows2to9(const DTSVEC *p) {
    __asm__ volatile(
        "lqc2       $vf2, 0x0(%0)\n"
        "lqc2       $vf3, 0x10(%0)\n"
        "lqc2       $vf4, 0x20(%0)\n"
        "lqc2       $vf5, 0x30(%0)\n"
        "lqc2       $vf6, 0x40(%0)\n"
        "lqc2       $vf7, 0x50(%0)\n"
        "lqc2       $vf8, 0x60(%0)\n"
        "lqc2       $vf9, 0x70(%0)\n"
        : : "r"(p) : "memory");
}

// PORT: PS2-only VU0 inline asm (add each row to its successor: vf1..vf8 += vf2..vf9).
static inline void vu0AddNext1to8(void) {
    __asm__ volatile(
        "vadd.xyzw  $vf1, $vf1, $vf2\n"
        "vadd.xyzw  $vf2, $vf2, $vf3\n"
        "vadd.xyzw  $vf3, $vf3, $vf4\n"
        "vadd.xyzw  $vf4, $vf4, $vf5\n"
        "vadd.xyzw  $vf5, $vf5, $vf6\n"
        "vadd.xyzw  $vf6, $vf6, $vf7\n"
        "vadd.xyzw  $vf7, $vf7, $vf8\n"
        "vadd.xyzw  $vf8, $vf8, $vf9\n");
}

// PORT: PS2-only VU0 inline asm (store first six sums).
static inline void vu0StoreSums(DTSVEC *d) {
    __asm__ volatile(
        "sqc2       $vf2, 0x0(%0)\n"
        "sqc2       $vf4, 0x10(%0)\n"
        "sqc2       $vf6, 0x20(%0)\n"
        "sqc2       $vf8, 0x30(%0)\n"
        "sqc2       $vf1, 0x100(%0)\n"
        "sqc2       $vf3, 0x110(%0)\n"
        : : "r"(d) : "memory");
}

// PORT: PS2-only VU0 inline asm (store sum vf5).
static inline void vu0StoreSum5(DTSVEC *d) {
    __asm__ volatile("sqc2       $vf5, 0x120(%0)\n" : : "r"(d) : "memory");
}

// PORT: PS2-only VU0 inline asm (store sum vf7, carry last row vf9 into vf1).
static inline void vu0StoreSum7Carry(DTSVEC *d) {
    __asm__ volatile("sqc2       $vf7, 0x130(%0)\n" "vmove.xyzw $vf1, $vf9\n" : : "r"(d) : "memory");
}
#endif /* EE_INLINE_ASM */

// Transform stage of the DTS filterbank: running sums of adjacent rows.
void DTSENC_transformStage2(DTSVEC *src, DTSVEC *dst) {
#if EE_INLINE_ASM
    int i = 4;
    vu0ClearSum();
    do {
        vu0LoadRows2to9(src);
        vu0AddNext1to8();
        vu0StoreSums(dst);
        i--;
        vu0StoreSum5(dst);
        src += 8;
        vu0StoreSum7Carry(dst);
        dst += 4;
    } while (i != 0);
#else
    int pair, lane;

    /* dst[k]: the sum of rows 2k and 2k + 1; dst[16 + k]: of rows 2k - 1 and 2k (row -1 is zero) */
    for (pair = 0; pair < 16; pair++) {
        for (lane = 0; lane < 4; lane++) {
            float previous = pair > 0 ? src[2 * pair - 1].lanes[lane] : 0.0f;
            dst[pair].lanes[lane] = src[2 * pair].lanes[lane] + src[2 * pair + 1].lanes[lane];
            dst[16 + pair].lanes[lane] = previous + src[2 * pair].lanes[lane];
        }
    }
#endif /* EE_INLINE_ASM */
}
#endif
