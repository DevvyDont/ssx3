#ifndef FE_ALL_IN_ONE_FESTATE_H
#define FE_ALL_IN_ONE_FESTATE_H

// fe/all_in_one_festate.cpp: its data outside a class. The colours and sizes that other units use are in
// main/all_in_one_main.h.

#include "render/argb.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"

// The unit's copies of the constants that util/cfm_sav.h and worldpainter/regiontypes.h give every unit.
WPR_DECLARE(festates)
CFM_SAV_DECLARE(festates)
extern tWorldPainterRegionType D_004A4E78;
extern int D_004A4E84;
extern tARGB D_004C6718, D_004C6728, D_004C6738, D_004C6748, D_004C6758, D_004C6768, D_004C6778, D_004C6828, D_004C6838;

extern char str_sp[];   // ""

#endif // FE_ALL_IN_ONE_FESTATE_H
