#ifndef BE_BEPEAKID_H
#define BE_BEPEAKID_H

// A peak (tBELocationDB::segmentID, cUITemplate_MAP::mPeak). [O] On Tour's enum eBEPeakID, names and values; [R]
// retail's locationDB segment ids are 0 .. 2 (the 17 tracks: 0, 0, 1, 1, 2 ...); [U] the map's peak 0 .. 2 picks
// kGAMEEVENT_TIME_PEAK1 .. 3 (cUITemplate_MAP_isMapEventCompleted).
enum eBEPeakID {
    kPEAK_1 = 0, kPEAK_2 = 1, kPEAK_3 = 2, kPEAK_NUM = 3
};

#endif
