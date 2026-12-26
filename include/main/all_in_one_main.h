#ifndef MAIN_ALL_IN_ONE_MAIN_H
#define MAIN_ALL_IN_ONE_MAIN_H

// main/all_in_one_main.cpp: its functions and data outside a class.

#include "bx/math3d.h"
#include "render/argb.h"

extern float gFadedColour[4];
extern float gSolidColour[4];
extern tARGB gtEnabled;
extern tARGB gtNonSelectedKey;
extern tARGB gtNotStatic;
extern tARGB gtSelectedKey;
extern tARGB gtStaticColor;
extern float kColourEnabled[4];
extern float kInvalidColour[4];
extern float kOriginalColour[4];
extern int kNullNameField_festates;
extern int kNullNameField_festates_word1;
extern t3Vector gBigSize;
extern t3Vector gSmallSize;
extern tARGB gDisableColour;
extern tARGB gPopupBlue;
extern tARGB gStaticColour;

extern "C" void func_001DBC98(int init, int prio);

#endif // MAIN_ALL_IN_ONE_MAIN_H
