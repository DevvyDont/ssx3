#include "common.h"
#include "seg/dirtynet.h"
#include "ealib/lobbyapi.h"

/* The state of the CRC-mixed byte-permutation stream cipher (LobbyCrypt_setKey keys it, LobbyCrypt_apply runs it): [U] both
   read the permutation at +0x0, the index byte at +0x100 and the CRC word at +0x104; [R] the shared state LobbyCrypt_sharedState
   is 0x108 bytes (DirtyNet_lookupDoneService follows it). */
struct sCipherState {
    unsigned char perm[256];            /* 0x000: byte permutation */
    unsigned char index;                /* 0x100: keystream position */
    unsigned crc;                       /* 0x104: CRC-32 of the bytes mixed so far */
};

//100%
INCLUDE_ASM("dirtysock/lobbycrypt", LobbyCrypt_setKey);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* Globals used by several functions. */

extern struct sCipherState LobbyCrypt_sharedState;

extern unsigned char str_hello_world[];
/**
 * Keys a CRC-mixed byte-permutation stream cipher state (0x108 bytes: 256-byte permutation, index byte at +0x100, CRC
 * word at +0x104).
 *
 * On first use it also keys the shared state LobbyCrypt_sharedState with "hello world", 10 rounds. A non-negative @p rounds resets
 * the state to the identity permutation with index and CRC 0; a negative one keeps the current state and uses -@p
 * rounds. Then, for rounds * 256 steps, it mixes the next key byte and the current permutation byte into a CRC-32
 * (table LobbyCrypt_crcTable) and swaps the current slot with the slot the CRC's low byte names. A negative @p klen means
 * @p key is NUL-terminated; an empty key leaves the permutation as it is.
 *
 * @param cipherState  the cipher state
 * @param key  key bytes
 * @param klen  key length, or negative for a C string
 * @param rounds  number of 256-step passes; negative continues without resetting
 */
