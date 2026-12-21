// pc/tracks/packman.cpp: the Track Packs on the player's PC, the game's side (round TP; round TPC, fork issue #87: the
// game only reads the packs, the SSX3+ launcher writes them; packman.h has the design, docs/tracks/PACKAGING.md the
// player's view). Host build only.
//
// Round AV2 (docs/port/ANTIVIRUS.md): the game no longer starts its own thumbnails' run (this game again, hidden, its
// output piped, in a job object: the only child process a release started). The SSX3+ launcher runs it (`ssx3.exe
// --thumbs-run`, docs/tracks/THUMBNAILS.md 4), so the game imports no process, pipe or job-object functions for it.
// The game's thread calls everything here.
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"
#include "packlock.h"
#include "packman.h"
#include "packs.h"

namespace {

/** A pack the game mounts: as tools/tracks/convert_pack.py's PACKS (the same ids and courses). */
struct Pack {
    const char* id;             // the pack id: the folder, the JSONs' "pack"
    const char* name;           // the player's name for the game
    const char* prefix;         // the engine names' prefix
    const char* codes[12];      // its courses (the importer's names), 0-terminated
};

const Pack kPacks[kPcPackCount] = {
    {"ssx", "SSX (2000)", "OG_",
     {"WARMUP", "SNOW", "ELYSIUM", "MESA", "MERQUERY", "MEGAPLEX", "PIPE", "ALOHA", "UNTRACK", 0}},
    {"tricky", "SSX Tricky", "TRK_",
     {"GARI", "SNOW", "ELYSIUM", "MESA", "MERQUER", "MEGAPLE", "ALOHA", "ALASKA", "UNTRACK", "PIPE", "TRICK", 0}},
    {0, 0, 0, {0}},
};

/** A pack's state from its manifest (the game's thread). */
struct PackState {
    int known;                  // the manifest was read
    int have, missing;
    char converter[72];         // the manifest's "converter"
};

PackState gPack[kPcPackCount];
unsigned int gGen = 1;
char gRoot[1024];
char gRelease[72];              // this version's converter (release.txt beside the exe), "" when unknown
int gReleaseRead;

int Exists(const char* path, int dir)
{
    SaveFsInfo i;
    return SaveFsStat(path, &i) && i.isDir == dir;
}

/** The game's folder (the .exe's), with a trailing separator, into @p out. @return 1, or 0 */
int ExeDir(char* out, int cap)
{
#ifdef _WIN32
    wchar_t w[MAX_PATH + 1];
    DWORD n = GetModuleFileNameW(0, w, MAX_PATH);
    if (!n || n >= MAX_PATH || WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, 0, 0) <= 0)
        return 0;
#else
    ssize_t n = readlink("/proc/self/exe", out, cap - 1);
    if (n <= 0)
        return 0;
    out[n] = 0;
#endif
    char* slash = strrchr(out, SAVEFS_SEP[0]);
    if (!slash)
        return 0;
    slash[1] = 0;
    return 1;
}

/** The Track Packs folder (packman.h) into gRoot: round L1B, PcPackRoot (the thumbnails' run computes it too). */
void FindRoot()
{
    if (!PcPackRoot(gRoot, sizeof gRoot))
        snprintf(gRoot, sizeof gRoot, "%s" SAVEFS_SEP "TrackPacks", SaveFsRoot());
}

void PackDir(int pack, char* out, int cap, const char* suffix)
{
    if (!gRoot[0])
        FindRoot();
    snprintf(out, cap, "%s" SAVEFS_SEP "%s%s", gRoot, kPacks[pack].id, suffix);
}

int Managed(int pack)
{
    return pack == kPcPackSsx || pack == kPcPackTricky;
}

// ---- the manifest -------------------------------------------------------------------------------------------------

/** The number of "<prefix>X": keys inside the "tracks" object of manifest text @p m (a flat scan, our own writer's). */
int CountTracks(const char* m, const char* prefix)
{
    const char* t = strstr(m, "\"tracks\"");
    const char* miss = strstr(m, "\"missing\"");
    int n = 0;
    char want[16];
    snprintf(want, sizeof want, "\"%s", prefix);
    for (const char* p = t ? strstr(t, want) : 0; p; p = strstr(p + 1, want)) {
        const char* q = p + 1 + strcspn(p + 1, "\"");
        if (miss && p > miss && t < miss)
            break;
        const char* c = q + 1;
        while (*c == ' ')
            c++;
        if (*q == '"' && *c == ':' && c[1] == ' ' && c[2] == '{')
            n++;
    }
    return n;
}

