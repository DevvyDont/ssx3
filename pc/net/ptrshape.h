// pc/net/ptrshape.h: a word's pointer shape against this executable (round K12c; pc/net/ptrshape.cpp).
//
// A co-op snapshot join (pc/net/snapjoin.cpp) takes memory from bytes its partner sent. Every received word that
// differs from the joiner's own is classified against the executable's link-time pointer table (tools/pc/ptrtab.py,
// pc/net/ptrtab_data.c): the code's function entries, the vtables' address points (where an object's vptr points)
// and the image's other spans. snapjoin.cpp's ShapeCheck says which shapes a join refuses (docs/online/CTM3_TECH.md
// 5.6, K12c's notes: the image lies at 1-12 MB, so a number and a pointer often look alike).
#ifndef PC_NET_PTRSHAPE_H
#define PC_NET_PTRSHAPE_H

#ifdef __cplusplus
extern "C" {
#endif

/** A word's value against the executable's image (PcPtrShape). */
enum PcPtrKind {
    kPcPtrOther = 0,        ///< not in the image (a number, the arena, the host objects, a library, a mirror)
    kPcPtrFunc,             ///< a function's entry
    kPcPtrCode,             ///< in the code, not a function's entry
    kPcPtrVtable,           ///< a vtable's address point (where an object's vptr points)
    kPcPtrInVtable,         ///< in a vtable, not an address point
    kPcPtrImage,            ///< other image memory (data, read-only data, headers)
    kPcPtrKinds
};

/**
 * 1 when the table is filled and made from this executable (its anchor is PcPtrTabAnchor's address, its arrays
 * fit and are sorted); else 0 and why in @p why (may be null). Checked once, then remembered.
 */
int PcPtrTabReady(const char** why);

/** @p v's kind (kPcPtrOther when the table is not ready). */
int PcPtrShape(unsigned int v);

/** The table's counts for the log: function entries, vtable address points, vtables, code bytes. */
void PcPtrTabCounts(unsigned int* funcs, unsigned int* points, unsigned int* vtables, unsigned int* codeBytes);

/** The kind's name for the logs ("function entry", ...). */
const char* PcPtrKindName(int kind);

#ifdef __cplusplus
}
#endif

#endif /* PC_NET_PTRSHAPE_H */
