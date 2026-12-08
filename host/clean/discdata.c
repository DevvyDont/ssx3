// Host platform layer, clean builds only: the game's data from the player's own disc (notes/online/ALPHA.md section 2,
// round CL; docs/port/HOSTDATA.md, "Clean builds"). tools/pc/host_build.py compiles host/clean/ only with --clean.
//
// A clean build holds no bytes of the retail ELF. host_build.py --clean links hostdata.o and vutext.o with every byte
// run that came from the ELF replaced by zeros (their pointer words stay: link addresses, not disc bytes), plus
// discdata_recipe.o: one record per zeroed run (where it goes, its retail address, its length), the BLAKE2b-256 of
// the bytes the runs hold, and the range of hostdata's read-only labels. Before any game constructor runs (priority
// 103: after plat/hwmap.c's windows at 101 and plat/mem.c's arena at 102; tools/pc/ctor_order.py fails the build
// when an earlier constructor reaches a hostdata or vutext label), DiscDataFill:
// 1. finds the disc image: SSX3_ISO, else iso_path in disc.ini in the save folder (SaveFsRoot: %APPDATA%\SSX3), else,
//    on Windows, asks for it (a message box, then the common file dialog; both synchronous, before main). Linux (the
//    race server) takes SSX3_ISO only;
// 2. checks it: an uncompressed, complete ISO 9660 image whose root holds SLUS_207.72 with the decomp's sha1;
// 3. copies each run from that ELF into place (its retail address through the ELF's program headers; the read-only
//    labels' pages are made writable for the copy, then read-only again), and checks the BLAKE2b of what it copied;
// 4. sets SSX3_ISO to the image for the rest of the run (plat/cdvd.c, plat/audio.c and pc/net/datahash.cpp read it).
// Nothing from the disc is written to the player's PC: the ELF is read again at every start (a few milliseconds).
// Every failure is fatal: a message box on Windows (unless SSX3_HIDDEN), "[disc] FATAL: ..." on stderr, exit code 3.
//
// Test switches (hidden runs: notes/online/ALPHA.md 2.4): SSX3_DISC_PICK=PATH answers the file dialog once (cancel:
// the player cancels), and with SSX3_HIDDEN the message boxes go to stderr only; SSX3_DISC_HASHES=FILE writes one line
// per run after the fill ("index vaddr size blake2b-64"; tools/pc/clean_check.py --hashes compares them with a
// default build's bytes). Neither writes disc bytes.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64    // a DVD image passes 2 GB

#include "../plat/hostlog.h"
#include "../plat/logfile.h"
#include "../plat/savefs.h"

#include <monocypher.h>

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#include <objbase.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

#define SECTOR 2048
#define ELF_NAME "SLUS_207.72"
#define ELF_SHA1 "77114dfd1205eaccf1ccc18c5f9650097fa78bd8"   // the decomp's (ssx3/README.md, config/checksum.sha1)
#define ELF_MAX (16u << 20)
#define EXIT_DISC 3

/** One zeroed run of a clean build (host_build.py's discdata_recipe.s; i386: 12 bytes). */
typedef struct {
    unsigned char* host;    ///< where the run goes: a hostdata / vutext label + offset (a link-time address)
    unsigned int vaddr;     ///< its retail address (the PS2's)
    unsigned int size;      ///< its length in bytes
} sDiscRun;

extern const sDiscRun HostDiscRecipe[];
extern const unsigned int HostDiscRecipeCount;     ///< records in HostDiscRecipe
extern const unsigned int HostDiscRecipeBytes;     ///< their sizes' sum
extern const unsigned char HostDiscRecipeHash[32]; ///< BLAKE2b-256 of the runs' retail bytes, in record order
extern unsigned char* const HostDiscRodata[2];     ///< hostdata's read-only labels: [first, end), or 0, 0

typedef char sDiscRunIsI386[sizeof(sDiscRun) == 12 ? 1 : -1];

/** What CheckImage found wrong. */
enum { kDiscOk, kDiscOpen, kDiscCompressed, kDiscNotDvd, kDiscTruncated, kDiscNoElf, kDiscRevision, kDiscRead };

