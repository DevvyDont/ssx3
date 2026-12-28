#ifndef DIRTYSOCK_LOBBYCRYPT_H
#define DIRTYSOCK_LOBBYCRYPT_H

// DirtySock's stream cipher, for the password a login sends: a table of all bytes that a CRC keeps shuffling.

#include "layout.h"

#ifndef __cplusplus
typedef struct sCipherState sCipherState;
#endif

struct sCipherState {
    unsigned char perm[256];        // 0x000
    unsigned char index;            // 0x100
    unsigned int crc;               // 0x104
};

CHECK_SIZE(sCipherState, 0x108);

#ifdef __cplusplus
extern "C" {
#endif
extern unsigned int LobbyCrypt_crcTable[];
extern int LobbyCrypt_sharedStateKeyedFlag;
extern struct sCipherState LobbyCrypt_sharedState;  // where the padding of short texts comes from

// keyLen below 0: a text. rounds below 0: stir the key into the state as it is, without starting over.
void LobbyCrypt_setKey(struct sCipherState* cipher, const void* key, int keyLen, int rounds);
void LobbyCrypt_apply(struct sCipherState* cipher, unsigned char* data, int len);
int LobbyCrypt_encodeText(char* out, int size, const char* text, const void* key, int keyLen, int rounds);
int LobbyCrypt_decodeText(char* out, int size, const char* text, const void* key, int keyLen, int rounds);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_LOBBYCRYPT_H
