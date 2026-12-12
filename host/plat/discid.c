// Host platform layer: which PS2 disc an image holds (round TP; discid.h has the design). Never compiled by the PS2
// build.
#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64    // a DVD image passes 2 GB

#include "discid.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

#define USER 2048

/** An open image: its handle, size and sector layout. */
typedef struct {
#ifdef _WIN32
    HANDLE h;
#else
    int fd;
#endif
    unsigned long long size;
    unsigned int sector, offset;    // the sector's size and its user data's offset
} Image;

static int Open(Image* img, const char* path, char* why, int cap)
{
#ifdef _WIN32
    int n = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);
    wchar_t* w = n > 0 ? (wchar_t*)malloc(n * sizeof(wchar_t)) : 0;
    LARGE_INTEGER size;
    if (w)
        MultiByteToWideChar(CP_UTF8, 0, path, -1, w, n);
    img->h = w ? CreateFileW(w, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL)
               : INVALID_HANDLE_VALUE;
    free(w);
    if (img->h == INVALID_HANDLE_VALUE) {
        DWORD e = GetLastError();
        snprintf(why, cap, "%s", e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND ? "The file is not there."
                 : e == ERROR_SHARING_VIOLATION ? "Another program has the file open."
                                                : "The file cannot be opened.");
        return 0;
    }
    if (!GetFileSizeEx(img->h, &size)) {
        CloseHandle(img->h);
        snprintf(why, cap, "The file's size cannot be read.");
        return 0;
    }
    img->size = (unsigned long long)size.QuadPart;
#else
    off_t end;
    img->fd = open(path, O_RDONLY | O_CLOEXEC);
    if (img->fd < 0) {
        snprintf(why, cap, "%s", errno == ENOENT ? "The file is not there." : "The file cannot be opened.");
        return 0;
    }
    end = lseek(img->fd, 0, SEEK_END);     // not fstat: -malign-double moves struct stat's 64-bit fields
    if (end < 0) {
        close(img->fd);
        snprintf(why, cap, "The file's size cannot be read.");
        return 0;
    }
    img->size = (unsigned long long)end;
#endif
    return 1;
}

static void Close(Image* img)
{
#ifdef _WIN32
    CloseHandle(img->h);
#else
    close(img->fd);
#endif
}

/** Reads @p n bytes at byte @p at. @return 1, or 0 (a short read included) */
static int ReadAt(Image* img, void* buf, unsigned int n, unsigned long long at)
{
    unsigned int got = 0;
    while (got < n) {
#ifdef _WIN32
        OVERLAPPED ov;
        DWORD k = 0;
        memset(&ov, 0, sizeof ov);
        ov.Offset = (DWORD)(at + got);
        ov.OffsetHigh = (DWORD)((at + got) >> 32);
        if (!ReadFile(img->h, (char*)buf + got, n - got, &k, &ov) || k == 0)
            return 0;
#else
        ssize_t k = pread(img->fd, (char*)buf + got, n - got, (off_t)(at + got));
        if (k <= 0)
            return 0;
#endif
        got += (unsigned int)k;
    }
    return 1;
}

/** Reads user sector @p lsn (2048 bytes). @return 1, or 0 */
static int Sector(Image* img, unsigned int lsn, unsigned char* buf)
{
    return ReadAt(img, buf, USER, (unsigned long long)lsn * img->sector + img->offset);
}

static unsigned int Le32(const unsigned char* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int)p[3] << 24);
}

/**
 * Finds @p name (upper case, no version) in the directory whose record is @p rec (34+ bytes); @p out receives its
 * record's extent and size. @return 1, or 0
 */
