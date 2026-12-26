extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
#include "ai/ridermetrix.h"   /* host: cRiderMetrix::Totals for the point difference (pRider->mMetrix) */
#include "ai/computer.h"      /* host: cComputer -> its cRider (the opponent in a one-player race) */
#include "replay/replay.h"     /* host: cReplay::State (isCountdown_C3F8) */
#include "main/gameviewman.h"  /* host: cGameViewMan::m_uiNumView */
#include "main/gamemode.h"     /* host: cGameModeMan::uiPointTarget (the point goal) */
#include "wscript/wscriptman.h" /* host: the mission counters as members (the state base is at +4 on the host) */
#include "pc_hook.h"
// Declared in the unit when this draft was scored (renamed since; bound below).
extern "C" float func_00391FB0(void* self, const char* str, void* out, int n, float sx, float sy) __asm__("cFont_textExtent");
void func_001E91A8(void* self, void* a1) __asm__("getColour__C7tHUDDefR5tARGB");
void func_001E91D0(void* self, void* a1) __asm__("getColour__C7tHUDDefR8t4Vector");

// The types this draft was scored with (from the unit, which reads the classes now).
// HUD element layout record (0x24 bytes, const tables in .rodata).
struct sHudElem_9AD0 {
    short x, y;         // 0x00
    short w, h;         // 0x04
    float sx, sy;       // 0x08
    float col[4];       // 0x10
    char alignX;        // 0x20
    char alignY;        // 0x21
    char blend;         // 0x22
};
void getElemPos_9AD0(const sHudElem_9AD0* e, t2Vector* out) __asm__("getPos__C7tHUDDefR8t2Vector");
void getElemSize_9AD0(const sHudElem_9AD0* e, t2Vector* out, void* def) __asm__("getSize__C7tHUDDefR8t2VectorP15cTextureElement");
void getElemScale_9AD0(const sHudElem_9AD0* e, t2Vector* out) __asm__("getScale__C7tHUDDefR8t2Vector");

struct tARGB_9AD0 {
    float r, g, b, a;
    tARGB_9AD0() {}
    tARGB_9AD0(float r_, float g_, float b_, float a_) : r(r_), g(g_), b(b_), a(a_) {}
};

struct tRect_9AD0 {
    float x, y, w, h;
};

struct sRiderPanel {
    int aiIndex;        // 0x00
    int rider;          // 0x04
    char trophy[0x3C];  // 0x08
    int f44;            // 0x44
    float f48;          // 0x48
    float f4C;          // 0x4C
    int f50;            // 0x50
    tARGB_9AD0 col;     // 0x54
    float f64;          // 0x64
    float f68;          // 0x68
    int f6C;            // 0x6C
    float f70;          // 0x70
    int f74;            // 0x74
    float f78;          // 0x78
    int f7C;            // 0x7C
    int f80;            // 0x80
    int f84;            // 0x84
    int f88;            // 0x88
};

struct sSlot_9AD0 {
    int pad0[3];
    int id;
    int pad10[2];
};


struct sGameOpts_9AD0 {
    unsigned int flags;         // 0x000: bits 22-24 = language
    char pad[0x284];
};
extern sGameOpts_9AD0 cBEOptionInterface_mOption;

struct sScreenDim_9AD0 {
    float pixels;
};
// The HUD by its retail offsets; the unit's C reads cOVStateHUD1P's members.
struct sHUD1P {
    char pad0[0xC];
    int hash;                   // 0x00C
    char* engine;               // 0x010
    char pad14[0x48 - 0x14];
    sRiderPanel panels[2];      // 0x048
    int f160, f164, f168;       // 0x160
    float w16C, w170, w174, w178; // 0x16C
    int f17C, f180, f184, f188; // 0x17C
    unsigned f18C;              // 0x18C
    float f190;                 // 0x190
    int f194, f198;             // 0x194
    char pad19C[0x3A4 - 0x19C];
    int f3A4, f3A8;             // 0x3A4
    char pad3AC[0x3B4 - 0x3AC];
    unsigned f3B4;              // 0x3B4
    char pad3B8[0x3C0 - 0x3B8];
    float f3C0;                 // 0x3C0
    int f3C4, f3C8, f3CC;       // 0x3C4
    float f3D0;                 // 0x3D0
    char pad3D4[0x3E0 - 0x3D4];
    sSlot_9AD0 slots[3];        // 0x3E0
    int bank428;                // 0x428
    void* font;                 // 0x42C
    char* fontName;             // 0x430
    void* w434, *w438, *w43C, *w440; // 0x434
    void* w444[11];             // 0x444
    void* w470;                 // 0x470
    int mode;                   // 0x474
    sScreenDim_9AD0 scrW, scrH; // 0x478
    char pad480[0x490 - 0x480];
    unsigned f490;              // 0x490
    void* icons[26];            // 0x494
    void* boost[5][3];          // 0x4FC
    void* w538;                 // 0x538
    tBarConfig bars[4];         // 0x53C
    int rnd;                    // 0x55C
    char box560[0x14C];         // 0x560
    char box6AC[0x14C];         // 0x6AC
    char box7F8[0x14C];         // 0x7F8
    char pad944[0xA44 - 0x944];
    int fA44;                   // 0xA44
    char padA48[0xB48 - 0xA48];
    char boxB48[0x14C];         // 0xB48
    float fC94;                 // 0xC94
};

// HUD font (cFont): line height, shadow offset, base/current scale, colour and shadow colour.
struct sFont_C3F8 {
    char pad0[0x14];
    int count;              // 0x14 line height in pixels
    char pad18[0x28 - 0x18];
    t2Vector shadow;        // 0x28 shadow offset
    t2Vector baseScale;     // 0x30
    t2Vector scale;         // 0x38 current scale (base * requested)
    tARGB_9AD0 color;       // 0x40
    tARGB_9AD0 tint;        // 0x50 shadow colour
    void setScale(const t2Vector& s)
    {
        scale.X() = baseScale.x * s.x;
        scale.Y() = baseScale.y * s.y;
    }
};

// One rank row of the score target box (0x18 bytes, at self + 0x3DC).
struct sRank_C3F8 {
    char text[0x10];
    int id;                 // 0x10 AI index of the rider holding it, or -1
    float w;                // 0x14
};
// sHUD1P 0x3DC..0x424: the three place entries (the unit declares sSlot_9AD0 slots[3] at 0x3E0 instead).
struct sRanks_C3F8 {
    sRank_C3F8 r[3];
};

// One HUD effect slot of cRiderMetrix (0x9C bytes; id 0x34 = none).
struct cHUDFX_C3F8 {
    int id;                 // 0x00
    float duration;         // 0x04
    float time;             // 0x08
    int data;               // 0x0C
    int addData;            // 0x10
    int displayInt;         // 0x14
    char displayStr[0x84];  // 0x18
    float getAnimPercent() const { return time / duration; }
    bool isExpired() const { return id == 0x34; }
};

// Draw-state stack entry of cGraphicsMan (0x14 bytes): the unit's sGs_31E0, declared after this function
// (CLASSHINT: move sGs_31E0 / cGfx_31E0 above cOVStateHUD1P_onRender2D and drop these two copies).
struct sGs_C3F8 {
    unsigned int w0;
    unsigned int f4_0 : 2;
    unsigned int f4_2 : 5;
    unsigned int f4_7 : 5;
    unsigned int f4_12 : 8;
    unsigned int f4_20 : 2;
    unsigned int f4_22 : 1;
    unsigned int f4_23 : 2;
    unsigned int f4_25 : 7;
    unsigned int f8_0 : 5;
    unsigned int f8_5 : 5;
    unsigned int f8_10 : 19;
    unsigned int f8_29 : 3;
    unsigned int wC;
    unsigned int f10 : 16;
    unsigned int f10hi : 16;
};
// Host (round S0): GrMan through its class. The draft read the retail vptr at +0x10D8 and the draw-state stack top at
// +0xE84 (retail offsets; the host's cGraphicsMan has its vptr at 0), so the renderer calls are real virtual calls and
// the stack top is cGraphicsMan::m_pCurrentDrawState, seen through the draft's bit-field view of sDrawState.
extern cGraphicsMan* D_004A289C_C3F8 __asm__("GrMan");
static inline sGs_C3F8*& drawStateTop_C3F8()
{
    return reinterpret_cast<sGs_C3F8*&>(D_004A289C_C3F8->m_pCurrentDrawState);
}
extern sGs_C3F8 D_00501420_C3F8 __asm__("sDrawState_s_defaultDrawState");
extern char t4mat_Identity_raw[] __asm__("t4mat_Identity");

struct sRSw_C3F8 { int f0, f4, f8, fC, f10; };
static inline void setDrawLayer_C3F8(int l)
{
    sRSw_C3F8* rs = (sRSw_C3F8*)drawStateTop_C3F8();
    rs->f8 = (rs->f8 & ~0x3E0) | ((l << 5) & 0x3E0);
}

extern int cRenderToggles_m_DisableHUD;
extern char* cWScriptMan_TheWScriptMan;
extern char* cGameComm_mGameComm;
extern float cSinCosTable_gSinCosTable[];
// The scored draft referenced D_004A2138 ("%d"), which is now str_pct_d_j (a later rename pass mapped it to str_pct_d_e).
extern char str_pct_d_j[];
extern char D_004A2280[];
extern char D_004A2288[];
extern char D_004A2290[];
extern char D_004A2298[];
extern char D_004A22A0[];
extern char D_004A22B0[];
extern char D_004A22C0[];
extern char D_004A22C8[];
extern char D_004A22D8[];
extern char D_004A22E0[];
extern float D_004A22A4;
extern float D_004A22A8;
extern float D_004A22B4;
extern float D_004A22B8;
extern float D_004A22BC;
extern float D_004A22D0;
extern tARGB_9AD0 kUberPowerGlowColour;
extern tARGB_9AD0 kBoostBarLowColour;
extern tARGB_9AD0 kBoostBarMidColour;
extern tARGB_9AD0 kBoostBarHighColour;
extern tARGB_9AD0 kLandTrickPointColourPeak;
extern tARGB_9AD0 kLandRepeatTrickPointColourPeak;
extern tARGB_9AD0 kTrickMultAnimColour;
extern tARGB_9AD0 kSSPlayerRankBoxColour;
extern tARGB_9AD0 kTimeExpiryWarningColour;
extern tARGB_9AD0 kPtChallengeSuccessColour;
extern tARGB_9AD0 kComboIncreaseAnimColour;
extern tARGB_9AD0 kBonusIncreaseAnimColour;
extern tARGB_9AD0 kEarnBonusConfirmAnimColour;
extern tARGB_9AD0 kMailColourNormal;
extern tARGB_9AD0 kMailColourHilite;
extern tARGB_9AD0 kMessageBkgdColour;
extern tARGB_9AD0 kRiderStatusValueMsgColour;
extern tARGB_9AD0 kOppPointDiffBehindColour;
extern tARGB_9AD0 kOppPointDiffJustBehindColour;
extern tARGB_9AD0 kOppPointDiffAheadColour;

extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* getDollarString(int v);
void gGenTrickName_view(char* buf, void* trick, int max) __asm__("gGenTrickName");
extern "C" char* cBECharacterInterface_getShortName(void* ci, int id) __asm__("getShortName__21cBECharacterInterfacei");
extern "C" void func_00391CB0(void* self, float x, float y, const char* str) __asm__("text__5cFontffPCc");
extern "C" char* func_00392430(void* f, const char* str, char* dst, int max, float sx, float width) __asm__("cFont_textSmartLimit");
extern "C" void func_00392908(void* font, float x, float y, const char* str) __asm__("centertext__5cFontffPCc");
extern "C" float func_00309BA8(void* mission) __asm__("getHeightCurr__11cWScriptMan");
extern "C" void func_0020EDA0(void* trophy, void* rider) __asm__("renderTracker__9cHUDRadarP6cRider");
extern "C" void func_0020FB40(void* trophy, void* rider, int second) __asm__("renderSplitTracker__9cHUDRadarP6cRideri");
// In the definitions' parameter order (cOVStateHUD1P's members in fe/all_in_one_fe.cpp): the EABI passes floats and ints
// in separate registers, so the PS2 call is the same either way; i386 passes them all on one stack in order.
extern "C" void func_0021D1A0(void* self, const sHudElem_9AD0* defs, int sel, int idx, tBarConfig* bar, float fill, tARGB_9AD0* col, int riderIndex, tRect_9AD0* rect, float sx, float sy) __asm__("cOVStateHUD1P_renderBoostPart");
extern "C" void func_0021D9A0(void* self, const sHudElem_9AD0* defs, tBarConfig* bar, int riderIndex, int icon, t2Vector* scale, float fill, float alpha) __asm__("cOVStateHUD1P_renderWipeoutMeter");
extern "C" void func_0021E1B0(void* self, const sHudElem_9AD0* defs, sRiderPanel* info, int riderIndex) __asm__("renderRank__13cOVStateHUD1PPcPii");
extern "C" void func_0021F338(void* self, const sHudElem_9AD0* defs, int n, int riderIndex, t2Vector* pos, t2Vector* scale, float alpha) __asm__("renderTrickLevel__13cOVStateHUD1PPciiP8t2VectorT4f");
extern "C" void func_0021F660(void* self, const sHudElem_9AD0* defs, sRiderPanel* info, int riderIndex, int flag) __asm__("renderFinishMessage__13cOVStateHUD1PiPiii");
extern "C" void func_0021F9B0(void* self, const sHudElem_9AD0* defs, cRider* rider, int riderIndex, float t) __asm__("renderCollectibles__13cOVStateHUD1PPcP6cRiderif");
extern "C" void func_0021FD38(void* self, const sHudElem_9AD0* defs) __asm__("cOVStateHUD1P_renderMissionIndicator");
extern "C" void func_002200C0(void* self, const sHudElem_9AD0* defs, cRider* rider, int riderIndex) __asm__("cOVStateHUD1P_renderSpeed");
extern "C" void func_002204A0(void* self, const sHudElem_9AD0* defs, int single);
extern "C" void func_00220AD0(void* self, const sHudElem_9AD0* defs, float t) __asm__("cOVStateHUD1P_renderNISSkipMessage");
// The definitions take these by pointer (and write pos / size / scale back); retail passes the address of a caller
// copy (g++ 2.95's by-value class arguments), so the calls below pass a copy's address where the caller reuses it.
void drawGlow_C3F8(void* self, const tARGB_9AD0* col, t2Vector* pos, t2Vector* size, float t, float sx, float sy, float amin, float amax) __asm__("cOVStateHUD1P_renderGlow");
void drawUberChar_C3F8(void* self, const sHudElem_9AD0* defs, sRiderPanel* info, int riderIndex, int uberIndex, t2Vector* scale, const t2Vector& scaleRef, int mode, int flash) __asm__("cOVStateHUD1P_renderUberChar");
// Render helpers defined later in this unit.
void calcPos_C3F8(void* self, t2Vector* out, const t2Vector& pos, const t2Vector& size, const t2Vector& scale, int alignX, int alignY, int flags) __asm__("calcElemPos__13cOVStateHUD1PR8t2VectorRC8t2VectorN22iii");
void renderBitmap_C3F8(void* self, void* e, const t2Vector* pos, const t2Vector* size, const t2Vector* scale, const tARGB_9AD0* col) __asm__("renderBitmap__13cOVStateHUD1PP15cTextureElementRC8t2VectorN22RC5tARGB");
void renderQuad_C3F8(void* self, const t2Vector* pos, const t2Vector* size, const t2Vector* scale, const tARGB_9AD0* col) __asm__("renderQuad__13cOVStateHUD1PRC8t2VectorN21RC5tARGB");
void renderExplodeText_C3F8(void* self, const char* str, float amp, void* font, float x, float y) __asm__("renderExplodeText__13cOVStateHUD1PPCcfP5cFontff");
void renderTimeElem_C3F8(void* self, int a1, int a2, int a3, int a4, int a5, const sHudElem_9AD0* defs, int idx, int a8, const t2Vector* scaleMul, const t2Vector* posOff, const tARGB_9AD0* col) __asm__("renderTime__13cOVStateHUD1PiiiiiPC7tHUDDefiiPC8t2VectorT9PC5tARGB");
void renderTime_C3F8(void* self, int hour, int min, int sec, int a4, int a5, t2Vector* pos, t2Vector* scale, const tARGB_9AD0* col, int align, int flags, int a11) __asm__("renderTime__13cOVStateHUD1PiiiiiRC8t2VectorT6RC5tARGBiii");
void renderText_C3F8(void* self, void* font, const sHudElem_9AD0* defs, int idx, const char* str, char a5, const t2Vector* scaleMul, const t2Vector* posOff, const tARGB_9AD0* col, tRect_9AD0* rect, int align, int flags) __asm__("renderText__13cOVStateHUD1PP5cFontPC7tHUDDefiPCciPC8t2VectorT6PC5tARGBP5tRectii");
void renderTextLerp_C3F8(void* self, void* font, const sHudElem_9AD0* defs, int idx1, int idx2, float t, const char* str, int a5, const t2Vector* scaleMul, const t2Vector* posOff, const tARGB_9AD0* col, tRect_9AD0* rect, int align, int flags) __asm__("renderText__13cOVStateHUD1PP5cFontPC7tHUDDefiifPCciPC8t2VectorT8PC5tARGBP5tRectii");
void renderTextW_C3F8(void* self, void* font, const sHudElem_9AD0* defs, int idx, const unsigned short* str, int a5, const t2Vector* scaleMul, const t2Vector* posOff, const tARGB_9AD0* col, tRect_9AD0* rect, int align, int flags) __asm__("renderText__13cOVStateHUD1PP5cFontPC7tHUDDefiPCUsiPC8t2VectorT6PC5tARGBP5tRectii");
void renderMultiText_C3F8(void* self, void* font, const sHudElem_9AD0* defs, int idx, const char* str, int a5, tRect_9AD0* rect) __asm__("renderMultiText__13cOVStateHUD1PP5cFontPC7tHUDDefiPCciP5tRect");
void renderMultiTextW_C3F8(void* self, void* font, const sHudElem_9AD0* defs, int idx, const unsigned short* str, int a5, tRect_9AD0* rect) __asm__("renderMultiText__13cOVStateHUD1PP5cFontPC7tHUDDefiPCUsiP5tRect");

