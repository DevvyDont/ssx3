#ifndef FE_ALL_IN_ONE_FE_H
#define FE_ALL_IN_ONE_FE_H

// fe/all_in_one_fe.cpp: its functions and data outside a class.

#include "bx/math3d.h"
#include "render/argb.h"

// The HUD's colours (values: util/cfm_sav.h).
extern tARGB kBigRadioTextGeneralColour;
extern tARGB kBigRadioTextHeaderColour;
extern tARGB kBigRadioTextSongColour;
extern tARGB kFinishResultsMsgColour;
extern tARGB kGetCollectibleCountChangeColour;
extern tARGB kMissionIDColour;
extern tARGB kMissionStatusCompleteColour;
extern tARGB kMissionStatusIncompleteColour;
extern tARGB kTrickColourLevel1;
extern tARGB kTrickColourLevel2;
extern tARGB kTrickColourLevel3;
extern tARGB kTrickColourLevel4;
extern tARGB kTrickColourLevel5;
extern tARGB kWipeoutRecoverFillColour;

// The statics of cOVStateHUD1P's functions, with g++'s flags for "set".
extern int cOVStateHUD1P_renderWipeoutMeter_initFlag;
extern t2Vector cOVStateHUD1P_renderWipeoutMeter_fillInset;
extern int cOVStateHUD1P_renderMissionIndicator_scaleInitFlag;
extern int cOVStateHUD1P_renderMissionIndicator_circleOffsetInitFlag;
extern int cOVStateHUD1P_renderMissionIndicator_circleSizeInitFlag;
extern t2Vector cOVStateHUD1P_renderMissionIndicator_scale;
extern t2Vector cOVStateHUD1P_renderMissionIndicator_circleOffset;
extern t2Vector cOVStateHUD1P_renderMissionIndicator_circleSize;

// The mirrored view's elements for the letters of UBERSUPER, from the first: each word's places the other way round.
struct sUberCharElems {
    int hudElem[9];
};
extern const sUberCharElems D_0046ED40;

extern char str_KM_H[];
extern char str_MPH[];

extern "C" int lunoMessages__Fv();

#endif // FE_ALL_IN_ONE_FE_H