void LobbyCrypt_setKey(struct sCipherState *cipherState, unsigned char *key, int klen, int rounds) {
    int i;
    int lim;
    unsigned crc;

    if (LobbyCrypt_sharedStateKeyedFlag == 0) {
        LobbyCrypt_sharedStateKeyedFlag = 1;
        LobbyCrypt_setKey(&LobbyCrypt_sharedState, str_hello_world, -1, 10);
    }
    i = 0xFF;
    if (rounds < 0) {
        rounds = -rounds;
    } else {
        unsigned char *permSlot = &cipherState->perm[0xFF];
        for (; i >= 0; i--) *permSlot-- = i;
        cipherState->index = 0;
        cipherState->crc = 0;
    }
    if (klen < 0) {
        klen = 0;
        while (key[klen] != 0) klen++;
    }
    if (klen > 0) {
        crc = 0;
        i = 0;
        lim = rounds << 8;
        if (lim > 0) {
            do {
                unsigned char *permSlot;
                unsigned char *swapSlot;
                unsigned char swapByte;
                int keyIndex = i % klen;
                permSlot = &cipherState->perm[i & 0xFF];
                swapByte = *permSlot;
                i++;
                crc = (crc >> 8) ^ LobbyCrypt_crcTable[(crc & 0xFF) ^ key[keyIndex]];
                crc = (crc >> 8) ^ LobbyCrypt_crcTable[(crc & 0xFF) ^ swapByte];
                swapSlot = &cipherState->perm[crc & 0xFF];
                *permSlot = *swapSlot;
                *swapSlot = swapByte;
            } while (i < lim);
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbycrypt", LobbyCrypt_apply);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* Globals used by several functions. */

/**
 * XORs @p n bytes of a buffer with the keystream of the cipher state keyed by LobbyCrypt_setKey.
 *
 * Per byte: advances the index (+0x100), folds the permutation byte there into the CRC word (+0x104) with the CRC-32
 * table LobbyCrypt_crcTable, swaps the permutation bytes at the index and at the CRC's low byte, and XORs the buffer byte with
 * the permutation byte at the difference of the two swapped values. Saves the index and CRC back.
 *
 * @param cipherState  the cipher state
 * @param buf  bytes to encrypt or decrypt in place
 * @param n  byte count
 */
void LobbyCrypt_apply(struct sCipherState *cipherState, unsigned char *buf, int n) {
    unsigned char i = cipherState->index;
    unsigned j = cipherState->crc;
    for (; n > 0; n--) {
        unsigned char valueAtIndex, valueAtCrc;
        j = (j >> 8) ^ LobbyCrypt_crcTable[(j & 0xFF) ^ cipherState->perm[i++]];
        valueAtIndex = cipherState->perm[i];
        valueAtCrc = cipherState->perm[j & 0xFF];
        cipherState->perm[i] = valueAtCrc;
        cipherState->perm[j & 0xFF] = valueAtIndex;
        *buf++ ^= cipherState->perm[(unsigned char)(valueAtIndex - valueAtCrc)];
    }
    cipherState->index = i;
    cipherState->crc = j;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbycrypt", LobbyCrypt_encodeText);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern unsigned char str_ru_paranoid[];
/**
 * Encrypts a text into a fixed-length printable string (the inverse of LobbyCrypt_decodeText).
 *
 * Keys a local cipher state with the key (LobbyCrypt_setKey), and also stirs the key and "ru paranoid?" into the shared
 * state LobbyCrypt_sharedState. Writes @p n - 1 characters and a NUL: each input character (anything outside 0x20..0x7E becomes
 * 0x7F, which also marks the end of the input) is shifted by a keystream byte mod 96 into the range 0x20..0x7F; after
 * the input's NUL the rest is random padding drawn from the shared state, so the output length does not reveal the
 * text's. LobbyApi_sendCommand uses it to send the PASS field as "~" + this encoding under the 16-byte session key.
 *
 * @param out  output buffer
 * @param n  output buffer size
 * @param in  text to encrypt (may equal @p out)
 * @param cipherKey  key bytes
 * @param cipherKeyLen  key length, or negative for a C string
 * @param cipherRounds  key rounds
 * @return 0
 */
int LobbyCrypt_encodeText(char *out, int n, unsigned char *in, unsigned char *cipherKey, int cipherKeyLen, int cipherRounds) {
    struct sCipherState ctx;
    unsigned char ch;
    unsigned char k;
    k = 0;
    LobbyCrypt_setKey(&ctx, cipherKey, cipherKeyLen, cipherRounds);
    LobbyCrypt_setKey(&LobbyCrypt_sharedState, cipherKey, cipherKeyLen, -cipherRounds);
    LobbyCrypt_setKey(&LobbyCrypt_sharedState, str_ru_paranoid, -1, -1);
    for (; n > 1; n--) {
        if (in == 0) {
            LobbyCrypt_apply(&LobbyCrypt_sharedState, &ch, 1);
            ch = (ch & 0x3F) + 0x20;
        } else {
            ch = *in;
            in++;
            if (ch == 0) in = 0;
        }
        if ((unsigned)(ch - 0x20) > 94) ch = 0x7F;
        LobbyCrypt_apply(&ctx, &k, 1);
        *out = (ch + 0x40 + (int)(k % 0x60U)) % 0x60 + 0x20;
        out++;
    }
    if (n > 0) *out = 0;
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/lobbycrypt", LobbyCrypt_decodeText);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void f33B0(void *, int, int, int) __asm__("LobbyCrypt_setKey");
/**
 * Decrypts a string made by LobbyCrypt_encodeText.
 *
 * Keys a local cipher state (LobbyCrypt_setKey) and shifts each input character back by a keystream byte mod 96, stopping
 * at the input's NUL, at a decoded 0x7F (the end marker) or after @p n - 1 characters, then NUL-terminates. Nothing in
 * retail calls it.
 *
 * @param out  output buffer
 * @param n  output buffer size
 * @param in  encrypted text
 * @param key  key bytes
 * @param keyLen  key length, or negative for a C string
 * @param rounds  key rounds
 * @return 0
 */
int LobbyCrypt_decodeText(char *out, int n, unsigned char *in, int key, int keyLen, int rounds) {
    unsigned char ctx[272];
    unsigned char k;
    int i;
    int ch;
    int cur;
    unsigned shift;
    k = 0;
    f33B0(ctx, key, keyLen, rounds);
    i = 0;
    while (i < n - 1) {
        cur = in[i];
        i++;
        if (cur == 0) break;
        LobbyCrypt_apply(ctx, &k, 1);
        shift = k % 96U - 0x40;
        ch = (int)(cur - shift) % 96 + 0x20;
        *out = ch;
        if ((char)ch == 0x7F) break;
        out++;
    }
    if (i < n) *out = 0;
    return 0;
}
#endif
