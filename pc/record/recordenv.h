// pc/record/recordenv.h: the C library calls of the input recorder (round N0d). inputrecord.cpp includes the game's
// headers, whose typedefs (common.h's ulong, int64_t) clash with <stdlib.h>'s, so these live in recordenv.c. Host
// build only.
#ifndef PC_RECORD_RECORDENV_H
#define PC_RECORD_RECORDENV_H
#ifdef __cplusplus
extern "C" {
#endif
/** @return 1 when the pads are driven by a script (SSX3_PAD_SCRIPT set, notes/port/INPUT.md), else 0 */
int PcRecordScriptedInput(void);
/** Runs @p fn when the process exits through exit() (closing the window, the console's "exit", SIGTERM). */
void PcRecordAtExit(void (*fn)(void));
#ifdef __cplusplus
}
#endif
#endif /* PC_RECORD_RECORDENV_H */
