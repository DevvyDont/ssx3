#include "world/wctag.h"
struct sTriggerEntry18;
extern "C" int func_002B6C90(void* self, int a1, sTriggerEntry18* entries, int n);

struct sRefSet_6B50 {
    char pad_0x0[0x1C];
    unsigned int* refs;     // 0x1C
};

struct sRefWorld_6B50 {
    char pad_0x0[0x8];
    sRefSet_6B50** sets;    // 0x8
};

extern sRefWorld_6B50** cWorld_m_pTheWorld;

static inline void* refToPtr_6B50(unsigned int p)
{
    return (void*)(p << 2);
}

static inline void* lookup_6B50(unsigned int id)
{
    sRefSet_6B50* set = (*cWorld_m_pTheWorld)->sets[id & 0xFF];
    if (set == 0) {
        return 0;
    }
    unsigned int p = WC_TAG_LOC(set->refs[id >> 8]);
    if (p == 0) {
        return 0;
    }
    return refToPtr_6B50(p);
}

struct sTrigEnt_6B50;

struct sTrigObj_6B50 {
    char pad_0x0[0x8C];
    sTrigEnt_6B50* owner;   // 0x8C
};

struct sTrigEnt_6B50 {
    int f0;
    int f4;
    int f8;
    union {
        unsigned int id;    // on disk
        sTrigObj_6B50* obj; // once resolved
    } ref;                  // 0xC
    int data;               // 0x10: offset on disk, pointer once fixed up
    int f14;
};

struct sTrigData_6B50 {
    signed char loaded;     // 0x0
    char pad_0x1[0xB];
    int count;              // 0xC
    sTrigEnt_6B50 entries[1]; // 0x10
};

// PORT: the unit declares func_002B6B50 as void(void*); its callers pass the data pointer through.
int func_002B6B50_impl(void* self, sTrigData_6B50* d) __asm__("func_002B6B50");

int func_002B6B50_impl(void* self, sTrigData_6B50* d)
{
    if (d == 0) {
        return 0;
    }
    if (d->loaded != 0) {
        return 0;
    }
    sTrigEnt_6B50* entries = d->entries;
    int n = d->count;
    sTrigEnt_6B50* e = entries;
    for (int i = 0; i < n; i++, e++) {
        // PORT: offset-to-pointer fixup through int
        e->data = (int)d + e->data;
        unsigned int id = e->ref.id;
        if (id != 0xFFFFFFFF) {
            e->ref.obj = (sTrigObj_6B50*)lookup_6B50(id);
        } else {
            e->ref.obj = 0;
        }
        if (e->ref.obj != 0) {
            e->ref.obj->owner = e;
        }
    }
    return func_002B6C90(self, (int)d, (sTriggerEntry18*)entries, n);
}
