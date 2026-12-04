inline void* operator new(unsigned int, void* p) { return p; }
inline void* operator new[](unsigned int, void* p) { return p; }

// A 16-byte colour/vector global built from four floats.
struct sV4_B028 {
    float x, y, z, w;
    sV4_B028(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
};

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
extern int D_004A4CC8;
extern int D_004A4CCC;

extern sV4_B028 D_004A63D0, D_004A63E0, D_004A63F0, D_004A6400, D_004A6410, D_004A6420, D_004A6430, D_004A6440, D_004A6450, D_004A6460, D_004A6470, D_004A6480, D_004A6490, D_004A64A0, D_004A64B0, D_004A64C0, D_004A64D0, D_004A64E0, D_004A64F0, D_004A6500, D_004A6510, D_004A6520, D_004A6530, D_004A6540, D_004A6550, D_004A6560, D_004A6570, D_004A6580, D_004A6590, D_004A65A0, D_004A65B0, D_004A65C0, D_004A65D0, D_004A65E0, D_004A65F0, D_004A6600, D_004A6610, D_004A6620, D_004A6630, D_004A6640, D_004A6650, D_004A6660, D_004A6670, D_004A6680, D_004A6690, D_004A66A0, D_004A66B0, D_004A66C0, D_004A66D0, D_004A66E0, D_004A66F0, D_004A6700, D_004A6710, D_004A6720, D_004A6730, D_004A6740;
extern sSlot_B028 D_004A4CB0, D_004A4CD0, D_004A4CD8, D_004A4CE0, D_004A4CE8, D_004A4CF0, D_004A4CF8, D_004A4D00, D_004A4D08, D_004A4D10, D_004A4D18, D_004A4D20, D_004A4D28, D_004A4D30, D_004A4D38;

// The unit declares __sti__all_in_one_be_cpp as returning void*; bind this body by asm label.
extern "C" void __sti__all_in_one_be_cpp_impl(int init, int prio) __asm__("__sti__all_in_one_be_cpp");

extern "C" void __sti__all_in_one_be_cpp_impl(int init, int prio)
{
    if (prio == 0xFFFF) {
        if (init != 0) {
            new (&D_004A63D0) sV4_B028(1.0f, 1.0f, 1.0f, 0.5f);
            new (&D_004A63E0) sV4_B028(0.4998680055141449f, 1.0f, 1.0f, 0.0f);
            new (&D_004A63F0) sV4_B028(0.12951700389385223f, 1.0f, 1.0f, 0.0f);
            new (&D_004A6400) sV4_B028(0.22426900267601013f, 0.9402310252189636f, 0.5425059795379639f, 0.0004030000127386302f);
            new (&D_004A6410) sV4_B028(0.4652079939842224f, 0.32170501351356506f, 0.9943439960479736f, 0.0f);
            new (&D_004A6420) sV4_B028(0.17792600393295288f, 1.0f, 1.0f, 0.0f);
            new (&D_004A6430) sV4_B028(0.4411740005016327f, 0.41388601064682007f, 0.3211260139942169f, 0.4398239850997925f);
            new (&D_004A6440) sV4_B028(0.500997006893158f, 0.24849599599838257f, 1.0f, 1.0f);
            new (&D_004A6450) sV4_B028(0.27687299251556396f, 0.6395620107650757f, 0.13423900306224823f, 0.0f);
            new (&D_004A6460) sV4_B028(0.8936439752578735f, 0.5263469815254211f, 0.5051450133323669f, 0.8687300086021423f);
            new (&D_004A6470) sV4_B028(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004A6480) sV4_B028(1.0f, 0.0f, 0.0f, 0.0f);
            new (&D_004A6490) sV4_B028(1.0f, 0.550000011920929f, 0.5350000262260437f, 0.550000011920929f);
            new (&D_004A64A0) sV4_B028(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004A64B0) sV4_B028(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004A64C0) sV4_B028(1.0f, 0.0f, 0.0f, 0.0f);
            new (&D_004A64D0) sV4_B028(1.0f, 0.0f, 0.0f, 0.0f);
            new (&D_004A64E0) sV4_B028(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004A64F0) sV4_B028(1.0f, 0.5f, 1.0f, 0.5f);
            new (&D_004A6500) sV4_B028(1.0f, 0.5f, 1.0f, 0.5f);
            new (&D_004A6510) sV4_B028(1.0f, 0.5f, 1.0f, 0.5f);
            new (&D_004A6520) sV4_B028(1.0f, 0.7828119993209839f, 0.06171900033950806f, 0.03984399884939194f);
            new (&D_004A6530) sV4_B028(1.0f, 1.0f, 0.7988259792327881f, 0.0f);
            new (&D_004A6540) sV4_B028(0.9886710047721863f, 0.9230499863624573f, 0.34311699867248535f, 0.0f);
            new (&D_004A6550) sV4_B028(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004A6560) sV4_B028(1.0f, 1.0f, 0.7976430058479309f, 0.0f);
            new (&D_004A6570) sV4_B028(1.0f, 0.9222670197486877f, 0.34179699420928955f, 0.0f);
            new (&D_004A6580) sV4_B028(1.0f, 0.7847639918327332f, 0.06054700165987015f, 0.04062499850988388f);
            new (&D_004A6590) sV4_B028(1.0f, 0.800000011920929f, 0.44999998807907104f, 1.0f);
            new (&D_004A65A0) sV4_B028(1.0f, 0.3281260132789612f, 1.0f, 0.3539060056209564f);
            new (&D_004A65B0) sV4_B028(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004A65C0) sV4_B028(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004A65D0) sV4_B028(1.0f, 0.8613290190696716f, 0.38124799728393555f, 0.0f);
            new (&D_004A65E0) sV4_B028(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004A65F0) sV4_B028(1.0f, 0.3244380056858063f, 1.0f, 0.0f);
            new (&D_004A6600) sV4_B028(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004A6610) sV4_B028(1.0f, 1.0f, 0.0f, 0.0f);
            new (&D_004A6620) sV4_B028(0.7007060050964355f, 0.0f, 0.0f, 0.0f);
            new (&D_004A6630) sV4_B028(1.0f, 0.7828530073165894f, 0.06140600144863129f, 0.04146299883723259f);
            new (&D_004A6640) sV4_B028(1.0f, 0.32487601041793823f, 1.0f, 0.35280099511146545f);
            new (&D_004A6650) sV4_B028(1.0f, 1.0f, 0.7977359890937805f, 0.0f);
            new (&D_004A6660) sV4_B028(1.0f, 0.4937489926815033f, 1.0f, 0.49179700016975403f);
            new (&D_004A6670) sV4_B028(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004A6680) sV4_B028(1.0f, 0.800000011920929f, 1.0f, 0.800000011920929f);
            new (&D_004A6690) sV4_B028(1.0f, 1.0f, 0.0f, 0.0f);
            new (&D_004A66A0) sV4_B028(1.0f, 1.0f, 0.0f, 0.0f);
            new (&D_004A66B0) sV4_B028(1.0f, 1.0f, 0.0f, 0.0f);
            new (&D_004A66C0) sV4_B028(1.0f, 0.3273420035839081f, 1.0f, 0.35390499234199524f);
            new (&D_004A66D0) sV4_B028(1.0f, 1.0f, 0.061000000685453415f, 0.039000000804662704f);
            new (&D_004A66E0) sV4_B028(1.0f, 1.0f, 0.7999979853630066f, 0.0f);
            new (&D_004A66F0) sV4_B028(1.0f, 0.9589840173721313f, 0.6143789887428284f, 0.0f);
            new (&D_004A6700) sV4_B028(1.0f, 0.9285150170326233f, 0.3399839997291565f, 0.0f);
            new (&D_004A6710) sV4_B028(1.0f, 0.8738250136375427f, 0.24931700527668f, 0.017578000202775f);
            new (&D_004A6720) sV4_B028(1.0f, 0.7843739986419678f, 0.06132800132036209f, 0.03945299983024597f);
            new (&D_004A6730) sV4_B028(1.0f, 0.0f, 1.0f, 0.0f);
            new (&D_004A6740) sV4_B028(1.0f, 1.0f, 0.0f, 0.0f);
            new (&D_004A4CB0) sSlot_B028(-1);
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
            D_004A4CCC = 0;
            D_004A4CC8 = 0;
            new (&D_004A4CD0) sSlot_B028(0);
            new (&D_004A4CD8) sSlot_B028(1);
            new (&D_004A4CE0) sSlot_B028(2);
            new (&D_004A4CE8) sSlot_B028(3);
            new (&D_004A4CF0) sSlot_B028(4);
            new (&D_004A4CF8) sSlot_B028(5);
            new (&D_004A4D00) sSlot_B028(6);
            new (&D_004A4D08) sSlot_B028(7);
            new (&D_004A4D10) sSlot_B028(8);
            new (&D_004A4D18) sSlot_B028(9);
            new (&D_004A4D20) sSlot_B028(10);
            new (&D_004A4D28) sSlot_B028(11);
            new (&D_004A4D30) sSlot_B028(12);
            new (&D_004A4D38) sSlot_B028(13);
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
