<!-- Published copy of the working note port/ANTIVIRUS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# What antivirus can see in our files, and what changed (round AV, 2026-12-20)

Why: testers' antivirus (most likely Microsoft Defender) still calls the game a trojan after round DF (port/WIN32.md
"Resources, child processes and imports"). The user wants the traits behind it gone rather than a code-signing
certificate (which would put their identity in every file). The detection name and the file are still unknown (the
tester's Protection history entry: launcher/DESIGN.md 6.2 "What to ask the tester"). **No antivirus scan was run and
no file was uploaded or submitted anywhere by this round** (a Defender scan may send samples to Microsoft; only the
user does either).

**Decided (the user, 2026-12-20) and built in round LT:** the token in Windows Credential Manager (section 4,
option B; everyone signs in once) and the launcher as a folder publish (section 5); 1.1.2 refuses the folder release
(its manifest is format 2) and testers reinstall from /get (launcher/DESIGN.md 9.4). Section 6's questions 3 and 4
were decided on 2026-12-21 and built in round AV2 (section 7): a release starts no child process (the launcher alone
runs the thumbnails' run) and is a GUI program. **Round AV3 (2026-12-21, section 8):** the sign-in moved to the
launcher, releases write text-only crash reports, the arena is standard `.bss`, and the launcher explains a
quarantined exe.

Marks: [M] measured on the files (tools: ~/ssx-scratch-backup/av/tools/pe_inv.py, a standard-library PE reader:
headers, sections and their entropy, imports, debug entries, TLS callbacks, resources, the overlay; signers.py: who
signed a file, without verifying), [C] read in the code, [U] unconfirmed (vendors don't publish their models: "why it
may weigh" is the common reading, not a fact), [W] a web page (below).

**The detection (2026-12-21, a tester's Protection history on 0.9.8):** `Trojan:Win32/Wacatac.C!ml` (Severe,
quarantined), the affected item `game\<id>\ssx3.exe` only. The launcher (1.2.0, a folder publish) is **not**
flagged. The `!ml` suffix marks a cloud machine-learning verdict [W 2], so the game exe's traits and its low
prevalence (a new unsigned file on a handful of PCs each release) are what count. The user was given the restore
steps and the false-positive submission (launcher/DESIGN.md 6.2); only the user submits.

**The test PC (2026-12-21, Defender's Operational log, read only: no scan, nothing sent by us) [M]:** the same
0.9.8 exe (sha256 fa1bde81073c322c..., the signed manifest's) flagged as **`Trojan:Win32/Bearfoos.A!ml`** (a
different model from the tester's `Wacatac.C!ml`), Detection Source Real-Time Protection, security intelligence
1.467.97.0. The timeline: definitions 1.467.97.0 installed 12-20 19:43 local; the install written 12-21 01:04 (no
detection); the game started 04:11:02; at 04:13:46 **another program opening the exe** (a peripheral vendor's
agent that matches running games) made Defender scan it: detected; 04:14:12 the running process detected and the
file quarantined. The same bytes were written on that PC on 12-20 by the update test (older definitions) without
a detection. The install has **no Mark of the Web** (the zip was extracted by a tool that doesn't pass it on), so
the browser download's zone wasn't a factor there. The log goes back to July 2026: **no build was ever flagged on
that PC before** (dev builds, 0.9.6 / 0.9.7 exes run from scratch folders). Cloud protection is on with automatic
sample submission. The likeliest reading [U: Microsoft doesn't publish it]: the cloud now holds a verdict on this
exact file, reached after the tester's detection at 00:08 the same night, so any later scan of it on any PC is
flagged; our own builds are unique files it never judged. So the false-positive submission of the release exe
(both detection names) is the direct fix per release; round AV2 lowers the traits a new release is judged on.

**Report-only scans on the test PC (2026-12-21; the user allowed them with automatic sample submission off;
MpCmdRun `-Scan -ScanType 3 -File <WSL path> -DisableRemediation`: nothing quarantined; the files scanned on the
WSL drive so real-time protection never acts; ~/ssx-scratch-backup/avscan/scan.sh) [M]:** of the shipped and the
unstripped exes of 0.8.0, 0.9.0, 0.9.6, 0.9.7 and 0.9.8, **only 0.9.8's shipped exe is detected**
(Bearfoos.A!ml). Its copies with **one byte changed** (the COFF timestamp + 1; one letter of a log message) are
**clean**. So the verdict belongs to that exact file, not to traits the local models weigh: Microsoft's backend
judged the release after testers' PCs sent it (the Windows default is to send samples), and the verdict reached
every PC that night. Local scans can't predict that judgement for a new build (every new file is clean locally
until the backend rules on it); they can tell within the hour when a release has been judged.

## 1. The shipped binaries (0.9.6) [M]

| File | Who built it | Signed | Notes |
|---|---|---|---|
| game\<id>\ssx3.exe | us (llvm-mingw, i686) | no | 7.7 MB; 26 DLLs / 390 imports; CUI subsystem; fixed base 0x100000, no ASLR (relocations present, unused); NX; sections .text .rdata .buildid .data .arena (127 MB, no file bytes) .eh_fram .gcc_exc .tls .rsrc .reloc and `/4` = .gnu_debuglink (a COFF string table after the image: a 512-byte overlay); one TLS callback (winpthreads'); a CodeView entry with an empty PDB path (lld's build id); entropy 6.4; version information, manifest, icon (round DF) |
| game\<id>\SDL3.dll | libsdl.org's 3.4.18 mingw release, byte for byte (fetch_deps.sh's pin) | no | unstripped (27,841 COFF symbols: a 0.9 MB overlay); imports SetWindowsHookExW, GetAsyncKeyState, GetKeyboardState, GetClipboardData (SDL's keyboard grab, input and clipboard: the keylogger set by name) |
| game\<id>\converter\python\ (python.exe, pythonw.exe, python3*.dll, 18 .pyd, libcrypto / libssl / libffi / sqlite3, vcruntime140*) | python.org's embeddable 3.12.10, unchanged | yes: Python Software Foundation (vcruntime: Microsoft) | stays |
| SSX3Plus.exe | us (.NET 11 single-file, trimmed, ReadyToRun) | no | 54 MB: Microsoft's singlefilehost.exe (CoreCLR linked in; its CodeView names singlefilehost.pdb) with our resources, and a **43 MB bundle appended after the image** (the overlay); 20 DLLs / 446 imports, the runtime's: QueueUserAPC, SuspendThread, Get/SetThreadContext, VirtualProtect, FlushInstructionCache, AdjustTokenPrivileges, OpenProcessToken, IsDebuggerPresent, LoadLibraryA / ExW, CreateProcessW, ... ; ASLR, high-entropy VA, DEP, CFG on |
| SDL3.dll (launcher, x86-64) | libsdl.org's 3.4.18, byte for byte | no | as the game's |
| libSkiaSharp.dll, libHarfBuzzSharp.dll, av_libglesv2.dll | NuGet packages, byte for byte | yes: Microsoft | stay |

## 2. ssx3.exe's traits, their callers, and what a release needs [M, C]

| Import or trait | Caller | Release needs it? | Round AV |
|---|---|---|---|
| SuspendThread, ResumeThread, GetThreadContext, SetThreadContext, DuplicateHandle, Get/SetProcessAffinityMask, OutputDebugStringA, CreateEventA, RaiseException, Tls* | winpthreads' thread.o (pthread_cancel's asynchronous cancel moves a thread's EIP; one object with pthread_create, no function sections) [M: llvm-nm of libwinpthread.a] | no: the game never cancels a thread | **gone**: host/plat/winthread.c, the POSIX threads the port uses on Win32's primitives (SRW locks, condition variables, _beginthreadex); no -lpthread |
| OpenProcess | winpthreads' sched.o (sched_* with a pid) | no | **gone** (as above) |
| SetSystemTime | winpthreads' time.o (clock_settime, linked with clock_gettime) | no | **gone** (as above) |
| one TLS callback | winpthreads (its thread-exit cleanup) | no | **gone**: the TLS directory stays (`__thread`), with no callback |
| CreateToolhelp32Snapshot, Thread32First / Next, OpenThread, FlushInstructionCache, VirtualProtect to PAGE_EXECUTE_READWRITE | wincrash.c's profiler (SSX3_PROF) and int3 tracer (SSX3_BREAK / SSX3_PEEK) | no | already out of releases since round DF [M: not in 0.9.6's imports; no PAGE_EXECUTE_* anywhere else in host/ or pc/: C]; the brief's "crash report samples every other thread" is the dev-only profiler: the release's crash report reads only the crashing thread's context |
| CreateFileMappingW, MapViewOfFile, UnmapViewOfFile, DuplicateHandle, CreateEventW | host/gfx/dlssbridge.cpp (the DLSS helper: shared memory, texture handles duplicated into it) | no: releases ship no helper (D6) | **gone from releases**: a release's cDlssBridge is unavailable from the start (the menu's reason unchanged: "ssx3_dlss.exe is missing"); dev builds keep the bridge |
| HeapValidate | framepace.cpp's SSX3_PACE_GUARD=2 heap walks | no | **dev builds only** |
| GetProcAddress("SetProcessInformation") | wincrash.c (the 1 ms timer resolution kept when hidden) | the call yes, the lookup no | **called directly** (Windows 8 and later; the game needs 10). GetProcAddress / GetModuleHandleA / W stay: mingw's CRT, libc++ and libmingwex look up optional APIs; no LoadLibrary anywhere |
| .gnu_debuglink section, the COFF string table and the 512-byte overlay it needs | release.sh's `objcopy --add-gnu-debuglink` | no: crash reports are read with the unstripped exe or ssx3.exe.debug in releases/<id>/symbols (OPS.md (private notes)) | **gone** (release.sh); symbols/ keeps both files |
| MiniDumpWriteDump (dbghelp) | wincrash.c: the minidump of our own process (GetCurrentProcess) at a crash | yes: the crash's every thread and stack, for the user's reading of a tester's crash | **kept**: credential dumpers pair it with OpenProcess on another process; the release no longer imports OpenProcess |
| CryptProtectData, CryptUnprotectData (crypt32) with WinHTTP | pc/hub/hubstore.cpp: the hub's refresh token under DPAPI; pc/hub/hubhttp.cpp | the token's storage: the user decides (section 4) | unchanged |
| CreateProcessW, CreatePipe, SetHandleInformation, TerminateProcess, CreateJobObjectW, SetInformationJobObject, TerminateJobObject, *ProcThreadAttribute* | pc/tracks/packman.cpp + host/plat/winchild.c: the game's own thumbnails' run (the game hidden, CREATE_NO_WINDOW, in a kill-on-close job); TerminateProcess also mingwex's stack-protector failure | no: the launcher runs it (decided 2026-12-21) | unchanged in AV; **gone in AV2** (section 7), TerminateProcess and GetExitCodeProcess with them |
| ShellExecuteW | hubstore.cpp: the sign-in page in the browser | yes | kept |
| K32EnumProcessModules | libunwind (finds each module's .eh_frame for C++ exceptions: i686 mingw unwinds with DWARF) [M: llvm-nm] | yes | kept (its own process) |
| K32GetProcessMemoryInfo, VirtualQuery | pc/net/procmem.c (the online gates' memory line), wincrash.c, hwmap.c | yes (own process) | kept |
| VirtualAlloc, VirtualProtect (RW / RO / NOACCESS only), AddVectoredExceptionHandler, SetUnhandledExceptionFilter, SetErrorMode | the trap layer (hwmap.c), rollset.c's write protection, host/clean's fill of read-only data, mingw's pseudo-relocations; the crash handler | yes: the port's design | kept |
| MoveFileExA / W | savefs.c, inputlog.cpp: atomic replaces | yes | kept |
| GetShortPathNameW | host/clean/discdata.c: a disc path the ANSI code page can't spell | yes (rare) | kept |
| BCryptGenRandom, ws2_32, WinHTTP | pc/net/secure.cpp; the race's UDP; the hub | yes | kept |
| Fixed base without ASLR, the 127 MB `.arena` (raw size 0), .data's 3.4 MB virtual / 0.4 MB raw | the port's memory layout (WIN32.md "Memory layout") | yes | kept. A large section with no file bytes is also UPX's first section's shape; ours is not executable |
| .eh_fram, .gcc_exc (lld's 8-character cuts of .eh_frame and .gcc_except_table), .buildid (lld's CodeView record) | llvm-mingw's i686 C++ (DWARF exceptions) | yes: libunwind finds .eh_fram by name | kept |
| CUI (console) subsystem | the build's default | no (section 3) | kept in AV; **a release is a GUI program in AV2** (section 7); development builds stay console programs |

**Before / after** (release-style: `host_build.py --target win32 --opt 2 --clean --build-id 0.9.6-alpha+dd5017ae
--service https://hub.example.invalid`, stripped as release.sh strips it; "before" is import-for-import 0.9.6's
shipped exe):

| | 0.9.6 (fork dd5017ae) | round AV |
|---|---|---|
| Size | 8,103,424 bytes (with the debuglink) | 8,063,488 bytes |
| Imports | 26 DLLs / 390 | 26 DLLs / 355 (kernel32 121 -> 91) |
| Gone | | OpenProcess, SuspendThread, ResumeThread, GetThreadContext, SetThreadContext, DuplicateHandle, CreateFileMappingW, MapViewOfFile, UnmapViewOfFile, OutputDebugStringA, SetSystemTime, Get/SetProcessAffinityMask, HeapValidate, CreateEventA / W, CreateSemaphoreA, ReleaseSemaphore, ReleaseMutex, Set/ResetEvent, Get/SetThreadPriority, TlsAlloc / GetValue / SetValue, RaiseException, GetSystemTime, FileTimeToSystemTime, SystemTimeToFileTime, GetFileAttributesW, GetProcessHeap; CRT: _setjmp3, longjmp, mbsrtowcs, wcsrchr, _set_errno |
| New | | GetSystemTimePreciseAsFileTime, SetProcessInformation |
| TLS callbacks | 1 | 0 |
| Sections | the ten above and /4 (.gnu_debuglink) | the ten; no COFF string table, no overlay |
| Subsystem, base, ASLR, NX | CUI, 0x100000, off, on | unchanged |

A development build (no --build-id, no --clean) keeps the DLSS bridge, the heap walks, the profiler and the tracer
(and their imports); it uses winthread.c too, so every dev run exercises the new threads.

**Checks [M]:** the default PS2 build byte-identical (elf_check: the plain build's checksum and the hybrid build); the
determinism audit, trap, ODR, fmt, override and pun gates at their baselines; the win32 (-O2 release-style, -O0
development) and Linux builds link. winthread.c's own test (joins, exit values, 8 threads on one mutex, once, the
mutex types and EPERM / EBUSY, timed waits that time out and wake, detached threads, clocks) passes under wine. The
classic race (tools/pc/classic_check.sh's set-up: the debug front end, lockstep, the Snow Jam race ridden by the pad
script) of 0.9.6's exe, round AV's release-style exe and its -O0 development exe, each under wine 9 in WSL: race ticks
0-2999 identical in all three and to tools/.harness/baseline/classic.txt (the Linux host's reference).

## 3. The console subsystem (round AV: the plan; built in round AV2, section 7) [C]

The release exe could be a GUI program (`-Wl,--subsystem,windows`; mingw's CRT still calls main). What depends on the
console today: the log tee (host/plat/logfile.c) duplicates fd 2 and points it at its pipe. Started by the launcher
(Game.cs: no redirection, CREATE_NO_WINDOW) a CUI game gets a hidden console, so fd 2 and `stderr` are valid. A GUI
game started that way has no standard handles: the UCRT marks `stderr` as having no file (-2) at start, and a
`_dup2` onto fd 2 afterwards does not revive the stream [U: UCRT's stdio start-up, to confirm on Windows], so the log
file would stay empty. The thumbnails' run (launcher: stdout and stderr redirected; the game's own run: pipes) would
work as GUI. The change needs logfile.c to give `stderr` a real descriptor first (`freopen("NUL", "w", stderr)`, then
tee `_fileno(stderr)` instead of 2, and the drain's restore), and a Windows test of the launcher's start, both
thumbnails' runs and a crash report. Dev builds stay CUI (play.sh's console).

**Real Windows (2026-12-20, after the round, the coordinator):** the release-style exe of fork 84212d7f (stripped as
release.sh strips it) and 0.9.6's shipped ssx3.exe each ran the classic race on the user's Windows 11 (hidden, the
render thread on, audio null, lockstep): race ticks 0-2999 identical in both and equal to the Linux reference
(`classic_check.sh --compare`), no error line, no crash report. av_win.sh's PowerShell `Start-Process -PassThru` with
redirected output never returned on real Windows (the child inherits PowerShell's output pipe, so the caller waits
for the game's exit); a runner that starts PowerShell in the background and reads the PID from a file worked.

## 4. The refresh token: the options (decided: B, built in round LT)

**As built (round LT, online/HUB.md 16.3):** a generic credential, target `SSX3+ online sign-in <16 hex>` (a hash
of the save folder's path: each save folder its own, so a test's scratch APPDATA never meets the player's), user
name `SSX3+`, CRED_PERSIST_LOCAL_MACHINE. No move: the old file is deleted unread at the first load (reading it
would keep CryptUnprotectData), the player signs in once more. The release-style exe's imports [M LT]: crypt32 gone
(CryptProtectData, CryptUnprotectData), advapi32 CredDeleteW, CredFree, CredReadW, CredWriteW new (26 DLLs, as
before). WinHTTP still loads crypt32.dll itself for an https certificate check (winhttp.dll delay-loads it [M LT]);
the game's own code never loads it. The analysis as written before the decision:

Today: `%APPDATA%\SSX3\pc\online_session.bin` (inside the save folder), the text `service` + `refresh` under DPAPI
(CryptProtectData, the current user's scope, an entropy string in the exe) [C hubstore.cpp]. The hub rotates refresh
tokens (each use spends one), keeps only their SHA-256 in families, revokes a family at sign-out, 30 days' life
[N online/HUB.md]. What DPAPI's user scope protects against: other Windows users, the disk read offline, the file
copied elsewhere (a backup, a shared save folder). Not against a program running as the same user: it can call
CryptUnprotectData itself (the entropy string is in our exe).

| Option | Security | The game's imports | Work |
|---|---|---|---|
| A. DPAPI as now | as above | crypt32: CryptProtectData, CryptUnprotectData (with WinHTTP: the pair infostealers use on browser secrets [U]) | none |
| B. Windows Credential Manager (CredWriteW / CredReadW / CredDeleteW, a generic credential "SSX3+ online sign-in", CRED_PERSIST_LOCAL_MACHINE) | the same DPAPI user-scope encryption underneath; the token leaves the save folder (sharing %APPDATA%\SSX3 can't leak it); the player sees and can delete it in Control Panel's Credential Manager; any program of the user's can read it (CredReadW) | crypt32 gone; advapi32: CredWriteW, CredReadW, CredDeleteW, CredFree (CredEnumerate is the dumpers' call; a read of our own target is common: git, Docker, editors [U]) | small: hubstore.cpp's Windows branch; testers sign in once again (the old file deleted unread: reading it would keep CryptUnprotectData) |
| C. A plain file | anyone who reads the file (a shared save folder, a backup, another user if the folder's rights allow) can use the token until it is spent or 30 days pass; malware as the user: no worse than today | crypt32 gone, nothing added | smallest |
| D. The launcher holds it | storage as A (the launcher already keeps the download key under DPAPI through LibraryImport: resolved at run time, in no import table); the game gets a 15-minute access token at start and never stores the refresh token | crypt32 gone from the game; nothing static in the launcher | large: the sign-in moves to the launcher (or the game hands tokens back to it), the hub's device flow from the launcher; a game started without the launcher signs in each time |

**Recommendation: B** if the user wants to act on the token now: it keeps the protection at rest, takes the token
out of the save folder, and drops the crypt32 pair from the game for a small change. D is the long-term shape if the
sign-in ever moves into the launcher. Unknown, as everything here: how much the pair weighs in Defender's model.

## 5. The launcher [M]

**As built (round LT, 1.2.0; launcher/DESIGN.md 3.1, 2.6, BUILD.md (private notes) 5e):** not the 85 files at the root: the root
holds one 136 KB apphost (`SSX3Plus.exe`, made by the SDK's CreateAppHost task with the app path
`launcher\bin\SSX3Plus.dll`) and the publish lives in `launcher\bin\` (76 files, its own apphost as the way in when
the root exe is gone). The runtime's debug-only files are dropped (createdump, mscordaccore, mscordbi,
DiaSymReader, clrgc, clrgcexp, msquic, clretwrc). Measured on the 1.2.0 build: 77 files, 66.5 MB, **28.4 MB zipped**
(1.1.2: 32.6 MB); **8 Microsoft-signed files** (coreclr, clrjit, hostfxr, hostpolicy, System.IO.Compression.Native,
Skia, HarfBuzz, ANGLE); unsigned the two apphosts, SDL3.dll and 64 managed DLLs; each apphost 99 imports, no
overlay; **the first frame 358-376 ms** against 290-299 ms for 1.1.2 on the same PC (about 70 ms more). The table
below (written before the decision) gave 56.0 MB / 23.3 MB for the 85-file folder; the same publish measured 76.0 MB
in round LT (the zipped size was not re-measured for it). The self-update moves 5 files per version bump; 1.1.2
doesn't update into the folder (format 2; a reinstall, the user's choice).

The single-file publish (DESIGN.md 4.3, Q-L14) puts the whole runtime into one unsigned 54 MB exe: Microsoft's
singlefilehost with CoreCLR linked in, our resources (so Microsoft's signature is gone), and the app as a 43 MB
overlay. A payload appended after the image is the shape of droppers and self-extractors; .NET single-file and
self-contained apps are often reported as Defender machine-learning detections (`Trojan:Win32/Wacatac.B!ml` and
similar, an `!ml` name being a cloud machine-learning verdict) [W 1, 2, 3; no Microsoft statement of a cause].

A folder publish (the same build, `-p:PublishSingleFile=false`; measured in scratch, not changed):

| | Single file (today) | Folder |
|---|---|---|
| Files | 5 | 85 (81 DLLs, SSX3Plus.exe, createdump.exe, 2 .json) |
| Size / zipped (deflate 6) | 78.3 MB / 32.6 MB | 56.0 MB / 23.3 MB |
| SSX3Plus.exe | 54 MB, unsigned, 446 imports (the runtime's), 43 MB overlay | 136 KB apphost, unsigned, 99 imports (ShellExecuteW, LoadLibraryExW, GetProcAddress among them), no overlay |
| Microsoft-signed files | 3 (Skia, HarfBuzz, ANGLE) | 17: those, coreclr, clrjit, hostfxr, hostpolicy, clrgc, System.IO.Compression.Native, msquic, mscordaccore, mscordbi, DiaSymReader, createdump ... |
| Unsigned | SSX3Plus.exe, SDL3.dll | SSX3Plus.exe, SDL3.dll and the 64 managed DLLs (trimming and ReadyToRun rewrite them, so their signatures go) |
| Start time | 289 to 296 ms to the first frame (LD2) | not measured yet (the user's game ran during this round's Windows window) |

Fit with the updater's rules [C SelfUpdate.cs]: the self-update moves exactly the files whose hashes differ, from the
union of the old and new manifests' launcher files (a new file has no old one: it just moves in), so 1.1.2 could
update itself into a folder launcher. What would change: the install root holds 85 files beside README.txt (or the
layout moves, which the fixed name rules out); launcher/build.sh SHIPPED and check, release_files.txt (one line per
file, or a publish-folder rule), clean_check's launcher pins, release.sh's repro, SelfUpdater.Preload (load before the
first move: still needed), the Windows suites (updates.sh, migration.sh). The user decides (section 6).

## 6. Questions for the user

1. The refresh token: A (as now), B (recommended), C or D. **Decided: B** (the user, 2026-12-20; built in round LT).
2. The launcher as a folder (section 5): its costs are the root's 85 files and a release-tooling round. **Decided:
   the folder** (the user, 2026-12-20; built in round LT as one root apphost and `launcher\bin\`; testers
   reinstall).
3. The game's own thumbnails' run (section 2): leave it to the launcher alone (the game then imports no
   CreateProcessW, pipes or job objects; thumbnails left after an early Play wait for the next launcher start)?
   **Decided: the launcher alone** (the user, 2026-12-21; built in round AV2, section 7).
4. The release exe as a GUI program (section 3): worth a round of its own?
   **Decided: yes** (the user, 2026-12-21; built in round AV2, section 7).

## 7. Round AV2 (2026-12-21): no child processes, a GUI program [M, C]

The user's decisions on section 6's questions 3 and 4, built:

- **Thumbnails by the launcher alone.** pc/tracks/packman.cpp lost the game's own thumbnails' run (StartThumbRun,
  ChildStart and its pipes and job, ThumbReader, ThumbKill, PcPackmanThumbs) and its callers (the Track Packs menu,
  the online track browser, the hub's leaderboards; thumbs.cpp's `SSX3_THUMBS_SPAWN`); `ssx3.exe --thumbs-run`, the
  launcher's way in, is unchanged. host/plat/winchild.c (the job-at-creation start) compiles to nothing in a release
  (`SSX3_RELEASE_BUILD`): only the DLSS helper used it there, and a release has none (D6); development builds keep it
  for the helper. Linux keeps nothing of the run (its tests use `--thumbs-run` and `SSX3_THUMBS` in one process); one
  behaviour on every build. **Nothing lost:** the launcher runs the thumbnails' run at a start with nothing to convert
  whenever a picture may be stale or missing (launcher/DESIGN.md 1.2 "Round AV2": the key of the game's id, the packs'
  manifests and the courses with no picture files, against launcher.ini's `pictures_for`), as well as after its
  conversions and from Make now; the game's menus show what they showed for a course with no thumbnail (its loading
  picture, the empty box) until the launcher's next start makes it (tracks/THUMBNAILS.md 4). Games started without
  the launcher (development runs) make none: `ssx3.exe --thumbs-run` by hand does.
- **A GUI program.** A release links with `-Wl,--subsystem,windows` (tools/pc/host_win32.py RELEASE_LINK, host_build.py
  for `--build-id` / `--clean`); the entry is mingw's `WinMainCRTStartup`, which calls `main` as before. Development
  builds stay console programs (play.sh's console). host/plat/logfile.c: the log is due when stderr is a console **or
  absent** (a GUI program started by the launcher or Explorer has no standard handles); before the tee, a stderr stream
  with no descriptor (the UCRT's -2) is reopened on NUL (`freopen`), and the tee and the drain's restore use
  `_fileno(stderr)` instead of 2. host/plat/wincrash.c: `_set_error_mode(_OUT_TO_STDERR)`, so the C runtime's
  assertion and runtime-error messages (it imports `_assert`) go to stderr and the log as in a console program, never
  a message box. Launcher: Game.cs's CREATE_NO_WINDOW stays (ignored for a GUI program; a console development build
  started by it still gets no window).

**Before / after** (release-style: `host_build.py --target win32 --opt 2 --clean --build-id 0.9.8-alpha+av2test
--service https://hub.example.invalid` on fork e1fd4a98 + AV2, stripped as release.sh strips it; "before" is 0.9.8's
shipped exe, sha256 fa1bde81073c322c..., from its zip):

| | 0.9.8 (fork 10d12f6a) | round AV2 |
|---|---|---|
| Size | 8,205,312 bytes | 8,258,560 bytes (the fork's own growth since 0.9.8: K2 / K3's CTM code) |
| Subsystem | CUI (console) | **GUI**; entry WinMainCRTStartup |
| Imports | 26 DLLs / 369 | 26 DLLs / 359 (kernel32 91 -> 79) |
| Gone | | **CreateProcessW, CreatePipe, SetHandleInformation, CreateJobObjectW, SetInformationJobObject, TerminateJobObject, InitializeProcThreadAttributeList, UpdateProcThreadAttribute, DeleteProcThreadAttributeList**, TerminateProcess, GetExitCodeProcess, SetLastError |
| New | | `_set_error_mode`, `freopen` (the C runtime's) |
| Of pe_inv's watch list | 27 names | 22: CreateProcessW, TerminateProcess, CreatePipe, SetHandleInformation, CreateJobObjectW gone; none new |
| Sections, TLS callbacks, overlay, base, ASLR, NX | the ten of section 2, 0, none, 0x100000, off, on | unchanged |

A development build (no `--build-id`, no `--clean`) is a console program and keeps the DLSS helper's start
(CreateProcessW, the job object, the attribute list); CreatePipe and SetHandleInformation are gone from it too.

**Checks [M]:** the default PS2 build byte-identical (elf_check: the plain build's checksum and the hybrid build); the
determinism audit (0 findings), trap (0), ODR, fmt, override, pun (91 283 55 0 1) and offset (55 0) at their
baselines on the -O0 development and -O2 release-style builds; win32 (both), Linux and the race server link. The
classic race (classic_check.sh's set-up): Linux -O0 and -O2 identical to tools/.harness/baseline/classic.txt (race
ticks 0-2999), and the release-style GUI exe on the user's Windows 11 (hidden, lockstep, audio null, stderr redirected
by a .bat) identical too. The launcher: 178 unit tests pass (2 skipped: the E2E link tests), the 2 UI tests pass;
logfile.c's scrub vectors pass (Linux rule). On real Windows: the disc-image prompt (the release exe started as
Explorer starts it, no disc.ini, no SSX3_ISO, not hidden) showed its message box (a top-level "SSX 3" window, class
#32770, after 500 ms; then stopped by its PID). After the user closed their game (2026-12-21, on AV2's fork as landed;
all hidden): launcher/tests/windows/console.sh passes (the launcher started the GUI release with no console; it
exited 0 and wrote its log with no SSX3_LOG_FILE); packs.sh passes all 11 checks: the thumbnails' run with the GUI
game made the 20 pictures, its progress lines reaching the launcher through the redirected stdout; test 5: a start
with one picture deleted ran the run (exit 0, 1 made), and the next start ran none. A crash in the GUI release
(a scratch-only build with a test crash command, started as Explorer starts it, no standard handles): exit
0xC0000005, the report (.txt, the log's last lines in it) and the minidump (.dmp) in the crash folder, and the log
ending with the crash. scrub_check's Windows rule: 13 lines, 0 failed.

**Other traits a release doesn't need (not changed; recommendations):**
- `.reloc` (358,400 bytes, entropy 6.72) in an image without ASLR at a fixed base: the base relocations are never
  applied (the game can't run elsewhere: WIN32.md "Memory layout"). lld's `--disable-reloc-section` drops them (and
  marks the image RELOCS_STRIPPED). **Recommended to try** in a measured round (check first that no tool of ours reads
  .reloc); whether the models weigh either form is unknown [U].
- Keeping the symbol table (`--strip-debug` instead of `--strip-all`, 10.0 MB): the COFF symbols land after the image
  as a 1.76 MB overlay, the shape round AV removed [M]. **Not recommended.**
- The CodeView entry with an empty PDB path (lld's build id in `.buildid`): it ties a minidump to the symbols in
  releases/<id>/symbols. **Keep.**
- The rest stays: unsigned (the user's decision: no certificate), low prevalence (a new file each release), the fixed
  base, `.arena`'s size, WinHTTP, sockets, ShellExecuteW, MiniDumpWriteDump, VirtualProtect, the vectored handler
  (section 2's reasons).

## 8. Round AV3 (2026-12-21): no sign-in, no dump writer, no custom section [M, C]

The user's four changes (2026-12-21), built on top of round AV2 (section 7):

- **The sign-in is the launcher's** (launcher/DESIGN.md 7.3; online/HUB.md 16.9). A release exe (`SSX3_RELEASE_BUILD` on
  Windows: pc/hub/hubstore.h `PC_HUB_OWN_SIGNIN` 0) has no Credential Manager call, no DPAPI, no device flow, no refresh
  or logout call of its own and no Discord sign-in screen or text: it asks the launcher that started it, over two
  anonymous pipes the launcher creates (their handle numbers in `SSX3_LAUNCHER_PIPE`, cleared by the game at once; never
  a token on a command line, in the environment or in a file), for each renewal; the launcher spends and stores the
  refresh token (the same credential as before, so nobody signs in again) and hands back the hub's answer without it.
  The game's access tokens live in its memory only. Started alone, a release plays offline as before and its online menu
  says "Start SSX 3 from the SSX3+ launcher to play online." Development builds keep their own sign-in (and the dev
  hub's name sign-in); with a launcher's channel they use it too (tools/online/launcher_check.py). So does a release's
  Linux build (release.sh's build_win/ssx3_host, never shipped): the VPS's release_race.sh signs its clients in through
  the fake Discord.
- **Text-only crash reports in releases.** host/plat/wincrash.c writes no minidump in a release (`MiniDumpWriteDump`
  and `<dbghelp.h>` only in development builds; tools/pc/host_build.py drops `-ldbghelp` for a release). The text
  report keeps the exception, the registers, the stack walk and now **the loaded modules** (base, size, path, from
  `K32EnumProcessModules` and each module's own PE header), so `releases/<id>/symbols` and the module bases resolve
  every frame as a minidump did. Development builds still write both.
- **The arena in standard `.bss` shape.** host/plat/mem.c's 127 MB image arena was a custom section `.arena`
  ("bw": uninitialised, written). It is now `.bss$~arena`: the linker merges `.bss` into `.data` (lld's default for
  mingw) and sorts a section's `$` groups by their suffix, `~` (0x7E) after every other name, so the arena is the
  last thing in `.data`: the image's sections are the standard ones, `.data`'s virtual size covers the arena, it has
  no file bytes. **Every PS2 address stays:** the image base is fixed (0x100000, no ASLR) and the arena must cover
  `ARENA_BASE` (0x01400000) to `ARENA_BASE + ARENA_SIZE`; how it is guaranteed: (1) the build (tools/pc/host_win32.py
  `arena_start`, run by every win32 link and by layout_check.py) finds the writable section that covers ARENA_BASE,
  takes `start = its end - ARENA_SPAN` and checks the COFF symbol `_gArenaImage` (the arena's label) is exactly there,
  and that `start <= ARENA_BASE` (as for `.arena` before); (2) at run time MemMapRam checks the section holding the
  arena ends at the arena's end (anything placed after it stops the game at once, naming the section .bss$~arena),
  then maps as before. Measured: `_gArenaImage` at the end of `.data` in both the -O0 development and the -O2
  release-style builds, the layout check passing.
- **The launcher's message when the game's exe is missing.** Home says "ssx3.exe is missing" and how to restore it
  ("Windows Security may have quarantined it. To restore it: Windows Security > Virus & threat protection >
  Protection history > Restore."; the top chip "ssx3.exe missing"), and Play shows the same in its notice instead of
  "Unzip the release from the website into this folder again". The updater's full check (the start's, after an
  unclean end, and Check files) reports a missing file as a problem with Repair offered **once per release**
  (Attempts.Repaired; the files-changed notice at Play says the same and that the launcher never downloads it again by
  itself): no automatic re-download, so no loop. The restore path is now in that notice too.

**Before / after** (release-style: `host_build.py --target win32 --opt 2 --clean --build-id 0.9.8-alpha+av3test
--service https://hub.example.invalid` on fork 98b2348b (K5) + AV3, stripped as release.sh strips it; 0.9.8's
shipped exe and AV2's measurement (on fork e1fd4a98) as in section 7):

| | 0.9.8 (fork 10d12f6a) | round AV2 | round AV3 |
|---|---|---|---|
| Size | 8,205,312 bytes | 8,258,560 bytes | 8,290,816 bytes (K4's and K5's code in) |
| Imports | 26 DLLs / 369 | 26 DLLs / 359 | **24 DLLs / 355** |
| Gone (from AV2) | | | **advapi32.dll** (CredDeleteW, CredFree, CredReadW, CredWriteW), **dbghelp.dll** (MiniDumpWriteDump), GetCurrentProcessId |
| New (from AV2) | | | PeekNamedPipe, SetEnvironmentVariableA (kernel32: the channel) |
| Of pe_inv's watch list | 27 names | 22 | **19**: CredReadW, CredWriteW, MiniDumpWriteDump gone; none new |
| Sections | .text .rdata .buildid .data .arena .eh_fram .gcc_exc .tls .rsrc .reloc | the same | **no `.arena`**: `.data` RW, virtual 136,781,824 bytes (the arena inside), 420,864 file bytes, entropy 0.18 |
| Strings (`strings -n 5`, ASCII + UTF-16) | "discord" 4, "Sign in with" 3, "credential" 4, "ssx3-session" 1, "online sign-in" 2, `"refresh"` 2, /v1/auth/refresh 1, /v1/auth/logout 1, /v1/auth/device 2, "minidump" 5, ".dmp" 1 | (not measured) | **all 0** |
| Subsystem, TLS callbacks, overlay, base, ASLR, NX | CUI, 0, none, 0x100000, off, on | GUI, the rest unchanged | unchanged |

The launcher gains two framework assemblies from its publish (System.IO.Pipes.dll, System.Security.AccessControl.dll;
release_files.txt) and its own Credential Manager calls through LibraryImport (resolved at run time: in no import
table, as its DPAPI key store).

Section 7's "the rest stays" list no longer holds `.arena` or MiniDumpWriteDump (above).

**Checks [M]** (on fork 98b2348b + AV3): the default PS2 build byte-identical (elf_check: the plain build's checksum
and the hybrid build); the determinism audit (0 findings), trap (0), ODR, fmt, override, pun (91 283 55 0 1) and
offset (55 0) at their baselines on the -O0 development and -O2 release-style builds; win32 (both), Linux and the race
server link; the classic race identical to the baseline at -O0 and -O2 (Linux); net_selftest passed;
tools/pc/hubstore_check (Linux) passed; tools/online/launcher_check.py passed (12 of 12) with the Linux development
host and with the release's Linux host. The launcher: 192 unit tests pass (2 skipped: the E2E link tests), the UI
tests pass with 42 screens (15's text changed, 36-42 new; looked at before accepting); its publish passes build.sh
check. On the user's Windows 11 (everything hidden, in a scratch folder of %TEMP% with its own APPDATA, LOCALAPPDATA
and save folder, so its own Credential Manager target; the hub stub in alpha mode with tools/online/fake_discord.py on
WSL's loopback; the launcher's test publish and the stripped release-style exe): the launcher's sign-in (`--sign-in`:
the device flow, the page through the test browser, the credential stored, no code in its log); Play (the game said
hello, its first renewal was its sign-in, it set its rider name, opened a lobby and changed a rule after its access
token had expired: a renewal through the launcher, the channel ended after 3 requests; the credential rotated by the
launcher; no refresh token in the game's log, no session file); the launcher's Sign out (the hub's logout, the
credential deleted); signed in again, the game's own Sign out went through the launcher (the credential deleted). The
release started alone: offline as before, and Online opens the panel "SSX 3 Online / Start SSX 3 from the SSX3+
launcher to play online. / Play offline" (no channel, no hub sign-in call; the window dump looked at). A crash of the
GUI release started as Explorer starts it (a scratch build with a crash command): the text report (165 lines, 81
modules with base, size and %USERPROFILE%-scrubbed path), no minidump. The classic race on the GUI release: identical.
hubstore_check's Windows half passed; the launcher's Windows suite (launcher/tests/windows/run.sh) passed, its test 2e
now expecting the launcher's own version (it still expected 1.0.0).

## 9. After the rounds (2026-12-22) [M]

0.9.9 (AV2, AV3) and the two releases after it stayed clean: hourly report-only scans of each shipped exe (24 of 0.9.9,
18 of 0.9.10 and 10 of 0.9.11 so far, two definition sets), and a fresh download from the website onto the test second
PC ran without Defender trouble (reported by the user; that PC's Defender settings weren't checked). That is the case a
local scan can't show, since it leaves out the cloud's verdict at first sight. Development builds were still flagged now and then (Contebrew.A!ml). So the check before each signature stays:
the shipping exe, report only.

## Sources

- [W 1] https://dylanbeattie.net/2024/12/09/dotnet-9-aot-zip-file-windows-defender-false-positives.html (a .NET 9
  release zip flagged `Trojan:Script/Wacatac.B!ml`)
- [W 2] https://learn.microsoft.com/en-us/answers/questions/1622364/vb-net-desktop-forms-app-trojan-win32-wacatac-b-ml
  (`!ml`: a machine-learning detection, prone to false positives)
- [W 3] https://learn.microsoft.com/en-us/answers/questions/4159550/wacatac-false-positive-outbreak
