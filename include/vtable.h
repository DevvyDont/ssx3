#ifndef VTABLE_H
#define VTABLE_H

// RETAIL_VTABLES: 1 when the build uses g++ 2.95's own vtables (the PS2 build), 0 for every other compiler (clang:
// the readability scorer and the host port), keyed on the compiler like EE_INLINE_ASM (eeasm.h).
// PORT: code that still reads or writes a vtable by hand (VPTR_OF / VPTR_AT, sVEntry slots, vthis, `X_vtbl` stores)
// keeps that hand form for the PS2 build and gives the host the real C++ (a virtual call, a constructor, `delete`):
//     #if RETAIL_VTABLES
//         ... the hand form ...
//     #else
//         ... the real C++ ...
//     #endif /* RETAIL_VTABLES */
// Both sides keep the same statement order, so a later fix lands in both.
//
// C units may include this header for RETAIL_VTABLES / RETAIL_VTABLE_ALIAS and VPTR_AT (the templates are C++ only).
//
// RETAIL_VTABLE_ALIAS("_vt$<len><class>", "<retail label>"): binds g++ 2.95's name for a class's vtable (or for a
// secondary one, `_vt$<class>$<base>`) to the retail vtable's label with an assembler equate, so the vptr stores
// and virtual calls g++ emits relocate against the retail data. No code. Under any other compiler it expands to
// nothing: the host compiler emits and names its own vtables.
//
// RETAIL_CTOR_NAME("<retail label>"): an inline constructor's retail name, for g++ 2.95 only. Clang gives a constructor
// two symbols; with one label for both, an inline one sends it into an endless loop.
#if defined(__GNUC__) && __GNUC__ < 3 && !defined(__clang__)
#define RETAIL_VTABLES 1
#define RETAIL_VTABLE_ALIAS(vt, label) __asm__(vt " = " label);
#define RETAIL_CTOR_NAME(label) __asm__(label)
#else
#define RETAIL_VTABLES 0
#define RETAIL_VTABLE_ALIAS(vt, label)
#define RETAIL_CTOR_NAME(label)
#endif

#ifdef __cplusplus
// A g++ 2.95 vtable slot: the this-pointer adjustment, the slot index and the function. F is the slot's function
// type (sVEntry<void> is a raw slot). Matching code makes virtual calls through these by hand:
//     sVEntry<void(void*, int)>* vt = obj->vtbl;  vt[k].fn((char*)obj + vt[k].delta, arg);
// C units can't use the template; they keep a struct with the same three fields.
template <class F> struct sVEntry {
    short delta;
    short index;
    F* fn;
};

// The object a slot's function runs on: obj moved by the slot's this-adjustment (g++ 2.95 stores in each slot the
// offset from the object the vtable belongs to to the base class that defined the function). With it a virtual call
// reads
//     vt[k].fn(vthis(obj, vt[k]), arg);
// V is any slot type with a `delta` member (sVEntry<F>, or a C-style slot struct).
template <class V> inline void* vthis(void* obj, const V& slot)
{
    return (char*)obj + slot.delta;
}

// The same with the slot's this-adjustment already read into a local, for a call whose slot retail reads before a
// store that would make the compiler read it again (a constructor's vptr store):
//     short delta = vt[k].delta; F* fn = vt[k].fn; ...store...; fn(vthis(obj, delta));
inline void* vthis(void* obj, short delta)
{
    return (char*)obj + delta;
}
#endif /* __cplusplus */

// The vptr of a real polymorphic class at byte offset off, for the constructors and destructors the matching code
// writes by hand as extern "C" functions (a C++ constructor stores it itself), and for the hand-made virtual calls
// that still read it (VPTR_OF below names the class instead of the offset).
// g++ 2.95 puts it after the own data of the first class in the hierarchy that declares a virtual.
// A macro reading through a one-member struct, so the access is what the flat headers' `mVtbl` member was: an inline
// function returning a reference leaves copies in the RTL that keep the scheduler from moving the load (cSSXApp::init
// loads GrMan's vptr before it stores GrMan).
struct sVptr {
    void** vptr;
};
#define VPTR_AT(obj, off) (((sVptr*)((char*)(obj) + (off)))->vptr)
// The same by class: Root is the class that introduces the vptr, whose last word it is (it follows Root's own data):
//     VPTR_OF(cUILocaleInterface, self) = cFELocale_vtbl;   vt = (sVEntry<...>*)VPTR_OF(cGraphicsMan, gm);
#define VPTR_OF(Root, obj) VPTR_AT(obj, sizeof(Root) - sizeof(void**))
// A whole vtable held as a value: N raw slots, 8-byte aligned. [L] gcc-2.95.3 cp/search.c expand_upcast_fixups: a
// constructor that is not in charge of its virtual bases copies the class's vtable into a local (aligned for doubles)
// and patches the virtual-base deltas there before storing its address (cGroundMotion::cGroundMotion,
// cHandplantMotion::cHandplantMotion, cWipeoutControl::cWipeoutControl, cWipeoutMotion_cWipeoutMotion,
// cPlayer_cPlayer). Copying the .rodata image (`sVTable<9> v = D_xxxx;`) reproduces it. [Staged by views2 group A.]
#ifdef __cplusplus
template <int N> struct sVTable {
    sVEntry<void> entries[N];
} __attribute__((aligned(8)));

// CHECK_SIZE cannot paste a template-id, so the checks are spelled out (as online/lobbyman.h does for _List_node).
#ifndef DECOMP_NO_LAYOUT_CHECKS
typedef char check_sVTable9_size[(sizeof(sVTable<9>) == 0x48) ? 1 : -1];
typedef char check_sVTable22_size[(sizeof(sVTable<22>) == 0xB0) ? 1 : -1];
typedef char check_sVTable9_align[(__alignof__(sVTable<9>) == 8) ? 1 : -1];
#endif
#endif /* __cplusplus */

#endif
