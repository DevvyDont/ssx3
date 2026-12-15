// pc/launcher.h: round L1B (fork issue #89; notes/launcher/DESIGN.md 5.1, 5.2, 5.4): what the game knows of the SSX3+
// launcher. Host build only.
//
// - The game's mutex, `Local\SSX3.Game` (Windows; per Windows session), made at boot and held for the process's life,
//   except in the thumbnails' run: the launcher sees a game started by hand and converts or updates nothing while it
//   runs ("SSX 3 is already running").
// - SSX3_LAUNCHER=<the launcher's version> when the launcher started the game: "Update needed" (the online service's
//   426) then offers to close the game for the update, which ends it with kPcLauncherExitUpdate; started by hand, the
//   same popup opens the website's download page.
#ifndef PC_LAUNCHER_H
#define PC_LAUNCHER_H
#ifdef __cplusplus
extern "C" {
#endif

/** The exit code that asks the launcher for an update (DESIGN.md 5.4). */
enum { kPcLauncherExitUpdate = 20 };

/** 1 when the SSX3+ launcher started this game (SSX3_LAUNCHER set). */
int PcLauncherStarted(void);
/** Ends the game for the launcher's update (exit code kPcLauncherExitUpdate); the launcher checks for it next. */
void PcLauncherExitForUpdate(void) __attribute__((noreturn));
/** The website's page @p path ("/get") at the online service's origin, into @p out. @return 1, or 0 when none */
int PcLauncherSitePage(const char* path, char* out, int cap);

#ifdef __cplusplus
}
#endif
#endif /* PC_LAUNCHER_H */
