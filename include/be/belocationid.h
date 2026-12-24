#ifndef BE_BELOCATIONID_H
#define BE_BELOCATIONID_H

// A race location (tBELocationDB::locationID, cBERaceDB::iLocationIdx, cSSXAudio::mTransportTrack). [O] On Tour's
// enum eBELocationID, names and values; [R] retail's cBELibrary_locationDB holds the same 23 records in this order
// (file names "ARA1", "BRA2", "CRA3", "DRA4", "ERA5", "ASS1" ... "EBC3", the stations "A" .. "E", "dbg"); [P] the
// preview's cSSXAudio::SetTransportTrack(eBELocationID), whose ctors store 23 (kMAX_LOCATIONS) for no location.
enum eBELocationID {
    kLOCATION_ARA1 = 0, kLOCATION_BRA2 = 1, kLOCATION_CRA3 = 2, kLOCATION_DRA4 = 3, kLOCATION_ERA5 = 4,
    kLOCATION_ASS1 = 5, kLOCATION_DSS2 = 6, kLOCATION_ESS3 = 7, kLOCATION_ABA1 = 8, kLOCATION_CBA2 = 9,
    kLOCATION_EBA3 = 10, kLOCATION_BHP1 = 11, kLOCATION_CHP2 = 12, kLOCATION_EHP3 = 13, kLOCATION_ABC1 = 14,
    kLOCATION_DBC2 = 15, kLOCATION_EBC3 = 16, kLOCATION_HUB_A = 17, kLOCATION_HUB_B = 18, kLOCATION_HUB_C = 19,
    kLOCATION_HUB_D = 20, kLOCATION_HUB_E = 21, kLOCATION_DEBUG = 22, kMAX_LOCATIONS = 23
};

#endif
