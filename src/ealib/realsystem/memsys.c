#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "ealib/filesys.h"
#include "ealib/ealib.h"
#include "ealib/file.h"
#include "ealib/mem.h"
#include "seg/dirtynet.h"
#include "libc.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEM_move);
#ifdef SKIP_ASM
// Copies memory correctly even when the source and destination overlap.
void MEM_move(void *dstMem, void *srcMem, int n) {
    unsigned char *dst = dstMem;
    unsigned char *src = srcMem;
    unsigned char *srcEnd;
    if (src >= dst || dst >= (srcEnd = src + n)) {
        MEM_copy(dst, src, n);
    } else {
        dst += n;
        n--;
        src = srcEnd;
        while (n != -1) {
            src--;
            dst--;
            *dst = *src;
            n--;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", blockmove);
#ifdef SKIP_ASM
// Copies memory with the source first: MEM_move with the two pointers swapped (bcopy order). Nothing calls it.
void blockmove(unsigned char *src, unsigned char *dst, int n) {
    MEM_move(dst, src, n);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEM_clear);
#ifdef SKIP_ASM
// Zeroes a block of memory.
void MEM_clear(void *dst, int n) {
    MEM_fill(dst, 0, n);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEMSYS_validaddress);
#ifdef SKIP_ASM
// Tells whether an address lies in a region the EE can use.
int MEMSYS_validaddress(unsigned int addr) {
    int valid = 0;
    if (addr - 0x100000 <= 0x7EFFFFF || addr - 0x10000000 <= 0x4000000 ||
        addr - 0x20100000 <= 0x7EFFFFF || addr - 0x30100000 <= 0x7EFFFFF ||
        addr - 0x70000000 < 0x4000) {
        valid = 1;
    }
    return valid;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", DEBUG_breakIfEnabled);
#ifdef SKIP_ASM
// Breaks into the debugger (break 6) when the debug-break switch DEBUG_breakEnabled is set; does nothing otherwise.
void DEBUG_breakIfEnabled(void) {
    if (DEBUG_breakEnabled[0] != 0) {
#if EE_INLINE_ASM
        __asm__ volatile("break 6");  // PORT: trap
#else
        PlatBreak(6);
#endif /* EE_INLINE_ASM */
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEM_crc16);
#ifdef SKIP_ASM
// Computes a table-driven CRC-16 of a block of bytes.
int MEM_crc16(unsigned char *data, int byteCount, int seed) {
    unsigned char *cursor;
    unsigned int crc;
    unsigned char *end;
    cursor = data;
    crc = seed & 0xFFFF;
    end = cursor + byteCount;
    if (cursor < end) {
        do {
            unsigned char dataByte = *cursor;
            cursor += 1;
            crc = crctab[(dataByte ^ crc) & 0xFF] ^ (crc >> 8);
        } while (cursor < end);
    }
    return crc & 0xFFFF;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", SORT_shell);
#ifdef SKIP_ASM
// Shell-sorts an array of keys in descending order, moving a second array along with it.
void SORT_shell(int n, int *keys, int *vals) {
    int k = 1;
    int gap;
    int i;
    while (inctable[k] < n) {
        k++;
    }
    for (;;) {
        gap = inctable[--k];
        for (i = gap; i < n; i++) {
            int key = keys[i];
            int val = vals[i];
            int j = i - gap;
            do {
                if (keys[j] >= key) {
                    break;
                }
                keys[j + gap] = keys[j];
                vals[j + gap] = vals[j];
                j -= gap;
            } while (j >= 0);
            keys[j + gap] = key;
            vals[j + gap] = val;
        }
        if (gap < 2) {
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", PRINT_debuggerfunc);
#ifdef SKIP_ASM
// Output routine of the "debugger" print device: passes the text to printf.
void PRINT_debuggerfunc(int channel, int text) {
    printf(text);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEM_fill);
#ifdef SKIP_ASM
// Fills memory with a value, using the widest aligned stores it can (64-bit for blocks of 64 bytes).
void MEM_fill(void *dst, int fillValue, int n) {
    if (n > 0 && ((int)dst & 1)) {
        *(char *)dst = fillValue;
        n--;
        dst = (char *)dst + 1;
    }
    if (n >= 2 && ((int)dst & 2)) {
        *(short *)dst = fillValue;
        n -= 2;
        dst = (char *)dst + 2;
    }
    if (n >= 4 && ((int)dst & 4)) {
        *(int *)dst = fillValue;
        n -= 4;
        dst = (char *)dst + 4;
    }
    if (n >= 64) {
        int64_t fillWide;
        int *fillHalves = (int *)&fillWide;
        fillHalves[1] = fillValue;
        fillHalves[0] = fillValue;
        do {
            ((int64_t *)dst)[0] = fillWide;
            n -= 64;
            ((int64_t *)dst)[1] = fillWide;
            ((int64_t *)dst)[2] = fillWide;
            ((int64_t *)dst)[3] = fillWide;
            ((int64_t *)dst)[4] = fillWide;
            ((int64_t *)dst)[5] = fillWide;
            ((int64_t *)dst)[6] = fillWide;
            ((int64_t *)dst)[7] = fillWide;
            dst = (char *)dst + 64;
        } while (n >= 64);
    }
    if (n >= 16) {
        do {
            ((int *)dst)[0] = fillValue;
            n -= 16;
            ((int *)dst)[1] = fillValue;
            ((int *)dst)[2] = fillValue;
            ((int *)dst)[3] = fillValue;
            dst = (char *)dst + 16;
        } while (n >= 16);
    }
    while (n >= 4) {
        *(int *)dst = fillValue;
        n -= 4;
        dst = (char *)dst + 4;
    }
    if (n >= 2) {
        *(short *)dst = fillValue;
        n -= 2;
        dst = (char *)dst + 2;
    }
    if (n > 0) {
        *(char *)dst = fillValue;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEM_copy);
#ifdef SKIP_ASM
// Copies n bytes from src to dst (hand-written EE memcpy).
// PORT: PS2-only hand-written memcpy (0x80-byte lq/sq blocks, ld/sd and byte tails, unfilled delay slots; it branches
// into MEM_copy_2, which jumps back into it); the whole body is one asm block so the PS2 build stays byte-exact. A
// port replaces this function.
#if EE_INLINE_ASM
__asm__(
    ".set push\n.set noreorder\n.set noat\n"
    ".text\n.align 2\n.globl MEM_copy\n.type MEM_copy, @function\nMEM_copy:\n"
    "slti $8, $6, 0x12\n"
    ".word 0x1500002A /* bnez $8, .L003E6624: raw word */\n"
    "andi $8, $4, 0xF\n"
    ".word 0x15000036 /* bnez $8, MEM_copy_2: raw word */\n"
    "nop\n"
    ".L003E6588:\n"
    "andi $8, $5, 0xF\n"
    ".word 0x15000025 /* bnez $8, .L003E6624: raw word */\n"
    "nop\n"
    "addiu $6, $6, -0x80\n"
    ".word 0x04C00015 /* bltz $6, .L003E65F0: raw word */\n"
    "nop\n"
    ".L003E65A0:\n"
    "lq $9, 0x0($5)\n"
    "lq $10, 0x10($5)\n"
    "lq $11, 0x20($5)\n"
    "lq $12, 0x30($5)\n"
    "sq $9, 0x0($4)\n"
    "sq $10, 0x10($4)\n"
    "sq $11, 0x20($4)\n"
    "sq $12, 0x30($4)\n"
    "lq $9, 0x40($5)\n"
    "lq $10, 0x50($5)\n"
    "lq $11, 0x60($5)\n"
    "lq $12, 0x70($5)\n"
    "sq $9, 0x40($4)\n"
    "sq $10, 0x50($4)\n"
    "sq $11, 0x60($4)\n"
    "sq $12, 0x70($4)\n"
    "addiu $6, $6, -0x80\n"
    "addiu $5, $5, 0x80\n"
    ".word 0x04C1FFED /* bgez $6, .L003E65A0: raw word */\n"
    "addiu $4, $4, 0x80\n"
    ".L003E65F0:\n"
    "addiu $6, $6, 0x78\n"
    ".word 0x04C0000A /* bltz $6, .L003E6620: raw word */\n"
    "nop\n"
    ".L003E65FC:\n"
    "ld $9, 0x0($5)\n"
    "addiu $5, $5, 0x8\n"
    "sd $9, 0x0($4)\n"
    "addiu $6, $6, -0x8\n"
    "nop\n"
    ".word 0x04C1FFFA /* bgez $6, .L003E65FC: raw word */\n"
    "addiu $4, $4, 0x8\n"
    ".word 0x04C1FFF8 /* bgez $6, .L003E65FC: raw word */\n"
    "nop\n"
    ".L003E6620:\n"
    "addiu $6, $6, 0x8\n"
    ".L003E6624:\n"
    "addiu $6, $6, -0x1\n"
    ".word 0x04C0000A /* bltz $6, .L003E6654: raw word */\n"
    "nop\n"
    ".L003E6630:\n"
    "addiu $6, $6, -0x1\n"
    "lbu $9, 0x0($5)\n"
    "addiu $5, $5, 0x1\n"
    "sb $9, 0x0($4)\n"
    "nop\n"
    ".word 0x04C1FFFA /* bgez $6, .L003E6630: raw word */\n"
    "addiu $4, $4, 0x1\n"
    ".word 0x04C1FFF8 /* bgez $6, .L003E6630: raw word */\n"
    "nop\n"
    ".L003E6654:\n"
    "jr $31\n"
    "nop\n"
    ".size MEM_copy, . - MEM_copy\n"
    ".set pop\n");
#else
// Copies n bytes from src to dst, byte by byte (the host's version; the PS2 routine moves quadword blocks).
void MEM_copy(void *dst, const void *src, int n) {
    unsigned char *dstBytes = (unsigned char *)dst;
    const unsigned char *srcBytes = (const unsigned char *)src;
    while (n-- > 0) {
        *dstBytes++ = *srcBytes++;
    }
}
#endif /* EE_INLINE_ASM */
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEM_copy_2);
#ifdef SKIP_ASM
// PORT: PS2-only hand-written byte-align head of the memcpy above (jumps back into MEM_copy once the destination is
// 16-byte aligned); the whole body is one asm block so the PS2 build stays byte-exact. A port replaces this function.
#if EE_INLINE_ASM
__asm__(
    ".set push\n.set noreorder\n.set noat\n"
    ".text\n.align 2\n.globl MEM_copy_2\n.type MEM_copy_2, @function\nMEM_copy_2:\n"
    "andi $8, $4, 0xF\n"
    ".word 0x1100FFC9 /* beqz $8, .L003E6588 in MEM_copy: raw word */\n"
    "nop\n"
    "addiu $6, $6, -0x1\n"
    ".word 0x18C00005 /* blez $6, .L003E6684: raw word */\n"
    "lbu $9, 0x0($5)\n"
    "addiu $5, $5, 0x1\n"
    "sb $9, 0x0($4)\n"
    "j MEM_copy_2\n"
    "addiu $4, $4, 0x1\n"
    ".L003E6684:\n"
    "jr $31\n"
    "nop\n"
    ".size MEM_copy_2, . - MEM_copy_2\n"
    ".set pop\n");
#else
// Copies n bytes from src to dst.
void MEM_copy_2(void *dst, const void *src, int n) {
    MEM_copy(dst, src, n);
}
#endif /* EE_INLINE_ASM */
#endif
