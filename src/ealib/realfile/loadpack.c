#include "common.h"
#include "ealib/mem.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "ealib/filesys.h"
#include "ealib/hlsfile.h"
#include "ealib/ealib.h"
#include "ealib/refpack.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/loadpack", FILE_unpacksizez);
#ifdef SKIP_ASM
// Returns a packed file's unpacked size: loads its first 0x80 bytes (FILE_loadatz) and reads the size from the pack
// header (unpacksizez); 0 when the load fails.
int FILE_unpacksizez(const char *name) {
    unsigned char buf[0x80];
    int size;

    if (FILE_loadatz(name, buf, 0x80) != 0) {
        size = unpacksizez(buf);
    } else {
        size = 0;
    }
    return size;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/loadpack", FILE_unpacksize);
#ifdef SKIP_ASM
// Returns a packed file's unpacked size like FILE_unpacksizez, without checking the load.
int FILE_unpacksize(const char *name) {
    unsigned char buf[0x80];
    FILE_loadatz(name, buf, 0x80);
    return unpacksizez(buf);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/loadpack", FILE_loadpackz);
#ifdef SKIP_ASM
// PORT: PS2-only data-cache index writeback loop (sync + cache op 0x14, way 0/1, 64 sets of 64 bytes).
#if EE_INLINE_ASM
#define DCACHE_WB_ALL() __asm__ volatile( \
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
#define DCACHE_WB_ALL() PlatFlushDataCache()
#endif /* EE_INLINE_ASM */
// Loads a file and unpacks it if it is compressed; returns the (unpacked) data.
void *FILE_loadpackz(const char *name, int memFlags) {
    int sz;
    int unpackedSize;
    void *data, *packedCopy;

    data = FILE_loadsizez(name, &sz, memFlags ^ 0x100);
    if (data == 0) return 0;
    unpackedSize = unpacksizez(data);
    if (sz == 0 || unpackedSize == 0) return data;
    packedCopy = gFileSysOpts.malloc(name, sz, memFlags ^ 0x100);
    if (packedCopy == 0) {
        gFileSysOpts.free(data);
        return 0;
    }
    MEM_copy(packedCopy, data, sz);
    gFileSysOpts.free(data);
    data = gFileSysOpts.malloc(name, unpackedSize, memFlags);
    if (data != 0) {
        if (unpackz(packedCopy, data) == 0) {
            gFileSysOpts.free(data);
            data = 0;
        }
    }
    gFileSysOpts.free(packedCopy);
    DCACHE_WB_ALL();
    return data;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/loadpack", FILE_loadpack);
#ifdef SKIP_ASM
// Loads a file and unpacks it if compressed (the public entry point); returns FILE_loadpackz().
void *FILE_loadpack(const char *name, int memFlags) {
    return FILE_loadpackz(name, memFlags);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/loadpack", FILE_loadpackatz);
#ifdef SKIP_ASM
// Loads a file into a caller's buffer, unpacking it first when it is RefPack-compressed.
// PORT: hand-written EE data-cache writeback of every line (sync + cache 0x14 on ways 0/1, 64 sets of 0x40 bytes), the
// same loop (same text) as the landed FILE_loadpackz DCACHE_WB_ALL macro; evidence: `addiu $8,$0,0` (gcc emits move =
// daddu for 0), fixed
// $8/$9 and the unfilled `bnez; nop; nop` (a C loop around sync/cache asm scores 96.61); a port replaces it with its
// platform's data-cache flush (or nothing).
int FILE_loadpackatz(const char *name, void *dst, int max) {
    int size;
    int n;
    void *buffer, *buf;

    buffer = FILE_loadsizez(name, &size, 0x100);
    if (buffer == 0) return 0;
    n = unpacksizez(buffer);
    if (size > 0 && n > 0) {
        buf = gFileSysOpts.malloc(name, n, 0x100);
        if (buf != 0) {
            if (unpackz(buffer, buf) == 0) {
                gFileSysOpts.free(buf);
                buf = 0;
            }
        }
        gFileSysOpts.free(buffer);
        if (buf == 0) return 0;
        size = n;
        buffer = buf;
    }
    if (max > 0 && max < size) size = max;
    MEM_copy(dst, buffer, size);
    gFileSysOpts.free(buffer);
    // PORT: DCACHE_WB_ALL, written out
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
// Loads a file into a caller's buffer, unpacking it when compressed: a thin wrapper that returns FILE_loadpackatz().
int FILE_loadpackat(const char *name, void *dst, int max) {
    return FILE_loadpackatz(name, dst, max);
}
#endif
