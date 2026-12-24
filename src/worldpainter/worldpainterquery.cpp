#include "common.h"
#include "worldpainter/worldpainterquery.h"

//100%
INCLUDE_ASM("worldpainter/worldpainterquery", cWorldPainterQuery_reset);
#ifdef SKIP_ASM
/**
 * Resets the result of every world-painter query.
 *
 * Walks the global query list (cWorldPainterQuery::m_queryListStart, linked through m_next) and writes -99999.0 into
 * each query's in-game data (m_wpTravelDistance, the value every tWPInGameData constructor starts with), so the next
 * queryPosition starts over.
 */
void cWorldPainterQuery::reset()
{
    for (cWorldPainterQuery* query = cWorldPainterQuery::m_queryListStart; query != 0; query = query->m_next) {
        query->m_data->m_wpTravelDistance = -99999.0f;
    }
}
#endif