struct sV4_C3F8 {
    float x, y, z, w;
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline sV4_C3F8 vu0Sub_C3F8(const sV4_C3F8& a, const sV4_C3F8& b)
{
    sV4_C3F8 r;
    *(t4Vector*)&r = Vec4Sub(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline sV4_C3F8 vu0Add_C3F8(const sV4_C3F8& a, const sV4_C3F8& b)
{
    sV4_C3F8 r;
    *(t4Vector*)&r = Vec4Add(*(const t4Vector*)&a, *(const t4Vector*)&b);
    return r;
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sV4_C3F8 vu0Scale_C3F8(const sV4_C3F8& v, float s)
{
    sV4_C3F8 r;
    int t;
    *(t4Vector*)&r = Vec4Scale(*(const t4Vector*)&v, s);
    return r;
}


// Table sine (512 entries per turn).
static inline float fastSin_C3F8(float x) { return cSinCosTable_gSinCosTable[(int)(x * 81.4873275756836f) & 0x1FF]; }
// "Confirm" pulse: 1 + sin(4 pi p) * k * (1 - p^2).
static inline float confirmScale_C3F8(float p, float k) { return fastSin_C3F8(p * 12.566370964050293f) * k * (1.0f - p * p) + 1.0f; }

static inline cHUDFX_C3F8* getHUDFX_C3F8(char* metrix, int i)
{
    cHUDFX_C3F8* fx = *(cHUDFX_C3F8**)(metrix + 0x1B0);
    return fx ? &fx[i] : 0;
}
// The race's riders and players come from cAI's members (Riders[6] at 0x28, Players[2] at 0x40,
// NumberOfPlayersAllocated at 0x7C): the unit's sRace_9AD0 view exists only on the PS2 side now.
static inline cAI* getRaceC3F8() { return SSXApp->Game->AI; }
static inline int isCountdown_C3F8()
{
    int t = SSXApp->Game->Replay->State;
    return t != 0 && t < 10;
}
static inline sGameOpts_9AD0 getOpts_C3F8() { return cBEOptionInterface_mOption; }
static inline int isPastFinishLine_C3F8(cRider* rider) { return rider->mFinishTime >= 0.0f; }

static inline float strWidth_C3F8(void* font, const char* s) { return func_00391FB0(font, s, 0, 0, ((sFont_C3F8*)font)->scale.x, ((sFont_C3F8*)font)->scale.y); }
static inline char* wrapLine_C3F8(void* font, const char* s, char* dst, float width) { return func_00392430(font, s, dst, 0x32, ((sFont_C3F8*)font)->scale.x, width); }
static inline void setShadow_C3F8(void* font, float x, float y) { t2Vector v; v.x = x; v.y = y; ((sFont_C3F8*)font)->shadow = v; }
extern "C" void cOVStateHUD1P_onRender2D(void* vself)
{
    sHUD1P* self = (sHUD1P*)vself;
    const t2Vector scale1(1.0f, 1.0f);
    const tARGB_9AD0 black(1.0f, 0.0f, 0.0f, 0.0f);
    if (cRenderToggles_m_DisableHUD != 0) {
        return;
    }
    cBE_getInterface_Fv(cBE_getBE(), 4);
    {
        sGs_C3F8*& top = drawStateTop_C3F8();
        top[1] = top[0];
        top++;
    }
    D_004A289C_C3F8->PushViewport();
    D_004A289C_C3F8->PushView();
    *drawStateTop_C3F8() = D_00501420_C3F8;
    drawStateTop_C3F8()->f4_23 = 2;
    drawStateTop_C3F8()->f4_20 = 0;
    drawStateTop_C3F8()->f4_12 = 0x14;
    drawStateTop_C3F8()->f4_2 = 5;
    D_004A289C_C3F8->SetView1(*(const t4Matrix*)t4mat_Identity_raw);
    D_004A289C_C3F8->SetViewportWindow(0.0f, 0.0f, (float)D_004A289C_C3F8->GetScreenWidth(),
            (float)D_004A289C_C3F8->GetScreenHeight(), 1);
    D_004A289C_C3F8->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 1, 0);
    int numViews = SSXApp->Game->ViewMan->m_uiNumView;
    const sHudElem_9AD0* pHUDDef;
    tBarConfig* pGaugeConfig;
    tBarConfig* pWipeoutMeterConfig;
    if (numViews == 1) {
        pGaugeConfig = &self->bars[0];
        pHUDDef = (const sHudElem_9AD0*)gHUD1P;
        pWipeoutMeterConfig = &self->bars[2];
    } else {
        pGaugeConfig = &self->bars[1];
        pHUDDef = (const sHudElem_9AD0*)gHUD2P;
        pWipeoutMeterConfig = &self->bars[3];
    }
    if (self->f3CC & 0x20000) {
        tRect_9AD0 msgDim;
        renderMultiTextW_C3F8(self, (void*)self->bank428, pHUDDef, 0x3E, (unsigned short*)((char*)self + 0x944), 0, &msgDim);
        msgDim.x -= 5.0f;
        msgDim.y -= 5.0f;
        msgDim.w += 10.0f;
        msgDim.h += 10.0f;
        tARGB_9AD0 bkgdColour = kMessageBkgdColour;
        t2Vector bkgdPos(msgDim.x, msgDim.y);
        t2Vector bkgdSize(msgDim.w, msgDim.h);
        setDrawLayer_C3F8(pHUDDef[0x3E].blend - 1);
        renderQuad_C3F8(self, &bkgdPos, &bkgdSize, &scale1, &bkgdColour);
    }
    if (self->f3CC & 0x40000) {
        renderMultiTextW_C3F8(self, (void*)self->bank428, pHUDDef, 0x3F, (unsigned short*)((char*)self + 0xA48), 0, 0);
    }
    if (*(int*)((char*)self + 0x3D8) == 0 && (self->f3CC & 0x10000) && self->f190 > 0.0f) {
        func_002204A0(self, pHUDDef, numViews == 1);
    }
    if (self->fC94 >= 0.0f) {
        func_00220AD0(self, pHUDDef, self->fC94);
    }
    bool noHud = (getOpts_C3F8().flags & 0xC0000000) == 0x80000000;
    if (*(int*)((char*)self + 0x3D4) != 0 || *(int*)((char*)self + 0x3D8) != 0 || isCountdown_C3F8()) {
        drawStateTop_C3F8()--;
        D_004A289C_C3F8->PopViewport();
        D_004A289C_C3F8->PopView();
        return;
    }
    char RiderIndex;
    sRiderPanel* pCurrRiderInfo;
    ((sFont_C3F8*)self->bank428)->tint = black;
    ((sFont_C3F8*)self->bank428)->shadow = t2Vector(2.0f, 2.0f);
    ((sFont_C3F8*)self->font)->tint = black;
    ((sFont_C3F8*)self->font)->shadow = t2Vector(2.0f, 2.0f);
    // setScale(scale1) written out: through setScale's reference parameter, &scale1 (= sp+0x30) stays in a register
    // that PRE then reuses for the mission block's fp+48 addresses; retail folds scale1.y to 0x34(sp) here.
    {
        sFont_C3F8* f = (sFont_C3F8*)self->font;
        f->scale.X() = f->baseScale.x * scale1.x;
        f->scale.Y() = f->baseScale.y * scale1.y;
    }
    for (RiderIndex = 0; RiderIndex < 2 && (pCurrRiderInfo = &self->panels[RiderIndex])->aiIndex >= 0; RiderIndex++) {
        int uberCharUnlitStart = 0;
        cRider* pRider = SSXApp->Game->AI->Riders[pCurrRiderInfo->aiIndex];
        char* RiderMetrix = (char*)pRider->mMetrix;
        if (pRider->mViewIndex < numViews) {
            int currRenderFlags = (self->f3CC & ~pCurrRiderInfo->f80) | pCurrRiderInfo->f84;
            PC_HOOK(net_panel_flags, (int)RiderIndex, &currRenderFlags);   // PC: a spectator's computer (pc/net)
            if (currRenderFlags & 0x100000) {
                if (pCurrRiderInfo->f88 == 2) {
                    func_0021F660(self, pHUDDef, pCurrRiderInfo, RiderIndex, 1);
                } else if (pCurrRiderInfo->f88 == 1) {
                    func_0021F660(self, pHUDDef, pCurrRiderInfo, RiderIndex, 0);
                }
            }
            bool wipeoutRecoverEarned = false;
            float wipeoutMeterSuccessAnim = -1.0f;
            float wipeoutMeterFill = 0.0f;
            float cashPointClaimScaleMult = 1.0f;
            float cashPointClaimAnimFrame = -1.0f;
            {
                cHUDFX_C3F8* hfx = getHUDFX_C3F8(RiderMetrix, 24);
                if (!hfx->isExpired()) {
                    cashPointClaimAnimFrame = hfx->getAnimPercent();
                    cashPointClaimScaleMult = confirmScale_C3F8(cashPointClaimAnimFrame, 0.2f);
                }
            }
            float cashPointCollectAnimFrame = 1.0f;
            const char* pBonusStr = 0;
            if (!noHud) {
                for (int i = 0; i < *(int*)(RiderMetrix + 0x1B4); i++) {
                    cHUDFX_C3F8* hfx = getHUDFX_C3F8(RiderMetrix, i);
                    const char* s = hfx->displayStr;
                    float p = hfx->getAnimPercent();
                    int d = hfx->data;
                    int ad = hfx->addData;
                    switch (hfx->id) {
                    case 5:
                        if (currRenderFlags & 0x200000) {
                            tARGB_9AD0 overrideColour;
                            if (pCurrRiderInfo->f64 >= 0.0f) {
                                overrideColour = kUberPowerGlowColour;
                            } else {
                                func_001E91A8((void*)&pHUDDef[7], &overrideColour);
                            }
                            func_0021D1A0(self, pHUDDef, 7, 4, pGaugeConfig, p, &overrideColour, RiderIndex, 0, cashPointClaimScaleMult, 1.0f);
                        }
                        break;
                    case 6:
                        if (currRenderFlags & 0x200000) {
                            tARGB_9AD0 overrideColour;
                            if (pCurrRiderInfo->f64 >= 0.0f) {
                                overrideColour = kUberPowerGlowColour;
                            } else if (p <= 0.3500423729419708f) {
                                overrideColour = kBoostBarLowColour;
                            } else if (p < 0.4500329792499542f) {
                                float t = (p - 0.4000376760959625f + 0.0499952957034111f) * 10.000941276550293f;
                                tARGB_9AD0 a = kBoostBarLowColour;
                                tARGB_9AD0 b = kBoostBarMidColour;
                                overrideColour.r = a.r + (b.r - a.r) * t;
                                overrideColour.g = a.g + (b.g - a.g) * t;
                                overrideColour.b = a.b + (b.b - a.b) * t;
                                overrideColour.a = a.a + (b.a - a.a) * t;
                            } else if (p <= 0.7499593496322632f) {
                                overrideColour = kBoostBarMidColour;
                            } else if (p < 0.8499499559402466f) {
                                float t = (p - 0.7999546527862549f + 0.0499952957034111f) * 10.000941276550293f;
                                tARGB_9AD0 a = kBoostBarMidColour;
                                tARGB_9AD0 b = kBoostBarHighColour;
                                overrideColour.r = a.r + (b.r - a.r) * t;
                                overrideColour.g = a.g + (b.g - a.g) * t;
                                overrideColour.b = a.b + (b.b - a.b) * t;
                                overrideColour.a = a.a + (b.a - a.a) * t;
                            } else {
                                overrideColour = kBoostBarHighColour;
                            }
                            func_0021D1A0(self, pHUDDef, 6, 2, pGaugeConfig, p, &overrideColour, RiderIndex, 0, cashPointClaimScaleMult, 1.0f);
                        }
                        break;
                    case 7:
                        if (currRenderFlags & 0x402) {
                            sFont_C3F8* font = (sFont_C3F8*)self->font;
                            int score = hfx->displayInt + pCurrRiderInfo->f7C;
                            if (currRenderFlags & 0x400) {
                                score = ((cWScriptMan*)cWScriptMan_TheWScriptMan)->MissionPoints;
                            }
                            char pointMsg[24];
                            sprintf(pointMsg, str_pct_d_j, score);
                            if (cashPointClaimAnimFrame < 0.0f) {
                                renderText_C3F8(self, self->font, pHUDDef, 0x11, pointMsg, RiderIndex, 0, 0, 0, 0, 0x7F, 0x7F);
                            } else {
                                t2Vector scale(cashPointClaimScaleMult, cashPointClaimScaleMult);
                                tARGB_9AD0 overrideColour = kLandTrickPointColourPeak;
                                renderText_C3F8(self, self->font, pHUDDef, 0x11, pointMsg, RiderIndex, &scale, 0, &overrideColour, 0, 0x7F, 0x7F);
                            }
                            if (currRenderFlags & 0x10) {
                                const char* kpPlaceStr[3] = { D_004A2280, D_004A2288, D_004A2290 };
                                t2Vector placePos;
                                t2Vector placeTextScale;
                                tARGB_9AD0 placeTextColour;
                                getElemPos_9AD0(&pHUDDef[0x17], &placePos);
                                getElemScale_9AD0(&pHUDDef[0x17], &placeTextScale);
                                float placeTextFontHeight = (float)((sFont_C3F8*)self->font)->count * ((sFont_C3F8*)self->font)->baseScale.y * placeTextScale.y;
                                func_001E91A8((void*)&pHUDDef[0x17], &placeTextColour);
                                ((sFont_C3F8*)self->font)->color = placeTextColour;
                                ((sFont_C3F8*)self->font)->setScale(placeTextScale);
                                float scoreX = placePos.x + placeTextScale.x * 66.99718475341797f;
                                float scoreY = placePos.y;
                                for (int j = 0; j < 3; j++) {
                                    setDrawLayer_C3F8(pHUDDef[0x17].blend);
                                    func_00391CB0(self->font, scoreX + ((sRanks_C3F8*)((char*)self + 0x3DC))->r[j].w, scoreY, ((sRanks_C3F8*)((char*)self + 0x3DC))->r[j].text);
                                    scoreY += placeTextFontHeight;
                                }
                                t2Vector ordinalTextScale(placeTextScale.x * 0.5f, placeTextScale.y * 0.5f);
                                for (int currPlaceInfo = 0; currPlaceInfo < 3; currPlaceInfo++) {
                                    char medalText[50];
                                    if (!((sRanks_C3F8*)((char*)self + 0x3DC))->r[currPlaceInfo].text[0]) {
                                        // PC (round UX2): a place no rider holds (online, fewer than three riders):
                                        // no score (net_hud_standings), so neither its place nor its name is drawn
                                    } else if (((sRanks_C3F8*)((char*)self + 0x3DC))->r[currPlaceInfo].id < 0) {
                                        setDrawLayer_C3F8(pHUDDef[0x17].blend);
                                        medalText[0] = '1' + currPlaceInfo;
                                        medalText[1] = 0;
                                        ((sFont_C3F8*)self->font)->setScale(placeTextScale);
                                        func_00391CB0(self->font, placePos.x, placePos.y, medalText);
                                        float w = func_00391FB0(self->font, medalText, 0, 0, ((sFont_C3F8*)self->font)->scale.x, ((sFont_C3F8*)self->font)->scale.y);
                                        float ordinalOffsetX = placePos.x + 1.0f + w;
                                        ((sFont_C3F8*)self->font)->setScale(ordinalTextScale);
                                        func_00391CB0(self->font, ordinalOffsetX, placePos.y + 1.5995806455612183f, kpPlaceStr[currPlaceInfo]);
                                    } else {
                                        setDrawLayer_C3F8(pHUDDef[0x17].blend);
                                        ((sFont_C3F8*)self->font)->setScale(placeTextScale);
                                        strcpy(medalText, cBECharacterInterface_getShortName(cBE_getInterface_Fv(cBE_getBE(), 2), ((sRanks_C3F8*)((char*)self + 0x3DC))->r[currPlaceInfo].id));
                                        medalText[3] = 0;
                                        func_00391CB0(self->font, placePos.x, placePos.y, medalText);
                                        t2Vector pos(placePos.x, placePos.y);
                                        t2Vector size(scoreX - placePos.x + *(float*)((char*)self + 0x424), placeTextFontHeight);
                                        tARGB_9AD0 clr = kSSPlayerRankBoxColour;
                                        setDrawLayer_C3F8(pHUDDef[0x17].blend - 1);
                                        renderQuad_C3F8(self, &pos, &size, &scale1, &clr);
                                    }
                                    placePos.y += placeTextFontHeight;
                                }
                            }
                            if (currRenderFlags & 0x20) {
                                char strTmp[64];
                                sprintf(strTmp, "GOAL: %d", SSXApp->GameModeMan->uiPointTarget);
                                t2Vector* pScaleMult = 0;
                                t2Vector scaleMultApplied;
                                if (pCurrRiderInfo->f78 > 0.0f) {
                                    float scaleMultVal = confirmScale_C3F8(pCurrRiderInfo->f78, 0.2f);
                                    scaleMultApplied = t2Vector(scaleMultVal, scaleMultVal);
                                    pScaleMult = &scaleMultApplied;
                                }
                                tARGB_9AD0 completeColour = kPtChallengeSuccessColour;
                                renderText_C3F8(self, self->font, pHUDDef, 0x17, strTmp, RiderIndex, pScaleMult, 0, pCurrRiderInfo->f74 ? &completeColour : 0, 0, 0x7F, 0x7F);
                            }
                            if ((currRenderFlags & 0x8000001) == 0x8000001) {
                                cAI* race = SSXApp->Game->AI;   // host: the unit's sRace_9AD0 view is PS2-only
                                cRider* pRiderOpp;   // the opponent's cRider (a virtual base: retail reads its pointer at +0x18)
                                if (race->NumberOfPlayersAllocated >= 2) {
                                    pRiderOpp = race->Players[1 - pCurrRiderInfo->rider];
                                } else {
                                    pRiderOpp = race->Computers[0];   // retail riders[2] at 0x48
                                }
                                int pointDiff = pRiderOpp->mMetrix->Totals.TotalPoints - pRider->mMetrix->Totals.TotalPoints;
                                tARGB_9AD0 elemColour = kOppPointDiffAheadColour;
                                if (pointDiff < -5000) {
                                    elemColour = kOppPointDiffBehindColour;
                                } else if (pointDiff <= 0) {
                                    elemColour = kOppPointDiffJustBehindColour;
                                }
                                renderText_C3F8(self, self->font, pHUDDef, 0x4A, "OPPONENT", RiderIndex, 0, 0, &elemColour, 0, 0x7F, 0x7F);
                                char buffer[25];
                                if (pointDiff >= 0) {
                                    sprintf(buffer, D_004A2298, pointDiff);
                                } else {
                                    sprintf(buffer, str_pct_d_j, pointDiff);
                                }
                                renderText_C3F8(self, self->font, pHUDDef, 0x4B, buffer, RiderIndex, 0, 0, &elemColour, 0, 0x7F, 0x7F);
                            }
                        }
                        break;
                    case 8:
                        if ((currRenderFlags & 0x200000) && d != 0) {
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(0.0f, 0.0f);
                            float currFinishUberCharFrame = 0.0f;
                            for (char UberIndex = 0; UberIndex < d; UberIndex++) {
                                const float kUberCharAnimFrame = 0.1111111119389534f;
                                float currStartUberCharFrame = currFinishUberCharFrame;
                                currFinishUberCharFrame += kUberCharAnimFrame;
                                t2Vector scale = scale1;
                                if (p < currStartUberCharFrame) {
                                    break;
                                }
                                int flash = 0;
                                if (p < currFinishUberCharFrame && currStartUberCharFrame <= p) {
                                    float scaleMult = (currFinishUberCharFrame - p) * 1.8001313209533691f + 1.0f;
                                    scale.x *= scaleMult;
                                    scale.y *= scaleMult;
                                    flash = 2;
                                }
                                uberCharUnlitStart = UberIndex + 1;
                                t2Vector letterScale = scale;
                                drawUberChar_C3F8(self, pHUDDef, pCurrRiderInfo, RiderIndex, UberIndex, &letterScale, scale, 2, flash);
                            }
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(2.0f, 2.0f);
                        }
                        break;
                    case 0:
                        if (currRenderFlags & 0x4000) {
                            // PC: subtle monster tricks: a monster's name in the MONSTER TRICK picture's orange
                            // (pc/monstertricks.cpp)
                            if (PC_HOOK_HANDLED(trick_name_hud, (struct cOVStateHUD1P*)vself,
                                                (struct tHUDDef*)pHUDDef, (int)RiderIndex, s))
                                break;
                            renderMultiText_C3F8(self, (void*)self->bank428, pHUDDef, 0x1D, s, RiderIndex, 0);
                        }
                        break;
                    case 0xE:
                        if (numViews == 1 && (currRenderFlags & 0x4000000)) {
                            renderText_C3F8(self, (void*)self->bank428, pHUDDef, 0x46, s, RiderIndex, 0, 0, 0, 0, 0x7F, 0x7F);
                        }
                        break;
                    case 0x29:
                    case 0x2A:
                        if ((currRenderFlags & 4) && self->f3C4 == 0x50) {
                            float scaleMult = 1.0f;
                            if (p < 0.5f) {
                                scaleMult = confirmScale_C3F8(p * 2.0f, 0.1f);
                            }
                            tARGB_9AD0 clr = kRiderStatusValueMsgColour;
                            int hudElem = 0x41;
                            void* pElement = self->icons[7];
                            int time = hfx->displayInt;
                            if (hfx->id == 0x2A) {
                                pElement = self->icons[6];
                                clr = kOppPointDiffAheadColour;
                                hudElem = 0x40;
                                if (time < 0) {
                                    clr = kOppPointDiffBehindColour;
                                }
                            }
                            t2Vector pos;
                            t2Vector startPos;
                            t2Vector size;
                            t2Vector scale;
                            getElemPos_9AD0(&pHUDDef[hudElem], &startPos);
                            getElemSize_9AD0(&pHUDDef[hudElem], &size, pElement);
                            getElemScale_9AD0(&pHUDDef[hudElem], &scale);
                            scale.x *= scaleMult;
                            scale.y *= scaleMult;
                            size.x *= scale.x;
                            size.y *= scale.y;
                            calcPos_C3F8(self, &pos, startPos, size, scale1, pHUDDef[hudElem].alignX, pHUDDef[hudElem].alignY, RiderIndex);
                            tARGB_9AD0 elemClr;
                            func_001E91A8((void*)&pHUDDef[hudElem], &elemClr);
                            setDrawLayer_C3F8(pHUDDef[hudElem].blend);
                            renderBitmap_C3F8(self, pElement, &pos, &size, &scale1, &elemClr);
                            int timeRenderFlag = 4;
                            if (time < 0) {
                                time = -time;
                                timeRenderFlag = 2;
                            }
                            int hour = time / 3600;
                            time %= 3600;
                            int min = time / 60;
                            int sec = time % 60;
                            pos.x += size.x * 0.5f;
                            pos.y += size.y;
                            scale.x *= 1.0001245737075806f;
                            scale.y *= 1.0001245737075806f;
                            renderTime_C3F8(self, hour, min, sec, 0, timeRenderFlag, &pos, &scale, &clr, 0, -1, 0);
                        }
                        break;
                    case 0x2B:
                        if ((currRenderFlags & 2) && self->f3C4 == 0x50) {
                            float scaleMult = 1.0f;
                            if (p < 0.5f) {
                                scaleMult = confirmScale_C3F8(p * 2.0f, 0.1f);
                            }
                            t2Vector pos;
                            t2Vector startPos;
                            t2Vector size;
                            t2Vector scale;
                            tARGB_9AD0 clr;
                            getElemPos_9AD0(&pHUDDef[0x40], &startPos);
                            getElemSize_9AD0(&pHUDDef[0x40], &size, self->icons[6]);
                            getElemScale_9AD0(&pHUDDef[0x40], &scale);
                            scale.x *= scaleMult;
                            scale.y *= scaleMult;
                            size.x *= scale.x;
                            size.y *= scale.y;
                            calcPos_C3F8(self, &pos, startPos, size, scale1, pHUDDef[0x40].alignX, pHUDDef[0x40].alignY, RiderIndex);
                            func_001E91A8((void*)&pHUDDef[0x40], &clr);
                            setDrawLayer_C3F8(pHUDDef[0x40].blend);
                            renderBitmap_C3F8(self, self->icons[6], &pos, &size, &scale1, &clr);
                            pos.x += size.x * 0.5f;
                            pos.y += size.y;
                            scale.x *= 1.0001245737075806f;
                            scale.y *= 1.0001245737075806f;
                            char buffer[25];
                            int points = hfx->displayInt;
                            tARGB_9AD0 msgColour = kOppPointDiffAheadColour;
                            if (points >= 0) {
                                msgColour = kOppPointDiffBehindColour;
                                sprintf(buffer, D_004A2298, points);
                            } else {
                                sprintf(buffer, str_pct_d_j, points);
                            }
                            ((sFont_C3F8*)self->font)->setScale(scale);
                            ((sFont_C3F8*)self->font)->color = msgColour;
                            func_00392908(self->font, pos.x, pos.y, buffer);
                            {
                                sFont_C3F8* f = (sFont_C3F8*)self->font;
                                f->scale.X() = f->baseScale.x * scale1.x;
                                f->scale.Y() = f->baseScale.y * scale1.y;
                            }
                        }
                        break;
                    case 0x2C:
                        if ((currRenderFlags & 0x100000) && pCurrRiderInfo->f88 == 6) {
                            t2Vector startPos;
                            t2Vector pos;
                            t2Vector size;
                            t2Vector scale;
                            tARGB_9AD0 clr;
                            getElemPos_9AD0(&pHUDDef[0xC], &startPos);
                            getElemSize_9AD0(&pHUDDef[0xC], &size, self->icons[1]);
                            getElemScale_9AD0(&pHUDDef[0xC], &scale);
                            calcPos_C3F8(self, &pos, startPos, size, scale, pHUDDef[0xC].alignX, pHUDDef[0xC].alignY, RiderIndex);
                            func_001E91A8((void*)&pHUDDef[0xC], &clr);
                            setDrawLayer_C3F8(pHUDDef[0xC].blend);
                            renderBitmap_C3F8(self, self->icons[1], &pos, &size, &scale, &clr);
                        }
                        break;
                    case 0x33:
                        if ((currRenderFlags & 0x100000) && pCurrRiderInfo->f88 == 4) {
                            t2Vector startPos;
                            t2Vector pos;
                            t2Vector size;
                            t2Vector scale;
                            tARGB_9AD0 clr;
                            getElemPos_9AD0(&pHUDDef[0x4E], &startPos);
                            getElemSize_9AD0(&pHUDDef[0x4E], &size, self->icons[25]);
                            getElemScale_9AD0(&pHUDDef[0x4E], &scale);
                            calcPos_C3F8(self, &pos, startPos, size, scale, pHUDDef[0x4E].alignX, pHUDDef[0x4E].alignY, RiderIndex);
                            func_001E91A8((void*)&pHUDDef[0x4E], &clr);
                            setDrawLayer_C3F8(pHUDDef[0x4E].blend);
                            renderBitmap_C3F8(self, self->icons[25], &pos, &size, &scale, &clr);
                        }
                        break;
                    case 0x32:
                        if ((currRenderFlags & 0x100000) && pCurrRiderInfo->f88 == 5) {
                            // PC: subtle monster tricks: the words in the trick name's overlay, not this picture in
                            // the middle (pc/monstertricks.cpp)
                            if (PC_HOOK_HANDLED(monster_trick_hud, (struct cOVStateHUD1P*)vself,
                                                (struct tHUDDef*)pHUDDef, (int)RiderIndex, p,
                                                (struct cRiderMetrix*)RiderMetrix))
                                break;
                            t2Vector startPos;
                            t2Vector pos;
                            t2Vector size;
                            t2Vector scale;
                            tARGB_9AD0 clr;
                            getElemPos_9AD0(&pHUDDef[0x4C], &startPos);
                            getElemSize_9AD0(&pHUDDef[0x4C], &size, self->icons[24]);
                            getElemScale_9AD0(&pHUDDef[0x4C], &scale);
                            calcPos_C3F8(self, &pos, startPos, size, scale, pHUDDef[0x4C].alignX, pHUDDef[0x4C].alignY, RiderIndex);
                            func_001E91A8((void*)&pHUDDef[0x4C], &clr);
                            setDrawLayer_C3F8(pHUDDef[0x4C].blend);
                            renderBitmap_C3F8(self, self->icons[24], &pos, &size, &scale, &clr);
                        }
                        break;
                    case 0x23:
                    case 0x24:
                        if (!(currRenderFlags & 0x4000000)) break;
                        if (!(currRenderFlags & 0x200)) {
                            bool isRepeatPoints = hfx->id == 0x24;
                            int startHUDElement = isRepeatPoints ? 0x16 : 0x15;
                            setShadow_C3F8(self->font, 0.0f, 0.0f);
                            float sizeMult = 1.0f;
                            tRect_9AD0 drawDim;
                            if (p >= 0.20715196430683136f) {
                                renderTextLerp_C3F8(self, self->font, pHUDDef, startHUDElement, 0x11, p, s, RiderIndex, 0, 0, 0, &drawDim, 0x7F, 0x7F);
                            } else {
                                float currSizeFrame = p * 4.82737398147583f;
                                tARGB_9AD0 overrideColour = kLandTrickPointColourPeak;
                                sizeMult = confirmScale_C3F8(currSizeFrame, 0.2f);
                                if (isRepeatPoints) {
                                    overrideColour = kLandRepeatTrickPointColourPeak;
                                }
                                t2Vector scale(sizeMult, sizeMult);
                                renderTextLerp_C3F8(self, self->font, pHUDDef, startHUDElement, 0x11, p, s, RiderIndex, &scale, 0, &overrideColour, &drawDim, 0x7F, 0x7F);
                            }
                            t2Vector scale(sizeMult, sizeMult);
                            float trickLevelBoxAlpha;
                            if (p > 1.0f) {
                                trickLevelBoxAlpha = 0.0f;
                            } else if (p > 0.0f) {
                                trickLevelBoxAlpha = 1.0f - p;
                            } else {
                                trickLevelBoxAlpha = 1.0f;
                            }
                            t2Vector trickLevelCenterPos(drawDim.x + drawDim.w * 0.5f, drawDim.y + drawDim.h * 0.5f);
                            func_0021F338(self, pHUDDef, d, RiderIndex, &trickLevelCenterPos, &scale, trickLevelBoxAlpha);
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(2.0f, 2.0f);
                        }
                        break;
                    case 0x26:
                        if (!(currRenderFlags & 0x4000000)) break;
                        if (!(currRenderFlags & 0x200)) {
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(0.0f, 0.0f);
                            float scaleMult = 1.0f;
                            tARGB_9AD0 appliedColour;
                            func_001E91A8((void*)&pHUDDef[2], &appliedColour);
                            if (p < 0.3f) {
                                appliedColour = kEarnBonusConfirmAnimColour;
                                scaleMult = confirmScale_C3F8(p * 3.3333332538604736f, 0.2f);
                            }
                            t2Vector scaleMultVect;
                            scaleMultVect.x = scaleMult;
                            scaleMultVect.y = scaleMult;
                            char buffer[25];
                            sprintf(buffer, D_004A22A0, s);
                            tRect_9AD0 drawDim;
                            renderTextLerp_C3F8(self, self->font, pHUDDef, 2, 0x11, p, buffer, RiderIndex, &scaleMultVect, 0, &appliedColour, &drawDim, 0x7F, 0x7F);
                            if (p < 0.6f) {
                                if (p > 0.3f) {
                                    appliedColour.r *= 1.0f - (p - 0.3f) * 3.3333332538604736f;
                                }
                                t2Vector offsetVect;
                                offsetVect.x = 0.0f;
                                offsetVect.y = -drawDim.h;
                                sprintf(buffer, "%dX Combo", d);
                                renderText_C3F8(self, self->font, pHUDDef, 2, buffer, RiderIndex, &scaleMultVect, &offsetVect, &appliedColour, &drawDim, 0x7F, 0x7F);
                            }
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(2.0f, 2.0f);
                        }
                        break;
                    case 0x30:
                        if (!(currRenderFlags & 0x4000000)) break;
                        if (currRenderFlags & 0x200) {
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(0.0f, 0.0f);
                            float scaleMult = 1.0f;
                            tARGB_9AD0 appliedColour;
                            func_001E91A8((void*)&pHUDDef[2], &appliedColour);
                            if (p < 0.3f) {
                                appliedColour = kEarnBonusConfirmAnimColour;
                                scaleMult = confirmScale_C3F8(p * 3.3333332538604736f, 0.2f);
                            }
                            t2Vector scaleMultVect;
                            scaleMultVect.x = scaleMult;
                            scaleMultVect.y = scaleMult;
                            char buffer[25];
                            tRect_9AD0 drawDim;
                            renderTextLerp_C3F8(self, self->font, pHUDDef, 2, 0x11, p, getDollarString(hfx->displayInt), RiderIndex, &scaleMultVect, 0, &appliedColour, &drawDim, 0x7F, 0x7F);
                            if (p < 0.6f) {
                                if (p > 0.3f) {
                                    appliedColour.r *= 1.0f - (p - 0.3f) * 3.3333332538604736f;
                                }
                                t2Vector offsetVect;
                                offsetVect.x = 0.0f;
                                offsetVect.y = -drawDim.h;
                                sprintf(buffer, "%dX Combo", d);
                                renderText_C3F8(self, self->font, pHUDDef, 2, buffer, RiderIndex, &scaleMultVect, &offsetVect, &appliedColour, &drawDim, 0x7F, 0x7F);
                            }
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(2.0f, 2.0f);
                        }
                        break;
                    case 3:
                        if (currRenderFlags & 0x4000000) {
                            const tARGB_9AD0 kComboIncColour = kComboIncreaseAnimColour;
                            float scaleMult = 1.0f;
                            const tARGB_9AD0* pAppliedColour = 0;
                            float p = hfx->getAnimPercent();
                            if (p < 1.0f) {
                                pAppliedColour = &kComboIncColour;
                                scaleMult = confirmScale_C3F8(p, 0.2f);
                            }
                            t2Vector scaleMultVect;
                            scaleMultVect.x = scaleMult;
                            scaleMultVect.y = scaleMult;
                            t2Vector scaleMultVectMultipier;
                            scaleMultVectMultipier.x = scaleMult * D_004A22A4;
                            scaleMultVectMultipier.y = scaleMult * D_004A22A8;
                            tRect_9AD0 drawDim;
                            char buffer[32];
                            char pivotx;
                            char pivoty;
                            int numcombos = d;
                            if (numcombos >= 2) {
                                sprintf(buffer, D_004A22B0, numcombos);
                                t2Vector offsetVect(D_004A22B4, D_004A22B8);
                                renderText_C3F8(self, self->font, pHUDDef, 0xD, buffer, RiderIndex | 2, &scaleMultVectMultipier, &offsetVect, pAppliedColour, &drawDim, 1, 0);
                                pivotx = -1;
                                pivoty = -1;
                                tARGB_9AD0 clr;
                                t2Vector startPos;
                                t2Vector pos;
                                t2Vector size;
                                size.x = drawDim.h;
                                size.y = drawDim.h;
                                t2Vector scale(1.0f, 1.0f);


                                getElemPos_9AD0(&pHUDDef[0xD], &startPos);
                                func_001E91A8((void*)&pHUDDef[0xD], &clr);
                                offsetVect.x += D_004A22BC - drawDim.w;
                                offsetVect.y = 0.0f;
                                if (RiderIndex != 0) {
                                    startPos.X() = 640.0f - startPos.X();
                                }
                                startPos.x += offsetVect.x;
                                calcPos_C3F8(self, &pos, startPos, size, scale, 1, 0, 0);
                                setDrawLayer_C3F8(pHUDDef[0xD].blend);
                                renderBitmap_C3F8(self, self->icons[9], &pos, &size, &scale, &clr);
                                setDrawLayer_C3F8(pHUDDef[0xD].blend + 1);
                                switch (ad) {
                                case 3:
                                    renderBitmap_C3F8(self, self->icons[10], &pos, &size, &scale, &clr);
                                    break;
                                case 2:
                                    renderBitmap_C3F8(self, self->icons[11], &pos, &size, &scale, &clr);
                                    break;
                                case 1:
                                    renderBitmap_C3F8(self, self->icons[12], &pos, &size, &scale, &clr);
                                    break;
                                case 0:
                                    renderBitmap_C3F8(self, self->icons[13], &pos, &size, &scale, &clr);
                                    break;
                                }
                            } else {
                                pivotx = 0;
                                pivoty = -1;
                            }
                            sprintf(buffer, D_004A22C0, s);
                            renderText_C3F8(self, self->font, pHUDDef, 0xD, buffer, RiderIndex | 2, &scaleMultVect, 0, pAppliedColour, &drawDim, pivotx, pivoty);
                            t2Vector offsetVect(0.0f, -drawDim.h);
                            renderText_C3F8(self, self->font, pHUDDef, 0xD, D_004A22C8, RiderIndex | 2, &scaleMultVect, &offsetVect, pAppliedColour, &drawDim, pivotx, pivoty);
                            if (numcombos == 1) {
                                tARGB_9AD0 clr;
                                t2Vector startPos;
                                t2Vector pos;
                                t2Vector size;
                                size.x = drawDim.h * 2.4000000953674316f;
                                size.y = drawDim.h * 2.4000000953674316f;
                                t2Vector scale(1.0f, 1.0f);


                                getElemPos_9AD0(&pHUDDef[0xD], &startPos);
                                func_001E91A8((void*)&pHUDDef[0xD], &clr);
                                offsetVect.x += D_004A22D0 - drawDim.w * 0.5f;
                                offsetVect.y = 0.0f;
                                if (RiderIndex != 0) {
                                    startPos.X() = 640.0f - startPos.X();
                                }
                                startPos.x += offsetVect.x;
                                calcPos_C3F8(self, &pos, startPos, size, scale, 1, 0, 0);
                                setDrawLayer_C3F8(pHUDDef[0xD].blend);
                                renderBitmap_C3F8(self, self->icons[9], &pos, &size, &scale, &clr);
                                setDrawLayer_C3F8(pHUDDef[0xD].blend + 1);
                                switch (ad) {
                                case 3:
                                    renderBitmap_C3F8(self, self->icons[10], &pos, &size, &scale, &clr);
                                    break;
                                case 2:
                                    renderBitmap_C3F8(self, self->icons[11], &pos, &size, &scale, &clr);
                                    break;
                                case 1:
                                    renderBitmap_C3F8(self, self->icons[12], &pos, &size, &scale, &clr);
                                    break;
                                case 0:
                                    renderBitmap_C3F8(self, self->icons[13], &pos, &size, &scale, &clr);
                                    break;
                                }
                            }
                        }
                        break;
                    case 2:
                        if (currRenderFlags & 0x4000000) {
                            const tARGB_9AD0 kBonusIncColour = kBonusIncreaseAnimColour;
                            float scaleMult = 1.0f;
                            const tARGB_9AD0* pAppliedColour = 0;
                            float p = hfx->getAnimPercent();
                            if (p < 1.0f) {
                                pAppliedColour = &kBonusIncColour;
                                scaleMult = confirmScale_C3F8(p, 0.2f);
                            }
                            t2Vector scaleMultVect;
                            scaleMultVect.x = scaleMult;
                            scaleMultVect.y = scaleMult;
                            char buffer[24];
                            sprintf(buffer, D_004A22C0, s);
                            renderText_C3F8(self, self->font, pHUDDef, 0xE, buffer, RiderIndex, &scaleMultVect, 0, pAppliedColour, 0, 0x7F, 0x7F);
                            t2Vector pos;
                            t2Vector startPos;
                            t2Vector size;
                            t2Vector scale;
                            tARGB_9AD0 clr;
                            void* pElement = self->icons[23];
                            getElemPos_9AD0(&pHUDDef[0xF], &startPos);
                            getElemSize_9AD0(&pHUDDef[0xF], &size, pElement);
                            getElemScale_9AD0(&pHUDDef[0xF], &scale);
                            scale.x *= scaleMult;
                            scale.y *= scaleMult;
                            size.x *= scale.x;
                            size.y *= scale.y;
                            calcPos_C3F8(self, &pos, startPos, size, scale1, pHUDDef[0xF].alignX, pHUDDef[0xF].alignY, RiderIndex);
                            if (pAppliedColour != 0) {
                                clr = *pAppliedColour;
                            } else {
                                func_001E91A8((void*)&pHUDDef[0xF], &clr);
                            }
                            setDrawLayer_C3F8(pHUDDef[0xF].blend);
                            renderBitmap_C3F8(self, pElement, &pos, &size, &scale1, &clr);
                        }
                        break;
                    case 0x25:
                    case 0x27:
                    case 0x28:
                        if (currRenderFlags & 0x4000000) {
                            int elemStart = 0x13;
                            if (hfx->id == 0x27) {
                                elemStart = 0xD;
                            } else if (hfx->id == 0x28) {
                                elemStart = 0xE;
                            }
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(0.0f, 0.0f);
                            t2Vector pos1;
                            t2Vector pos2;
                            float moveFrame = p * p;
                            getElemPos_9AD0(&pHUDDef[elemStart], &pos1);
                            getElemPos_9AD0(&pHUDDef[0x14], &pos2);
                            t2Vector NewPos1;
                            t2Vector NewPos2;
                            float sizex = func_00391FB0(self->font, s, 0, 0, ((sFont_C3F8*)self->font)->scale.x, ((sFont_C3F8*)self->font)->scale.y);
                            calcPos_C3F8(self, &NewPos1, pos1, t2Vector(sizex, 0.0f), scale1, pHUDDef[elemStart].alignX, pHUDDef[elemStart].alignY, RiderIndex);
                            calcPos_C3F8(self, &NewPos2, pos2, t2Vector(sizex, 0.0f), scale1, pHUDDef[0x14].alignX, pHUDDef[0x14].alignY, RiderIndex);
                            t2Vector pos = (NewPos2 - NewPos1) * moveFrame + NewPos1;
                            sV4_C3F8 clr1;
                            sV4_C3F8 clr2;
                            func_001E91D0((void*)&pHUDDef[elemStart], &clr1);
                            func_001E91D0((void*)&pHUDDef[0x14], &clr2);
                            sV4_C3F8 clr = vu0Add_C3F8(vu0Scale_C3F8(vu0Sub_C3F8(clr2, clr1), p), clr1);
                            ((sFont_C3F8*)self->font)->color = tARGB_9AD0(clr.w, clr.x, clr.y, clr.z);
                            t2Vector scale1_;
                            t2Vector scale2;
                            getElemScale_9AD0(&pHUDDef[elemStart], &scale1_);
                            getElemScale_9AD0(&pHUDDef[0x14], &scale2);
                            t2Vector scale = (scale2 - scale1_) * p + scale1_;
                            ((sFont_C3F8*)self->font)->setScale(scale);
                            setDrawLayer_C3F8(pHUDDef[elemStart].blend);
                            renderExplodeText_C3F8(self, s, p, self->font, pos.x, pos.y);
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(2.0f, 2.0f);
                        }
                        break;
                    case 1:
                        if (currRenderFlags & 0x4000000) {
                            t2Vector scaleMultVect(1.0f, 1.0f);
                            if (pCurrRiderInfo->f70 >= 0.0f) {
                                scaleMultVect.y = scaleMultVect.x = confirmScale_C3F8(pCurrRiderInfo->f70, 0.2f);
                            }
                            renderText_C3F8(self, self->font, pHUDDef, 0x12, s, RiderIndex, 0, 0, 0, 0, 0x7F, 0x7F);
                            func_0021F338(self, pHUDDef, d, RiderIndex, 0, &scaleMultVect, 1.0f);
                        }
                        break;
                    case 4:
                        if (currRenderFlags & 0x4000000) {
                            char buffer[8];
                            sprintf(buffer, D_004A22D8, s);
                            if (p < 1.0f) {
                                tARGB_9AD0 colour = kTrickMultAnimColour;
                                float scaleMultVal = confirmScale_C3F8(p, 0.15f);
                                t2Vector scaleMultVect(scaleMultVal, scaleMultVal);
                                renderText_C3F8(self, self->font, pHUDDef, 0x1C, buffer, RiderIndex, &scaleMultVect, 0, &colour, 0, 0x7F, 0x7F);
                            } else {
                                renderText_C3F8(self, self->font, pHUDDef, 0x1C, buffer, RiderIndex, 0, 0, 0, 0, 0x7F, 0x7F);
                            }
                        }
                        break;
                    case 0x1C:
                        pBonusStr = D_004A22E0;
                        break;
                    case 0x1D:
                        pBonusStr = "LONG RAIL";
                        break;
                    case 0x1E:
                        pBonusStr = "LONG PRESS";
                        break;
                    case 0x1F:
                        pBonusStr = "LONG PLANT";
                        break;
                    case 0x20:
                        pBonusStr = "LONG GRAB";
                        break;
                    case 0x31:
                        cashPointCollectAnimFrame = p;
                        if ((currRenderFlags & 0x100000) && pCurrRiderInfo->f88 == 3) {
                            char buffer[32];
                            sprintf(buffer, "Collect +%s", getDollarString(hfx->displayInt));
                            renderText_C3F8(self, self->font, pHUDDef, 1, buffer, RiderIndex, 0, 0, 0, 0, 0x7F, 0x7F);
                        }
                        break;
                    case 0xA:
                        if (currRenderFlags & 0x200000) {
                            if (pCurrRiderInfo->f68 < 0.0f) {
                                break;
                            }
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(0.0f, 0.0f);
                            int endUberCharNum = uberCharUnlitStart + d;
                            t2Vector scaleBkgd = scale1;
                            scaleBkgd.x *= (pCurrRiderInfo->f68 - 0.5f) * 2.0f;
                            for (char UberIndex = uberCharUnlitStart; UberIndex < endUberCharNum; UberIndex++) {
                                t2Vector letterScale = scale1;
                                drawUberChar_C3F8(self, pHUDDef, pCurrRiderInfo, RiderIndex, UberIndex, &letterScale, scaleBkgd, 1, 0);
                            }
                            uberCharUnlitStart = endUberCharNum;
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(2.0f, 2.0f);
                        }
                        break;
                    case 0x21:
                        renderText_C3F8(self, (void*)self->bank428, pHUDDef, 0x35, "RECOVERED!", RiderIndex, 0, 0, 0, 0, 0x7F, 0x7F);
                        wipeoutMeterSuccessAnim = p;
                        wipeoutRecoverEarned = true;
                        wipeoutMeterFill = 1.0f;
                        break;
                    case 0xB:
                        if (wipeoutMeterSuccessAnim < 0.0f) {
                            wipeoutMeterFill = p;
                            wipeoutMeterSuccessAnim = 0.0f;
                        }
                        break;
                    case 0x19:
                        if (currRenderFlags & 0x100) {
                            if (cashPointClaimAnimFrame < 0.0f) {
                                renderText_C3F8(self, self->font, pHUDDef, 0x38, getDollarString(hfx->displayInt), RiderIndex, 0, 0, 0, 0, 0x7F, 0x7F);
                            } else {
                                t2Vector scale;
                                scale.x = cashPointClaimScaleMult;
                                scale.y = cashPointClaimScaleMult;
                                tARGB_9AD0 overrideColour = kLandTrickPointColourPeak;
                                renderText_C3F8(self, self->font, pHUDDef, 0x38, getDollarString(hfx->displayInt), RiderIndex, &scale, 0, &overrideColour, 0, 0x7F, 0x7F);
                            }
                        }
                        break;
                    case 0x2E:
                    case 0x2F:
                        if (!(currRenderFlags & 0x4000000)) break;
                        if (currRenderFlags & 0x200) {
                            setShadow_C3F8(self->font, 0.0f, 0.0f);
                            if (p >= 0.20715196430683136f) {
                                renderTextLerp_C3F8(self, self->font, pHUDDef, 0x12, 0x38, p, getDollarString(hfx->displayInt), RiderIndex, 0, 0, 0, 0, 0x7F, 0x7F);
                            } else {
                                float currSizeFrame = p * 4.82737398147583f;
                                tARGB_9AD0 overrideColour = kLandTrickPointColourPeak;
                                float sizeMult = confirmScale_C3F8(currSizeFrame, 0.2f);
                                t2Vector scale;
                                scale.x = sizeMult;
                                scale.y = sizeMult;
                                renderTextLerp_C3F8(self, self->font, pHUDDef, 0x12, 0x38, p, getDollarString(hfx->displayInt), RiderIndex, &scale, 0, &overrideColour, 0, 0x7F, 0x7F);
                            }
                            ((sFont_C3F8*)self->font)->shadow = t2Vector(2.0f, 2.0f);
                        }
                        break;
                    }
                }
            }
            if (!noHud) {
                if (pBonusStr != 0 && numViews == 1 && (currRenderFlags & 0x4000000)) {
                    renderText_C3F8(self, (void*)self->bank428, pHUDDef, 0, pBonusStr, RiderIndex, 0, 0, 0, 0, 0x7F, 0x7F);
                }
                if (wipeoutMeterSuccessAnim >= 0.0f) {
                    float wipeoutMeterScaleMult = 1.0f;
                    if (wipeoutMeterSuccessAnim < 0.3000219166278839f) {
                        wipeoutMeterScaleMult = confirmScale_C3F8(wipeoutMeterSuccessAnim * 3.333089828491211f, 0.15003453195095062f);
                    }
                    float alphaMult = 1.0f;
                    if (wipeoutMeterSuccessAnim > 0.5000368356704712f) {
                        alphaMult = 0.0f;
                    } else if (wipeoutMeterSuccessAnim > 0.299963116645813f) {
                        alphaMult = 1.0f - (wipeoutMeterSuccessAnim - 0.299963116645813f) * 4.998157501220703f;
                    }
                    t2Vector meterScaleMultVect;
                    meterScaleMultVect.x = wipeoutMeterScaleMult;
                    meterScaleMultVect.y = wipeoutMeterScaleMult;
                    func_0021D9A0(self, pHUDDef, pWipeoutMeterConfig, RiderIndex, !wipeoutRecoverEarned && (currRenderFlags & 0x1000000), &meterScaleMultVect, wipeoutMeterFill, alphaMult);
                }
                if (currRenderFlags & 0x200000) {
                    int drawLayerOffset = pHUDDef[5].blend - 1;
                    bool bOverride = pCurrRiderInfo->f64 >= 0.0f;
                    {
                        t2Vector pos;
                        t2Vector startPos;
                        t2Vector size;
                        tARGB_9AD0 clr;
                        getElemPos_9AD0(&pHUDDef[3], &startPos);
                        getElemSize_9AD0(&pHUDDef[3], &size, self->w538);
                        if (bOverride) {
                            clr = pCurrRiderInfo->col;
                            if (pCurrRiderInfo->f64 < 1.0f) {
                                size.x *= pCurrRiderInfo->f64;
                            } else {
                                size.x *= 2.0f - pCurrRiderInfo->f64;
                            }
                        } else {
                            func_001E91A8((void*)&pHUDDef[3], &clr);
                        }
                        calcPos_C3F8(self, &pos, startPos, size, scale1, pHUDDef[3].alignX, pHUDDef[3].alignY, RiderIndex);
                        setDrawLayer_C3F8(pHUDDef[3].blend);
                        renderBitmap_C3F8(self, self->w538, &pos, &size, &scale1, &clr);
                        pos.x -= 17.000978469848633f;
                        pos.y -= 17.000978469848633f;
                        size.x += 34.001956939697266f;
                        size.y += 34.001956939697266f;
                        if (pCurrRiderInfo->f64 >= 0.0f) {
                            setDrawLayer_C3F8(drawLayerOffset);
                            drawGlow_C3F8(self, &pCurrRiderInfo->col, &pos, &size, pCurrRiderInfo->f64, 1.0f, 1.0f, 0.2603548765182495f, 0.49998536705970764f);
                        }
                    }
                    {
                        tARGB_9AD0 clr;
                        tRect_9AD0 rect;
                        if (bOverride) {
                            clr = pCurrRiderInfo->col;
                        } else {
                            func_001E91A8((void*)&pHUDDef[4], &clr);
                        }
                        func_0021D1A0(self, pHUDDef, 4, 0, pGaugeConfig, 1.0f, &clr, RiderIndex, &rect, cashPointClaimScaleMult, 1.0f);
                        if (pCurrRiderInfo->f64 >= 0.0f) {
                            t2Vector glowPos(rect.x, rect.y);
                            t2Vector glowSize(rect.w, rect.h);
                            setDrawLayer_C3F8(drawLayerOffset);
                            drawGlow_C3F8(self, &pCurrRiderInfo->col, &glowPos, &glowSize, pCurrRiderInfo->f64, 1.5807327032089233f, 1.0296714305877686f, 0.2603548765182495f, 0.49998536705970764f);
                        }
                        int barState;
                        if (bOverride) {
                            clr = pCurrRiderInfo->col;
                            barState = 3;
                        } else {
                            func_001E91A8((void*)&pHUDDef[5], &clr);
                            barState = 1;
                        }
                        func_0021D1A0(self, pHUDDef, 5, barState, pGaugeConfig, 1.0f, &clr, RiderIndex, &rect, cashPointClaimScaleMult, 1.0f);
                        if (pCurrRiderInfo->f64 >= 0.0f) {
                            t2Vector glowPos(rect.x, rect.y);
                            t2Vector glowSize(rect.w, rect.h);
                            setDrawLayer_C3F8(drawLayerOffset);
                            drawGlow_C3F8(self, &pCurrRiderInfo->col, &glowPos, &glowSize, pCurrRiderInfo->f64, 3.8958261013031006f, 1.1872448921203613f, 0.2603548765182495f, 0.49998536705970764f);
                        }
                    }
                    if (uberCharUnlitStart < 9) {
                        ((sFont_C3F8*)self->font)->shadow = t2Vector(0.0f, 0.0f);
                        for (char UberIndex = uberCharUnlitStart; UberIndex < 9; UberIndex++) {
                            t2Vector letterScale = scale1;
                            drawUberChar_C3F8(self, pHUDDef, pCurrRiderInfo, RiderIndex, UberIndex, &letterScale, scale1, 0, 0);
                        }
                        ((sFont_C3F8*)self->font)->shadow = t2Vector(2.0f, 2.0f);
                    }
                    if ((currRenderFlags & 0x3000000) == 0x3000000) {
                        t2Vector pos;
                        t2Vector scale;
                        tARGB_9AD0 colour;
                        getElemPos_9AD0(&pHUDDef[0x49], &pos);
                        getElemScale_9AD0(&pHUDDef[0x49], &scale);
                        func_001E91A8((void*)&pHUDDef[0x49], &colour);
                        drawTextPictLine((tTextPictLine*)self->box560, pos, scale, *(tARGB*)&colour, pHUDDef[0x49].alignX, pHUDDef[0x49].alignY);
                    }
                }
                if ((currRenderFlags & 1) && pCurrRiderInfo->f44 >= 0) {
                    func_0021E1B0(self, pHUDDef, pCurrRiderInfo, RiderIndex);
                }
                if (currRenderFlags & 0x8000) {
                    func_002200C0(self, pHUDDef, pRider, RiderIndex);
                }
                if (currRenderFlags & 0x10000000) {
                    t2Vector startPos;
                    t2Vector pos;
                    t2Vector size;
                    t2Vector scale;
                    tARGB_9AD0 clr;
                    getElemPos_9AD0(&pHUDDef[0x4F], &startPos);
                    getElemSize_9AD0(&pHUDDef[0x4F], &size, self->w470);
                    getElemScale_9AD0(&pHUDDef[0x4F], &scale);
                    calcPos_C3F8(self, &pos, startPos, size, scale, pHUDDef[0x4F].alignX, pHUDDef[0x4F].alignY, RiderIndex);
                    func_001E91A8((void*)&pHUDDef[0x4F], &clr);
                    if (pRider->IsRidingFakie == pRider->IsGoofyStance) {
                        clr.r *= 0.2f;
                    }
                    setDrawLayer_C3F8(pHUDDef[0x4F].blend);
                    renderBitmap_C3F8(self, self->w470, &pos, &size, &scale, &clr);
                }
                cBE_getInterface_Fv(cBE_getBE(), 7);
                bool showTrophy = true;
                if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0 && pRider->mIsLocal != 0) {
                    showTrophy = (currRenderFlags & 0x40) != 0;
                }
                if (showTrophy) {
                    if (numViews < 2) {
                        cRider* trackerRider = pRider;
                        PC_HOOK(net_tracker_rider, (int)RiderIndex, &trackerRider); // PC: spectating (pc/net)
                        func_0020EDA0(pCurrRiderInfo->trophy, trackerRider);
                    } else {
                        func_0020FB40(pCurrRiderInfo->trophy, pRider, RiderIndex != 0);
                    }
                }
                if (currRenderFlags & 0x80) {
                    func_0021F9B0(self, pHUDDef, pRider, RiderIndex, cashPointCollectAnimFrame);
                }
                if (currRenderFlags & 0x403C00) {
                    if (currRenderFlags & 0x400000) {
                        func_0021FD38(self, pHUDDef);
                    }
                    int currMissionHUDElem = 0x30;
                    char* pMissionInt = cWScriptMan_TheWScriptMan;
                    cWScriptMan* mission = (cWScriptMan*)cWScriptMan_TheWScriptMan;
                    if ((currRenderFlags & 0x400) && mission->MissionPointsGoal >= 0) {
                        char strGoal[32];
                        sprintf(strGoal, "Goal: %d", mission->MissionPointsGoal);
                        renderText_C3F8(self, self->font, pHUDDef, currMissionHUDElem, strGoal, 0, 0, 0, 0, 0, 0x7F, 0x7F);
                        currMissionHUDElem++;
                    }
                    if (currRenderFlags & 0x800) {
                        char strCount[32];
                        sprintf(strCount, "Count: %d / %d", mission->MissionCount, mission->MissionCountMax);
                        renderText_C3F8(self, self->font, pHUDDef, currMissionHUDElem, strCount, 0, 0, 0, 0, 0, 0x7F, 0x7F);
                        currMissionHUDElem++;
                    }
                    if (currRenderFlags & 0x1000) {
                        float heightTotal = func_00309BA8(pMissionInt) * 0.01f;
                        int heightIntWhole = (int)heightTotal;
                        int heightIntFrac = (int)((heightTotal - (float)heightIntWhole) * 100.0f + 0.5f);
                        char strHeight[32];
                        sprintf(strHeight, "Height: %d.%02dm", heightIntWhole, heightIntFrac);
                        renderText_C3F8(self, self->font, pHUDDef, currMissionHUDElem, strHeight, 0, 0, 0, 0, 0, 0x7F, 0x7F);
                    }
                    if (currRenderFlags & 0x2000) {
                        char textBuffer[128];
                        gGenTrickName_view(textBuffer, &mission->MissionTrick, 0x80);
                        t2Vector size;
                        t2Vector pos;
                        t2Vector scale;
                        char pLines[5][50];
                        getElemSize_9AD0(&pHUDDef[0x33], &size, 0);
                        getElemPos_9AD0(&pHUDDef[0x33], &pos);
                        getElemScale_9AD0(&pHUDDef[0x33], &scale);
                        ((sFont_C3F8*)self->font)->setScale(scale);
                        char numLines = 0;
                        const char* pCurrStringPtr = textBuffer;
                        do {
                            pCurrStringPtr = wrapLine_C3F8(self->font, pCurrStringPtr, pLines[numLines], size.x);
                            numLines++;
                        } while (pCurrStringPtr != 0);
                        tARGB_9AD0 clr;
                        func_001E91A8((void*)&pHUDDef[0x33], &clr);
                        ((sFont_C3F8*)self->font)->color = clr;
                        setDrawLayer_C3F8(pHUDDef[0x33].blend);
                        float maxCharHeight = (float)((sFont_C3F8*)self->font)->count * ((sFont_C3F8*)self->font)->baseScale.y * scale.y;
                        float currPosY = ((cOVStateHUD1P*)self)->calcElemPosY(pos.y, maxCharHeight * (float)numLines, 1.0f, pHUDDef[0x33].alignY);
                        for (char LineIndex = 0; LineIndex < numLines; LineIndex++) {
                            float w = strWidth_C3F8(self->font, pLines[LineIndex]);
                            float currPosX = ((cOVStateHUD1P*)self)->calcElemPosX(pos.x, w, 1.0f, pHUDDef[0x33].alignX, 0);
                            func_00391CB0(self->font, currPosX, currPosY, pLines[LineIndex]);
                            currPosY += maxCharHeight;
                        }
                        {
                            sFont_C3F8* f = (sFont_C3F8*)self->font;
                            f->scale.X() = f->baseScale.x * scale1.x;
                            f->scale.Y() = f->baseScale.y * scale1.y;
                        }
                    }
                }
            }
        }
    }
    if (self->f3C4 != 0x50) {
        switch (self->f3C4) {
        case 8: {
            void* pElement = self->w434;
            t2Vector startPos;
            t2Vector pos;
            t2Vector size;
            t2Vector scale;
            tARGB_9AD0 clr;
            getElemPos_9AD0(&pHUDDef[8], &startPos);
            getElemSize_9AD0(&pHUDDef[8], &size, pElement);
            getElemScale_9AD0(&pHUDDef[8], &scale);
            float scaleMult = self->f3C0 * 0.6f + 0.4f;
            size.x *= scaleMult;
            size.y *= scaleMult;
            calcPos_C3F8(self, &pos, startPos, size, scale, pHUDDef[8].alignX, pHUDDef[8].alignY, 0);
            func_001E91A8((void*)&pHUDDef[8], &clr);
            clr.r = 1.0f - (self->f3C0 - 0.6f) * 1.6666666269302368f;
            setDrawLayer_C3F8(pHUDDef[8].blend);
            renderBitmap_C3F8(self, pElement, &pos, &size, &scale, &clr);
            break;
        }
        case 0x3A: {
            float t = self->f3C0;
            float alphaMult = 1.0f;
            if (t > 0.6f) {
                alphaMult = 1.0f - (t - 0.6f) * 1.6666666269302368f;
            }
            float scaleMult = t * 0.6f + 0.4f;
            tARGB_9AD0 colour;
            t2Vector scaleMultVect;
            scaleMultVect.x = scaleMult;
            scaleMultVect.y = scaleMult;
            const char* strMissionSuccessText = "MISSION SUCCESS";
            func_001E91A8((void*)&pHUDDef[0x3A], &colour);
            colour.r *= alphaMult;
            renderText_C3F8(self, self->font, pHUDDef, 0x3A, strMissionSuccessText, 0, &scaleMultVect, 0, &colour, 0, 0x7F, 0x7F);
            if (self->f3C8 > 0) {
                func_001E91A8((void*)&pHUDDef[0x3B], &colour);
                colour.r *= alphaMult;
                renderText_C3F8(self, self->font, pHUDDef, 0x3B, getDollarString(self->f3C8), 0, &scaleMultVect, 0, &colour, 0, 0x7F, 0x7F);
            }
            break;
        }
        }
    } else {
        int ticksLeft = getRaceC3F8()->CountdownTicksLeft;
        if (ticksLeft > 0) {
            int HUDNum = ticksLeft / 60;
            int Tick = ticksLeft % 60;
            float Percent = (float)Tick * 0.01666666753590107f;
            if (Tick != 0) HUDNum++;
            void** icons = &self->w434;
            void* pElement = icons[HUDNum];
            HUDNum += 8;
            float elemAlpha = 1.0f;
            if (Percent < 0.1f) {
                elemAlpha = Percent * 10.0f;
            } else if (Percent > 0.6f) {
                elemAlpha = 1.0f - (Percent - 0.6f) * 1.6666666269302368f;
            }
            const sHudElem_9AD0* e = &pHUDDef[HUDNum];
            t2Vector startPos;
            t2Vector pos;
            t2Vector size;
            t2Vector scale;
            tARGB_9AD0 clr;
            getElemPos_9AD0(e, &startPos);
            getElemSize_9AD0(e, &size, pElement);
            getElemScale_9AD0(e, &scale);
            float scaleMult = Percent * 0.6f + 0.4f;
            size.x *= scaleMult;
            size.y *= scaleMult;
            calcPos_C3F8(self, &pos, startPos, size, scale, e->alignX, e->alignY, 0);
            func_001E91A8((void*)e, &clr);
            clr.r = elemAlpha;
            setDrawLayer_C3F8(e->blend);
            renderBitmap_C3F8(self, pElement, &pos, &size, &scale, &clr);
        }
    }
    char* pNetwork = cGameComm_mGameComm;
    if (pNetwork != 0) {
        int netCountdownTicks = *(int*)(pNetwork + 0x3FC);
        if (netCountdownTicks > 0) {
            int countNum = (netCountdownTicks - 1) / 60 + 1;
            float percent = (float)(netCountdownTicks % 60) * 0.01666666753590107f;
            float elemAlpha = 1.0f;
            if (percent < 0.1f) {
                elemAlpha = percent * 10.0f;
            } else if (percent > 0.6f) {
                elemAlpha = 1.0f - (percent - 0.6f) * 1.6666666269302368f;
            }
            tARGB_9AD0 colour;
            func_001E91A8((void*)&pHUDDef[0x44], &colour);
            float scaleMultVal = percent * 0.6f + 0.4f;
            colour.r *= elemAlpha;
            t2Vector scaleMult;
            scaleMult.x = scaleMultVal;
            scaleMult.y = scaleMultVal;
            char timerText[4];
            sprintf(timerText, str_pct_d_j, countNum);
            unsigned short* ustrResuming = SSXApp->FELocale->getStringByHash(GetHashValue32("kT_OVRCMNResumingGame"));
            renderTextW_C3F8(self, (void*)self->bank428, pHUDDef, 0x43, ustrResuming, 0, 0, 0, 0, 0, 0x7F, 0x7F);
            renderText_C3F8(self, (void*)self->bank428, pHUDDef, 0x44, timerText, 0, &scaleMult, 0, &colour, 0, 0x7F, 0x7F);
        }
        int time = getRaceC3F8()->EndOfRaceTimer;
        if (time > 0) {
            int sec = (int)((float)time * 0.01666666753590107f);
            int MIN = sec / 60;
            sec = sec % 60;
            unsigned short* ustrTimeLeft = SSXApp->FELocale->getStringByHash(GetHashValue32("kT_OVRCMNTimeLeft"));
            for (int i = 0; i < 2; i++) {
                cRider* pRider = SSXApp->Game->AI->Riders[i];
                if (isPastFinishLine_C3F8(pRider) && pRider->mIsLocal != 0) {
                    ustrTimeLeft = SSXApp->FELocale->getStringByHash(GetHashValue32("kT_OVRCMNWaitPlayer"));
                    break;
                }
            }
            renderTextW_C3F8(self, (void*)self->bank428, pHUDDef, 0x47, ustrTimeLeft, 0, 0, 0, 0, 0, 0x7F, 0x7F);
            renderTimeElem_C3F8(self, 0, MIN, sec, 0, 0, pHUDDef, 0x48, 0, 0, 0, 0);
        }
    }
    if (!noHud) {
        if (self->f3CC & 4) {
            const tARGB_9AD0 warningColour = kTimeExpiryWarningColour;
            // Host (round SU, fork issue #61): renderTime1 sets no layer, so the race clock takes the last element's.
            // With none drawn before it (an online spectator watching a computer: the local rider's finished panel
            // draws nothing) that is the reset draw state's, under the 2D layers (9 and up), and the native 2D layout
            // (host/gfx/overlay.cpp) took the clock for the world's: stretched to the picture's width. Below the 2D
            // layers it now takes its element's own layer (10); a layer in force from an element keeps the PS2's way.
            if (((((sRSw_C3F8*)drawStateTop_C3F8())->f8 >> 5) & 31) < 9) {
                setDrawLayer_C3F8(pHUDDef[0x1A].blend);
            }
            renderTimeElem_C3F8(self, self->f17C, self->f180, self->f184, self->f188, (self->f3CC & 8) != 0, pHUDDef, 0x1A, 0, 0, 0, self->f3D0 >= 0.5f ? &warningColour : 0);
        }
        if (self->f3CC & 0x80000) {
            tARGB_9AD0 colour = kMailColourNormal;
            if (*(float*)((char*)self + 0x164) > 0.5f) {
                colour = kMailColourHilite;
            }
            t2Vector startPos;
            t2Vector pos;
            t2Vector size;
            t2Vector scale;
            getElemPos_9AD0(&pHUDDef[0x3D], &startPos);
            getElemSize_9AD0(&pHUDDef[0x3D], &size, self->icons[4]);
            getElemScale_9AD0(&pHUDDef[0x3D], &scale);
            calcPos_C3F8(self, &pos, startPos, size, scale, pHUDDef[0x3D].alignX, pHUDDef[0x3D].alignY, 0);
            setDrawLayer_C3F8(pHUDDef[0x3D].blend);
            renderBitmap_C3F8(self, self->icons[4], &pos, &size, &scale, &colour);
        }
    }
    drawStateTop_C3F8()--;
    D_004A289C_C3F8->PopViewport();
    D_004A289C_C3F8->PopView();
}
