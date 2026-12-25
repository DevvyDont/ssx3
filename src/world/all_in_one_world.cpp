#include "common.h"
#include "ai/ai.h"
#include "world/chunkresolve.h"
#include "wscript/wscriptcache.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "ai/rider.h"
#include "visualfx/lensfx.h"
#include "bx/memory.h"
#include "world/ps2chunkresolve.h"
#include "world/wscriptcache.h"

//100%
INCLUDE_ASM("world/all_in_one_world", func_003AD290);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
CFM_SAV_DECLARE(world)
WPR_DECLARE(world)
extern char D_2400[];
extern char D_2270[];
extern char D_22C8[];
static inline void initD(int64_t* p, char* sz)
{
    p[0] = 0;
    p[1] = (int64_t)(((unsigned)sz >> 3) | 0x14000000) << 32;
}
/**
 * Static initialiser of the unit's render data, run with (1, 0xFFFF).
 *
 * Fills 56 four-float constants (cfm_sav_*), zeroes kNullNameField_world and kNullNameField_world_word1, gives the 14
 * two-word records kWPR_* their index 0-13 (in the low byte and in the bits above it) and builds the three
 * shared DMA packets used by cPS2ChunkResolve::patchSubMeshChain and cPS2ChunkResolve::patchInstanceChain:
 * cPS2ChunkResolve::mscal2400Packet, cPS2ChunkResolve::mscal2270Packet and cPS2ChunkResolve::mscal22C8Packet hold a
 * zero doubleword and a VIF MSCAL of the VU1 microprograms D_2400, D_2270 and D_22C8.
 *
 * @param init  1 to construct
 * @param prio  the priority; only DEFAULT_INIT_PRIORITY does anything
 */
void func_003AD290(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY && init) {
        CFM_SAV_CONSTRUCT(world);
        kNullNameField_world_word1 = 0;
        kNullNameField_world = 0;
        WPR_CONSTRUCT(world);
        initD(cPS2ChunkResolve::mscal2400Packet, D_2400);
        initD(cPS2ChunkResolve::mscal2270Packet, D_2270);
        initD(cPS2ChunkResolve::mscal22C8Packet, D_22C8);
    }
}
#endif

//100%
INCLUDE_ASM("world/all_in_one_world", cChunkResolve__cChunkResolve);
#ifdef SKIP_ASM
/**
 * Destroys a chunk-resolve object: restores its vtable and frees it when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cChunkResolve__cChunkResolve(cChunkResolve* self, int flags)
{
    self->cChunkResolve::~cChunkResolve();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("world/all_in_one_world", cChunkResolve_resolveMeshContext__FPv);
#ifdef SKIP_ASM
/**
 * Reports success for a mesh-context record without doing any work: always returns 1.
 *
 * It sits in slot 8 of both cChunkResolve_vtbl and cPS2ChunkResolve_vtbl, between resolveMesh and resolveMaterial, so
 * it is the base chunk resolver's no-op handler for that record kind.
 *
 * @return always 1 (resolved)
 */
int cChunkResolve::resolveMeshContext(tMeshContextRecord*, int)
{
    return 0x1;
}
#endif

//100%
INCLUDE_ASM("world/all_in_one_world", getWScriptScript__C18cWScriptCacheEntryUi);
#ifdef SKIP_ASM
/**
 * Returns the code of one script in a world-script cache entry.
 *
 * When the entry's state (the short at +0x0) is kWSCacheState_Ready, it returns entry @p i of the script table
 * (WScriptScriptHeaders) of the entry's data (mpScriptHeader); otherwise it returns 0. Unlike the other getters it does
 * not check the data pointer for null. cWorld_getWScriptScript calls it with the high 24 bits of a script resource id.
 *
 * @param i  index of the script within the section
 * @return the script's code pointer, or 0 when the entry is not loaded
 */
