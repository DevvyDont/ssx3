#include "common.h"
#include "worldpainter/worldpainterquery.h"

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", cWorldPainterQuery_reset);
#ifdef SKIP_ASM
extern cWorldPainterQuery* cWorldPainterQuery_m_queryListStart;

/**
 * Resets the result of every world-painter query.
 *
 * Walks the global query list (cWorldPainterQuery_m_queryListStart, linked through m_next) and writes -99999.0 into
 * each query's in-game data (m_wpTravelDistance, the value every tWPInGameData constructor starts with), so the next
 * queryPosition starts over.
 */
extern "C" void cWorldPainterQuery_reset(void)
{
    for (cWorldPainterQuery* query = cWorldPainterQuery_m_queryListStart; query != 0; query = query->m_next) {
        query->m_data->m_wpTravelDistance = -99999.0f;
    }
}
#endif

