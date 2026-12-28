#include "common.h"
#include "dirtysock/lobbycrypt.h"

// DirtySock's stream cipher (dirtysock/lobbycrypt.h). These functions were matched in peak3project's fork
// (github.com/peak3project/ssx3).

#define CRC_STEP(crc, byte) (((crc) >> 8) ^ LobbyCrypt_crcTable[((crc) & 0xFF) ^ (byte)])

// The cipher moves characters round among these: 0x20 up to 0x7F, which stands for the end of the text.
#define CHAR_FIRST 0x20
#define CHAR_COUNT 0x60
#define CHAR_END 0x7F

//100%
INCLUDE_ASM("dirtysock/lobbycrypt", LobbyCrypt_setKey);
#ifdef SKIP_ASM
void LobbyCrypt_setKey(sCipherState* cipher, const void* key, int keyLen, int rounds) {
    const unsigned char* keyBytes = key;
    int i;
    int steps;
    unsigned int crc;

    if (LobbyCrypt_sharedStateKeyedFlag == 0) {
        LobbyCrypt_sharedStateKeyedFlag = 1;
        LobbyCrypt_setKey(&LobbyCrypt_sharedState, "hello world", -1, 10);
    }
    i = 255;
    if (rounds < 0) {
        rounds = -rounds;
    } else {
        unsigned char* slot = &cipher->perm[255];
        for (; i >= 0; i--) *slot-- = i;
        cipher->index = 0;
        cipher->crc = 0;
    }
    if (keyLen < 0) {
        keyLen = 0;
        while (keyBytes[keyLen] != 0) keyLen++;
    }
    if (keyLen > 0) {
        crc = 0;
        i = 0;
        steps = rounds * 256;
        if (steps > 0) {
            do {
                unsigned char* slot;
                unsigned char* other;
                unsigned char byte;
                int k = i % keyLen;

                slot = &cipher->perm[i & 0xFF];
                byte = *slot;
                i++;
                crc = CRC_STEP(crc, keyBytes[k]);
                crc = CRC_STEP(crc, byte);
                other = &cipher->perm[crc & 0xFF];
                *slot = *other;
                *other = byte;
            } while (i < steps);
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbycrypt", LobbyCrypt_apply);
#ifdef SKIP_ASM
void LobbyCrypt_apply(sCipherState* cipher, unsigned char* data, int len) {
    unsigned char i = cipher->index;
    unsigned int crc = cipher->crc;

    for (; len > 0; len--) {
        unsigned char atIndex, atCrc;

        crc = CRC_STEP(crc, cipher->perm[i++]);
        atIndex = cipher->perm[i];
        atCrc = cipher->perm[crc & 0xFF];
        cipher->perm[i] = atCrc;
        cipher->perm[crc & 0xFF] = atIndex;
        *data++ ^= cipher->perm[(unsigned char)(atIndex - atCrc)];
    }
    cipher->index = i;
    cipher->crc = crc;
}
#endif

//100%
INCLUDE_ASM("dirtysock/lobbycrypt", LobbyCrypt_encodeText);
#ifdef SKIP_ASM
// Fills all of out with characters that can be printed, so that the length doesn't show: noise follows the text.
int LobbyCrypt_encodeText(char* out, int size, const char* text, const void* key, int keyLen, int rounds) {
    sCipherState cipher;
    const unsigned char* src = (const unsigned char*)text;
    unsigned char ch;
    unsigned char k;

    k = 0;
    LobbyCrypt_setKey(&cipher, key, keyLen, rounds);
    LobbyCrypt_setKey(&LobbyCrypt_sharedState, key, keyLen, -rounds);
    LobbyCrypt_setKey(&LobbyCrypt_sharedState, "ru paranoid?", -1, -1);
    for (; size > 1; size--) {
        if (src == 0) {
            LobbyCrypt_apply(&LobbyCrypt_sharedState, &ch, 1);
            ch = (ch & 0x3F) + CHAR_FIRST;
        } else {
            ch = *src;
            src++;
            if (ch == 0) src = 0;
        }
        if ((unsigned int)(ch - CHAR_FIRST) > CHAR_COUNT - 2) ch = CHAR_END;
        LobbyCrypt_apply(&cipher, &k, 1);
        *out = (ch + CHAR_COUNT - CHAR_FIRST + (int)(k % CHAR_COUNT)) % CHAR_COUNT + CHAR_FIRST;
        out++;
    }
    if (size > 0) *out = 0;
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("dirtysock/lobbycrypt", LobbyCrypt_decodeText);
#ifdef SKIP_ASM
int LobbyCrypt_decodeText(char* out, int size, const char* text, const void* key, int keyLen, int rounds) {
    sCipherState cipher;
    const unsigned char* src = (const unsigned char*)text;
    unsigned char k;
    int i;
    int ch;
    int code;
    unsigned int shift;

    k = 0;
    LobbyCrypt_setKey(&cipher, key, keyLen, rounds);
    i = 0;
    while (i < size - 1) {
        code = src[i];
        i++;
        if (code == 0) break;
        LobbyCrypt_apply(&cipher, &k, 1);
        shift = k % CHAR_COUNT - (CHAR_COUNT - CHAR_FIRST);
        ch = (int)(code - shift) % CHAR_COUNT + CHAR_FIRST;
        *out = ch;
        if ((char)ch == CHAR_END) break;
        out++;
    }
    if (i < size) *out = 0;
    return 0;
}
#endif