/** Reads pack @p pack's manifest.json into its state. */
void ReadManifest(int pack)
{
    PackState* s = &gPack[pack];
    char path[1100];
    unsigned char* data = 0;
    unsigned int size = 0;
    s->known = 1;
    s->have = s->missing = 0;
    s->converter[0] = 0;
    PackDir(pack, path, sizeof path, SAVEFS_SEP "manifest.json");
    if (SaveFsReadAll(path, &data, &size) || !data)
        return free(data);
    char* m = (char*)malloc(size + 1);
    memcpy(m, data, size);
    m[size] = 0;
    free(data);
    const char* v = strstr(m, "\"converter\": \"");
    if (v)
        snprintf(s->converter, sizeof s->converter, "%.*s", (int)strcspn(v + 14, "\""), v + 14);
    s->have = CountTracks(m, kPacks[pack].prefix);
    const char* miss = strstr(m, "\"missing\"");
    if (miss) {
        const char* end = strchr(miss, ']');
        for (const char* p = strchr(miss, '['); p && end && p < end; p = strchr(p + 1, '"'))
            if (p[0] == '"')
                s->missing++, p = strchr(p + 1, '"');
    }
    free(m);
}

/**
 * This version's converter (release.txt beside the exe: "converter=<64 hex digits>", tools/pc/release.sh; the
 * launcher reads the same line) into gRelease, once; "" when there is none (a development build).
 */
void ReadRelease()
{
    char path[1100];
    unsigned char* data = 0;
    unsigned int size = 0;
    if (gReleaseRead)
        return;
    gReleaseRead = 1;
    if (!ExeDir(path, 1024))
        return;
    snprintf(path + strlen(path), sizeof path - strlen(path), "release.txt");
    if (SaveFsReadAll(path, &data, &size) || !data)
        return free(data);
    for (unsigned int i = 0; i + 10 < size; i++) {
        if ((i && data[i - 1] != '\n') || memcmp(data + i, "converter=", 10))
            continue;
        unsigned int n = 0;
        while (i + 10 + n < size && n < 64 && ((data[i + 10 + n] >= '0' && data[i + 10 + n] <= '9') ||
                                                (data[i + 10 + n] >= 'a' && data[i + 10 + n] <= 'f')))
            n++;
        if (n == 64)
            snprintf(gRelease, sizeof gRelease, "%.64s", (const char*)data + i + 10);
        break;
    }
    free(data);
    HostLog("packs", "this version's converter: %.16s", gRelease[0] ? gRelease : "unknown (no release.txt)");
}

} // namespace

extern "C" unsigned int PcPackmanGeneration(void)
{
    return gGen;
}

extern "C" int PcPackmanGet(int pack, PcPackmanInfo* out)
{
    memset(out, 0, sizeof *out);
    if (!Managed(pack) || getenv("SSX3_MOUNTS"))
        return 0;
    PackState* s = &gPack[pack];
    const Pack* p = &kPacks[pack];
    while (out->courses < 12 && p->codes[out->courses])
        out->courses++;
    if (!s->known) {
        ReadManifest(pack);
        ReadRelease();
        HostLog("packs", "%s: %d of %d courses, converter %.16s", p->name, s->have, out->courses,
                s->converter[0] ? s->converter : "-");
    }
    out->have = s->have;
    if (!s->have)
        out->state = kPcPackmanNone;
    else if (gRelease[0] && strcmp(gRelease, s->converter))
        out->state = kPcPackmanOutdated;
    else if (s->missing || s->have < out->courses)
        out->state = kPcPackmanPartial;
    else
        out->state = kPcPackmanReady;
    return 1;
}

extern "C" void PcPackmanBootMounts(void (*mount)(const char* dir))
{
    for (int p = 0; p < kPcPackCount; p++) {
        char dir[1100], manifest[1200];
        if (!Managed(p))
            continue;
        PackDir(p, dir, sizeof dir, "");
        snprintf(manifest, sizeof manifest, "%s" SAVEFS_SEP "manifest.json", dir);
        if (Exists(manifest, 0) && PcPackReadLock(p, dir))      // round L1B: not while the launcher converts it
            mount(dir);
    }
}