static int Hidden(void)
{
    const char* h = getenv("SSX3_HIDDEN");
    return h && *h && strcmp(h, "0");
}

// ---- SHA-1 (FIPS 180-4), for the ELF's check ----------------------------------------------------------------------

static unsigned int Rol(unsigned int x, int k)
{
    return (x << k) | (x >> (32 - k));
}

static void Sha1Block(unsigned int h[5], const unsigned char* p)
{
    unsigned int w[80], a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
    int i;
    for (i = 0; i < 16; i++)
        w[i] = (unsigned int)p[4 * i] << 24 | (unsigned int)p[4 * i + 1] << 16 | (unsigned int)p[4 * i + 2] << 8
             | p[4 * i + 3];
    for (; i < 80; i++)
        w[i] = Rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    for (i = 0; i < 80; i++) {
        unsigned int f, k, t;
        if (i < 20)
            f = (b & c) | (~b & d), k = 0x5A827999u;
        else if (i < 40)
            f = b ^ c ^ d, k = 0x6ED9EBA1u;
        else if (i < 60)
            f = (b & c) | (b & d) | (c & d), k = 0x8F1BBCDCu;
        else
            f = b ^ c ^ d, k = 0xCA62C1D6u;
        t = Rol(a, 5) + f + e + k + w[i];
        e = d, d = c, c = Rol(b, 30), b = a, a = t;
    }
    h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e;
}

/** The sha1 of @p n bytes at @p p, as 40 lower-case hex digits in @p hex. */
static void Sha1Hex(const unsigned char* p, unsigned int n, char hex[41])
{
    unsigned int h[5] = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};
    unsigned char tail[128];
    unsigned long long bits = (unsigned long long)n * 8;
    unsigned int full = n & ~63u, rest = n - full, len = rest < 56 ? 64 : 128, i;
    for (i = 0; i < full; i += 64)
        Sha1Block(h, p + i);
    memset(tail, 0, sizeof tail);
    memcpy(tail, p + full, rest);
    tail[rest] = 0x80;
    for (i = 0; i < 8; i++)
        tail[len - 1 - i] = (unsigned char)(bits >> (8 * i));
    for (i = 0; i < len; i += 64)
        Sha1Block(h, tail + i);
    for (i = 0; i < 5; i++)
        snprintf(hex + 8 * i, 9, "%08x", h[i]);
}

// ---- the image file -----------------------------------------------------------------------------------------------

typedef struct {
#ifdef _WIN32
    HANDLE h;
#else
    int fd;
#endif
    unsigned long long size;
} sImage;

#ifdef _WIN32
/** UTF-8 @p s as a malloc'd UTF-16 string (0 on failure). */
static wchar_t* Widen(const char* s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t* w = n > 0 ? (wchar_t*)malloc(n * sizeof(wchar_t)) : 0;
    if (w && MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n) != n) {
        free(w);
        w = 0;
    }
    return w;
}

/** UTF-16 @p w as UTF-8 in @p out (@p cap bytes): 0, or -1 when it does not fit. */
static int Narrow(const wchar_t* w, char* out, int cap)
{
    return WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, NULL, NULL) > 0 ? 0 : -1;
}
#endif

