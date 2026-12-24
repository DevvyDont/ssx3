#include "common.h"
#include "path/trackpath.h"
#include "path/aipath.h"
#include "path/basepath.h"
#include "path/pathsys.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "util/cfm_sav.h"
#include "be/beintmission.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }
#endif

//100%
INCLUDE_ASM("path/all_in_one_path", func_0026BAE8);
#ifdef SKIP_ASM
// A 16-byte-aligned three-float vector global.
struct sV3_BAE8 {
    float x, y, z;
    sV3_BAE8(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
    void* operator new(unsigned int, void* p) { return p; }
} __attribute__((aligned(16)));

// Three packed three-float vectors (D_004D3378).
struct sV3x3_BAE8 {
    float v[9];
    void* operator new(unsigned int, void* p) { return p; }
};

struct sSlot_BAE8 {
    unsigned a : 8;
    unsigned b : 24;
    int c;
    sSlot_BAE8(int n) { a = n; b = n; }
    void* operator new(unsigned int, void* p) { return p; }
};

CFM_SAV_DECLARE(path)
extern sV3_BAE8 D_004D3338;
extern sV3_BAE8 D_004D3348;
extern sV3_BAE8 D_004D3358;
extern sV3_BAE8 D_004D3368;
extern sV3x3_BAE8 D_004D3378;
extern sSlot_BAE8 kAnimIDInvalid_path;

// Static initialisation of the unit's colour globals (g++ __static_initialization_and_destruction_0).
/**
 * Builds pathsys.cpp's static constants (this unit's g++ static initialisation routine).
 *
 * Acts only when @p initialize is nonzero and @p priority is 0xFFFF; there is no destruction branch. Fills the 56
 * four-float constants cfm_sav_*, the three-float vectors D_004D3338 (1, 0, 0.5), D_004D3348 (0.5, 0, 0),
 * D_004D3358 (0, 0.5, 1) and D_004D3368 (0, 0, 0.5), the nine floats D_004D3378 (1, 1, 1, 0.5, 0.5, 0.5, 0.8, 0.3,
 * 0.8), and gives the key kAnimIDInvalid_path -1 in both its fields. func_0026C438 runs it with (1, 0xFFFF).
 *
 * @param initialize  nonzero to build the constants
 * @param priority  initialisation priority; nothing happens unless it is DEFAULT_INIT_PRIORITY
 */
extern "C" void func_0026BAE8(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(path);
        new (&D_004D3338) sV3_BAE8(1.0f, 0.0f, 0.5f);
        new (&D_004D3348) sV3_BAE8(0.5f, 0.0f, 0.0f);
        new (&D_004D3358) sV3_BAE8(0.0f, 0.5f, 1.0f);
        new (&D_004D3368) sV3_BAE8(0.0f, 0.0f, 0.5f);
        D_004D3378.v[0] = 1.0f;
        D_004D3378.v[1] = 1.0f;
        D_004D3378.v[2] = 1.0f;
        D_004D3378.v[3] = 0.5f;
        D_004D3378.v[4] = 0.5f;
        D_004D3378.v[5] = 0.5f;
        D_004D3378.v[6] = 0.8f;
        D_004D3378.v[7] = 0.3f;
        D_004D3378.v[8] = 0.8f;
        new (&kAnimIDInvalid_path) sSlot_BAE8(-1);
    }
}
#endif

//100%
INCLUDE_ASM("path/all_in_one_path", cPath_getStart);
#ifdef SKIP_ASM
/**
 * Returns a path's start point as a four-float vector: the three floats at +0xC of @p src with w = 1.
 *
 * Writes the result to @p dst (a struct return).
 *
 * @param dst  where the vector is written
 * @param src  the path
 * @return @p dst
 */
extern "C" t4Vector* cPath_getStart(t4Vector* dst, cPath* src)
{
    dst->x = src->Start[0];
    dst->y = src->Start[1];
    dst->z = src->Start[2];
    dst->w = 1.0f;
    return dst;
}
#endif
//100%
INCLUDE_ASM("path/all_in_one_path", cPath_getAllEvents);
#ifdef SKIP_ASM
/**
 * Returns a path's event array (+0x4, On Tour Events).
 *
 * @return the 16-byte event nodes
 */
tPathEventNode* cPath::getAllEvents()
{
    return Events;
}
#endif
//100%
INCLUDE_ASM("path/all_in_one_path", cPath_getNumEvents);
#ifdef SKIP_ASM
/**
 * Returns a path's event count (+0x0, On Tour NumEvents).
 *
 * @return the number of events
 */
int cPath::getNumEvents() const
{
    return NumEvents;
}
#endif

//100%
INCLUDE_ASM("path/all_in_one_path", func_0026C410__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty out-of-line inline method).
 */
void func_0026C410(void* self)
{
}
#endif

//100%
INCLUDE_ASM("path/all_in_one_path", func_0026C418__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty out-of-line inline method).
 */
void func_0026C418(void* self)
{
}
#endif


//100%
INCLUDE_ASM("path/all_in_one_path", cAIPath_getPathAttributes);
#ifdef SKIP_ASM
/**
 * Returns an AI path's attribute word (+0x38, On Tour PathAttributes).
 *
 * @return the attributes
 */
int cAIPath::getPathAttributes() const
{
    return (PathAttributes);
}
#endif
//100%
INCLUDE_ASM("path/all_in_one_path", cAIPath_getIsResetPath);
#ifdef SKIP_ASM
/**
 * Returns an AI path's reset-path flag (+0x3C, On Tour IsResetPath).
 *
 * @return nonzero for a reset path
 */
int cAIPath::getIsResetPath() const
{
    return (IsResetPath);
}
#endif
//100%
INCLUDE_ASM("path/all_in_one_path", cTrackPath_getBaseDistanceLeft);
#ifdef SKIP_ASM
/**
 * Returns a track path's base distance left (+0x38, On Tour BaseDistanceLeft), the float cTrackPath_populateData reads.
 *
 * @return the distance
 */
float cTrackPath::getBaseDistanceLeft() const
{
    return (BaseDistanceLeft);
}
#endif

//99.38%
INCLUDE_ASM("path/all_in_one_path", func_0026C438__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static constructors: calls func_0026BAE8 with (1, 0xFFFF).
 *
 * Listed in the global constructor table (word at 0x0043CE7C).
 */
void func_0026C438(void* self)
{
    func_0026BAE8(1, 0xffff);
}
#endif
