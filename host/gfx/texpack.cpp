// Host platform layer: plat/gfx, PCSX2-format texture packs (see texpack.h).
#include "texpack.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xxh3.h"
#include "../plat/hostlog.h"
#include "../plat/savefs.h"
#include "../plat/settings.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

// ---- the name ---------------------------------------------------------------------------------------------------

/** GS PSM codes of the formats the game uploads (TEXTURES.md §2). */
enum {
    kPsmCt32 = 0x00, kPsmCt24 = 0x01, kPsmCt16 = 0x02, kPsmT8 = 0x13, kPsmT4 = 0x14, kPsmT8H = 0x1B
};

/** How one eGfxTexelFormat sits in GS memory. */
struct sPsm {
    int mPsm;           ///< TEX0.PSM
    int mPaletted;
    int mFull;          ///< the format's pixels fill all 32 bits (PCSX2 hashes raw blocks)
    int mBlockW, mBlockH;
    int mAddrBpp;       ///< GfxGsAddress's addressing of the format: 32, 8 or 4
};

static int FormatPsm(int format, sPsm* p)
{
    memset(p, 0, sizeof *p);
    switch (format) {
    case kGfxTexARGB8888:
        p->mPsm = kPsmCt32, p->mFull = 1, p->mBlockW = 8, p->mBlockH = 8, p->mAddrBpp = 32;
        return 1;
    case kGfxTexRGB888:
        p->mPsm = kPsmCt24, p->mBlockW = 8, p->mBlockH = 8;
        return 1;
    case kGfxTexARGB1555:
        p->mPsm = kPsmCt16, p->mBlockW = 16, p->mBlockH = 8;
        return 1;
    case kGfxTexIndex8:
        p->mPsm = kPsmT8H, p->mPaletted = 1, p->mBlockW = 8, p->mBlockH = 8;
        return 1;
    case kGfxTexIndex8S:
        p->mPsm = kPsmT8, p->mPaletted = 1, p->mFull = 1, p->mBlockW = 16, p->mBlockH = 16, p->mAddrBpp = 8;
        return 1;
    case kGfxTexIndex4:
    case kGfxTexIndex4S:
        p->mPsm = kPsmT4, p->mPaletted = 1, p->mFull = 1, p->mBlockW = 32, p->mBlockH = 16, p->mAddrBpp = 4;
        return 1;
    }
    return 0;
}

static int Log2(int n)
{
    int k = 0;
    while ((1 << k) < n)
        k++;
    return k;
}

static unsigned int Read32(const unsigned char* p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8) | ((unsigned int)p[2] << 16) | ((unsigned int)p[3] << 24);
}

/** A growing byte buffer (the hash input, hashed once at the end: the same as PCSX2's streaming XXH3). */
struct sBuf {
    unsigned char* mData;
    size_t mSize, mCap;
};

static int Append(sBuf* b, const void* p, size_t n)
{
    if (b->mSize + n > b->mCap) {
        size_t cap = b->mCap ? b->mCap : 4096;
        while (cap < b->mSize + n)
            cap *= 2;
        unsigned char* d = (unsigned char*)realloc(b->mData, cap);
        if (!d)
            return 0;
        b->mData = d, b->mCap = cap;
    }
    memcpy(b->mData + b->mSize, p, n);
    b->mSize += n;
    return 1;
}

