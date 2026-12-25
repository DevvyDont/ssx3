#include "common.h"
#include "be/bedbprofile.h"
#include "be/bedbbolt.h"
#include "be/beintplayer.h"
#include "be/beintoption.h"
#include "pc_hook.h"
#include "be/belibrary.h"
#include "be/be.h"
#include "be/beintscore.h"
#include "be/beintstat.h"
#include "bx/bx.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "fe/ovstate.h"
#include "libc.h"

#ifdef SKIP_ASM
struct sBlk9B50_14A5E0 { char d[0x9B50]; };

extern sBlk9B50_14A5E0 D_004BA348;
struct sBEFlagEntry {
    unsigned short field_0x0;
    short flags;
};

static inline tBEProfileBolt* getEntry_14AFB0(cBECharProfileDB* p, int idx)
{
    short k = p->mpBoltsMap[idx];
    if (k >= 0)
        return &p->mBolts[k];
    return 0;
}

extern "C" tBEBoltDef* getCharBolts__9cBEBoltDBi(cBEBoltDB* self, int i);
extern "C" int findBoltIndex__9cBEBoltDBii(cBEBoltDB* self, int g, int key);
#endif
extern "C" void* load__9cBEBoltDB(cBEBoltDB*);
#ifdef SKIP_ASM
extern "C" void setBoltModelPart__9cBEBoltDBiii(cBEBoltDB* db, int groupId, int boltId, int value);
extern "C" void setBoltEquipPoints__9cBEBoltDBiii(cBEBoltDB* db, int groupId, int boltId, int value);
#endif

//100%
INCLUDE_ASM("be/bedbbolt", loadFile__9cBEBoltDB);
#ifdef SKIP_ASM
extern "C" int FILE_loadatz(const char* name, void* buf, int size);
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

/**
 * Loads the bolts file and sets up the bolt database's tables and string pointers.
 *
 * Reads the whole file named by cBEBoltDB::fileName (BXFILE_sizez, FILE_loadatz) into a "BoltsFile" block kept at
 * +0x0. The file holds the id count (stored in kBolt_Num, rounded up to even), then four counted tables: the 0x38-byte
 * bolt definitions (+0x4, count +0x1C), 12-byte records (+0x8, +0x20), 8-byte records (+0xC, +0x24) and 8-byte records
 * (+0x10, +0x28), then one word and the string pool (+0x14).
 *
 * Every non-zero string field of a definition (+0x14, the four at +0x18, +0x28, +0x2C, +0x30) is an offset + 1 into the
 * pool and becomes a pointer. cBEBoltDB::load calls it.
 *
 */
