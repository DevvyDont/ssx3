// Host platform layer, Windows development builds only: starting a child process inside a job (round DF;
// docs/port/WIN32.md, "Child processes"; the DLSS helper's). Never compiled by the PS2 build; on Linux and in a
// Windows release (round AV2: SSX3_RELEASE_BUILD, no child processes) the header declares nothing.
#ifndef HOST_PLAT_WINCHILD_H
#define HOST_PLAT_WINCHILD_H

#if defined(_WIN32) && !defined(SSX3_RELEASE_BUILD)
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * CreateProcessW(@p exe, @p cmd, ...) for a child of the game: the child is created in @p job (0: none) and runs in
 * it from its first instruction (PROC_THREAD_ATTRIBUTE_JOB_LIST, Windows 10 and later), never suspended; only the
 * @p ninherit handles of @p inherit (0: none) are inherited (PROC_THREAD_ATTRIBUTE_HANDLE_LIST). @p flags: the
 * creation flags (EXTENDED_STARTUPINFO_PRESENT is added); @p env: the environment block (0: the game's); @p si: the
 * caller's STARTUPINFOW (std handles, flags; cb is set here). A system that refuses the job at creation fails the
 * call: start again with @p job 0 when the child may run outside it.
 * @return CreateProcessW's result (@p pi filled; GetLastError on 0)
 */
int PlatWinStartChild(const wchar_t* exe, wchar_t* cmd, DWORD flags, void* env, const STARTUPINFOW* si, HANDLE job,
                      const HANDLE* inherit, int ninherit, PROCESS_INFORMATION* pi);

#ifdef __cplusplus
}
#endif
#endif

#endif
