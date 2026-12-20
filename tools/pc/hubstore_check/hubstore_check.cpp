// tools/pc/hubstore_check/hubstore_check.cpp: round LT's check of pc/hub/hubstore.cpp, the stored sign-in (Windows:
// Credential Manager; Linux: the 0600 file), built and run by hubstore_check.sh with SSX3_SAVE_DIR at a scratch
// folder. Each mode is one process (SaveFsRoot reads the folder once): the driver runs them in order. Prints PASS /
// FAIL lines; exit 0 when all of a mode's pass. The token is made up per run; the check only reads, writes and
// deletes the credential of its own scratch save folder (its target name), never another, and never lists them.
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <wincred.h>
#else
#include <sys/stat.h>
#endif

#include "../../../host/plat/savefs.h"
#include "../../../pc/hub/hubstore.h"

namespace {

char gLog[65536];
int gFails;

void Check(int ok, const char* what)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    gFails += !ok;
}

/** The old file's path, as the earlier versions wrote it. */
void OldFile(char* out, int n)
{
    snprintf(out, n, "%s/pc/online_session.bin", SaveFsRoot());
}

int Exists(const char* path)
{
    SaveFsInfo info;
    return SaveFsStat(path, &info) == 1;
}

#ifdef _WIN32
/** The target name hubstore.cpp derives (re-derived here: the check pins the rule). */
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

/** This folder's credential, read directly: 1 with its blob holding @p token (or any blob when null), 0 when there
 * is none, -1 otherwise. */
int CredHolds(const char* token)
{
    wchar_t t[64];
    Target(t, 64);
    PCREDENTIALW c = 0;
    if (!CredReadW(t, CRED_TYPE_GENERIC, 0, &c))
        return GetLastError() == ERROR_NOT_FOUND ? 0 : -1;
    int ok = c->Persist == CRED_PERSIST_LOCAL_MACHINE && c->UserName && !wcscmp(c->UserName, L"SSX3+");
    if (token) {
        size_t n = strlen(token);
        ok = ok && c->CredentialBlobSize > n;
        int found = 0;
        for (DWORD i = 0; ok && !found && i + n <= c->CredentialBlobSize; i++)
            found = !memcmp(c->CredentialBlob + i, token, n);
        ok = ok && found;
    }
    CredFree(c);
    return ok ? 1 : -1;
}
#endif

} // namespace

extern "C" void HostLog(const char* module, const char* fmt, ...)
{
    char line[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    fprintf(stderr, "[%s] %s\n", module, line);
    strncat(gLog, line, sizeof gLog - strlen(gLog) - 2);
    strcat(gLog, "\n");
}

extern "C" void HostFatal(const char* module, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "[%s] FATAL: ", module);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    exit(3);
}

/**
 * hubstore_check MODE TOKEN SERVICE, MODE one of: store (none stored; the old file removed unread; stored, read back,
 * another service refused), other (another save folder sees none), reload (stored across processes; forgotten:
 * none left), clear (forget only: the driver's clean-up).
 */
int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    const char *mode = argv[1], *tok = argv[2], *svc = argv[3];
    char got[kPcHubTokenMax], old[600];
    OldFile(old, sizeof old);
    if (!strcmp(mode, "store")) {
        Check(PcHubStoreLoad(svc, got, sizeof got) == 0 && !got[0], "nothing stored at first");
        char dir[600];
        snprintf(dir, sizeof dir, "%s/pc", SaveFsRoot());
        SaveFsMkdirs(dir);
        const unsigned char blob[] = "an earlier version's DPAPI blob";
        Check(SaveFsWriteAtomic(old, blob, sizeof blob) == 0 && Exists(old), "the old file planted");
        Check(PcHubStoreLoad(svc, got, sizeof got) == 0, "the old file is not read as a sign-in");
#ifdef _WIN32
        Check(!Exists(old) && strstr(gLog, "removed unread") != 0, "the old file is removed unread");
#else
        SaveFsRemove(old);                          // Linux keeps one it can't use (as before round LT)
#endif
        Check(PcHubStoreSave(svc, tok) == 1, "stored");
        Check(PcHubStoreLoad(svc, got, sizeof got) == 1 && !strcmp(got, tok), "read back");
        Check(PcHubStoreLoad("other.invalid:1", got, sizeof got) == 0, "another service's sign-in is not used");
#ifdef _WIN32
        Check(CredHolds(tok) == 1, "Credential Manager holds it: this folder's target, user SSX3+, this PC only");
        Check(!Exists(old), "no file in the save folder");
#else
        struct stat st;
        Check(stat(old, &st) == 0 && (st.st_mode & 0777) == 0600, "Linux: the file is 0600");
#endif
    } else if (!strcmp(mode, "other")) {
        Check(PcHubStoreLoad(svc, got, sizeof got) == 0, "another save folder sees no sign-in");
#ifdef _WIN32
        Check(CredHolds(0) == 0, "and has no credential");
#endif
    } else if (!strcmp(mode, "reload")) {
        Check(PcHubStoreLoad(svc, got, sizeof got) == 1 && !strcmp(got, tok), "stored across processes");
        PcHubStoreForget();
        Check(PcHubStoreLoad(svc, got, sizeof got) == 0, "forgotten: none stored");
#ifdef _WIN32
        Check(CredHolds(0) == 0, "forgotten: no credential left");
#else
        Check(!Exists(old), "forgotten: no file left");
#endif
    } else if (!strcmp(mode, "clear")) {
        PcHubStoreForget();
    } else {
        return 2;
    }
    Check(strstr(gLog, tok) == 0, "the token is never logged");
    return gFails ? 1 : 0;
}
