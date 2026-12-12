// pc/net/datahash.cpp: the simulation-data hash every online connect is checked by (round N3A; DESIGN.md 5, 8;
// docs/online/TOKENS.md section "The data hash"). Host build only.
//
// A BLAKE2b-256 (truncated to 32 bits for the connect message) over a version, then each file of kSimFiles: its game
// path, its size and every byte, read as the game would get it (a file the overlay mounts, host/plat/overlay.h, in
// place of the disc's: SSX3_MOUNTS). The files are the disc data the simulation reads in a race (the file-access log
// of a race, SSX3_FILE_LOG, less audio, movies, textures, the UI and fonts): the world (BAM.BIG, whose section pages
// carry every simulation type: RESIDENCY.md), the character, board and stat tables, the animations, the models, the
// input maps and the scripts. Two machines whose hashes agree race the same data; a different disc revision or a
// changed file is refused at connect with both values in the message. About 197 MB: computed once per run, on a thread
// of its own started by the first frame hook (pc/net/netgame.cpp), before the client connects or the server listens.
// The dev selector's track (SSX3_DEV_TRACK=<name>, pc/tracks/devtrack.cpp: every event at Snow Jam rides it): its
// worlds that are mounted (/DATA/WORLDS/<name>.BIG and <name>_F / _R / _S.BIG) join the hash, after the name. Track
// Packs' tracks never do (round TN): the hash is the retail files', so the packs a machine has installed never matter
// to another race; a race on an imported track names it in its descriptor with its content hash, which every machine
// checks before its load (pc/net/track.cpp).
#define _FILE_OFFSET_BITS 64    // the disc image passes 2 GB (as host/plat/cdvd.c)

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../host/plat/overlay.h"
#include "../../host/plat/udp.h"
#include "protocol.h"

#ifndef HOST_MONOCYPHER
#define HOST_MONOCYPHER 0
#endif
#if HOST_MONOCYPHER
#include <monocypher.h>
#endif

namespace {

enum {
    kSector = 2048,
    kDataHashVersion = 1,       ///< bumped when the file list or the method changes
    kChunk = 1 << 20
};

/** The world bigs' suffixes pc/tracks/devtrack.cpp tries after <name>.BIG (its kDevKinds: free ride, race, slope). */
const char kDevSuffixes[] = "FRS";

/** The simulation's disc files (game paths). */
const char* const kSimFiles[] = {
    "/DATA/WORLDS/BAM.BIG", "/DATA/WORLDS/IRR.DAT",
    "/DATA/BE/BEHILOC.DBL", "/DATA/BE/CHARDB.DBL", "/DATA/BE/GLOBAL.DBL", "/DATA/BE/MODECHAL.DBL",
    "/DATA/BE/STATDB.DBL", "/DATA/BE/RWRDPS2.DAT",
    "/DATA/CHAR/ANM.BIG", "/DATA/CHAR/BOLTPS2.DAT", "/DATA/CHAR/MDLPS2.BIG", "/DATA/CHAR/RWRDPS2.BIG",
    "/DATA/CONFIG/INPUT.MAP", "/DATA/CONFIG/INPUT2.MAP", "/DATA/CONFIG/SLUSOVF.BIG", "/DATA/CONFIG/WATRIG.ADL",
    "/DATA/SCRIPTS/SCDAT.BIG"
};

/** The running hash: BLAKE2b, or (no crypto in the build) FNV-1a. */
struct Hash {
#if HOST_MONOCYPHER
    crypto_blake2b_ctx ctx;
#endif
    uint32_t fnv;
};

void HashInit(Hash* h)
{
#if HOST_MONOCYPHER
    crypto_blake2b_init(&h->ctx, 32);
#endif
    h->fnv = 2166136261u;
}

void HashAdd(Hash* h, const void* p, size_t n)
{
#if HOST_MONOCYPHER
    crypto_blake2b_update(&h->ctx, (const uint8_t*)p, n);
#else
    h->fnv = PcNetFnv32(p, (int)n, h->fnv);
#endif
}

uint32_t HashEnd(Hash* h)
{
#if HOST_MONOCYPHER
    uint8_t out[32];
    crypto_blake2b_final(&h->ctx, out);
    return out[0] | (out[1] << 8) | (out[2] << 16) | ((uint32_t)out[3] << 24);
#else
    return h->fnv;
#endif
}

uint32_t Le32(const unsigned char* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
}

int ReadAt(FILE* f, unsigned long long off, void* buf, size_t n)
{
#ifdef _WIN32
    if (_fseeki64(f, (long long)off, SEEK_SET) != 0) {
#else
    if (fseeko(f, (off_t)off, SEEK_SET) != 0) {
#endif
        return -1;
    }
    return fread(buf, 1, n, f) == n ? 0 : -1;
}

/**
 * Finds game path @p path ("/DATA/X/Y.BIG") on ISO 9660 image @p f: its first sector and size.
 * @return 0, or -1 when a component is missing
 */
int IsoFind(FILE* f, const char* path, unsigned int* lsn, unsigned int* size);

/**
 * Hashes file @p path (its path, size and bytes: a mounted file, else the disc's) into @p h through @p buf.
 * @return 0, or -1 when it is missing or a read fails
 */
int HashFile(Hash* h, FILE* f, const char* path, unsigned char* buf, unsigned long long* bytes)
{
    unsigned int lsn = 0, size = 0, at = 0;
    unsigned char word[4];
    int mounted = PlatOverlayMountOf(path) > 0, ok;
    if (mounted) {
        ok = PlatOverlayReadPath(path, 0, buf, 0, &size) >= 0;
    } else {
        ok = f && IsoFind(f, path, &lsn, &size) == 0;
    }
    if (!ok) {
        fprintf(stderr, "[net] data hash: %s not found%s\n", path, f || mounted ? "" : " (no SSX3_ISO)");
        return -1;
    }
    HashAdd(h, path, strlen(path) + 1);
    word[0] = (unsigned char)size;
    word[1] = (unsigned char)(size >> 8);
    word[2] = (unsigned char)(size >> 16);
    word[3] = (unsigned char)(size >> 24);
    HashAdd(h, word, 4);
    while (ok && at < size) {
        unsigned int n = size - at < (unsigned int)kChunk ? size - at : (unsigned int)kChunk;
        ok = mounted ? PlatOverlayReadPath(path, at, buf, n, NULL) == (long)n
                     : ReadAt(f, (unsigned long long)lsn * kSector + at, buf, n) == 0;
        HashAdd(h, buf, n);
        at += n;
    }
    *bytes += at;
    return ok ? 0 : -1;
}

int IsoFind(FILE* f, const char* path, unsigned int* lsn, unsigned int* size)
{
    unsigned char pvd[kSector], dir[kSector];
    unsigned int at, len;
    const char* p = path;
    if (ReadAt(f, 16ull * kSector, pvd, sizeof pvd) < 0 || pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5)) {
        return -1;
    }
    at = Le32(pvd + 156 + 2);
    len = Le32(pvd + 156 + 10);
    while (*p == '/') {
        p++;
    }
    while (*p) {
        const char* end = strchr(p, '/');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        unsigned int s, found = 0;
        for (s = 0; s < (len + kSector - 1) / kSector && !found; s++) {
            unsigned int o = 0;
            if (ReadAt(f, (unsigned long long)(at + s) * kSector, dir, sizeof dir) < 0) {
                return -1;
            }
            while (o + 33 < kSector && dir[o] && !found) {
                unsigned int nl = dir[o + 32];
                const char* name = (const char*)dir + o + 33;
                size_t cmp = nl;
                if (cmp >= 2 && name[cmp - 2] == ';') {
                    cmp -= 2;       // the version suffix
                }
                if (cmp == n && o + 33 + nl <= kSector) {
                    size_t i;
                    for (i = 0; i < n && (name[i] & ~0x20) == (p[i] & ~0x20); i++) {
                    }
                    if (i == n) {
                        found = 1;
                        at = Le32(dir + o + 2);
                        len = Le32(dir + o + 10);
                    }
                }
                o += dir[o];
            }
        }
        if (!found) {
            return -1;
        }
        p = end ? end + 1 : p + n;
    }
    *lsn = at;
    *size = len;
    return 0;
}

} // namespace