static int Lookup(Image* img, const unsigned char* rec, const char* name, unsigned int* lsn, unsigned int* size)
{
    unsigned int at = Le32(rec + 2), len = Le32(rec + 10), done;
    unsigned char buf[USER];
    size_t want = strlen(name);
    if (len > 64u * USER)                       // a directory of more than 64 sectors: not a game disc's root
        len = 64u * USER;
    for (done = 0; done < len; done += USER) {
        unsigned int p = 0;
        if (!Sector(img, at + done / USER, buf))
            return 0;
        while (p + 33 < USER && buf[p]) {
            unsigned int n = buf[p], nl = buf[p + 32], k;
            if (p + n > USER || 33 + nl > n)
                break;
            for (k = 0; k < nl && buf[p + 33 + k] != ';'; k++)
                ;
            if (k == want) {
                unsigned int i;
                for (i = 0; i < k && toupper(buf[p + 33 + i]) == (unsigned char)name[i]; i++)
                    ;
                if (i == k) {
                    *lsn = Le32(buf + p + 2);
                    *size = Le32(buf + p + 10);
                    return 1;
                }
            }
            p += n;
        }
    }
    return 0;
}

/** 1 when "DATA/MODELS/<file>" is on the image (any case). */
static int HasModel(Image* img, const unsigned char* root, const char* file)
{
    unsigned char rec[34];
    unsigned int lsn, size;
    if (!Lookup(img, root, "DATA", &lsn, &size))
        return 0;
    memset(rec, 0, sizeof rec);
    memcpy(rec + 2, &lsn, 4), memcpy(rec + 10, &size, 4);     // little-endian host: Le32's layout
    if (!Lookup(img, rec, "MODELS", &lsn, &size))
        return 0;
    memcpy(rec + 2, &lsn, 4), memcpy(rec + 10, &size, 4);
    return Lookup(img, rec, file, &lsn, &size);
}

/** The kind of compressed file @p head is ("a CHD" ...), or 0. */
static const char* Compressed(const unsigned char* head, unsigned int n)
{
    static const struct { const char* magic; unsigned int len; const char* kind; } kMagic[] = {
        {"MComprHD", 8, "a CHD"}, {"CISO", 4, "a CSO"}, {"ZISO", 4, "a ZSO"}, {"\x1f\x8b", 2, "a gzip file"},
        {"7z\xbc\xaf\x27\x1c", 6, "a 7-Zip archive"}, {"PK\x03\x04", 4, "a zip archive"},
        {"Rar!\x1a\x07", 6, "a RAR archive"}, {"ECM", 4, "an ECM file"}};
    for (unsigned int i = 0; i < sizeof kMagic / sizeof kMagic[0]; i++)
        if (n >= kMagic[i].len && !memcmp(head, kMagic[i].magic, kMagic[i].len))
            return kMagic[i].kind;
    return 0;
}

static int EndsWith(const char* s, const char* tail)
{
    size_t n = strlen(s), k = strlen(tail);
    if (n < k)
        return 0;
    for (size_t i = 0; i < k; i++)
        if (tolower((unsigned char)s[n - k + i]) != tail[i])
            return 0;
    return 1;
}

int PlatDiscCueImage(const char* cue, char* out, int cap)
{
    snprintf(out, cap, "%s", cue);
    if (!EndsWith(cue, ".cue"))
        return 0;
    Image img;
    char why[64], text[4096];
    if (!Open(&img, cue, why, sizeof why))
        return 0;
    unsigned int n = img.size < sizeof text - 1 ? (unsigned int)img.size : sizeof text - 1;
    int ok = ReadAt(&img, text, n, 0);
    Close(&img);
    if (!ok)
        return 0;
    text[n] = 0;
    for (char* line = text; line && *line;) {
        char* next = strpbrk(line, "\r\n");
        if (next)
            *next++ = 0;
        while (*line == ' ' || *line == '\t')
            line++;
        if (!strncmp(line, "FILE", 4) && (line[4] == ' ' || line[4] == '\t')) {
            char name[512];
            const char* v = line + 5;
            while (*v == ' ' || *v == '\t')
                v++;
            if (*v == '"') {
                const char* end = strchr(v + 1, '"');
                if (!end)
                    return 0;
                snprintf(name, sizeof name, "%.*s", (int)(end - v - 1), v + 1);
            } else {
                snprintf(name, sizeof name, "%.*s", (int)strcspn(v, " \t"), v);
            }
            const char* slash = strrchr(cue, '/');
#ifdef _WIN32
            const char* back = strrchr(cue, '\\');
            if (!slash || (back && back > slash))
                slash = back;
#endif
            if (strchr(name, '/') || strchr(name, '\\') || !slash)
                snprintf(out, cap, "%s", name);
            else
                snprintf(out, cap, "%.*s%s", (int)(slash - cue + 1), cue, name);
            return 1;
        }
        line = next;
    }
    return 0;
}

