#include "world/wctag.h"
struct sTrackWorld51C0;
extern "C" sTrackWorld51C0** func_002D1BD8();
struct sDebounceState;
extern "C" void func_003442E0(sDebounceState* self);
extern "C" void* func_00344800(void* self);

struct sModel4898 {
    char pad_0x0[0x8];
    unsigned int flags;     // 0x8
    char pad_0xc[0x74];
    unsigned int* key;      // 0x80
};

static inline sModel4898* refToPtr4898(unsigned int p)
{
    return (sModel4898*)(p << 2);
}

struct sModelSet4898 {
    char pad_0x0[0x1C];
    unsigned int* refs;     // 0x1C

    sModel4898* lookup(unsigned int idx)
    {
        unsigned int p = WC_TAG_LOC(refs[idx]);
        if (p == 0) {
            return 0;
        }
        return refToPtr4898(p);
    }
};

struct sWorld4898 {
    char pad_0x0[0x8];
    sModelSet4898** sets;   // 0x8
};

static inline sModel4898* getModel4898(unsigned int id)
{
    sModelSet4898* set = (*(sWorld4898**)func_002D1BD8())->sets[id & 0xFF];
    if (set == 0) {
        return 0;
    }
    return set->lookup(id >> 8);
}

struct sModelRef4898 {
    unsigned int id;

    sModel4898* get()
    {
        return getModel4898(id);
    }
};

struct sEnt4898 {
    sModelRef4898 ref;
    int f4;
};

struct sBlock4898 {
    int count;              // 0x0
    int f4;                 // 0x4
    unsigned int key;       // 0x8
    sEnt4898 ents[32];      // 0xC
    char pad[0x1F4 - 0x10C];
};

// PORT: the unit declares func_00344898(void* elem, void* arg); the body takes (block, int id-low-byte).
void func_00344898_impl(sBlock4898* self, int which) __asm__("func_00344898");

static inline void remove4898(sBlock4898* self, unsigned int id)
{
    for (int j = 0; j < 32; j++) {
        sEnt4898* e = &self->ents[j];
        if (e->ref.id == id) {
            sModel4898* m2 = e->ref.get();
            m2->flags = (m2->flags & 0xFFFFFFFB) | 2;
            e->ref.id = 0xFFFFFFFF;
            if (--self->count <= 0) {
                func_00344800(self);
                func_003442E0((sDebounceState*)self);
            }
            return;
        }
    }
}

static inline bool isValid4898(sEnt4898* e)
{
    return ~e->ref.id != 0;
}

void func_00344898_impl(sBlock4898* self, int which)
{
    int i = 0;
loop:
    if (isValid4898(&self->ents[i])) {
        char* e = (char*)self + (i << 3);
        if (*(unsigned char*)(e + 0xC) == which) {
            remove4898(self, *(unsigned int*)(e + 0xC));
        }
    }
    i++;
    if (i < 32) {
        goto loop;
    }
}
