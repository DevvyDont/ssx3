struct sColor_2988 {
    void* operator new(unsigned int, void* p) { return p; }
    float r, g, b, a;
    sColor_2988(float ar, float ag, float ab, float aa) : r(ar), g(ag), b(ab), a(aa) {}
};

// 8-float table (four (x, y) pairs).
struct sCurve_2988 {
    void* operator new(unsigned int, void* p) { return p; }
    float v[8];
    sCurve_2988(float a0, float a1, float a2, float a3, float a4, float a5, float a6, float a7)
    {
        v[0] = a0;
        v[1] = a1;
        v[2] = a2;
        v[3] = a3;
        v[4] = a4;
        v[5] = a5;
        v[6] = a6;
        v[7] = a7;
    }
};

struct sVec3_2988 {
    void* operator new(unsigned int, void* p) { return p; }
    float x, y, z;
    sVec3_2988(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
};

struct sSlot_2988 {
    void* operator new(unsigned int, void* p) { return p; }
    unsigned a : 8;
    unsigned b : 24;
    int c;
    sSlot_2988(int n) { a = n; b = n; }
};

extern int D_004A5448;
extern int D_004A544C;
extern sColor_2988 D_004D4DA0;
extern sColor_2988 D_004D4DB0;
extern sColor_2988 D_004D4DC0;
extern sColor_2988 D_004D4DD0;
extern sColor_2988 D_004D4DE0;
extern sColor_2988 D_004D4DF0;
extern sColor_2988 D_004D4E00;
extern sColor_2988 D_004D4E10;
extern sColor_2988 D_004D4E20;
extern sColor_2988 D_004D4E30;
extern sColor_2988 D_004D4E40;
extern sColor_2988 D_004D4E50;
extern sColor_2988 D_004D4E60;
extern sColor_2988 D_004D4E70;
extern sColor_2988 D_004D4E80;
extern sColor_2988 D_004D4E90;
extern sColor_2988 D_004D4EA0;
extern sColor_2988 D_004D4EB0;
extern sColor_2988 D_004D4EC0;
extern sColor_2988 D_004D4ED0;
extern sColor_2988 D_004D4EE0;
extern sColor_2988 D_004D4EF0;
extern sColor_2988 D_004D4F00;
extern sColor_2988 D_004D4F10;
extern sColor_2988 D_004D4F20;
extern sColor_2988 D_004D4F30;
extern sColor_2988 D_004D4F40;
extern sColor_2988 D_004D4F50;
extern sColor_2988 D_004D4F60;
extern sColor_2988 D_004D4F70;
extern sColor_2988 D_004D4F80;
extern sColor_2988 D_004D4F90;
extern sColor_2988 D_004D4FA0;
extern sColor_2988 D_004D4FB0;
extern sColor_2988 D_004D4FC0;
extern sColor_2988 D_004D4FD0;
extern sColor_2988 D_004D4FE0;
extern sColor_2988 D_004D4FF0;
extern sColor_2988 D_004D5000;
extern sColor_2988 D_004D5010;
extern sColor_2988 D_004D5020;
extern sColor_2988 D_004D5030;
extern sColor_2988 D_004D5040;
extern sColor_2988 D_004D5050;
extern sColor_2988 D_004D5060;
extern sColor_2988 D_004D5070;
extern sColor_2988 D_004D5080;
extern sColor_2988 D_004D5090;
extern sColor_2988 D_004D50A0;
extern sColor_2988 D_004D50B0;
extern sColor_2988 D_004D50C0;
extern sColor_2988 D_004D50D0;
extern sColor_2988 D_004D50E0;
extern sColor_2988 D_004D50F0;
extern sColor_2988 D_004D5100;
extern sColor_2988 D_004D5110;
extern sCurve_2988 D_004D5120;
extern sCurve_2988 D_004D5140;
extern sCurve_2988 D_004D5160;
extern sCurve_2988 D_004D5180;
extern sCurve_2988 D_004D51A0;
extern sCurve_2988 D_004D51C0;
extern sCurve_2988 D_004D51E0;
extern sCurve_2988 D_004D5200;
extern sCurve_2988 D_004D5220;
extern sCurve_2988 D_004D5240;
extern sCurve_2988 D_004D5260;
extern sCurve_2988 D_004D5280;
extern sCurve_2988 D_004D52A0;
extern sCurve_2988 D_004D52C0;
extern sCurve_2988 D_004D52E0;
extern sCurve_2988 D_004D5300;
extern sCurve_2988 D_004D5320;
extern sCurve_2988 D_004D5340;
extern sCurve_2988 D_004D5360;
extern sColor_2988 kBoxSelectedColor;
extern sColor_2988 kBoxUnselectedColor;
extern sVec3_2988 kTextSelectedColor;
extern sVec3_2988 kTextUnselectedColor;
extern sColor_2988 kGraphBackColor;
extern sColor_2988 kGraphLineColor;
extern sColor_2988 kGraphCursorColor;
extern sSlot_2988 D_004A5450;
extern sSlot_2988 D_004A5458;
extern sSlot_2988 D_004A5460;
extern sSlot_2988 D_004A5468;
extern sSlot_2988 D_004A5470;
extern sSlot_2988 D_004A5478;
extern sSlot_2988 D_004A5480;
extern sSlot_2988 D_004A5488;
extern sSlot_2988 D_004A5490;
extern sSlot_2988 D_004A5498;
extern sSlot_2988 D_004A54A0;
extern sSlot_2988 D_004A54A8;
extern sSlot_2988 D_004A54B0;
extern sSlot_2988 D_004A54B8;

extern "C" void func_002D2988(int initialize, int priority)
{
    if (priority == 0xFFFF && initialize != 0) {
        new (&D_004D4DA0) sColor_2988(1.0f, 1.0f, 1.0f, 0.5f);
        new (&D_004D4DB0) sColor_2988(0.4998680055141449f, 1.0f, 1.0f, 0.0f);
        new (&D_004D4DC0) sColor_2988(0.12951700389385223f, 1.0f, 1.0f, 0.0f);
        new (&D_004D4DD0) sColor_2988(0.22426900267601013f, 0.9402310252189636f, 0.5425059795379639f, 0.0004030000127386302f);
        new (&D_004D4DE0) sColor_2988(0.4652079939842224f, 0.32170501351356506f, 0.9943439960479736f, 0.0f);
        new (&D_004D4DF0) sColor_2988(0.17792600393295288f, 1.0f, 1.0f, 0.0f);
        new (&D_004D4E00) sColor_2988(0.4411740005016327f, 0.41388601064682007f, 0.3211260139942169f, 0.4398239850997925f);
        new (&D_004D4E10) sColor_2988(0.500997006893158f, 0.24849599599838257f, 1.0f, 1.0f);
        new (&D_004D4E20) sColor_2988(0.27687299251556396f, 0.6395620107650757f, 0.13423900306224823f, 0.0f);
        new (&D_004D4E30) sColor_2988(0.8936439752578735f, 0.5263469815254211f, 0.5051450133323669f, 0.8687300086021423f);
        new (&D_004D4E40) sColor_2988(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004D4E50) sColor_2988(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_004D4E60) sColor_2988(1.0f, 0.550000011920929f, 0.5350000262260437f, 0.550000011920929f);
        new (&D_004D4E70) sColor_2988(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004D4E80) sColor_2988(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004D4E90) sColor_2988(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_004D4EA0) sColor_2988(1.0f, 0.0f, 0.0f, 0.0f);
        new (&D_004D4EB0) sColor_2988(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004D4EC0) sColor_2988(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_004D4ED0) sColor_2988(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_004D4EE0) sColor_2988(1.0f, 0.5f, 1.0f, 0.5f);
        new (&D_004D4EF0) sColor_2988(1.0f, 0.7828119993209839f, 0.06171900033950806f, 0.03984399884939194f);
        new (&D_004D4F00) sColor_2988(1.0f, 1.0f, 0.7988259792327881f, 0.0f);
        new (&D_004D4F10) sColor_2988(0.9886710047721863f, 0.9230499863624573f, 0.34311699867248535f, 0.0f);
        new (&D_004D4F20) sColor_2988(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004D4F30) sColor_2988(1.0f, 1.0f, 0.7976430058479309f, 0.0f);
        new (&D_004D4F40) sColor_2988(1.0f, 0.9222670197486877f, 0.34179699420928955f, 0.0f);
        new (&D_004D4F50) sColor_2988(1.0f, 0.7847639918327332f, 0.06054700165987015f, 0.04062499850988388f);
        new (&D_004D4F60) sColor_2988(1.0f, 0.800000011920929f, 0.44999998807907104f, 1.0f);
        new (&D_004D4F70) sColor_2988(1.0f, 0.3281260132789612f, 1.0f, 0.3539060056209564f);
        new (&D_004D4F80) sColor_2988(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004D4F90) sColor_2988(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004D4FA0) sColor_2988(1.0f, 0.8613290190696716f, 0.38124799728393555f, 0.0f);
        new (&D_004D4FB0) sColor_2988(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004D4FC0) sColor_2988(1.0f, 0.3244380056858063f, 1.0f, 0.0f);
        new (&D_004D4FD0) sColor_2988(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004D4FE0) sColor_2988(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004D4FF0) sColor_2988(0.7007060050964355f, 0.0f, 0.0f, 0.0f);
        new (&D_004D5000) sColor_2988(1.0f, 0.7828530073165894f, 0.06140600144863129f, 0.04146299883723259f);
        new (&D_004D5010) sColor_2988(1.0f, 0.32487601041793823f, 1.0f, 0.35280099511146545f);
        new (&D_004D5020) sColor_2988(1.0f, 1.0f, 0.7977359890937805f, 0.0f);
        new (&D_004D5030) sColor_2988(1.0f, 0.4937489926815033f, 1.0f, 0.49179700016975403f);
        new (&D_004D5040) sColor_2988(1.0f, 1.0f, 1.0f, 1.0f);
        new (&D_004D5050) sColor_2988(1.0f, 0.800000011920929f, 1.0f, 0.800000011920929f);
        new (&D_004D5060) sColor_2988(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004D5070) sColor_2988(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004D5080) sColor_2988(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004D5090) sColor_2988(1.0f, 0.3273420035839081f, 1.0f, 0.35390499234199524f);
        new (&D_004D50A0) sColor_2988(1.0f, 1.0f, 0.061000000685453415f, 0.039000000804662704f);
        new (&D_004D50B0) sColor_2988(1.0f, 1.0f, 0.7999979853630066f, 0.0f);
        new (&D_004D50C0) sColor_2988(1.0f, 0.9589840173721313f, 0.6143789887428284f, 0.0f);
        new (&D_004D50D0) sColor_2988(1.0f, 0.9285150170326233f, 0.3399839997291565f, 0.0f);
        new (&D_004D50E0) sColor_2988(1.0f, 0.8738250136375427f, 0.24931700527668f, 0.017578000202775f);
        new (&D_004D50F0) sColor_2988(1.0f, 0.7843739986419678f, 0.06132800132036209f, 0.03945299983024597f);
        new (&D_004D5100) sColor_2988(1.0f, 0.0f, 1.0f, 0.0f);
        new (&D_004D5110) sColor_2988(1.0f, 1.0f, 0.0f, 0.0f);
        new (&D_004D5120) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5140) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5160) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5180) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D51A0) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D51C0) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D51E0) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5200) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5220) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5240) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5260) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5280) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D52A0) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D52C0) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D52E0) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5300) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5320) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5340) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&D_004D5360) sCurve_2988(0.0f, 0.004000000189989805f, 40.0f, 0.017000000923871994f, 80.0f, 0.03999999910593033f, 120.0f, 0.07000000029802322f);
        new (&kBoxSelectedColor) sColor_2988(0.20000000298023224f, 0.699999988079071f, 0.699999988079071f, 1.399999976158142f);
        new (&kBoxUnselectedColor) sColor_2988(0.30000001192092896f, 0.5f, 0.5f, 1.0f);
        new (&kTextSelectedColor) sVec3_2988(0.5f, 1.9700000286102295f, 0.30000001192092896f);
        new (&kTextUnselectedColor) sVec3_2988(1.2000000476837158f, 1.2000000476837158f, 0.6000000238418579f);
        new (&kGraphBackColor) sColor_2988(1.0f, 0.6000000238418579f, 0.6000000238418579f, 0.8999999761581421f);
        new (&kGraphLineColor) sColor_2988(1.0f, 0.0f, 0.0f, 0.0f);
        new (&kGraphCursorColor) sColor_2988(1.0f, 0.8999999761581421f, 0.8999999761581421f, 0.4000000059604645f);
        D_004A5448 = 0;
        D_004A544C = 0;
        new (&D_004A5450) sSlot_2988(0);
        new (&D_004A5458) sSlot_2988(1);
        new (&D_004A5460) sSlot_2988(2);
        new (&D_004A5468) sSlot_2988(3);
        new (&D_004A5470) sSlot_2988(4);
        new (&D_004A5478) sSlot_2988(5);
        new (&D_004A5480) sSlot_2988(6);
        new (&D_004A5488) sSlot_2988(7);
        new (&D_004A5490) sSlot_2988(8);
        new (&D_004A5498) sSlot_2988(9);
        new (&D_004A54A0) sSlot_2988(10);
        new (&D_004A54A8) sSlot_2988(11);
        new (&D_004A54B0) sSlot_2988(12);
        new (&D_004A54B8) sSlot_2988(13);
    }
}
