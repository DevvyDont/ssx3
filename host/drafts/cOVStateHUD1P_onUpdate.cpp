extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
#include "ai/ridermetrix.h"            /* host: cRiderMetrix::Totals and its HUD effect slots (rider->mMetrix) */
#include "ai/hudfx.h"                  /* host: cHUDFX */
#include "main/gamemode.h"             /* host: cGameModeMan (SSXApp->GameModeMan) */
#include "main/gameviewman.h"          /* host: cGameViewMan::m_uiNumView */
#include "wscript/wscriptman.h"        /* host: cWScriptMan's local-mission state */
#include "scripter/ssxscriptengine.h"  /* host: cSSXScriptEngine::mPlayingNISList */
#include "pc_hook.h"
// Host (round S0b): a copy of the allc draft that reads members. The draft viewed cAI (SSXApp->Game->AI), cRider,
// cWScriptMan and cSSXScriptEngine at their retail offsets; all four are polymorphic and the host puts each vptr at 0
// (include/layout.h), so the views read the wrong words (crash 13: a NULL rider from cAI::Riders, fault 0x790). The
// player's rider was the g++ 2.95 virtual-base pointer at cPlayer + 0x18; here it is the cPlayer -> cRider conversion.
// cGameModeMan and cHUDFX are plain structs (same layout), read through their members too.
// Declared in the unit when this draft was scored (renamed since; bound below).
extern "C" cSSXAudio* bxAudio_A930() __asm__("cAudioInterface_bxAudio");
extern "C" float func_00391FB0(void* self, const char* str, void* out, int n, float sx, float sy) __asm__("cFont_textExtent");

// HUD font (FEFONT / HUDFONT bank): line height, shadow offset, base and current scale.
struct sFont_A930 {
    char pad0[0x14];
    int count;              // 0x14 line height in pixels
    char pad18[0x28 - 0x18];
    t2Vector shadow;        // 0x28
    float f30, f34;         // 0x30 base scale
    float f38, f3C;         // 0x38 current scale
    void setScale(const t2Vector& s)
    {
        f38 = f30 * s.x;
        f3C = f34 * s.y;
    }
};

// One line of the track title box (0x68 bytes).
struct sLine_A930 {
    char text[0x60];
    float w;                // 0x60
    float h;                // 0x64
    char* str() { return text; }
};

// One rank row of the score target box (0x18 bytes).
struct sRank_A930 {
    char text[0x10];
    int id;                 // 0x10 AI index of the rider holding it, or -1
    float w;                // 0x14
};

struct sHUD_A930 {
    char pad0[0x48];
    sRiderPanel panels[2];      // 0x048
    int f160;                   // 0x160
    float f164, f168;           // 0x164
    char pad16C[0x17C - 0x16C];
    int hours, mins, secs, hundredths; // 0x17C
    unsigned f18C;              // 0x18C
    float f190, f194, f198;     // 0x190
    sLine_A930 lines[5];        // 0x19C
    int nLines;                 // 0x3A4
    int lastLine;               // 0x3A8
    float titleW, titleH;       // 0x3AC
    unsigned f3B4;              // 0x3B4
    char pad3B8[0x3C0 - 0x3B8];
    float f3C0;                 // 0x3C0
    int f3C4, f3C8;             // 0x3C4
    int flags;                  // 0x3CC
    float f3D0;                 // 0x3D0
    int f3D4, f3D8;             // 0x3D4
    sRank_A930 ranks[3];        // 0x3DC
    float rankW;                // 0x424
    sFont_A930* bank;           // 0x428
    sFont_A930* font;           // 0x42C
    char pad430[0x55C - 0x430];
    int rnd;                    // 0x55C
    char box560[0x944 - 0x560]; // 0x560
    unsigned short msg[0x80];   // 0x944
    float fA44;                 // 0xA44
    char padA48[0xC94 - 0xA48];
    float fC94;                 // 0xC94
};

/** HUD effect slot @p k of @p metrix (its cHUDFX array; 0 before the rider is linked). */
static inline cHUDFX* getSlot_A930(cRiderMetrix* metrix, int k)
{
    cHUDFX* fx = metrix->HUDfx;
    return fx ? &fx[k] : 0;
}

