// pc/tracks/look.cpp: how imported tracks draw their sorted translucent pieces (round T5F13; notes/tracks/TRICKY.md
// 35.5). Host build only.
//
// Tricky files a mesh whose PBD material has 0x40000 into its sorted list 2 (TRICKY.md 33.1); the compiler writes those
// materials as SSX 3's sorted 0x40000 (`translucent`). Tricky draws its lists in the course's state: depth writes
// where alpha is over 0x0A, the rest not drawn (alpha test GREATER, AREF 0x0A, AFAIL KEEP; TRICKY.md 35.4). Sheets
// that overlap (Alaska's ice-cave curtain) are sorted by their origins, so one drawn first writes depth and cuts
// straight-edged holes in a later one behind it: Tricky's own look (the user's PCSX2 frame, PLAYTEST_USER_1 O1).
// Setting `track_translucency` (host/plat/settings.c; notes/port/SETTINGS.md):
//  - smooth (the default; the user's choice, O1): depth writes only where alpha is over 0x5C, the threshold of SSX 3's
//    cut-out state and of the importer before round T5F7; fainter pixels are blended without depth, so overlapping
//    sheets all show, still drawn far to near;
//  - tricky: Tricky's list-2 state (AREF 0x0A, AFAIL KEEP).
// The renderer (host/gfx/pcgraphicsman.cpp, RenderModel) asks per sorted context while an imported track holds
// location 22; SSX 3's own tracks keep SSX 3's 0x40000 state (AREF 0x14, AFAIL FB_ONLY) whatever the setting says.
// Presentation only: the draw state of records, nothing the game reads back.
#include <string.h>

#include "../../host/plat/settings.h"
#include "tracks.h"

namespace {

enum eLook {
    kLookSmooth,    ///< depth writes only over alpha 0x5C
    kLookTricky     ///< Tricky's list-2 state: AREF 0x0A, AFAIL KEEP
};

struct LookCache {
    unsigned int generation;    ///< PlatSettingsGeneration at the last read, plus 1 (0: never read)
    eLook look;
};
LookCache sLook;

} // namespace

/** The renderer's question per sorted context (tracks.h): the AREF and AFAIL KEEP of the setting's look. */
extern "C" int PcTracksTranslucentState(int* aref, int* keep)
{
    if (!PcTracksActive())
        return 0;
    LookCache* c = &sLook;
    unsigned int gen = PlatSettingsGeneration() + 1;
    if (c->generation != gen) {
        const char* v = PlatSetting("track_translucency");
        c->look = strcmp(v, "tricky") == 0 ? kLookTricky : kLookSmooth;
        c->generation = gen;
    }
    *aref = c->look == kLookTricky ? 0x0A : 0x5C;
    *keep = c->look == kLookTricky;
    return 1;
}
