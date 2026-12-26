#ifndef EALIB_SMIXFX_H
#define EALIB_SMIXFX_H

// The software mixer's effect: a graph of filters built from a description in the game's data (names ours, from use).

#include "ealib/sfilter.h"

#ifndef __cplusplus
typedef struct SNDFXDESC SNDFXDESC;
typedef struct SNDFXSEND SNDFXSEND;
#endif

// A node's kind; [U] SNDMIXI_buildFxGraph creates each.
enum eSndFxNode {
    kSNDFXNODE_SOURCE = 0, kSNDFXNODE_LOWPASS = 1, kSNDFXNODE_LOWPASSFIR = 2, kSNDFXNODE_HIGHPASSFIR = 3,
    kSNDFXNODE_BANDPASSFIR = 4, kSNDFXNODE_RESONATOR = 5, kSNDFXNODE_AMPLIFIER = 6, kSNDFXNODE_ECHO = 7,
    kSNDFXNODE_MIXER = 8, kSNDFXNODE_SPLITTER = 9
};

// The description's head. Its numbers are big-endian (SNDI_getb). There is a graph for each number of channels: first
// its nodes, whose length depends on their kind, then its links of 12 bytes (from, to, their outlet and inlet).
struct SNDFXDESC {
    unsigned char id[2];                // 0x00
    unsigned char version;              // 0x02
    unsigned char unk_3;                // 0x03
    int unk_4;                          // 0x04
    int numnodes[6];                    // 0x08
    int numlinks[6];                    // 0x20
};

CHECK_SIZE(SNDFXDESC, 0x38);

// What the voices send to the effect.
struct SNDFXSEND {
    float samples[0x600];               // 0x0000
    int idle;                           // 0x1800 the slices since something was sent
};

extern struct SNDFXDESC SNDMIXI_fxDesc;
extern struct SNDFXDESC* SNDMIXI_fxDescPtr;
extern struct SNDFXSEND MIX_fxSendBuffer;
extern struct SFILTERNODE** SNDMIXI_fxNodeTable;
extern struct SFILTERNODE** SNDMIXI_fxOutputSlots;      // [1..6]: the node that feeds an output
extern int SNDMIXI_fxNodeCount;
extern int SNDMIXI_fxGraphChannels;
extern int SNDMIXI_fxGraphBuilt;
extern int SNDMIXI_fxNodeSizes[];                       // by kind: the filter's state, the node's record
extern int SNDMIXI_fxNodeRecordSizes[];
extern signed char SNDMIXI_fxRouteTable[][6][6][6];     // [channels][outputs][output]: which others get it too, or -1

void SNDMIXI_buildFxGraph(int outputrate, unsigned char* data);
void SNDMIXI_destroyFxGraph(void);

#endif /* EALIB_SMIXFX_H */