/** The raw GS blocks of level @p level (a format that fills its pixels, at least a block each way). */
static int RawBlocks(const sGfxTexSource* src, const sPsm& psm, int level, int tw, int th, sBuf* out)
{
    int w = src->mWidth >> level, h = src->mHeight >> level;
    int tbw = (w + 63) >> 6;
    if (tbw < 1)
        tbw = 1;
    const unsigned char* data = GfxLevelData(src, level);
    int upw = w, uph = h, dbw = tbw;
    int swizzled = src->mFormat == kGfxTexIndex8S || src->mFormat == kGfxTexIndex4S;
    if (swizzled) {
        GfxSwizzledUploadSize(src, level, &upw, &uph);
        dbw = (upw + 63) >> 6;
        if (dbw < 1)
            dbw = 1;
    }
    // the memory the texture's blocks and the upload touch, in words
    int unitsPerWord = psm.mAddrBpp == 32 ? 1 : (psm.mAddrBpp == 8 ? 4 : 8);
    int unitsPerBlock = 64 * unitsPerWord;
    int maxWord = 0;
    for (int by = 0; by < th / psm.mBlockH; by++)
        for (int bx = 0; bx < tw / psm.mBlockW; bx++) {
            int b = GfxGsAddress(psm.mAddrBpp, bx * psm.mBlockW, by * psm.mBlockH, tbw) / unitsPerBlock;
            if (b * 64 + 63 > maxWord)
                maxWord = b * 64 + 63;
        }
    int writeBpp = src->mFormat == kGfxTexIndex4 ? 4 : 32;
    int writeBw = swizzled ? dbw : tbw;
    for (int y = 0; y < uph; y++)
        for (int x = 0; x < upw; x++) {
            int a = GfxGsAddress(writeBpp, x, y, writeBw) / (writeBpp == 4 ? 8 : 1);
            if (a > maxWord)
                maxWord = a;
        }
    unsigned int* mem = (unsigned int*)calloc((size_t)maxWord + 1, 4);
    if (!mem)
        return 0;
    if (src->mFormat == kGfxTexIndex4) {
        unsigned char* bytes = (unsigned char*)mem;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int i = y * w + x;
                int v = (data[i >> 1] >> ((i & 1) * 4)) & 0xF;
                int a = GfxGsAddress(4, x, y, tbw);
                bytes[a >> 1] = (unsigned char)((bytes[a >> 1] & ((a & 1) ? 0x0F : 0xF0)) | (v << ((a & 1) * 4)));
            }
    } else {
        for (int y = 0; y < uph; y++)
            for (int x = 0; x < upw; x++)
                mem[GfxGsAddress(32, x, y, writeBw)] = Read32(data + 4 * (y * upw + x));
    }
    int ok = 1;
    for (int by = 0; by < th / psm.mBlockH && ok; by++)
        for (int bx = 0; bx < tw / psm.mBlockW && ok; bx++) {
            int b = GfxGsAddress(psm.mAddrBpp, bx * psm.mBlockW, by * psm.mBlockH, tbw) / unitsPerBlock;
            ok = Append(out, mem + b * 64, 256);
        }
    free(mem);
    return ok;
}

/** Level @p level expanded as PCSX2's readTexture does: index bytes, or RGBA with TEXA (TA0 = TA1 = 0x80, AEM 0). */
static int Expanded(const sGfxTexSource* src, const sPsm& psm, int level, int tw, int th, sBuf* out)
{
    int w = src->mWidth >> level, h = src->mHeight >> level;
    int texel = psm.mPaletted ? 1 : 4;
    unsigned char* row = (unsigned char*)calloc((size_t)tw, (size_t)texel);
    unsigned char* idx = psm.mPaletted ? GfxLevelIndices(src, level) : 0;
    if (!row || (psm.mPaletted && !idx)) {
        free(row);
        free(idx);
        return 0;
    }
    const unsigned char* data = GfxLevelData(src, level);
    int ok = 1;
    for (int y = 0; y < th && ok; y++) {
        memset(row, 0, (size_t)tw * texel);
        for (int x = 0; y < h && x < w; x++) {
            unsigned char* o = row + x * texel;
            if (psm.mPaletted) {
                o[0] = idx[y * w + x];
            } else if (psm.mPsm == kPsmCt32) {
                memcpy(o, data + 4 * (y * w + x), 4);
            } else if (psm.mPsm == kPsmCt24) {
                const unsigned char* t = data + 3 * (y * w + x);
                o[0] = t[0], o[1] = t[1], o[2] = t[2], o[3] = 0x80;
            } else {
                unsigned int v = data[2 * (y * w + x)] | (data[2 * (y * w + x) + 1] << 8);
                o[0] = (unsigned char)((v & 31) << 3);
                o[1] = (unsigned char)(((v >> 5) & 31) << 3);
                o[2] = (unsigned char)(((v >> 10) & 31) << 3);
                o[3] = 0x80;
            }
        }
        ok = Append(out, row, (size_t)tw * texel);
    }
    free(row);
    free(idx);
    return ok;
}