int PlatDiscIdentify(const char* path, PlatDiscId* out, char* why, int cap)
{
    static const unsigned int kLayout[3][2] = {{2048, 0}, {2352, 24}, {2352, 16}};
    char file[1024];
    unsigned char head[16], pvd[USER], cnf[USER];
    Image img;
    unsigned int lsn, size, i;
    memset(out, 0, sizeof *out);
    if (EndsWith(path, ".cue") && !PlatDiscCueImage(path, file, sizeof file)) {
        snprintf(why, cap, "The .cue file names no disc image.");
        return 0;
    }
    if (!EndsWith(path, ".cue"))
        snprintf(file, sizeof file, "%s", path);
    if (!Open(&img, file, why, cap))
        return 0;
    if (ReadAt(&img, head, sizeof head, 0) && Compressed(head, sizeof head)) {
        snprintf(why, cap, "This is %s: unpack it to an .iso (or a .bin) first.", Compressed(head, sizeof head));
        Close(&img);
        return 0;
    }
    for (i = 0; i < 3; i++) {
        img.sector = kLayout[i][0], img.offset = kLayout[i][1];
        if (Sector(&img, 16, pvd) && pvd[0] == 1 && !memcmp(pvd + 1, "CD001", 5))
            break;
    }
    if (i == 3) {
        snprintf(why, cap, "This file is not a disc image (no ISO 9660 volume in it).");
        Close(&img);
        return 0;
    }
    out->sector = (int)img.sector;
    if (img.size < (unsigned long long)Le32(pvd + 80) * img.sector) {
        snprintf(why, cap, "The disc image is incomplete: only %llu of its %llu MB are there.", img.size >> 20,
                 ((unsigned long long)Le32(pvd + 80) * img.sector) >> 20);
        Close(&img);
        return 0;
    }
    if (!Lookup(&img, pvd + 156, "SYSTEM.CNF", &lsn, &size) || !Sector(&img, lsn, cnf)) {
        snprintf(why, cap, "This disc image is not a PS2 game (it has no SYSTEM.CNF).");
        Close(&img);
        return 0;
    }
    cnf[size < USER ? size : USER - 1] = 0;
    for (char* line = (char*)cnf; line && *line;) {
        char* next = strpbrk(line, "\r\n");
        if (next)
            *next++ = 0;
        while (*line == ' ' || *line == '\t')
            line++;
        if (!strncmp(line, "BOOT2", 5)) {
            const char* v = strrchr(line, '\\');
            v = v ? v + 1 : strchr(line, ':') ? strchr(line, ':') + 1 : line + 5;
            snprintf(out->serial, sizeof out->serial, "%.*s", (int)strcspn(v, "; \t"), v);
            for (char* c = out->serial; *c; c++)
                *c = (char)toupper((unsigned char)*c);
        }
        line = next;
    }
    out->game = HasModel(&img, pvd + 156, "GARI.BIG") ? kPlatDiscTricky
                : HasModel(&img, pvd + 156, "WARMUP.BIG") ? kPlatDiscSsx : 0;
    Close(&img);
    if (!out->serial[0]) {
        snprintf(why, cap, "This disc image's SYSTEM.CNF names no boot file.");
        return 0;
    }
    return 1;
}
