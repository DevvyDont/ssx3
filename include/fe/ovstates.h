#ifndef FE_OVSTATES_H
#define FE_OVSTATES_H

// fe/ovstates.cpp: its functions and data outside a class.

#include "fe/uitemplatemap.h"
#include "render/argb.h"

extern char* gMenuItemIcons[];
extern int cOVStateManager_mShowPeakPassOverlay;
extern int cPauseState_FlagsTable[];
extern int cPauseState_Stack[];
extern int cPauseState_StackIdx;
extern int gOnlinePauseMenu[];
extern int gPauseBigChallengeMenu[];
extern int gPauseCompeteMenu[];
extern int gPauseFreerideMenu[];
extern int gPauseSpokeMenu[];
extern int gQuickPlayMenu[];
extern int gSystemInitiatedPauseMenu[2];
extern tARGB kMAPCOLOR_HIGHLIGHTED;
extern tARGB kMAPCOLOR_HIGHLIGHTED_LOCKED;
extern tARGB kMAPCOLOR_REGULAR;
extern tARGB kMAPCOLOR_REGULAR_LOCKED;
extern tMapLocation kPeakFreerideLocations[][8];
extern tMapLocation kPeakFreestyleLocations[3][5];
extern tMapLocation kPeakRaceLocations[3][4];

#endif // FE_OVSTATES_H
