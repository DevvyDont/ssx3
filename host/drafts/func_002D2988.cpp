#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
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

extern int kNullNameField_util;
extern int kNullNameField_util_word1;
CFM_SAV_DECLARE(util)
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
extern sColor_2988 kBoxSelectedColor_view __asm__("kBoxSelectedColor");
extern sColor_2988 kBoxUnselectedColor_view __asm__("kBoxUnselectedColor");
extern sVec3_2988 kTextSelectedColor;
extern sVec3_2988 kTextUnselectedColor;
extern sColor_2988 kGraphBackColor;
extern sColor_2988 kGraphLineColor;
extern sColor_2988 kGraphCursorColor;
WPR_DECLARE(util)

extern "C" void func_002D2988(int initialize, int priority)
{
    if (priority == 0xFFFF && initialize != 0) {
        CFM_SAV_CONSTRUCT(util);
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
        new (&kBoxSelectedColor_view) sColor_2988(0.20000000298023224f, 0.699999988079071f, 0.699999988079071f, 1.399999976158142f);
        new (&kBoxUnselectedColor_view) sColor_2988(0.30000001192092896f, 0.5f, 0.5f, 1.0f);
        new (&kTextSelectedColor) sVec3_2988(0.5f, 1.9700000286102295f, 0.30000001192092896f);
        new (&kTextUnselectedColor) sVec3_2988(1.2000000476837158f, 1.2000000476837158f, 0.6000000238418579f);
        new (&kGraphBackColor) sColor_2988(1.0f, 0.6000000238418579f, 0.6000000238418579f, 0.8999999761581421f);
        new (&kGraphLineColor) sColor_2988(1.0f, 0.0f, 0.0f, 0.0f);
        new (&kGraphCursorColor) sColor_2988(1.0f, 0.8999999761581421f, 0.8999999761581421f, 0.4000000059604645f);
        kNullNameField_util = 0;
        kNullNameField_util_word1 = 0;
        WPR_CONSTRUCT(util);
    }
}
