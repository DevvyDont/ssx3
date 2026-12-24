#include "common.h"
#include "util/objectinterface.h"
#include "render/ps2graphicsman.h"
#include "ui/uithing.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "visualfx/avalanche.h"
#include "bx/memnew.h"

//100%
INCLUDE_ASM("util/ssxstatsman", SSXStatsMan);
#ifdef SKIP_ASM
/**
 * Returns the stats manager, gSSXStatsMan (set by cSSXStatsMan_cSSXStatsMan).
 *
 * @return the stats manager (On Tour's global gSSXStatsMan)
 */
extern "C" int SSXStatsMan(void) {
    return (*(int*)&gSSXStatsMan);
}
#endif

//100%
INCLUDE_ASM("util/ssxstatsman", cSSXStatsMan_construct);
#ifdef SKIP_ASM
/**
 * Creates the stats manager: allocates its one byte with cMemMan_alloc (tag "SSXStatsMan") and constructs it
 * (cSSXStatsMan_cSSXStatsMan, which stores it in gSSXStatsMan).
 *
 * The game load calls it.
 *
 * @return the new stats manager
 */
extern "C" void* cSSXStatsMan_construct(void)
{
    return cSSXStatsMan_cSSXStatsMan(cMemMan_alloc(1, "SSXStatsMan", 0, 0));
}
#endif

//100%
INCLUDE_ASM("util/ssxstatsman", cSSXStatsMan_nextCamera);
#ifdef SKIP_ASM
/**
 * Does nothing: an empty stats-manager camera stepper (the first of two).
 */
extern "C" void cSSXStatsMan_nextCamera(void) {

}
#endif
//100%
INCLUDE_ASM("util/ssxstatsman", cSSXStatsMan_prevCamera);
#ifdef SKIP_ASM
/**
 * Does nothing: an empty stats-manager camera stepper (the second of two).
 */
extern "C" void cSSXStatsMan_prevCamera(void) {

}
#endif
//100%
INCLUDE_ASM("util/ssxstatsman", cSSXStatsMan_playerPosition);
#ifdef SKIP_ASM
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.
extern long long t4vect_Zero;

/**
 * Returns the zero vector (t4vect_Zero, a quadword copy) through the hidden return pointer @p vec.
 *
 * The first of three identical stats-manager vector stubs (cSSXStatsMan_playerPosition, cSSXStatsMan_playerFacing, cSSXStatsMan_cameraPosition).
 *
 * @param vec  where the vector is returned
 * @return @p vec
 */
extern "C" long long *cSSXStatsMan_playerPosition(long long *vec) {
    *vec = t4vect_Zero;
    return vec;
}
#endif
//100%
INCLUDE_ASM("util/ssxstatsman", cSSXStatsMan_playerFacing);
#ifdef SKIP_ASM
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.

/**
 * Returns the zero vector (t4vect_Zero) through the hidden return pointer @p vec; identical to cSSXStatsMan_playerPosition.
 *
 * @param vec  where the vector is returned
 * @return @p vec
 */
extern "C" long long *cSSXStatsMan_playerFacing(long long *vec) {
    *vec = t4vect_Zero;
    return vec;
}
#endif
//100%
INCLUDE_ASM("util/ssxstatsman", cSSXStatsMan_cameraPosition);
#ifdef SKIP_ASM
// PORT: 64-bit `long` (8 bytes on EE, 4 on Windows); use int64_t/uint64_t off-PS2.

/**
 * Returns the zero vector (t4vect_Zero) through the hidden return pointer @p vec; identical to cSSXStatsMan_playerPosition.
 *
 * @param vec  where the vector is returned
 * @return @p vec
 */
extern "C" long long *cSSXStatsMan_cameraPosition(long long *vec) {
    *vec = t4vect_Zero;
    return vec;
}
#endif
//100%
INCLUDE_ASM("util/ssxstatsman", cSSXStatsMan_cameraPitch);
#ifdef SKIP_ASM
/**
 * Returns 0.0 (a stats-manager float stub, the first of two).
 *
 * @return 0.0
 */
extern "C" float cSSXStatsMan_cameraPitch(void) {
    return 0.0f;
}
#endif
//100%
INCLUDE_ASM("util/ssxstatsman", cSSXStatsMan_cameraHeading);
#ifdef SKIP_ASM
/**
 * Returns 0.0 (a stats-manager float stub, the second of two).
 *
 * @return 0.0
 */
extern "C" float cSSXStatsMan_cameraHeading(void) {
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("util/ssxstatsman", cSSXStatsMan_update__FPv);
#ifdef SKIP_ASM
/**
 * Per-frame update of the stats manager; does nothing in this build.
 */
void cSSXStatsMan_update(void* self)
{
}
#endif

//100%
INCLUDE_ASM("util/ssxstatsman", cSSXStatsMan_render__FPv);
#ifdef SKIP_ASM
/**
 * Renders the stats manager; does nothing in this build.
 */
void cSSXStatsMan_render(void* self)
{
}
#endif

//100%
INCLUDE_ASM("util/ssxstatsman", cSSXStatsMan_cSSXStatsMan);
#ifdef SKIP_ASM
/**
 * Constructs the stats manager: stores @p statsMan in gSSXStatsMan, the global SSXStatsMan returns.
 *
 * @param statsMan  the object being constructed
 * @return @p statsMan
 */
extern "C" void* cSSXStatsMan_cSSXStatsMan(void* statsMan)
{
    gSSXStatsMan = statsMan;
    return statsMan;
}
#endif
