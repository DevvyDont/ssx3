#include "placementnew.h"   /* host: the unit's placement new (the draft defined its own, a redefinition) */

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");  // HOST: the retail name
extern "C" void func_0021CB70(int* p) __asm__("tRadarRiderInfo_Reset");
// The aggregate-initializer clear (memset).
extern "C" void* func_00416210(void* dst, int c, unsigned int n) __asm__("memset");

// An RGBA colour: four floats, 4-byte aligned (copies use ldl/ldr pairs).
struct sCol_FE {
    float r, g, b, a;
    sCol_FE(float ar, float ag, float ab, float aa) : r(ar), g(ag), b(ab), a(aa) {}
};

struct sV2_FE {
    float x, y;
    sV2_FE(float ax, float ay) : x(ax), y(ay) {}
    sV2_FE() {}
};

// One unlockable-item record (0x18 bytes), brace-initialized: id, group, flag, category, two name hashes.
struct sItem_FE { int id; int group; int flag; int category; int nameHash; int descHash; };

// A hash + three 2-D vectors (0x24 bytes).
struct sButton_FE { int nameHash; int textHash; int pad; sV2_FE pos; sV2_FE size; sV2_FE offs; };

// Texture table entry (0x10 bytes): name hash, width, height, handle (cleared).
struct sTexEntry_FE { int name; float w; float h; int handle; };

struct sSlot_FE {
    unsigned a : 8;
    unsigned b : 24;
    int c;
    sSlot_FE(int n) { a = n; b = n; }
};

extern char str_kT_TITLERivalChallenge[], D_00474EE0[], D_00474EF8[], D_00474F10[], D_00474F28[], D_00474F40[], D_00474F58[], D_00474F70[], D_00474F88[], D_00474FA0[], D_00474FB8[], D_00474FD0[], D_00474FE8[], D_00475000[], D_00475018[], D_00475030[], D_00475048[], D_00475060[], D_00475078[], D_00475090[], D_004750A8[], D_004750C0[], D_004750D8[], D_004750F0[], D_00475108[], D_00475120[], D_00475130[], D_00475140[], D_00475158[], D_00475170[], D_00475188[], D_004751A0[], D_004751B8[], D_004751D0[], D_004751E0[], D_004751F0[], D_00475200[], D_00475210[], D_00475220[], D_00475230[], D_00475248[], D_00475260[], D_00475278[], D_00475288[], D_00475298[], D_004752A8[], D_004752B8[], D_004752D0[], D_004752E8[], D_00475300[], D_00475318[], D_00475330[], D_00475348[], D_00475358[], D_00475368[], D_00475378[], D_00475388[], D_00475398[], D_004753A8[], D_004753C0[], D_004753D8[], D_004753E8[], D_004753F8[], D_00475408[], D_00475418[], D_00475428[], D_00475438[], D_00475450[], D_00475468[], D_00475480[], D_00475498[], D_004754B0[], D_004754C8[], D_004754D8[], D_004754E8[], D_00475500[], D_00475510[], D_00475520[], D_00475538[], D_00475550[], D_00475560[], D_00475570[], D_00475588[], D_004755A0[], D_004755B0[], D_004755C0[], D_004755D0[], D_004755E0[], D_00475600[], D_00475610[], D_00475620[], D_00475630[], D_00475640[], D_00475658[], D_00475670[], D_00475680[], D_00475690[], D_004756A8[], D_004756C0[], D_004756D0[], D_004756E0[], D_004756F0[], D_00475700[], D_00475710[], D_00475720[], D_00475730[], D_00475740[], D_00475750[], D_00475760[], D_00475770[], D_00475780[], D_00475790[], D_004757A8[], D_004757C0[], D_004757D8[], D_004757E8[], D_004757F8[], D_00475808[], D_00475818[], D_00475828[], D_00475838[], D_00475850[], D_00475868[], D_00475880[], D_00475890[], D_004758A0[], D_004758B0[], D_004758C0[], D_004758D0[], D_004758E0[], D_004758F0[], D_00475900[], D_00475910[], D_00475920[], D_00475930[], D_00475940[], D_00475950[], D_00475960[], D_00475970[], D_00475980[], D_00475990[], D_004759A0[], D_004759B0[], D_004759C0[], D_004759D0[], D_004759E8[], D_00475A00[], D_00475A10[], D_00475A28[], D_00475A40[], D_00475A58[], D_00475A70[], D_00475A88[], D_00475A98[], D_00475AB0[], D_00475AC0[], D_00475AD8[], D_00475AF0[], D_00475B08[], D_00475B20[], D_00475B38[], D_00475B50[], D_00475B68[], D_00475B80[], D_00475B98[], D_00475BB0[], D_00475BC8[], D_00475BE0[], D_00475BF8[], D_00475C10[], D_00475C28[], D_00475C40[], D_00475C58[], D_00475C70[], D_00475C88[], D_00475CA0[], D_00475CB8[], D_00475CD0[], D_00475CE8[], D_00475D00[], D_00475D18[], D_00475D30[], D_00475D48[], D_00475D60[], D_00475D78[], D_00475D90[], D_00475DA8[], D_00475DC0[], D_00475DD8[], D_00475DF0[], D_00475E08[], D_00475E20[], D_00475E38[], D_00475E50[], D_00475E68[], D_00475E80[], D_00475E98[], D_00475EB0[], D_00475EC8[], D_00475EE0[], D_00475EF8[], D_00475F10[], D_00475F28[], D_00475F40[], D_00475F58[], D_00475F70[], D_00475F88[], D_00475FA0[], D_00475FB8[], D_00475FD0[], D_00475FE8[], D_00476000[], D_00476018[], D_00476030[], D_00476048[], D_00476060[], D_00476078[], D_00476090[], D_004760A8[], D_004760C0[], D_004760D8[], D_004760F0[], D_00476108[], D_00476120[], D_00476138[], D_00476150[], D_00476168[], D_00476180[], D_00476198[], D_004761B0[], D_004761C8[], D_004761E0[], D_004761F8[], D_00476210[], D_00476228[], D_00476240[], D_00476258[], D_00476270[], D_00476288[], D_004762A0[], D_004762B8[], D_004762D0[], D_004762E8[], D_00476300[], D_00476318[], D_00476330[], D_00476348[], D_00476360[], D_00476378[], D_00476390[], D_004763A8[], D_004763C0[], D_004763D8[], D_004763F0[], D_00476410[], D_00476428[], D_00476440[], D_00476458[], D_00476470[], D_00476488[], D_004764A0[], D_004764B8[], D_004764D0[], D_004764E8[], D_00476500[], D_00476518[], D_00476530[], D_00476548[], D_00476568[], D_00476588[], D_00476598[], D_004765A8[], D_004765B8[], D_004765C8[], D_004765D8[], D_004765E8[], D_004765F8[], D_00476610[], D_00476620[], D_00476630[], D_00476640[], D_00476650[], D_00476660[], D_00476670[], D_00476680[], D_00476690[], D_004766A0[], D_004766B0[], D_004766C8[], D_004766E0[], D_004766F8[], D_00476718[], D_00476730[], D_00476740[], D_00476758[], D_00476770[], D_00476788[], D_004767A8[], D_004767C0[], D_004767D8[], D_004767F8[], D_00476810[], D_00476820[], D_00476830[], D_00476840[], D_00476850[], D_00476860[], D_00476870[], D_00476880[], D_00476890[], D_004768A0[], D_004A2778[], D_004A2780[], D_004A2788[], D_004A2790[], D_004A2798[], D_004A27A0[], D_004A27A8[], D_004A27B0[], D_004A27B8[], D_004A27C0[], D_004A27C8[], D_004A27D0[], D_004A27D8[], D_004A27E0[], D_004A27E8[], D_004A27F0[], D_004A27F8[], D_004A2800[], D_004A2808[], D_004A2810[], D_004A2818[], D_004A2820[], D_004A2828[], D_004A2830[], D_004A2838[], D_004A2840[], D_004A2848[], D_004A2850[], D_004A2858[];

