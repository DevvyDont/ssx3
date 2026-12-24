#ifndef SCE_LIBGRAPH_H
#define SCE_LIBGRAPH_H

// Sony's SDK: the libgraph functions the game calls.

#ifdef __cplusplus
extern "C" {
#endif
int sceGsSyncPath(int mode, unsigned short timeout);
void sceGsResetGraph(short mode, short interlace, short videoMode, short frameMode);
#ifdef __cplusplus
}
#endif

#endif // SCE_LIBGRAPH_H
