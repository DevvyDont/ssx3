#ifndef BE_BEGAMEMODE_H
#define BE_BEGAMEMODE_H

// A game mode (cBERaceDB::cGameMode, the index into cBELibrary_gameModeDB). Names [O] from On Tour's enum eBEGameMode,
// values [R] from retail's gameModeDB order ("Race", "Slope Style", "Big Air", "Half Pipe", "Free Ride", "Time
// Challenge", "Points Challenge"): retail has no kGAMEMODE_TIMETRIAL (On Tour's 3), so the modes after it are one
// lower.
enum eBEGameMode {
    kGAMEMODE_RACE = 0, kGAMEMODE_SLOPESTYLE = 1, kGAMEMODE_BIGAIR = 2, kGAMEMODE_HALFPIPE = 3, kGAMEMODE_FREERIDE = 4,
    kGAMEMODE_TIMECHALLENGE = 5, kGAMEMODE_PNTSCHALLENGE = 6, kGAMEMODE_NUM = 7
};

#endif