int GfxTexPackName(const sGfxTexSource* src, int levels, sGfxTexName* out)
{
    sPsm psm;
    if (!src->mTexels || src->mWidth <= 0 || src->mHeight <= 0 || !FormatPsm(src->mFormat, &psm))
        return 0;
    if (psm.mPaletted && !src->mClut)
        return 0;
    int tw0 = GfxPowerOfTwo(src->mWidth), th0 = GfxPowerOfTwo(src->mHeight);
    memset(out, 0, sizeof *out);
    out->mBits = (unsigned int)psm.mPsm | ((unsigned int)Log2(tw0) << 6) | ((unsigned int)Log2(th0) << 10);
    if (!psm.mPaletted && psm.mPsm != kPsmCt32)
        out->mBits |= (0x80u << 15) | (0x80u << 24);        // TEXA TA0, AEM 0, TA1 (flipDisplayBuffers' values)
    out->mPaletted = psm.mPaletted;
    if (psm.mPaletted) {
        unsigned char clut[1024];
        int n = psm.mPsm == kPsmT4 ? 16 : 256;
        for (int i = 0; i < n; i++) {                       // index order: CSM1 swaps bits 3 and 4 of 256-entry ones
            int at = n == 256 ? ((i & 0xE7) | ((i & 0x08) << 1) | ((i & 0x10) >> 1)) : i;
            memcpy(clut + 4 * i, src->mClut + 4 * at, 4);
        }
        out->mClut = GfxXxh3(clut, (size_t)n * 4);
    }
    sBuf buf = {0, 0, 0};
    int ok = 1;
    if (levels < 1)
        levels = 1;
    if (levels > src->mMipmaps + 1)
        levels = src->mMipmaps + 1;
    for (int lv = 0; lv < levels && ok; lv++) {
        int tw = tw0 >> lv, th = th0 >> lv;
        if (tw < 1 || th < 1 || (src->mWidth >> lv) < 1 || (src->mHeight >> lv) < 1)
            break;
        if (psm.mFull && tw >= psm.mBlockW && th >= psm.mBlockH)
            ok = RawBlocks(src, psm, lv, tw, th, &buf);
        else
            ok = Expanded(src, psm, lv, tw, th, &buf);
    }
    if (ok)
        out->mTex = GfxXxh3(buf.mData, buf.mSize);
    free(buf.mData);
    return ok;
}

void GfxTexPackFormat(const sGfxTexName& name, char* buf, int size)
{
    if (name.mPaletted)
        snprintf(buf, size, "%llx-%llx-%08x", name.mTex, name.mClut, name.mBits);
    else
        snprintf(buf, size, "%llx-%08x", name.mTex, name.mBits);
}

// ---- the pack ---------------------------------------------------------------------------------------------------

/** One replacement file. */
struct sEntry {
    unsigned long long mTex, mClut;
    unsigned int mBits;
    int mDds;
    char* mPath;
};

static sEntry* sEntries;
static int sNumEntries, sMaxEntries;
static int sState = -1;             // -1 not read yet, 0 off, 1 on
static char sDir[kSaveFsPathMax];
static int sListDepth;

static int CompareEntries(const void* a, const void* b)
{
    const sEntry* x = (const sEntry*)a;
    const sEntry* y = (const sEntry*)b;
    if (x->mTex != y->mTex)
        return x->mTex < y->mTex ? -1 : 1;
    if (x->mClut != y->mClut)
        return x->mClut < y->mClut ? -1 : 1;
    if (x->mBits != y->mBits)
        return x->mBits < y->mBits ? -1 : 1;
    return 0;
}

/** "hash-clut-bits.ext" or "hash-bits.ext" (dds or png; region and mip variants are not used). */
static int ParseName(const char* file, sEntry* e)
{
    unsigned long long a, b;
    unsigned int bits;
    char ext[8];
    const char* dot = strrchr(file, '.');
    if (!dot || strlen(dot) > 5)
        return 0;
    snprintf(ext, sizeof ext, "%s", dot + 1);
    for (char* p = ext; *p; p++)
        *p = (char)(*p | 0x20);
    int dds = !strcmp(ext, "dds");
    if (!dds && strcmp(ext, "png"))
        return 0;
    if (strstr(file, "-mip") || strstr(file, "-r"))
        return 0;
    int n = 0;
    if (sscanf(file, "%llx-%llx-%x%n", &a, &b, &bits, &n) == 3 && file + n == dot) {
        e->mTex = a, e->mClut = b, e->mBits = bits;
    } else if (sscanf(file, "%llx-%x%n", &a, &bits, &n) == 2 && file + n == dot) {
        e->mTex = a, e->mClut = 0, e->mBits = bits;
    } else {
        return 0;
    }
    e->mBits &= ~(1u << 14);                                // once TCC: not part of the name any more
    e->mDds = dds;
    return 1;
}

static void AddFile(const SaveFsInfo* info, void* ctx)
{
    const char* dir = (const char*)ctx;
    char path[kSaveFsPathMax];
    snprintf(path, sizeof path, "%s" SAVEFS_SEP "%s", dir, info->name);
    if (info->isDir) {
        if (info->name[0] != '.' && sListDepth < 4) {
            char* copy = strdup(path);
            sListDepth++;
            SaveFsList(copy, AddFile, copy);
            sListDepth--;
            free(copy);
        }
        return;
    }
    sEntry e;
    if (!ParseName(info->name, &e))
        return;
    if (sNumEntries == sMaxEntries) {
        int cap = sMaxEntries ? sMaxEntries * 2 : 1024;
        sEntry* n = (sEntry*)realloc(sEntries, sizeof(sEntry) * cap);
        if (!n)
            return;
        sEntries = n, sMaxEntries = cap;
    }
    e.mPath = strdup(path);
    sEntries[sNumEntries++] = e;
}