void cBEBoltDB::loadFile()
{
    int size = BXFILE_sizez(cBEBoltDB::fileName);
    char* buf = new ("BoltsFile", 0, 0) char[size];
    mpBoltsFile = buf;
    FILE_loadatz(cBEBoltDB::fileName, buf, size);
    char* fileData = mpBoltsFile;
    kBolt_Num = *(int*)fileData;
    int numBolts = *(int*)(fileData + 4);
    mpCharBolts = (tBEBoltDef*)(fileData + 8);
    mTotalNumCharBolts = numBolts;
    int off = 8 + numBolts * 0x38;
    int numLinks = *(int*)(fileData + off);
    off += 4;
    mpCharRules = (tBEBoltRule*)(fileData + off);
    mTotalNumCharRules = numLinks;
    off += numLinks * 0xC;
    int numPairs = *(int*)(fileData + off);
    off += 4;
    mpCharPairs = (tBEBoltPair*)(fileData + off);
    mTotalNumCharPairs = numPairs;
    off += numPairs * 8;
    int numGroups = *(int*)(fileData + off);
    off += 4;
    mpCharGroups = (tBEBoltGroup*)(fileData + off);
    mTotalNumCharGroups = numGroups;
    off += numGroups * 8;
    off += 4;
    mpStringPool = fileData + off;
    if (kBolt_Num & 1) kBolt_Num++;
    for (int i = 0; i < mTotalNumCharBolts; i++) {
        if (mpCharBolts[i].name) mpCharBolts[i].name = mpStringPool + ((int)mpCharBolts[i].name - 1);
        if (mpCharBolts[i].modelPartFile)
            mpCharBolts[i].modelPartFile = mpStringPool + ((int)mpCharBolts[i].modelPartFile - 1);
        if (mpCharBolts[i].modelFileName)
            mpCharBolts[i].modelFileName = mpStringPool + ((int)mpCharBolts[i].modelFileName - 1);
        if (mpCharBolts[i].pictureName)
            mpCharBolts[i].pictureName = mpStringPool + ((int)mpCharBolts[i].pictureName - 1);
        for (int j = 0; j < 4; j++) {
            if (mpCharBolts[i].lodPartNames[j])
                mpCharBolts[i].lodPartNames[j] = mpStringPool + ((int)mpCharBolts[i].lodPartNames[j] - 1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", buildChildTables__9cBEBoltDB);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);

/**
 * Builds the bolt database's per-group child tables: id to definition index, and each parent's child count and first
 * child.
 *
 * Allocates a "child bolts data" block of 90 * kBolt_Num shorts (kBolt_Num is the number of bolt ids) and carves 30
 * count tables (+0x11C), 30 first-child tables (+0x194) and 30 index tables (+0x4DC) out of it, one per group. The
 * index tables map each definition's id (+0x4) to its index; the count and first tables are keyed by the parent id
 * (+0x6, kNoBoltID for none). The run tracker that sets the first child starts at kBolt_Num instead of -1 and is shared
 * across groups. Nothing in the C calls it.
 */
void cBEBoltDB::buildChildTables()
{
    int last = kBolt_Num;
    short* cursor;

    mpChildBoltsData = new ("child bolts data", 0, 0) short[last * 90];
    cursor = mpChildBoltsData;
    for (int i = 0; i < 30; i++) {
        mpNumChildBolts[i] = cursor;
        cursor += kBolt_Num;
    }
    for (int i = 0; i < 30; i++) {
        mpFirstChildBolt[i] = cursor;
        cursor += kBolt_Num;
    }
    for (int i = 0; i < 30; i++) {
        mpBoltIndex[i] = cursor;
        cursor += kBolt_Num;
        MEM_fill(mpBoltIndex[i], 0, kBolt_Num * 2);
    }
    for (int i = 0; i < mTotalNumCharBolts; i++) {
        mpBoltIndex[mpCharBolts[i].charID][mpCharBolts[i].id] = i;
    }
    for (int i = 0; i < 30; i++) {
        MEM_fill(mpFirstChildBolt[i], 0, kBolt_Num * 2);
        MEM_fill(mpNumChildBolts[i], 0, kBolt_Num * 2);
    }
    for (int i = 0; i < mTotalNumCharBolts; i++) {
        int parentId = mpCharBolts[i].parentId;
        int charGroup = mpCharBolts[i].charID;
        if (parentId != kNoBoltID) {
            mpNumChildBolts[charGroup][parentId]++;
            if (last != parentId) {
                last = parentId;
                mpFirstChildBolt[charGroup][parentId] = i;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", indexCharBolts__9cBEBoltDB);
#ifdef SKIP_ASM
/**
 * Counts the bolt definitions per group and records each group's first index (+0x2C and +0xA4, by byte +0x0).
 *
 * Assumes the definitions are sorted by group. Unlike its three siblings it does not clear the counts first;
 * cBEBoltDB::freeData clears them before the first load.
 */
void cBEBoltDB::indexCharBolts()
{
    int last = -1;
    int i;
    for (i = 0; i < mTotalNumCharBolts; i++) {
        int groupId = mpCharBolts[i].charID;
        mNumCharBolts[groupId]++;
        if (last != groupId) {
            last = groupId;
            mCharBoltsStart[groupId] = i;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", indexRules__9cBEBoltDB);
#ifdef SKIP_ASM
/**
 * Counts the bolt database's 12-byte records (+0x8, count +0x20) per group and records each group's first index (+0x20C
 * and +0x284, by byte +0x0).
 *
 * Clears the counts first; assumes the records are sorted by group.
 */
void cBEBoltDB::indexRules()
{
    int last = 30;
    int i;
    MEM_fill(mNumCharRules, 0, sizeof(mNumCharRules));
    for (i = 0; i < mTotalNumCharRules; i++) {
        int groupId = mpCharRules[i].group;
        mNumCharRules[groupId]++;
        if (last != groupId) {
            last = groupId;
            mCharRulesStart[groupId] = i;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", indexPairs__9cBEBoltDB);
#ifdef SKIP_ASM
/**
 * Counts the bolt database's 8-byte records at +0xC (count +0x24) per group and records each group's first index
 * (+0x2FC and +0x374, by byte +0x0).
 *
 * Clears both tables first; assumes the records are sorted by group.
 */
void cBEBoltDB::indexPairs()
{
    int last = -1;
    int i;
    MEM_fill(mNumCharPairs, 0, sizeof(mNumCharPairs));
    MEM_fill(mCharPairsStart, 0, sizeof(mCharPairsStart));
    for (i = 0; i < mTotalNumCharPairs; i++) {
        int groupId = mpCharPairs[i].group;
        mNumCharPairs[groupId]++;
        if (last != groupId) {
            last = groupId;
            mCharPairsStart[groupId] = i;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", indexGroups__9cBEBoltDB);
#ifdef SKIP_ASM
/**
 * Counts the bolt database's 8-byte records at +0x10 (count +0x28) per group and records each group's first index
 * (+0x3EC and +0x464, by byte +0x0).
 *
 * Clears both tables first; assumes the records are sorted by group.
 */
void cBEBoltDB::indexGroups()
{
    int last = -1;
    int i;
    MEM_fill(mNumCharGroups, 0, sizeof(mNumCharGroups));
    MEM_fill(mCharGroupsStart, 0, sizeof(mCharGroupsStart));
    for (i = 0; i < mTotalNumCharGroups; i++) {
        int groupId = mpCharGroups[i].group;
        mNumCharGroups[groupId]++;
        if (last != groupId) {
            last = groupId;
            mCharGroupsStart[groupId] = i;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", setBoltModelPart__9cBEBoltDBiii);
#ifdef SKIP_ASM
/**
 * Sets byte +0x10 of the bolt definition with id @p key in group @p groupId (found with cBEBoltDB::findBoltIndex).
 *
 * No check for a missing bolt. Only cBEBoltInterface::setBoltModelPart calls it.
 *
 * @param groupId  the group (a character ID)
 * @param key  the bolt id
 * @param value  the new value
 */
void cBEBoltDB::setBoltModelPart(int groupId, int key, int value)
{
    mpCharBolts[findBoltIndex(groupId, key)].modelPart = value;
}
#endif
//100%
INCLUDE_ASM("be/bedbbolt", func_0014C590);
#ifdef SKIP_ASM
/**
 * Sets byte +0x1 of the bolt definition with id @p key in group @p groupId (found with cBEBoltDB::findBoltIndex).
 *
 * No check for a missing bolt. Only func_0014BE00 calls it.
 *
 * @param groupId  the group (a character ID)
 * @param key  the bolt id
 * @param value  the new value
 */
void cBEBoltDB::func_0014C590(int groupId, int key, int value)
{
    mpCharBolts[findBoltIndex(groupId, key)].variant = value;
}
#endif
//100%
INCLUDE_ASM("be/bedbbolt", setBoltEquipPoints__9cBEBoltDBiii);
#ifdef SKIP_ASM
/**
 * Sets short +0xC (equip points) of the bolt definition with id @p key in group @p groupId (found with cBEBoltDB::findBoltIndex).
 *
 * No check for a missing bolt. Only cBEBoltInterface::setBoltEquipPoints calls it.
 *
 * @param groupId  the group (a character ID)
 * @param key  the bolt id
 * @param value  the new value
 */
void cBEBoltDB::setBoltEquipPoints(int groupId, int key, int value)
{
    mpCharBolts[findBoltIndex(groupId, key)].equipPoints = value;
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", __9cBEBoltDB);
#ifdef SKIP_ASM
/**
 * Constructs an empty bolt database: clears its pointers and counts (+0x0 to +0x28).
 *
 * The static initializer __sti__all_in_one_be_cpp calls it.
 */
cBEBoltDB::cBEBoltDB()
{
    mpBoltsFile = 0;
    mpCharBolts = 0;
    mpCharRules = 0;
    mpCharPairs = 0;
    mpCharGroups = 0;
    mpStringPool = 0;
    mpChildBoltsData = 0;
    mTotalNumCharBolts = 0;
    mTotalNumCharRules = 0;
    mTotalNumCharPairs = 0;
    mTotalNumCharGroups = 0;
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", _$_9cBEBoltDB);
#ifdef SKIP_ASM
/**
 * Destroys a bolt database: frees its data (freeData).
 *
 * The static initializer __sti__all_in_one_be_cpp calls it.
 */
cBEBoltDB::~cBEBoltDB()
{
    freeData();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("be/bedbbolt", load__9cBEBoltDB);
#ifdef SKIP_ASM
/**
 * Loads the bolt database unless it is already loaded (+0x10 set), then rebuilds its group indexes.
 *
 * Frees any old data (cBEBoltDB::freeData), loads the bolts file (cBEBoltDB::loadFile) and runs cBEBoltDB::indexCharBolts, cBEBoltDB::indexRules,
 * cBEBoltDB::indexPairs and cBEBoltDB::indexGroups. When definitions were already present (+0x4 non-null before), it then copies flag
 * 0x4 into flag 0x10 of every bolt entry of profiles 0-2, characters 0-9, as cBEBoltInterface::restoreVisibleFlags does. cBELibrary::loadData
 * and cBEBoltInterface::loadBoltDB call it.
 *
 * @return no meaningful value; the body sets none
 */
void* cBEBoltDB::load()
{
    if (mpCharGroups == 0) {
        int none = mpCharBolts == 0;
        freeData();
        loadFile();
        indexCharBolts();
        indexRules();
        indexPairs();
        indexGroups();
        if (!none) {
            int profileIndex;
            int characterId;
            for (profileIndex = 0; profileIndex < 3; profileIndex++) {
                for (characterId = 0; characterId < 10; characterId++) {
                    cBECharProfileDB* charRecord = &cBELibrary::profileLib[profileIndex][characterId];
                    int count = charRecord->mNumBolts;
                    sBEFlagEntry* flagEntry = (sBEFlagEntry*)(&charRecord->mBolts[0]);
                    int i;
                    for (i = 0; i < count; i++, flagEntry++) {
                        if (flagEntry->flags & 4) {
                            flagEntry->flags |= 0x10;
                        } else {
                            flagEntry->flags &= ~0x10;
                        }
                    }
                }
            }
        }
    }
#ifdef HOST
    return 0; // retail returns no value here ($v0 holds a loop compare)
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", func_0014C7A0);
#ifdef SKIP_ASM
// A bolt definition's flags word (tBEBoltDef::flags) as bitfields.
struct tBEBoltFlagBits {
    int low : 7;
    int kept : 1;       // bit 7: kept by the cut (cBEBoltDB::func_0014C7A0)
    int high : 24;
};

// The flag bits func_0014C7A0 tests: bit 7 (kept), and the item kinds whose definition keeps its name.
enum {
    kBoltDef_Kept = 0x80,
    kBoltDef_Kind100 = 0x100,
    kBoltDef_Kind200 = 0x200,
    kBoltDef_Kind400 = 0x400,
    kBoltDef_Kind800 = 0x800
};

static inline int hasFlag_14C7A0(tBEBoltDef* def, int bit)
{
    return def->flags & bit;
}

static inline int isKept_14C7A0(tBEBoltDef* def)
{
    return ((tBEBoltFlagBits*)&def->flags)->kept;
}

static inline void setKept_14C7A0(tBEBoltDef* def)
{
    ((tBEBoltFlagBits*)&def->flags)->kept = 1;
}

static inline void clearKept_14C7A0(tBEBoltDef* def)
{
    ((tBEBoltFlagBits*)&def->flags)->kept = 0;
}

// Adds to total the bytes of the definition's file names (the LOD part names, the model file and the model part file).
#define ADD_STRING_BYTES(def, total)                              \
    {                                                             \
        int lod;                                                  \
        for (lod = 0; lod < 4; lod++) {                           \
            if ((def)->lodPartNames[lod]) {                       \
                total += strlen((def)->lodPartNames[lod]) + 1;    \
            }                                                     \
        }                                                         \
        if ((def)->modelFileName) {                               \
            total += strlen((def)->modelFileName) + 1;            \
        }                                                         \
        if ((def)->modelPartFile) {                               \
            total += strlen((def)->modelPartFile) + 1;            \
        }                                                         \
    }

/**
 * Cuts the bolt database down to the bolts the game needs.
 *
 * Keeps the bolts players 0 and 1's characters show (or don't own yet, for the kinds with a name), every bolt of a
 * cheat character, and the bolts the computers' characters show in profile 2. Copies the kept definitions, the pairs
 * and the strings into one new block ("Game Bolts") and frees the old data; the group tables are then stale, and
 * refreshVisibleBolts rebuilds them.
 */
void cBEBoltDB::func_0014C7A0()
{
    int strBytes = 0;
    int numKept = 0;
    cBENewPlayerInterface* players = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    int numPairs = mTotalNumCharPairs;
    int i;
    int cheatId;
    int numOut;
    int j;
    int id;
    for (i = 0; i < mTotalNumCharBolts; i++) {
        clearKept_14C7A0(&mpCharBolts[i]);
    }
    for (int player = 0; player < 2; player++) {
        int id = players->getPlayerCheatCharID(player);
        if (!(id >= 10 && id < kCHEATCHAR_NUM)) {
            id = players->getPlayerCharID(player);
        }
        if (id >= 0 && id < 10) {
            tBEBoltDef* def = getCharBolts1(id);
            int n = getNumCharBolts(id);
            cBECharProfileDB* charRecord = &cBELibrary::profileLib[player][id];
            int j;
            for (j = 0; j < n; j++, def++) {
                if (hasFlag_14C7A0(def, kBoltDef_Kept)) {
                    continue;
                }
                tBEProfileBolt* bolt = getEntry_14AFB0(charRecord, def->id);
                if (hasFlag_14C7A0(def, kBoltDef_Kind100) || hasFlag_14C7A0(def, kBoltDef_Kind200)
                    || hasFlag_14C7A0(def, kBoltDef_Kind400) || hasFlag_14C7A0(def, kBoltDef_Kind800)) {
                    if (!(bolt->flags & 0x10)) {
                        if (bolt->flags & 2) {
                            continue;
                        }
                    }
                    if (def->name) {
                        strBytes += strlen(def->name) + 1;
                    }
                    ADD_STRING_BYTES(def, strBytes);
                    numKept++;
                    setKept_14C7A0(def);
                } else if (bolt->flags & 0x10) {
                    ADD_STRING_BYTES(def, strBytes);
                    numKept++;
                    setKept_14C7A0(def);
                }
            }
        } else if (id >= 10 && id < kCHEATCHAR_NUM) {
            tBEBoltDef* def = getCharBolts1(id);
            int n = getNumCharBolts(id);
            int j;
            for (j = 0; j < n; j++, def++) {
                if (isKept_14C7A0(def)) {
                    continue;
                }
                ADD_STRING_BYTES(def, strBytes);
                numKept++;
                setKept_14C7A0(def);
            }
        }
    }
#ifdef HOST
    // PC (round N9; pc_hook.h bolt_db_keep, docs/online/SESSION.md section 24): the humans of an online race past
    // players 0 and 1 keep their shown bolts as the players do (a record: its profile, 0 or 1, and its character);
    // without it such a rider wears a fragment of its look. A definition already kept is not counted twice.
    int records[12];
    int numRecords = 0;
    PC_HOOK(bolt_db_keep, records, 12, &numRecords);
    for (int r = 0; r < numRecords && r < 12; r++) {
        int profile = records[r] >> 8;
        int character = records[r] & 0xff;
        if (profile < 0 || profile > 1 || character >= 10) {
            continue;
        }
        tBEBoltDef* def = getCharBolts1(character);
        int n = getNumCharBolts(character);
        cBECharProfileDB* charRecord = &cBELibrary::profileLib[profile][character];
        for (int b = 0; b < n; b++, def++) {
            tBEProfileBolt* bolt = isKept_14C7A0(def) ? 0 : getEntry_14AFB0(charRecord, def->id);
            if (!bolt || !(bolt->flags & 0x10)) {
                continue;
            }
            if ((hasFlag_14C7A0(def, kBoltDef_Kind100) || hasFlag_14C7A0(def, kBoltDef_Kind200)
                 || hasFlag_14C7A0(def, kBoltDef_Kind400) || hasFlag_14C7A0(def, kBoltDef_Kind800)) && def->name) {
                strBytes += strlen(def->name) + 1;  // the copy below keeps the names of these kinds
            }
            ADD_STRING_BYTES(def, strBytes);
            numKept++;
            setKept_14C7A0(def);
        }
    }
#endif /* HOST */
    for (id = 0; id < 10; id++) {
        cBECharProfileDB* charRecord = (cBECharProfileDB*)&D_004BA348 + id;
        tBEBoltDef* def = getCharBolts1(id);
        int n = getNumCharBolts(id);
        int j;
        for (j = 0; j < n; j++, def++) {
            if (isKept_14C7A0(def)) {
                continue;
            }
            if (!(getEntry_14AFB0(charRecord, def->id)->flags & 0x10)) {
                continue;
            }
            ADD_STRING_BYTES(def, strBytes);
            numKept++;
            setKept_14C7A0(def);
        }
    }
    for (cheatId = 10; cheatId < kCHEATCHAR_NUM; cheatId++) {
        tBEBoltDef* def = getCharBolts1(cheatId);
        int n = getNumCharBolts(cheatId);
        int j;
        for (j = 0; j < n; j++, def++) {
            if (isKept_14C7A0(def)) {
                continue;
            }
            ADD_STRING_BYTES(def, strBytes);
            numKept++;
            setKept_14C7A0(def);
        }
    }
    // One block: the kept definitions, the pairs, the strings.
    tBEBoltDef* out = (tBEBoltDef*)new ("Game Bolts", 0, 0)
        char[numKept * sizeof(tBEBoltDef) + strBytes + numPairs * sizeof(tBEBoltPair)];
    char* pairs = (char*)(out + numKept);
    char* strings = pairs + numPairs * sizeof(tBEBoltPair);
    char* buf = strings;
    numOut = 0;
    tBEBoltDef* def = mpCharBolts;
    for (j = 0; j < mTotalNumCharBolts; j++, def++) {
        if (!isKept_14C7A0(def)) {
            continue;
        }
        out[numOut] = *def;
        clearKept_14C7A0(&out[numOut]);
        if (hasFlag_14C7A0(def, kBoltDef_Kind100) || hasFlag_14C7A0(def, kBoltDef_Kind200)
            || hasFlag_14C7A0(def, kBoltDef_Kind400) || hasFlag_14C7A0(def, kBoltDef_Kind800)) {
            if (def->name) {
                strcpy(buf, def->name);
                out[numOut].name = buf;
                buf += strlen(def->name) + 1;
            }
        } else {
            out[numOut].name = 0;
        }
        int lod;
        for (lod = 0; lod < 4; lod++) {
            if (def->lodPartNames[lod]) {
                strcpy(buf, def->lodPartNames[lod]);
                out[numOut].lodPartNames[lod] = buf;
                buf += strlen(def->lodPartNames[lod]) + 1;
            }
        }
        if (def->modelFileName) {
            strcpy(buf, def->modelFileName);
            out[numOut].modelFileName = buf;
            buf += strlen(def->modelFileName) + 1;
        }
        if (def->modelPartFile) {
            strcpy(buf, def->modelPartFile);
            out[numOut].modelPartFile = buf;
            buf += strlen(def->modelPartFile) + 1;
        }
        out[numOut].pictureName = 0;
        numOut++;
    }
    if (numPairs > 0) {
        MEM_copy(pairs, mpCharPairs, mTotalNumCharPairs * sizeof(tBEBoltPair));
    }
    freeData();
    mpBoltsFile = (char*)out;
    mpCharBolts = out;
    mTotalNumCharBolts = numKept;
    mpStringPool = strings;
    mpCharPairs = (tBEBoltPair*)pairs;
    mTotalNumCharPairs = numPairs;
}
#undef ADD_STRING_BYTES
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("be/bedbbolt", refreshVisibleBolts__9cBEBoltDB);
#ifdef SKIP_ASM
extern "C" tBEBoltPair* getCharPairs__9cBEBoltDBi(cBEBoltDB* self, int i);


/**
 * Re-derives the equipped flags of every character's bolts and rebuilds the bolt database's indexes.
 *
 * For profiles 0-2 and characters 0-9: sets flag 0x10 on every bolt entry that has flag 0x4; for each of the
 * character's 8-byte records at +0xC (cBEBoltDB::getCharPairs, count cBEBoltDB::getNumCharPairs), when the bolt in its first short (+0x4) has
 * flag 0x4, sets 0x10 on the bolt in its second (+0x6) unless that is -1; then sets 0x10 on bolt 4. Finally calls
 * func_0014C7A0 and the four group builders (cBEBoltDB::indexCharBolts, cBEBoltDB::indexRules, cBEBoltDB::indexPairs, cBEBoltDB::indexGroups). The game
 * loader calls it through cBEBoltInterface::refreshVisibleBolts.
 */
void cBEBoltDB::refreshVisibleBolts()
{
    int profileIndex;
    int characterId;
    for (profileIndex = 0; profileIndex < 3; profileIndex++) {
        for (characterId = 0; characterId < 10; characterId++) {
            tBEBoltPair* req = getCharPairs(characterId);
            int n = getNumCharPairs(characterId);
            cBECharProfileDB* charRecord = &cBELibrary::profileLib[profileIndex][characterId];
            int i;
            int count = charRecord->mNumBolts;
            tBEProfileBolt* flagEntry = charRecord->mBolts;
            for (i = 0; i < count; i++, flagEntry++) {
                if (flagEntry->flags & 4)
                    flagEntry->flags |= 0x10;
            }
            for (i = 0; i < n; i++, req++) {
                flagEntry = getEntry_14AFB0(charRecord, req->bolts[0]);
                if (flagEntry->flags & 4) {
                    if (req->bolts[1] >= 0)
                        getEntry_14AFB0(charRecord, req->bolts[1])->flags |= 0x10;
                }
            }
            flagEntry = getEntry_14AFB0(charRecord, 4);
            flagEntry->flags |= 0x10;
        }
    }
    func_0014C7A0();
    indexCharBolts();
    indexRules();
    indexPairs();
    indexGroups();
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", freeData__9cBEBoltDB);
#ifdef SKIP_ASM
/**
 * Frees the bolt database's data and clears its tables.
 *
 * Frees the file block (+0x0) and the child table block (+0x18) with cMemMan_free, zeroes the pointers and counts at
 * +0x4 to +0x28 and the eleven 30-word tables from +0x2C.
 */
void cBEBoltDB::freeData()
{
    if (mpBoltsFile)
        cMemMan_free(mpBoltsFile);
    mpBoltsFile = 0;
    mpCharBolts = 0;
    mpCharRules = 0;
    mpCharPairs = 0;
    mpCharGroups = 0;
    mpStringPool = 0;
    mTotalNumCharBolts = 0;
    mTotalNumCharRules = 0;
    mTotalNumCharPairs = 0;
    mTotalNumCharGroups = 0;
    MEM_fill(mNumCharBolts, 0, sizeof(mNumCharBolts));
    MEM_fill(mCharBoltsStart, 0, sizeof(mCharBoltsStart));
    MEM_fill(mpNumChildBolts, 0, sizeof(mpNumChildBolts));
    MEM_fill(mpFirstChildBolt, 0, sizeof(mpFirstChildBolt));
    MEM_fill(mNumCharRules, 0, sizeof(mNumCharRules));
    MEM_fill(mCharRulesStart, 0, sizeof(mCharRulesStart));
    MEM_fill(mNumCharPairs, 0, sizeof(mNumCharPairs));
    MEM_fill(mCharPairsStart, 0, sizeof(mCharPairsStart));
    MEM_fill(mNumCharGroups, 0, sizeof(mNumCharGroups));
    MEM_fill(mCharGroupsStart, 0, sizeof(mCharGroupsStart));
    MEM_fill(mpBoltIndex, 0, sizeof(mpBoltIndex));
    if (mpChildBoltsData)
        cMemMan_free(mpChildBoltsData);
    mpChildBoltsData = 0;
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", getBoltDefIndex__9cBEBoltDBP10tBEBoltDef);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Returns the index of a bolt definition in the bolt database.
 *
 * A pointer into the definition table gives its index directly. Otherwise searches the definition's group (byte +0x0)
 * for one with the same id (+0x4), byte +0x1 and words +0x28, +0x18 and +0x2C. Nothing calls it.
 *
 * @param item  the bolt definition (0x38 bytes)
 * @return the index, or -1 when not found
 */
int cBEBoltDB::getBoltDefIndex(tBEBoltDef* item)
{
    tBEBoltDef* items = mpCharBolts;
    int idx = item - items;
    if (idx < 0 || idx >= mTotalNumCharBolts) {
        int start = mCharBoltsStart[item->charID];
        int end = start + mNumCharBolts[item->charID];
        int i = start;
        if (i < end) {
            tBEBoltDef* candidate = &items[start];
            do {
                if (candidate->id == item->id && candidate->variant == item->variant &&
                    candidate->modelPartFile == item->modelPartFile &&
                    candidate->lodPartNames[0] == item->lodPartNames[0] &&
                    candidate->modelFileName == item->modelFileName) {
                    idx = i;
                    goto done;
                }
                i++;
                candidate++;
            } while (i < end);
        }
        idx = -1;
    }
done:
    return idx;
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", findBoltIndex__9cBEBoltDBii);
#ifdef SKIP_ASM
/**
 * Returns the index of the bolt definition with id @p key in group @p groupId.
 *
 * Uses the group's id-to-index table (+0x4DC, built by cBEBoltDB::buildChildTables) when it exists, else searches the group (+0x2C
 * count, +0xA4 first) for a matching id (+0x4).
 *
 * @param groupId  the group (a character ID)
 * @param key  the bolt id
 * @return the index, or -1 when the search finds none
 */
int cBEBoltDB::findBoltIndex(int groupId, int key)
{
    short* lookup = mpBoltIndex[groupId];
    if (lookup == 0) {
        int i = mCharBoltsStart[groupId];
        int end = i + mNumCharBolts[groupId];
        tBEBoltDef* boltDef = &mpCharBolts[i];
        for (; i < end; i++, boltDef++) {
            if (boltDef->id == key) {
                return i;
            }
        }
        return -1;
    }
    return lookup[key];
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", countChildBolts__9cBEBoltDBii);
#ifdef SKIP_ASM
/**
 * Returns how many bolt definitions in group @p groupId have bolt @p key as their parent (short +0x6).
 *
 * Uses the group's child count table (+0x11C) when it exists, else counts in the group, stopping at the first larger
 * parent id (the definitions are sorted by parent).
 *
 * @param groupId  the group (a character ID)
 * @param key  the parent bolt id
 * @return the number of children
 */
int cBEBoltDB::countChildBolts(int groupId, int key)
{
    short* lookup = mpNumChildBolts[groupId];
    if (lookup == 0) {
        int n = 0;
        int i = mCharBoltsStart[groupId];
        int end = i + mNumCharBolts[groupId];
        tBEBoltDef* boltDef = &mpCharBolts[i];
        for (; i < end; boltDef++, i++) {
            if (boltDef->parentId == key) {
                n++;
            } else if (boltDef->parentId > key) {
                break;
            }
        }
        return n;
    }
    return lookup[key];
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", getFirstChildBolt__9cBEBoltDBii);
#ifdef SKIP_ASM
/**
 * Returns the first bolt definition in group @p groupId whose parent (short +0x6) is @p key.
 *
 * For @p key kNoBoltID (-1), or without the group's first-child table (+0x194), searches the group. Otherwise returns
 * null when the child count (+0x11C) is 0 or less, else the definition the first-child table names.
 *
 * @param groupId  the group (a character ID)
 * @param key  the parent bolt id, or kNoBoltID
 * @return the definition, or null
 */
tBEBoltDef* cBEBoltDB::getFirstChildBolt(int groupId, int key)
{
    short* lookup;
    if (key == kNoBoltID || (lookup = mpFirstChildBolt[groupId]) == 0) {
        int i = mCharBoltsStart[groupId];
        int end = i + mNumCharBolts[groupId];
        tBEBoltDef* boltDef = &mpCharBolts[i];
        for (; i < end; i++, boltDef++) {
            if (boltDef->parentId == key) {
                return boltDef;
            }
        }
        return 0;
    }
    if (mpNumChildBolts[groupId][key] <= 0) {
        return 0;
    }
    return &mpCharBolts[lookup[key]];
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", collectChildBolts__9cBEBoltDBiiPP10tBEBoltDefii);
#ifdef SKIP_ASM
/**
 * Collects the bolt definitions under bolt @p key in group @p groupId into @p out and returns how many.
 *
 * Takes every definition whose parent (short +0x6) is @p key and, while @p depth is not 0, recurses into its children
 * (by its id, +0x4) with depth - 1; a definition with flag 0x20 (+0x34) is only descended into when @p all is set. Uses
 * the child tables (cBEBoltDB::getFirstChildBolt, +0x11C) when present and @p key is not kNoBoltID, else searches the group, stopping
 * at a larger parent id. beintecon passes depth -1 (no limit) and all 1.
 *
 * @param groupId  the group (a character ID)
 * @param key  the parent bolt id, or kNoBoltID for the top level
 * @param out  receives the definition pointers
 * @param depth  levels to descend; negative for no limit
 * @param all  non-zero to descend into flag-0x20 definitions too
 * @return the number of pointers written
 */
int cBEBoltDB::collectChildBolts(int groupId, int key, tBEBoltDef** out, int depth, int all)
{
    int count = 0;
    if (key == kNoBoltID || mpNumChildBolts[groupId] == 0) {
        int i = mCharBoltsStart[groupId];
        int end = i + mNumCharBolts[groupId];
        tBEBoltDef* boltDef = &mpCharBolts[i];
        for (; i < end; i++, boltDef++) {
            if (boltDef->parentId == key) {
                *out++ = boltDef;
                count++;
                if (depth != 0) {
                    if (!(boltDef->flags & 0x20) || all) {
                        int childCount = collectChildBolts(groupId, boltDef->id, out, depth - 1, all);
                        count += childCount;
                        out += childCount;
                    }
                }
            } else if (key < boltDef->parentId) {
                return count;
            }
        }
    } else {
        tBEBoltDef* boltDef = getFirstChildBolt(groupId, key);
        int n = mpNumChildBolts[groupId][key];
        for (int j = 0; j < n; j++, boltDef++) {
            *out++ = boltDef;
            count++;
            if (depth != 0) {
                if (!(boltDef->flags & 0x20) || all) {
                    int childCount = collectChildBolts(groupId, boltDef->id, out, depth - 1, all);
                    count += childCount;
                    out += childCount;
                }
            }
        }
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", collectCategoryBolts__9cBEBoltDBiiPP10tBEBoltDefii);
#ifdef SKIP_ASM
/**
 * Collects the bolt definitions under @p key in group @p groupId by the short at +0x8 into @p out and returns how many.
 *
 * Takes every definition of the group whose short +0x8 equals @p key and, while @p depth is not 0, recurses with its id
 * (+0x4) and depth - 1; one with flag 0x20 (+0x34) is only descended into when @p all is set. Unlike cBEBoltDB::collectChildBolts it
 * always scans the whole group. The equip screen lists a category's items with it (depth -1).
 *
 * @param groupId  the group (a character ID)
 * @param key  the category id to list
 * @param out  receives the definition pointers
 * @param depth  levels to descend; negative for no limit
 * @param all  non-zero to descend into flag-0x20 definitions too
 * @return the number of pointers written
 */
int cBEBoltDB::collectCategoryBolts(int groupId, int key, tBEBoltDef** out, int depth, int all)
{
    int n = 0;
    int i = mCharBoltsStart[groupId];
    int end = i + mNumCharBolts[groupId];
    tBEBoltDef* node = &mpCharBolts[i];
    for (; i < end; i++, node++) {
        if (node->categoryId == key) {
            *out++ = node;
            n++;
            if (depth != 0 && (!(node->flags & 0x20) || all)) {
                int k = collectCategoryBolts(groupId, node->id, out, depth - 1, all);
                n += k;
                out += k;
            }
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", isBoltAncestor__9cBEBoltDBP10tBEBoltDefi);
#ifdef SKIP_ASM
/**
 * Returns whether bolt @p key is an ancestor of a bolt definition by the parent links (short +0x6).
 *
 * Walks up from @p boltDef: its parent is found with cBEBoltDB::findBoltIndex in the definition's group (byte +0x0); the walk stops at
 * parent kNoBoltID or a missing definition. The cheat codes use it to find the items under kBolt_boardGroup.
 *
 * @param boltDef  the bolt definition to start from, or null
 * @param key  the bolt id to look for
 * @return 1 when found, else 0
 */
int cBEBoltDB::isBoltAncestor(tBEBoltDef* boltDef, int key)
{
    if (boltDef == 0)
        return 0;
    if (boltDef->parentId == key)
        return 1;
    if (boltDef->parentId == kNoBoltID)
        return 0;
    int i = findBoltIndex(boltDef->charID, boltDef->parentId);
    tBEBoltDef* parent;
    if (i < 0)
        parent = 0;
    else
        parent = &mpCharBolts[i];
    return isBoltAncestor(parent, key);
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", getNumCharBolts__9cBEBoltDBi);
#ifdef SKIP_ASM
/**
 * Returns how many bolt definitions group @p i has (+0x2C + i * 4 of the bolt database).
 *
 * @param i  the group (a character ID)
 * @return the count
 */
int cBEBoltDB::getNumCharBolts(int i)
{
    return mNumCharBolts[i];
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", getCharBolts__9cBEBoltDBi);
#ifdef SKIP_ASM
/**
 * Returns the first bolt definition of group @p i, or null when the group is empty.
 *
 * The definitions are 0x38 bytes from +0x4; the group's count and first index are at +0x2C and +0xA4.
 *
 * @param i  the group (a character ID)
 * @return the first definition, or null
 */
tBEBoltDef* cBEBoltDB::getCharBolts(int i)
{
    if (mNumCharBolts[i] <= 0) {
        return 0;
    }
    return &mpCharBolts[mCharBoltsStart[i]];
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", getCharBolts1__9cBEBoltDBi);
#ifdef SKIP_ASM
/**
 * Returns the first bolt definition of group @p i, or null when the group is empty (same body as cBEBoltDB::getCharBolts).
 *
 * Nothing calls it.
 *
 * @param i  the group (a character ID)
 * @return the first definition, or null
 */
tBEBoltDef* cBEBoltDB::getCharBolts1(int i)
{
    if (mNumCharBolts[i] <= 0) {
        return 0;
    }
    return &mpCharBolts[mCharBoltsStart[i]];
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", getCharBoltsStart__9cBEBoltDBi);
#ifdef SKIP_ASM
/**
 * Returns the index of group @p groupId's first bolt definition (+0xA4 + groupId * 4 of the bolt database).
 *
 * Nothing calls it.
 *
 * @param groupId  the group (a character ID)
 * @return the index
 */
int cBEBoltDB::getCharBoltsStart(int groupId)
{
    return mCharBoltsStart[groupId];
}
#endif
//100%
INCLUDE_ASM("be/bedbbolt", getNumCharRules__9cBEBoltDBi);
#ifdef SKIP_ASM
/**
 * Returns how many 12-byte records (the table at +0x8) group @p groupId has (+0x20C + groupId * 4 of the bolt
 * database).
 *
 * Nothing calls it.
 *
 * @param groupId  the group (a character ID)
 * @return the count
 */
int cBEBoltDB::getNumCharRules(int groupId)
{
    return mNumCharRules[groupId];
}
#endif
//100%
INCLUDE_ASM("be/bedbbolt", countBoltRules__9cBEBoltDBii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Counts group @p groupId's 12-byte records (the table at +0x8) whose key (short +0x2) is @p key.
 *
 * The records are sorted by key within the group; the count stops at the first larger key. Nothing calls it.
 *
 * @param groupId  the group (a character ID)
 * @param key  the key (a bolt id)
 * @return the number of matching records
 */
int cBEBoltDB::countBoltRules(int groupId, int key)
{
    int n;
    int i;
    if (mNumCharRules[groupId] <= 0) {
        return 0;
    }
    n = 0;
    int end = mCharRulesStart[groupId] + mNumCharRules[groupId];
    for (i = mCharRulesStart[groupId]; i < end; i++) {
        if (mpCharRules[i].boltId == key) {
            n++;
        } else if (key < mpCharRules[i].boltId) {
            break;
        }
    }
    return n;
}
#endif
//100%
INCLUDE_ASM("be/bedbbolt", findBoltRule__9cBEBoltDBii);
#ifdef SKIP_ASM
extern "C" void* findBoltRules__9cBEBoltDBiiPi(void*, int, int, int*);

/**
 * Returns group @p groupId's first 12-byte record with key @p key (cBEBoltDB::findBoltRules, dropping the count).
 *
 * Nothing calls it.
 *
 * @param groupId  the group (a character ID)
 * @param key  the key (a bolt id)
 * @return the record, or null
 */
void* cBEBoltDB::findBoltRule(int groupId, int key)
{
    int count;
    return findBoltRules__9cBEBoltDBiiPi(this, groupId, key, &count);
}
#endif
//100%
INCLUDE_ASM("be/bedbbolt", findBoltRules__9cBEBoltDBiiPi);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Finds the first entry with this key in a sorted bucket; also counts matches.
/**
 * Returns group @p groupId's first 12-byte record (the table at +0x8) whose key (short +0x2) is @p wantKey, and counts
 * the matches.
 *
 * The records are sorted by key within the group (count +0x20C, first +0x284); the scan stops at the first larger key.
 *
 * @param groupId  the group (a character ID)
 * @param wantKey  the key (a bolt id)
 * @param out  receives the number of matching records
 * @return the first matching record, or 0
 */
int cBEBoltDB::findBoltRules(int groupId, int wantKey, int* out)
{
    *out = 0;
    int n = mNumCharRules[groupId];
    if (n <= 0) {
        return 0;
    }
    int start = mCharRulesStart[groupId];
    int end = start + n;
    int i = start;
    tBEBoltRule* found = 0;
    if (i < end) {
        do {
            int off = i * 12;
            tBEBoltRule* entry = (tBEBoltRule*)(off + (int)mpCharRules);
            if (entry->boltId == wantKey) {
                if (found == 0) {
                    found = entry;
                }
                (*out)++;
            } else if (wantKey < entry->boltId) {
                break;
            }
            i++;
        } while (i < end);
    }
    return (int)found;
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", getBoltRules__9cBEBoltDBiiiPi);
#ifdef SKIP_ASM
/**
 * Returns group @p groupId's first 12-byte record with key @p key whose flag byte (+0x1) is set or clear as @p want
 * asks, and counts the run.
 *
 * Scans the group's records (table +0x8, count +0x20C, first +0x284), sorted by key, stopping at a larger key or at the
 * first non-matching flag after a match. The economy code (beintecon) uses it for an item's links.
 *
 * @param groupId  the group (a character ID)
 * @param key  the key (a bolt id)
 * @param want  1 for records with the flag set, 0 for clear
 * @param out  receives the number of matching records
 * @return the first matching record, or null
 */
tBEBoltRule* cBEBoltDB::getBoltRules(int groupId, int key, int want, int* out)
{
    tBEBoltRule* result;
    int i;
    *out = 0;
    if (mNumCharRules[groupId] <= 0) {
        return 0;
    }
    result = 0;
    for (i = mCharRulesStart[groupId]; i < mCharRulesStart[groupId] + mNumCharRules[groupId]; i++) {
        if (mpCharRules[i].boltId == key) {
            if ((mpCharRules[i].on != 0) == want) {
                if (result == 0) {
                    result = &mpCharRules[i];
                }
                (*out)++;
            } else if (result != 0) {
                break;
            }
        } else if (key < mpCharRules[i].boltId) {
            break;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", getNumCharPairs__9cBEBoltDBi);
#ifdef SKIP_ASM
/**
 * Returns how many 8-byte records of the table at +0xC group @p i has (+0x2FC + i * 4 of the bolt database).
 *
 * @param i  the group (a character ID)
 * @return the count
 */
int cBEBoltDB::getNumCharPairs(int i)
{
    return mNumCharPairs[i];
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", getCharPairs__9cBEBoltDBi);
#ifdef SKIP_ASM
/**
 * Returns group @p i's first 8-byte record of the table at +0xC, or null when it has none.
 *
 * cBEBoltDB::refreshVisibleBolts reads the records as (bolt, bolt) pairs at +0x4 and +0x6.
 *
 * @param i  the group (a character ID)
 * @return the first record, or null
 */
tBEBoltPair* cBEBoltDB::getCharPairs(int i)
{
    if (mNumCharPairs[i] > 0) {
        return &mpCharPairs[mCharPairsStart[i]];
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", getNumCharGroups__9cBEBoltDBi);
#ifdef SKIP_ASM
/**
 * Returns how many 8-byte records of the table at +0x10 group @p i has (+0x3EC + i * 4 of the bolt database).
 *
 * @param i  the group (a character ID)
 * @return the count
 */
int cBEBoltDB::getNumCharGroups(int i)
{
    return mNumCharGroups[i];
}
#endif

//100%
INCLUDE_ASM("be/bedbbolt", getCharGroups__9cBEBoltDBi);
#ifdef SKIP_ASM
/**
 * Returns group @p i's first 8-byte record of the table at +0x10, or null when it has none.
 *
 * The economy code (beintecon) reads these records as item groups.
 *
 * @param i  the group (a character ID)
 * @return the first record, or null
 */
tBEBoltGroup* cBEBoltDB::getCharGroups(int i)
{
    if (mNumCharGroups[i] > 0) {
        return &mpCharGroups[mCharGroupsStart[i]];
    }
    return 0;
}
#endif