int cWScriptCacheEntry::getWScriptScript(unsigned int i) const
{
    if (*(short*)this == kWSCacheState_Ready) {
        tScriptFileHeader* data = mpScriptHeader;
        return data->WScriptScriptHeaders[i].ScriptCode;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("world/all_in_one_world", getNumGlobalScripts__C18cWScriptCacheEntry);
#ifdef SKIP_ASM
/**
 * Returns how many global scripts a loaded world-script cache entry has.
 *
 * @return the count at +0x10 of the entry's data (+0x8) when the entry's state (mState) is kWSCacheState_Ready and it
 *         has data, else 0
 */
int cWScriptCacheEntry::getNumGlobalScripts() const
{
    if (*(short*)this == kWSCacheState_Ready) {
        tScriptFileHeader* data = mpScriptHeader;
        if (((void*)data) != 0) {
            return data->NumGlobalScriptData;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("world/all_in_one_world", getGlobalScripts__C18cWScriptCacheEntry);
#ifdef SKIP_ASM
/**
 * Returns the global-script records of a loaded world-script cache entry.
 *
 * @return the pointer at +0x14 of the entry's data (+0x8) when the entry's state (mState) is kWSCacheState_Ready and
 *         it has data, else 0
 */
int cWScriptCacheEntry::getGlobalScripts() const
{
    if (*(short*)this == kWSCacheState_Ready) {
        tScriptFileHeader* data = mpScriptHeader;
        if (((void*)data) != 0) {
            return data->GlobalScriptDataOff;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("world/all_in_one_world", getNumProcessScripts__C18cWScriptCacheEntry);
#ifdef SKIP_ASM
/**
 * Returns how many process scripts a loaded world script section has.
 *
 * @return the count at +0x28 of the entry's data when the entry is kWSCacheState_Ready and has data, else 0
 */
int cWScriptCacheEntry::getNumProcessScripts() const
{
    if (*(short*)this == kWSCacheState_Ready) {
        tScriptFileHeader* data = mpScriptHeader;
        if (((void*)data) != 0) {
            return data->NumProcessScriptData;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("world/all_in_one_world", getProcessScripts__C18cWScriptCacheEntry);
#ifdef SKIP_ASM
/**
 * Returns the process-script table of a loaded world script section.
 *
 * @return the pointer at +0x2C of the entry's data when the entry is kWSCacheState_Ready and has data, else 0
 */
int cWScriptCacheEntry::getProcessScripts() const
{
    if (*(short*)this == kWSCacheState_Ready) {
        tScriptFileHeader* data = mpScriptHeader;
        if (((void*)data) != 0) {
            return data->ProcessScriptDataOff;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("world/all_in_one_world", getNumMissionScripts__C18cWScriptCacheEntry);
#ifdef SKIP_ASM
/**
 * Returns how many mission scripts a loaded world-script cache entry has.
 *
 * @return the count at +0x20 of the entry's data (+0x8) when the entry's state (mState) is kWSCacheState_Ready and it
 *         has data, else 0
 */
int cWScriptCacheEntry::getNumMissionScripts() const
{
    if (*(short*)this == kWSCacheState_Ready) {
        tScriptFileHeader* data = mpScriptHeader;
        if (((void*)data) != 0) {
            return data->NumMissionScriptData;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("world/all_in_one_world", getMissionScripts__C18cWScriptCacheEntry);
#ifdef SKIP_ASM
/**
 * Returns the mission-script records of a loaded world-script cache entry.
 *
 * @return the pointer at +0x24 of the entry's data (+0x8) when the entry's state (mState) is kWSCacheState_Ready and
 *         it has data, else 0
 */
int cWScriptCacheEntry::getMissionScripts() const
{
    if (*(short*)this == kWSCacheState_Ready) {
        tScriptFileHeader* data = mpScriptHeader;
        if (((void*)data) != 0) {
            return data->MissionScriptDataOff;
        }
    }
    return 0;
}
#endif


//99.38%
INCLUDE_ASM("world/all_in_one_world", func_003ADDA0__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static initializers: calls func_003AD290(1, 0xFFFF).
 *
 * func_003AD290 is the unit's static init/destroy routine (it fills the shared colour constants); the arguments select
 * the construct pass at the default priority 0xFFFF. The declared parameter is not used.
 */
void func_003ADDA0(void* self)
{
    func_003AD290(1, 0xffff);
}
#endif
