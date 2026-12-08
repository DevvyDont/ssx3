// Host platform layer: the boot log (stderr). Never compiled by the PS2 build.
#ifndef HOST_PLAT_HOSTLOG_H
#define HOST_PLAT_HOSTLOG_H

#ifdef __cplusplus
extern "C" {
#endif

/** Prints "[module] message\n" to stderr (printf format), unless SSX3_HOST_QUIET is set in the environment. */
void HostLog(const char* module, const char* fmt, ...) __attribute__((format(printf, 2, 3)));

/** Prints "[module] FATAL: message", then aborts: a platform piece reached a case it does not implement yet. */
void HostFatal(const char* module, const char* fmt, ...) __attribute__((format(printf, 2, 3), noreturn));

/**
 * The build's id (tools/pc/host_build.py's SSX3_BUILD_REV; round VS, tools/pc/VERSION): the version and the fork
 * commit as SemVer, 0.2.0-alpha+579dd0a6 for a release (tools/pc/release.sh), 0.2.0-alpha.dev+2fd4882f[.local] for
 * any other build (.local: its host/, pc/ or VERSION were not the commit's); "unknown" outside host_build. The online
 * hub and the race server accept only their own id. Logged first at start-up ("[build] ..."), in the Windows crash
 * report (round C2) and shown on screen (gfx/versionlabel).
 */
const char* HostBuildRev(void);

/** The fork commit alone: 8 hex digits, plus "+local" as for the id (SSX3_BUILD_COMMIT); at most 14 characters. */
const char* HostBuildCommit(void);

/**
 * The build's id as people read it (round VS): "ALPHA 0.2.0 (579dd0a6)" for a release, "ALPHA 0.2.0 dev
 * (2fd4882f+local)" for any other build; the on-screen label's text.
 */
const char* HostBuildLabel(void);
/**
 * Round VS: the first line of every log, once: "[build] ALPHA 0.2.0 dev (2fd4882f+local), build id ...", for telling
 * testers' logs apart and symbolizing a crash report with that build's executable. HostLog calls it before its first
 * line, a constructor at start-up, and the few start-up lines printed without HostLog ([clock]) call it first.
 */
void HostLogBuild(void);

/**
 * Formats build id @p id as HostBuildLabel does into @p out (@p size bytes): MAJOR.MINOR.PATCH[-TAG][.dev]+COMMIT
 * [.local] -> "TAG MAJOR.MINOR.PATCH[ dev] (COMMIT[+local])"; any other id (alpha 1's a1-579dd0a6-713e6c8d, "unknown")
 * as it is. @return @p out
 */
char* HostBuildLabelOf(const char* id, char* out, int size);

/**
 * The hit-array guard (round C2; declared for the game in include/intersect/worldinttypes.h): a world-intersection hit
 * writer reached its caller's capacity and stopped there, where the PS2 writes past the array. Logs "[guard] ..." the
 * first time per writer.
 */
void HostHitArrayFull(const char* writer, int cap);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_HOSTLOG_H */
