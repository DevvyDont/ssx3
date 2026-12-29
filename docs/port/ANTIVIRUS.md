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
| VirtualAlloc, VirtualProtect (RW / RO / NOACCESS only), AddVectoredExceptionHandler, SetUnhandledExceptionFilter, SetErrorMode | the trap layer (hwmap.c; not in a release since round NOFAULT: WIN32.md "Hardware registers"), rollset.c's write protection, host/clean's fill of read-only data, mingw's pseudo-relocations; the crash handler | yes: the port's design | kept |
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
  marks the image RELOCS_STRIPPED). **Tried and taken back in round AV4 (section 10.5)**; whether the models weigh either form is unknown [U].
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

## 10. Round AV4 (2026-12-29): three flagged releases, one sequence [M, C, U]

Asked: why Defender still flags releases after AV to AV3, and what an ordinary game does differently. No scan was
started and nothing was submitted or uploaded by this round; Defender's Operational logs were read only.

### 10.1 What the logs say [M]

**The flagged PC** (its owner's log; `Trojan:Win32/Bearfoos.A!ml` each time, source Real-Time Protection, type Concrete):

| Release | Started (UTC) | First event 1116: the file only, opened by | Then: file and process, quarantined |
|---|---|---|---|
| 0.9.8 (the introduction's "The test PC") | 12-21 | a peripheral vendor's agent, about 3 min after the start | 26 s later |
| 0.10.1 | 12-28 22:35:05 | the same agent, 121 s after the start | 24 s later |
| 0.10.3 | 12-29 11:18:28 | the same agent, 45 s after the start, **17 min after the release** | 24 s later |

No event when the launcher wrote the exe, nor at the start.

**The second PC** (this round):
- **0.5.0 was flagged there on 2026-12-10, the same model** (found now; no note had it): the process started 20:23:47 UTC;
  at 20:24:28 **event 2010** ("used cloud protection to get additional security intelligence"), compiled that same
  second; at 20:39:00 `svchost.exe` opened the exe: event 1116 (Concrete); the process 30 s later, and then detections
  of the type **FastPath** (a signature the cloud delivers). So the peripheral agent is not needed, only an open.
- That event 2010 was the only one that day, and the only one of its kind ("persistence limit: VDM version") since a batch
  on 10-28 (27 of 399 in the log; the others are of the kind "Duration").
- **0.10.3, the same bytes, was not flagged there:** the same definitions (1.469.14.0) and engine (1.1.26110.12), cloud
  protection on, samples sent automatically; one run of 65 minutes: no 1116 and no 2010.
- Defender does look at what the updater writes: on 12-28 it tried to send 0.10.2's exe as a sample while it was still in
  `game\<id>.tmp\`, and the upload failed (event 2051, 0x80508016, an internal error by Microsoft's list). Event 2050
  shows what it did send: 0.2.2's `ssx3.exe` (12-08) and ten of the launcher's files (12-23 and 12-29).

### 10.2 The cloud is asked at the game's sign-in

**The flagged PC's cloud signatures** (event 2010, "VDM version") beside the hub's log of that account, UTC [M: both logs were
read by the coordinating session, not by this round]:

| Release | Game started | Sign-in | 2010 (compiled) | 1116 |
|---|---|---|---|---|
| 0.9.8 | about 2.5 min before | 09:13:16 | 09:13:21 | 09:13:46 |
| 0.10.1 | 22:35:05 | 22:36:18, 73 s after the start | 22:36:22 (22:36:19) | 22:37:06 |
| 0.10.3 | 11:18:28 | 11:18:42, 14 s after the start | 11:18:47 (11:18:43) | 11:19:13 |

Three of three arrived 4 to 5 s after the sign-in, however long the game had run. The two with a known compile time were
compiled 1 s after it. **So something the game does then makes Defender ask the cloud, and the cloud's answer is the
signature that the next open of the file runs into.** That order is measured. What exactly triggers it is not.
0.5.0 on the second PC (10.1) has the same shape, 41 s after its start; whether that was a sign-in too can't be told any more:
the hub's log begins on 2026-12-17.

This corrects this round's first reading ("a verdict on a new, unsigned, rare file, whatever it does"):
- **It is not the file alone.** The same 0.10.3 signed in on the second PC ten minutes later (started by the launcher; first
  renewal 31 s after the start; over an hour of play): no 2010, no 1116, the same definitions and engine.
- **It is not the behaviour alone** either, for the same reason: the same code ran there. The PC or its history counts too [U].
- **The releases without an event prove little.** 0.9.9 to 0.10.0 were clean in our local scans only, which run nothing. So
  "they had the timer faults too" clears neither the faults nor any other trait or behaviour.
- One sign-in without an event (0.10.1, 12-26) isn't from the second PC either (below). If it was on the flagged PC, one release
  signed in there once without and once with an answer: then a sign-in is needed, not enough.

**What Microsoft documents** [W 4]: a cloud query "can be a result of behavior, mark of the web, or other characteristics where a
clear verdict isn't determined"; it can be asynchronous (the file opens meanwhile); its metadata can include the parent
process, "Connection IPs", "API calls", "System changes", the file's hashes and its signer. Behaviour monitoring watches running
processes [W 16]. So a program's first connection can take part in such a query. That it is the trigger here is a guess [U].

**Which sign-ins were on the second PC** (its game and launcher logs, read only). It keeps the newest five game logs, and they
are of 12-18, 12-20, 12-22, 12-23 and 12-29; so no game ran there with the usual log folder on 12-21, 12-26 or 12-28.

| Sign-in without an event (UTC) | The second PC? |
|---|---|
| 12-21 09:24:36, 11:02:46 (0.9.8), 17:15:44 (0.9.9) | no |
| 12-22 17:37:45 (0.9.11) | a 0.9.11 run began there at 17:34:43 and signed in during it: possible by the time |
| 12-23 21:15:31 (0.10.0) | a 0.10.0 run began there at 21:15:12; its launcher logged the first renewal at 21:15:53, 22 s later: doubtful |
| 12-26 01:16:50, 12-28 22:38:41 (0.10.1) | no: 0.10.1 was never installed there |
| 12-29 11:21:19 (0.10.3) | no: the game started there at 11:29:12 |

The second PC's logs name one account throughout, so the account settles the two middle rows.

**How to count them** (the owner's point): development builds were made and run on the flagged PC, so a run there without an event is
weak evidence. Only a released version installed by the launcher counts, as "ran without an event", never as "clean". The
sign-ins at 09:24:36, 11:02:46, 22:38:41 and 11:21:19 followed a quarantine of the same release; if the file had been restored or
allowed, they show nothing. Whether Windows trusts what a PC built itself: Microsoft's pages read here say nothing of the kind
[W 4, 15, 16], and that PC's log shows development builds sent as samples (2050), so they were looked at.

**What happens around the sign-in** [C; the order also from a 0.10.3 log of the second PC]:

1. Online is chosen: the back end is made (pc/hub/hub.cpp:1062) and says hello on the pipe (hubhttp.cpp:650; launcher.cpp:53 to 71:
   two inherited handles whose numbers come in an environment variable, cleared at once; polled with PeekNamedPipe, :128).
2. The first request starts two threads (hubhttp.cpp:737, 738), and the first frame a third that reads and hashes about 197 MB
   of the player's disc image (pc/net/netgame.cpp:4316, datahash.cpp).
3. The worker asks the launcher for the renewal (hubhttp.cpp:2217). **The launcher, not the game, makes that HTTPS call**, then
   writes the new refresh token to Credential Manager (HubSignIn.cs, RenewAsync) and answers. The hub's "sign-in" is this call.
4. **At once after it, the game's own first connections:** WinHttpOpen (hubhttp.cpp:292), then an HTTPS request by the worker
   (:356 to :365) and the event stream by the other thread, open for good (EventsMain), both with a bearer token.
5. Then a burst of small calls: status, account, friends, party, tracks, career; small files in the save folder.

0.9.8 had no pipe: its game renewed by itself. So the pipe and the launcher's part can't be the common trigger. **Common to
all three: the hub opening, the hash's thread, and the game's first HTTPS connections.** The time fits the connections best;
these logs can't separate them.

**The state of the process by then**, unlike an ordinary game's:

| What | Where | Ordinary? |
|---|---|---|
| A vectored handler that answers access violations and sets the trap flag, about 360 times a second since the start (a figure from Wine) | hwmap.c:546, :516, :106, :116 | **no**: debuggers, emulators and unpackers do this |
| The free parts of 0x20000000 to 0x3FFFFFFF reserved without access and emulated; the PS2 hardware's addresses mapped | mem.c:150, hwmap.c:538 | **no** (emulators) |
| A second vectored handler, for heap corruption, and an unhandled-exception filter | wincrash.c:477, :476 | the filter yes, the handler less so |
| Rollback's write protection and its handler | rollset.c:531, :575 | no; but only from the first online race on, **so not yet at the sign-in** |
| A 32-bit image of 140 MB at a fixed base, no ASLR, unsigned | host_win32.py LINK | **no** |
| The parent: our launcher, unsigned too, in a folder of the user; CreateProcess with no arguments, CREATE_NO_WINDOW, not suspended | Game.cs:94 to 101 | yes, but for the signature |
| WinHTTP told to use no proxy, the agent `SSX3-PC` without a version | hubhttp.cpp:292 | **no**: Windows' own setting is the usual one [W 17] |

**What would tell more**, read only: the hub's log of the second PC's account for 2026-12-10 20:23 to 20:25; and, when the owner
plays the next release anyway, the clock time of choosing Online after some minutes offline, beside the 2010 events.

### 10.3 Flagged against not flagged [M]

"Not flagged" here means: clean in our local scans. None of these is shown to have run on the flagged PC without an event (10.2).

The exes of 0.10.1, 0.10.2 and 0.10.3 are the shipped ones. **Missing on this PC:** 0.9.8 to 0.10.0 (`releases/` was pruned).
0.9.8, 0.9.9, 0.9.11 and 0.10.0 were rebuilt from their commits, on the Linux disk only; 0.9.10 was not (its link failed).
How good a rebuild is: 0.9.8's has the shipped file's exact size, 0.10.3's also its sections and imports (its bytes differ:
a path's length shifts `.rdata` by 64). So the table compares traits, not the exact files that were judged.

| Release | | Bytes | Sections | Imports (DLLs / functions) | Entropy | Program |
|---|---|---|---|---|---|---|
| 0.9.8 (rebuilt) | **flagged** | 8,205,312 | 10 (`.arena`) | 26 / 370 | 6.43 | console |
| 0.9.9 (rebuilt) | scanned clean | 8,290,816 | 9 | 24 / 356 | 6.43 | GUI |
| 0.9.11 (rebuilt) | scanned clean | 8,915,968 | 9 | 24 / 356 | 6.31 | GUI |
| 0.10.0 (rebuilt) | scanned clean | 8,962,048 | 9 | 24 / 356 | 6.31 | GUI |
| 0.10.1 | **flagged** | 8,904,704 | 9 | 24 / 356 | 6.35 | GUI |
| 0.10.2 | not known | 8,844,288 | 9 | 24 / 362 | 6.35 | GUI |
| 0.10.3 | **flagged** | 8,847,872 | 9 | 24 / 362 | 6.35 | GUI |

The same in all: base 0x100000, no ASLR, no overlay, the resources, the CodeView entry with an empty PDB path, no signature.
**Imports in every flagged release and in no other: none. Strings (five letters or more, `.reloc` left out): none.
The other way round: none and none.** 0.10.0 and 0.10.1 (flagged) import the same 356 functions; 0.10.3 adds six of
the C runtime's (`_getpid`, `getc`, `ungetc`, `isdigit`, `isxdigit`, `mbrlen`). So no single trait of the file was found. This says
nothing about behaviour, which all of them share, nor about a combination of traits [U].

### 10.4 What the release does at run time [M: the shipped 0.10.3 traced under Wine, no network; C]

| What | Who needs it | An ordinary game | |
|---|---|---|---|
| Files: `%APPDATA%\SSX3` (settings, saves), `%LOCALAPPDATA%\SSX3\logs` and `crashes`; reads the player's image | the game | the same | keep |
| Processes: starts none; reads no other process; the page in the browser through ShellExecuteW | | the same | keep |
| Two inherited pipe handles, named in `SSX3_LAUNCHER_PIPE` (cleared at once) | the sign-in | a token on the command line, more often | keep |
| Network: no socket and no HTTP call in 45 s of an ordinary start without the launcher | online play | the same or more | keep |
| Input: SDL3 lists HID devices and reads their names; XInput, DirectInput. No hook, no global key state, no LED or profile API, nothing of a peripheral vendor's | gamepads | the same | keep |
| Modules: only system DLLs, loaded by SDL and Direct3D | | the same | keep |
| Executable memory: none is made or changed | | the same or more | keep |
| **Page protection: 32,438 changes in 45 s**, no access to read-write and back, each from a deliberate access fault and a single step in a vectored exception handler | the PS2's timer 1, whose interrupt handler (`tmrint`, inittmr.c) touches three trapped registers about 60 times a second; at boot also about 2,800 writes through a mirror address. Online, rollback's write protection adds its own (rollset.c) | **none** | proposal 1 |
| Read-only data of the image made writable once, filled from the disc | the clean exe | rare | keep |
| Fixed base 0x100000, no ASLR | the PS2 addresses in the data and the arena | ASLR | can't change |
| `SSX3_FPTRAP`: a second exception handler, only when asked for | development | none | **gone from releases** |

**The same release on real Windows** (2026-12-29, the shipped files, hidden, its own folders, started by a batch file and not
by the launcher; at least 136 s: boot, menus, a loading screen, no race) [M]: 32 to 36 threads, about 485 handles, no TCP
connection, no UDP port, no child process, no file outside its folder's, exit 0; Defender logged only its two health events.
One quiet run proves little (10.1), and this one had no peripheral agent opening the file as far as we know.

**Could the image have ASLR with the arena as a separate allocation at its address?** (a design answer, nothing built)
Not that way round. The loader puts the main stack, the heap and its workers' stacks into 16 to 64 MB before our first
instruction (mem.c:95 to 99, measured), so the arena's range is taken when the game could ask for it; the image is the only
thing mapped earlier. Reserving it from outside, in a process started suspended, would be a stranger start than today's.
What else holds the base or the addresses:
- everything the game treats as an object must lie below 128 MB (`GAME_LIMIT`, MEMSYS_validaddress), and the image's data below
  the arena (`LayoutCheck`): 7 MB of room in 0.10.3, less than the loader may move an image [U: how far, for 32-bit];
- the main stack below 0x10000000, because the mirrors clear address bits; NOFAULT may remove this one;
- `.reloc` would have to be applied to the game's data, and the tools checked that keep addresses as numbers (gen_hostdata.py,
  ptrtab.py, the crash reports' symbols), and what online play compares or sends between PCs.

A possible way: make the game accept an arena at any address (its base a variable, the 128 MB test and the world cache's tags
changed), and take it wherever VirtualAlloc gives it. That is a large change to the port's foundation. High-entropy ASLR needs a
64-bit program anyway.

The first 45 s to 3 min hold nothing a peripheral agent would react to but the process itself; that such an agent
matches running games by their path and opens the exe is a guess [U].

**The updater** against other launchers: a signed manifest, hashes, `.part` files, a temporary folder renamed, a version
folder: all common. Unusual [C]: the exe starts soon after it was written, unsigned; its folder is new each release, so no path
has a history either; nothing carries a Mark of the Web, as with most launchers. The rename may be why the sample upload of
12-28 failed [U, one case].

### 10.5 Changed

- **`SSX3_FPTRAP` out of releases** (host/plat/fptrap.c), like the profiler and the tracer before it: a development switch with a
  vectored handler of its own. Without the variable it installed nothing, so this isn't expected to end the detections.
- **Tried and taken back: no base relocations** (`--disable-reloc-section`). It worked (370 KB less, the classic race identical
  under Wine), but a program with neither relocations nor ASLR is rarer than one without ASLR, not more ordinary, and nothing
  measured speaks for it.

### 10.6 Proposals, not built

1. **Timer 1, the mirrors and rollback's write protection without faults:** taken up as a round of its own (NOFAULT). After 10.2
   it is the first thing to do: it is the strangest state the process is in when the cloud is asked.
1b. **WinHTTP the usual way** (hubhttp.cpp:292): `WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY`, which Microsoft names as the one to use since
   Windows 8.1 [W 17], and an agent with the product's name and version, as the launcher's. A player who needs a proxy can't
   reach the hub from the game today: reason enough. **Done 2026-12-29** (after AV4). The same calls timed
   on the second PC: 0.25 s for the first request, 0.05 s without the proxy search, the same after it (it can take seconds on some networks).
1c. **The sign-in channel over standard input and output,** the usual way for a parent and its child, instead of handle numbers in
   an environment variable. It isn't common to the three detections, so it is for tidiness only.
1d. **The heap-corruption handler** (wincrash.c:477): once NOFAULT is in, the only vectored handler left. Windows Error Reporting
   already records such crashes; the price is our own report for them. The owner's choice.
2. **The updater unpacks into the final folder**, with "installed" recorded only at the switch, so no file changes its path
   just after it was written. Small, but the crash-safety tests (launcher/DESIGN.md 2.5) must be redone.
3. **A Mark of the Web on what the launcher downloads:** the honest label, and block at first sight could then judge the file
   before it starts and not in mid-race. It may also mean more prompts and a block at the first start: to be tried on a
   spare PC first, never shipped untested.
4. About 600 `SSX3_*` test switches are still in a release's strings; our own tests of the shipped exe use some. Low value.

### 10.7 What works for good (sources read 2026-12-29)

| Way | Cost | What the file or the page shows | Covers |
|---|---|---|---|
| Microsoft Artifact Signing, individual | from $9.99 a month, a paid Azure subscription; **US or Canada only** [W 6, 7, 8] | the **legal name**, city, state and country; no other name possible [W 6, 7] | every release |
| The same, as an organization (US, Canada, EU, UK and others) | the same, plus having a legal entity | the entity's registered name [W 6, 7] | every release |
| An OV certificate | about $129 to $715 a year, plus a token or cloud key [W 9] | the validated legal name | every release |
| Certum's open-source certificate | EUR 49 in the cloud [W 10] | "Open Source Developer" and the **person's name** [W 10] | every release; whether a decompilation qualifies is unknown |
| SignPath Foundation | free | SignPath Foundation, not the person | **we don't qualify:** every component must be open source, none proprietary [W 11]; the fork's LICENSE itself excludes the game's code |
| Microsoft Store | free for an individual | a publisher name of one's choice | **no:** the content must be licensed by its owner [W 12]; an .exe there needs a certificate anyway [W 13] |
| A false-positive report to Microsoft, as a software developer | free, by hand; an account to follow it | nothing in the file | that file; nothing says the next release is covered [W 14]. Microsoft keeps no known list for developers [W 15] |

- **A signature is no guarantee.** Microsoft's words: consistent signing "helps our research team quickly identify the source of
  a program and apply previously gained knowledge"; "far less frequently" it makes the certificate trusted [W 15]. For
  SmartScreen it lets reputation carry over from release to release; unsigned files start at zero each time, and EV no
  longer skips the prompt [W 8]. SmartScreen and Defender Antivirus are separate systems [W 15].
- **The only route that keeps the person's name out** and is open to us is a legal entity; its public register may still name
  its owner. Any certificate ties a verified identity to a port of someone else's game, and can be revoked.

**Recommendation:** NOFAULT first, then 1b, each because it is the normal way to do it; the owner reports each flagged release as a
false positive (0.10.3 now); decide on signing only if a name in the files is acceptable. The game can't promise never to be
flagged while it is new, unsigned and rare.

## Sources

- [W 1] https://dylanbeattie.net/2024/12/09/dotnet-9-aot-zip-file-windows-defender-false-positives.html (a .NET 9
  release zip flagged `Trojan:Script/Wacatac.B!ml`)
- [W 2] https://learn.microsoft.com/en-us/answers/questions/1622364/vb-net-desktop-forms-app-trojan-win32-wacatac-b-ml
  (`!ml`: a machine-learning detection, prone to false positives)
- [W 3] https://learn.microsoft.com/en-us/answers/questions/4159550/wacatac-false-positive-outbreak
- [W 4] https://learn.microsoft.com/en-us/defender-endpoint/cloud-protection-microsoft-antivirus-sample-submission (cloud protection and samples; asynchronous queries)
- [W 5] https://learn.microsoft.com/en-us/defender-endpoint/configure-block-at-first-sight-microsoft-defender-antivirus (block at first sight)
- [W 6] https://learn.microsoft.com/en-us/azure/artifact-signing/faq (Artifact Signing: who may, what the certificate shows)
- [W 7] https://learn.microsoft.com/en-us/azure/artifact-signing/quickstart (the same: countries, identity validation)
- [W 8] https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation (SmartScreen reputation, signing kinds)
- [W 9] https://costgoat.com/compare/code-signing (a third party's price list, dated 2026-12-26)
- [W 10] https://shop.certum.eu/open-source-code-signing-on-simplysign.html
- [W 11] https://signpath.org/terms
- [W 12] https://learn.microsoft.com/en-us/windows/apps/publish/store-policies (Store policies, 11.2: content)
- [W 13] https://learn.microsoft.com/en-us/windows/apps/publish/publish-your-app/msi/app-package-requirements (an .exe or .msi in the Store)
- [W 14] https://learn.microsoft.com/en-us/defender-xdr/submission-guide (submitting files; the form: https://www.microsoft.com/en-us/wdsi/filesubmission)
- [W 15] https://learn.microsoft.com/en-us/defender-xdr/developer-faq (Microsoft's FAQ for software developers)
- [W 16] https://learn.microsoft.com/en-us/defender-endpoint/behavior-monitor
- [W 17] https://learn.microsoft.com/en-us/windows/win32/api/winhttp/nf-winhttp-winhttpopen
- Event numbers: https://learn.microsoft.com/en-us/defender-endpoint/troubleshoot-microsoft-defender-antivirus
- W 4 to W 17 were read on 2026-12-29.
