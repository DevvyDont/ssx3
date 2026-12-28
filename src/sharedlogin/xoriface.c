#include "common.h"
#include "sharedlogin/xoriface.h"

// The shared login's cipher (sharedlogin/xoriface.h). These functions were matched in peak3project's fork
// (github.com/peak3project/ssx3).

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_start);
#ifdef SKIP_ASM
int xorIface_start(void* heap) {
    if (xorIface_cipherState != kCIPHER_STOPPED) return kCIPHER_STARTED;
    xorIface_cipherState = kCIPHER_NOKEY;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_stop);
#ifdef SKIP_ASM
int xorIface_stop(void) {
    xorIface_keyStart = 0;
    xorIface_keyEnd = 0;
    xorIface_keyCursor = 0;
    xorIface_cipherState = kCIPHER_STOPPED;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_isStarted);
#ifdef SKIP_ASM
int xorIface_isStarted(void) {
    return xorIface_cipherState != kCIPHER_STOPPED;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_setKey);
#ifdef SKIP_ASM
int xorIface_setKey(char* key, int keyLen) {
    if (key == 0 || keyLen == 0) return kCIPHER_BADARGUMENT;
    if (xorIface_cipherState == kCIPHER_STOPPED) return kCIPHER_STOPPED;
    xorIface_keyStart = key;
    xorIface_keyEnd = key + keyLen - 1;
    xorIface_keyCursor = key;
    xorIface_cipherState = kCIPHER_READY;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_encrypt);
#ifdef SKIP_ASM
int xorIface_encrypt(char* data, unsigned int size) {
    unsigned int i;

    if (data == 0 || size == 0) return kCIPHER_BADARGUMENT;
    if (xorIface_cipherState != kCIPHER_READY && xorIface_cipherState != kCIPHER_ENCRYPTING) {
        return xorIface_cipherState;
    }
    for (i = 0; i < size; i++) {
        data[i] ^= *xorIface_keyCursor;
        if (xorIface_keyCursor == xorIface_keyEnd) {
            xorIface_keyCursor = xorIface_keyStart;
        } else {
            xorIface_keyCursor = xorIface_keyCursor + 1;
        }
    }
    xorIface_cipherState = kCIPHER_ENCRYPTING;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_decrypt);
#ifdef SKIP_ASM
int xorIface_decrypt(char* data, unsigned int size) {
    unsigned int i;

    if (data == 0 || size == 0) return kCIPHER_BADARGUMENT;
    if (xorIface_cipherState != kCIPHER_READY && xorIface_cipherState != kCIPHER_DECRYPTING) {
        return xorIface_cipherState;
    }
    for (i = 0; i < size; i++) {
        data[i] ^= *xorIface_keyCursor;
        if (xorIface_keyCursor == xorIface_keyEnd) {
            xorIface_keyCursor = xorIface_keyStart;
        } else {
            xorIface_keyCursor = xorIface_keyCursor + 1;
        }
    }
    xorIface_cipherState = kCIPHER_DECRYPTING;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_rewind);
#ifdef SKIP_ASM
int xorIface_rewind(void) {
    if (xorIface_cipherState == kCIPHER_READY || xorIface_cipherState == kCIPHER_ENCRYPTING ||
        xorIface_cipherState == kCIPHER_DECRYPTING) {
        xorIface_cipherState = kCIPHER_READY;
        xorIface_keyCursor = xorIface_keyStart;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_get);
#ifdef SKIP_ASM
sCipherIface* xorIface_get(void) {
    return &xorIface_funcTable;
}
#endif
