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
 * The build's name: the fork commit it was built from (tools/port/host_build.py's SSX3_BUILD_REV: 8 hex digits, as
 * play.sh names the .exe, plus "+local" when its host/ or pc/ were not that commit's), "unknown" outside host_build.
 * Logged at start-up ("[build] fork ...") and in the Windows crash report (round C2).
 */
const char* HostBuildRev(void);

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
