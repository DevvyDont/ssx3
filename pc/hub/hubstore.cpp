// pc/hub/hubstore.cpp: round H5's stored sign-in and the sign-in page's browser (pc/hub/hubstore.h; notes/online/HUB.md
// section 16). Host build only.
//
// Windows: crypt32.dll (CryptProtectData / CryptUnprotectData), shell32.dll (ShellExecuteW) and ole32.dll
// (CoInitializeEx, which ShellExecute wants on its thread) are loaded at their first use, as pc/hub/hubhttp.cpp loads
// winhttp.dll: no link change. The prototypes are dpapi.h's and shellapi.h's (llvm-mingw).
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <wincrypt.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "hubstore.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"

namespace {

const char kHeader[] = "ssx3-session 1";

void Path(char* path, int n)
{
    snprintf(path, n, "%s/pc/online_session.bin", SaveFsRoot());
}

#ifdef _WIN32
typedef BOOL(WINAPI* tProtect)(DATA_BLOB*, LPCWSTR, DATA_BLOB*, PVOID, CRYPTPROTECT_PROMPTSTRUCT*, DWORD, DATA_BLOB*);
typedef BOOL(WINAPI* tUnprotect)(DATA_BLOB*, LPWSTR*, DATA_BLOB*, PVOID, CRYPTPROTECT_PROMPTSTRUCT*, DWORD,
                                 DATA_BLOB*);
typedef HINSTANCE(WINAPI* tShellExecuteW)(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
typedef HRESULT(WINAPI* tCoInitializeEx)(LPVOID, DWORD);

/** The entropy DPAPI mixes in: not a secret, it keeps this blob apart from other programs' blobs. */
char kEntropy[] = "SSX 3 PC online sign-in v1";

/** crypt32's two calls, loaded once (0 when crypt32.dll is missing). */
bool Crypt(tProtect* protect, tUnprotect* unprotect)
{
    static HMODULE dll;
    static tProtect p;
    static tUnprotect u;
    if (!dll && (dll = LoadLibraryW(L"crypt32.dll")) != 0) {
        p = (tProtect)(void*)GetProcAddress(dll, "CryptProtectData");
        u = (tUnprotect)(void*)GetProcAddress(dll, "CryptUnprotectData");
    }
    *protect = p;
    *unprotect = u;
    return p && u;
}

/** The browser's thread: COM on it, then ShellExecuteW (the URL, wide, freed here). */
void* OpenMain(void* arg)
{
    wchar_t* url = (wchar_t*)arg;
    HMODULE ole = LoadLibraryW(L"ole32.dll");
    HMODULE shell = LoadLibraryW(L"shell32.dll");
    tCoInitializeEx init = ole ? (tCoInitializeEx)(void*)GetProcAddress(ole, "CoInitializeEx") : 0;
    tShellExecuteW exec = shell ? (tShellExecuteW)(void*)GetProcAddress(shell, "ShellExecuteW") : 0;
    if (init)
        init(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    INT_PTR rc = exec ? (INT_PTR)exec(NULL, L"open", url, NULL, NULL, SW_SHOWNORMAL) : 0;
    if (rc <= 32)
        HostLog("hub", "sign-in page: the browser did not open (%d)", (int)rc);
    free(url);
    return NULL;
}
#endif

/** Reads the stored text (unprotected on Windows) into a heap buffer. @return it (free it with Wipe + free), or 0 */
char* ReadText(const char* path)
{
    unsigned char* data = 0;
    unsigned int size = 0;
    if (SaveFsReadAll(path, &data, &size) != 0 || !data)
        return 0;
#ifdef _WIN32
    tProtect protect;
    tUnprotect unprotect;
    DATA_BLOB in = {size, data}, ent = {(DWORD)strlen(kEntropy), (BYTE*)kEntropy}, out = {0, 0};
    char* text = 0;
    if (Crypt(&protect, &unprotect) && unprotect(&in, NULL, &ent, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &out)) {
        text = (char*)malloc(out.cbData + 1);
        if (text) {
            memcpy(text, out.pbData, out.cbData);
            text[out.cbData] = 0;
        }
        PcHubWipe(out.pbData, (int)out.cbData);
        LocalFree(out.pbData);
    } else {
        HostLog("hub", "%s: not readable for this Windows user (DPAPI): forgotten", path);
    }
    free(data);
    return text;
#else
    struct stat st;
    if (stat(path, &st) != 0 || (st.st_mode & 077)) {
        HostLog("hub", "%s: readable by other users (mode %o): not used, forgotten", path,
                (unsigned)(st.st_mode & 0777));
        PcHubWipe(data, (int)size);
        free(data);
        return 0;
    }
    char* text = (char*)realloc(data, size + 1);
    if (!text) {
        PcHubWipe(data, (int)size);
        free(data);
        return 0;
    }
    text[size] = 0;
    return text;
#endif
}

/** Writes @p text (protected on Windows) to @p path. @return 1 when written */
int WriteText(const char* path, const char* text, int len)
{
    char dir[512];
    snprintf(dir, sizeof dir, "%s/pc", SaveFsRoot());
    SaveFsMkdirs(dir);
#ifdef _WIN32
    tProtect protect;
    tUnprotect unprotect;
    DATA_BLOB in = {(DWORD)len, (BYTE*)text}, ent = {(DWORD)strlen(kEntropy), (BYTE*)kEntropy}, out = {0, 0};
    if (!Crypt(&protect, &unprotect)
        || !protect(&in, L"SSX 3 online sign-in", &ent, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &out)) {
        HostLog("hub", "the sign-in is not stored: DPAPI refused (%lu)", (unsigned long)GetLastError());
        return 0;
    }
    int ok = SaveFsWriteAtomic(path, out.pbData, out.cbData) == 0;
    LocalFree(out.pbData);
    if (!ok)
        HostLog("hub", "%s: not written (%s)", path, SaveFsError());
    return ok;
#else
    char tmp[600];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    unlink(tmp);
    int fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0) {
        HostLog("hub", "%s: not written", tmp);
        return 0;
    }
    int ok = fchmod(fd, 0600) == 0;
    for (int off = 0; ok && off < len;) {
        ssize_t k = write(fd, text + off, (size_t)(len - off));
        ok = k > 0;
        off += ok ? (int)k : 0;
    }
    ok = ok && fsync(fd) == 0;
    ok = (close(fd) == 0) && ok;
    if (!ok || rename(tmp, path) != 0) {
        unlink(tmp);
        HostLog("hub", "%s: not written", path);
        return 0;
    }
    return 1;
#endif
}

} // namespace

void PcHubWipe(void* p, int n)
{
    volatile unsigned char* b = (volatile unsigned char*)p;
    for (int i = 0; b && i < n; i++)
        b[i] = 0;
}

int PcHubStoreLoad(const char* service, char* token, int size)
{
    char path[512];
    Path(path, sizeof path);
    token[0] = 0;
    SaveFsInfo info;
    if (SaveFsStat(path, &info) != 1)
        return 0;
    char* text = ReadText(path);
    if (!text) {
        PcHubStoreForget();
        return 0;
    }
    // "ssx3-session 1\nservice ADDRESS\nrefresh TOKEN\n"
    char* svc = strstr(text, "\nservice ");
    char* ref = strstr(text, "\nrefresh ");
    int ok = !strncmp(text, kHeader, sizeof kHeader - 1) && svc && ref;
    if (ok) {
        svc += 9;
        ref += 9;
        int sl = (int)strcspn(svc, "\r\n"), rl = (int)strcspn(ref, "\r\n");
        if (sl != (int)strlen(service) || strncmp(svc, service, sl) != 0) {
            HostLog("hub", "%s: a sign-in for another service (%.*s): not used", path, sl < 64 ? sl : 64, svc);
            ok = 0;
        } else if (rl <= 0 || rl >= size) {
            ok = 0;
        } else {
            memcpy(token, ref, rl);
            token[rl] = 0;
        }
    }
    PcHubWipe(text, (int)strlen(text));
    free(text);
    if (ok)
        HostLog("hub", "%s: a stored sign-in for %s", path, service);
    return ok;
}

int PcHubStoreSave(const char* service, const char* token)
{
    char path[512];
    Path(path, sizeof path);
    int n = (int)(strlen(kHeader) + strlen(service) + strlen(token) + 32);
    char* text = (char*)malloc(n);
    if (!text)
        return 0;
    int len = snprintf(text, n, "%s\nservice %s\nrefresh %s\n", kHeader, service, token);
    int ok = WriteText(path, text, len);
    PcHubWipe(text, n);
    free(text);
    return ok;
}

void PcHubStoreForget(void)
{
    char path[512];
    Path(path, sizeof path);
    SaveFsInfo info;
    if (SaveFsStat(path, &info) == 1) {
        SaveFsRemove(path);
        HostLog("hub", "%s: the stored sign-in is forgotten", path);
    }
}

int PcHubStoreOpenUrl(const char* url)
{
    const char* hidden = getenv("SSX3_HIDDEN");
    if (!url || (strncmp(url, "http://", 7) != 0 && strncmp(url, "https://", 8) != 0))
        return 0;
    if (hidden && hidden[0] && strcmp(hidden, "0") != 0) {
        HostLog("hub", "sign-in page: not opened (a hidden run)");
        return 0;
    }
#ifdef _WIN32
    int n = MultiByteToWideChar(CP_UTF8, 0, url, -1, NULL, 0);
    wchar_t* w = n > 0 ? (wchar_t*)malloc(sizeof(wchar_t) * n) : 0;
    if (!w || !MultiByteToWideChar(CP_UTF8, 0, url, -1, w, n)) {
        free(w);
        return 0;
    }
    pthread_t t;
    if (pthread_create(&t, NULL, OpenMain, w) != 0) {
        free(w);
        return 0;
    }
    pthread_detach(t);
    HostLog("hub", "sign-in page: the browser opens it");
    return 1;
#else
    HostLog("hub", "sign-in page: not opened on Linux (open it by hand)");
    return 0;
#endif
}
