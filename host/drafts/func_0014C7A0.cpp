// Views this draft used from the unit at the time it was scored (since retired there onto cBEBoltDB /
// cBECharProfileDB); same layouts as before.
struct sBEEnt_14BE70 {
    char pad0[0x14];
    char* name;         // 0x14
    char* sub[4];       // 0x18
    char* f28;          // 0x28
    char* f2C;          // 0x2C
    char* f30;          // 0x30
    int f34;
};
struct sBELib_14BE70 {
    char* buf;                  // 0x0
    sBEEnt_14BE70* entries;     // 0x4
    char* t8;                   // 0x8
    char* tC;                   // 0xC
    char* t10;                  // 0x10
    char* strings;              // 0x14
    int f18;
    int n0;                     // 0x1C
    int n1;                     // 0x20
    int n2;                     // 0x24
    int n3;                     // 0x28
};
struct sFlagEntry_14AFB0
{
    short id;
    unsigned short flags;
    sFlagEntry_14AFB0() : id(-1), flags(0) {}
};
struct sProfile_14AFB0
{
    char pad[0x288];
    short* index;
    int count;
    sFlagEntry_14AFB0 entries[0x20D];
};
int func_0014D988(void* self, int i) __asm__("cBEBoltDB_getNumCharBolts__FPvi");
// The unit's helper as it was (it now takes cBECharProfileDB*); an overload on the old view.
static inline sFlagEntry_14AFB0* getEntry_14AFB0(sProfile_14AFB0* p, int idx)
{
    short k = p->index[idx];
    if (k >= 0)
        return &p->entries[k];
    return 0;
}

// Library entry (0x38 bytes) of cBELibrary's entry table.
struct sLibEnt_14C7A0 {
    char pad00[0x4];
    short prof;                 // 0x04: index into the profile's index table
    char pad06[0xE];
    char* name;                 // 0x14
    char* sub[4];               // 0x18
    char* s28;                  // 0x28
    char* s2C;                  // 0x2C
    int f30;                    // 0x30
    int low : 7;                // 0x34
    int marked : 1;             // 0x34 bit 7: kept by the compaction below
    int high : 24;
};

struct sBELibTables;
extern "C" void* func_0014D9D0(sBELibTables* self, int i) __asm__("cBEBoltDB_getCharBolts1");
extern "C" int func_001474C8(void* iface, int player) __asm__("cBENewPlayerInterface_getPlayerCheatCharID");
int cBENewPlayerInterface_getPlayerCharID(void* iface, int player)
    __asm__("cBENewPlayerInterface_getPlayerCharID__FPvi");  // HOST: bind the retail name
extern "C" void* func_0014D240_14C7A0(void* self) __asm__("cBEBoltDB_freeData");
extern "C" unsigned int strlen(const char* s);
extern const char D_0045A628[];

static inline int flags_14C7A0(sLibEnt_14C7A0* e)
{
    return *(int*)((char*)e + 0x34);
}

static inline int isMarked_14C7A0(sLibEnt_14C7A0* e)
{
    return e->marked;
}

static inline int hasFlag_14C7A0(int fl, int bit)
{
    return fl & bit;
}

// Adds the bytes of string storage the entry needs (its four sub strings, 0x2C and 0x28; not its name).
#define STRBYTES(e)                                         \
    {                                                       \
        int k;                                              \
        for (k = 0; k < 4; k++) {                           \
            if ((e)->sub[k]) {                              \
                strBytes += strlen((e)->sub[k]) + 1;        \
            }                                               \
        }                                                   \
        if ((e)->s2C) {                                     \
            strBytes += strlen((e)->s2C) + 1;               \
        }                                                   \
        if ((e)->s28) {                                     \
            strBytes += strlen((e)->s28) + 1;               \
        }                                                   \
    }

