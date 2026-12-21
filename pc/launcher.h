// pc/launcher.h: round L1B (fork issue #89; notes/launcher/DESIGN.md 5.1, 5.2, 5.4): what the game knows of the SSX3+
// launcher. Host build only.
//
// - The game's mutex, `Local\SSX3.Game` (Windows; per Windows session), made at boot and held for the process's life,
//   except in the thumbnails' run: the launcher sees a game started by hand and converts or updates nothing while it
//   runs ("SSX 3 is already running").
// - SSX3_LAUNCHER=<the launcher's version> when the launcher started the game: "Update needed" (the online service's
//   426) then offers to close the game for the update, which ends it with kPcLauncherExitUpdate; started by hand, the
//   same popup opens the website's download page.
// - Round AV3 (docs/port/ANTIVIRUS.md 8, docs/online/HUB.md 16.6): the online sign-in is the launcher's. It keeps the
//   refresh token, does every renewal, and hands this game what it needs over a private channel: two anonymous pipes
//   it creates for the game, their inheritable handles (Linux: descriptors) named by SSX3_LAUNCHER_PIPE=READ,WRITE
//   (numbers only, never a token: the session travels in the pipes and lives in this game's memory). One line each
//   way per request, the game asking:
//     hello 1                 -> hello 1 signed-in|signed-out SERVICE   (SERVICE: the hub, as the game writes it)
//     renew | renew boot      -> reply STATUS JSON   (the hub's POST /v1/auth/refresh answer without "refresh"; boot:
//                                                     the game's first sign-in; STATUS 0: the hub unreached)
//     logout                  -> reply STATUS {}     (the launcher signs out: the hub revokes, the token forgotten)
//     forget                  -> reply 200 {}        (the hub revoked this sign-in: the launcher forgets it)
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

/** Round AV3: the most a channel line holds (the renewal's answer with its objects), with the newline. */
enum { kPcLauncherLineMax = 65536 };
/**
 * Round AV3: the launcher's sign-in channel, opened at the first call (SSX3_LAUNCHER_PIPE; the variable is cleared
 * then), with its hello. @return 1 when the launcher answered: the hub it signs in to in @p service (@p cap bytes),
 * and in @p signedIn whether it holds a sign-in; 0 when there is no channel (the game started without the launcher,
 * or an older one) or it broke
 */
int PcLauncherSignIn(char* service, int cap, int* signedIn);
/**
 * Round AV3: one request on the channel (@p line, without the newline) and its answer "reply STATUS BODY". @return
 * STATUS (the hub's HTTP status) with BODY in @p body (@p cap bytes; may be 0), or -1 when the channel is gone or the
 * launcher did not answer in @p timeoutMs (the channel is then closed for good). One request at a time (a lock).
 */
int PcLauncherAsk(const char* line, char* body, int cap, int timeoutMs);

#ifdef __cplusplus
}
#endif
#endif /* PC_LAUNCHER_H */
