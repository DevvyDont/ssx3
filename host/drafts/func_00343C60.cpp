#include "world/wctag.h"
struct sTrackWorld51C0;
extern "C" sTrackWorld51C0** func_002D1BD8();
extern "C" void func_00344368(void* self, int a1);
unsigned int BXrand();

struct sModel_3C60 {
    char pad_0x0[0x8];
    unsigned int flags;     // 0x8
    char pad_0xC[0x74];
    unsigned int* list;     // 0x80
};

static inline sModel_3C60* refToPtr_3C60(unsigned int p)
{
    return (sModel_3C60*)(p << 2);
}

struct sModelSet_3C60 {
    char pad_0x0[0x1C];
    unsigned int* refs;     // 0x1C

    sModel_3C60* lookup(unsigned int idx)
    {
        unsigned int p = WC_TAG_LOC(refs[idx]);
        if (p == 0) {
            return 0;
        }
        return refToPtr_3C60(p);
    }
};

struct sWorld_3C60 {
    char pad_0x0[0x8];
    sModelSet_3C60** sets;  // 0x8
};

struct sModelRef_3C60 {
    unsigned int id;

    sModel_3C60* get()
    {
        sModelSet_3C60* set = (*(sWorld_3C60**)func_002D1BD8())->sets[id & 0xFF];
        if (set == 0) {
            return 0;
        }
        return set->lookup(id >> 8);
    }
};

struct sSlot_3C60 {
    unsigned int id;
    unsigned int phase;
};

struct sRec_3C60 {
    int count;              // 0x0
    int f4;
    unsigned int key;       // 0x8
    sSlot_3C60 slots[32];   // 0xC
    char pad_0x10C[0x8];
    unsigned int range;     // 0x114
    char pad_0x118[0x1F4 - 0x118];
};

static inline void add_3C60(sRec_3C60* r, sModelRef_3C60* ref)
{
    for (int j = 0; j < 32; j++) {
        if (r->slots[j].id == 0xFFFFFFFF) {
            if (r->count <= 0) {
                func_00344368(r, ref->id);
            }
            sModel_3C60* m = ref->get();
            m->flags = (m->flags & ~2u) | 4;
            r->slots[j].id = ref->id;
            if (r->range != 0) {
                r->slots[j].phase = BXrand() % r->range;
            } else {
                r->slots[j].phase = 0;
            }
            r->count++;
            return;
        }
    }
}

extern "C" void func_00343C60(sRec_3C60* self, unsigned int id)
{
    sModelRef_3C60 ref;
    ref.id = id;
    unsigned int* list = ref.get()->list;
    int i;
    for (i = 0; i < 5; i++) {
        if ((list[0] >> 8) == self[i].key) {
            add_3C60(&self[i], &ref);
            return;
        }
    }
    for (i = 0; i < 5; i++) {
        if (self[i].key == 0xFFFFFFFF) {
            self[i].key = list[0] >> 8;
            add_3C60(&self[i], &ref);
            return;
        }
    }
}
