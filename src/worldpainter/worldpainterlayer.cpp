#include "common.h"
#include "worldpainter/quadtree.h"
#include "ai/rider.h"
#include "sound/bankmanager.h"
#include "replay/frameptr.h"
#include "sound/ssxaudio.h"
#include "worldpainter/worldpainterquery.h"
#include "worldpainter/worldpainterlayer.h"
#include "sound/songinstance.h"    // cMusicSys::MUSIC_SetDelay calls cSongInstance::ApplyDelay
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "placementnew.h"
#include "worldpainter/regiontypes.h"

//100%
INCLUDE_ASM("worldpainter/worldpainterlayer", resolve__18cWorldPainterLayer);
#ifdef SKIP_ASM
/**
 * Relocates a loaded world-painter layer in place: turns its file offsets into pointers.
 *
 * m_iQuadTreeOffset becomes m_pQuadTree (this + offset), which cQuadTree::resolve then resolves; m_iRegionOffset
 * becomes the region array pointer; each of the m_iNumRegions regions' m_iDataOffset becomes m_pData (this + offset),
 * or 0 when the offset is tWPRegion::kNoOffset (-1).
 */
void cWorldPainterLayer::resolve()
{
    // ORIGINAL-PTR: a loaded file blob: the layer's quad tree, region table and region data sit at byte offsets from
    // the layer ([P] "m_iQuadTreeOffset >= 0", "m_iRegionOffset >= 0")
    m_pQuadTree = (cQuadTree*)((char*)this + m_iQuadTreeOffset);
    m_pQuadTree->resolve();
    m_pRegions = (tWPRegion*)((char*)this + m_iRegionOffset);
    tWPRegion* region = m_pRegions;
    int i;
    for (i = 0; i < m_iNumRegions; i++, region++) {
        int off = region->m_iDataOffset;
        if (off != tWPRegion::kNoOffset) {
            region->m_pData = (const tWPData*)((char*)this + off);
        } else {
            region->m_pData = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterlayer", getQuadTreeContents__C18cWorldPainterLayerff);
#ifdef SKIP_ASM
/**
 * Returns the contents word of the quad-tree leaf at a position in a world-painter layer.
 *
 * Calls cQuadTree_getLeaf on the layer's quad tree. Returns the leaf's second word, the region index
 * cWorldPainterQuery::lookupRegion uses (kNoRegion, -1, for none).
 *
 * @param fx  the position's x
 * @param fz  the position's z
 * @return the leaf's contents (a region index, or kNoRegion)
 */
int cWorldPainterLayer::getQuadTreeContents(float fx, float fz) const
{
    return ((tQuadTreeLeafNode*)m_pQuadTree->getLeaf(fx, fz))->m_key;
}
#endif

//100%
INCLUDE_ASM("worldpainter/worldpainterlayer", func_002BAFB0);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Zeroed 8-byte header placed before the key table.
struct sPair_AFB0 {
    int a;
    int b;

    sPair_AFB0()
    {
        b = 0;
        a = 0;
    }
};

extern sPair_AFB0 kNullNameField_worldpainterlayer;
WPR_DECLARE(worldpainterlayer)

/**
 * Constructs a static table of fourteen 8-byte keys (kWPR_*) and zeroes its header kNullNameField_worldpainterlayer.
 *
 * Runs only when @p initialize is set and @p priority is DEFAULT_INIT_PRIORITY. Key n (0-13) gets n in its low byte and
 * n << 8 in the rest of its first word. func_002BB0E0 calls it from the constructor table.
 *
 * @param initialize  nonzero to construct (0 would be destruction; nothing is done then)
 * @param priority  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
// Static initializer (initialize, priority) for the key table.
extern "C" void func_002BAFB0(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        new (&kNullNameField_worldpainterlayer) sPair_AFB0();
        WPR_CONSTRUCT(worldpainterlayer);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("worldpainter/worldpainterlayer", func_002BB0E0);
#ifdef SKIP_ASM
extern "C" void func_002BAFB0(int, int);

/**
 * Runs func_002BAFB0(1, 0xFFFF): the global constructor entry listed in the constructor table at 0x43CE88.
 */
extern "C" void func_002BB0E0(void) {
    func_002BAFB0(1, 0xFFFF);
}
#endif