/** Opens @p path (UTF-8) read-only: 0, or -1 with the reason in @p why. */
static int ImageOpen(sImage* img, const char* path, char* why, size_t cap)
{
#ifdef _WIN32
    LARGE_INTEGER size;
    wchar_t* w = Widen(path);
    img->h = w ? CreateFileW(w, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL)
               : INVALID_HANDLE_VALUE;
    free(w);
    if (img->h == INVALID_HANDLE_VALUE) {
        DWORD e = GetLastError();
        snprintf(why, cap, "%s", e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND ? "the file does not exist"
                 : e == ERROR_ACCESS_DENIED ? "access denied"
                 : e == ERROR_SHARING_VIOLATION ? "another program has it open" : "Windows error");
        if (e != ERROR_FILE_NOT_FOUND && e != ERROR_PATH_NOT_FOUND)
            snprintf(why + strlen(why), cap - strlen(why), " %lu", (unsigned long)e);
        return -1;
    }
    if (!GetFileSizeEx(img->h, &size)) {
        snprintf(why, cap, "its size cannot be read (Windows error %lu)", (unsigned long)GetLastError());
        CloseHandle(img->h);
        return -1;
    }
    img->size = (unsigned long long)size.QuadPart;
#else
    off_t end;
    img->fd = open(path, O_RDONLY | O_CLOEXEC);
    if (img->fd < 0) {
        snprintf(why, cap, "%s", strerror(errno));
        return -1;
    }
    end = lseek(img->fd, 0, SEEK_END);     // not fstat: the host's -malign-double moves struct stat's 64-bit fields
    if (end < 0) {
        snprintf(why, cap, "its size cannot be read (%s)", strerror(errno));
        close(img->fd);
        return -1;
    }
    img->size = (unsigned long long)end;
#endif
    return 0;
}

/** Reads @p n bytes at @p off: 0, or -1 (a short read included). */
static int ImageRead(sImage* img, void* buf, unsigned int n, unsigned long long off)
{
    unsigned int got = 0;
    while (got < n) {
#ifdef _WIN32
        OVERLAPPED ov;
        DWORD k = 0;
        memset(&ov, 0, sizeof ov);
        ov.Offset = (DWORD)(off + got);
        ov.OffsetHigh = (DWORD)((off + got) >> 32);
        if (!ReadFile(img->h, (char*)buf + got, n - got, &k, &ov) || k == 0)
            return -1;
#else
        ssize_t k = pread(img->fd, (char*)buf + got, n - got, (off_t)(off + got));
        if (k <= 0)
            return -1;
#endif
        got += (unsigned int)k;
    }
    return 0;
}

static void ImageClose(sImage* img)
{
#ifdef _WIN32
    CloseHandle(img->h);
#else
    close(img->fd);
#endif
}

static unsigned int Le32(const unsigned char* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int)p[3] << 24);
}

/** The kind of compressed or archive file @p head (the file's first bytes) and @p path's extension name, or 0. */
static const char* Compressed(const unsigned char* head, unsigned int n, const char* path)
{
    static const struct { const char* magic; unsigned int len; const char* kind; } kMagic[] = {
        {"MComprHD", 8, "a CHD"}, {"CISO", 4, "a CSO"}, {"ZISO", 4, "a ZSO"}, {"\x1f\x8b", 2, "a gzip file"},
        {"7z\xbc\xaf\x27\x1c", 6, "a 7-Zip archive"}, {"PK\x03\x04", 4, "a zip archive"},
        {"Rar!\x1a\x07", 6, "a RAR archive"}, {"ECM", 4, "an ECM file"}};
    static const char* const kExt[] = {".chd", ".cso", ".zso", ".gz", ".7z", ".zip", ".rar", ".ecm"};
    const char* dot = strrchr(path, '.');
    unsigned int i;
    for (i = 0; i < sizeof kMagic / sizeof kMagic[0]; i++)
        if (n >= kMagic[i].len && !memcmp(head, kMagic[i].magic, kMagic[i].len))
            return kMagic[i].kind;
    for (i = 0; dot && i < sizeof kExt / sizeof kExt[0]; i++) {
        unsigned int k = 0;
        while (kExt[i][k] && tolower((unsigned char)dot[k]) == kExt[i][k])
            k++;
        if (!kExt[i][k] && !dot[k])
            return kMagic[i].kind;
    }
    return 0;
}

/** A PS2 boot file's name (SLUS_207.72, SLES_518.53 ...): four capitals, '_', three digits, '.', two digits. */
static int BootName(const unsigned char* s, unsigned int n)
{
    int i;
    if (n < 11)
        return 0;
    for (i = 0; i < 4; i++)
        if (!isupper(s[i]))
            return 0;
    return s[4] == '_' && isdigit(s[5]) && isdigit(s[6]) && isdigit(s[7]) && s[8] == '.' && isdigit(s[9])
        && isdigit(s[10]);
}

