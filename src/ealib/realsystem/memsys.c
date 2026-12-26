#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "ealib/filesys.h"
#include "ealib/ealib.h"
#include "ealib/mem.h"
#include "seg/dirtynet.h"
#include "libc.h"

#ifdef SKIP_ASM
extern void MEM_fill(int, int, int);
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEM_move);
#ifdef SKIP_ASM
/**
 * Copies memory correctly even when the source and destination overlap.
 *
 * Uses MEM_copy() unless @p dst starts inside the source range above @p src; then it copies byte by byte from
 * the end.
 *
 * @param dst  destination
 * @param src  source
 * @param n    number of bytes
 */
void MEM_move(unsigned char *dst, unsigned char *src, int n) {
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
/**
 * Copies memory with the source first: MEM_move with the two pointers swapped (bcopy order). Nothing in the build
 * calls it.
 *
 * @param src  the source
 * @param dst  the destination
 * @param n    number of bytes
 */
void blockmove(unsigned char *src, unsigned char *dst, int n) {
    MEM_move(dst, src, n);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEM_clear);
#ifdef SKIP_ASM
/**
 * Zeroes a block of memory.
 *
 * Calls MEM_fill(@p dest, 0, @p count).
 *
 * @param dest  the memory
 * @param count  the number of bytes
 */
void MEM_clear(int dest, int count) {
    MEM_fill(dest, 0, count);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEMSYS_validaddress);
#ifdef SKIP_ASM
/**
 * Tells whether an address lies in a region the EE can use.
 *
 * Valid: main RAM above the kernel (0x00100000-0x07FFFFFF), the register area 0x10000000-0x14000000, the uncached
 * (0x20100000-0x27FFFFFF) and uncached-accelerated (0x30100000-0x37FFFFFF) RAM mirrors, and the scratchpad
 * (0x70000000-0x70003FFF). memstd's checkfree uses it to vet free-list pointers.
 *
 * @param addr  the address
 * @return 1 when valid, 0 otherwise
 */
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
/**
 * Breaks into the debugger (break 6) when the debug-break switch DEBUG_breakEnabled is set; does nothing otherwise.
 *
 * Called on error paths of the movie player (RCMP_AV_PLAYER::Init, RCMP_AV_AUDIO_AV_AUDIO).
 */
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
/**
 * Computes a table-driven CRC-16 of a block of bytes.
 *
 * For each byte: crc = crctab[(crc ^ byte) & 0xFF] ^ (crc >> 8), starting from @p seed. Every caller uses seed
 * 64490 (0xFBEA): the save-game and profile checks (cBESaveInterface, cBE_writeToData), the trophy-room memory card
 * read and memstd's block checks.
 *
 * @param data  the data
 * @param byteCount  the number of bytes
 * @param seed  the starting value
 * @return the CRC (16 bits)
 */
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
/**
 * Shell-sorts an array of keys in descending order, moving a second array along with it.
 *
 * Starts at the largest gap in the table inctable (the same as BXSORT_shell's) below @p n and works down to gap 1,
 * inserting each key / value pair among the earlier ones with larger or equal keys. cAI::UpdateRankingPlacement uses it
 * to order the riders.
 *
 * @param n  the number of entries
 * @param keys  the keys, sorted in place (largest first)
 * @param vals  the values moved with their keys
 */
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
/**
 * Output routine of the "debugger" print device: passes the text to printf.
 *
 * PRINTdevicelist presets device 2 with the name "debugger" and this routine; PRINT_vstring calls it for every message
 * on an enabled channel while the device is enabled.
 *
 * @param channel  the print channel (unused)
 * @param text  the text
 */
void PRINT_debuggerfunc(int channel, int text) {
    printf(text);
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEM_fill);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void MEM_fill_memset(char *p, int c, int n) __asm__("MEM_fill");
/**
 * Fills memory with a value, using the widest aligned stores it can (64-bit for blocks of 64 bytes).
 *
 * The value is stored as a 32-bit pattern, not repeated per byte: only values whose bytes are all equal (such
 * as
 * 0) give a uniform byte fill.
 *
 * @param dest  start of the memory (On Tour dest)
 * @param fillValue  the fill value (On Tour unsigned int val)
 * @param n  number of bytes
 */
void MEM_fill_memset(char *dest, int fillValue, int n) {
    // ORIGINAL-PTR: a memset-style fill of untyped memory: 1-, 2-, 4- and 8-byte stores through the advancing byte
    // pointer (On Tour's MEM_fill keeps no typed pointer locals, only `val64` / `val32[2]`).
    if (n > 0 && ((int)dest & 1)) {
        *dest = fillValue;
        n--;
        dest++;
    }
    if (n >= 2 && ((int)dest & 2)) {
        *(short *)dest = fillValue;
        n -= 2;
        dest += 2;
    }
    if (n >= 4 && ((int)dest & 4)) {
        *(int *)dest = fillValue;
        n -= 4;
        dest += 4;
    }
    if (n >= 64) {
        int64_t fillWide;
        int *fillHalves = (int *)&fillWide;
        fillHalves[1] = fillValue;
        fillHalves[0] = fillValue;
        do {
            ((int64_t *)dest)[0] = fillWide;
            n -= 64;
            ((int64_t *)dest)[1] = fillWide;
            ((int64_t *)dest)[2] = fillWide;
            ((int64_t *)dest)[3] = fillWide;
            ((int64_t *)dest)[4] = fillWide;
            ((int64_t *)dest)[5] = fillWide;
            ((int64_t *)dest)[6] = fillWide;
            ((int64_t *)dest)[7] = fillWide;
            dest += 64;
        } while (n >= 64);
    }
    if (n >= 16) {
        do {
            ((int *)dest)[0] = fillValue;
            n -= 16;
            ((int *)dest)[1] = fillValue;
            ((int *)dest)[2] = fillValue;
            ((int *)dest)[3] = fillValue;
            dest += 16;
        } while (n >= 16);
    }
    while (n >= 4) {
        *(int *)dest = fillValue;
        n -= 4;
        dest += 4;
    }
    if (n >= 2) {
        *(short *)dest = fillValue;
        n -= 2;
        dest += 2;
    }
    if (n > 0) {
        *dest = fillValue;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/memsys", MEM_copy);
#ifdef SKIP_ASM
/**
 * Copies n bytes from src to dst (hand-written EE memcpy).
 *
 * Copies under 18 bytes, or from a source that is not 16-byte aligned, byte by byte. An unaligned destination is
 * first aligned by MEM_copy_2(); aligned copies move 128-byte quadword blocks, then 8-byte and single-byte
 * tails. Overlapping ranges are not handled, and nothing is returned.
 *
 * @param dst  destination
 * @param src  source
 * @param n    number of bytes to copy
 */
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only hand-written memcpy (0x80-byte lq/sq blocks, ld/sd and byte tails, unfilled delay slots; it branches into MEM_copy_2, which jumps back into it); the whole
// body is one asm block so the PS2 build stays byte-exact. A port replaces this function.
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
/**
 * Copies n bytes from src to dst, byte by byte (the host's version; the PS2 routine moves quadword blocks).
 *
 * @param dst  destination
 * @param src  source
 * @param n    number of bytes to copy
 */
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
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only hand-written byte-align head of the memcpy above (jumps back into MEM_copy once the destination is 16-byte aligned); the whole
// body is one asm block so the PS2 build stays byte-exact. A port replaces this function.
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
/**
 * Copies n bytes from src to dst. On the PS2 this is MEM_copy's alignment head, which continues the copy inside
 * MEM_copy; the host's version is the whole copy.
 *
 * @param dst  destination
 * @param src  source
 * @param n    number of bytes to copy
 */
void MEM_copy_2(void *dst, const void *src, int n) {
    MEM_copy(dst, src, n);
}
#endif /* EE_INLINE_ASM */
#endif
