#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
inline void* operator new[](unsigned int, void* p) { return p; }

struct sSlot_B028 {
    unsigned a : 8;
    unsigned b : 24;
    int c;
    sSlot_B028(int n) { a = n; b = n; }
};

// One reward/economy record (0xF88 bytes): a buffer pointer at 0x288 and 525 {id, flags} entries at 0x290.
struct sEconEntry_B028 {
    short id;
    short flags;
    sEconEntry_B028() : id(-1), flags(0) {}
};

struct sEconRec_B028 {
    char pad0[0x288];
    void* buf;                     // 0x288
    int pad28C;
    sEconEntry_B028 entries[0x20D]; // 0x290
    char padAC4[0xF88 - 0xAC4];
    sEconRec_B028() { buf = 0; }
};

extern sEconRec_B028 cBELibrary_profileLib[3][10];
extern sEconRec_B028 cBEProfileLib_BackupCharProfile;

extern "C" void* cBXString_cBXString2(void* self, const char* s);
extern "C" void cBXString__cBXString(void* self, int flags) __asm__("_$_9cBXString");      // ~cBXString
extern "C" void* func_0014C620(void* self);
extern "C" void func_0014C658(void* self, int flags);
extern "C" void func_0015A778(void* self);
extern "C" void cBEUserAwards_cBEUserAwards(void* self) __asm__("__13cBEUserAwards");  // cBEUserAwards()
extern "C" void func_0015A7D0(void* self, int flags);
extern "C" void func_0015C228();
extern "C" void func_00151368(void* self, int flags);
extern char D_004A1278[];
extern char cBELibrary_boltDB[];
extern char cBELibrary_rewardDB[];
extern char cBELibrary_userAwards[];
extern int cBENewRaceInterface_commandLineTrack;
extern int kNullNameField_be;
extern int kNullNameField_be_word1;

CFM_SAV_DECLARE(be)
WPR_DECLARE(be)
extern sSlot_B028 kAnimIDInvalid_be;

// The unit declares __sti__all_in_one_be_cpp as returning void*; bind this body by asm label.
extern "C" void __sti__all_in_one_be_cpp_impl(int init, int prio) __asm__("__sti__all_in_one_be_cpp");

extern "C" void __sti__all_in_one_be_cpp_impl(int init, int prio)
{
    if (prio == 0xFFFF) {
        if (init != 0) {
            CFM_SAV_CONSTRUCT(be);
            new (&kAnimIDInvalid_be) sSlot_B028(-1);
            cBXString_cBXString2(&cBENewRaceInterface_commandLineTrack, D_004A1278);
            func_0014C620(cBELibrary_boltDB);
            {
                // g++'s 2-D array construction: nested count-down loops.
                sEconRec_B028 (*base)[10] = cBELibrary_profileLib;
                int it = 2;
                do {
                    sEconRec_B028* p = *base;
                    int it2 = 9;
                    do {
                        new (p) sEconRec_B028;
                        p++;
                    } while (--it2 != -1);
                    base++;
                } while (--it != -1);
            }
            func_0015A778(cBELibrary_rewardDB);
            cBEUserAwards_cBEUserAwards(cBELibrary_userAwards);
            func_0015C228();
            kNullNameField_be_word1 = 0;
            kNullNameField_be = 0;
            WPR_CONSTRUCT(be);
            new (&cBEProfileLib_BackupCharProfile) sEconRec_B028;
        } else {
            func_00151368(&cBEProfileLib_BackupCharProfile, 2);
            func_0015A7D0(cBELibrary_rewardDB, 2);
            {
                // g++'s 2-D array destruction: last row first, last element first.
                sEconRec_B028 (*base)[10] = cBELibrary_profileLib;
                if (base != 0) {
                    sEconRec_B028 (*t)[10] = cBELibrary_profileLib + 3;
                    while (base != t) {
                        t--;
                        sEconRec_B028* b2 = *t;
                        if (b2 != 0) {
                            sEconRec_B028* t2 = b2 + 10;
                            while (b2 != t2) {
                                t2--;
                                func_00151368(t2, 0);
                            }
                        }
                    }
                }
            }
            func_0014C658(cBELibrary_boltDB, 2);
            cBXString__cBXString(&cBENewRaceInterface_commandLineTrack, 2);
        }
    }
}
