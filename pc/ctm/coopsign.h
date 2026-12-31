// pc/ctm/coopsign.h: the sign that the partner runs a Big Challenge (round COSCREEN; docs/online/CTM3_TECH.md 11). Host
// build only. Presentation only: nothing here reads back into the simulation.
#ifndef PC_CTM_COOPSIGN_H
#define PC_CTM_COOPSIGN_H

struct cOVStateHUD1P;

/** A frame of it on rider @p view's screen, between PcNetCardBegin and PcNetCardEnd; @p show 0: kept up to date only. */
void PcCtmSignFrame(cOVStateHUD1P* h, int view, int show);
/** @return its bottom in the 640 x 480 layout while it stands, else 0 */
float PcCtmSignBottom(void);
/** Forgets it (a segment's load). */
void PcCtmSignReset(void);

#endif // PC_CTM_COOPSIGN_H
