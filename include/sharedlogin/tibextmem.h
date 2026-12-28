#ifndef SHAREDLOGIN_TIBEXTMEM_H
#define SHAREDLOGIN_TIBEXTMEM_H

// What the game gives the shared login for its memory (online/sharedloginman). heap is the user's own word; the game
// passes 0 and doesn't look at it.

enum { TIBMEM_ALIGN4 = 4, TIBMEM_ALIGN32 = 32 };

#ifdef __cplusplus
extern "C" {
#endif
void* TibExtMemAlloc(void* heap, int size, int align);
void TibExtMemFree(void* heap, void* block, int size, int align);
#ifdef __cplusplus
}
#endif

#endif // SHAREDLOGIN_TIBEXTMEM_H
