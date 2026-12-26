#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "ealib/filesys.h"
#include "ealib/hlsfile.h"
#include "ealib/ealib.h"
#include "ealib/refpack.h"

#ifdef SKIP_ASM
extern void loadfilesizeatom_1948(void) __asm__("loadfilesizeatom");
extern int FILESYS_atomic_1ACC(void (*)(void), int, int, void*) __asm__("FILESYS_atomic");
int FILE_loadsizez(int name, int *size, int flags);
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/loadpack", FILE_unpacksizez);
#ifdef SKIP_ASM
int FILE_loadatz_2130(int, void *, int) __asm__("FILE_loadatz");

/**
 * Returns a packed file's unpacked size: loads its first 0x80 bytes (FILE_loadatz) and reads the size from the pack
 * header (unpacksizez); 0 when the load fails.
 *
 * @param fileName  the path
 * @return the unpacked size, or 0
 */
int FILE_unpacksizez(int fileName) {
    char buf[0x80];
    int var_2;

    if (FILE_loadatz_2130(fileName, buf, 0x80) != 0) {
        var_2 = unpacksizez(buf);
    } else {
        var_2 = 0;
    }
    return var_2;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/loadpack", FILE_unpacksize);
#ifdef SKIP_ASM
void FILE_loadatz_2168(int, char *, int) __asm__("FILE_loadatz");
/**
 * Returns a packed file's unpacked size like FILE_unpacksizez, without checking the load. Declared void; the size is left
 * in the return register.
 *
 * @param fileName  the path
 */
void FILE_unpacksize(int fileName) {
    char buf[0x80];
    FILE_loadatz_2168(fileName, buf, 0x80);
    unpacksizez(buf);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/loadpack", FILE_loadpackz);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int unpacksizez_2190(int) __asm__("unpacksizez");
extern int unpackz_2190(int, int) __asm__("unpackz");
extern void func_003E6574_2190(int, int, int) __asm__("MEM_copy");
// PORT: PS2-only data-cache index writeback loop (sync + cache op 0x14, way 0/1, 64 sets of 64 bytes).
#if EE_INLINE_ASM
#define DCACHE_WB_ALL_2190() __asm__ volatile( \
    ".set push\n\t" \
    ".set noreorder\n\t" \
    "li $8, 0\n" \
    "1:\n\t" \
    "sync\n\t" \
    "cache 0x14, 0($8)\n\t" \
    "sync\n\t" \
    "cache 0x14, 1($8)\n\t" \
    "sync\n\t" \
    "addiu $8, $8, 0x40\n\t" \
    "slti $9, $8, 0x1000\n\t" \
    "bnez $9, 1b\n\t" \
    "nop\n\t" \
    "nop\n\t" \
    ".set pop" : : : "$8", "$9", "memory")
#else
#define DCACHE_WB_ALL_2190() PlatFlushDataCache()
#endif /* EE_INLINE_ASM */
int FILE_loadpackz_impl(int a, int size) __asm__("FILE_loadpackz");
/**
 * Loads a file and unpacks it if it is compressed; returns the (unpacked) data.
 *
 * Loads with FILE_loadsizez; data that unpacksizez does not recognise is returned as is. Otherwise the packed
 * bytes are copied to a temporary buffer, the load buffer is freed, a buffer of the unpacked size is allocated
 * with @p size's flags and filled by unpackz, and the temporary buffer is freed.
 *
 * @param name     the file name
 * @param size  allocation flags (On Tour flags)
 * @return the data, or null on failure
 */
int FILE_loadpackz_impl(int name, int size) {
    int sz;
    int data, buf, packedCopy;
    data = FILE_loadsizez(name, &sz, size ^ 0x100);
    if (data == 0) return 0;
    buf = unpacksizez_2190(data);
    if (sz == 0 || buf == 0) return data;
    packedCopy = (int)gFileSysOpts.malloc((char *)name, sz, size ^ 0x100);
    if (packedCopy == 0) {
        gFileSysOpts.free((void *)data);
        return 0;
    }
    func_003E6574_2190(packedCopy, data, sz);
    gFileSysOpts.free((void *)data);
    data = (int)gFileSysOpts.malloc((char *)name, buf, size);
    if (data != 0) {
        if (unpackz_2190(packedCopy, data) == 0) {
            gFileSysOpts.free((void *)data);
            data = 0;
        }
    }
    gFileSysOpts.free((void *)packedCopy);
    DCACHE_WB_ALL_2190();
    return data;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/loadpack", FILE_loadpack);
#ifdef SKIP_ASM
/**
 * Loads a file and unpacks it if compressed (the public entry point); returns FILE_loadpackz().
 *
 * @param name  the file name
 * @param flags  allocation flags
 * @return the data, or null on failure
 */
int FILE_loadpack(int name, int flags) {
    return FILE_loadpackz_impl(name, flags);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/loadpack", FILE_loadpackatz);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int FILE_loadsizez_pkz(int, int *, int) __asm__("FILE_loadsizez");
extern int unpackz_pkz(int, int) __asm__("unpackz");
extern int unpacksizez_pkz(int) __asm__("unpacksizez");
extern void MEM_copy_pkz(int, int, int) __asm__("MEM_copy");

/**
 * Loads a file into a caller's buffer, unpacking it first when it is RefPack-compressed.
 *
 * Loads the file with FILE_loadsizez(). When unpacksizez reports an unpacked size (a 0xFB-tagged header) it
 * unpacks into a second allocation with unpackz. It copies at most @p max bytes to @p dst, frees the
 * temporary buffers and writes back the whole data cache.
 *
 * @param name  file name
 * @param dst   destination buffer
 * @param max   maximum number of bytes to copy, or 0 or less for no limit
 * @return the number of bytes copied, or 0 if loading or unpacking failed
 */
// PORT: hand-written EE data-cache writeback of every line (sync + cache 0x14 on ways 0/1, 64 sets of 0x40 bytes), the
// same loop (same text) as the landed FILE_loadpackz DCACHE_WB_ALL_2190 macro; evidence: `addiu $8,$0,0` (gcc emits move = daddu for 0), fixed
// $8/$9 and the unfilled `bnez; nop; nop` (a C loop around sync/cache asm scores 96.61); a port replaces it with its
// platform's data-cache flush (or nothing).
int FILE_loadpackatz(int name, int dst, int max) {
    int size;
    int buffer, n, buf;
    buffer = FILE_loadsizez_pkz(name, &size, 0x100);
    if (buffer == 0) return 0;
    n = unpacksizez_pkz(buffer);
    if (size > 0 && n > 0) {
        buf = (int)gFileSysOpts.malloc((char *)name, n, 0x100);
        if (buf != 0) {
            if (unpackz_pkz(buffer, buf) == 0) {
                gFileSysOpts.free((void *)buf);
                buf = 0;
            }
        }
        gFileSysOpts.free((void *)buffer);
        if (buf == 0) return 0;
        size = n;
        buffer = buf;
    }
    if (max > 0 && max < size) size = max;
    MEM_copy_pkz(dst, buffer, size);
    gFileSysOpts.free((void *)buffer);
    /* PORT: hand-written data-cache writeback loop (see the PORT line above the function). */
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n\t"
        ".set noreorder\n\t"
        "li $8, 0\n"
        "1:\n\t"
        "sync\n\t"
        "cache 0x14, 0($8)\n\t"
        "sync\n\t"
        "cache 0x14, 1($8)\n\t"
        "sync\n\t"
        "addiu $8, $8, 0x40\n\t"
        "slti $9, $8, 0x1000\n\t"
        "bnez $9, 1b\n\t"
        "nop\n\t"
        "nop\n\t"
        ".set pop" : : : "$8", "$9", "memory");
#else
    PlatFlushDataCache();
#endif /* EE_INLINE_ASM */
    return size;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/loadpack", FILE_loadpackat);
#ifdef SKIP_ASM
/**
 * Loads a file into a caller's buffer, unpacking it when compressed: a thin wrapper that returns FILE_loadpackatz().
 *
 * @param name  file name
 * @param dst   destination buffer
 * @param max   maximum number of bytes to copy, or 0 or less for no limit
 * @return the number of bytes copied, or 0 if loading or unpacking failed
 */
int FILE_loadpackat(int name, int dst, int max) {
    return FILE_loadpackatz(name, dst, max);
}
#endif
