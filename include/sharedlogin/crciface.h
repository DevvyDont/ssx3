#ifndef SHAREDLOGIN_CRCIFACE_H
#define SHAREDLOGIN_CRCIFACE_H

// The shared login's checksum, a CRC-32, behind a table of functions. They return 0 or kCRC_*. (names ours, from use)

#ifndef __cplusplus
typedef struct sDigestBlock sDigestBlock;
typedef struct sDigestIface sDigestIface;
#endif

enum { kCRC_BADARGUMENT = 2, kCRC_NOMEMORY = 1, kCRC_STARTED = 5, kCRC_NOTSTARTED = 6 };

struct sDigestBlock {
    int size;                       // 4: digest is an unsigned int
    void* digest;                   // good until the next finish
};

struct sDigestIface {
    int (*start)(void* heap);
    int (*stop)(void);
    int (*isStarted)(void);
    int (*reset)(void);
    int (*update)(const void* data, unsigned int size);
    int (*finish)(struct sDigestBlock** digest);
    int (*getDigestSize)(int* size);
};

struct sCrcState {
    unsigned int* table;                // 0: not started
    struct sDigestBlock out;
    unsigned int crc;
    void* heap;
};

#ifdef __cplusplus
extern "C" {
#endif
extern struct sDigestIface crcIface_funcTable;
extern struct sCrcState crcIface_state;
extern unsigned int crcIface_digest;

struct sDigestIface* crcIface_get(void);
unsigned int crcIface_makeTableEntry(unsigned int i);
void crcIface_fillTable(unsigned int* table);
#ifdef __cplusplus
}
#endif

#endif // SHAREDLOGIN_CRCIFACE_H
