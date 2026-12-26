#ifndef EALIB_EEDMA_H
#define EALIB_EEDMA_H

// The EE's DMA channels to and from the scratchpad, as the sound library drives them (names: Sony's eeregs.h).

#define D8_CHCR ((volatile int *)0x1000D000)    // channel 8: from the scratchpad
#define D8_MADR ((volatile int *)0x1000D010)
#define D8_QWC ((volatile int *)0x1000D020)
#define D8_SADR ((volatile int *)0x1000D080)
#define D9_CHCR ((volatile int *)0x1000D400)    // channel 9: to the scratchpad
#define D9_MADR ((volatile int *)0x1000D410)
#define D9_QWC ((volatile int *)0x1000D420)
#define D9_TADR ((volatile int *)0x1000D430)
#define D9_SADR ((volatile int *)0x1000D480)

#define CHCR_STR 0x100                          // starts a transfer; set while it runs

enum { kSCRATCHDMA_WAIT = 0x10000 };            // flag of the copy functions: return when it is over

#endif /* EALIB_EEDMA_H */
