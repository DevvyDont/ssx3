#include "common.h"
#include "animation/gameanimmap.h"
#include "animation/adfdatasource.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "libc.h"
#include "animation/rideranimbase.h"
#include "util/cfm_sav.h"

//100%
INCLUDE_ASM("animation/gameanimmap", gameanimcmp);
#ifdef SKIP_ASM
/**
 * qsort comparator that orders animation indices by their key in gameanimcmphack.
 *
 * Returns -1 when gameanimcmphack[*@p lhs] < gameanimcmphack[*@p rhs], else 1 (never 0, so equal keys are not reported as
 * equal).
 *
 * @param lhs  the first animation index (On Tour p0)
 * @param rhs  the second animation index (On Tour p1)
 * @return -1 or 1
 */
extern "C" int gameanimcmp(int* lhs, int* rhs)
{
    return gameanimcmphack[*lhs] < gameanimcmphack[*rhs] ? -1 : 1;
}
#endif

//100%
INCLUDE_ASM("animation/gameanimmap", __12cGameAnimMap);
#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }

/**
 * Constructs the game-animation map and makes it the global cGameAnimMap::TheGameAnimMap; returns the object.
 *
 * The 518-entry member array has an empty constructor, so nothing else is written (cGameAnimMap::initMap fills it).
 * main/ssxapp allocates the 6216-byte object (tag "GameAnimMap").
 */
cGameAnimMap::cGameAnimMap()
{
    new (((void*)this)) tAnimID[518];
    cGameAnimMap::TheGameAnimMap = (cGameAnimMap*)((void*)this);
}
#endif

//100%
INCLUDE_ASM("animation/gameanimmap", _$_12cGameAnimMap);
#ifdef SKIP_ASM
// cGameAnimMap::TheGameAnimMap is declared void* earlier in the unit.

/**
 * Destroys the game-animation map: clears cGameAnimMap::TheGameAnimMap and frees the object if bit 0 of g++'s delete
 * flag is set.
 */
cGameAnimMap::~cGameAnimMap()
{
    cGameAnimMap::TheGameAnimMap = 0;
}
#endif

//100%
INCLUDE_ASM("animation/gameanimmap", initMap__12cGameAnimMap);
#ifdef SKIP_ASM
/**
 * Builds the game-animation hash index and marks every game animation as unmapped.
 *
 * Hashes the 518 names of cGameAnimMap::GameAnimNames ("G_GATEROCK", "G_SIT_CYC", ...) with GetHashValue32() into
 * GameAnimHashes[],
 * sorts GameAnimSort[] by hash with qsort (the comparator gameanimcmp reads the hashes through gameanimcmphack, set
 * only during the sort) and fills the 518-entry GameAnimMap with -1 (memset). cGameAnimMap::lookupGAD
 * (On Tour lookupGAD) binary-searches this index.
 */
void cGameAnimMap::initMap()
{
    for (int i = 0; i < 518; i++)
    {
        int hashValue = GetHashValue32(cGameAnimMap::GameAnimNames[i]);
        GameAnimSort[i] = i;
        GameAnimHashes[i] = hashValue;
    }
    gameanimcmphack = GameAnimHashes;
    qsort(GameAnimSort, 518, 4, (int (*)(const void*, const void*))gameanimcmp);
    gameanimcmphack = 0;
    memset(GameAnimMap, -1, 2072);
}
#endif

//100%
INCLUDE_ASM("animation/gameanimmap", lookupGAD__12cGameAnimMapUi);
#ifdef SKIP_ASM
/**
 * Returns the game-animation index whose name hash is @p hash, or -1 if none.
 *
 * Binary search over the 518 GameAnimHashes in the order (GameAnimSort) that cGameAnimMap::initMap sorted them into.
 *
 * @param hash  the name hash (GetHashValue32 of a cGameAnimMap::GameAnimNames name such as "G_GATEROCK")
 * @return the game-animation index 0-517, or -1
 */
