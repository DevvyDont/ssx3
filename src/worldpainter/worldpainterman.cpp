#include "common.h"
#include "worldpainter/worldpainterman.h"
#include "worldpainter/worldpainterquery.h"


//100%
INCLUDE_ASM("worldpainter/worldpainterman", cWorldPainterMan_reset__FPv);
#ifdef SKIP_ASM
/**
 * Resets the world painter manager by resetting every query's result with cWorldPainterQuery_reset(). A static
 * method: the callers pass no manager.
 */
void cWorldPainterMan::reset()
{
    cWorldPainterQuery::reset();
}
#endif

