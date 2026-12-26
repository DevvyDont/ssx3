#include "common.h"
#include "eeasm.h"
#include "ealib/sst.h"
#include "ealib/dtsenc.h"
#include "fakematch.h"

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_install);
#ifdef SKIP_ASM
extern void *SNDDRV_dtsGetBufferSizes[];
extern void *SNDDRV_dtsInit[];
extern void *SNDDRV_dtsEncodeFrame[];

/**
 * Installs the output effect hooks: DTSENC_getBufferSizes, DTSENC_init and DTSENC_encodeFrame.
 *
 * They go to SNDDRV_dtsGetBufferSizes (asked for buffer sizes), SNDDRV_dtsInit (set up with the allocated buffer) and SNDDRV_dtsEncodeFrame (run on
 * the output), which the driver uses when option bit 2 of +0x49 is set. cPS2SoundManager::SetMode calls it for mode 3.
 */
void DTSENC_install(void) {
    SNDDRV_dtsGetBufferSizes[0] = DTSENC_getBufferSizes;
    SNDDRV_dtsInit[0] = DTSENC_init;
    SNDDRV_dtsEncodeFrame[0] = DTSENC_encodeFrame;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_dmaToScratchpad);
#ifdef SKIP_ASM
/**
 * Copies quadwords from main memory to the scratchpad with DMA channel 9 (to SPR).
 *
 * Waits for the channel to be idle, sets MADR (0x1000D410), SADR (0x1000D480) and QWC (0x1000D420) and starts it (CHCR
 * 0x1000D400 = 0x100); flag 0x10000 waits for the transfer to finish. Used by DTSENC_analyzeChannel.
 *
 * @param memAddr  the source in main memory
 * @param sprAddr  the destination in the scratchpad
 * @param qwordCount  the number of quadwords
 * @param flags  0x10000 to wait for completion
 */
