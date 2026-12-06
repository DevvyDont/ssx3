// pc/net/sndseam.h: the sound seam of online rollback (pc/net/sndseam.cpp; notes/online/ROLLBACK.md §6). Host build
// only.
#ifndef PC_NET_SNDSEAM_H
#define PC_NET_SNDSEAM_H
#ifdef __cplusplus
extern "C" {
#endif
/** True when the seam is installed (rollback on, SSX3_SNDSEAM not 0). */
int PcSndSeamOn(void);
/** A first-run frame @p frame starts (cGame::update's entry): its sound calls are recorded from here. */
void PcSndSeamFrameBegin(unsigned int frame);
/** cGame::update ended (a first-run frame): its record is closed. */
void PcSndSeamUpdateEnd(void);
/** The re-simulation of frame @p frame starts: its sound calls are matched against the frame's record. */
void PcSndSeamResimBegin(unsigned int frame);
/** The re-simulation of the frame ended: calls its first run made and this one did not are undone (their sounds
 * stopped), and the frame's record becomes this run's. */
void PcSndSeamResimEnd(void);
/**
 * Round N4B: a snapshot of the state at frame @p frame's entry was put back (pc/net/rollback
 * PcRollbackSnapRestore): every sound a race frame from @p frame on started (the abandoned timeline's) is stopped, as a
 * re-simulation's undone calls are, so none plays on with no game object knowing it (round N1J's orphaned loop); the
 * frames re-run start theirs again. @return the sounds stopped
 */
int PcSndSeamForget(unsigned int frame);
/** Round N4B: true when the seam's start log still holds every sound started from frame @p frame on. */
int PcSndSeamCovers(unsigned int frame);
/** One summary line of the seam's counts into @p buf (@p n bytes). */
/**
 * The presentation scope (round R2D): while @p on, the main thread's top-level seam calls run inside the presentation
 * pool and are not recorded with the frame, so a re-simulation neither replays nor undoes them (pc/tracks' sounds,
 * which run on presented ticks only). @return the previous setting, to restore.
 */
int PcSndSeamPresentation(int on);
void PcSndSeamStats(char* buf, int n);
#ifdef __cplusplus
}
#endif
#endif // PC_NET_SNDSEAM_H
