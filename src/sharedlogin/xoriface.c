#include "common.h"
#include "seg/dirtynet.h"

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_start);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Starts the XOR cipher interface (slot 0 of xorIface_funcTable): moves it from stopped (state 4) to started without a key (6).
 *
 * @return 0, or 3 when it is not stopped
 */
int xorIface_start(void) {
    if (xorIface_cipherState != 4) return 3;
    xorIface_cipherState = 6;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_stop);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* XOR key window (xorIface_setKey): xorIface_keyStart .. xorIface_keyEnd is the key, xorIface_keyCursor the next key byte, xorIface_cipherState
   the cipher state (4 = idle). */

/**
 * Stops the XOR cipher interface (slot 1): forgets the key and returns to state 4.
 *
 * @return 0
 */
int xorIface_stop(void) {
    xorIface_keyStart = 0;
    xorIface_keyEnd = 0;
    xorIface_keyCursor = 0;
    xorIface_cipherState = 4;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_isStarted);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns whether the XOR cipher interface is started (state not 4). Slot 2.
 *
 * @return 1 when started
 */
int xorIface_isStarted(void) { return xorIface_cipherState != 4; }
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_setKey);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* XOR key window (xorIface_setKey): xorIface_keyStart .. xorIface_keyEnd is the key, xorIface_keyCursor the next key byte, xorIface_cipherState
   the cipher state (4 = idle). */

/**
 * Sets the XOR cipher key (slot 3): the key runs from @p keyBytes for @p keyLen bytes and the position restarts at its first byte
 * (state 5).
 *
 * @param keyBytes  key bytes (kept by pointer)
 * @param keyLen  key length
 * @return 0; 2 for a 0 argument, 4 when stopped
 */
int xorIface_setKey(unsigned char *keyBytes, int keyLen) {
    if (keyBytes == 0 || keyLen == 0) return 2;
    if (xorIface_cipherState == 4) return 4;
    xorIface_keyStart = keyBytes;
    xorIface_keyEnd = keyBytes + keyLen - 1;
    xorIface_keyCursor = keyBytes;
    xorIface_cipherState = 5;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_encrypt);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* XOR key window (xorIface_setKey): xorIface_keyStart .. xorIface_keyEnd is the key, xorIface_keyCursor the next key byte, xorIface_cipherState
   the cipher state (4 = idle). */

/**
 * Encrypts @p n bytes in place (slot 4): XORs each with the next key byte, wrapping to the key's start, and continues
 * from the key position the previous call left (state 7).
 *
 * @param buf  the data
 * @param n  byte count
 * @return 0; 2 for a 0 argument, or the current state when it is neither keyed (5) nor encrypting (7)
 */
int xorIface_encrypt(unsigned char *buf, unsigned n) {
    unsigned i;
    if (buf == 0 || n == 0) return 2;
    if (xorIface_cipherState != 5 && xorIface_cipherState != 7) return xorIface_cipherState;
    for (i = 0; i < n; i++) {
        buf[i] ^= *xorIface_keyCursor;
        if (xorIface_keyCursor == xorIface_keyEnd) xorIface_keyCursor = xorIface_keyStart;
        else xorIface_keyCursor = xorIface_keyCursor + 1;
    }
    xorIface_cipherState = 7;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_decrypt);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* XOR key window (xorIface_setKey): xorIface_keyStart .. xorIface_keyEnd is the key, xorIface_keyCursor the next key byte, xorIface_cipherState
   the cipher state (4 = idle). */

/**
 * Decrypts @p n bytes in place (slot 5): the same XOR as xorIface_encrypt, allowed when keyed (5) or decrypting (8), and
 * leaves state 8.
 *
 * @param buf  the data
 * @param n  byte count
 * @return 0; 2 for a 0 argument, or the current state when it is neither 5 nor 8
 */
int xorIface_decrypt(unsigned char *buf, unsigned n) {
    unsigned i;
    if (buf == 0 || n == 0) return 2;
    if (xorIface_cipherState != 5 && xorIface_cipherState != 8) return xorIface_cipherState;
    for (i = 0; i < n; i++) {
        buf[i] ^= *xorIface_keyCursor;
        if (xorIface_keyCursor == xorIface_keyEnd) xorIface_keyCursor = xorIface_keyStart;
        else xorIface_keyCursor = xorIface_keyCursor + 1;
    }
    xorIface_cipherState = 8;
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_rewind);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* XOR key window (xorIface_setKey): xorIface_keyStart .. xorIface_keyEnd is the key, xorIface_keyCursor the next key byte, xorIface_cipherState
   the cipher state (4 = idle). */

/**
 * Rewinds the XOR cipher to the key's first byte and back to state 5 (slot 6); does nothing unless a key is set.
 *
 * @return 0
 */
int xorIface_rewind(void) {
    if (xorIface_cipherState == 5 || xorIface_cipherState == 7 || xorIface_cipherState == 8) {
        xorIface_cipherState = 5;
        xorIface_keyCursor = xorIface_keyStart;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sharedlogin/xoriface", xorIface_get);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns the XOR cipher interface xorIface_funcTable: start, stop, started, set key, encrypt, decrypt, rewind.
 *
 * @return the interface table
 */
char *xorIface_get(void) { return xorIface_funcTable; }
#endif