/** True when the slot holds an effect (kHFX_Null marks a free slot). */
static inline int isActive_A930(const cHUDFX* fx) { return fx->ID != kHFX_Null; }

/** The part of the effect's decay still to run: CurDecay / MaxDecay. */
static inline float ratio_A930(const cHUDFX* fx) { return fx->CurDecay / fx->MaxDecay; }

/** The race's AI (cGame::AI). */
static inline cAI* race_A930() { return SSXApp->Game->AI; }

// Ramp t by dt up to max; once at max, end it (t = -1) and report 0.
static inline int ramp_A930(float& t, float dt, float max)
{
    if (t >= max) {
        t = -1.0f;
        return 0;
    }
    t += dt;
    if (t > max) t = max;
    return 1;
}

// Advance a looping phase (in memory) by dt, wrapping into (0, max].
static inline void cycle_A930(float& t, float dt, float max)
{
    t += dt;
    while (t > max) t -= max;
}

// Advance a looping phase by dt, wrapping a register copy into (0, max].
static inline void cycleR_A930(float& t, float dt, float max)
{
    t += dt;
    if (t > max) {
        float v = t;
        do {
            v -= max;
        } while (v > max);
        t = v;
    }
}

// lo <= x <= hi as one unsigned compare (inline: the bound stays a register, sltu/xori).
static inline int inRange_A930(int x, int lo, int hi) { return (unsigned)(x - lo) <= (unsigned)(hi - lo); }

static inline int isPastFinishLine_A930(cRider* rider) { return rider->mFinishTime >= 0.0f; }

/** cSSXScriptEngine::mPlayingNISList != 2 (IsNISActive's test). */
static inline int f550_A930(cSSXScriptEngine* engine) { return engine->mPlayingNISList != 2; }

extern "C" void func_001E94E0_A930(void* self, char* str, void* font, sVec2f* pos) __asm__("makeTextPictLineAscii");
extern "C" char* func_00392430(void* f, const char* str, char* dst, int max, float sx, float width) __asm__("cFont_textSmartLimit");
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" int func_004139F8(float f) __asm__("fptoui");
extern "C" int func_00145E68(void* self, int index, int kind) __asm__("cBENewPlayerInterface_hasVisitedPeakWC");
extern "C" void func_0020ED20(void) __asm__("updateRadarRiders");

extern char cBENewRaceInterface_newRace_raw[] __asm__("cBENewRaceInterface_newRace");
extern int D_00478078[];
extern int cBENetworkInterface_networkOpt[];
extern int cPauseState_Flags;
extern const sHudElem_9AD0 D_00477120;
extern const sHudElem_9AD0 D_00476BEC;
extern char* D_004A227C;
extern int cGameModeMan_uiFinalScores[];
extern int cGameModeMan_iCharRank[];
// The scored draft referenced D_004A2138 ("%d"), which is now str_pct_d_j (a later rename pass mapped it to str_pct_d_e).
extern char str_pct_d_j[];
extern cWScriptMan* TheWScriptMan_A930 __asm__("cWScriptMan_TheWScriptMan");
extern int D_005308D0[];
extern tARGB_9AD0 kUberGlowColourLevel1;
extern tARGB_9AD0 kUberGlowColourLevel2;
extern tARGB_9AD0 kUberGlowColourLevel3;
extern tARGB_9AD0 kUberGlowColourLevel4;
extern int cHUDRadar_showRadarFlag;

