// Host platform layer: the log file (round HD, 2026-12-08; the release README, section 10). Never compiled by
// the PS2 build.
//
// Everything the process writes to stderr (HostLog, pc/net's own lines, SDL, a crash's report) still goes where it went
// (the console) and, a line at a time, into a log file: %LOCALAPPDATA%\SSX3\logs\ssx3-<date>-<time>.log on Windows,
// $HOME/.local/state/ssx3/logs on Linux, or SSX3_LOG_DIR; the newest kLogKeep (5) are kept. It is on when stderr is a
// console (a tester's release, a developer's own run) and off when stderr is already a file or a pipe (the test
// scripts, the race server's service, a .bat's redirect); SSX3_LOG_FILE=1 / 0 turns it on / off whatever stderr is.
// stderr becomes a pipe that a thread reads. Each line is scrubbed before it is written: the user's profile folder
// becomes %USERPROFILE% (Linux: $HOME becomes ~) and the disc image's path <disc> (PlatLogScrubAdd), so the file holds
// no Windows user name and no .iso path. The last lines stay in memory, scrubbed, for the crash report
// (PlatLogFileTail).
#ifndef HOST_PLAT_LOGFILE_H
#define HOST_PLAT_LOGFILE_H

#ifdef __cplusplus
extern "C" {
#endif

/** Starts the log file when it is due (above); once; HostLogBuild calls it before the log's first line. */
void PlatLogFileStart(void);

/** The log file's path ("" when there is none), scrubbed. */
const char* PlatLogFilePath(void);

/** From now on @p text (a path, case-insensitive on Windows) is written as @p as in the log file and the tail. */
void PlatLogScrubAdd(const char* text, const char* as);

/** Copies @p in to @p out (@p size bytes, terminated) scrubbed as the log file's lines are. @return the length. */
int PlatLogScrub(const char* in, char* out, int size);

/**
 * The process ends (its exit, a fatal error, a crash's report): stderr goes back to the console alone and this waits,
 * up to half a second, until everything written before has reached the file. Once; inert when the log file is off.
 */
void PlatLogFileDrain(void);

/** The last lines (up to 200, scrubbed, oldest first) into @p out (@p size bytes, terminated). @return the length. */
int PlatLogFileTail(char* out, int size);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_LOGFILE_H */