/**
 * Checks the image at @p path (UTF-8): an ISO 9660 volume, uncompressed and complete, whose root holds SLUS_207.72
 * with the decomp's sha1. On success *@p elf holds the ELF (malloc'd, *@p elfSize bytes).
 * @return kDiscOk, or what is wrong, with a sentence for the player in @p msg
 */
static int CheckImage(const char* path, unsigned char** elf, unsigned int* elfSize, char* msg, size_t cap)
{
    PlatLogScrubAdd(path, "<disc>");    // round HD: the log file never names it (host/plat/logfile.h)
    unsigned char head[SECTOR], pvd[SECTOR], *dir = 0, *buf = 0;
    unsigned int rootLsn, rootLen, at, vol, n;
    unsigned long long need;
    char why[160], other[16] = "", sha[41];
    const char* kind;
    sImage img;
    int res = kDiscRead;

    *elf = 0;
    if (ImageOpen(&img, path, why, sizeof why)) {
        snprintf(msg, cap, "Cannot open the disc image %s: %s.", path, why);
        return kDiscOpen;
    }
    n = img.size < SECTOR ? (unsigned int)img.size : SECTOR;
    memset(head, 0, sizeof head);
    if (n && ImageRead(&img, head, n, 0))
        goto read_error;
    if ((kind = Compressed(head, n, path)) != 0) {
        snprintf(msg, cap, "%s is %s, a compressed image. SSX 3 reads uncompressed .iso files only: make one with the "
                 "tool that compressed it (chdman for a .chd, maxcso for a .cso), or again from your disc.", path,
                 kind);
        res = kDiscCompressed;
        goto done;
    }
    if (img.size < 17ull * SECTOR || ImageRead(&img, pvd, SECTOR, 16ull * SECTOR) || pvd[0] != 1
            || memcmp(pvd + 1, "CD001", 5)) {
        static const unsigned char kSync[12] = {0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0};
        snprintf(msg, cap, "%s is not a PS2 DVD image%s. Choose the .iso file you made from your SSX 3 disc.", path,
                 n >= 12 && !memcmp(head, kSync, 12) ? " (it is a CD image in raw sectors)" : "");
        res = kDiscNotDvd;
        goto done;
    }
    vol = Le32(pvd + 80);
    if (img.size < (unsigned long long)vol * SECTOR) {
        snprintf(msg, cap, "The disc image %s is incomplete: it holds %.1f MB of the %.1f MB its volume describes. "
                 "Make the .iso again from your disc.", path, img.size / 1048576.0, vol * (SECTOR / 1048576.0));
        res = kDiscTruncated;
        goto done;
    }
    rootLsn = Le32(pvd + 156 + 2);
    rootLen = Le32(pvd + 156 + 10);
    if (rootLen == 0 || rootLen > (1u << 20) || !(dir = (unsigned char*)malloc(rootLen))
            || ImageRead(&img, dir, rootLen, (unsigned long long)rootLsn * SECTOR))
        goto read_error;
    for (at = 0; at < rootLen;) {
        unsigned int rl = dir[at], nl;
        if (rl == 0) {                              // records never cross a sector
            at = (at / SECTOR + 1) * SECTOR;
            continue;
        }
        if (rl < 34 || at + rl > rootLen)
            break;
        nl = dir[at + 32];
        if (33 + nl <= rl && nl >= 11 && !memcmp(dir + at + 33, ELF_NAME, 11) && (nl == 11 || dir[at + 44] == ';')) {
            unsigned int lsn = Le32(dir + at + 2), size = Le32(dir + at + 10);
            if (size < 52 || size > ELF_MAX)
                break;
            need = (unsigned long long)lsn * SECTOR + size;
            if (need > img.size) {
                snprintf(msg, cap, "The disc image %s is incomplete: it ends before %s does. Make the .iso again from "
                         "your disc.", path, ELF_NAME);
                res = kDiscTruncated;
                goto done;
            }
            if (!(buf = (unsigned char*)malloc(size)) || ImageRead(&img, buf, size, (unsigned long long)lsn * SECTOR))
                goto read_error;
            Sha1Hex(buf, size, sha);
            if (strcmp(sha, ELF_SHA1)) {
                snprintf(msg, cap, "The disc image %s holds another revision of SSX 3: its %s has sha1 %s, and this "
                         "build knows %s only. Please tell the alpha's organiser this sha1.", path, ELF_NAME, sha,
                         ELF_SHA1);
                res = kDiscRevision;
                goto done;
            }
            *elf = buf, *elfSize = size, buf = 0;
            res = kDiscOk;
            goto done;
        }
        if (33 + nl <= rl && !other[0] && BootName(dir + at + 33, nl))
            snprintf(other, sizeof other, "%.11s", (const char*)dir + at + 33);
        at += rl;
    }
    if (other[0])
        snprintf(msg, cap, "The disc image %s has no %s: it holds %s, so it looks like another region's disc (or "
                 "another game). This alpha needs SSX 3 for North America (USA, NTSC-U).", path, ELF_NAME, other);
    else
        snprintf(msg, cap, "The disc image %s has no %s: it looks like another game's disc. This alpha needs SSX 3 for "
                 "North America (USA, NTSC-U).", path, ELF_NAME);
    res = kDiscNoElf;
    goto done;
read_error:
    snprintf(msg, cap, "Cannot read the disc image %s: a read failed (a damaged or incomplete file?).", path);
    res = kDiscRead;
done:
    free(dir);
    free(buf);
    ImageClose(&img);
    return res;
}