/**
 * The simulation-data hash (see the file's comment): its 32-bit form for the connect, the bytes hashed in @p bytes.
 * @return the hash, or 0 when a file is missing (the disc is not there: the online session cannot check it)
 */
extern "C" uint32_t PcNetDataHash(unsigned long long* bytes)
{
    const char* iso = getenv("SSX3_ISO");
    const char* dev = getenv("SSX3_DEV_TRACK");     // pc/tracks/devtrack.cpp's track
    FILE* f = iso && *iso ? fopen(iso, "rb") : NULL;
    unsigned char* buf = (unsigned char*)malloc(kChunk);
    unsigned char word[4];
    Hash h;
    size_t k;
    uint32_t res = 0;
    int ok = buf != NULL;
    *bytes = 0;
    HashInit(&h);
    word[0] = kDataHashVersion;
    word[1] = word[2] = word[3] = 0;
    HashAdd(&h, word, 4);
    for (k = 0; ok && k < sizeof kSimFiles / sizeof kSimFiles[0]; k++) {
        ok = HashFile(&h, f, kSimFiles[k], buf, bytes) == 0;
    }
    if (ok && dev && *dev && strlen(dev) < 16) {
        char path[48];
        HashAdd(&h, dev, strlen(dev) + 1);
        for (k = 0; ok && k <= sizeof kDevSuffixes - 1; k++) {
            if (k == 0) {
                snprintf(path, sizeof path, "/DATA/WORLDS/%s.BIG", dev);
            } else {
                snprintf(path, sizeof path, "/DATA/WORLDS/%s_%c.BIG", dev, kDevSuffixes[k - 1]);
            }
            if (PlatOverlayMountOf(path) > 0) {
                ok = HashFile(&h, f, path, buf, bytes) == 0;
                fprintf(stderr, "[net] data hash: the imported world %s\n", path);
            }
        }
    }
    if (ok) {
        res = HashEnd(&h);
        res = res ? res : 1;
    }
    if (f) {
        fclose(f);
    }
    free(buf);
    return res;
}
