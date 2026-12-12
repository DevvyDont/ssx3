// Host platform layer: disc.ini (round TP; discini.h has the design). Never compiled by the PS2 build.
#include "discini.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hostlog.h"
#include "savefs.h"

/** disc.ini's path into @p out. */
static void IniPath(char* out, int cap)
{
    snprintf(out, cap, "%s" SAVEFS_SEP "disc.ini", SaveFsRoot());
}

/** disc.ini's text (malloc'd, 0-terminated), or 0 when there is none. */
static char* ReadIni(void)
{
    char path[kSaveFsPathMax];
    unsigned char* data = 0;
    unsigned int size = 0;
    char* text;
    IniPath(path, sizeof path);
    if (SaveFsReadAll(path, &data, &size) || !(text = (char*)malloc(size + 1))) {
        free(data);
        return 0;
    }
    memcpy(text, data, size);
    text[size] = 0;
    free(data);
    return text;
}

/** When line @p s (no line end) sets @p key: its value (spaces trimmed, in place). Else 0. */
static char* ValueOf(char* s, const char* key)
{
    size_t k = strlen(key), n;
    while (*s == ' ' || *s == '\t')
        s++;
    if (strncmp(s, key, k))
        return 0;
    s += k;
    while (*s == ' ' || *s == '\t')
        s++;
    if (*s != '=')
        return 0;
    s++;
    while (*s == ' ' || *s == '\t')
        s++;
    n = strlen(s);
    while (n && (s[n - 1] == '\r' || s[n - 1] == ' ' || s[n - 1] == '\t'))
        s[--n] = 0;
    return s;
}

int PlatDiscIniGet(const char* key, char* out, int cap)
{
    char* text = ReadIni();
    int found = 0;
    for (char* s = text; s && *s && !found;) {
        char* next = strchr(s, '\n');
        char* v;
        if (next)
            *next++ = 0;
        if ((v = ValueOf(s, key)) != 0 && *v && (int)strlen(v) < cap) {
            memcpy(out, v, strlen(v) + 1);
            found = 1;
        }
        s = next;
    }
    free(text);
    return found;
}

int PlatDiscIniSet(const char* key, const char* value)
{
    char path[kSaveFsPathMax];
    char* text = ReadIni();
    size_t cap = (text ? strlen(text) : 0) + strlen(key) + strlen(value) + 512, n = 0;
    char* out = (char*)malloc(cap);
    int done = 0, ok;
    if (!out) {
        free(text);
        return 0;
    }
    if (!text)
        n += snprintf(out + n, cap - n, "; SSX 3: the disc images the game reads (iso_path: SSX 3; tricky_path, "
                      "ssx_path: the Track Packs' discs).\n; Change a path here, or delete this file to be asked "
                      "again.\n");
    for (char* s = text; s && *s;) {
        char* next = strchr(s, '\n');
        char line[2048];
        if (next)
            *next++ = 0;
        snprintf(line, sizeof line, "%s", s);
        if (ValueOf(line, key)) {
            if (!done)
                n += snprintf(out + n, cap - n, "%s = %s\n", key, value);
            done = 1;
        } else {
            size_t len = strlen(s);
            while (len && s[len - 1] == '\r')
                len--;
            n += snprintf(out + n, cap - n, "%.*s\n", (int)len, s);
        }
        s = next;
    }
    if (!done)
        n += snprintf(out + n, cap - n, "%s = %s\n", key, value);
    IniPath(path, sizeof path);
    SaveFsMkdirs(SaveFsRoot());
    ok = SaveFsWriteAtomic(path, out, (unsigned int)n) == 0;
    if (!ok)
        HostLog("disc", "cannot write %s: %s", path, SaveFsError());
    free(out);
    free(text);
    return ok;
}