void DTSENC_dmaToScratchpad(int memAddr, int sprAddr, int qwordCount, int flags) {
    if (*(volatile int *)0x1000D400 & 0x100) {
        do {
        } while (*(volatile int *)0x1000D400 & 0x100);
    }
    *(volatile int *)0x1000D410 = memAddr;
    *(volatile int *)0x1000D480 = sprAddr;
    *(volatile int *)0x1000D420 = qwordCount;
    *(volatile int *)0x1000D400 = 0x100;
    if ((flags & 0x10000) && (*(volatile int *)0x1000D400 & 0x100)) {
        do {
        } while (*(volatile int *)0x1000D400 & 0x100);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_dmaFromScratchpad);
#ifdef SKIP_ASM
/**
 * Copies quadwords from the scratchpad to main memory with DMA channel 8 (from SPR).
 *
 * Waits for the channel to be idle, sets MADR (0x1000D010), SADR (0x1000D080) and QWC (0x1000D020) and starts it (CHCR
 * 0x1000D000 = 0x100); flag 0x10000 waits for the transfer to finish. Used by DTSENC_analyzeChannel.
 *
 * @param sprAddr  the source in the scratchpad
 * @param memAddr  the destination in main memory
 * @param qwordCount  the number of quadwords
 * @param flags  0x10000 to wait for completion
 */
void DTSENC_dmaFromScratchpad(int sprAddr, int memAddr, int qwordCount, int flags) {
    if (*(volatile int *)0x1000D000 & 0x100) {
        do {
        } while (*(volatile int *)0x1000D000 & 0x100);
    }
    *(volatile int *)0x1000D010 = memAddr;
    *(volatile int *)0x1000D080 = sprAddr;
    *(volatile int *)0x1000D020 = qwordCount;
    *(volatile int *)0x1000D000 = 0x100;
    if ((flags & 0x10000) && (*(volatile int *)0x1000D000 & 0x100)) {
        do {
        } while (*(volatile int *)0x1000D000 & 0x100);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_writeBits);
#ifdef SKIP_ASM
typedef struct { char p0[6]; unsigned short pos; unsigned char *buf; } BW_CAE8;
extern BW_CAE8 *DTSENC_state_CAE8[] __asm__("DTSENC_state");

/**
 * Appends the low @p n bits of a value, most significant first, to the DTS encoder's output frame.
 *
 * Writes at the bit position +0x06 of the encoder state DTSENC_state into its output buffer (+0x08), byte index XOR 1
 * (the frame is stored as byte-swapped 16-bit words, as IEC 61937 carries it); each byte is cleared when first written,
 * and the position advances by @p n. Used by the frame-header writer DTSENC_writeFrameHeader.
 *
 * @param value  the value
 * @param n  the number of bits (1-32)
 */
void DTSENC_writeBits(int value, int n) {
    unsigned int fieldBits = value << (0x20 - n);
    int byte;
    int room;
    int take;
    int rem;
    fieldBits = fieldBits >> (0x20 - n);
    while (n > 0) {
        byte = DTSENC_state_CAE8[0]->pos >> 3;
        if (byte & 1)
            byte = byte - 1;
        else
            byte = byte + 1;
        room = 8 - (DTSENC_state_CAE8[0]->pos & 7);
        if (room == 8)
            DTSENC_state_CAE8[0]->buf[byte] = 0;
        take = (room >= n) ? n : room;
        rem = n - take;
        DTSENC_state_CAE8[0]->buf[byte] |= (fieldBits >> rem) << (room - take);
        n = rem;
        DTSENC_state_CAE8[0]->pos += take;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_writeFrameHeader);
#ifdef SKIP_ASM
typedef struct sBitWriter_CBA0 {
    unsigned char unk0;
    unsigned char unk1;
    unsigned char pad2[4];
    unsigned short unk6;
    unsigned char *unk8;
} sBitWriter;

extern sBitWriter *DTSENC_state_CBA0 __asm__("DTSENC_state");

/**
 * Writes the fixed header of a DTS frame into the encoder's output buffer.
 *
 * Resets the bit position (+0x06 of DTSENC_state) and emits with DTSENC_writeBits: the IEC 61937 burst preamble (F872 4E1F,
 * data type 0x000B, length 0x3EE8 bits), the DTS sync word 7FFE8001, the frame header (normal frame, 16 blocks of 32
 * samples, 2013-byte frame), channel arrangement 8 (2/2, four channels) when mode +0x00 is 1 or 9 (3/2) otherwise, 48
 * kHz at 1536 kbit/s, the LFE / version field with the channel count (+0x01) minus 1, then per channel the fixed side
 * information (subband counts, code books, quantizer selections, zeroed scale fields) and the per-band bit-allocation
 * codes of the mode. Finally pokes the frame's trailing pad bytes (+0xE8, +0x7CA/+0x7CB for mode 1; +0x7D4, +0x7D5,
 * +0x7D7 otherwise). DTSENC_encodeFrame calls it whenever the output buffer changes.
 */
void DTSENC_writeFrameHeader(void) {
    int i;
    int j;

    DTSENC_state_CBA0->unk6 = 0;
    DTSENC_writeBits(0xF8724E1F, 0x20);
    DTSENC_writeBits(0xB3EE8, 0x20);
    DTSENC_writeBits(0x7FFE8001, 0x20);
    DTSENC_writeBits(0x0FC3C7DC, 0x1C);
    if (DTSENC_state_CBA0->unk0 == 1) {
        DTSENC_writeBits(8, 6);
    } else {
        DTSENC_writeBits(9, 6);
    }
    DTSENC_writeBits(0x6E000, 19);
    DTSENC_writeBits((DTSENC_state_CBA0->unk1 - 1) | 0x021C0000, 26);
    for (i = 0; i < DTSENC_state_CBA0->unk1; i++) DTSENC_writeBits(22, 5);
    for (i = 0; i < DTSENC_state_CBA0->unk1; i++) DTSENC_writeBits(23, 5);
    for (i = 0; i < DTSENC_state_CBA0->unk1; i++) DTSENC_writeBits(0, 3);
    for (i = 0; i < DTSENC_state_CBA0->unk1; i++) DTSENC_writeBits(3, 2);
    for (i = 0; i < DTSENC_state_CBA0->unk1; i++) DTSENC_writeBits(6, 3);
    for (i = 0; i < DTSENC_state_CBA0->unk1; i++) DTSENC_writeBits(6, 3);
    for (i = 0; i < DTSENC_state_CBA0->unk1; i++) DTSENC_writeBits(1, 1);
    for (j = 0; j < 4; j++) {
        for (i = 0; i < DTSENC_state_CBA0->unk1; i++) DTSENC_writeBits(3, 2);
    }
    for (j = 6; j < 11; j++) {
        for (i = 0; i < DTSENC_state_CBA0->unk1; i++) DTSENC_writeBits(7, 3);
    }
    DTSENC_writeBits(8, 5);
    for (i = 0; i < DTSENC_state_CBA0->unk1; i++) DTSENC_writeBits(0, 0x18);
    for (i = 0; i < DTSENC_state_CBA0->unk1; i++) {
        j = 0;
        switch (DTSENC_state_CBA0->unk0) {
        case 1:
            for (; j < 14; j++) DTSENC_writeBits(13, 5);
            for (; j < 24; j++) DTSENC_writeBits(11, 5);
            break;
        case 2:
        default:
            for (; j < 5; j++) DTSENC_writeBits(13, 5);
            for (; j < 14; j++) DTSENC_writeBits(11, 5);
            for (; j < 24; j++) DTSENC_writeBits(8, 5);
            break;
        }
    }
    for (i = 0; i < DTSENC_state_CBA0->unk1; i++) {
        DTSENC_writeBits(0, 0x18);
        DTSENC_writeBits(0, 0x18);
    }
    if (DTSENC_state_CBA0->unk0 == 1) {
        DTSENC_state_CBA0->unk8[0xE8] = 0;
        DTSENC_state_CBA0->unk8[0x7CB] = 0xFF;
        DTSENC_state_CBA0->unk8[0x7CA] = 0xFF;
    } else {
        DTSENC_state_CBA0->unk8[0x7D5] |= 7;
        DTSENC_state_CBA0->unk8[0x7D4] = 0xFF;
        DTSENC_state_CBA0->unk8[0x7D7] = 0xF8;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_encodeLfe);
#ifdef SKIP_ASM
extern void DTSENC_decimateLfe_D078(int a0, float *buf, void *p, signed char *tbl) __asm__("DTSENC_decimateLfe");
extern signed char DTSENC_lfeFilter_D078[] __asm__("DTSENC_lfeFilter");
extern int DTSENC_scaleFactors_D078[] __asm__("DTSENC_scaleFactors");
extern signed char DTSENC_smallScaleIndex_D078[] __asm__("DTSENC_smallScaleIndex");
extern void *DTSENC_state;

/**
 * Encodes a frame of the LFE channel: 8 decimated samples as 8-bit codes plus their scale-factor index.
 *
 * DTSENC_decimateLfe filters and decimates the input into 8 floats (filter state at +0x6C of the encoder state DTSENC_state,
 * coefficients DTSENC_lfeFilter). The peak magnitude picks the scale index: through the small table DTSENC_smallScaleIndex below 4,
 * otherwise from a log2 estimate taken from the float's bits, corrected against the scale-factor table DTSENC_scaleFactors. Each
 * sample is then scaled by 28.57 / DTSENC_scaleFactors[index] and truncated to a signed byte. Called by DTSENC_packScaleFactors51.
 *
 * @param lfeInput  the LFE input samples
 * @param out  receives the scale-factor index
 * @param out8  receives the 8 quantized samples
 */
void DTSENC_encodeLfe(int lfeInput, signed char *out, signed char *out8) {
    float buf[8];
    float max;
    float min;
    float scale;
    int i;
    int n;
    int idx;

    max = 0.0f;
    min = 0.0f;
    DTSENC_decimateLfe_D078(lfeInput, buf, (char *)DTSENC_state + 0x6C, DTSENC_lfeFilter_D078);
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
        idx = DTSENC_smallScaleIndex_D078[(int)max];
    } else {
        n = (int)((float)*(int *)&max * 6.524646e-7f) - 696;
        idx = n + 1;
        if (max < (float)DTSENC_scaleFactors_D078[n]) {
            idx = n;
        }
    }
    *out = idx;
    scale = 1.0f / (float)DTSENC_scaleFactors_D078[idx] * 28.571428f;
    for (i = 0; i < 8; i++) {
        out8[i] = (int)(buf[i] * scale);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_analyzeChannel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* DTSENC_state_D220 / DTSENC_work_D220: the ADPCM encoder's state and its work area (DTSENC_encodeFrame sets them up). Layout from
   every use in this unit; field names are their offsets. */
struct sAC68Blk {                   /* one per channel */
    int f00;                        /* input */
    unsigned char f04[24];          /* scale factor per band */
};
struct sAC68 {
    unsigned char f00;              /* mode */
    unsigned char f01;              /* number of channels */
    char pad02[0x4 - 0x2];
    unsigned short f04;             /* frame size: 0xE0, 0x160 or 0x1E0 */
    unsigned short f06;             /* output bit position */
    unsigned char *f08;             /* output */
    float f0C[24];                  /* band weights */
    int f6C[6];
    struct sAC68Blk *f84[6];
};
struct sAC6C {
    float f000[24][16];             /* per band */
    char f600[0x200];
    char f800[0x200];
    unsigned short fA00[16];
    float *fA20;
    char *fA24;
    char *fA28;
    char *fA2C;
    char *fA30;
    char *fA34;
    char *fA38;
    unsigned char fA3C;             /* the work area is in scratchpad memory */
};
extern struct sAC68 *DTSENC_state_D220 __asm__("DTSENC_state");
extern struct sAC6C *DTSENC_work_D220 __asm__("DTSENC_work");
extern void fF3E0_D220(int, int, int) __asm__("DTSENC_copyBlock");
extern void fF440_D220(int, int, int) __asm__("DTSENC_convertPcmToFloat");
extern void fF4C0_D220(int, int, void *) __asm__("DTSENC_windowBlock4Tap");
extern void fF5A0_D220(int, int, void *) __asm__("DTSENC_windowBlock6Tap");
extern void fF6B0_D220(int, int, void *) __asm__("DTSENC_windowBlock8Tap");
extern void fF800_D220(void *) __asm__("DTSENC_transformStage1");
extern void fF8D0_D220(void *, void *) __asm__("DTSENC_transformStage2");
extern void fF960_D220(void *, void *) __asm__("DTSENC_transformStage3");
extern void fFAC0_D220(void *, void *) __asm__("DTSENC_transformStage4");
extern void fFB90_D220(void *, void *) __asm__("DTSENC_transformStage5");
extern void fFC50_D220(void *, int) __asm__("DTSENC_transformStage6");
extern void fFD60_D220(void *, int, void *) __asm__("DTSENC_transformStage7");
extern void fFE80_D220(void *, int, void *) __asm__("DTSENC_transformStage8");
extern void fFFA0_D220(void *, int, void *) __asm__("DTSENC_transformStage9");
extern void f01A0_D220(void *, int, int, int) __asm__("DTSENC_transformStage10");
/**
 * Runs one channel's 512 input samples through the DTS encoder's subband analysis filterbank.
 *
 * When the work area DTSENC_work is in the scratchpad (+0xA3C) and neither @p pcmInput nor @p history is, the filter history (+0x04
 * words of the encoder state DTSENC_state) is DMA'd in with DTSENC_dmaToScratchpad and all 512 16-bit samples are converted to
 * floats behind it at once (DTSENC_convertPcmToFloat); otherwise the history is copied with DTSENC_copyBlock and each 128-sample
 * block is converted on its own and the history shifted afterwards. For each of the 4 blocks the window stage
 * (DTSENC_windowBlock4Tap, DTSENC_windowBlock6Tap or DTSENC_windowBlock8Tap for a filter length of 0xE0, 0x160 or 0x1E0) and the transform chain
 * DTSENC_transformStage1 .. DTSENC_transformStage10 produce 4 samples of every band at @p bandSamples (advanced 0x10 bytes per block). The history
 * goes back with DTSENC_dmaFromScratchpad or DTSENC_copyBlock.
 *
 * @param pcmInput  the channel's 16-bit PCM input (16-byte aligned)
 * @param bandSamples  the per-band sample array the results go to (the work area)
 * @param history  the channel's filter history buffer
 */
void DTSENC_analyzeChannel(unsigned int pcmInput, int bandSamples, unsigned int history) {
    short useSprDma;
    int i;
    if (!(DTSENC_work_D220->fA3C == 0)) {
        useSprDma = 0;
        if ((pcmInput & 0x70000000) != 0x70000000) {
            useSprDma = (history & 0x70000000) != 0x70000000;
        }
    } else {
        useSprDma = 0;
    }
    if (useSprDma) {
        DTSENC_dmaToScratchpad(history, (int)DTSENC_work_D220->fA20, DTSENC_state_D220->f04 >> 2, 0);
        fF440_D220(pcmInput, (int)DTSENC_work_D220->fA20 + DTSENC_state_D220->f04 * 4, 0x200);
        if (*(volatile int *)0x1000D400 & 0x100) {
            do {
            } while (*(volatile int *)0x1000D400 & 0x100);
        }
    } else {
        fF3E0_D220(history, (int)DTSENC_work_D220->fA20, DTSENC_state_D220->f04);
    }
    i = 0;
    do {
        if (useSprDma) {
            if (DTSENC_state_D220->f04 == 0xE0) {
                fF4C0_D220((int)DTSENC_work_D220->fA20 + i * 0x200, (int)DTSENC_work_D220->fA24, DTSENC_work_D220->f600);
            } else if (DTSENC_state_D220->f04 == 352) {
                fF5A0_D220((int)DTSENC_work_D220->fA20 + i * 0x200, (int)DTSENC_work_D220->fA24, DTSENC_work_D220->f600);
            } else {
                fF6B0_D220((int)DTSENC_work_D220->fA20 + i * 0x200, (int)DTSENC_work_D220->fA24, DTSENC_work_D220->f600);
            }
        } else {
            fF440_D220(pcmInput, (int)DTSENC_work_D220->fA20 + DTSENC_state_D220->f04 * 4, 0x80);
            if (DTSENC_state_D220->f04 == 0xE0) {
                fF4C0_D220((int)DTSENC_work_D220->fA20, (int)DTSENC_work_D220->fA24, DTSENC_work_D220->f600);
            } else if (DTSENC_state_D220->f04 == 352) {
                fF5A0_D220((int)DTSENC_work_D220->fA20, (int)DTSENC_work_D220->fA24, DTSENC_work_D220->f600);
            } else {
                fF6B0_D220((int)DTSENC_work_D220->fA20, (int)DTSENC_work_D220->fA24, DTSENC_work_D220->f600);
            }
            fF3E0_D220((int)DTSENC_work_D220->fA20 + 0x200, (int)DTSENC_work_D220->fA20, DTSENC_state_D220->f04);
        }
        i++;
        pcmInput += 0x100;
        fF800_D220(DTSENC_work_D220->f600);
        fF8D0_D220(DTSENC_work_D220->f600, DTSENC_work_D220->f800);
        fF960_D220(DTSENC_work_D220->f800, DTSENC_work_D220->f600);
        fFAC0_D220(DTSENC_work_D220->f600, DTSENC_work_D220->f800);
        fFB90_D220(DTSENC_work_D220->f800, DTSENC_work_D220->f600);
        fFC50_D220(DTSENC_work_D220->f600, (int)DTSENC_work_D220->fA28);
        fFD60_D220(DTSENC_work_D220->f600, (int)DTSENC_work_D220->fA2C, DTSENC_work_D220->f800);
        fFE80_D220(DTSENC_work_D220->f800, (int)DTSENC_work_D220->fA30, DTSENC_work_D220->f600);
        fFFA0_D220(DTSENC_work_D220->f600, (int)DTSENC_work_D220->fA34, DTSENC_work_D220->f800);
        f01A0_D220(DTSENC_work_D220->f800, (int)DTSENC_work_D220->fA38, bandSamples, 0x40);
        bandSamples += 0x10;
    } while (i < 4);
    if (useSprDma) {
        DTSENC_dmaFromScratchpad((int)DTSENC_work_D220->fA20 + 0x800, history, DTSENC_state_D220->f04 >> 2, 0x10000);
    } else {
        fF3E0_D220((int)DTSENC_work_D220->fA20, history, DTSENC_state_D220->f04);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_quantizeChannel40);
#ifdef SKIP_ASM
struct Blk_D5B8 {
    int *data;
    unsigned char sf[24];
};
struct S_D5B8 {
    unsigned char mode;
    unsigned char n;
    char pad2[6];
    unsigned char *out;
    float fC[24];
    int a6C[6];
    struct Blk_D5B8 *ptrs[5];
};
struct C_D5B8 {
    char pad0[0xA00];
    unsigned short q[16];
    char padA20[0xA20 - 0xA20];
    float *pA20;
};
extern struct S_D5B8 *DTSENC_state_D5B8 __asm__("DTSENC_state");
extern struct C_D5B8 *DTSENC_work_D5B8 __asm__("DTSENC_work");
extern int DTSENC_scaleFactors_D5B8[] __asm__("DTSENC_scaleFactors");
extern signed char DTSENC_smallScaleIndex_D5B8[] __asm__("DTSENC_smallScaleIndex");

/**
 * Quantizes and packs one channel's subband samples for a DTS 4.0 frame (mode 1).
 *
 * DTSENC_findBandPeaks finds each band's peak into +0xA20 of the work area DTSENC_work; peak times the band weight (+0x0C of
 * DTSENC_state) gives the band's scale-factor index (DTSENC_smallScaleIndex below 4, else the log2 estimate checked against
 * DTSENC_scaleFactors), stored in the channel block's +0x04 array. Bands 0-13 are quantized to 10-bit codes (DTSENC_quantize10Bit) and
 * bands 14-23 to 8-bit codes (DTSENC_quantize8Bit), each scaled by 1 / DTSENC_scaleFactors[index], and written byte-swapped into the
 * output frame at ch * 220 + 234, the second 8 samples of each band 0x370 bytes further on.
 *
 * @param ch  the channel index
 */
void DTSENC_quantizeChannel40(int ch) {
    struct Blk_D5B8 *blk;
    unsigned char *sf;
    unsigned char *out;
    unsigned short *quantized;
    unsigned char *codeBytes;
    float x;
    int i;
    int n;
    int idx;

    blk = DTSENC_state_D5B8->ptrs[ch];
    DTSENC_findBandPeaks(DTSENC_work_D5B8, DTSENC_work_D5B8->pA20);
    sf = blk->sf;
    for (i = 0; i < 24; i++) {
        x = DTSENC_work_D5B8->pA20[i] * DTSENC_state_D5B8->fC[i];
        if (x < 4.0f) {
            idx = DTSENC_smallScaleIndex_D5B8[(int)x];
        } else {
            n = (int)((float)*(int *)&x * 6.524646e-7f) - 696;
            idx = n + 1;
            if (x < (float)DTSENC_scaleFactors_D5B8[n]) {
                idx = n;
            }
        }
        blk->sf[i] = idx;
    }
    out = DTSENC_state_D5B8->out + (ch * 220 + 234);
    quantized = DTSENC_work_D5B8->q;
    for (i = 0; i < 14; i++) {
        DTSENC_quantize10Bit((char *)DTSENC_work_D5B8 + i * 0x40, quantized, 1.0f / (float)DTSENC_scaleFactors_D5B8[sf[i]]);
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
        DTSENC_quantize8Bit((char *)DTSENC_work_D5B8 + i * 0x40, quantized, 1.0f / (float)DTSENC_scaleFactors_D5B8[sf[i]]);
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
/**
 * Packs every channel's 24 scale-factor indices (7 bits each) into a DTS 4.0 frame.
 *
 * Starting at +0x8C of the output frame (+0x08 of the encoder state DTSENC_state), two channels per pass (42 bytes, as
 * byte-swapped 16-bit words), for as many channels as +0x01 says, rounded up to an even count. Called by DTSENC_encodeFrame
 * in mode 1.
 */
void DTSENC_packScaleFactors40(void) {
    int temp_3;
    int var_7;
    int var_8;
    void *temp_4;
    void *temp_4_2;
    void *temp_5;
    void *temp_5_2;
    void *var_6;

    var_7 = 0;
    var_6 = (*(char **)((char*)(DTSENC_state) + 8)) + 141;
    if ((*(unsigned char *)((char*)(DTSENC_state) + 1)) != 0) {
        var_8 = 4;
        do {
            temp_3 = var_7 * 4;
            var_7 += 2;
            temp_4 = (*(void **)((char*)((DTSENC_state + temp_3)) + 0x84));
            temp_5 = temp_4 + 4;
            (*(signed char *)((char*)(var_6) + (-1))) = (signed char) (((*(unsigned char *)((char*)(temp_4) + 4)) * 2) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 1)) >> 6));
            (*(signed char *)((char*)(var_6) + 2)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 1)) * 4) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 2)) >> 5));
            (*(signed char *)((char*)(var_6) + 1)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 2)) * 8) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 3)) >> 4));
            (*(signed char *)((char*)(var_6) + 4)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 3)) * 0x10) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 4)) >> 3));
            (*(signed char *)((char*)(var_6) + 3)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 4)) << 5) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 5)) >> 2));
            (*(signed char *)((char*)(var_6) + 6)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 5)) << 6) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 6)) >> 1));
            (*(signed char *)((char*)(var_6) + 5)) = (signed char) ((*(unsigned char *)((char*)(temp_5) + 7)) | ((*(unsigned char *)((char*)(temp_5) + 6)) << 7));
            (*(signed char *)((char*)(var_6) + 8)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 8)) * 2) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 9)) >> 6));
            (*(signed char *)((char*)(var_6) + 7)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 9)) * 4) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 0xA)) >> 5));
            (*(signed char *)((char*)(var_6) + 0xA)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 0xA)) * 8) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 0xB)) >> 4));
            (*(signed char *)((char*)(var_6) + 9)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 0xB)) * 0x10) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 0xC)) >> 3));
            (*(signed char *)((char*)(var_6) + 0xC)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 0xC)) << 5) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 0xD)) >> 2));
            (*(signed char *)((char*)(var_6) + 0xB)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 0xD)) << 6) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 0xE)) >> 1));
            (*(signed char *)((char*)(var_6) + 0xE)) = (signed char) ((*(unsigned char *)((char*)(temp_5) + 0xF)) | ((*(unsigned char *)((char*)(temp_5) + 0xE)) << 7));
            (*(signed char *)((char*)(var_6) + 0xD)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 0x10)) * 2) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 0x11)) >> 6));
            (*(signed char *)((char*)(var_6) + 0x10)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 0x11)) * 4) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 0x12)) >> 5));
            (*(signed char *)((char*)(var_6) + 0xF)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 0x12)) * 8) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 0x13)) >> 4));
            (*(signed char *)((char*)(var_6) + 0x12)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 0x13)) * 0x10) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 0x14)) >> 3));
            (*(signed char *)((char*)(var_6) + 0x11)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 0x14)) << 5) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 0x15)) >> 2));
            (*(signed char *)((char*)(var_6) + 0x14)) = (signed char) (((*(unsigned char *)((char*)(temp_5) + 0x15)) << 6) | ((unsigned char) (*(unsigned char *)((char*)(temp_5) + 0x16)) >> 1));
            (*(signed char *)((char*)(var_6) + 0x13)) = (signed char) ((*(unsigned char *)((char*)(temp_5) + 0x17)) | ((*(unsigned char *)((char*)(temp_5) + 0x16)) << 7));
            temp_4_2 = (*(void **)((char*)((DTSENC_state + var_8)) + 0x84));
            var_8 += 8;
            temp_5_2 = temp_4_2 + 4;
            (*(signed char *)((char*)(var_6) + 0x16)) = (signed char) (((*(unsigned char *)((char*)(temp_4_2) + 4)) * 2) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 1)) >> 6));
            (*(signed char *)((char*)(var_6) + 0x15)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 1)) * 4) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 2)) >> 5));
            (*(signed char *)((char*)(var_6) + 0x18)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 2)) * 8) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 3)) >> 4));
            (*(signed char *)((char*)(var_6) + 0x17)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 3)) * 0x10) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 4)) >> 3));
            (*(signed char *)((char*)(var_6) + 0x1A)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 4)) << 5) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 5)) >> 2));
            (*(signed char *)((char*)(var_6) + 0x19)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 5)) << 6) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 6)) >> 1));
            (*(signed char *)((char*)(var_6) + 0x1C)) = (signed char) ((*(unsigned char *)((char*)(temp_5_2) + 7)) | ((*(unsigned char *)((char*)(temp_5_2) + 6)) << 7));
            (*(signed char *)((char*)(var_6) + 0x1B)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 8)) * 2) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 9)) >> 6));
            (*(signed char *)((char*)(var_6) + 0x1E)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 9)) * 4) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 0xA)) >> 5));
            (*(signed char *)((char*)(var_6) + 0x1D)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 0xA)) * 8) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 0xB)) >> 4));
            (*(signed char *)((char*)(var_6) + 0x20)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 0xB)) * 0x10) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 0xC)) >> 3));
            (*(signed char *)((char*)(var_6) + 0x1F)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 0xC)) << 5) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 0xD)) >> 2));
            (*(signed char *)((char*)(var_6) + 0x22)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 0xD)) << 6) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 0xE)) >> 1));
            (*(signed char *)((char*)(var_6) + 0x21)) = (signed char) ((*(unsigned char *)((char*)(temp_5_2) + 0xF)) | ((*(unsigned char *)((char*)(temp_5_2) + 0xE)) << 7));
            (*(signed char *)((char*)(var_6) + 0x24)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 0x10)) * 2) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 0x11)) >> 6));
            (*(signed char *)((char*)(var_6) + 0x23)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 0x11)) * 4) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 0x12)) >> 5));
            (*(signed char *)((char*)(var_6) + 0x26)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 0x12)) * 8) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 0x13)) >> 4));
            (*(signed char *)((char*)(var_6) + 0x25)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 0x13)) * 0x10) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 0x14)) >> 3));
            (*(signed char *)((char*)(var_6) + 0x28)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 0x14)) << 5) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 0x15)) >> 2));
            (*(signed char *)((char*)(var_6) + 0x27)) = (signed char) (((*(unsigned char *)((char*)(temp_5_2) + 0x15)) << 6) | ((unsigned char) (*(unsigned char *)((char*)(temp_5_2) + 0x16)) >> 1));
            (*(signed char *)((char*)(var_6) + 0x2A)) = (signed char) ((*(unsigned char *)((char*)(temp_5_2) + 0x17)) | ((*(unsigned char *)((char*)(temp_5_2) + 0x16)) << 7));
            var_6 += 0x2A;
        } while (var_7 < (int) (*(unsigned char *)((char*)(DTSENC_state) + 1)));
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_quantizeChannel51);
#ifdef SKIP_ASM
struct Blk_DE08 {
    int *data;
    unsigned char sf[24];
};
struct S_DE08 {
    unsigned char mode;
    unsigned char n;
    char pad2[6];
    unsigned char *out;
    float fC[24];
    int a6C[6];
    struct Blk_DE08 *ptrs[5];
};
struct C_DE08 {
    char pad0[0xA00];
    unsigned short q[16];
    float *pA20;
};
extern struct S_DE08 *DTSENC_state_DE08 __asm__("DTSENC_state");
extern struct C_DE08 *DTSENC_work_DE08 __asm__("DTSENC_work");
extern int DTSENC_scaleFactors_DE08[] __asm__("DTSENC_scaleFactors");
extern signed char DTSENC_smallScaleIndex_DE08[] __asm__("DTSENC_smallScaleIndex");