struct sNames26_FE {
    int h[26];
    sNames26_FE() {
        h[0] = GetHashValue32(D_004765D8);
        h[1] = GetHashValue32(D_004A2778);
        h[2] = GetHashValue32(D_004A2780);
        h[3] = GetHashValue32(D_004A2788);
        h[4] = GetHashValue32(D_004765E8);
        h[5] = GetHashValue32(D_004765F8);
        h[6] = GetHashValue32(D_004A2790);
        h[7] = GetHashValue32(D_004A2798);
        h[8] = GetHashValue32(D_004A27A0);
        h[9] = GetHashValue32(D_004A27A8);
        h[10] = GetHashValue32(D_004A27B0);
        h[11] = GetHashValue32(D_004A27B8);
        h[12] = GetHashValue32(D_004A27C0);
        h[13] = GetHashValue32(D_004A27C8);
        h[14] = GetHashValue32(D_004A27D0);
        h[15] = GetHashValue32(D_00476610);
        h[16] = GetHashValue32(D_00476620);
        h[17] = GetHashValue32(D_00476630);
        h[18] = GetHashValue32(D_00476640);
        h[19] = GetHashValue32(D_00476640);
        h[20] = GetHashValue32(D_00476650);
        h[21] = GetHashValue32(D_004A27D8);
        h[22] = GetHashValue32(D_00476660);
        h[23] = GetHashValue32(D_00476670);
        h[24] = GetHashValue32(D_00476680);
        h[25] = GetHashValue32(D_00476690);
    }
};

struct sNames15a_FE {
    int h[3];
    sNames15a_FE() {
        h[0] = GetHashValue32(D_004766E0);
        h[1] = GetHashValue32(D_004766F8);
        h[2] = GetHashValue32(D_00476718);
    }
};
struct sNames15b_FE {
    int h[9];
    sNames15b_FE() {
        h[0] = GetHashValue32(D_00476730);
        h[1] = GetHashValue32(D_00476740);
        h[2] = GetHashValue32(D_00476758);
        h[3] = GetHashValue32(D_00476770);
        h[4] = GetHashValue32(D_00476788);
        h[5] = GetHashValue32(D_004767A8);
        h[6] = GetHashValue32(D_004767C0);
        h[7] = GetHashValue32(D_004767D8);
        h[8] = GetHashValue32(D_004767F8);
    }
};
struct sNames15_FE {
    int h[3];
    sNames15a_FE s1;
    sNames15b_FE s2;
    sNames15_FE() {
        h[0] = GetHashValue32(D_004766A0);
        h[1] = GetHashValue32(D_004766B0);
        h[2] = GetHashValue32(D_004766C8);
    }
};

extern char D_004C6888[], D_004C6898[], D_004C68A8[], D_004C68B8[], D_004C68C8[], D_004C68D8[], D_004C68E8[], D_004C68F8[], D_004C6908[], D_004C6918[], D_004C6928[], D_004C6938[];
extern char D_004C6948[], D_004C6958[], D_004C6968[], D_004C6978[], D_004C6988[], D_004C6998[], D_004C69A8[], D_004C69B8[], D_004C69C8[], D_004C69D8[], D_004C69E8[], D_004C69F8[];
extern char D_004C6A08[], D_004C6A18[], D_004C6A28[], D_004C6A38[], D_004C6A48[], D_004C6A58[], D_004C6A68[], D_004C6A78[], D_004C6A88[], D_004C6A98[], D_004C6AA8[], D_004C6AB8[];
extern char D_004C6AC8[], D_004C6AD8[], D_004C6AE8[], D_004C6AF8[], D_004C6B08[], D_004C6B18[], D_004C6B28[], D_004C6B38[], D_004C6B48[], D_004C6B58[], D_004C6B68[], D_004C6B78[];
extern char D_004C6B88[], D_004C6B98[], D_004C6BA8[], D_004C6BB8[], D_004C6BC8[], D_004C6BD8[], D_004C6BE8[], D_004C6BF8[], cOVState_FINAL_STANDINGS_chatSelectedColour[], D_004C8418[], D_004C8428[], D_004C8438[];
extern char D_004C8448[], D_004C8458[], D_004C8468[], D_004C8478[], D_004C8488[], D_004C8498[], D_004C84A8[], D_004C84B8[], D_004C84C8[], D_004C84D8[], D_004C84E8[], D_004C84F8[];
extern char D_004C8508[], D_004C8518[], D_004C8528[], D_004C8538[], D_004C8548[], D_004C8558[], D_004C8578[], D_004C8598[], D_004C85B8[], D_004C85D8[], D_004C85F8[], D_004C8608[];
extern char D_004C8618[], D_004C8628[], D_004C8638[], D_004C8658[], D_004C8678[], D_004C8688[], D_004C8698[], D_004C86A8[], D_004C86B8[], D_004C86C8[], D_004C86D8[], D_004C86E8[];
extern char D_004C86F8[], D_004C8708[], D_004C8718[], D_004C8728[], D_004C8738[], D_004C8748[], D_004C8758[], D_004C8768[], D_004C8778[], D_004C8788[], D_004C8798[], D_004C87A8[];
extern char D_004C87B8[], D_004C87C8[], D_004C87D8[], D_004C87E8[], D_004C87F8[], D_004C8818[], D_004C8838[], D_004C8858[], D_004C8878[], D_004C8888[], D_004C8898[], D_004C88A8[];
extern char D_004C88B8[], D_004C88C8[], D_004C88D8[], D_004C8940[], cOVTemplate_PauseMenu_selectedLockedColour[], cOVTemplate_PauseMenu_selectedColour[], cOVTemplate_PauseMenu_lockedColour[], cOVTemplate_PauseMenu_regularColour[], kMAPCOLOR_HIGHLIGHTED_LOCKED[], kMAPCOLOR_HIGHLIGHTED[], kMAPCOLOR_REGULAR_LOCKED[], kMAPCOLOR_REGULAR[];
extern char D_004C8B68[], D_004C8B78[], D_004C8B88[], D_004C8B98[], D_004C8BA8[], D_004C8BB8[], cOVState_PRIVATEMESSAGE_chatSelectedColour[];
extern char cHUDRadar_riderSlots_raw[] __asm__("cHUDRadar_riderSlots");
// The unit declares these later as colour structs; bind by asm label.
extern char D_004C8568_c[] __asm__("kTrickColourLevel1");
extern char D_004C8588_c[] __asm__("kTrickColourLevel2");
extern char D_004C85A8_c[] __asm__("kTrickColourLevel3");
extern char D_004C85C8_c[] __asm__("kTrickColourLevel4");
extern char D_004C85E8_c[] __asm__("kTrickColourLevel5");
extern char D_004C8648_c[] __asm__("cOVStateHUD1P_collectibleFlashColour");
extern char D_004C8668_c[] __asm__("kWipeoutRecoverFillColour");
extern char D_004C8808_c[] __asm__("kFinishResultsMsgColour");
extern char D_004C8828_c[] __asm__("D_004C8828");
extern char D_004C8848_c[] __asm__("D_004C8848");
extern char D_004C8868_c[] __asm__("D_004C8868");
extern sItem_FE messageCenter_messageTable_raw[] __asm__("messageCenter_messageTable");
extern sButton_FE gTextPictDB[];
extern sTexEntry_FE cHUDRadar_textureTable[];
extern sSlot_FE D_004A4ED0, D_004A4EE0, D_004A4EE8, D_004A4EF0, D_004A4EF8, D_004A4F00, D_004A4F08, D_004A4F10, D_004A4F18, D_004A4F20, D_004A4F28, D_004A4F30, D_004A4F38, D_004A4F40, D_004A4F48;
extern int D_004A4ED8;
extern int D_004A4EDC;
extern float D_004A4F50, D_004A4F54, D_004A4F58, D_004A4F5C;