// Compacts the library: keeps the entries the players' profiles (cBELibrary_profileLib, D_004BA348) can see,
// copies them and their strings into one new block, and frees the old one.
extern "C" void func_0014C7A0(void* vself)
{
    sBELib_14BE70* self = (sBELib_14BE70*)vself;
    int strBytes = 0;
    int keep = 0;
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 1);
    int nPairs = self->n2;
    int i;
    int id2;
    int nOut;
    int j;
    int id;
    int p;
    for (i = 0; i < self->n0; i++) {
        ((sLibEnt_14C7A0*)self->entries)[i].marked = 0;
    }
    for (p = 0; p < 2; p++) {
        int id = func_001474C8(iface, p);
        if (!(id >= 10 && id < 30)) {
            id = cBENewPlayerInterface_getPlayerCharID(iface, p);
        }
        if (id >= 0 && id < 10) {
            sLibEnt_14C7A0* e = (sLibEnt_14C7A0*)func_0014D9D0((sBELibTables*)self, id);
            int n = func_0014D988(self, id);
            sProfile_14AFB0* prof = (sProfile_14AFB0*)((char*)cBELibrary_profileLib + p * 0x9b50 + id * 0xf88);
            int j;
            for (j = 0; j < n; j++, e++) {
                int fl = flags_14C7A0(e);
                if (hasFlag_14C7A0(fl, 0x80)) {
                    continue;
                }
                sFlagEntry_14AFB0* fe = getEntry_14AFB0(prof, e->prof);
                if (hasFlag_14C7A0(fl, 0x100) || hasFlag_14C7A0(fl, 0x200) || hasFlag_14C7A0(fl, 0x400)
            || hasFlag_14C7A0(fl, 0x800)) {
                    if (!(fe->flags & 0x10)) {
                        if (fe->flags & 2) {
                            continue;
                        }
                    }
                    if (e->name) {
                        strBytes += strlen(e->name) + 1;
                    }
                    STRBYTES(e);
                    keep++;
                    e->marked = 1;
                } else if (fe->flags & 0x10) {
                    STRBYTES(e);
                    keep++;
                    e->marked = 1;
                }
            }
        } else if (id >= 10 && id < 30) {
            sLibEnt_14C7A0* e = (sLibEnt_14C7A0*)func_0014D9D0((sBELibTables*)self, id);
            int n = func_0014D988(self, id);
            int j;
            for (j = 0; j < n; j++, e++) {
                if (isMarked_14C7A0(e)) {
                    continue;
                }
                STRBYTES(e);
                keep++;
                e->marked = 1;
            }
        }
    }
    {
        // HOST (round N9; pc_hook.h bolt_db_keep, notes/online/SESSION.md section 24): an online race's humans past
        // players 0 and 1 (a human's record: its profile, 0 or 1, and its character) keep their shown bolts as the
        // players do; the cut kept only the computers' shown bolts of their characters, so such a rider wore a
        // fragment of its look. An entry already kept is not counted twice.
        int records[12];
        int nRecords = 0;
        PC_HOOK(bolt_db_keep, records, 12, &nRecords);
        for (int x = 0; x < nRecords && x < 12; x++) {
            int xp = records[x] >> 8;
            int xid = records[x] & 0xff;
            if (xp < 0 || xp > 1 || xid >= 10) {
                continue;
            }
            sLibEnt_14C7A0* e = (sLibEnt_14C7A0*)func_0014D9D0((sBELibTables*)self, xid);
            int n = func_0014D988(self, xid);
            sProfile_14AFB0* prof = (sProfile_14AFB0*)((char*)cBELibrary_profileLib + xp * 0x9b50 + xid * 0xf88);
            for (int k = 0; k < n; k++, e++) {
                int fl = flags_14C7A0(e);
                sFlagEntry_14AFB0* fe = isMarked_14C7A0(e) || hasFlag_14C7A0(fl, 0x80) ? 0
                                                                                      : getEntry_14AFB0(prof, e->prof);
                if (!fe || !(fe->flags & 0x10)) {
                    continue;
                }
                if ((hasFlag_14C7A0(fl, 0x100) || hasFlag_14C7A0(fl, 0x200) || hasFlag_14C7A0(fl, 0x400)
                     || hasFlag_14C7A0(fl, 0x800)) && e->name) {
                    strBytes += strlen(e->name) + 1;    // the copy below keeps these entries' names
                }
                STRBYTES(e);
                keep++;
                e->marked = 1;
            }
        }
    }
    for (id = 0; id < 10; id++) {
        sProfile_14AFB0* prof = (sProfile_14AFB0*)((char*)&D_004BA348 + id * 0xf88);
        sLibEnt_14C7A0* e = (sLibEnt_14C7A0*)func_0014D9D0((sBELibTables*)self, id);
        int n = func_0014D988(self, id);
        int j;
        for (j = 0; j < n; j++, e++) {
            if (isMarked_14C7A0(e)) {
                continue;
            }
            if (!(getEntry_14AFB0(prof, e->prof)->flags & 0x10)) {
                continue;
            }
            STRBYTES(e);
            keep++;
            e->marked = 1;
        }
    }
    for (id2 = 10; id2 < 30; id2++) {
        sLibEnt_14C7A0* e = (sLibEnt_14C7A0*)func_0014D9D0((sBELibTables*)self, id2);
        int n = func_0014D988(self, id2);
        int j;
        for (j = 0; j < n; j++, e++) {
            if (isMarked_14C7A0(e)) {
                continue;
            }
            STRBYTES(e);
            keep++;
            e->marked = 1;
        }
    }
    sLibEnt_14C7A0* out = (sLibEnt_14C7A0*)new (D_0045A628, 0, 0) char[keep * 0x38 + strBytes + nPairs * 8];
    char* pairs = (char*)(out + keep);
    char* strs = pairs + nPairs * 8;
    char* buf = strs;
    nOut = 0;
    sLibEnt_14C7A0* e = (sLibEnt_14C7A0*)self->entries;
    for (j = 0; j < self->n0; j++, e++) {
        if (!isMarked_14C7A0(e)) {
            continue;
        }
        out[nOut] = *e;
        out[nOut].marked = 0;
        int fl = flags_14C7A0(e);
        if (hasFlag_14C7A0(fl, 0x100) || hasFlag_14C7A0(fl, 0x200) || hasFlag_14C7A0(fl, 0x400)
            || hasFlag_14C7A0(fl, 0x800)) {
            if (e->name) {
                strcpy(buf, e->name);
                out[nOut].name = buf;
                buf += strlen(e->name) + 1;
            }
        } else {
            out[nOut].name = 0;
        }
        int k;
        for (k = 0; k < 4; k++) {
            if (e->sub[k]) {
                strcpy(buf, e->sub[k]);
                out[nOut].sub[k] = buf;
                buf += strlen(e->sub[k]) + 1;
            }
        }
        if (e->s2C) {
            strcpy(buf, e->s2C);
            out[nOut].s2C = buf;
            buf += strlen(e->s2C) + 1;
        }
        if (e->s28) {
            strcpy(buf, e->s28);
            out[nOut].s28 = buf;
            buf += strlen(e->s28) + 1;
        }
        out[nOut].f30 = 0;
        nOut++;
    }
    if (nPairs > 0) {
        MEM_copy(pairs, self->tC, self->n2 * 8);
    }
    func_0014D240_14C7A0(self);
    self->buf = (char*)out;
    self->entries = (sBEEnt_14BE70*)out;
    self->n0 = keep;
    self->strings = strs;
    self->tC = pairs;
    self->n2 = nPairs;
}

#undef STRBYTES