/**
 * Quantizes and packs one channel's subband samples for a DTS 5.1 frame (mode 2).
 *
 * Same scale-factor step as DTSENC_quantizeChannel40 (DTSENC_findBandPeaks peaks times the band weights, index stored in the channel
 * block). Bands 0-4 become 10-bit codes (DTSENC_quantize10Bit), bands 5-13 8-bit codes (DTSENC_quantize8Bit) and bands 14-23 5-bit
 * codes (DTSENC_quantize5Bit, two bands per pass), packed 3 bits out of byte alignment and byte-swapped into the output frame
 * at ch * 172 + 284, the second 8 samples of each band 0x35C bytes further on.
 *
 * @param ch  the channel index
 */
void DTSENC_quantizeChannel51(int ch) {
    struct Blk_DE08 *blk;
    unsigned char *sf;
    unsigned char *out;
    unsigned short *quantized;
    float x;
    int i;
    int n;
    int idx;

    blk = DTSENC_state_DE08->ptrs[ch];
    DTSENC_findBandPeaks(DTSENC_work_DE08, DTSENC_work_DE08->pA20);
    sf = blk->sf;
    for (i = 0; i < 24; i++) {
        x = DTSENC_work_DE08->pA20[i] * DTSENC_state_DE08->fC[i];
        if (x < 4.0f) {
            idx = DTSENC_smallScaleIndex_DE08[(int)x];
        } else {
            n = (int)((float)*(int *)&x * 6.524646e-7f) - 696;
            idx = n + 1;
            if (x < (float)DTSENC_scaleFactors_DE08[n]) {
                idx = n;
            }
        }
        blk->sf[i] = idx;
    }
    out = DTSENC_state_DE08->out + (ch * 172 + 284);
    quantized = DTSENC_work_DE08->q;
    for (i = 0; i < 5; i++) {
        DTSENC_quantize10Bit((char *)DTSENC_work_DE08 + i * 0x40, quantized, 1.0f / (float)DTSENC_scaleFactors_DE08[sf[i]]);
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
        DTSENC_quantize8Bit((char *)DTSENC_work_DE08 + i * 0x40, quantized, 1.0f / (float)DTSENC_scaleFactors_DE08[sf[i]]);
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
        DTSENC_quantize5Bit((char *)DTSENC_work_DE08 + i * 0x40, quantized, 1.0f / (float)DTSENC_scaleFactors_DE08[sf[i]]);
        out[1] = (out[1] & 0xF8) | (((unsigned char *)quantized)[0] >> 2);
        out[0] = (((unsigned char *)quantized)[0] << 6) | (((unsigned char *)quantized)[1] << 1) | (((unsigned char *)quantized)[2] >> 4);
        out[3] = (((unsigned char *)quantized)[2] << 4) | (((unsigned char *)quantized)[3] >> 1);
        out[2] = (((unsigned char *)quantized)[3] << 7) | (((unsigned char *)quantized)[4] << 2) | (((unsigned char *)quantized)[5] >> 3);
        out[5] = ((unsigned char *)quantized)[6] | (((unsigned char *)quantized)[5] << 5);
        out[4] = (out[4] & 7) | (((unsigned char *)quantized)[7] << 3);
        out[0x35D] = (out[0x35D] & 0xF8) | (((unsigned char *)quantized)[8] >> 2);
        out[0x35C] = (((unsigned char *)quantized)[8] << 6) | (((unsigned char *)quantized)[9] << 1) | (((unsigned char *)quantized)[10] >> 4);
        out[0x35F] = (((unsigned char *)quantized)[10] << 4) | (((unsigned char *)quantized)[11] >> 1);
        out[0x35E] = (((unsigned char *)quantized)[11] << 7) | (((unsigned char *)quantized)[12] << 2) | (((unsigned char *)quantized)[13] >> 3);
        out[0x361] = ((unsigned char *)quantized)[14] | (((unsigned char *)quantized)[13] << 5);
        out[0x360] = (out[0x360] & 7) | (((unsigned char *)quantized)[15] << 3);
        DTSENC_quantize5Bit((char *)DTSENC_work_DE08 + (i + 1) * 0x40, quantized,
                            1.0f / (float)DTSENC_scaleFactors_DE08[sf[i + 1]]);
        out[4] = (out[4] & 0xF8) | (((unsigned char *)quantized)[0] >> 2);
        out[7] = (((unsigned char *)quantized)[0] << 6) | (((unsigned char *)quantized)[1] << 1) | (((unsigned char *)quantized)[2] >> 4);
        out[6] = (((unsigned char *)quantized)[2] << 4) | (((unsigned char *)quantized)[3] >> 1);
        out[9] = (((unsigned char *)quantized)[3] << 7) | (((unsigned char *)quantized)[4] << 2) | (((unsigned char *)quantized)[5] >> 3);
        out[8] = ((unsigned char *)quantized)[6] | (((unsigned char *)quantized)[5] << 5);
        out[0xB] = (out[0xB] & 7) | (((unsigned char *)quantized)[7] << 3);
        out[0x360] = (out[0x360] & 0xF8) | (((unsigned char *)quantized)[8] >> 2);
        out[0x363] = (((unsigned char *)quantized)[8] << 6) | (((unsigned char *)quantized)[9] << 1) | (((unsigned char *)quantized)[10] >> 4);
        out[0x362] = (((unsigned char *)quantized)[10] << 4) | (((unsigned char *)quantized)[11] >> 1);
        out[0x365] = (((unsigned char *)quantized)[11] << 7) | (((unsigned char *)quantized)[12] << 2) | (((unsigned char *)quantized)[13] >> 3);
        out[0x364] = ((unsigned char *)quantized)[14] | (((unsigned char *)quantized)[13] << 5);
        out[0x367] = (out[0x367] & 7) | (((unsigned char *)quantized)[15] << 3);
        out += 10;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_packScaleFactors51);
#ifdef SKIP_ASM
/* packs 24 7-bit scale factors per channel (21 bytes, 16-bit byte-swapped) */
struct Blk_E6E0 {
    int *data;
    unsigned char sf[24];
};
struct S_E6E0 {
    unsigned char mode;
    unsigned char n;
    char pad2[6];
    unsigned char *out;
    char padC[0x84 - 0xC];
    struct Blk_E6E0 *ptrs[5];
};
extern struct S_E6E0 *DTSENC_state_E6E0 __asm__("DTSENC_state");

/**
 * Packs the scale factors and the LFE channel into a DTS 5.1 frame (mode 2).
 *
 * Writes each channel's 24 7-bit scale-factor indices from +0xAA of the output frame (21 bytes per channel, 3 bits out
 * of byte alignment, odd channels shifted one byte), then encodes the LFE input (the sixth input pointer, @p channelInputs +
 * 0x14) with DTSENC_encodeLfe and packs its 8 samples and scale index from +0x112. Called by DTSENC_encodeFrame.
 *
 * @param channelInputs  the encoder's per-channel input pointer array
 */
void DTSENC_packScaleFactors51(char *channelInputs) {
    signed char vals[8];
    signed char idx;
    unsigned char *outCursor;
    unsigned char *sf;
    struct Blk_E6E0 *blk;
    int i;

    outCursor = DTSENC_state_E6E0->out + 0xAA;
    for (i = 0; i < DTSENC_state_E6E0->n; i++) {
        blk = DTSENC_state_E6E0->ptrs[i];
        sf = blk->sf;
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
    outCursor = DTSENC_state_E6E0->out + 0x113;
    DTSENC_encodeLfe(*(int *)(channelInputs + 0x14), &idx, vals);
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
/**
 * Returns the two buffer sizes the DTS encoder needs for a mode and quality.
 *
 * Quality below 34 gives a filter length of 0xE0, below 67 0x160 and up to 100 0x1E0; mode 1 (DTS 4.0) has 4 channels
 * and mode 2 (5.1) 5. The state size is (length * 4 + 0x3C) * channels + 168 and the work size (2 * length + 0x200) * 4
 * + 0xC00. DTSENC_install installs it as the size hook SNDDRV_dtsGetBufferSizes, which SNDPLATFORM_init calls before allocating.
 *
 * @param mode  the mode (1 = DTS 4.0, 2 = DTS 5.1)
 * @param quality  the quality (0-100)
 * @param outStateSize  receives the state size
 * @param outWorkSize  receives the work-area size
 * @return 0, -1 for a bad mode or -2 for a quality out of range
 */
int DTSENC_getBufferSizes(int mode, int quality, int *outStateSize, int *outWorkSize) {
    int w, channelCount;
    if (quality < 0) return -2;
    if (quality < 34) w = 0xE0;
    else if (quality < 67) w = 352;
    else if (quality < 101) w = 0x1E0;
    else return -2;
    if (mode == 1) channelCount = 4;
    else if (mode == 2) channelCount = 5;
    else return -1;
    *outStateSize = (w * 4 + 0x3C) * channelCount + 168;
    *outWorkSize = (w + (w + 0x200)) * 4 + 0xC00;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_init);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern struct sAC68 *DTSENC_state_ED30 __asm__("DTSENC_state");

extern float DTSENC_scaledTransformCoefs_ED30[] __asm__("DTSENC_scaledTransformCoefs");
extern float DTSENC_transformCoefs_ED30[] __asm__("DTSENC_transformCoefs");

/**
 * Sets up the DTS encoder state in a buffer for a mode and quality.
 *
 * Aligns @p buf to 16 and places the state DTSENC_state there (0x98 bytes): filter length +0x04 from the quality (0xE0,
 * 0x160 or 0x1E0, as DTSENC_getBufferSizes), channel count +0x01 (4 for mode 1, 5 for mode 2), no output buffer (+0x08), mode
 * +0x00; then a block per channel (+0x84 array) with a zeroed filter history of +0x04 words, and the LFE state +0x6C
 * cleared. The band weights +0x0C are 1/511 (10-bit bands), 1/127 (8-bit) and 1/15 (5-bit) per the mode's band split,
 * and the coefficient table DTSENC_scaledTransformCoefs is rebuilt from DTSENC_transformCoefs divided by a per-split constant. Installed by
 * DTSENC_install as the setup hook SNDDRV_dtsInit.
 *
 * @param mode  1 for DTS 4.0, 2 for DTS 5.1
 * @param rate  the quality (0-100)
 * @param buf  the state buffer (sized by DTSENC_getBufferSizes)
 * @return 0, -1 for a bad mode or -2 for a quality out of range
 */
int DTSENC_init(int mode, int rate, char *buf) {
    int i;
    int j;

    buf = (char *)((((int)buf - 1) | 0xF) + 1);
    DTSENC_state_ED30 = (struct sAC68 *)buf;
    buf += 0x98;
    if (rate < 0) {
        return -2;
    }
    if (rate < 34) {
        DTSENC_state_ED30->f04 = 0xE0;
    } else if (rate < 67) {
        DTSENC_state_ED30->f04 = 352;
    } else if (rate < 101) {
        DTSENC_state_ED30->f04 = 0x1E0;
    } else {
        return -2;
    }
    if (mode == 1) {
        DTSENC_state_ED30->f01 = 4;
    } else if (mode == 2) {
        DTSENC_state_ED30->f01 = 5;
    } else {
        return -1;
    }
    DTSENC_state_ED30->f08 = 0;
    DTSENC_state_ED30->f00 = mode;
    for (i = 0; i < DTSENC_state_ED30->f01; i++) {
        struct sAC68Blk *blk;
        buf = (char *)((((int)buf - 1) | 0xF) + 1);
        blk = (struct sAC68Blk *)buf;
        DTSENC_state_ED30->f84[i] = blk;
        buf = (char *)((((int)buf + 0x1C - 1) | 0xF) + 1);
        blk->f00 = (int)buf;
        buf += DTSENC_state_ED30->f04 * 4;
        for (j = 0; j < DTSENC_state_ED30->f04; j++) {
            ((int *)DTSENC_state_ED30->f84[i]->f00)[j] = 0;
        }
    }
    for (i = 0; i < 6; i++) {
        DTSENC_state_ED30->f6C[i] = 0;
    }
    i = 0;
    switch (mode) {
    case 1:
        for (; i < 14; i++) {
            DTSENC_state_ED30->f0C[i] = 1.0f / 511.0f;
            DTSENC_scaledTransformCoefs_ED30[i] = DTSENC_transformCoefs_ED30[i] / 0.010999918f;
        }
        for (; i < 24; i++) {
            DTSENC_state_ED30->f0C[i] = 1.0f / 127.0f;
            DTSENC_scaledTransformCoefs_ED30[i] = DTSENC_transformCoefs_ED30[i] / 0.035000086f;
        }
        break;
    case 2:
    default:
        for (; i < 5; i++) {
            DTSENC_state_ED30->f0C[i] = 1.0f / 511.0f;
            DTSENC_scaledTransformCoefs_ED30[i] = DTSENC_transformCoefs_ED30[i] / 0.010999918f;
        }
        for (; i < 14; i++) {
            DTSENC_state_ED30->f0C[i] = 1.0f / 127.0f;
            DTSENC_scaledTransformCoefs_ED30[i] = DTSENC_transformCoefs_ED30[i] / 0.035000086f;
        }
        for (; i < 24; i++) {
            DTSENC_state_ED30->f0C[i] = 1.0f / 15.0f;
            DTSENC_scaledTransformCoefs_ED30[i] = DTSENC_transformCoefs_ED30[i] / 0.19000006f;
        }
        break;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_encodeFrame);
#ifdef SKIP_ASM
struct C_F0F0 {
    char pad0[0xA20];
    char *pA20;
    char *pA24;
    char *pA28;
    char *pA2C;
    char *pA30;
    char *pA34;
    char *pA38;
    unsigned char flagA3C;
};
struct S_F0F0 {
    unsigned char mode;
    unsigned char n;
    char pad2[2];
    unsigned short n4;
    short h6;
    int key;
    char padC[0x84 - 0xC];
    int *ptrs[1];
};
extern struct S_F0F0 *DTSENC_state_F0F0 __asm__("DTSENC_state");
extern struct C_F0F0 *DTSENC_work_F0F0 __asm__("DTSENC_work");
extern char D_0044C980_F0F0[] __asm__("DTSENC_coefs6");
extern char D_0044C990_F0F0[] __asm__("D_0044C990");
extern char D_0044C9B0_F0F0[] __asm__("D_0044C9B0");
extern char D_0044C9E0_F0F0[] __asm__("D_0044C9E0");
extern char DTSENC_scaledTransformCoefs_F0F0[] __asm__("DTSENC_scaledTransformCoefs");
extern char DTSENC_window4Tap_F0F0[] __asm__("DTSENC_window4Tap");
extern char DTSENC_window6Tap_F0F0[] __asm__("DTSENC_window6Tap");
extern char DTSENC_window8Tap_F0F0[] __asm__("DTSENC_window8Tap");
extern void f_C968_F0F0(char *, char *, int, int) __asm__("DTSENC_dmaToScratchpad");
extern void f_D220_F0F0(int, struct C_F0F0 *, int) __asm__("DTSENC_analyzeChannel");

/**
 * Encodes one DTS frame from the channels' PCM input into an output buffer.
 *
 * Fails with -3 for an odd @p key or an input not 16-byte aligned. Places the work area DTSENC_work in @p buf (aligned
 * to 16): in the scratchpad (+0xA3C set) it DMAs the window table for the filter length (DTSENC_window4Tap, DTSENC_window6Tap or
 * DTSENC_window8Tap) and the transform tables (DTSENC_coefs6) in with DTSENC_dmaToScratchpad, otherwise it points at them in place. When
 * @p key differs from the state's output buffer (+0x08 of DTSENC_state) it stores it, resets the bit position and writes
 * the frame header (DTSENC_writeFrameHeader). Each channel then goes through DTSENC_analyzeChannel and is packed by DTSENC_quantizeChannel40 (mode
 * 1) or DTSENC_quantizeChannel51 (mode 2), and the scale factors by DTSENC_packScaleFactors40 or DTSENC_packScaleFactors51. Installed by DTSENC_install as
 * the encode hook SNDDRV_dtsEncodeFrame.
 *
 * @param data  the per-channel PCM input pointers
 * @param key  the output frame buffer (misnamed: it is a pointer, not a key)
 * @param buf  the work-area buffer (sized by DTSENC_getBufferSizes)
 * @return 0, or -3 for a misaligned input or output
 */
int DTSENC_encodeFrame(int *data, int key, char *buf) {
    int i;

    if (key & 1) {
        return -3;
    }
    buf = (char *)((((int)buf - 1) | 0xF) + 1);
    DTSENC_work_F0F0 = (struct C_F0F0 *)buf;
    DTSENC_work_F0F0->flagA3C = ((int)buf & 0x70000000) == 0x70000000;
    if (DTSENC_work_F0F0->flagA3C) {
        buf += 0xA40;
        DTSENC_work_F0F0->pA24 = buf;
        if (DTSENC_state_F0F0->n4 == 0xE0) {
            f_C968_F0F0(DTSENC_window4Tap_F0F0, buf, 0x40, 0);
            buf += 0x400;
        } else if (DTSENC_state_F0F0->n4 == 352) {
            f_C968_F0F0(DTSENC_window6Tap_F0F0, buf, 0x60, 0);
            buf += 0x600;
        } else {
            f_C968_F0F0(DTSENC_window8Tap_F0F0, buf, 0x80, 0);
            buf += 0x800;
        }
        DTSENC_work_F0F0->pA20 = buf;
        buf += (DTSENC_state_F0F0->n4 + 0x200) * 4;
        DTSENC_work_F0F0->pA28 = buf;
        DTSENC_work_F0F0->pA2C = buf + 0x10;
        DTSENC_work_F0F0->pA30 = buf + 0x30;
        DTSENC_work_F0F0->pA34 = buf + 0x60;
        DTSENC_work_F0F0->pA38 = buf + 0xC0;
        f_C968_F0F0(D_0044C980_F0F0, buf, 18, 0x10000);
    } else {
        DTSENC_work_F0F0->pA20 = buf + 0xA40;
        if (DTSENC_state_F0F0->n4 == 0xE0) {
            DTSENC_work_F0F0->pA24 = DTSENC_window4Tap_F0F0;
        } else if (DTSENC_state_F0F0->n4 == 352) {
            DTSENC_work_F0F0->pA24 = DTSENC_window6Tap_F0F0;
        } else if (DTSENC_state_F0F0->n4 == 0x1E0) {
            DTSENC_work_F0F0->pA24 = DTSENC_window8Tap_F0F0;
        }
        DTSENC_work_F0F0->pA28 = D_0044C980_F0F0;
        DTSENC_work_F0F0->pA2C = D_0044C990_F0F0;
        DTSENC_work_F0F0->pA30 = D_0044C9B0_F0F0;
        DTSENC_work_F0F0->pA34 = D_0044C9E0_F0F0;
        DTSENC_work_F0F0->pA38 = DTSENC_scaledTransformCoefs_F0F0;
    }
    if (DTSENC_state_F0F0->key != key) {
        DTSENC_state_F0F0->key = key;
        DTSENC_state_F0F0->h6 = 0;
        DTSENC_writeFrameHeader();
    }
    for (i = 0; i < DTSENC_state_F0F0->n; i++) {
        if (data[i] & 0xF) {
            return -3;
        }
        f_D220_F0F0(data[i], DTSENC_work_F0F0, *DTSENC_state_F0F0->ptrs[i]);
        if (DTSENC_state_F0F0->mode == 1) {
            DTSENC_quantizeChannel40(i);
        } else {
            DTSENC_quantizeChannel51(i);
        }
    }
    if (DTSENC_state_F0F0->mode == 1) {
        DTSENC_packScaleFactors40();
    } else {
        DTSENC_packScaleFactors51(data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenc", DTSENC_copyBlock);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "fakematch.h"
typedef struct { int w[4]; } __attribute__((aligned(16))) V4_F3E0;

#if EE_INLINE_ASM
// PORT: PS2-only VU0 inline asm (load eight consecutive vec4 rows into vf1..vf8).
static inline void vu0Load8_F3E0(const V4_F3E0 *p) {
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
static inline void vu0Store6_F3E0(V4_F3E0 *d) {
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
static inline void vu0StoreV7_F3E0(V4_F3E0 *d) {
    __asm__ volatile("sqc2       $vf7, 0x60(%0)\n" : : "r"(d) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf8 to row 7).
static inline void vu0StoreV8_F3E0(V4_F3E0 *d) {
    __asm__ volatile("sqc2       $vf8, 0x70(%0)\n" : : "r"(d) : "memory");
}
#endif /* EE_INLINE_ASM */

// FAKEMATCH: FM_REG("$2") pin on the block counter i (global.c's set_preference ties `i = n >> 5` to n's a2;
// retail counts in v0); plain form 99.13%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
/* Copies n words (n >> 5 blocks of 128 bytes) through VU0 registers. The goto loop has no loop notes, so gcc
   doesn't align its label (a do-while gets an alignment slot: 94.78). */
/**
 * Copies a block of words through VU0 registers, 128 bytes (eight quadwords) per pass.
 *
 * Runs n >> 5 passes, each loading eight consecutive quadwords from @p src into vf1..vf8 and storing them to @p dst;
 * both must be 16-byte aligned and any remainder below 32 words is not copied. The DTS encoder's analysis filterbank
 * DTSENC_analyzeChannel uses it to copy a channel's filter history in and out of the work area when it cannot use scratchpad
 * DMA.
 *
 * @param src  the source (16-byte aligned)
 * @param dst  the destination (16-byte aligned)
 * @param n  the number of 32-bit words (a multiple of 32)
 */
void DTSENC_copyBlock(V4_F3E0 *src, V4_F3E0 *dst, unsigned int n) {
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
// From peak3project's fork (github.com/peak3project/ssx3).
#include "fakematch.h"
typedef struct { float lanes[4]; } __attribute__((aligned(16))) V4_F440;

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
static inline void vu0Store12_F440(V4_F440 *d) {
    __asm__ volatile(
        "sqc2       $vf1, 0x0(%0)\n"
        "sqc2       $vf2, 0x10(%0)\n"
        : : "r"(d) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf3 to row 2).
static inline void vu0StoreV3_F440(V4_F440 *d) {
    __asm__ volatile("sqc2       $vf3, 0x20(%0)\n" : : "r"(d) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf4 to row 3).
static inline void vu0StoreV4_F440(V4_F440 *d) {
    __asm__ volatile("sqc2       $vf4, 0x30(%0)\n" : : "r"(d) : "memory");
}
#endif /* EE_INLINE_ASM */

// PORT: hand-written MMI sample conversion (mmiSamplesToFloat_F440 above: pextlh/psraw, fixed $7..$10); a port
// replaces it with a C int16-to-float loop.
// FAKEMATCH: FM_REG("$2") pin on the block counter i (global.c's set_preference ties `i = n >> 4` to n's a2;
// retail counts in v0); plain form 99.35%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
/* Converts n 16-bit samples to floats, 16 per pass (n >> 4 passes). */
/**
 * Converts 16-bit PCM samples to floats scaled by 256, sixteen samples per pass.
 *
 * Runs n >> 4 passes: each loads 32 bytes of samples, widens them to 32-bit lanes as sample << 8 with MMI (pextlh,
 * psraw), moves them to vf1..vf4, converts them to float on VU0 and stores four quadwords to @p dst. Called by the DTS
 * encoder's analysis filterbank DTSENC_analyzeChannel on a channel's PCM input (all 512 samples at once, or 128 per block).
 *
 * @param src  the 16-bit samples (16-byte aligned)
 * @param dst  the float output (16-byte aligned)
 * @param n  the number of samples (a multiple of 16)
 */
void DTSENC_convertPcmToFloat(long *src, V4_F440 *dst, unsigned int n) {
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
// From peak3project's fork (github.com/peak3project/ssx3).
// NOTE: retail pads this function's object with two nops up to the next 16-byte boundary; that padding is a pad
// segment in the yaml, not code, so nothing here emits it.
typedef struct { float lanes[4]; } __attribute__((aligned(16))) V4_F4C0;

/**
 * Windows one block for the DTS analysis filterbank with the 0xE0-length prototype filter (4 taps per output).
 *
 * Each of 16 passes forms four outputs out_j = sum over t < 4 of weights[t] * input[j + 2t] on VU0 and stores them
 * transposed with MMI, 64 outputs in all. DTSENC_analyzeChannel uses it for the lowest quality setting.
 *
 * @param input  the sample history and new block
 * @param weights  the window coefficients
 * @param out  the windowed block
 */
// PORT: hand-written VU0 + MMI loop: each pass computes out_j = sum_t b[t] * a[j + 2t] (t < 4, j < 4; b rows at
// stride 0x100, a rows at stride 0x80) in ACC (vmula/vmadda), moves the four sums to $7..$10, transposes them with
// pextlw/pextuw/pcpyld/pcpyud (no gcc 2.95 pattern) and stores them with sq. The counter and pointer steps are
// hand-scheduled between the sq stores; a C loop gets there only by carrying $9/$11/$12 across separate asm
// statements behind gcc's back, so the loop stays one block. A port replaces it with a C multiply-accumulate
// loop and a 4x4 transpose.
void DTSENC_windowBlock4Tap(V4_F4C0 *input, V4_F4C0 *weights, V4_F4C0 *out) {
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
// From peak3project's fork (github.com/peak3project/ssx3).
typedef struct { float lanes[4]; } __attribute__((aligned(16))) V4_F5A0;

/**
 * Windows one block for the DTS analysis filterbank with the 0x160-length prototype filter (6 taps per output).
 *
 * As DTSENC_windowBlock4Tap with t < 6: 16 passes of four multiply-accumulated, transposed outputs. DTSENC_analyzeChannel uses it for
 * the middle quality setting.
 *
 * @param input  the sample history and new block
 * @param weights  the window coefficients
 * @param out  the windowed block
 */
// PORT: hand-written VU0 + MMI loop: each pass computes out_j = sum_t b[t] * a[j + 2t] (t < 6, j < 4; b rows at
// stride 0x100, a rows at stride 0x80) in ACC (vmula/vmadda), moves the four sums to $7..$10, transposes them with
// pextlw/pextuw/pcpyld/pcpyud (no gcc 2.95 pattern) and stores them with sq. The counter and pointer steps are
// hand-scheduled between the sq stores; a C loop gets there only by carrying $9/$11/$12 across separate asm
// statements behind gcc's back, so the loop stays one block. A port replaces it with a C multiply-accumulate
// loop and a 4x4 transpose.
void DTSENC_windowBlock6Tap(V4_F5A0 *input, V4_F5A0 *weights, V4_F5A0 *out) {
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
// From peak3project's fork (github.com/peak3project/ssx3).
// NOTE: retail pads this function's object with two nops up to the next 16-byte boundary; that padding is a pad
// segment in the yaml, not code, so nothing here emits it.
typedef struct { float lanes[4]; } __attribute__((aligned(16))) V4_F6B0;

/**
 * Windows one block for the DTS analysis filterbank with the 0x1E0-length prototype filter (8 taps per output).
 *
 * As DTSENC_windowBlock4Tap with t < 8: 16 passes of four multiply-accumulated, transposed outputs. DTSENC_analyzeChannel uses it for
 * the highest quality setting.
 *
 * @param input  the sample history and new block
 * @param weights  the window coefficients
 * @param out  the windowed block
 */
// PORT: hand-written VU0 + MMI loop: each pass computes out_j = sum_t b[t] * a[j + 2t] (t < 8, j < 4; b rows at
// stride 0x100, a rows at stride 0x80) in ACC (vmula/vmadda), moves the four sums to $7..$10, transposes them with
// pextlw/pextuw/pcpyld/pcpyud (no gcc 2.95 pattern) and stores them with sq. The counter and pointer steps are
// hand-scheduled between the sq stores; a C loop gets there only by carrying $9/$11/$12 across separate asm
// statements behind gcc's back, so the loop stays one block. A port replaces it with a C multiply-accumulate
// loop and a 4x4 transpose.
void DTSENC_windowBlock8Tap(V4_F6B0 *input, V4_F6B0 *weights, V4_F6B0 *out) {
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
// From peak3project's fork (github.com/peak3project/ssx3).
#include "fakematch.h"
typedef struct { float lanes[4]; } __attribute__((aligned(16))) V4_F800;

#if EE_INLINE_ASM
// PORT: PS2-only VU0 inline asm (lo: rows 0..3 to vf1..vf4 and rows 32..35 to vf9..vf12; hi = lo + 31: rows 28..31
// to vf5..vf8 and rows 60..63 to vf13..vf16).
static inline void vu0LoadButterfly_F800(const V4_F800 *lo, const V4_F800 *hi) {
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
static inline void vu0StoreFront4Back2_F800(V4_F800 *lo, V4_F800 *hi) {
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
static inline void vu0StoreV7_F800(V4_F800 *hi) {
    __asm__ volatile("sqc2       $vf7, -0x10(%0)\n" : : "r"(hi) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf8 to back row 0).
static inline void vu0StoreV8_F800(V4_F800 *hi) {
    __asm__ volatile("sqc2       $vf8, 0x0(%0)\n" : : "r"(hi) : "memory");
}
#endif /* EE_INLINE_ASM */

// FAKEMATCH: FM_REG("$5") pin on the back pointer q (global-alloc gives it v0, the highest-priority free register,
// and the counter v1; retail keeps q in a1 and the counter in v0); plain form 98.17%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
/* In-place butterfly over 64 vec4 rows: front rows p[0..15], p[32..47] against mirrored back rows, four per pass. */
/**
 * Runs the first butterfly stage of the DTS encoder's subband transform in place on 64 vec4 rows.
 *
 * Four passes of four rows each: the front rows front[0..15] and front[32..47] are combined on VU0 with the mirrored
 * back rows front[31..16] and front[63..48] (sums go to the front rows, differences to the back rows). It is the first
 * step of the transform chain DTSENC_transformStage1 .. DTSENC_transformStage10 that the analysis filterbank DTSENC_analyzeChannel runs on each
 * windowed block.
 *
 * @param front  the 64-row block (16-byte aligned quadwords)
 */
void DTSENC_transformStage1(V4_F800 *front) {
#if EE_INLINE_ASM
    int i = 4;
    register V4_F800 *back FM_REG("$5") = front + 31;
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
// From peak3project's fork (github.com/peak3project/ssx3).
// NOTE: retail pads this function's object with nops up to the next 16-byte boundary; that padding comes from the build
// (a file-boundary .align 4 after the body, or a pad segment in the yaml), not from code: nothing here emits it.
/* Types and VU0 helpers shared by the DTSENC_transformStage2 .. DTSENC_transformStage10 family (EA audio engine transform
   routines). Kept in one unguarded block so that no function's block depends on another's (types and unused
   static inline helpers emit no code when the functions are built from asm). */
/* --- used by DTSENC_transformStage2 and later family members --- */
typedef struct { float lanes[4]; } __attribute__((aligned(16))) V4_F8D0;

#if EE_INLINE_ASM
// PORT: PS2-only VU0 inline asm (clear running-sum register vf1).
static inline void vu0ClearSum(void) {
    __asm__ volatile("vsub.xyzw  $vf1, $vf0, $vf0\n");
}

// PORT: PS2-only VU0 inline asm (load eight vec4 rows into vf2..vf9).
static inline void vu0LoadRows2to9(const V4_F8D0 *p) {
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
static inline void vu0StoreSums(V4_F8D0 *d) {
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
static inline void vu0StoreSum5(V4_F8D0 *d) {
    __asm__ volatile("sqc2       $vf5, 0x120(%0)\n" : : "r"(d) : "memory");
}

// PORT: PS2-only VU0 inline asm (store sum vf7, carry last row vf9 into vf1).
static inline void vu0StoreSum7Carry(V4_F8D0 *d) {
    __asm__ volatile("sqc2       $vf7, 0x130(%0)\n" "vmove.xyzw $vf1, $vf9\n" : : "r"(d) : "memory");
}
#endif /* EE_INLINE_ASM */

/**
 * Transform stage of the DTS filterbank: running sums of adjacent rows.
 *
 * Four passes of eight vec4 rows on VU0, each row added to its successor with the last row carried into the next pass.
 * Called by DTSENC_analyzeChannel.
 *
 * @param src  the input rows
 * @param dst  the output rows
 */
void DTSENC_transformStage2(V4_F8D0 *src, V4_F8D0 *dst) {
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