// ---- the fill -----------------------------------------------------------------------------------------------------

/** Makes hostdata's read-only labels writable (@p on) or read-only again. 0, or -1. */
static int Unprotect(int on)
{
    unsigned char *lo = HostDiscRodata[0], *hi = HostDiscRodata[1];
    if (!lo || hi <= lo)
        return 0;
#ifdef _WIN32
    {
        static DWORD old;
        DWORD tmp;
        return VirtualProtect(lo, (SIZE_T)(hi - lo), on ? PAGE_READWRITE : old, on ? &old : &tmp) ? 0 : -1;
    }
#else
    {
        unsigned long page = (unsigned long)sysconf(_SC_PAGESIZE);
        unsigned long a = (unsigned long)lo & ~(page - 1), b = ((unsigned long)hi + page - 1) & ~(page - 1);
        return mprotect((void*)a, b - a, on ? PROT_READ | PROT_WRITE : PROT_READ);
    }
#endif
}

/** The ELF's file bytes at retail address @p vaddr for @p size bytes (its PT_LOAD program headers), or 0. */
static const unsigned char* ElfAt(const unsigned char* elf, unsigned int elfSize, unsigned int vaddr, unsigned int size)
{
    unsigned int phoff = Le32(elf + 0x1C), i;
    unsigned int phentsize = elf[0x2A] | (elf[0x2B] << 8), phnum = elf[0x2C] | (elf[0x2D] << 8);
    for (i = 0; i < phnum && phoff + (i + 1) * phentsize <= elfSize; i++) {
        const unsigned char* ph = elf + phoff + i * phentsize;
        unsigned int off = Le32(ph + 4), va = Le32(ph + 8), filesz = Le32(ph + 16);
        if (Le32(ph) == 1 && vaddr >= va && vaddr - va <= filesz && size <= filesz - (vaddr - va)
                && off + filesz <= elfSize)
            return elf + off + (vaddr - va);
    }
    return 0;
}

