#ifndef SHAREDLOGIN_XORIFACE_H
#define SHAREDLOGIN_XORIFACE_H

// The shared login's cipher, an XOR with a repeated key, behind a table of functions. They return 0 or kCIPHER_*.
// (names ours, from use)

#ifndef __cplusplus
typedef struct sCipherIface sCipherIface;
#endif

// Errors and states are one list: a call at the wrong time returns the state.
enum {
    kCIPHER_BADARGUMENT = 2,
    kCIPHER_STARTED = 3,
    kCIPHER_STOPPED = 4,
    kCIPHER_READY = 5,              // it has a key and stands at its start
    kCIPHER_NOKEY = 6,
    kCIPHER_ENCRYPTING = 7,
    kCIPHER_DECRYPTING = 8
};

struct sCipherIface {
    int (*start)(void* heap);
    int (*stop)(void);
    int (*isStarted)(void);
    int (*setKey)(char* key, int keyLen);              // key: the caller keeps it
    int (*encrypt)(char* data, unsigned int size);     // goes on in the key where the last call stopped
    int (*decrypt)(char* data, unsigned int size);
    int (*rewind)(void);
};

#ifdef __cplusplus
extern "C" {
#endif
extern struct sCipherIface xorIface_funcTable;
extern int xorIface_cipherState;                // kCIPHER_*
extern char* xorIface_keyCursor;
extern char* xorIface_keyEnd;          // the last byte
extern char* xorIface_keyStart;

struct sCipherIface* xorIface_get(void);
#ifdef __cplusplus
}
#endif

#endif // SHAREDLOGIN_XORIFACE_H
