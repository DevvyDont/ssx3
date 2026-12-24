#ifndef AI_MOTIONSTATE_H
#define AI_MOTIONSTATE_H

// How a rider moves (cRider::getMotionState): each state has its motion class in cRiderHandler. The names are On
// Tour's; the retail game has them as strings (cRiderHandler_motionStateNames).
enum eMotionState {
    MS_Ground = 0, MS_Air = 1, MS_Wipeout = 2, MS_Static = 3, MS_Railslide = 4, MS_Handplant = 5, MS_Num = 6
};

#endif /* AI_MOTIONSTATE_H */