/** Copies every run from @p elf; checks the result's BLAKE2b. 0, or -1 with the reason in @p msg. */
static int Fill(const unsigned char* elf, unsigned int elfSize, char* msg, size_t cap)
{
    crypto_blake2b_ctx ctx;
    unsigned char hash[32];
    unsigned int i, total = 0;

    if (elfSize < 52 || memcmp(elf, "\x7f" "ELF\x01\x01", 6)) {
        snprintf(msg, cap, "%s is not a 32-bit little-endian ELF.", ELF_NAME);
        return -1;
    }
    if (Unprotect(1)) {
        snprintf(msg, cap, "the read-only data cannot be made writable for the copy.");
        return -1;
    }
    crypto_blake2b_init(&ctx, sizeof hash);
    for (i = 0; i < HostDiscRecipeCount; i++) {
        const sDiscRun* r = &HostDiscRecipe[i];
        const unsigned char* src = ElfAt(elf, elfSize, r->vaddr, r->size);
        if (!src) {
            Unprotect(0);
            snprintf(msg, cap, "run %u (%#x, %u bytes) lies outside the ELF's segments.", i, r->vaddr, r->size);
            return -1;
        }
        memcpy(r->host, src, r->size);
        crypto_blake2b_update(&ctx, r->host, r->size);
        total += r->size;
    }
    crypto_blake2b_final(&ctx, hash);
    if (Unprotect(0)) {
        snprintf(msg, cap, "the read-only data cannot be made read-only again.");
        return -1;
    }
    if (total != HostDiscRecipeBytes || memcmp(hash, HostDiscRecipeHash, sizeof hash)) {
        snprintf(msg, cap, "the copied data's hash is not the build's (%u of %u bytes): the build's recipe does not "
                 "fit this ELF.", total, HostDiscRecipeBytes);
        return -1;
    }
    return 0;
}

/** SSX3_DISC_HASHES=FILE: one line per run, "index vaddr size blake2b-64" of its bytes in place (no disc bytes). */
static void WriteHashes(void)
{
    const char* path = getenv("SSX3_DISC_HASHES");
    FILE* f;
    unsigned int i;
    if (!path || !*path)
        return;
    f = (FILE*)SaveFsOpen(path, "wb");
    if (!f) {
        HostLog("disc", "SSX3_DISC_HASHES: cannot write %s", path);
        return;
    }
    for (i = 0; i < HostDiscRecipeCount; i++) {
        unsigned char h[8];
        crypto_blake2b(h, sizeof h, HostDiscRecipe[i].host, HostDiscRecipe[i].size);
        fprintf(f, "%u %08x %u %02x%02x%02x%02x%02x%02x%02x%02x\n", i, HostDiscRecipe[i].vaddr, HostDiscRecipe[i].size,
                h[0], h[1], h[2], h[3], h[4], h[5], h[6], h[7]);
    }
    fclose(f);
    HostLog("disc", "SSX3_DISC_HASHES: %u runs' hashes in %s", HostDiscRecipeCount, path);
}

// ---- the player's side: messages, the dialog, disc.ini ------------------------------------------------------------

/** Shows @p text (a message box on Windows unless SSX3_HIDDEN; always stderr). @return 1 for OK / Retry, 0 else. */
static int Ask(const char* text, int buttons)
{
    fprintf(stderr, "[disc] %s\n", text);
#ifdef _WIN32
    if (!Hidden()) {
        wchar_t* w = Widen(text);
        int r = MessageBoxW(NULL, w ? w : L"SSX 3", L"SSX 3", buttons | MB_SETFOREGROUND | MB_TOPMOST);
        free(w);
        return r == IDOK || r == IDRETRY || r == IDYES;
    }
#else
    (void)buttons;
#endif
    return 1;
}