// Binary search for `hash`; returns its entry index, or -1.
int cGameAnimMap::lookupGAD(unsigned int hash)
{
    int lo = 0;
    int hi = 518;
    while (lo < hi)
    {
        int mid = (lo + hi) / 2;
        int idx = GameAnimSort[mid];
        unsigned int entryHash = GameAnimHashes[idx];
        if (hash == entryHash)
        {
            return idx;
        }
        if (hash < entryHash)
        {
            hi = mid;
        }
        else
        {
            lo = mid + 1;
        }
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/gameanimmap", cGameAnimMap_setMap);
#ifdef SKIP_ASM
/**
 * Maps the game animation with name hash @p hash to @p value, if such a game animation exists.
 *
 * Looks the hash up with cGameAnimMap::lookupGAD and stores @p value in the 518-entry GameAnimMap. Unknown hashes are
 * ignored.
 *
 * @param hash  the animation's name hash
 * @param value  the animation id to map it to (bank in the low 8 bits, index in the upper 24), or kAnimIDInvalid
 */
void cGameAnimMap::setMap(unsigned int hash, void* value)
{
    int i = lookupGAD(hash);
    if (i >= 0)
    {
        unsigned int& slot = GameAnimMap[i];
        slot = (unsigned int)value;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/gameanimmap", addSource__12cGameAnimMapiP14cAdfDataSource);
#ifdef SKIP_ASM
static inline void SetKind_00314F30(tAnimID* h, int v) { h->SourceID = v; }
static inline void SetIndex_00314F30(tAnimID* h, int v) { h->AnimID = v; }

// PORT: cGameAnimMap_setMap's value slot receives the tAnimID by value here.
void cGameAnimMap_setMap_handle(cGameAnimMap* self, unsigned int hash, tAnimID value) __asm__("cGameAnimMap_setMap");

/**
 * Maps every animation of an animation bank into the game-animation map.
 *
 * For each animation i of @p list (count: the archive's mNumAnims; the 0x14-byte tAdfAnimHeader entries of Anims)
 * calls cGameAnimMap_setMap with its mHashName and the tAnimID (SourceID @p kind, AnimID i).
 *
 * @param kind  the bank number stored in each id
 * @param list  the animation data source (cAdfDataSource) of the bank
 */
void cGameAnimMap::addSource(int kind, cAdfDataSource* list)
{
    tAnimID handle;
    for (int i = 0; i < list->Archive->mNumAnims; i++)
    {
        SetKind_00314F30(&handle, kind);
        SetIndex_00314F30(&handle, i);
#ifdef HOST
        // -O2 (docs/port/O2.md): this unit defines cGameAnimMap_setMap with a void* value, and the optimiser passes
        // a by-value record to it as the record's address. The host passes the handle's 32 bits, as the PS2's a2.
        setMap(list->Anims[i].mHashName, *(void**)&handle);
#else
        cGameAnimMap_setMap_handle(this, list->Anims[i].mHashName, handle);
#endif /* HOST */
    }
}
#endif

//100%
INCLUDE_ASM("animation/gameanimmap", remSource__12cGameAnimMapP14cAdfDataSource);
#ifdef SKIP_ASM
/**
 * Unmaps every animation of an animation bank: sets each of its name hashes to kAnimIDInvalid (cGameAnimMap_setMap).
 *
 * Same walk as cGameAnimMap::addSource over @p list's animation table; called before the bank is unloaded.
 *
 * @param list  the animation data source (cAdfDataSource) of the bank
 */
void cGameAnimMap::remSource(cAdfDataSource* list)
{
    for (int i = 0; i < list->Archive->mNumAnims; i++)
    {
        this->setMap(list->Anims[i].mHashName, kAnimIDInvalid_animation);
    }
}
#endif


//100%
INCLUDE_ASM("animation/gameanimmap", getAnimName__12cGameAnimMapPv);
#ifdef SKIP_ASM
/**
 * Returns the name of the first game animation mapped to @p value, or str_error when none is.
 *
 * Linear search of the 518-entry GameAnimMap; the name comes from cGameAnimMap::GameAnimNames (e.g. "G_GATEROCK").
 *
 * @param value  the animation id to look for
 * @return the game animation's name, or str_error
 */
char* cGameAnimMap::getAnimName(void* value)
{
    for (int i = 0; i < 518; i++)
    {
        if ((unsigned int)value == GameAnimMap[i])
        {
            return cGameAnimMap::GameAnimNames[i];
        }
    }
    return "--error--";
}
#endif

//100%
INCLUDE_ASM("animation/gameanimmap", testResolve__12cGameAnimMap);
#ifdef SKIP_ASM
/**
 * Does nothing: the animation-map resolve test has an empty body.
 */
void cGameAnimMap::testResolve()
{
}
#endif

//100%
INCLUDE_ASM("animation/gameanimmap", func_003150B8);
#ifdef SKIP_ASM
/**
 * Returns @p self; any further arguments (it is variadic) are spilled to the stack and ignored.
 *
 * Only the register save area of a varargs function remains, so this is probably a compiled-out debug helper. No
 * callers or data references to it were found.
 *
 * @return @p self
 */
extern "C" void* func_003150B8(void* self, ...)
{
    return self;
}
#endif
