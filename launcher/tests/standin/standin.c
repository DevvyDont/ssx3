// Round L1a (notes/launcher/DESIGN.md 8.2, test 4): the Windows tests' stand-in for ssx3.exe. A GUI-subsystem
// program with no window: it writes what it was started with, waits, and exits with the code it is told, as the
// game's crash handler ends the process with the exception's code (host/plat/wincrash.c). Built by
// launcher/build.sh standin; copied into a scratch install as game\<id>\ssx3.exe.
//   SSX3_STANDIN_OUT    the report's file (default: standin.txt beside the exe)
//   SSX3_STANDIN_MS     how long it runs (default 1500 ms)
//   SSX3_STANDIN_EXIT   its exit code, decimal or 0x hex (default 0)
// The report: pid, the working directory, SSX3_LAUNCHER, SSX3_CRASH_DIR, and the arguments' count.
// Round L1d: with SSX3_STANDIN_ARG1=1 it also writes its first argument (as the link test's scratch browser, started
// by the launcher through SSX3PLUS_TEST_BROWSER with the website's /link page).
// Round L1f: built a second time as a console program (-DSTANDIN_CONSOLE, i686 like the game: out/standin_console),
// it also reports its console: console_window (GetConsoleWindow), console_visible, and stderr_type (GetFileType of
// the standard error: 2 a console, 3 a pipe, 0 none), the facts the game's console window and log rule depend on.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

static void Env(FILE* f, const wchar_t* name)
{
    wchar_t v[1024];
    DWORD n = GetEnvironmentVariableW(name, v, 1024);
    fwprintf(f, L"%ls=%ls\n", name, n && n < 1024 ? v : L"(unset)");
}

static int Run(void)
{
    wchar_t out[MAX_PATH + 32], cwd[MAX_PATH], v[64];
    DWORD ms = 1500, code = 0;
    int argc = 0;
    FILE* f;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!GetEnvironmentVariableW(L"SSX3_STANDIN_OUT", out, MAX_PATH)) {
        DWORD n = GetModuleFileNameW(NULL, out, MAX_PATH);
        while (n && out[n - 1] != L'\\')
            n--;
        wcscpy(out + n, L"standin.txt");
    }
    if (GetEnvironmentVariableW(L"SSX3_STANDIN_MS", v, 64))
        ms = (DWORD)wcstoul(v, NULL, 0);
    if (GetEnvironmentVariableW(L"SSX3_STANDIN_EXIT", v, 64))
        code = (DWORD)wcstoul(v, NULL, 0);
    GetCurrentDirectoryW(MAX_PATH, cwd);
    f = _wfopen(out, L"w");
    if (f) {
        fwprintf(f, L"pid=%lu\ncwd=%ls\nargs=%d\n", (unsigned long)GetCurrentProcessId(), cwd, argc - 1);
        Env(f, L"SSX3_LAUNCHER");
        Env(f, L"SSX3_CRASH_DIR");
        if (argc > 1 && argv && GetEnvironmentVariableW(L"SSX3_STANDIN_ARG1", v, 64))
            fwprintf(f, L"arg1=%ls\n", argv[1]);
#ifdef STANDIN_CONSOLE
        {
            HWND cw = GetConsoleWindow();
            HANDLE err = GetStdHandle(STD_ERROR_HANDLE);
            fwprintf(f, L"console_window=%ls\nconsole_visible=%d\nstderr_type=%lu\n", cw ? L"yes" : L"none",
                     cw && IsWindowVisible(cw) ? 1 : 0,
                     err && err != INVALID_HANDLE_VALUE ? (unsigned long)GetFileType(err) : 0ul);
            fputws(L"standin: a line on the standard error\n", stderr);
        }
#endif
        fwprintf(f, L"exit=0x%08lX\n", (unsigned long)code);
        fclose(f);
    }
    LocalFree(argv);
    Sleep(ms);
    if (f && (f = _wfopen(out, L"a")) != NULL) {
        fwprintf(f, L"ended=1\n");
        fclose(f);
    }
    ExitProcess(code);
    return 0;
}

#ifdef STANDIN_CONSOLE
int wmain(void)
{
    return Run();
}
#else
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show)
{
    (void)inst; (void)prev; (void)cmd; (void)show;
    return Run();
}
#endif
