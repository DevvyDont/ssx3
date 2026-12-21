// pc/hub/hubstore.cpp: round H5's stored sign-in and the sign-in page's browser (pc/hub/hubstore.h; docs/online/HUB.md
// section 16). Host build only.
//
// Windows: advapi32.dll (CredWriteW / CredReadW / CredDeleteW / CredFree: the sign-in in Windows Credential Manager
// since round LT; crypt32's CryptProtectData / CryptUnprotectData before, which with WinHTTP is the pair infostealers
// use: docs/port/ANTIVIRUS.md 4), shell32.dll (ShellExecuteW) and ole32.dll (CoInitializeEx, which ShellExecute wants
// on its thread), linked since round DF (they were loaded at their first use before: LoadLibrary with GetProcAddress
// weighs with antivirus heuristics; docs/port/WIN32.md).
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hubstore.h"

#ifdef _WIN32
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#if PC_HUB_OWN_SIGNIN
#include <wincred.h>
#endif
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"

namespace {

#ifdef _WIN32
/** The browser's thread: COM on it, then ShellExecuteW (the URL, wide, freed here). */
void* OpenMain(void* arg)
{
    wchar_t* url = (wchar_t*)arg;
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    INT_PTR rc = (INT_PTR)ShellExecuteW(NULL, L"open", url, NULL, NULL, SW_SHOWNORMAL);
    if (rc <= 32)
        HostLog("hub", "sign-in page: the browser did not open (%d)", (int)rc);
    free(url);
    return NULL;
}
#endif

#if PC_HUB_OWN_SIGNIN
const char kHeader[] = "ssx3-session 1";

void Path(char* path, int n)
{
    snprintf(path, n, "%s/pc/online_session.bin", SaveFsRoot());
}

#ifdef _WIN32
/**
 * The credential's target name (round LT): "SSX3+ online sign-in " and 16 hex digits of the save folder's path
 * (FNV-1a 64 of its UTF-8 bytes, ASCII lower-cased, '/' as '\\', no trailing separator), so that each save folder
 * (SSX3_SAVE_DIR, a test's APPDATA) keeps a sign-in of its own, as the file inside it did. Not a secret.
 */
void Target(wchar_t* out, int n)
{
    unsigned long long h = 14695981039346656037ULL;
    const char* root = SaveFsRoot();
    int len = (int)strlen(root);
    while (len > 0 && (root[len - 1] == '\\' || root[len - 1] == '/'))
        len--;
    for (int i = 0; i < len; i++) {
        unsigned char c = (unsigned char)root[i];
        c = c == '/' ? '\\' : c >= 'A' && c <= 'Z' ? (unsigned char)(c + 32) : c;
        h = (h ^ c) * 1099511628211ULL;
    }
    _snwprintf(out, n, L"SSX3+ online sign-in %08lx%08lx", (unsigned long)(h >> 32), (unsigned long)h);
    out[n - 1] = 0;
}

#endif

#ifdef _WIN32
/**
 * The sign-in file of the versions before round LT (<save folder>\\pc\\online_session.bin, under DPAPI): removed
 * unread, so the game imports no crypt32 (the player signs in once more; its refresh token expires on the hub).
 */
void DropOldFile(void)
{
    char path[512];
    Path(path, sizeof path);
    SaveFsInfo info;
    if (SaveFsStat(path, &info) == 1) {
        SaveFsRemove(path);
        HostLog("hub", "%s: the earlier versions' sign-in file is removed unread (sign in once more)", path);
    }
}

/** Reads the stored text from Credential Manager into a heap buffer. @return it (Wipe + free it), or 0 when none is
 * stored (one that can't be read is forgotten) */
char* ReadText(void)
{
    wchar_t target[64];
    Target(target, 64);
    PCREDENTIALW c = 0;
    if (!CredReadW(target, CRED_TYPE_GENERIC, 0, &c)) {
        DWORD e = GetLastError();
        if (e != ERROR_NOT_FOUND) {
            HostLog("hub", "the stored sign-in is not readable (Credential Manager: %lu): forgotten", (unsigned long)e);
            CredDeleteW(target, CRED_TYPE_GENERIC, 0);
        }
        return 0;
    }
    char* text = (char*)malloc(c->CredentialBlobSize + 1);
    if (text) {
        memcpy(text, c->CredentialBlob, c->CredentialBlobSize);
        text[c->CredentialBlobSize] = 0;
    }
    PcHubWipe(c->CredentialBlob, (int)c->CredentialBlobSize);
    CredFree(c);
    return text;
}

/** Writes @p text to Credential Manager (a generic credential, this PC only). @return 1 when written */
int WriteText(const char* text, int len)
{
    wchar_t target[64];
    Target(target, 64);
    CREDENTIALW c;
    memset(&c, 0, sizeof c);
    c.Type = CRED_TYPE_GENERIC;
    c.TargetName = target;
    c.Comment = (LPWSTR)L"SSX3+: the online sign-in (a refresh token); signing out removes it";
    c.CredentialBlobSize = (DWORD)len;
    c.CredentialBlob = (LPBYTE)text;
    c.Persist = CRED_PERSIST_LOCAL_MACHINE;
    c.UserName = (LPWSTR)L"SSX3+";
    if (!CredWriteW(&c, 0)) {
        HostLog("hub", "the sign-in is not stored (Credential Manager: %lu)", (unsigned long)GetLastError());
        return 0;
    }
    return 1;
}
#else
/** Reads the stored file into a heap buffer. @return it (Wipe + free it), or 0 (none, or not usable: forgotten) */
char* ReadText(void)
{
    char path[512];
    Path(path, sizeof path);
    SaveFsInfo info;
    if (SaveFsStat(path, &info) != 1)
        return 0;
    unsigned char* data = 0;
    unsigned int size = 0;
    if (SaveFsReadAll(path, &data, &size) != 0 || !data) {
        PcHubStoreForget();
        return 0;
    }
    struct stat st;
    if (stat(path, &st) != 0 || (st.st_mode & 077)) {
        HostLog("hub", "%s: readable by other users (mode %o): not used, forgotten", path,
                (unsigned)(st.st_mode & 0777));
        PcHubWipe(data, (int)size);
        free(data);
        PcHubStoreForget();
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
}

/** Writes @p text to the file, owner-only (a 0600 temporary, then renamed). @return 1 when written */
int WriteText(const char* text, int len)
{
    char path[512], dir[512];
    Path(path, sizeof path);
    snprintf(dir, sizeof dir, "%s/pc", SaveFsRoot());
    SaveFsMkdirs(dir);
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
}
#endif

/** Where the sign-in is kept, for the log. */
const char* Where(void)
{
#ifdef _WIN32
    return "Credential Manager";
#else
    static char path[512];
    Path(path, sizeof path);
    return path;
#endif
}

#endif /* PC_HUB_OWN_SIGNIN */

} // namespace

void PcHubWipe(void* p, int n)
{
    volatile unsigned char* b = (volatile unsigned char*)p;
    for (int i = 0; b && i < n; i++)
        b[i] = 0;
}

#if PC_HUB_OWN_SIGNIN
int PcHubStoreLoad(const char* service, char* token, int size)
{
    token[0] = 0;
#ifdef _WIN32
    DropOldFile();
#endif
    char* text = ReadText();
    if (!text)
        return 0;
    // "ssx3-session 1\nservice ADDRESS\nrefresh TOKEN\n"
    char* svc = strstr(text, "\nservice ");
    char* ref = strstr(text, "\nrefresh ");
    int ok = !strncmp(text, kHeader, sizeof kHeader - 1) && svc && ref;
    if (ok) {
        svc += 9;
        ref += 9;
        int sl = (int)strcspn(svc, "\r\n"), rl = (int)strcspn(ref, "\r\n");
        if (sl != (int)strlen(service) || strncmp(svc, service, sl) != 0) {
            HostLog("hub", "%s: a sign-in for another service (%.*s): not used", Where(), sl < 64 ? sl : 64, svc);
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
        HostLog("hub", "%s: a stored sign-in for %s", Where(), service);
    return ok;
}

int PcHubStoreSave(const char* service, const char* token)
{
    int n = (int)(strlen(kHeader) + strlen(service) + strlen(token) + 32);
    char* text = (char*)malloc(n);
    if (!text)
        return 0;
    int len = snprintf(text, n, "%s\nservice %s\nrefresh %s\n", kHeader, service, token);
    int ok = WriteText(text, len);
    PcHubWipe(text, n);
    free(text);
    return ok;
}

void PcHubStoreForget(void)
{
#ifdef _WIN32
    wchar_t target[64];
    Target(target, 64);
    if (CredDeleteW(target, CRED_TYPE_GENERIC, 0))
        HostLog("hub", "Credential Manager: the stored sign-in is forgotten");
    DropOldFile();
#else
    char path[512];
    Path(path, sizeof path);
    SaveFsInfo info;
    if (SaveFsStat(path, &info) == 1) {
        SaveFsRemove(path);
        HostLog("hub", "%s: the stored sign-in is forgotten", path);
    }
#endif
}

#else /* !PC_HUB_OWN_SIGNIN: a release keeps no sign-in (round AV3: the launcher's) */

int PcHubStoreLoad(const char*, char* token, int)
{
    token[0] = 0;
    return 0;
}

int PcHubStoreSave(const char*, const char*)
{
    return 0;
}

void PcHubStoreForget(void) {}

#endif /* PC_HUB_OWN_SIGNIN */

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
