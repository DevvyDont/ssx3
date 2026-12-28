#ifndef DIRTYSOCK_LOBBYMD5_H
#define DIRTYSOCK_LOBBYMD5_H

// DirtySock's MD5.

#ifndef __cplusplus
typedef struct Md5Ctx Md5Ctx;
#endif

struct Md5Ctx {
    unsigned int count;             // the bytes hashed so far
    unsigned int state[4];
    unsigned char buf[64];
};

#ifdef __cplusplus
extern "C" {
#endif
extern char* LobbyMd5_hexDigits;

void LobbyMd5_transform(struct Md5Ctx* ctx);
void LobbyMd5_init(struct Md5Ctx* ctx);
void LobbyMd5_update(struct Md5Ctx* ctx, const void* data, int len);    // len below 0: a text
void LobbyMd5_final(struct Md5Ctx* ctx, unsigned char* digest, int size); // size 16: the bytes, above 32: hex digits
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_LOBBYMD5_H
