#include "common.h"
#include "eeasm.h"
#include "ealib/eaxadecf.h"
#include "ealib/shape.h"
#include "ealib/sst.h"
#include "ealib/system.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/snd/eaxadecf", CODASetNew);
#ifdef SKIP_ASM
// Sets the allocator the decoder library uses (CODANew).
void CODASetNew(void *(*allocFunc)(int size)) {
    CODANew = allocFunc;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/eaxadecf", CODASetDelete);
#ifdef SKIP_ASM
// Sets the deallocator the decoder library uses (CODADelete).
void CODASetDelete(void (*freeFunc)(void *address)) {
    CODADelete = freeFunc;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/eaxadecf", process_raw_block);
#ifdef SKIP_ASM
// Decodes an uncompressed EA-XA block, one whose first byte is 0xEE.
void process_raw_block(MXAPACKETF *decoder) {
    unsigned char swapped[2];
    unsigned int i;

    if (*decoder->psrc == 238) {
        decoder->psrc++;
        swapped[0] = decoder->psrc[1];
        swapped[1] = decoder->psrc[0];
        decoder->psrc += 2;
        decoder->sample1 = (float)*(short*)swapped;
        swapped[0] = decoder->psrc[1];
        swapped[1] = decoder->psrc[0];
        decoder->psrc += 2;
        decoder->sample2 = (float)*(short*)swapped;
        for (i = 0; i < 0x1C; i++) {
            swapped[0] = decoder->psrc[1];
            swapped[1] = decoder->psrc[0];
            *decoder->pdst = (float)*(short*)swapped;
            decoder->pdst++;
            decoder->psrc += 2;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/eaxadecf", decodexac);
#ifdef SKIP_ASM
// PORT: PS2-only hand-written entry stub that falls through into decodexac_decodeBlocks; the whole
// body is one asm block so the PS2 build stays byte-exact. A port replaces this function.
#if EE_INLINE_ASM
__asm__(
    ".set push\n.set noreorder\n.set noat\n"
    ".text\n.align 3\n.globl decodexac\n.type decodexac, @function\ndecodexac:\n"
    "lui $2, %hi(D_0044E8A0)\n"
    "daddu $3, $4, $0\n"
    "addiu $2, $2, %lo(D_0044E8A0)\n"
    "daddu $4, $3, $0\n"
    "daddu $5, $2, $0\n"
    "addi $29, $29, -0x10\n"
    "sw $31, 0x0($29)\n"
    "lw $6, 0x0($4)\n"
    "lwc1 $f10, 0x4($4)\n"
    "lwc1 $f11, 0x8($4)\n"
    "lw $7, 0xC($4)\n"
    "lw $8, 0x10($4)\n"
    ".size decodexac, . - decodexac\n"
    ".set pop\n");
#else
// Decodes EA-XA ADPCM blocks into floats (the host's version of the PS2 entry stub and its decode loop).
void decodexac(MXAPACKETF *packet) {
    /* {weight of the newest output, weight of the one before} per predictor. Valid headers use predictors 0-3; the
       PS2 code reads past its 8-float table for higher ones, the host masks them to 0-3. */
    static const float predictors[4][2] = {
        { 0.0f, 0.0f }, { 0.9375f, 0.0f }, { 1.796875f, -0.8125f }, { 1.53125f, -0.859375f }
    };
    const unsigned char rawBlockHeader = 0xEE;
    int frames = packet->numframes;

    while (frames > 0) {
        const unsigned char *src = packet->psrc;
        float *dst = packet->pdst;
        float newest = packet->sample1;
        float previous = packet->sample2;
        int predictor = (src[0] >> 4) & 3;
        int shift = src[0] & 0x0F;
        int highShift = (12 - shift) & 31; /* the PS2 shifts by the low 5 bits of the count */
        int lowShift = shift + 16;
        int i;

        frames -= 28;
        if (src[0] == rawBlockHeader) {
            process_raw_block(packet);
            continue;
        }
        for (i = 1; i <= 14; i++) {
            int byte = (signed char)src[i];
            int nibbles[2];
            int k;
            nibbles[0] = (int)((unsigned int)(byte >> 4) << highShift);
            nibbles[1] = (int)((unsigned int)byte << 28) >> lowShift;
            for (k = 0; k < 2; k++) {
                float sample = ((float)nibbles[k] + newest * predictors[predictor][0]) +
                               previous * predictors[predictor][1];
                previous = newest;
                newest = sample;
                *dst++ = sample;
            }
        }
        packet->sample1 = newest;
        packet->sample2 = previous;
        packet->psrc = src + 15;
        packet->pdst = dst;
    }
    packet->numframes = frames;
}
#endif /* EE_INLINE_ASM */
#endif

//100%
INCLUDE_ASM("ealib/snd/eaxadecf", decodexac_decodeBlocks);
#ifdef SKIP_ASM
// EA-XA decode loop: the body that decodexac falls into, decoding 15-byte blocks of 28 samples each to floats.
// PORT: PS2-only hand-written FPU routine (mula.s/madda.s accumulator ops, unsaved $f20-$f25); the whole
// body is one asm block so the PS2 build stays byte-exact. A port replaces this function.
void decodexac_decodeBlocks(void) {
#if EE_INLINE_ASM
    __asm__ volatile(
        ".set push\n.set noreorder\n.set noat\n"
        "blez $6, 2f\n"
        "nop\n"
        "lbu $9, 0x0($7)\n"
        "addi $6, $6, -0x1C\n"
        "addiu $13, $0, 0xEE\n"
        "lbu $14, 0x0($7)\n"
        "bne $13, $14, 1f\n"
        "nop\n"
        "addi $29, $29, -0x30\n"
        "sw $4, 0x20($29)\n"
        "sw $5, 0x1C($29)\n"
        "sw $6, 0x18($29)\n"
        "sw $7, 0x14($29)\n"
        "sw $8, 0x10($29)\n"
        "sw $9, 0xC($29)\n"
        "sw $10, 0x8($29)\n"
        "sw $11, 0x4($29)\n"
        "sw $12, 0x0($29)\n"
        "jal process_raw_block\n"
        "nop\n"
        "lw $12, 0x0($29)\n"
        "lw $11, 0x4($29)\n"
        "lw $10, 0x8($29)\n"
        "lw $9, 0xC($29)\n"
        "lw $8, 0x10($29)\n"
        "lw $7, 0x14($29)\n"
        "lw $6, 0x18($29)\n"
        "lw $5, 0x1C($29)\n"
        "lw $4, 0x20($29)\n"
        "addi $29, $29, 0x30\n"
        "lwc1 $f10, 0x4($4)\n"
        "lwc1 $f11, 0x8($4)\n"
        "lw $7, 0xC($4)\n"
        "lw $8, 0x10($4)\n"
        "j decodexac_decodeBlocks\n"
        "nop\n"
        "1:\n"
        "srl $10, $9, 4\n"
        "andi $9, $9, 0xF\n"
        "sll $10, $10, 2\n"
        "add $10, $10, $5\n"
        "lwc1 $f0, 0x0($10)\n"
        "lwc1 $f1, 0x10($10)\n"
        "addi $10, $0, 0xC\n"
        "sub $10, $10, $9\n"
        "addi $9, $9, 0x10\n"
        "lb $11, 0x1($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "mtc1 $12, $f2\n"
        "mtc1 $11, $f3\n"
        "cvt.s.w $f2, $f2\n"
        "cvt.s.w $f3, $f3\n"
        "mtc1 $0, $f31\n"
        "adda.s $f2, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0x2($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x0($8)\n"
        "adda.s $f3, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f4\n"
        "mtc1 $11, $f5\n"
        "cvt.s.w $f4, $f4\n"
        "cvt.s.w $f5, $f5\n"
        "swc1 $f10, 0x4($8)\n"
        "adda.s $f4, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0x3($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x8($8)\n"
        "adda.s $f5, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f2\n"
        "mtc1 $11, $f3\n"
        "cvt.s.w $f2, $f2\n"
        "cvt.s.w $f3, $f3\n"
        "swc1 $f10, 0xC($8)\n"
        "adda.s $f2, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0x4($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x10($8)\n"
        "adda.s $f3, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f4\n"
        "mtc1 $11, $f5\n"
        "cvt.s.w $f4, $f4\n"
        "cvt.s.w $f5, $f5\n"
        "swc1 $f10, 0x14($8)\n"
        "adda.s $f4, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0x5($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x18($8)\n"
        "adda.s $f5, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f2\n"
        "mtc1 $11, $f3\n"
        "cvt.s.w $f2, $f2\n"
        "cvt.s.w $f3, $f3\n"
        "swc1 $f10, 0x1C($8)\n"
        "adda.s $f2, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0x6($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x20($8)\n"
        "adda.s $f3, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f4\n"
        "mtc1 $11, $f5\n"
        "cvt.s.w $f4, $f4\n"
        "cvt.s.w $f5, $f5\n"
        "swc1 $f10, 0x24($8)\n"
        "adda.s $f4, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0x7($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x28($8)\n"
        "adda.s $f5, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f2\n"
        "mtc1 $11, $f3\n"
        "cvt.s.w $f2, $f2\n"
        "cvt.s.w $f3, $f3\n"
        "swc1 $f10, 0x2C($8)\n"
        "adda.s $f2, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0x8($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x30($8)\n"
        "adda.s $f3, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f4\n"
        "mtc1 $11, $f5\n"
        "cvt.s.w $f4, $f4\n"
        "cvt.s.w $f5, $f5\n"
        "swc1 $f10, 0x34($8)\n"
        "adda.s $f4, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0x9($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x38($8)\n"
        "adda.s $f5, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f2\n"
        "mtc1 $11, $f3\n"
        "cvt.s.w $f2, $f2\n"
        "cvt.s.w $f3, $f3\n"
        "swc1 $f10, 0x3C($8)\n"
        "adda.s $f2, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0xA($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x40($8)\n"
        "adda.s $f3, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f4\n"
        "mtc1 $11, $f5\n"
        "cvt.s.w $f4, $f4\n"
        "cvt.s.w $f5, $f5\n"
        "swc1 $f10, 0x44($8)\n"
        "adda.s $f4, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0xB($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x48($8)\n"
        "adda.s $f5, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f2\n"
        "mtc1 $11, $f3\n"
        "cvt.s.w $f2, $f2\n"
        "cvt.s.w $f3, $f3\n"
        "swc1 $f10, 0x4C($8)\n"
        "adda.s $f2, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0xC($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x50($8)\n"
        "adda.s $f3, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f4\n"
        "mtc1 $11, $f5\n"
        "cvt.s.w $f4, $f4\n"
        "cvt.s.w $f5, $f5\n"
        "swc1 $f10, 0x54($8)\n"
        "adda.s $f4, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0xD($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x58($8)\n"
        "adda.s $f5, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f2\n"
        "mtc1 $11, $f3\n"
        "cvt.s.w $f2, $f2\n"
        "cvt.s.w $f3, $f3\n"
        "swc1 $f10, 0x5C($8)\n"
        "adda.s $f2, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "lb $11, 0xE($7)\n"
        "sra $12, $11, 4\n"
        "sll $11, $11, 28\n"
        "sllv $12, $12, $10\n"
        "srav $11, $11, $9\n"
        "swc1 $f11, 0x60($8)\n"
        "adda.s $f3, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "mtc1 $12, $f4\n"
        "mtc1 $11, $f5\n"
        "cvt.s.w $f4, $f4\n"
        "cvt.s.w $f5, $f5\n"
        "swc1 $f10, 0x64($8)\n"
        "adda.s $f4, $f31\n"
        "madda.s $f10, $f0\n"
        "madd.s $f11, $f11, $f1\n"
        "swc1 $f11, 0x68($8)\n"
        "adda.s $f5, $f31\n"
        "madda.s $f11, $f0\n"
        "madd.s $f10, $f10, $f1\n"
        "swc1 $f10, 0x6C($8)\n"
        "addi $7, $7, 0xF\n"
        "addi $8, $8, 0x70\n"
        "swc1 $f10, 0x4($4)\n"
        "swc1 $f11, 0x8($4)\n"
        "sw $7, 0xC($4)\n"
        "sw $8, 0x10($4)\n"
        "j decodexac_decodeBlocks\n"
        "nop\n"
        "2:\n"
        "sw $6, 0x0($4)\n"
        "swc1 $f10, 0x4($4)\n"
        "swc1 $f11, 0x8($4)\n"
        "sw $7, 0xC($4)\n"
        "sw $8, 0x10($4)\n"
        "lq $31, 0x0($29)\n"
        "addi $29, $29, 0x10\n"
        ".set pop\n"
        : : : "memory");
#else
    // Host: no C counterpart. decodexac's host C decodes every block itself; nothing enters this routine there.
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/eaxadecf", CEAXABLKDecf_operator_new);
#ifdef SKIP_ASM
void *CEAXABLKDecf_operator_new(int size) {
    return CODANew(size);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/eaxadecf", CEAXABLKDecf_operator_delete);
#ifdef SKIP_ASM
void CEAXABLKDecf_operator_delete(void *decoder) {
    CODADelete(decoder);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/eaxadecf", CEAXABLKDecf_CEAXABLKDecf);
#ifdef SKIP_ASM
// Constructs an EA-XA decoder: clears the pending and remaining frame counts, the data size and the history.
void *CEAXABLKDecf_CEAXABLKDecf(CEAXABLKDecf* decoder) {
    decoder->xav.sampledatasize = 0;
    decoder->xav.numsamples = 0;
    decoder->xav.residual = 0;
    decoder->xap.sample1 = 0;
    decoder->xap.sample2 = 0;
    return decoder;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/eaxadecf", CEAXABLKDecf_Feed);
#ifdef SKIP_ASM
// Gives an EA-XA decoder data to decode: the frame count, size and data (xap.psrc).
int CEAXABLKDecf_Feed(CEAXABLKDecf* decoder, unsigned char *data, int byteSize, int sampleCount) {
    if (data == 0) {
        return -1;
    }
    if (decoder->xav.numsamples != 0) {
        return -1;
    }
    decoder->xav.numsamples = sampleCount;
    decoder->xav.sampledatasize = byteSize;
    decoder->xap.psrc = data;
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/eaxadecf", CEAXABLKDecf_Decode);
#ifdef SKIP_ASM
// Decodes up to n frames of an EA-XA decoder's data into a float buffer.
int CEAXABLKDecf_Decode(CEAXABLKDecf *decoder, float **pout, int n) {
    int done = 0;
    int toRead;
    int k;
    int i;
    int rem;
    float *dst;

    decoder->xap.pdst = *pout;
    if (decoder->xav.numsamples == 0) {
        return 0;
    }
    toRead = decoder->xav.numsamples;
    if (n < toRead) {
        toRead = n;
    }
    if (decoder->xav.residual != 0) {
        if (toRead < decoder->xav.residual) {
            k = toRead;
        } else {
            k = decoder->xav.residual;
        }
        for (i = 0; i < k; i++) {
            *decoder->xap.pdst = *decoder->xav.presidue;
            decoder->xap.pdst++;
            decoder->xav.presidue++;
        }
        toRead -= k;
        decoder->xav.numsamples -= k;
        decoder->xav.residual -= k;
        done = k;
    }
    i = toRead / 28 * 28;
    rem = toRead - i;
    decoder->xap.numframes = i;
    if (i > 0) {
        done += i;
        decodexac(&decoder->xap);
        decoder->xav.numsamples -= i;
    }
    if (rem > 0) {
        dst = decoder->xap.pdst;
        decoder->xap.numframes = rem;
        decoder->xap.pdst = &decoder->xav.xablock[2];
        decodexac(&decoder->xap);
        decoder->xav.numsamples -= rem;
        decoder->xav.presidue = decoder->xap.pdst + decoder->xap.numframes;
        decoder->xav.residual = -decoder->xap.numframes;
        decoder->xap.pdst -= 28;
        for (i = 0; i < rem; i++) {
            dst[i] = decoder->xap.pdst[i];
        }
        done += rem;
    }
    if (decoder->xav.numsamples <= 0) {
        decoder->xav.residual = 0;
    }
    return done;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/eaxadecf", CEAXABLKDecf_GetState);
#ifdef SKIP_ASM
// Returns an EA-XA decoder's predictor history (xap.sample1, xap.sample2).
XAFSTATE CEAXABLKDecf_GetState(CEAXABLKDecf *decoder) {
    XAFSTATE history;
    XAFSTATE w;
    history.sample1 = decoder->xap.sample1;
    history.sample2 = decoder->xap.sample2;
    w = history;
    return w;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/eaxadecf", CEAXABLKDecf_SetState);
#ifdef SKIP_ASM
// Sets an EA-XA decoder's predictor history (xap.sample1, xap.sample2) from two floats.
void CEAXABLKDecf_SetState(CEAXABLKDecf *decoder, XAFSTATE *history) {
    decoder->xap.sample1 = history->sample1;
    decoder->xap.sample2 = history->sample2;
}
#endif