/** Ends the run: @p text to stderr ("[disc] FATAL: ...") and, on Windows, in a message box. */
static void Fatal(const char* fmt, ...) __attribute__((format(printf, 1, 2), noreturn));
static void Fatal(const char* fmt, ...)
{
    char text[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    fprintf(stderr, "[disc] FATAL: %s\n", text);
    fflush(stderr);
#ifdef _WIN32
    if (!Hidden()) {
        wchar_t* w = Widen(text);
        MessageBoxW(NULL, w ? w : L"SSX 3 cannot start.", L"SSX 3", MB_OK | MB_ICONERROR | MB_SETFOREGROUND
                    | MB_TOPMOST);
        free(w);
    }
#endif
    exit(EXIT_DISC);
}

#ifdef _WIN32
#define DISC_INI "\\disc.ini"
#else
#define DISC_INI "/disc.ini"
#endif

/** iso_path from disc.ini in the save folder, into @p out (UTF-8): 1, or 0 when there is none. */
static int SavedPath(char* out, size_t cap)
{
    char path[1100];
    unsigned char* data = 0;
    unsigned int size = 0;
    char* text;
    int found = 0;
    snprintf(path, sizeof path, "%s" DISC_INI, SaveFsRoot());
    if (SaveFsReadAll(path, &data, &size) || !(text = (char*)malloc(size + 1))) {
        free(data);
        return 0;
    }
    memcpy(text, data, size);
    text[size] = 0;
    free(data);
    for (char* s = text; s && *s && !found;) {
        char* next = strchr(s, '\n');
        if (next)
            *next++ = 0;
        while (*s == ' ' || *s == '\t')
            s++;
        if (!strncmp(s, "iso_path", 8)) {
            char* v = s + 8;
            size_t n;
            while (*v == ' ' || *v == '\t')
                v++;
            if (*v == '=') {
                v++;
                while (*v == ' ' || *v == '\t')
                    v++;
                n = strlen(v);
                while (n && (v[n - 1] == '\r' || v[n - 1] == ' ' || v[n - 1] == '\t'))
                    v[--n] = 0;
                found = n > 0 && n < cap;
                if (found)
                    memcpy(out, v, n + 1);
            }
        }
        s = next;
    }
    free(text);
    return found;
}

/** Keeps @p iso as iso_path in disc.ini (the next start reads it). */
static void SavePath(const char* iso)
{
    char path[1100], text[2048];
    int n;
    snprintf(path, sizeof path, "%s" DISC_INI, SaveFsRoot());
    n = snprintf(text, sizeof text, "; SSX 3: the disc image this build reads its game data from at every start (the "
                 "first run asked for it).\n; Change the path here, or delete this file to be asked again.\n"
                 "iso_path = %s\n", iso);
    SaveFsMkdirs(SaveFsRoot());
    if (n < (int)sizeof text && SaveFsWriteAtomic(path, text, (unsigned int)n) == 0)
        HostLog("disc", "the disc image's path is kept in %s", path);
    else
        HostLog("disc", "cannot write %s: %s", path, SaveFsError());
}

#ifdef _WIN32
/** The file dialog (or SSX3_DISC_PICK, once): the chosen file into @p out (UTF-8): 1, or 0 when cancelled. */
static int Pick(char* out, size_t cap)
{
    static int picked;
    const char* test = getenv("SSX3_DISC_PICK");
    if (test || Hidden()) {
        if (picked++ || !test || !*test || !strcmp(test, "cancel"))
            return 0;
        snprintf(out, cap, "%s", test);
        HostLog("disc", "SSX3_DISC_PICK answers the file dialog: %s", out);
        return 1;
    }
    {
        static wchar_t file[32768];
        OPENFILENAMEW ofn;
        HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        BOOL ok;
        memset(&ofn, 0, sizeof ofn);
        file[0] = 0;
        ofn.lStructSize = sizeof ofn;
        ofn.lpstrFilter = L"Disc images (*.iso)\0*.iso\0All files (*.*)\0*.*\0";
        ofn.lpstrFile = file;
        ofn.nMaxFile = sizeof file / sizeof file[0];
        ofn.lpstrTitle = L"SSX 3: choose your disc image (.iso)";
        ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
        ok = GetOpenFileNameW(&ofn);
        if (SUCCEEDED(com))
            CoUninitialize();
        return ok && Narrow(file, out, (int)cap) == 0;
    }
}

/** SSX3_ISO for plat/cdvd.c and the others (they read it with getenv: the C library's code page). */
static void SetIsoEnv(const char* iso)
{
    wchar_t* w = Widen(iso);
    wchar_t shortPath[1024];
    char a[1024];
    BOOL lossy = FALSE;
    int ok = w && WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, w, -1, a, sizeof a, NULL, &lossy) > 0 && !lossy;
    if (w && !ok && GetShortPathNameW(w, shortPath, 1024) > 0 && GetShortPathNameW(w, shortPath, 1024) < 1024) {
        lossy = FALSE;
        ok = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, shortPath, -1, a, sizeof a, NULL, &lossy) > 0 && !lossy;
    }
    free(w);
    if (!ok)
        Fatal("The disc image's path %s has characters this game cannot open. Move the .iso to a folder whose path "
              "has only plain letters (C:\\Games, for example), then start again.", iso);
    if (_putenv_s("SSX3_ISO", a))
        Fatal("SSX3_ISO cannot be set.");
}
#else
static void SetIsoEnv(const char* iso)
{
    if (setenv("SSX3_ISO", iso, 1))
        Fatal("SSX3_ISO cannot be set.");
}
#endif