// In-race HUD update (vtable slot 0x004741C4): HUD flags, title box, score targets, timers, per-rider panels.
extern "C" void cOVStateHUD1P_onUpdate(void* vself)
{
    sHUD_A930* self = (sHUD_A930*)vself;
    cGameModeMan* info;
    int mode;
    int hasTargets = 0;
    cBE_getInterface_Fv(cBE_getBE(), 0);
    signed char* g = (signed char*)cBENewRaceInterface_newRace_raw;
    int hudEvent = g[0x4A];
    mode = g[0x48];
    PC_HOOK(freeride_hud, &hudEvent, &mode); // PC: a standalone free ride's HUD (pc/tracks/freeride.cpp)
    self->flags = D_00478078[hudEvent] | (self->flags & 0x70000);
    PC_HOOK(freestyle_hud, &self->flags); // PC: a solo Freestyle has no standings panel (pc/tracks/freestyle.cpp)
    info = SSXApp->GameModeMan;
    if (info->iHeatNum == 2) {
        hasTargets = inRange_A930(mode, 1, 3);
    }
    if (info->bHasPointTarget != 0) {
        self->flags = (self->flags | 0x22) & 0xFFFFFEFF;
    }
    cAI* race = race_A930();
    if (race->NumberOfPlayersAllocated + race->NumberOfComputersAllocated >= 2) {
        self->flags = (self->flags | 1) & 0xFFFFFFCF;
        cBE_getInterface_Fv(cBE_getBE(), 7);
        if (g[0x49] != 2 || cBENetworkInterface_networkOpt[0] != 0) {
            if (mode != 0 && mode != 5) {
                self->flags |= 0x8000000;
            }
        }
    }
    // PC (round UX2): online trick events: the standings panel with every rider's live score (pc/net/format.cpp)
    int liveId[3], liveScore[3];
    const int live = PC_HOOK_HANDLED(net_hud_standings, &self->flags, liveId, liveScore);
    int timer = 0;
    if (mode != 4) {
        int type = race_A930()->CurrentAIState;
        if (type != 6) {
            timer = 1;
            if (type != 5) {
                self->flags &= 0xFFFFFFFE;
            }
        } else {
            self->flags &= 0xFFFFFFCF;
        }
    }
    if (!(cPauseState_Flags & 8) && f550_A930(ScriptEngine) && ScriptEngine->IsActiveNISSkippable()
        && !PC_HOOK_HANDLED(nis_skip_prompt, 0)) { // PC: no prompt where no skip is taken (pc/net/dropin.cpp)
        if (self->fC94 >= 0.0f) {
            cycle_A930(self->fC94, 0.008333333767950535f, 1.0f);
        } else {
            self->fC94 = 0.0f;
        }
    } else {
        self->fC94 = -1.0f;
    }
    if (cPauseState_Flags & 1) return;

    if (self->flags & 0x10000) {
        float t = self->f190;
        float lineH = 0.0f;
        if (t < 0.0f) {
            self->f190 = 0.0f;
            self->f194 = 0.0f;
            self->f198 = 0.0f;
            self->nLines = 0;
            self->lastLine = 0;
            t2Vector zero(0.0f, 0.0f);
            float totalH;
            float maxW = totalH = 0.0f;
            t2Vector sc;
            getElemScale_9AD0(&D_00477120, &sc);
            self->font->setScale(sc);
            self->bank->setScale(t2Vector(sc.x * 0.7500171661376953f, sc.y * 0.7500171661376953f));
            self->font->shadow = zero;
            self->bank->shadow = zero;
            lineH = (float)self->bank->count * self->bank->f34 * sc.y * 0.7500171661376953f;
            cSSXAudio* audio = bxAudio_A930();
            strcpy(self->lines[self->nLines].text, D_004A227C);
            self->lines[self->nLines].w = func_00391FB0(self->font, self->lines[self->nLines].str(), 0, 0, self->font->f38, self->font->f3C);
            if (maxW < self->lines[self->nLines].w) maxW = self->lines[self->nLines].w;
            totalH = self->lines[self->nLines].h = 20.99884033203125f;
            self->nLines++;
            const char* p = audio->GetSongTitle(-1);
            int last;
            do {
                p = func_00392430(self->bank, p, self->lines[self->nLines].str(), 0x60, self->bank->f38, 300.0f);
                self->lines[self->nLines].w = func_00391FB0(self->bank, self->lines[self->nLines].str(), 0, 0, self->bank->f38, self->bank->f3C);
                if (maxW < self->lines[self->nLines].w) maxW = self->lines[self->nLines].w;
                self->lines[self->nLines].h = lineH;
                last = self->nLines;
                totalH += self->lines[self->nLines++].h;
            } while (p != 0);
            self->lastLine = last;
            self->lines[last].h += 2.999871015548706f;
            totalH += 2.999871015548706f;
            strcpy(self->lines[self->nLines].text, audio->GetSongArtist(-1));
            self->lines[self->nLines].w = func_00391FB0(self->bank, self->lines[self->nLines].str(), 0, 0, self->bank->f38, self->bank->f3C);
            if (maxW < self->lines[self->nLines].w) maxW = self->lines[self->nLines].w;
            self->lines[self->nLines].h = lineH;
            totalH += self->lines[self->nLines].h;
            self->nLines++;
            strcpy(self->lines[self->nLines].text, audio->GetSongAlbum(-1));
            self->lines[self->nLines].w = func_00391FB0(self->bank, self->lines[self->nLines].str(), 0, 0, self->bank->f38, self->bank->f3C);
            if (maxW < self->lines[self->nLines].w) maxW = self->lines[self->nLines].w;
            self->lines[self->nLines].h = lineH;
            totalH += self->lines[self->nLines].h;
            self->nLines++;
            self->titleW = maxW + 40.0f;
            self->titleH = totalH + 28.00471305847168f;
            t2Vector shadow;
            shadow.x = 2.0f;
            shadow.y = 2.0f;
            {
                t2Vector one;
                one.x = 1.0f;
                one.y = 1.0f;
                self->font->setScale(one);
            }
            {
                t2Vector one;
                one.x = 1.0f;
                one.y = 1.0f;
                self->bank->setScale(one);
            }
            self->font->shadow = shadow;
            self->bank->shadow = shadow;
        } else {
            t += 0.01666666753590107f;
            self->f190 = t;
            if (t < 0.4000000059604645f) {
                self->f198 = 0.0f;
                self->f194 = t * 2.5f;
            } else if (t < 0.800000011920929f) {
                self->f194 = 1.0f;
                self->f198 = (t - 0.4000000059604645f) * 2.5f;
            } else if (t < 7.199999809265137f) {
                self->f194 = 1.0f;
                self->f198 = 1.0f;
            } else if (t < 7.599999904632568f) {
                self->f194 = 1.0f;
                self->f198 = 1.0f - (t - 7.199999809265137f) * 2.5f;
            } else if (t < 8.0f) {
                self->f198 = 0.0f;
                self->f194 = 1.0f - (t - 7.599999904632568f) * 2.5f;
            } else {
                self->f3B4 = 0xF0000000;
                self->flags &= 0xFFFEFFFF;
                self->f190 = -1.0f;
                self->f194 = 0.0f;
                self->f198 = 0.0f;
                self->nLines = 0;
                self->lastLine = 0;
            }
        }
    }

    if (self->flags & 0x10) {
        cRider* rider = race_A930()->Players[0];
        int score = rider->mMetrix->Totals.TotalPoints;
        if (hasTargets) {
            score += (int)info->getHeatScore(rider->getAIIndex(), 0);
        }
        t2Vector sc;
        getElemScale_9AD0(&D_00476BEC, &sc);
        self->font->setScale(sc);
        self->rankW = 0.0f;
        int k = 0;
        for (signed char i = 0; i < 3; i++) {
            char* buf = self->ranks[i].text;
            if (live) {                         // PC: the live standings (a place no rider holds: empty, not drawn)
                self->ranks[i].id = liveId[i] < -1 ? -1 : liveId[i];
                buf[0] = 0;
                if (liveId[i] >= -1)
                    sprintf(buf, str_pct_d_j, liveScore[i]);
                float lw = func_00391FB0(self->font, buf, 0, 0, self->font->f38, self->font->f3C);
                self->ranks[i].w = lw;
                if (self->rankW < lw) self->rankW = lw;
                continue;
            }
            int need = cGameModeMan_uiFinalScores[(signed char)cGameModeMan_iCharRank[k]];
            if (score >= need) {
                self->ranks[i].id = rider->getAIIndex();
                sprintf(buf, str_pct_d_j, score);
                score = -1;
            } else {
                self->ranks[i].id = -1;
                k++;
                sprintf(buf, str_pct_d_j, need);
            }
            float w = func_00391FB0(self->font, buf, 0, 0, self->font->f38, self->font->f3C);
            self->ranks[i].w = w;
            if (self->rankW < w) self->rankW = w;
        }
        for (signed char i = 0; i < 3; i++) {
            self->ranks[i].w = self->rankW - self->ranks[i].w;
        }
    }

    PC_HOOK(career_hud_bank, 1); // PC: a co-op career: the shown rider's Big Challenge (pc/ctm/coopmission.cpp)
    cWScriptMan* ev = TheWScriptMan_A930;
    unsigned id = ev->LocalMissionId;
    if (id != 0xFFFFFFFF && ev->isLocalMissionActive()) {
        self->f18C = id;
        self->flags = (self->flags | 0x400000) & 0xFFFFFF7F;
        if (ev->MissionPointsEnable != 0) self->flags = (self->flags | 0x400) & 0xFFFFFCFD;
        if (ev->MissionCountEnable != 0) self->flags |= 0x800;
        if (ev->MissionHeightEnable != 0) self->flags |= 0x1000;
        if (ev->MissionTrickEnable != 0) self->flags |= 0x6000;
        if (ev->MissionTicksEnable != 0) timer = 2;
    }
    const int missionTicks = ev->MissionTicks, missionTicksDir = ev->MissionTicksDir; // PC: read with the bank above
    PC_HOOK(career_hud_bank, 0);

    if (self->f3C4 != 0x50) {
        if (!ramp_A930(self->f3C0, 0.01666666753590107f, 1.0f)) {
            self->f3C0 = 0.0f;
            self->f3C4 = 0x50;
        }
    }
    if (self->flags & 0x20000) {
        if (!ramp_A930(self->fA44, 0.003333485685288906f, 1.0f)) {
            self->msg[0] = 0;
            self->flags &= 0xFFFDFFFF;
        }
    }

    int found = 0;
    PC_HOOK(freeroam_hud, &self->flags, &timer); // PC: a multi-rider free ride's HUD: the session clock (pc/net)
    if (timer != 0) {
        int t;
        int warn;
        self->flags |= 4;
        if (timer == 1) {
            warn = 0;
            cAI* r = race_A930();
            t = r->EventTimerTick;
            if (info->bIsTimedEvent != 0) {
                warn = timer;
                if ((D_005308D0[0] >> 9) & 1) warn = 0;
            }
            if (warn) {
                t = func_004139F8((float)SSXApp->GameModeMan->uiTimeLimit * 0.01666666753590107f) * 60 - t;
                PC_HOOK(net_hud_clock, &t); // PC: online Jam: the local rider's own clock (pc/net/format.cpp)
            }
        } else {
            warn = missionTicksDir < 0;
            t = missionTicks;
            self->flags |= 8;
        }
        PC_HOOK(freeroam_hud_clock, &t, &warn); // PC: a multi-rider free ride's session time left (pc/net)
        int low = 600;                          // PC: online, the stopwatch turned countdown (pc/net/leaver.cpp)
        PC_HOOK(net_finish_clock, &t, &warn, &self->flags, &low);
        if (t <= 0) {
            self->hours = 0;
            self->mins = 0;
            self->secs = 0;
            self->hundredths = 0;
        } else {
            float s = (float)t * 0.01666666753590107f;
            int secs = (int)s;
            if (!(self->flags & 8)) {
                self->hundredths = 0;
                if (warn) {
                    if (t - secs * 60 > 0) secs++;
                }
            } else {
                self->hundredths = (int)((s - (float)secs) * 100.0f);
            }
            self->hours = secs / 3600;
            int rem = secs % 3600;
            self->mins = rem / 60;
            self->secs = rem % 60;
        }
        if (warn && low < 0) {
            self->f3D0 = 0.5f;
        } else if (warn && t <= low) {
            if (t > 0) {
                float& ph = self->f3D0;
                if (ph < 0.0f) {
                    ph = 0.0f;
                } else {
                    cycle_A930(ph, 0.01666666753590107f, 1.0f);
                }
            } else {
                self->f3D0 = 0.5f;
            }
        } else {
            self->f3D0 = -1.0f;
        }
    }

    if (self->f160 != 0 && self->f3D4 == 0 && self->f3D8 == 0) {
        self->flags |= 0x80000;
        cycleR_A930(self->f164, 0.01666666753590107f, 1.0f);
        if (!ramp_A930(self->f168, 0.01666666753590107f, 5.0f)) {
            self->f160 = 0;
            self->f164 = 0.0f;
            self->flags &= 0xFFF7FFFF;
            self->f168 = 0.0f;
        }
    }

    if (SSXApp->Game->ViewMan->m_uiNumView >= 2) {
        self->flags &= 0xFEFFFFFF;
    }

    int hideAll = 0;
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 1);
    cBE_getInterface_Fv(cBE_getBE(), 4);
    sGameOpts_9AD0 opts = cBEOptionInterface_mOption;
    if ((opts.flags & 0xC0000000) == 0x40000000) {
        hideAll = 1;
        int f = self->flags;
        self->flags = f & 0xF8EF7FBF;
        if (!(f & 0x2000)) self->flags &= 0xFFFFBFFF;
    }
    if (race_A930()->isRaceFinished()) {
        self->flags &= 0x170000;
    }

    for (int i = 0; i < 2;) {
        sRiderPanel* p = &self->panels[i];
        p->f80 = 0;
        p->f84 = 0;
        p->f7C = 0;
        p->f88 = 0;
        if (p->aiIndex < 0) break;
        cRider* rider = race_A930()->Riders[p->aiIndex];
        if (hasTargets) {
            p->f7C = (int)info->getHeatScore(rider->getAIIndex(), 0);
        }
        if (mode != 4 && isPastFinishLine_A930(rider)) {
            if (rider->mDidNotFinish) p->f88 = 2; else p->f88 = 1;
            i++;
            p->f80 = 0xFFEFFFFF;
            continue;
        }
        if (func_00145E68(iface, p->aiIndex, 1) || func_00145E68(iface, p->aiIndex, 2)) {
            p->f80 |= 0x1000000;
        }
        cRiderMetrix* metrix = rider->mMetrix;
        if (self->flags & 0x100000) {
            if ((self->flags & 4) && (metrix->hasActiveHUDfx(0x29) || metrix->hasActiveHUDfx(0x2A) || metrix->hasActiveHUDfx(0x2B))) {
                p->f80 |= 0x100000;
            } else if (metrix->hasActiveHUDfx(0x33)) {
                p->f88 = 4;
            } else if ((self->flags & 0x4000) && metrix->hasActiveHUDfx(0x32)) {
                p->f88 = 5;
            } else if (metrix->hasActiveHUDfx(0x2C)) {
                p->f88 = 6;
            }
        }
        if (metrix->hasActiveHUDfx(0x31)) {
            p->f84 |= 0x80;
            p->f80 |= 0x8400031;
            if (p->f88 == 0 || p->f88 >= 4) p->f88 = 3;
        }
        if (metrix->hasActiveHUDfx(0xB) || metrix->hasActiveHUDfx(0x21)) {
            p->f80 |= 0x4000;
        }
        if (self->flags & 1) {
            int idle = rider->RaceRanking == 0;
            if (p->f44 >= 0) {
                if (p->f48 >= 0.0f) {
                    ramp_A930(p->f48, idle ? 0.026456888765096664f : 0.1484171599149704f, 1.0f);
                }
                if (p->f44 != rider->RaceRanking) p->f48 = 0.0f;
            }
            p->f44 = rider->RaceRanking;
            if (idle) {
                if (p->f4C >= 0.0f) {
                    i++;
                    cycle_A930(p->f4C, 0.026782158762216568f, 2.0f);
                } else {
                    i++;
                    p->f4C = 0.0f;
                }
            } else {
                i++;
                p->f4C = -1.0f;
            }
        } else {
            i++;
            if (p->f44 >= 0) {
                p->f48 = -1.0f;
                p->f44 = -1;
                p->f4C = -1.0f;
            }
        }
        cHUDFX* s = getSlot_A930(metrix, 9);
        if (isActive_A930(s)) {
            int tier = s->Data;
            if (tier < 5) {
                p->col = kUberGlowColourLevel1;
            } else if (tier < 10) {
                p->col = kUberGlowColourLevel2;
            } else if (tier == 10) {
                p->col = kUberGlowColourLevel3;
            } else {
                p->col = kUberGlowColourLevel4;
            }
            float r = ratio_A930(s);
            if (r == 1.0f) {
                p->f64 = -1.0f;
                self->rnd = (self->rnd + 1) % 2;
                func_001E94E0_A930(self->box560, D_004A21D0[self->rnd], self->bank, &D_004A4F50);
            } else {
                float& ph = p->f64;
                if (ph < 0.0f) {
                    ph = 1.0f;
                } else {
                    cycleR_A930(ph, 0.03333333507180214f / ((1.0f - r) * 0.9104143977165222f + 0.029972560703754425f), 2.0f);
                }
                if (!metrix->hasActiveHUDfx(0) && !metrix->hasActiveHUDfx(0x21) && !metrix->hasActiveHUDfx(0xB)) {
                    p->f84 |= 0x2000000;
                }
            }
        } else {
            p->f64 = -1.0f;
        }
        cHUDFX* s10 = getSlot_A930(metrix, 10);
        if (isActive_A930(s10)) {
            if (p->f68 < 0.0f) {
                p->f68 = 0.5f;
            } else {
                cycle_A930(p->f68, 0.08791634440422058f, 1.0f);
            }
        } else {
            p->f68 = -1.0f;
        }
        cHUDFX* s1 = getSlot_A930(metrix, 1);
        if (isActive_A930(s1)) {
            int v = s1->Data;
            if (p->f70 >= 0.0f) {
                ramp_A930(p->f70, 0.02083333395421505f, 1.0f);
            }
            if (p->f6C >= 0 && p->f6C != v) p->f70 = 0.0f;
            p->f6C = v;
        } else if (p->f6C >= 0) {
            p->f70 = -1.0f;
            p->f6C = -1;
        }
        if (self->flags & 0x20) {
            int score = metrix->Totals.TotalPoints;
            int target = info->uiPointTarget;
            if (p->f78 >= 0.0f) {
                ramp_A930(p->f78, 0.01666666753590107f, 1.0f);
            } else if (p->f74 == 0) {
                if (!(score < target)) {
                    p->f78 = 0.0f;
                    p->f74 = 1;
                }
            } else if (score < target) {
                p->f74 = 0;
                p->f78 = -1.0f;
            }
        } else if (p->f74 != 0 && info->bHasPointTarget == 0) {
            p->f74 = 0;
            p->f78 = -1.0f;
        }
        if (!found) {
            cHUDFX* s26 = getSlot_A930(metrix, 26);
            if (isActive_A930(s26) && ratio_A930(s26) == 0.0f) {
                self->f3C0 = 0.0f;
                self->f3C4 = 8;
                found = 1;
                self->f3C8 = 0;
            }
            if (!found) {
                cHUDFX* s27 = getSlot_A930(metrix, 27);
                if (isActive_A930(s27)) {
                    self->flags |= 0x400000;
                    if (ratio_A930(s27) == 0.0f) {
                        self->f3C0 = 0.0f;
                        self->f3C4 = 0x3A;
                        found = 1;
                        self->f3C8 = s27->DisplayInt;
                    }
                }
            }
        }
        if (hideAll) {
            p->f84 &= 0xF8EF7FBF;
        }
    }
    if (self->f3C4 != 0x50) {
        self->flags &= 0xFFEFFFFF;
    }
    cHUDRadar_showRadarFlag = (self->flags >> 6) & 1;
    func_0020ED20();
    PC_HOOK(marathon_radar, self->flags); // PC: a Marathon run's progress bar: the whole run (pc/net/marathon.cpp)
}
