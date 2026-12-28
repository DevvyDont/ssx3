#ifndef DIRTYSOCK_DIRTYMEM_H
#define DIRTYSOCK_DIRTYMEM_H

// What the game gives DirtySock for its memory: the "Lobby" heap (online/lobbyman.cpp).

#ifdef __cplusplus
extern "C" {
#endif
void* lobbyman_alloc(unsigned int size);
void lobbyman_free(void* block);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_DIRTYMEM_H