#ifdef _WIN32
/** texture_pack_preload: reads every replacement once, so first uses find it in the OS file cache. */
static DWORD WINAPI WarmUp(LPVOID)
{
    DWORD start = GetTickCount();
    unsigned long long bytes = 0;
    static unsigned char chunk[1 << 16];
    for (int i = 0; i < sNumEntries; i++) {
        FILE* f = fopen(sEntries[i].mPath, "rb");
        if (!f)
            continue;
        size_t n;
        while ((n = fread(chunk, 1, sizeof chunk, f)) > 0)
            bytes += n;
        fclose(f);
    }
    HostLog("texpack", "preload: %d files, %.1f MB read in %.2f s (background)", sNumEntries, bytes / 1048576.0,
            (GetTickCount() - start) / 1000.0);
    return 0;
}
#endif

/** The folder: texture_pack_dir, else the user's PCSX2 folder for SLUS-20772 when it exists. */
static int FindDir()
{
    const char* dir = PlatSetting("texture_pack_dir");
    SaveFsInfo info;
    if (*dir) {
        snprintf(sDir, sizeof sDir, "%s", dir);
        return SaveFsStat(sDir, &info) && info.isDir;
    }
#ifdef _WIN32
    const char* home = getenv("USERPROFILE");
    if (home && *home) {
        snprintf(sDir, sizeof sDir, "%s\\Documents\\PCSX2\\textures\\SLUS-20772", home);
        if (SaveFsStat(sDir, &info) && info.isDir)
            return 1;
    }
#endif
    sDir[0] = 0;
    return 0;
}

int GfxTexPackEnabled()
{
    static unsigned int sGen = ~0u;
    static int sOn = -1;
    if (sGen != PlatSettingsGeneration()) {     // round O2: the setting changes live (the textures loaded after it)
        sGen = PlatSettingsGeneration();
        int on = PlatSettingInt("texture_pack", 1) != 0;
        if (sOn >= 0 && on != sOn)
            HostLog("texpack", "texture_pack = %d: the textures loaded from now on (the next race or menu load)", on);
        sOn = on;
    }
    if (!sOn)
        return 0;
    if (sState >= 0)
        return sState;
    sState = 0;
    if (!FindDir()) {
        if (sDir[0])
            HostLog("texpack", "texture_pack_dir %s: not a folder", sDir);
        return 0;
    }
    char repl[kSaveFsPathMax];
    snprintf(repl, sizeof repl, "%s" SAVEFS_SEP "replacements", sDir);
#ifdef _WIN32
    DWORD start = GetTickCount();
#endif
    SaveFsList(repl, AddFile, repl);
    if (!sNumEntries) {
        HostLog("texpack", "%s: no replacements", repl);
        return 0;
    }
    qsort(sEntries, sNumEntries, sizeof(sEntry), CompareEntries);
#ifdef _WIN32
    HostLog("texpack", "%s: %d replacements indexed in %lu ms", repl, sNumEntries, GetTickCount() - start);
    if (PlatSettingInt("texture_pack_preload", 1)) {
        HANDLE t = CreateThread(0, 0, WarmUp, 0, 0, 0);
        if (t)
            CloseHandle(t);
    }
#else
    HostLog("texpack", "%s: %d replacements indexed", repl, sNumEntries);
#endif
    sState = 1;
    return 1;
}

static const sEntry* Find(const sGfxTexName& name)
{
    if (!GfxTexPackEnabled())
        return 0;
    sEntry key;
    memset(&key, 0, sizeof key);
    key.mTex = name.mTex;
    key.mClut = name.mPaletted ? name.mClut : 0;
    key.mBits = name.mBits;
    return (const sEntry*)bsearch(&key, sEntries, sNumEntries, sizeof(sEntry), CompareEntries);
}

int GfxTexPackFind(const sGfxTexName& name)
{
    return Find(name) != 0;
}

int GfxTexPackLoad(const sGfxTexName& name, unsigned char** data, unsigned int* size, int* dds)
{
    const sEntry* e = Find(name);
    if (!e)
        return 0;
    if (SaveFsReadAll(e->mPath, data, size) != 0) {
        HostLog("texpack", "cannot read %s", e->mPath);
        return 0;
    }
    *dds = e->mDds;
    return 1;
}
