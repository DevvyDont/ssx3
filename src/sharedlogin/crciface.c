#include "common.h"
#include "seg/dirtynet.h"

#ifdef SKIP_ASM
extern void TibExtMemFree(int, char *, int, int);
extern void *TibExtMemAlloc(int, int, int);
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_makeTableEntry);
#ifdef SKIP_ASM
/**
 * Computes one entry of the CRC-32 table: eight shifts of @p crc with the reflected polynomial 0xEDB88320.
 *
 * @param crc  the table index
 * @return the table entry
 */
// From peak3project's fork (github.com/peak3project/ssx3).
unsigned int crcIface_makeTableEntry(unsigned int crc) {
    unsigned char i = 8;
    do {
        if (crc & 1) {
            crc = (crc >> 1) ^ 0xEDB88320;
        } else {
            crc >>= 1;
        }
    } while (--i != 0);
    return crc;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_fillTable);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Fills a 256-entry CRC-32 table (crcIface_makeTableEntry for each index).
 *
 * @param table  the table
 */
void crcIface_fillTable(unsigned int *table) {
    unsigned int i;
    for (i = 0; i < 256; i++) {
        *table++ = crcIface_makeTableEntry(i);
    }
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_start);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* crcIface_state: the CRC-32 state (crcIface_start allocates the 0x400-byte table). */
/* outSize / outDigest are the output block (sDigestBlock: size, digest pointer) its finish slot hands back */
struct sCrc { unsigned *table; int outSize; int *outDigest; unsigned crc; int heap; };

extern struct sCrc crcIface_state;

/**
 * Starts the CRC interface crcIface_state: allocates its 1 KB table from @p heapId, fills it, and resets the digest (all ones)
 * and the output block.
 *
 * @param heapId  heap
 * @return 0; 5 when already started, 1 when the allocation fails
 */
int crcIface_start(unsigned heapId) {
    unsigned *table;
    if (crcIface_state.table != 0) return 5;
    table = TibExtMemAlloc(heapId, 0x400, 4);
    crcIface_state.table = table;
    if (table == 0) return 1;
    crcIface_state.heap = heapId;
    crcIface_fillTable(table);
    crcIface_state.outSize = 4;
    crcIface_state.crc = 0xFFFFFFFF;
    crcIface_state.outDigest = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_stop);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* crcIface_state: the CRC-32 state (crcIface_start allocates the 0x400-byte table). */

/**
 * Stops the CRC interface: frees its table to the heap it came from.
 *
 * @return 0, or 6 when not started
 */
int crcIface_stop(void) {
    struct sCrc *crcState = &crcIface_state;
    if (crcIface_state.table == 0) return 6;
    TibExtMemFree(crcState->heap, (char *)crcState->table, 0x400, 4);
    crcIface_state.table = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_isStarted);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* crcIface_state: the CRC-32 state (crcIface_start allocates the 0x400-byte table). */

/**
 * Returns whether the CRC interface is started (its table exists). Slot 2 of the CRC interface crcIface_funcTable.
 *
 * @return 1 when started, else 0
 */
int crcIface_isStarted(void) { return crcIface_state.table != 0; }
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_reset);
#ifdef SKIP_ASM
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
/* crcIface_state: the CRC-32 state (crcIface_start allocates the 0x400-byte table). */

/**
 * Resets the CRC-32 digest to all ones. Slot 3 of the CRC interface.
 *
 * @return 0, or 6 when not started
 */
int crcIface_reset(void) {
    unsigned long long initialCrc = 0xFFFFFFFF;
    if (crcIface_state.table == 0) return 6;
    crcIface_state.crc = initialCrc;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* crcIface_state: the CRC-32 state (crcIface_start allocates the 0x400-byte table). */

/**
 * Adds @p n bytes to the CRC-32 digest (table-driven, reflected). Slot 4 of the CRC interface.
 *
 * @param buf  the data
 * @param n  byte count
 * @return 0; 6 when not started, 2 when @p buf is 0
 */
int crcIface_update(unsigned char *buf, unsigned n) {
    unsigned crc = crcIface_state.crc;
    unsigned i;
    if (crcIface_state.table == 0) return 6;
    if (buf == 0) return 2;
    for (i = 0; i < n; i++)
        crc = ((crc >> 8) & 0xFFFFFF) ^ crcIface_state.table[(crc ^ buf[i]) & 0xFF];
    crcIface_state.crc = crc;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_finish);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* crcIface_state: the CRC-32 state (crcIface_start allocates the 0x400-byte table). */

/**
 * Finishes the CRC-32 digest. Slot 5 of the CRC interface.
 *
 * Stores the inverted digest in crcIface_digest and points the output block (size 4, then that pointer, at +0x4 of
 * crcIface_state) at it.
 *
 * @param out  receives the output block
 * @return 0; 6 when not started, 2 when @p out is 0
 */
int crcIface_finish(int **out) {
    struct sCrc *crcState = &crcIface_state;
    if (crcIface_state.table == 0) return 6;
    if (out == 0) return 2;
    crcState->outDigest = &crcIface_digest;
    crcState->outSize = 4;
    crcIface_digest = ~crcState->crc;
    *out = &crcState->outSize;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_getDigestSize);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* crcIface_state: the CRC-32 state (crcIface_start allocates the 0x400-byte table). */

/**
 * Returns the digest size of the CRC interface (4 bytes). Slot 6 of the CRC interface.
 *
 * @param out  receives 4
 * @return 0; 6 when not started, 2 when @p out is 0
 */
int crcIface_getDigestSize(int *out) {
    if (crcIface_state.table == 0) return 6;
    if (out == 0) return 2;
    *out = 4;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_get);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns the CRC interface crcIface_funcTable: start (crcIface_start), stop, started, reset, update, finish, digest size.
 *
 * @return the interface table
 */
char *crcIface_get(void) { return crcIface_funcTable; }
#endif