extern "C" void __sti__all_in_one_fe_cpp(int init, int prio)
{
    if (prio == 0xFFFF && init != 0) {
        new (D_004C6888) sCol_FE(1.0f, 1.0f, 1.0f, 0.5f);
        new (D_004C6898) sCol_FE(0.4998680055141449f, 1.0f, 1.0f, 0.0f);
        new (D_004C68A8) sCol_FE(0.12951700389385223f, 1.0f, 1.0f, 0.0f);
        new (D_004C68B8) sCol_FE(0.22426900267601013f, 0.9402310252189636f, 0.5425059795379639f, 0.0004030000127386302f);
        new (D_004C68C8) sCol_FE(0.4652079939842224f, 0.32170501351356506f, 0.9943439960479736f, 0.0f);
        new (D_004C68D8) sCol_FE(0.17792600393295288f, 1.0f, 1.0f, 0.0f);
        new (D_004C68E8) sCol_FE(0.4411740005016327f, 0.41388601064682007f, 0.3211260139942169f, 0.4398239850997925f);
        new (D_004C68F8) sCol_FE(0.500997006893158f, 0.24849599599838257f, 1.0f, 1.0f);
        new (D_004C6908) sCol_FE(0.27687299251556396f, 0.6395620107650757f, 0.13423900306224823f, 0.0f);
        new (D_004C6918) sCol_FE(0.8936439752578735f, 0.5263469815254211f, 0.5051450133323669f, 0.8687300086021423f);
        new (D_004C6928) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C6938) sCol_FE(1.0f, 0.0f, 0.0f, 0.0f);
        new (D_004C6948) sCol_FE(1.0f, 0.550000011920929f, 0.5350000262260437f, 0.550000011920929f);
        new (D_004C6958) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C6968) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C6978) sCol_FE(1.0f, 0.0f, 0.0f, 0.0f);
        new (D_004C6988) sCol_FE(1.0f, 0.0f, 0.0f, 0.0f);
        new (D_004C6998) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C69A8) sCol_FE(1.0f, 0.5f, 1.0f, 0.5f);
        new (D_004C69B8) sCol_FE(1.0f, 0.5f, 1.0f, 0.5f);
        new (D_004C69C8) sCol_FE(1.0f, 0.5f, 1.0f, 0.5f);
        new (D_004C69D8) sCol_FE(1.0f, 0.7828119993209839f, 0.06171900033950806f, 0.03984399884939194f);
        new (D_004C69E8) sCol_FE(1.0f, 1.0f, 0.7988259792327881f, 0.0f);
        new (D_004C69F8) sCol_FE(0.9886710047721863f, 0.9230499863624573f, 0.34311699867248535f, 0.0f);
        new (D_004C6A08) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C6A18) sCol_FE(1.0f, 1.0f, 0.7976430058479309f, 0.0f);
        new (D_004C6A28) sCol_FE(1.0f, 0.9222670197486877f, 0.34179699420928955f, 0.0f);
        new (D_004C6A38) sCol_FE(1.0f, 0.7847639918327332f, 0.06054700165987015f, 0.04062499850988388f);
        new (D_004C6A48) sCol_FE(1.0f, 0.800000011920929f, 0.44999998807907104f, 1.0f);
        new (D_004C6A58) sCol_FE(1.0f, 0.3281260132789612f, 1.0f, 0.3539060056209564f);
        new (D_004C6A68) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C6A78) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C6A88) sCol_FE(1.0f, 0.8613290190696716f, 0.38124799728393555f, 0.0f);
        new (D_004C6A98) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C6AA8) sCol_FE(1.0f, 0.3244380056858063f, 1.0f, 0.0f);
        new (D_004C6AB8) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C6AC8) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C6AD8) sCol_FE(0.7007060050964355f, 0.0f, 0.0f, 0.0f);
        new (D_004C6AE8) sCol_FE(1.0f, 0.7828530073165894f, 0.06140600144863129f, 0.04146299883723259f);
        new (D_004C6AF8) sCol_FE(1.0f, 0.32487601041793823f, 1.0f, 0.35280099511146545f);
        new (D_004C6B08) sCol_FE(1.0f, 1.0f, 0.7977359890937805f, 0.0f);
        new (D_004C6B18) sCol_FE(1.0f, 0.4937489926815033f, 1.0f, 0.49179700016975403f);
        new (D_004C6B28) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C6B38) sCol_FE(1.0f, 0.800000011920929f, 1.0f, 0.800000011920929f);
        new (D_004C6B48) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C6B58) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C6B68) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C6B78) sCol_FE(1.0f, 0.3273420035839081f, 1.0f, 0.35390499234199524f);
        new (D_004C6B88) sCol_FE(1.0f, 1.0f, 0.061000000685453415f, 0.039000000804662704f);
        new (D_004C6B98) sCol_FE(1.0f, 1.0f, 0.7999979853630066f, 0.0f);
        new (D_004C6BA8) sCol_FE(1.0f, 0.9589840173721313f, 0.6143789887428284f, 0.0f);
        new (D_004C6BB8) sCol_FE(1.0f, 0.9285150170326233f, 0.3399839997291565f, 0.0f);
        new (D_004C6BC8) sCol_FE(1.0f, 0.8738250136375427f, 0.24931700527668f, 0.017578000202775f);
        new (D_004C6BD8) sCol_FE(1.0f, 0.7843739986419678f, 0.06132800132036209f, 0.03945299983024597f);
        new (D_004C6BE8) sCol_FE(1.0f, 0.0f, 1.0f, 0.0f);
        new (D_004C6BF8) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        {
            sItem_FE* p = messageCenter_messageTable_raw;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.group = 1; t.category = 3; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474EF8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 1; t.group = 1; t.category = 3; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F10); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 2; t.group = 1; t.category = 3; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F28); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 3; t.group = 1; t.category = 5; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F40); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 4; t.group = 1; t.category = 5; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F58); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 5; t.group = 1; t.category = 5; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F70); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 6; t.group = 2; t.category = 7; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F88); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 7; t.group = 2; t.category = 7; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474FA0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 8; t.group = 2; t.category = 7; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474FB8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 9; t.group = 2; t.category = 4; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474FD0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 10; t.group = 2; t.category = 4; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474FE8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 11; t.group = 2; t.category = 4; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475000); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 12; t.group = 3; t.category = 8; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475018); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 13; t.group = 3; t.category = 8; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475030); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 14; t.group = 3; t.category = 8; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475048); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 15; t.group = 3; t.category = 6; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475060); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 16; t.group = 3; t.category = 6; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475078); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 17; t.group = 3; t.category = 6; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475090); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 18; t.group = 4; t.category = 3; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474EF8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 19; t.group = 4; t.category = 3; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F10); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 20; t.group = 4; t.category = 3; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F28); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 21; t.group = 4; t.category = 5; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F40); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 22; t.group = 4; t.category = 5; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F58); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 23; t.group = 4; t.category = 5; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F70); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 24; t.group = 5; t.category = 7; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474F88); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 25; t.group = 5; t.category = 7; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474FA0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 26; t.group = 5; t.category = 7; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474FB8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 27; t.group = 5; t.category = 4; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474FD0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 28; t.group = 5; t.category = 4; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00474FE8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 29; t.group = 5; t.category = 4; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475000); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 30; t.group = 6; t.category = 8; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475018); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 31; t.group = 6; t.category = 8; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475030); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 32; t.group = 6; t.category = 8; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475048); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 33; t.group = 6; t.category = 6; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475060); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 34; t.group = 6; t.category = 6; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475078); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 35; t.group = 6; t.category = 6; t.nameHash = GetHashValue32(D_00474EE0); t.descHash = GetHashValue32(D_00475090); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 36; t.group = 7; t.category = 12; t.nameHash = GetHashValue32(D_004750A8); t.descHash = GetHashValue32(D_004750A8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 37; t.group = 7; t.category = 10; t.nameHash = GetHashValue32(D_004750C0); t.descHash = GetHashValue32(D_004750D8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 38; t.group = 7; t.category = 10; t.nameHash = GetHashValue32(D_004750F0); t.descHash = GetHashValue32(D_00475108); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 39; t.group = 7; t.category = 10; t.nameHash = GetHashValue32(D_00475120); t.descHash = GetHashValue32(D_00475130); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 40; t.group = 7; t.category = 10; t.nameHash = GetHashValue32(D_00475140); t.descHash = GetHashValue32(D_00475158); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 41; t.group = 7; t.category = 10; t.nameHash = GetHashValue32(D_00475170); t.descHash = GetHashValue32(D_00475188); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 42; t.group = 7; t.category = 10; t.nameHash = GetHashValue32(D_004751A0); t.descHash = GetHashValue32(D_004751B8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 43; t.group = 7; t.category = 10; t.nameHash = GetHashValue32(D_004751D0); t.descHash = GetHashValue32(D_004751E0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 44; t.group = 7; t.category = 10; t.nameHash = GetHashValue32(D_004751F0); t.descHash = GetHashValue32(D_00475200); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 45; t.group = 7; t.category = 10; t.nameHash = GetHashValue32(D_00475210); t.descHash = GetHashValue32(D_00475220); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 46; t.group = 7; t.category = 10; t.nameHash = GetHashValue32(D_00475230); t.descHash = GetHashValue32(D_00475248); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 47; t.group = 8; t.category = 12; t.nameHash = GetHashValue32(D_00475260); t.descHash = GetHashValue32(D_00475260); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 48; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_00475278); t.descHash = GetHashValue32(D_00475288); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 49; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_00475298); t.descHash = GetHashValue32(D_004752A8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 50; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_004752B8); t.descHash = GetHashValue32(D_004752D0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 51; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_004752E8); t.descHash = GetHashValue32(D_00475300); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 52; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_00475318); t.descHash = GetHashValue32(D_00475330); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 53; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_00475348); t.descHash = GetHashValue32(D_00475358); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 54; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_00475368); t.descHash = GetHashValue32(D_00475378); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 55; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_00475388); t.descHash = GetHashValue32(D_00475398); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 56; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_004753A8); t.descHash = GetHashValue32(D_004753C0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 57; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_004753D8); t.descHash = GetHashValue32(D_004753E8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 58; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_004753F8); t.descHash = GetHashValue32(D_00475408); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 59; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_00475418); t.descHash = GetHashValue32(D_00475428); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 60; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_00475438); t.descHash = GetHashValue32(D_00475450); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 61; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_00475468); t.descHash = GetHashValue32(D_00475480); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 62; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_00475498); t.descHash = GetHashValue32(D_004754B0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 63; t.group = 8; t.category = 10; t.nameHash = GetHashValue32(D_004754C8); t.descHash = GetHashValue32(D_004754D8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 64; t.group = 9; t.category = 12; t.nameHash = GetHashValue32(D_004754E8); t.descHash = GetHashValue32(D_004754E8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 65; t.group = 9; t.category = 10; t.nameHash = GetHashValue32(D_00475500); t.descHash = GetHashValue32(D_00475510); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 66; t.group = 9; t.category = 10; t.nameHash = GetHashValue32(D_00475520); t.descHash = GetHashValue32(D_00475538); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 67; t.group = 9; t.category = 10; t.nameHash = GetHashValue32(D_00475550); t.descHash = GetHashValue32(D_00475560); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 68; t.group = 9; t.category = 10; t.nameHash = GetHashValue32(D_00475570); t.descHash = GetHashValue32(D_00475588); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 69; t.group = 9; t.category = 10; t.nameHash = GetHashValue32(D_004755A0); t.descHash = GetHashValue32(D_004755B0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 70; t.group = 9; t.category = 10; t.nameHash = GetHashValue32(D_004755C0); t.descHash = GetHashValue32(D_004755D0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 71; t.group = 10; t.category = 12; t.nameHash = GetHashValue32(D_004755E0); t.descHash = GetHashValue32(D_004755E0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 72; t.group = 10; t.category = 10; t.nameHash = GetHashValue32(D_00475600); t.descHash = GetHashValue32(D_00475610); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 73; t.group = 10; t.category = 10; t.nameHash = GetHashValue32(D_00475620); t.descHash = GetHashValue32(D_00475630); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 74; t.group = 10; t.category = 10; t.nameHash = GetHashValue32(D_00475640); t.descHash = GetHashValue32(D_00475658); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 75; t.group = 10; t.category = 10; t.nameHash = GetHashValue32(D_00475670); t.descHash = GetHashValue32(D_00475680); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 76; t.group = 10; t.category = 10; t.nameHash = GetHashValue32(D_00475690); t.descHash = GetHashValue32(D_004756A8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 77; t.group = 11; t.category = 12; t.nameHash = GetHashValue32(D_004756C0); t.descHash = GetHashValue32(D_004756C0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 78; t.group = 11; t.category = 10; t.nameHash = GetHashValue32(D_004756D0); t.descHash = GetHashValue32(D_004756E0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 79; t.group = 11; t.category = 10; t.nameHash = GetHashValue32(D_004756F0); t.descHash = GetHashValue32(D_00475700); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 80; t.group = 11; t.category = 10; t.nameHash = GetHashValue32(D_00475710); t.descHash = GetHashValue32(D_00475720); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 81; t.group = 11; t.category = 10; t.nameHash = GetHashValue32(D_00475730); t.descHash = GetHashValue32(D_00475740); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 82; t.group = 11; t.category = 10; t.nameHash = GetHashValue32(D_00475750); t.descHash = GetHashValue32(D_00475760); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 83; t.group = 11; t.category = 10; t.nameHash = GetHashValue32(D_00475770); t.descHash = GetHashValue32(D_00475780); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 84; t.group = 11; t.category = 10; t.nameHash = GetHashValue32(D_00475790); t.descHash = GetHashValue32(D_004757A8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 85; t.group = 12; t.flag = 1; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004757D8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 86; t.group = 12; t.flag = 1; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004757E8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 87; t.group = 12; t.flag = 1; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004757F8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 88; t.group = 13; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475808); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 89; t.group = 13; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475818); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 90; t.group = 13; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475828); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 91; t.group = 14; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475838); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 92; t.group = 14; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475850); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 93; t.group = 14; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475868); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 94; t.group = 15; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475880); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 95; t.group = 15; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475890); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 96; t.group = 15; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004758A0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 97; t.group = 16; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004758B0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 98; t.group = 16; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004758C0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 99; t.group = 16; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004758D0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 100; t.group = 17; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004758E0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 101; t.group = 17; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004758F0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 102; t.group = 17; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475900); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 103; t.group = 18; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475910); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 104; t.group = 18; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475920); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 105; t.group = 18; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475930); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 106; t.group = 19; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475940); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 107; t.group = 19; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475950); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 108; t.group = 19; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475960); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 109; t.group = 20; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475970); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 110; t.group = 20; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475980); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 111; t.group = 20; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_00475990); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 112; t.group = 21; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004759A0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 113; t.group = 21; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004759B0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 114; t.group = 21; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(D_004757C0); t.descHash = GetHashValue32(D_004759C0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 115; t.group = 22; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_004759E8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 116; t.group = 22; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A00); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 117; t.group = 22; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A10); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 118; t.group = 22; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A28); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 119; t.group = 23; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A40); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 120; t.group = 23; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A58); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 121; t.group = 23; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A70); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 122; t.group = 23; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A88); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 123; t.group = 24; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A98); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 124; t.group = 24; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475AB0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 125; t.group = 24; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475AC0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 126; t.group = 24; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475AD8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 127; t.group = 25; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_004759E8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 128; t.group = 25; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A00); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 129; t.group = 25; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A10); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 130; t.group = 25; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A28); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 131; t.group = 26; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A40); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 132; t.group = 26; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A58); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 133; t.group = 26; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A70); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 134; t.group = 26; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A88); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 135; t.group = 27; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475A98); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 136; t.group = 27; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475AB0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 137; t.group = 27; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475AC0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 138; t.group = 27; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(D_004759D0); t.descHash = GetHashValue32(D_00475AD8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 139; t.group = 28; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475AF0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 140; t.group = 28; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475B08); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 141; t.group = 28; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475B20); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 142; t.group = 28; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475B38); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 143; t.group = 28; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475B50); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 144; t.group = 28; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475B68); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 145; t.group = 28; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475B80); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 146; t.group = 28; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475B98); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 147; t.group = 28; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475BB0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 148; t.group = 28; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475BC8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 149; t.group = 28; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475BE0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 150; t.group = 28; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475BF8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 151; t.group = 28; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475C10); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 152; t.group = 28; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475C28); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 153; t.group = 28; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475C40); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 154; t.group = 28; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475C58); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 155; t.group = 29; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475C70); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 156; t.group = 29; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475C88); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 157; t.group = 29; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475CA0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 158; t.group = 29; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475CB8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 159; t.group = 29; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475CD0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 160; t.group = 29; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475CE8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 161; t.group = 29; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475D00); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 162; t.group = 29; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475D18); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 163; t.group = 29; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475D30); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 164; t.group = 29; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475D48); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 165; t.group = 29; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475D60); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 166; t.group = 29; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475D78); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 167; t.group = 29; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475D90); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 168; t.group = 29; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475DA8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 169; t.group = 29; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475DC0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 170; t.group = 29; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475DD8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 171; t.group = 30; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475DF0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 172; t.group = 30; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475E08); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 173; t.group = 30; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475E20); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 174; t.group = 30; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475E38); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 175; t.group = 30; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475E50); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 176; t.group = 30; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475E68); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 177; t.group = 30; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475E80); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 178; t.group = 30; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475E98); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 179; t.group = 30; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475EB0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 180; t.group = 30; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475EC8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 181; t.group = 30; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475EE0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 182; t.group = 30; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475EF8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 183; t.group = 30; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475F10); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 184; t.group = 30; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475F28); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 185; t.group = 30; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475F40); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 186; t.group = 30; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475F58); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 187; t.group = 31; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475F70); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 188; t.group = 31; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475F88); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 189; t.group = 31; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475FA0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 190; t.group = 31; t.flag = 1; t.category = 6; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475FB8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 191; t.group = 31; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475FD0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 192; t.group = 31; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00475FE8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 193; t.group = 31; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476000); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 194; t.group = 31; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476018); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 195; t.group = 31; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476030); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 196; t.group = 31; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476048); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 197; t.group = 31; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476060); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 198; t.group = 31; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476078); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 199; t.group = 31; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476090); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 200; t.group = 31; t.flag = 1; t.category = 8; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004760A8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 201; t.group = 31; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004760C0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 202; t.group = 31; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004760D8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 203; t.group = 32; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004760F0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 204; t.group = 32; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476108); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 205; t.group = 32; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476120); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 206; t.group = 32; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476138); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 207; t.group = 32; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476150); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 208; t.group = 32; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476168); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 209; t.group = 32; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476180); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 210; t.group = 32; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476198); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 211; t.group = 32; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004761B0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 212; t.group = 32; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004761C8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 213; t.group = 32; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004761E0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 214; t.group = 32; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004761F8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 215; t.group = 32; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476210); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 216; t.group = 32; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476228); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 217; t.group = 32; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476240); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 218; t.group = 32; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476258); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 219; t.group = 33; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476270); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 220; t.group = 33; t.flag = 1; t.category = 2; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476288); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 221; t.group = 33; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004762A0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 222; t.group = 33; t.flag = 1; t.category = 5; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004762B8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 223; t.group = 33; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004762D0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 224; t.group = 33; t.flag = 1; t.category = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004762E8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 225; t.group = 33; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476300); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 226; t.group = 33; t.flag = 1; t.category = 3; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476318); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 227; t.group = 33; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476330); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 228; t.group = 33; t.flag = 1; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476348); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 229; t.group = 33; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476360); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 230; t.group = 33; t.flag = 1; t.category = 7; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476378); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 231; t.group = 33; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_00476390); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 232; t.group = 33; t.flag = 1; t.category = 9; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004763A8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 233; t.group = 33; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004763C0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 234; t.group = 33; t.flag = 1; t.category = 4; t.nameHash = GetHashValue32(str_kT_TITLERivalChallenge); t.descHash = GetHashValue32(D_004763D8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 235; t.group = 34; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_00476410); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 236; t.group = 34; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_00476428); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 237; t.group = 35; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_00476440); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 238; t.group = 35; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_00476458); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 239; t.group = 36; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_00476470); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 240; t.group = 36; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_00476488); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 241; t.group = 37; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_004764A0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 242; t.group = 37; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_004764B8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 243; t.group = 38; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_004764D0); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 244; t.group = 38; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_004764E8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 245; t.group = 39; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_00476500); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 246; t.group = 39; t.category = 11; t.nameHash = GetHashValue32(D_004763F0); t.descHash = GetHashValue32(D_00476518); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 247; t.group = 52; t.flag = 1; t.category = 11; t.nameHash = GetHashValue32(D_00476530); t.descHash = GetHashValue32(D_00476548); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 248; t.group = 53; t.flag = 1; t.category = 11; t.nameHash = GetHashValue32(D_00476530); t.descHash = GetHashValue32(D_00476548); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 249; t.group = 54; t.flag = 1; t.category = 11; t.nameHash = GetHashValue32(D_00476530); t.descHash = GetHashValue32(D_00476568); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 250; t.group = 55; t.flag = 1; t.category = 11; t.nameHash = GetHashValue32(D_00476530); t.descHash = GetHashValue32(D_00476568); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 251; t.group = 56; t.flag = 1; t.category = 11; t.nameHash = GetHashValue32(D_00476530); t.descHash = GetHashValue32(D_00476588); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 252; t.group = 57; t.flag = 1; t.category = 11; t.nameHash = GetHashValue32(D_00476530); t.descHash = GetHashValue32(D_00476598); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 253; t.group = 58; t.flag = 1; t.category = 11; t.nameHash = GetHashValue32(D_00476530); t.descHash = GetHashValue32(D_004765A8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 254; t.group = 59; t.flag = 1; t.category = 11; t.nameHash = GetHashValue32(D_00476530); t.descHash = GetHashValue32(D_004765B8); new (p) sItem_FE(t); }
            p++;
            { sItem_FE t; func_00416210(&t, 0, sizeof(sItem_FE)); t.id = 255; t.group = 60; t.flag = 1; t.category = 11; t.nameHash = GetHashValue32(D_00476530); t.descHash = GetHashValue32(D_004765C8); new (p) sItem_FE(t); }
            p++;
        }
        new (&D_004A4ED0) sSlot_FE(-1);
        D_004A4EDC = 0;
        D_004A4ED8 = 0;
        new (&D_004A4EE0) sSlot_FE(0);
        new (&D_004A4EE8) sSlot_FE(1);
        new (&D_004A4EF0) sSlot_FE(2);
        new (&D_004A4EF8) sSlot_FE(3);
        new (&D_004A4F00) sSlot_FE(4);
        new (&D_004A4F08) sSlot_FE(5);
        new (&D_004A4F10) sSlot_FE(6);
        new (&D_004A4F18) sSlot_FE(7);
        new (&D_004A4F20) sSlot_FE(8);
        new (&D_004A4F28) sSlot_FE(9);
        new (&D_004A4F30) sSlot_FE(10);
        new (&D_004A4F38) sSlot_FE(11);
        new (&D_004A4F40) sSlot_FE(12);
        new (&D_004A4F48) sSlot_FE(13);
        new (cOVState_FINAL_STANDINGS_chatSelectedColour) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C8418) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C8428) sCol_FE(*(sCol_FE*)D_004C6A18);
        new (D_004C8438) sCol_FE(1.0f, 0.0f, 1.0f, 1.0f);
        new (D_004C8448) sCol_FE(*(sCol_FE*)D_004C6A28);
        new (D_004C8458) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C8468) sCol_FE(*(sCol_FE*)D_004C6A38);
        new (D_004C8478) sCol_FE(1.0f, 0.800000011920929f, 0.44999998807907104f, 1.0f);
        new (D_004C8488) sCol_FE(*(sCol_FE*)D_004C6A48);
        new (D_004C8498) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C84A8) sCol_FE(*(sCol_FE*)D_004C6A08);
        new (D_004C84B8) sCol_FE(1.0f, 0.0f, 1.0f, 0.0f);
        new (D_004C84C8) sCol_FE(*(sCol_FE*)D_004C69E8);
        new (D_004C84D8) sCol_FE(1.0f, 1.0f, 1.0f, 0.0f);
        new (D_004C84E8) sCol_FE(*(sCol_FE*)D_004C69F8);
        new (D_004C84F8) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C8508) sCol_FE(*(sCol_FE*)D_004C69D8);
        new (D_004C8518) sCol_FE(1.0f, 0.8500000238418579f, 1.0f, 0.8500000238418579f);
        new (D_004C8528) sCol_FE(*(sCol_FE*)D_004C6B78);
        new (D_004C8538) sCol_FE(1.0f, 1.0f, 0.061000000685453415f, 0.039000000804662704f);
        new (D_004C8548) sCol_FE(*(sCol_FE*)D_004C6B88);
        new (D_004C8558) sCol_FE(1.0f, 1.0f, 1.0f, 0.0f);
        new (D_004C8568_c) sCol_FE(*(sCol_FE*)D_004C6B98);
        new (D_004C8578) sCol_FE(1.0f, 1.0f, 0.800000011920929f, 0.0f);
        new (D_004C8588_c) sCol_FE(*(sCol_FE*)D_004C6BA8);
        new (D_004C8598) sCol_FE(1.0f, 1.0f, 0.4000000059604645f, 0.0f);
        new (D_004C85A8_c) sCol_FE(*(sCol_FE*)D_004C6BB8);
        new (D_004C85B8) sCol_FE(1.0f, 1.0f, 0.20000000298023224f, 0.0f);
        new (D_004C85C8_c) sCol_FE(*(sCol_FE*)D_004C6BC8);
        new (D_004C85D8) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C85E8_c) sCol_FE(*(sCol_FE*)D_004C6BD8);
        new (D_004C85F8) sCol_FE(1.0f, 0.0f, 1.0f, 0.0f);
        new (D_004C8608) sCol_FE(*(sCol_FE*)D_004C6BE8);
        new (D_004C8618) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C8628) sCol_FE(*(sCol_FE*)D_004C6B58);
        new (D_004C8638) sCol_FE(1.0f, 0.0f, 1.0f, 1.0f);
        new (D_004C8648_c) sCol_FE(*(sCol_FE*)D_004C6A58);
        new (D_004C8658) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C8668_c) sCol_FE(*(sCol_FE*)D_004C6BF8);
        new (D_004C8678) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C8688) sCol_FE(*(sCol_FE*)D_004C6B68);
        new (D_004C8698) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C86A8) sCol_FE(*(sCol_FE*)D_004C6988);
        new (D_004C86B8) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C86C8) sCol_FE(*(sCol_FE*)D_004C6998);
        new (D_004C86D8) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C86E8) sCol_FE(*(sCol_FE*)D_004C6978);
        new (D_004C86F8) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C8708) sCol_FE(*(sCol_FE*)D_004C6B18);
        new (D_004C8718) sCol_FE(1.0f, 0.5f, 1.0f, 0.5f);
        new (D_004C8728) sCol_FE(*(sCol_FE*)D_004C69B8);
        new (D_004C8738) sCol_FE(1.0f, 0.5f, 1.0f, 0.5f);
        new (D_004C8748) sCol_FE(*(sCol_FE*)D_004C69A8);
        new (D_004C8758) sCol_FE(1.0f, 0.5f, 1.0f, 0.5f);
        new (D_004C8768) sCol_FE(*(sCol_FE*)D_004C69C8);
        new (D_004C8778) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C8788) sCol_FE(*(sCol_FE*)D_004C6A98);
        new (D_004C8798) sCol_FE(1.0f, 1.0f, 1.0f, 0.0f);
        new (D_004C87A8) sCol_FE(*(sCol_FE*)D_004C6A88);
        new (D_004C87B8) sCol_FE(0.699999988079071f, 0.0f, 0.0f, 0.0f);
        new (D_004C87C8) sCol_FE(*(sCol_FE*)D_004C6AD8);
        new (D_004C87D8) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C87E8) sCol_FE(*(sCol_FE*)D_004C6A78);
        new (D_004C87F8) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C8808_c) sCol_FE(*(sCol_FE*)D_004C6A68);
        new (D_004C8818) sCol_FE(1.0f, 0.0f, 1.0f, 0.0f);
        new (D_004C8828_c) sCol_FE(*(sCol_FE*)D_004C6AA8);
        new (D_004C8838) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C8848_c) sCol_FE(*(sCol_FE*)D_004C6AC8);
        new (D_004C8858) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C8868_c) sCol_FE(*(sCol_FE*)D_004C6AB8);
        new (D_004C8878) sCol_FE(1.0f, 0.0f, 1.0f, 0.0f);
        new (D_004C8888) sCol_FE(*(sCol_FE*)D_004C6AF8);
        new (D_004C8898) sCol_FE(1.0f, 1.0f, 1.0f, 0.0f);
        new (D_004C88A8) sCol_FE(*(sCol_FE*)D_004C6B08);
        new (D_004C88B8) sCol_FE(1.0f, 1.0f, 0.0f, 0.0f);
        new (D_004C88C8) sCol_FE(*(sCol_FE*)D_004C6AE8);
        new (D_004C88D8) sNames26_FE;
        new (D_004C8940) sNames15_FE;
        {
            sButton_FE t;
            func_00416210(&t, 0, sizeof(sButton_FE));
            t.nameHash = GetHashValue32(D_004A27E0);
            t.textHash = GetHashValue32(D_004A27E8);
            t.pos = sV2_FE(21.0f, 20.0f);
            t.size = sV2_FE(0.0f, 0.0f);
            t.offs = sV2_FE(0.0f, 0.0f);
            new (&gTextPictDB[0]) sButton_FE(t);
            func_00416210(&t, 0, sizeof(sButton_FE));
            t.nameHash = GetHashValue32(D_004A27F0);
            t.textHash = GetHashValue32(D_00476640);
            t.pos = sV2_FE(21.0f, 20.0f);
            t.size = sV2_FE(0.0f, 0.0f);
            t.offs = sV2_FE(0.0f, 0.0f);
            new (&gTextPictDB[1]) sButton_FE(t);
            func_00416210(&t, 0, sizeof(sButton_FE));
            t.nameHash = GetHashValue32(D_004A27F8);
            t.textHash = GetHashValue32(D_00476810);
            t.pos = sV2_FE(20.0f, 20.0f);
            t.size = sV2_FE(0.0f, 0.0f);
            t.offs = sV2_FE(0.0f, 0.0f);
            new (&gTextPictDB[2]) sButton_FE(t);
            func_00416210(&t, 0, sizeof(sButton_FE));
            t.nameHash = GetHashValue32(D_004A2800);
            t.textHash = GetHashValue32(D_00476820);
            t.pos = sV2_FE(21.0f, 20.0f);
            t.size = sV2_FE(0.0f, 0.0f);
            t.offs = sV2_FE(0.0f, 0.0f);
            new (&gTextPictDB[3]) sButton_FE(t);
            func_00416210(&t, 0, sizeof(sButton_FE));
            t.nameHash = GetHashValue32(D_004A2808);
            t.textHash = GetHashValue32(D_004A2810);
            t.pos = sV2_FE(28.0f, 16.0f);
            t.size = sV2_FE(0.0f, 0.0f);
            t.offs = sV2_FE(0.0f, 0.0f);
            new (&gTextPictDB[4]) sButton_FE(t);
            func_00416210(&t, 0, sizeof(sButton_FE));
            t.nameHash = GetHashValue32(D_004A2818);
            t.textHash = GetHashValue32(D_004A2820);
            t.pos = sV2_FE(28.0f, 16.0f);
            t.size = sV2_FE(0.0f, 0.0f);
            t.offs = sV2_FE(0.0f, 0.0f);
            new (&gTextPictDB[5]) sButton_FE(t);
            func_00416210(&t, 0, sizeof(sButton_FE));
            t.nameHash = GetHashValue32(D_004A2828);
            t.textHash = GetHashValue32(D_004A2830);
            t.pos = sV2_FE(28.0f, 16.0f);
            t.size = sV2_FE(0.0f, 0.0f);
            t.offs = sV2_FE(0.0f, 0.0f);
            new (&gTextPictDB[6]) sButton_FE(t);
            func_00416210(&t, 0, sizeof(sButton_FE));
            t.nameHash = GetHashValue32(D_004A2838);
            t.textHash = GetHashValue32(D_004A2840);
            t.pos = sV2_FE(28.0f, 16.0f);
            t.size = sV2_FE(0.0f, 0.0f);
            t.offs = sV2_FE(0.0f, 0.0f);
            new (&gTextPictDB[7]) sButton_FE(t);
            func_00416210(&t, 0, sizeof(sButton_FE));
            t.nameHash = GetHashValue32(D_004A2848);
            t.textHash = GetHashValue32(D_004A27E8);
            t.pos = sV2_FE(21.0f, 20.0f);
            t.size = sV2_FE(0.0f, 0.0f);
            t.offs = sV2_FE(0.0f, 0.0f);
            new (&gTextPictDB[8]) sButton_FE(t);
            func_00416210(&t, 0, sizeof(sButton_FE));
            t.pos = sV2_FE(0.0f, 0.0f);
            t.size = sV2_FE(0.0f, 0.0f);
            t.offs = sV2_FE(0.0f, 0.0f);
            new (&gTextPictDB[9]) sButton_FE(t);
        }
        new (cOVTemplate_PauseMenu_selectedLockedColour) sCol_FE(1.0f, 0.6499999761581421f, 0.6499999761581421f, 0.6499999761581421f);
        new (cOVTemplate_PauseMenu_selectedColour) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (cOVTemplate_PauseMenu_lockedColour) sCol_FE(1.0f, 0.30000001192092896f, 0.30000001192092896f, 0.30000001192092896f);
        new (cOVTemplate_PauseMenu_regularColour) sCol_FE(1.0f, 0.0f, 0.0f, 0.0f);
        D_004A4F50 = 0.699999988079071f;
        D_004A4F54 = 0.699999988079071f;
        D_004A4F58 = 0.699999988079071f;
        D_004A4F5C = 0.699999988079071f;
        new (kMAPCOLOR_HIGHLIGHTED_LOCKED) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (kMAPCOLOR_HIGHLIGHTED) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (kMAPCOLOR_REGULAR_LOCKED) sCol_FE(1.0f, 0.0f, 0.0f, 0.0f);
        new (kMAPCOLOR_REGULAR) sCol_FE(1.0f, 0.0f, 0.0f, 0.0f);
        new (D_004C8B68) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
        new (D_004C8B78) sCol_FE(*(sCol_FE*)D_004C6B28);
        new (D_004C8B88) sCol_FE(1.0f, 0.800000011920929f, 1.0f, 0.800000011920929f);
        new (D_004C8B98) sCol_FE(*(sCol_FE*)D_004C6B38);
        new (D_004C8BA8) sCol_FE(1.0f, 1.0f, ((sCol_FE*)cOVTemplate_PauseMenu_regularColour)->g, ((sCol_FE*)cOVTemplate_PauseMenu_regularColour)->g);
        new (D_004C8BB8) sCol_FE(*(sCol_FE*)D_004C6B48);
        {
            int* p = (int*)cHUDRadar_riderSlots_raw;
            int n = 5;
            do {
                func_0021CB70(p);
                p += 6;
            } while (--n != -1);
        }
        { sTexEntry_FE t; func_00416210(&t, 0, sizeof(sTexEntry_FE)); t.name = GetHashValue32(D_00476830); t.w = 8.0f; t.h = 8.0f; new (&cHUDRadar_textureTable[0]) sTexEntry_FE(t); }
        { sTexEntry_FE t; func_00416210(&t, 0, sizeof(sTexEntry_FE)); t.name = GetHashValue32(D_00476840); t.w = 43.0f; t.h = 23.0f; new (&cHUDRadar_textureTable[1]) sTexEntry_FE(t); }
        { sTexEntry_FE t; func_00416210(&t, 0, sizeof(sTexEntry_FE)); t.name = GetHashValue32(D_00476850); t.w = 30.0f; t.h = 18.0f; new (&cHUDRadar_textureTable[2]) sTexEntry_FE(t); }
        { sTexEntry_FE t; func_00416210(&t, 0, sizeof(sTexEntry_FE)); t.name = GetHashValue32(D_00476860); t.w = 24.0f; t.h = 15.0f; new (&cHUDRadar_textureTable[3]) sTexEntry_FE(t); }
        { sTexEntry_FE t; func_00416210(&t, 0, sizeof(sTexEntry_FE)); t.name = GetHashValue32(D_004A2850); t.w = 20.0f; t.h = 12.0f; new (&cHUDRadar_textureTable[4]) sTexEntry_FE(t); }
        { sTexEntry_FE t; func_00416210(&t, 0, sizeof(sTexEntry_FE)); t.name = GetHashValue32(D_00476870); t.w = 40.0f; t.h = 8.0f; new (&cHUDRadar_textureTable[5]) sTexEntry_FE(t); }
        { sTexEntry_FE t; func_00416210(&t, 0, sizeof(sTexEntry_FE)); t.name = GetHashValue32(D_004A2858); t.w = 40.0f; t.h = 8.0f; new (&cHUDRadar_textureTable[6]) sTexEntry_FE(t); }
        { sTexEntry_FE t; func_00416210(&t, 0, sizeof(sTexEntry_FE)); t.name = GetHashValue32(D_00476870); t.w = 40.0f; t.h = 8.0f; new (&cHUDRadar_textureTable[7]) sTexEntry_FE(t); }
        { sTexEntry_FE t; func_00416210(&t, 0, sizeof(sTexEntry_FE)); t.name = GetHashValue32(D_00476880); t.w = 17.0f; t.h = 24.0f; new (&cHUDRadar_textureTable[8]) sTexEntry_FE(t); }
        { sTexEntry_FE t; func_00416210(&t, 0, sizeof(sTexEntry_FE)); t.name = GetHashValue32(D_00476890); t.w = 14.0f; t.h = 19.0f; new (&cHUDRadar_textureTable[9]) sTexEntry_FE(t); }
        { sTexEntry_FE t; func_00416210(&t, 0, sizeof(sTexEntry_FE)); t.name = GetHashValue32(D_004768A0); t.w = 14.0f; t.h = 19.0f; new (&cHUDRadar_textureTable[10]) sTexEntry_FE(t); }
        new (cOVState_PRIVATEMESSAGE_chatSelectedColour) sCol_FE(1.0f, 1.0f, 1.0f, 1.0f);
    }
}
