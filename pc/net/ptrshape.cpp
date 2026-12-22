// pc/net/ptrshape.cpp: a word's pointer shape against this executable (round K12c; pc/net/ptrshape.h).
//
// Host build only. The table (pc/net/ptrtab_data.c, filled after the link by tools/pc/ptrtab.py), 32-bit words:
//   0 magic "PTB1", 1 version, 2 capacity, 3 the anchor (PcPtrTabAnchor's address), 4-5 the image's range, 6-7 the
//   arena's (excluded: the game's heap, part of a Windows image), 8 code ranges, 9 function entries, 10 vtable
//   address points, 11 vtables, 12-15 zero, 16-31 the code ranges (start, end), then the sorted function entries,
//   the sorted address points and the vtables' spans (start, end; sorted, disjoint).
#include "ptrshape.h"

extern "C" const volatile unsigned int gPcPtrTab[];    // pc/net/ptrtab_data.c
extern "C" void PcPtrTabAnchor(void);

namespace {

enum {
    kMagic = 0x31425450u,           // "PTB1"
    kVersion = 1,
    kRanges = 8,
    kHead = 16 + 2 * kRanges
};

struct Tab {
    int state;                      // 0 not checked, 1 ready, -1 not usable
    const char* why;
    unsigned int imgLo, imgHi, arenaLo, arenaHi, nCode, nFunc, nPoint, nVt;
    unsigned int code[kRanges][2];
    const volatile unsigned int* func;
    const volatile unsigned int* point;
    const volatile unsigned int* vt;    // pairs
} sTab;

/** 1 when @p v is in the sorted array @p a of @p n words. */
int Has(const volatile unsigned int* a, unsigned int n, unsigned int v)
{
    unsigned int lo = 0, hi = n;
    while (lo < hi) {
        const unsigned int mid = lo + (hi - lo) / 2;
        if (a[mid] < v)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo < n && a[lo] == v;
}

/** 1 when @p v lies in one of the @p n sorted, disjoint spans of @p a (start, end pairs). */
int InSpan(const volatile unsigned int* a, unsigned int n, unsigned int v)
{
    unsigned int lo = 0, hi = n;    // the first span whose end is past v
    while (lo < hi) {
        const unsigned int mid = lo + (hi - lo) / 2;
        if (a[2 * mid + 1] <= v)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo < n && a[2 * lo] <= v;
}

int Sorted(const volatile unsigned int* a, unsigned int n, unsigned int step)
{
    for (unsigned int i = step; i < n * step; i += step)
        if (a[i - step] >= a[i])
            return 0;
    return 1;
}

int Check()
{
    const volatile unsigned int* t = gPcPtrTab;
    const unsigned int cap = t[2];
    if (t[0] != kMagic) {
        sTab.why = "the executable's pointer table was not filled (tools/pc/ptrtab.py after the link)";
        return 0;
    }
    if (t[1] != kVersion) {
        sTab.why = "the pointer table's version";
        return 0;
    }
    if (t[3] != (unsigned int)(unsigned long)&PcPtrTabAnchor) {
        sTab.why = "the pointer table was made from another executable (its anchor)";
        return 0;
    }
    sTab.imgLo = t[4];
    sTab.imgHi = t[5];
    sTab.arenaLo = t[6];
    sTab.arenaHi = t[7];
    sTab.nCode = t[8];
    sTab.nFunc = t[9];
    sTab.nPoint = t[10];
    sTab.nVt = t[11];
    if (!sTab.nCode || sTab.nCode > kRanges || !sTab.nFunc || sTab.nFunc > cap || sTab.nPoint > cap
        || sTab.nVt > cap || kHead + sTab.nFunc + sTab.nPoint + 2 * sTab.nVt > cap || sTab.imgLo >= sTab.imgHi) {
        sTab.why = "the pointer table's counts";
        return 0;
    }
    for (unsigned int i = 0; i < sTab.nCode; i++) {
        sTab.code[i][0] = t[16 + 2 * i];
        sTab.code[i][1] = t[17 + 2 * i];
        if (sTab.code[i][0] >= sTab.code[i][1] || sTab.code[i][0] < sTab.imgLo || sTab.code[i][1] > sTab.imgHi) {
            sTab.why = "the pointer table's code ranges";
            return 0;
        }
    }
    sTab.func = t + kHead;
    sTab.point = sTab.func + sTab.nFunc;
    sTab.vt = sTab.point + sTab.nPoint;
    if (!Sorted(sTab.func, sTab.nFunc, 1) || !Sorted(sTab.point, sTab.nPoint, 1) || !Sorted(sTab.vt, sTab.nVt, 2)
        || !Has(sTab.func, sTab.nFunc, (unsigned int)(unsigned long)&PcPtrTabAnchor)) {
        sTab.why = "the pointer table's arrays";
        return 0;
    }
    return 1;
}

} // namespace

extern "C" int PcPtrTabReady(const char** why)
{
    if (!sTab.state)
        sTab.state = Check() ? 1 : -1;
    if (why)
        *why = sTab.state > 0 ? "" : sTab.why;
    return sTab.state > 0;
}

extern "C" int PcPtrShape(unsigned int v)
{
    if (!PcPtrTabReady(0) || v < sTab.imgLo || v >= sTab.imgHi || (v >= sTab.arenaLo && v < sTab.arenaHi))
        return kPcPtrOther;
    for (unsigned int i = 0; i < sTab.nCode; i++)
        if (v >= sTab.code[i][0] && v < sTab.code[i][1])
            return Has(sTab.func, sTab.nFunc, v) ? kPcPtrFunc : kPcPtrCode;
    if (InSpan(sTab.vt, sTab.nVt, v))
        return Has(sTab.point, sTab.nPoint, v) ? kPcPtrVtable : kPcPtrInVtable;
    return kPcPtrImage;
}

extern "C" void PcPtrTabCounts(unsigned int* funcs, unsigned int* points, unsigned int* vtables,
                               unsigned int* codeBytes)
{
    const int ok = PcPtrTabReady(0);
    unsigned int bytes = 0;
    for (unsigned int i = 0; ok && i < sTab.nCode; i++)
        bytes += sTab.code[i][1] - sTab.code[i][0];
    *funcs = ok ? sTab.nFunc : 0;
    *points = ok ? sTab.nPoint : 0;
    *vtables = ok ? sTab.nVt : 0;
    *codeBytes = bytes;
}

extern "C" const char* PcPtrKindName(int kind)
{
    static const char* const kNames[kPcPtrKinds] = {"no image pointer", "a function entry", "code, not an entry",
                                                    "a vtable address point", "inside a vtable, not an address point",
                                                    "image data"};
    return kind >= 0 && kind < kPcPtrKinds ? kNames[kind] : "?";
}