/** Finds and checks the image (1 and 2 of the file's comment): its path into @p iso, the ELF into *@p elf. */
static void FindImage(char* iso, size_t cap, unsigned char** elf, unsigned int* elfSize)
{
    char msg[1024];
    const char* env = getenv("SSX3_ISO");
    if (env && *env) {
        snprintf(iso, cap, "%s", env);
        if (CheckImage(iso, elf, elfSize, msg, sizeof msg) != kDiscOk)
            Fatal("%s (SSX3_ISO)", msg);
        return;
    }
#ifdef _WIN32
    if (SavedPath(iso, cap)) {
        if (CheckImage(iso, elf, elfSize, msg, sizeof msg) == kDiscOk)
            return;
        if (!Ask(msg, MB_RETRYCANCEL | MB_ICONWARNING))
            Fatal("No disc image: SSX 3 needs your own SSX 3 (USA) disc image.");
    } else if (!Ask("SSX 3 needs your own disc image.\n\nThis build holds no game data: it reads it from your own "
                    "SSX 3 (USA) disc, as an uncompressed .iso file made from the disc (the guide says how). Nothing "
                    "is copied from it.\n\nChoose your .iso file now?", MB_OKCANCEL | MB_ICONINFORMATION)) {
        Fatal("No disc image: SSX 3 needs your own SSX 3 (USA) disc image.");
    }
    for (;;) {
        if (!Pick(iso, cap))
            Fatal("No disc image chosen: SSX 3 needs your own SSX 3 (USA) disc image.");
        if (CheckImage(iso, elf, elfSize, msg, sizeof msg) == kDiscOk)
            break;
        if (!Ask(strcat(msg, "\n\nChoose another file?"), MB_RETRYCANCEL | MB_ICONWARNING))
            Fatal("No disc image: SSX 3 needs your own SSX 3 (USA) disc image.");
        if (Hidden())
            Fatal("No disc image (SSX3_DISC_PICK was refused).");
    }
    SavePath(iso);
    Ask("Disc OK: SSX 3 (USA).\n\nThe game reads its data from this image at every start; its path is kept in disc.ini "
        "in %APPDATA%\\SSX3 (delete that file to choose another one).", MB_OK | MB_ICONINFORMATION);
#else
    (void)SavedPath;
    (void)SavePath;
    Fatal("set SSX3_ISO to the path of your own SSX 3 (USA) disc image (an uncompressed .iso)");
#endif
}

/** The clean build's fill, before the game's constructors (see the file's comment). */
__attribute__((constructor(103))) static void DiscDataFill(void)
{
    char iso[1024], msg[512];
    unsigned char* elf = 0;
    unsigned int elfSize = 0;
    FindImage(iso, sizeof iso, &elf, &elfSize);
    if (Fill(elf, elfSize, msg, sizeof msg))
        Fatal("%s The game's data could not be filled in from %s.", msg, iso);
    free(elf);
    SetIsoEnv(iso);
    HostLog("disc", "%s from %s: sha1 OK; %u runs, %u bytes in place", ELF_NAME, iso, HostDiscRecipeCount,
            HostDiscRecipeBytes);
    WriteHashes();
}
