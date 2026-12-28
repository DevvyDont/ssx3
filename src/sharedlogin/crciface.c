#include "common.h"
#include "sharedlogin/crciface.h"
#include "sharedlogin/tibextmem.h"

// The shared login's checksum (sharedlogin/crciface.h). These functions were matched in peak3project's fork
// (github.com/peak3project/ssx3).

#define CRC32_POLYNOMIAL 0xEDB88320     // the usual one, lowest bit first
#define CRC_TABLE_SIZE (256 * sizeof(unsigned int))

struct sCrcState {
    unsigned int* table;                // 0: not started
    sDigestBlock out;
    unsigned int crc;
    void* heap;
};

extern struct sCrcState crcIface_state;

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_makeTableEntry);
#ifdef SKIP_ASM
unsigned int crcIface_makeTableEntry(unsigned int i) {
    unsigned char bit = 8;

    do {
        if (i & 1) {
            i = (i >> 1) ^ CRC32_POLYNOMIAL;
        } else {
            i >>= 1;
        }
    } while (--bit != 0);
    return i;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_fillTable);
#ifdef SKIP_ASM
void crcIface_fillTable(unsigned int* table) {
    unsigned int i;

    for (i = 0; i < 256; i++) {
        *table++ = crcIface_makeTableEntry(i);
    }
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_start);
#ifdef SKIP_ASM
int crcIface_start(void* heap) {
    unsigned int* table;

    if (crcIface_state.table != 0) return kCRC_STARTED;
    table = TibExtMemAlloc(heap, CRC_TABLE_SIZE, TIBMEM_ALIGN4);
    crcIface_state.table = table;
    if (table == 0) return kCRC_NOMEMORY;
    crcIface_state.heap = heap;
    crcIface_fillTable(table);
    crcIface_state.out.size = 4;
    crcIface_state.crc = 0xFFFFFFFF;
    crcIface_state.out.digest = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_stop);
#ifdef SKIP_ASM
int crcIface_stop(void) {
    struct sCrcState* state = &crcIface_state;

    if (crcIface_state.table == 0) return kCRC_NOTSTARTED;
    TibExtMemFree(state->heap, state->table, CRC_TABLE_SIZE, TIBMEM_ALIGN4);
    crcIface_state.table = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_isStarted);
#ifdef SKIP_ASM
int crcIface_isStarted(void) {
    return crcIface_state.table != 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_reset);
#ifdef SKIP_ASM
int crcIface_reset(void) {
    unsigned long long initialCrc = 0xFFFFFFFF;     // 64 bits, or the compiler loads -1 where retail doesn't

    if (crcIface_state.table == 0) return kCRC_NOTSTARTED;
    crcIface_state.crc = initialCrc;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_update);
#ifdef SKIP_ASM
int crcIface_update(const void* data, unsigned int size) {
    const unsigned char* bytes = data;
    unsigned int crc = crcIface_state.crc;
    unsigned int i;

    if (crcIface_state.table == 0) return kCRC_NOTSTARTED;
    if (bytes == 0) return kCRC_BADARGUMENT;
    for (i = 0; i < size; i++) {
        crc = ((crc >> 8) & 0xFFFFFF) ^ crcIface_state.table[(crc ^ bytes[i]) & 0xFF];
    }
    crcIface_state.crc = crc;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_finish);
#ifdef SKIP_ASM
int crcIface_finish(sDigestBlock** digest) {
    struct sCrcState* state = &crcIface_state;

    if (crcIface_state.table == 0) return kCRC_NOTSTARTED;
    if (digest == 0) return kCRC_BADARGUMENT;
    state->out.digest = &crcIface_digest;
    state->out.size = 4;
    crcIface_digest = ~state->crc;
    *digest = &state->out;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_getDigestSize);
#ifdef SKIP_ASM
int crcIface_getDigestSize(int* size) {
    if (crcIface_state.table == 0) return kCRC_NOTSTARTED;
    if (size == 0) return kCRC_BADARGUMENT;
    *size = 4;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/crciface", crcIface_get);
#ifdef SKIP_ASM
sDigestIface* crcIface_get(void) {
    return &crcIface_funcTable;
}
#endif
