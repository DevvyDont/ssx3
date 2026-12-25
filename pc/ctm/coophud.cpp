// pc/ctm/coophud.cpp: online Conquer the Mountain, the co-op presentation (round K13, 2026-12-21; docs/online/
// CTM3_TECH.md 11; CTM3_DESIGN.md 6, 9). Host build only; behind the race descriptor's "career 2" (a co-op career
// segment): inert without it. Presentation only: it reads the simulation (the records, the world's parks and asks,
// the event's heats), never writes it; its queue is per machine, never rolled back, and the server draws nothing.
//
//  - The notices (PcCtmNotice): the partner's collectible (coop.cpp), Big Challenge (coopmission.cpp), park (world.cpp:
//    dropped, the lodge) and medal (a co-op event's lock, below), and at a segment's start whether the partner joined,
//    left or is back (this process's previous segment: PcCtmCoopHudBegin). Each shows once its race tick has run and
//    is confirmed online (a rollback may still undo it; a formatter drops one that no longer holds), for 3 s of race
//    ticks (the last half second fading; a held heat's end holds it), at most two at once, in the style of the HUD's
//    own message box (element 0x3E, cOVStateHUD1P::onRender2D's handleEvent 12 message: the front end's font, the
//    box's backdrop colour kMessageBkgdColour padded 5) but not in its place: the bottom centre is the trick's name and
//    the meters' lines (elements 0x1D, 0x33-0x37, 0x43-0x49) and the centre band the game's own messages (0x3A / 0x3B:
//    a challenge's success, a collectible's cash), so the boxes stand in a narrow column at the left (190 wide, the
//    text a little smaller than the box's, broken at spaces), under the collectibles (a race's place), a card first.
//  - The cards (their text from PcCtmGateCard and PcCtmMissionCard): the co-op prompts (the gate's ask and the
//    Transport vote: world.cpp; a Big Challenge's offer and retry: coopmission.cpp) in that same column, the pad's
//    buttons as the game shows a button (a text-and-picture line at the skip prompt's size, the button page's Cross
//    and Triangle in the line's square tile: host/gfx/prompts.cpp redraws them as the device in use shows them,
//    pc/net/frprompt.cpp's way).
//  - The results for two (event.cpp's K11 numbers, PcCtmEventCoopResult): from a co-op heat's end (confirmed) to the
//    next heat's start, a card under the finish's big text with both riders' places, the duo's place and points and
//    what comes next; after the last heat the duo's medal and each career's place, medal and cash, kept for the
//    results screen after the race (pc/hub/hubreturn.cpp asks PcCtmCoopEndSummary). The game's own results overlays
//    draw with the HUD off: nothing of ours over them.
//  - The partner's marker (pc/net/spectate.cpp's nametags pass asks PcCtmPartnerMarkRider; PcCtmDistanceText): beyond
//    the nametags' range or off the screen, the partner's name and distance in the game's units (its metric option).
//  - A test knob, SSX3_CTM_PREV=solo|coop|away (never in play): this process's previous segment before its first one
//    (a solo career's, a co-op one's with the partner riding, a co-op one's with the partner parked), for the
//    joined / left / back notices of a single run.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/rider.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/beintnewrace.h"
#include "be/beintoption.h"
#include "be/beintreward.h"
#include "be/beuserawards.h"
#include "fe/ovstatehud.h"
#include "fe/textpictline.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "render/font.h"
#include "render/graphicsman.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uistatestack.h"
#include "ui/uitext.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../net/race.h"
#include "../net/viewer.h"
#include "coop.h"
#include "coophud.h"
#include "ctm.h"
#include "coopmission.h"
#include "event.h"
#include "event_peak.h"
#include "world.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int PcNetSessionOn(void);                    // pc/net/netgame.cpp
extern "C" int PcNetIsServer(void);
extern "C" int cOVStateManager_pauseOverlayActive(void);
extern int cGameModeMan_iRanking[];                     // main/gamemode: each rider's place (0-based)
const char* PcHubCtmEventName(int location, int event); // pc/hub/hubctm.cpp (round K15)
extern "C" int PcNetConfirmedTick(void);                // an online client's confirmed tick (else INT_MAX)
extern "C" int PcNetCardBegin(cOVStateHUD1P* h);        // pc/net/notice.cpp: the HUD's 2D pass (its 640 x 480 view)
extern "C" void PcNetCardEnd(void);
extern "C" int cRenderToggles_m_DisableHUD;             // the debug menu's HUD toggle
extern "C" void makeTextPictLineAscii(tTextPictLine* self, char* str, cFont* font, const t2Vector& scale);
extern "C" void drawTextPictLine(tTextPictLine* self, float* pos, float* scale, tARGB* color, int alignX, int alignY);
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern tHUDPictureDB gTextPictDB[];                     // the line pictures (cOVStateHUD1P::onCreateScreen fills them)
extern tHUDDef D_004768B0[];                            // the HUD's element tables: one view, split screen
extern tHUDDef D_004773F0[];
extern tARGB sCtmBoxColour __asm__("kMessageBkgdColour");       // the message box's backdrop (cOVStateHUD1P::onRender2D)
extern t2Vector sCtmSkipScale __asm__("D_004A4F58");    // the skip prompt's line scale (cOVStateHUD1P::onCreateScreen)
extern cGraphicsMan* sCtmGrMan __asm__("GrMan");
extern tBEOptionDB cBEOptionInterface_mOption;          // the game's options (iUseMetricUnits: the HUD's speed)

namespace {

enum {
    kNotices = 8,                   ///< notices queued on this machine
    kShownAtOnce = 2,               ///< notices on the screen at once
    kMsgElem = 0x3E,                ///< the HUD's message box (handleEvent 12's text: onRender2D's flag 0x20000)
    kSkipElem = 77,                 ///< the NIS skip prompt's element (its text-and-picture line: the buttons)
    kBoltWorn = 4,                  ///< tBEProfileBolt::flags: worn (saved; pc/hub/hublodge.cpp kWorn)
    kHeatCardTicks = 300,           ///< a heat's card stays into the next heat's first ticks (barrier, countdown)
    kStartTick = 240,               ///< the segment's start notice: 4 s into the ride (the load screen's fade gone)
    kNoticeTicks = 180,             ///< a notice's time on the screen in race ticks (3 s; the last half second fading)
    kFadeTicks = 30
};
const float kBoxPad = 5.0f;         ///< the backdrop's margin around the text (onRender2D's message box)
const float kLineGap = 4.0f;        ///< between two boxes, or two lines of one box
const float kColX = 20.0f;          ///< the notices' column: its left edge (the HUD's left margin, the speed's x)
const float kColW = 190.0f;         ///< its text's width at most: clear of the centre's messages (x 215-425)
const float kColScale = 0.85f;      ///< its text's scale: the message box's times this
const float kColTop = 112.0f;       ///< its top: under the collectibles (a race's place) at the top left
const float kHeatTop = 176.0f;      ///< a heat's card at the next heat's start: under the countdown's digit (y 100-150)
const float kPausedX = 440.0f;      ///< round K16: the box beside the pause menu's rows (PausedDraw): its middle, its
const float kPausedTop = 104.0f;    ///< top (the first row's), its text's width at most
const float kPausedW = 220.0f;
const float kFinishTop = 290.0f;    ///< at a heat's end: under the finish's text (elements 0x3A / 0x3B, 0x3F at 270)
/// the button page's Cross and Triangle elements (host/gfx/prompts.cpp kSlotRect: texels of the 256 x 256 page)
const float kCrossRect[4] = {56.5f, 123.5f, 76.5f, 142.5f};
const float kTriangleRect[4] = {12.5f, 123.5f, 32.5f, 142.5f};

/** A notice waiting on this machine (never rolled back). */
struct Notice {
    int kind, key, tick;
    PcCtmNoticeText fmt;            ///< 0: text as given
    int a, b, c;
    char text[72];
    int shown;                      ///< shown since race tick shownTick
    int shownTick;
    int done;
};

/** A segment as this process saw it (the joined / left / back notices of the next one). */
struct Seg {
    int mode;                       ///< 0 none, 1 a solo career segment, 2 a co-op one
    int partnerAway;                ///< the partner parked at its end (co-op), or away since (solo after a park)
    char partner[32];               ///< the partner's name (co-op), or the away partner's (solo)
};

struct HCfg {
    Notice notice[kNotices];
    int notices;
    Seg prev, cur;
    int prevRead;                   ///< SSX3_CTM_PREV read
    int segNoticed;                 ///< this segment's start notice queued
    int medalNoticed;               ///< this event's medal notice queued
    int logs;
    int resultLogged;               ///< the results card logged for this heat (its run) / the event's end (100)
} sH;
PcCtmCoopResult sEnd;           ///< the last co-op event's end on this machine (EndLines; PcCtmCoopEndSummary)
int sEndValid;                  ///< sEnd holds it (cleared at the next segment's load)
int sRunMissed;                 ///< round K16: the event ended was a peak run without a medal: the run again
int sSoloMedal = -1;            ///< round K16: a solo career event's medal (the awards' list clears the game's)
tUserAwardsData sEndAwards;     ///< round K16: the partner's awards log then (the host's is the game's own)

const char* const kPlaceSuffix[7] = {"th", "st", "nd", "rd", "th", "th", "th"};

/** The race tick (pc/net/race.cpp's). */
int Tick()
{
    return PcRaceTick();
}

/** This machine's shown rider in a co-op segment (0 or 1), else -1 (the server, a spectator, not co-op). */
int View()
{
    const int v = PcNetViewRider();
    return PcCtmOn() && PcCtmCoop() && v >= 0 && v <= 1 ? v : -1;
}

/** The HUD's element table for this screen (one view, or the split screen's). */
tHUDDef* Defs()
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    return game && game->ViewMan && game->ViewMan->m_uiNumView != 1 ? D_004773F0 : D_004768B0;
}

/** The 2D draws' layer from here on (the draw state's bits 5-9, as the HUD's elements set it). */
void SetLayer(int layer)
{
    sDrawState* top = sCtmGrMan->m_pCurrentDrawState;
    top->m_bitGroups[2] = (top->m_bitGroups[2] & ~0x3E0u) | (((unsigned int)layer << 5) & 0x3E0u);
}

/**
 * The width of @p text in the message box's font at its element's scale times @p mul (cFont::textExtent, as
 * renderText2 measures it before drawing).
 */
float TextWidth(cOVStateHUD1P* h, const char* text, float mul)
{
    cFont* font = h->mpFEFont;
    float scale[2], extent[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Defs()[kMsgElem].getScale(scale);
    const t2Vector was = font->ShadowOffset, wasScale = font->Scale;
    font->ShadowOffset.x = 0.0f;
    font->ShadowOffset.y = 0.0f;
    font->Scale.x = font->BaseScale.x * scale[0] * mul;
    font->Scale.y = font->BaseScale.y * scale[1] * mul;
    font->textExtent(text, extent, 0, font->Scale.x, font->Scale.y);
    font->ShadowOffset = was;
    font->Scale = wasScale;
    return extent[2];
}

/**
 * Up to @p most lines of @p text broken at spaces to @p maxW wide (TextWidth at @p mul; a word wider than that stands
 * alone) into @p out. @return the lines
 */
int Wrap(cOVStateHUD1P* h, const char* text, float mul, float maxW, char out[][72], int most)
{
    int n = 0;
    const char* p = text;
    while (*p && n < most) {
        while (*p == ' ')
            p++;
        int len = 0, fit = 0;
        for (;;) {
            while (p[len] && p[len] != ' ' && len < 71)
                len++;
            char tryLine[72];
            memcpy(tryLine, p, (size_t)len);
            tryLine[len] = 0;
            if (fit && TextWidth(h, tryLine, mul) > maxW)
                break;                          // (this word goes to the next line)
            fit = len;
            if (!p[len] || len >= 71 || n == most - 1)
                break;
            len++;                              // (past the space: the next word)
        }
        if (n == most - 1 && p[fit])            // (the last line takes the rest)
            fit = (int)strlen(p) < 71 ? (int)strlen(p) : 71;
        memcpy(out[n], p, (size_t)fit);
        out[n][fit] = 0;
        p += fit;
        if (fit)
            n++;
        else
            break;
    }
    return n;
}

/**
 * One line of the message box's text with its top at @p top, its left edge at @p x (@p align -1) or its middle (0):
 * the box's element (its font, the front end's; its scale times @p mul, colour and layer) with @p alpha. @return its
 * width (0: nothing drawn), its height in @p height
 */
float BoxText(cOVStateHUD1P* h, const char* text, float x, float top, int align, float alpha, float mul,
              float* height)
{
    tHUDDef def = Defs()[kMsgElem];
    def.px = (short)x;
    def.py = (short)top;
    def.pivotX = (char)align;
    def.pivotY = -1;
    unsigned short w[80];
    int i = 0;
    for (; text[i] && i < 79; i++)
        w[i] = (unsigned short)(unsigned char)text[i];
    w[i] = 0;
    tARGB colour;
    def.getColour(colour);
    colour.A *= alpha;
    float rect[4] = {0.0f, 0.0f, 0.0f, 0.0f}, scale[2] = {mul, mul};
    cFont* font = h->mpFEFont;
    const t2Vector was = font->ShadowOffset;
    font->ShadowOffset.x = 0.0f;                // (the message box's text has no stroke: it sits on its backdrop)
    font->ShadowOffset.y = 0.0f;
    h->renderText2(font, &def, 0, w, 0, scale, 0, &colour, rect, cOVStateHUD1P::kPivotFromDef,
                   cOVStateHUD1P::kPivotFromDef);
    font->ShadowOffset = was;
    if (height)
        *height = rect[3] > 0.0f ? rect[3] : 16.0f;
    return rect[2];
}

/** The box's backdrop around (@p x, @p y, @p w, @p ht) of text, in the layer under the box's text. */
void BoxBack(cOVStateHUD1P* h, float x, float y, float w, float ht, float alpha)
{
    SetLayer(Defs()[kMsgElem].layer - 1);
    float pos[2] = {x - kBoxPad, y - kBoxPad}, size[2] = {w + 2.0f * kBoxPad, ht + 2.0f * kBoxPad};
    float one[2] = {1.0f, 1.0f};
    float c[4] = {sCtmBoxColour.A * alpha, sCtmBoxColour.R, sCtmBoxColour.G, sCtmBoxColour.B};
    h->renderQuad(pos, size, one, c);
}

/** A picture of the line's square tile (the button page) with @p rect's texture coordinates (0: none yet). */
tHUDPictureDB* ButtonPicture(int triangle)
{
    static tHUDPictureDB pict[2];
    static int logged;
    const unsigned int square = (unsigned int)GetHashValue32("square");
    const tHUDPictureDB* src = 0;
    for (const tHUDPictureDB* p = gTextPictDB; p->ident; p++)
        if (p->ident == square)
            src = p;
    if (!src || src->texID < 0)
        return 0;
    const float* r = triangle ? kTriangleRect : kCrossRect;
    tHUDPictureDB& out = pict[triangle ? 1 : 0];
    out = *src;
    out.uv0[0] = r[0] / 256.0f, out.uv0[1] = r[1] / 256.0f;
    out.uv1[0] = r[2] / 256.0f, out.uv1[1] = r[3] / 256.0f;
    if (!logged++)
        HostLog("ctm", "co-op cards: Cross and Triangle in the square's tile (%.0f x %.0f, texture %d)", src->size[0],
                src->size[1], src->texID);
    return &out;
}

/**
 * The buttons' line @p text ("@cross Join  @triangle Not now  9": each @cross / @triangle laid out as @square, its
 * picture then the button's) at the skip prompt's scale times @p mul, its top at @p top, its left edge at @p x
 * (@p align -1) or its middle (0). @return its width (0: not drawn), its height in @p height
 */
float ButtonLine(cOVStateHUD1P* h, const char* text, float x, float top, int align, float alpha, float mul,
                 float* height)
{
    char laid[96];
    int pics[4], n = 0, k = 0;
    for (const char* p = text; *p && k < (int)sizeof laid - 8;) {
        const int cross = !strncmp(p, "@cross", 6), tri = !strncmp(p, "@triangle", 9);
        if ((cross || tri) && n < 4) {
            pics[n++] = tri;
            memcpy(laid + k, "@square", 7);
            k += 7;
            p += cross ? 6 : 9;
        } else {
            laid[k++] = *p++;
        }
    }
    laid[k] = 0;
    cFont* font = h->mpFEFont;
    tTextPictLine line;
    makeTextPictLineAscii(&line, laid, font, sCtmSkipScale);
    for (int i = 0, seg = 1; i < n && seg < line.numElems; i++, seg += 2) {
        tHUDPictureDB* pict = ButtonPicture(pics[i]);
        if (pict)
            line.elems[seg].pPicture = pict;        // (the square's size: the layout stands)
    }
    tHUDDef* e = &Defs()[kSkipElem];
    float scale[2], pos[2] = {x, top};
    e->getScale(scale);
    scale[0] *= mul;
    scale[1] *= mul;
    tARGB colour;
    e->getColour(colour);
    colour.A *= alpha;
    const t2Vector was = font->ShadowOffset;
    font->ShadowOffset.x = 0.0f;
    font->ShadowOffset.y = 0.0f;
    SetLayer(Defs()[kMsgElem].layer);
    drawTextPictLine(&line, pos, scale, &colour, align, -1);
    font->ShadowOffset = was;
    if (height)
        *height = line.height * scale[1];
    return line.width * scale[0];
}

/**
 * One box of up to three lines and a buttons line (@p buttons, may be 0) with its top at @p top, its left edge at
 * @p x (@p align -1) or its middle (0), the text at the box's scale times @p mul, each line broken to @p maxW wide
 * (0: as it is). @return the next box's top (under this one's backdrop)
 */
float Box(cOVStateHUD1P* h, const char* const* lines, int n, const char* buttons, float x, float top, int align,
          float alpha, float mul = 1.0f, float maxW = 0.0f)
{
    float y = top, wMax = 0.0f, ht = 16.0f;
    for (int i = 0; i < n; i++) {
        if (!lines[i] || !lines[i][0])
            continue;
        char part[3][72];
        const int parts = maxW > 0.0f ? Wrap(h, lines[i], mul, maxW, part, 3) : 1;
        for (int k = 0; k < parts; k++) {
            const float w = BoxText(h, maxW > 0.0f ? part[k] : lines[i], x, y, align, alpha, mul, &ht);
            wMax = w > wMax ? w : wMax;
            y += ht + kLineGap;
        }
    }
    if (buttons && buttons[0]) {
        const float w = ButtonLine(h, buttons, x, y, align, alpha, mul, &ht);
        wMax = w > wMax ? w : wMax;
        y += ht + kLineGap;
    }
    y -= kLineGap;
    if (wMax > 0.0f)
        BoxBack(h, align < 0 ? x : x - 0.5f * wMax, top, wMax, y - top, alpha);
    return y + 2.0f * kBoxPad + kLineGap;
}

/** "1st", "2nd", ... */
void Place(int place, char* out, int size)
{
    snprintf(out, size, "%d%s", place, kPlaceSuffix[place >= 0 && place <= 6 ? place : 0]);
}

const char* MedalWord(int medal)                // the record's mLastEventMedal (0 platinum .. 3 bronze)
{
    static const char* const kName[] = {"Platinum", "Gold", "Silver", "Bronze"};
    return medal >= 0 && medal < 4 ? kName[medal] : 0;
}

/** Rider @p rider's name (its slot's player; "Player N" without one). */
void Name(int rider, char* out, int size)
{
    if (!PcRaceSlotName(rider, out, size) || !out[0])
        snprintf(out, size, "Player %d", rider + 1);
}

/** The medal notice's text (PcCtmNoticeText) while rider @p a's record holds medal @p b. @return 0: not (undone) */
int NoticeMedal(char* out, int size, int a, int b, int c)
{
    (void)c;
    PcCtmCoopResult r;
    if (!PcCtmEventCoopResult(&r) || r.medal[a] != b)
        return 0;
    char name[32];
    Name(a, name, sizeof name);
    snprintf(out, size, "%s: %s medal", name, MedalWord(b));
    return 1;
}

/** The co-op event's medal notice: the partner's record's medal, once the lock's heat is confirmed. */
void MedalCheck(int view)
{
    PcCtmCoopResult r;
    if (sH.medalNoticed || !PcCtmEventCoopResult(&r) || !r.last || !r.over)
        return;
    const int partner = 1 - view;
    if (!MedalWord(r.medal[partner]))
        return;
    sH.medalNoticed = 1;
    PcCtmNoticeFmt(kPcCtmNoticeSegment, 100 + partner, r.endTick, NoticeMedal, partner, r.medal[partner], 0);
}

/** "Heat 1", "Heat 2", "Final" (the game's heat 3) */
const char* HeatName(int heat)
{
    return heat >= 3 ? "Final" : heat == 2 ? "Heat 2" : "Heat 1";
}

/** The duo's medal's word (0: none); round K15: a platinum in both careers reads so (it was "Gold" over the two). */
const char* DuoMedal(const PcCtmCoopResult& r)
{
    if (r.duoMedal < 0 || r.duoMedal > 2)
        return 0;
    return r.medal[0] == r.medal[1] && MedalWord(r.medal[0]) ? MedalWord(r.medal[0]) : MedalWord(r.duoMedal + 1);
}

/** A peak run's places in its end @p r by the two riders' times or points (it holds the medal's tier as each one's
 *  place: "2nd" for both with a silver). */
void RunOrder(PcCtmCoopResult* r)
{
    PcRaceDesc d;
    if (r->kind != kPcCtmCoopResultRun || !PcRaceGetDesc(&d))
        return;
    const unsigned int a = cGameModeMan::uiFinalScores[0], b = cGameModeMan::uiFinalScores[1];
    const int first = d.gameEvent <= kGAMEEVENT_TIME_PEAK3 ? a <= b : a >= b;
    r->place[0] = first ? 1 : 2;
    r->place[1] = first ? 2 : 1;
}

/** The event's end @p r kept for the results after it (the module's own is over with the segment). */
void KeepEnd(const PcCtmCoopResult& r)
{
    sEnd = r;
    RunOrder(&sEnd);
    sEndAwards = *PcCtmCoopAwardsLog();
    sEndValid = 1;
}

/**
 * The event's end in three lines (the duo's medal; each career's place, medal and cash: K11's numbers from
 * PcCtmEventCoopResult, any event kind) once the event's last heat is over and its end confirmed. @return 3, 0: none
 */
int EndLines(char l[3][72])
{
    PcCtmCoopResult r;
    if (!PcCtmEventCoopResult(&r) || !r.last || !r.over || PcNetConfirmedTick() < r.endTick)
        return 0;
    KeepEnd(r);                                 // (the results screen's, after the race: PcCtmCoopEndSummary)
    r = sEnd;
    const char* medal = DuoMedal(r);
    if (r.kind == kPcCtmCoopResultDuel)         // round K11b: a duel has no duo medal (each its own, below)
        snprintf(l[0], sizeof l[0], "%s   Duel", HeatName(r.heat));
    else
        snprintf(l[0], sizeof l[0], "%s   Duo: %s", HeatName(r.heat), medal ? medal : "No medal");
    for (int k = 0; k < 2; k++) {
        char name[32], place[8];
        Name(k, name, sizeof name);
        Place(r.place[k], place, sizeof place);
        const char* m = MedalWord(r.medal[k]);
        snprintf(l[1 + k], sizeof l[1], "%s   %s   %s   $%u", name, place, m ? m : "-", r.cash[k]);
    }
    if (sH.resultLogged != 100 && sH.logs++ < 60) {
        sH.resultLogged = 100;
        HostLog("ctm", "co-op: the event's results on this screen: \"%s\" / \"%s\" / \"%s\"", l[0], l[1], l[2]);
    }
    return 3;
}

/**
 * A heat's results in three lines (both riders' places, the duo's place and points, what comes next) from the heat's
 * end (confirmed) into the next heat's first ticks; the event's end (EndLines) after its last heat. @return 3, 0: none;
 * its top in @p top (under the finish's text at a heat's end, under the countdown at the next one's start)
 */
int HeatCard(char l[3][72], float* top)
{
    PcCtmCoopResult r;
    if (!PcCtmEventCoopResult(&r))
        return 0;
    *top = r.over ? kFinishTop : kHeatTop;
    if (r.last)
        return EndLines(l);
    const int tick = Tick();
    const bool between = r.over && PcNetConfirmedTick() >= r.endTick;
    const bool early = !r.over && r.run >= 1 && tick >= 0 && tick < PcCtmEventHeatBase() + kHeatCardTicks;
    if (!between && !early)
        return 0;
    char n0[32], n1[32], p0[8], p1[8], duo[8];
    Name(0, n0, sizeof n0);
    Name(1, n1, sizeof n1);
    Place(r.place[0], p0, sizeof p0);
    Place(r.place[1], p1, sizeof p1);
    Place(r.duo, duo, sizeof duo);
    if (r.kind == kPcCtmCoopResultRival)        // round K11b: the duo against the rival pair (place points or scores)
        snprintf(l[0], sizeof l[0], "%s   Duo %d   Pair %d", HeatName(r.heat), r.points[0], r.points[1]);
    else if (r.kind == kPcCtmCoopResultDuel)    // (a duel's heat again: a tie)
        snprintf(l[0], sizeof l[0], "%s   Duel: a tie", HeatName(r.heat));
    else                                        // a Race: the duo's place points; Freestyle: the duo's score
        snprintf(l[0], sizeof l[0], "%s   Duo %s   %d pts", HeatName(r.heat), duo, r.points[0]);
    snprintf(l[1], sizeof l[1], "%s %s   %s %s", n0, p0, n1, p1);
    if (r.next == r.heat)
        snprintf(l[2], sizeof l[2], "%s again", HeatName(r.heat));
    else
        snprintf(l[2], sizeof l[2], "Next: %s", HeatName(r.next));
    if (sH.resultLogged != r.run && sH.logs++ < 60) {
        sH.resultLogged = r.run;
        HostLog("ctm", "co-op: the heat's card on this screen (segment heat %d): \"%s\" / \"%s\" / \"%s\"", r.run, l[0],
                l[1], l[2]);
    }
    return 3;
}

/** A new notice in the queue (0: none: no shown rider here, or one of this kind and key queued already). */
Notice* Add(int kind, int key, int tick)
{
    if (View() < 0 && !(PcCtmOn() && kind == kPcCtmNoticeSegment))
        return 0;
    if (key >= 0)
        for (int i = 0; i < sH.notices; i++)
            if (sH.notice[i].kind == kind && sH.notice[i].key == key)
                return 0;                       // (a re-run's post of one already queued)
    if (sH.notices >= kNotices) {
        memmove(&sH.notice[0], &sH.notice[1], (kNotices - 1) * sizeof(Notice));
        sH.notices--;
    }
    Notice& n = sH.notice[sH.notices++];
    memset(&n, 0, sizeof n);
    n.kind = kind;
    n.key = key;
    n.tick = tick;
    return &n;
}

/** Is the notice still true, and its text (a formatter's). */
int NoticeReady(Notice& n)
{
    if (!n.fmt)
        return 1;
    return n.fmt(n.text, (int)sizeof n.text, n.a, n.b, n.c);
}

/** Segment start's notice: the partner joined, left or is back (this process's previous segment). */
void SegmentNotice(int view)
{
    if (sH.segNoticed)
        return;
    sH.segNoticed = 1;
    char text[72] = "";
    if (sH.cur.mode == 2) {
        char partner[32];
        Name(1 - view, partner, sizeof partner);
        if ((sH.prev.mode == 2 && sH.prev.partnerAway) || (sH.prev.mode == 1 && sH.prev.partnerAway
                                                           && !strcmp(sH.prev.partner, partner)))
            snprintf(text, sizeof text, "%s is back", partner);
        else if (sH.prev.mode == 1)
            snprintf(text, sizeof text, "%s joined", partner);
        else if (sH.prev.mode == 0)
            snprintf(text, sizeof text, "Riding with %s", partner);
    } else if (sH.cur.mode == 1 && sH.prev.mode == 2 && !sH.prev.partnerAway && sH.prev.partner[0]) {
        snprintf(text, sizeof text, "%s left", sH.prev.partner);
    }
    if (text[0]) {
        HostLog("ctm", "co-op: the segment's notice on this screen: \"%s\" (the previous segment: %s%s)", text,
                sH.prev.mode == 2 ? "co-op" : sH.prev.mode == 1 ? "solo" : "none",
                sH.prev.partnerAway ? ", the partner away" : "");
        PcCtmNotice(kPcCtmNoticeSegment, 0, kStartTick, text);
    }
}

/**
 * Round K16: the pause menu stands over the HUD's left (the notices were drawn over its rows): the notices wait, and
 * beside the rows stands what the player at the menu should know: that the world stands still (both players paused;
 * with one paused it runs on under the menu), or what the partner asks (its answer is the pad's in the game, so
 * without its buttons). Nothing over the map.
 */
void PausedDraw(cOVStateHUD1P* h)
{
    static char kPauseMenu[] = "cOVTemplate_PauseMenu";
    cUIEngine* ui = SSXApp && SSXApp->Game ? SSXApp->Game->UI : 0;
    const cUIState* top = ui ? (const cUIState*)ui->mStateStack.getCurrentState() : 0;
    if (!PcCtmCoop() || !top || top->mHashName != GetHashValue32(kPauseMenu))
        return;
    char text[72] = "", buttons[96];
    if (PcCtmPauseHolds())
        snprintf(text, sizeof text, "Both paused");
    else if (!PcCtmGateCard(text, (int)sizeof text, buttons, (int)sizeof buttons)
             && !PcCtmMissionCard(text, (int)sizeof text, buttons, (int)sizeof buttons))
        return;
    if (!text[0] || !PcNetCardBegin(h))
        return;
    const char* lines[1] = {text};
    Box(h, lines, 1, 0, kPausedX, kPausedTop, 0, 1.0f, kColScale, kPausedW);
    PcNetCardEnd();
}

} // namespace

extern "C" void PcCtmNotice(int kind, int key, int tick, const char* text)
{
    if (Notice* n = Add(kind, key, tick))
        snprintf(n->text, sizeof n->text, "%s", text ? text : "");
}

extern "C" void PcCtmNoticeFmt(int kind, int key, int tick, PcCtmNoticeText fmt, int a, int b, int c)
{
    if (Notice* n = Add(kind, key, tick)) {
        n->fmt = fmt;
        n->a = a, n->b = b, n->c = c;
    }
}

extern "C" void PcCtmPartnerName(int rider, char* out, int size)
{
    Name(rider, out, size);
}

extern "C" int PcCtmPartnerMarkRider(int* away)
{
    const int view = View();
    if (view < 0 || !PcCtmWorldOn())
        return -1;
    if (away)
        *away = PcCtmWorldRiderParked(1 - view);
    return 1 - view;
}

extern "C" int PcCtmOutfitText(const unsigned char* rec, int character, char* out, int size)
{
    if (!out || size <= 0)
        return 0;
    out[0] = 0;
    const cBECharProfileDB* prof = (const cBECharProfileDB*)rec;
    int n = 0, items = 0;
    for (int b = 0; prof && b < prof->mNumBolts && b < 525 && items < 4; b++) {
        const tBEProfileBolt& e = prof->mBolts[b];
        if (!(e.flags & kBoltWorn) || e.id < 0)
            continue;
        const int i = cBELibrary_boltDB.findBoltIndex(character, e.id);
        const tBEBoltDef* def = i >= 0 ? &cBELibrary_boltDB.mpCharBolts[i] : 0;
        if (!def || def->categoryId < 0 || !def->name || !def->name[0])
            continue;                           // (a model part, not an item of the equip screen's categories)
        n += snprintf(out + n, (size_t)(size - n), "%s%s", items ? ", " : "", def->name);
        items++;
        if (n >= size - 1)
            break;
    }
    return items;
}

extern "C" int PcCtmCoopHudEnd(void)
{
    PcCtmCoopResult r;
    if (!sEndValid && PcCtmEventCoopResult(&r) && r.last && r.over)
        KeepEnd(r);
    return sEndValid;
}

extern "C" int PcCtmCoopEndSummary(char* duo, int duoSize, int place[2], char medal[2][16],
                                   unsigned int cash[2])
{
    if (!PcCtmCoopHudEnd())
        return 0;
    const PcCtmCoopResult& r = sEnd;
    const char* d = DuoMedal(r);
    snprintf(duo, (size_t)duoSize, "%s", r.kind == kPcCtmCoopResultDuel ? "Duel" : d ? d : "");  // round K11b
    for (int k = 0; k < 2; k++) {
        place[k] = r.place[k];
        const char* m = MedalWord(r.medal[k]);
        snprintf(medal[k], sizeof medal[k], "%s", m ? m : "");
        cash[k] = r.cash[k];
    }
    return 1;
}

// round K15: the game's results list (cOVState_FINAL_STANDINGS) after a co-op event's end; strings and calls the game's
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash) __asm__("getObjectByHashName__9cUIScreenUi");
extern "C" void cUIState_hideObjSafe(void* state, char* name) __asm__("hideObjSafe__8cUIStatePc");
extern "C" void cUIState_showObjSafe(void* state, char* name) __asm__("showObjSafe__8cUIStatePc");
extern "C" void cUIIcon_setTextureByHashValue(void* self, int hash) __asm__("setTextureByHashValue__7cUIIconi");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_gold[], str_silver[], str_bronze[], str_helptext_b[], str_title_b[], str_kT_OVRFinalResults[];
extern char str_kT_HELPCongratWonChal[], str_kT_OVRHELPSorryLose[], str_kT_OVRCongratulationsPlatinum[];
extern char str_kT_OVRCongratulationsGold[], str_kT_OVRCongratulationsSilver[], str_kT_OVRCongratulationsBronze[];

// round K16: the awards an event gave (cOVState_REWARDS: the cash, a new jacket, a trophy, the Peak 2 pass), which the
// game lists before the results; online the list came only when no record was set, with both careers' awards in it
extern cBEUserAwards cBELibrary_userAwards;
extern "C" int cOVStateManager_getResultsOverlay(int currentGameEvent, int currentHeat);
extern "C" void PcCtmRunPlaces(void);                   // (below)
static int CareerRun(PcRaceDesc* d);

namespace {

/** This machine's rider's awards after a career's event: the log, the cash and the medal (its own in co-op). @return
 *  the log, or null (not a career's event) */
const cBEUserAwards* OwnAwards(int* cash, int* medal, int* rider)
{
    static cBEUserAwards partner;           // (the bit arrays its constructor points at are its own)
    PcRaceDesc d;
    if (!PcRaceGetDesc(&d) || !d.ctm.on || d.fr.on || !cBERewardInterface_instance)
        return 0;
    *rider = 0;
    *cash = (int)cBERewardInterface_instance->mLastEventCashReward;
    *medal = cBERewardInterface_instance->mLastEventMedal;
    if (d.ctm.on != 2)
        return &cBELibrary_userAwards;
    if (!PcCtmCoopHudEnd())
        return 0;
    *rider = PcNetViewRider() == 1 ? 1 : 0;
    *cash = (int)sEnd.cash[*rider];
    *medal = sEnd.medal[*rider];
    if (!*rider)
        return &cBELibrary_userAwards;
    partner.mAwards = sEndAwards;
    return &partner;
}

} // namespace

/**
 * career_rewards (cOVStateManager_gotoOverlay, an event's end; pc_hook.h): the overlay after an online career's event:
 * the awards' list when this rider was given anything, as offline (there the records screen comes first, which online
 * leaves out), else the results.
 */
extern "C" void PcHook_career_rewards(int kind, int heat, int* state)
{
    int cash, medal, rider;
    cBEUserAwards* log = const_cast<cBEUserAwards*>(OwnAwards(&cash, &medal, &rider));
    if (!log || PcNetIsServer())
        return;
    sSoloMedal = medal;
    PcRaceDesc d;
    sRunMissed = CareerRun(&d) && !MedalWord(medal);
    PcCtmRunPlaces();                       // (no podium came before: the results' places)
    const int n = log->getTotalNumAwards();
    *state = n > 0 || cash != 0 ? kOVSTATE_REWARDS : cOVStateManager_getResultsOverlay(kind, heat);
    HostLog("ctm", "results: %d award(s) and $%d for this rider: %s", n, cash, *state == kOVSTATE_REWARDS
            ? "the awards' list first" : "the results");
}

/** career_rewards_list (cOVState_REWARDS::checkRewardList; pc_hook.h): the list is this rider's. */
extern "C" void PcHook_career_rewards_list(void** log, int* cash, int* medal, int* rider)
{
    int c, m, r;
    const cBEUserAwards* own = OwnAwards(&c, &m, &r);
    if (!own)
        return;
    *log = const_cast<cBEUserAwards*>(own);
    *cash = c, *medal = m, *rider = r;
}

extern "C" int PcCtmRunMissed(void)
{
    return sRunMissed;
}

extern "C" int PcCtmCoopResultsDuo(void)
{
    return PcCtmCoopHudEnd() && sEnd.kind == kPcCtmCoopResultFreestyle;
}

extern "C" int PcCtmCoopResultsOwn(int rider, int* points, int* place)
{
    if (rider < 0 || rider > 1 || !PcCtmCoopResultsDuo())
        return 0;
    *points = sEnd.own[rider] > 0 ? sEnd.own[rider] : 0;
    *place = sEnd.place[rider];
    return 1;
}

extern "C" int PcCtmCoopResultsRows(int* count)
{
    PcRaceDesc d;
    if (CareerRun(&d) && d.ctm.on != 2) {       // round K16: a solo peak run lists its rider alone (the game lists
        *count = 1;                             // two riders at least: a second row without a name, "42107:31")
        return 1;
    }
    if (!PcCtmCoopHudEnd() || (sEnd.kind != kPcCtmCoopResultRival && sEnd.kind != kPcCtmCoopResultDuel))
        return 0;
    *count = sEnd.kind == kPcCtmCoopResultRival ? 4 : 2;    // (the game lists a rival event's two)
    return 1;
}

namespace {

/** The results list's line for medal @p medal (the record's; none: the game's for a loss). */
char* MedalLine(int medal)
{
    return medal == 0 ? str_kT_OVRCongratulationsPlatinum : medal == 1 ? str_kT_OVRCongratulationsGold
           : medal == 2 ? str_kT_OVRCongratulationsSilver : medal == 3 ? str_kT_OVRCongratulationsBronze
           : str_kT_OVRHELPSorryLose;
}

/** Round K16: the results list's medal icons ("gold", "silver", "bronze": one each, on the first three rows). */
struct ListIcons {
    cUIState* state;                ///< the list they were set for
    cUIThing* thing[3];
    int row[3];                     ///< the row each one goes to (0-based; its own: where the screen has it)
    float step;                     ///< a row's height (0: not known yet)
} sIcons;

/** Puts the icons that left their own rows on the rows they mark, by one that did not (every frame: the screen's
 *  "TransitionIn" moves the things it has). */
void PlaceListIcons()
{
    ListIcons& s = sIcons;
    int own = 0;
    while (own < 3 && s.row[own] != own)
        own++;
    for (int i = 0; i < 3 && own < 3; i++)
        if (s.row[i] != i) {
            s.thing[i]->mPosition.x = s.thing[own]->mPosition.x;
            s.thing[i]->mPosition.y = s.thing[own]->mPosition.y + s.step * (float)(s.row[i] - own);
        }
}

/**
 * Round K16: the rows @p place (1 .. ; @p n of them) of the results list @p state wear their career's medal @p medals: a
 * row among the first three by its own icon, another by one no player's row needs; the picture is the medal's (the
 * game's own by name, as it shows a platinum).
 */
void MedalIcons(cUIState* state, int n, const int* place, const int* medals)
{
    static char kPlatinum[] = "platinum";
    char* const icon[3] = {str_gold, str_silver, str_bronze};
    char* const texture[4] = {kPlatinum, str_gold, str_silver, str_bronze};     // (the record's medals, 0 platinum)
    ListIcons& s = sIcons;
    s.state = 0;
    int used[3] = {0, 0, 0};
    for (int i = 0; i < 3; i++) {
        cUIState_hideObjSafe(state, icon[i]);
        s.thing[i] = cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(icon[i]));
        s.row[i] = i;
        if (!s.thing[i])
            return;
    }
    s.step = s.thing[1]->mPosition.y - s.thing[0]->mPosition.y;
    for (int pass = 0; pass < 2; pass++)            // (the rows with an icon of their own first)
        for (int k = 0; k < n; k++) {
            const int row = place[k] - 1, medal = medals[k];
            if (medal < 0 || medal > 3 || row < 0 || (row < 3) != (pass == 0))
                continue;
            int i = row;
            if (pass)
                for (i = 2; i > 0 && used[i]; i--) {
                }
            used[i] = 1;
            s.row[i] = row;
            cUIIcon_setTextureByHashValue(s.thing[i], GetHashValue32(texture[medal]));
            cUIState_showObjSafe(state, icon[i]);
        }
    s.state = state;
    PlaceListIcons();
}

} // namespace

/** The career's peak run (events 6-11) this descriptor race is. @return 1 with its descriptor in @p d */
static int CareerRun(PcRaceDesc* d)
{
    return PcRaceGetDesc(d) && d->ctm.on && !d->fr.on && PcCtmPeakKindOf(d->gameEvent) == kPcCtmPeakRun;
}

/**
 * Round K16: a career's peak run ranks nobody (the handler grades each rider against the goal), so what lists its riders
 * after it (the podium, the results, the hub's screen) read places that were never set: their places by their time or
 * points, once the event is over (a client's presentation).
 */
extern "C" void PcCtmRunPlaces(void)
{
    PcRaceDesc d;
    cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    if (!CareerRun(&d) || !gm || PcNetIsServer())
        return;
    if (d.gameEvent <= kGAMEEVENT_TIME_PEAK3)
        gm->sortTimes(d.humans);
    else
        gm->sortScores(d.humans);
}

/**
 * Round K16: the results of a career's peak run (the final standings: the game's own peak screen offers Transport and
 * Restart, which online can't take): the run's name as the career has it, each player's row with its career's medal (it
 * went by place: the first gold, the second silver), and the line under it by this rider's medal.
 * @return 1 when it was one
 */
extern "C" int PcCtmRunResultsScreen(struct cUIState* state)
{
    static char kTrackEvent[] = "track_event";
    PcRaceDesc d;
    if (!state || !state->mpScreen || !CareerRun(&d))
        return 0;
    int place[2] = {1, 0}, medal[2] = {sSoloMedal, -1}, mine = sSoloMedal;
    if (d.ctm.on == 2) {
        if (!PcCtmCoopHudEnd())
            return 0;
        for (int k = 0; k < 2; k++)
            place[k] = cGameModeMan_iRanking[k] + 1, medal[k] = sEnd.medal[k];
        mine = medal[PcNetViewRider() == 1 ? 1 : 0];
    }
    MedalIcons(state, d.ctm.on == 2 ? 2 : 1, place, medal);
    cUIThing* ev = cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(kTrackEvent));
    if (ev)
        ((cUIText*)ev)->setAsciiString(PcHubCtmEventName(d.location, d.gameEvent));
    cUIThing* title = cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(str_title_b));
    if (title)                              // (a Marathon run's reads Multi Play Results)
        ((cUIText*)title)->setUnicodeStringByID(GetHashValue32(str_kT_OVRFinalResults));
    cUIText* text = (cUIText*)cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(str_helptext_b));
    if (text) {
        text->setVisible(1);
        text->setUnicodeStringByID(GetHashValue32(MedalLine(mine)));
    }
    HostLog("ctm", "results: the run's list: this rider's medal %s", MedalWord(mine) ? MedalWord(mine) : "none");
    return 1;
}

extern "C" void PcCtmCoopResultsFrame(const struct cUIState* top)
{
    if (sIcons.state && top == sIcons.state)
        PlaceListIcons();
    else
        sIcons.state = 0;                   // (the list is gone, its things with it)
}

extern "C" int PcCtmCoopResultsScreen(struct cUIState* state)
{
    if (!state || !state->mpScreen || !PcCtmCoopHudEnd() || sEnd.kind == kPcCtmCoopResultRun)
        return 0;
    const bool rival = sEnd.kind == kPcCtmCoopResultRival, duel = sEnd.kind == kPcCtmCoopResultDuel;
    if (sEnd.kind == kPcCtmCoopResultFreestyle)
        return 1;                           // (rider 0's row is the duo's: the game's own medal and line are right)
    const int view = PcNetViewRider() == 1 ? 1 : 0, medal = sEnd.medal[view];   // (View() is over with the event)
    char* line = str_kT_OVRHELPSorryLose;
    if (duel || rival)
        line = medal == 0 || medal == 1 ? str_kT_HELPCongratWonChal : str_kT_OVRHELPSorryLose;
    else
        line = MedalLine(medal);
    MedalIcons(state, 2, sEnd.place, sEnd.medal);
    cUIText* text = (cUIText*)cUIScreen_getObjectByHashName(state->mpScreen, GetHashValue32(str_helptext_b));
    if (text)
        text->setUnicodeStringByID(GetHashValue32(line));
    HostLog("ctm", "co-op: the results list: this rider's medal %s, the duo's rule (its line %s)",
            MedalWord(medal) ? MedalWord(medal) : "none", line);
    return 1;
}

extern "C" void PcCtmDistanceText(float units, char* out, int size)
{
    const float m = units / 100.0f;
    if (cBEOptionInterface_mOption.iUseMetricUnits) {
        if (m < 1000.0f)
            snprintf(out, size, "%d m", (int)(m / 10.0f + 0.5f) * 10);
        else
            snprintf(out, size, "%.1f km", m / 1000.0f);
    } else {
        const float ft = m * 3.28084f;
        if (ft < 1000.0f)
            snprintf(out, size, "%d ft", (int)(ft / 10.0f + 0.5f) * 10);
        else
            snprintf(out, size, "%.1f mi", ft / 5280.0f);
    }
}

extern "C" void PcCtmCoopHudBegin(const struct PcRaceDesc* d)
{
    sEndValid = 0;
    sRunMissed = 0;
    if (!sH.prevRead) {
        sH.prevRead = 1;
        const char* e = getenv("SSX3_CTM_PREV");
        if (e && *e) {
            sH.cur.mode = !strcmp(e, "solo") ? 1 : 2;
            sH.cur.partnerAway = !strcmp(e, "away");
            snprintf(sH.cur.partner, sizeof sH.cur.partner, "Player 2");
            HostLog("ctm", "SSX3_CTM_PREV=%s: this process's previous segment taken as %s (a test)", e,
                    sH.cur.mode == 1 ? "a solo career's" : sH.cur.partnerAway ? "a co-op one's, the partner parked"
                                                                               : "a co-op one's");
        }
    }
    sH.prev = sH.cur;
    if (sH.prev.mode == 1 && sH.prev.partnerAway == 0)
        sH.prev.partner[0] = 0;
    sH.notices = 0;
    sH.segNoticed = 0;
    sH.medalNoticed = 0;
    sH.resultLogged = 0;
    const int mode = d && d->ctm.on ? (d->ctm.on == 2 ? 2 : 1) : 0;
    if (mode == 1 && sH.prev.mode >= 1 && sH.prev.partnerAway) {
        sH.cur.mode = 1;                        // (a solo segment while the partner is away: still away)
        return;
    }
    sH.cur.mode = mode;
    sH.cur.partnerAway = 0;
    sH.cur.partner[0] = 0;
    if (mode == 0)
        sH.prev.mode = 0;
}

extern "C" void PcCtmCoopHudDraw(struct cUIState* state)
{
    static int hudHash;
    if (!hudHash)
        hudHash = GetHashValue32("hud");
    if (!state || cRenderToggles_m_DisableHUD || !PcCtmOn())
        return;
    const int view = PcNetViewRider();
    if (!PcCtmCoop()) {
        if (state->mHashName == hudHash && view == 0 && sH.cur.mode == 1 && !sH.segNoticed)
            SegmentNotice(0);                   // (a solo segment after a co-op one: "NAME left")
        if (state->mHashName != hudHash || view != 0 || !sH.notices)
            return;
    } else {
        if (view < 0 || view > 1)
            return;
        // this segment's partner and its park (the next segment's notices)
        Name(1 - view, sH.cur.partner, sizeof sH.cur.partner);
        sH.cur.partnerAway = PcCtmWorldRiderParked(1 - view) != 0;
        if (state->mHashName != hudHash)
            return;
        SegmentNotice(view);
        MedalCheck(view);
    }
    cOVStateHUD1P* h = (cOVStateHUD1P*)state;
    if (!h->mpFEFont)
        return;
    if (cOVStateManager_pauseOverlayActive()) {
        PausedDraw(h);
        return;
    }
    // the card: a co-op prompt (the world's gate ask or vote, a Big Challenge's offer), else a heat's results
    char title[2][72] = {"", ""}, buttons[96] = "", heat[3][72] = {"", "", ""};
    int cardLines = 0;
    float heatTop = kHeatTop;
    if (PcCtmCoop()) {
        if (PcCtmGateCard(title[0], (int)sizeof title[0], buttons, (int)sizeof buttons))
            cardLines = 1;
        else if (PcCtmMissionCard(title[0], (int)sizeof title[0], buttons, (int)sizeof buttons))
            cardLines = 1;
        else
            cardLines = HeatCard(heat, &heatTop) ? 3 : 0;
    }
    // the notices due: confirmed (online), still true
    const bool online = PcNetSessionOn() && !PcNetIsServer();
    const int now = Tick();
    Notice* show[kShownAtOnce] = {0, 0};
    const int most = kShownAtOnce;
    int shown = 0;
    for (int i = 0; i < sH.notices && shown < most; i++) {
        Notice& n = sH.notice[i];
        if (n.done)
            continue;
        if (!n.shown) {
            if (now < n.tick || (online && PcNetConfirmedTick() < n.tick))
                continue;                       // (not yet; online not confirmed yet: a rollback may still undo it)
            if (!NoticeReady(n)) {
                n.done = 1;                     // (undone by a rollback)
                continue;
            }
            n.shown = 1;
            n.shownTick = now;
            if (sH.logs++ < 60)
                HostLog("ctm", "co-op: a notice on this screen (kind %d, race tick %d): \"%s\"", n.kind, n.tick,
                        n.text);
        }
        if (now - n.shownTick >= kNoticeTicks || now < n.shownTick) {
            n.done = 1;                         // (its time over, or the race's ticks started again)
            continue;
        }
        show[shown++] = &n;
    }
    while (sH.notices && sH.notice[0].done) {
        memmove(&sH.notice[0], &sH.notice[1], (kNotices - 1) * sizeof(Notice));
        sH.notices--;
    }
    if (!cardLines && !shown)
        return;
    if (!PcNetCardBegin(h))
        return;
    float top = kColTop;
    if (cardLines == 1) {
        const char* lines[1] = {title[0]};
        top = Box(h, lines, 1, buttons, kColX, top, -1, 1.0f, kColScale, kColW);
    } else if (cardLines == 3) {
        const char* lines[3] = {heat[0], heat[1], heat[2]};
        Box(h, lines, 3, 0, 320.0f, heatTop, 0, 1.0f);
    }
    for (int i = 0; i < shown; i++) {
        const int left = kNoticeTicks - (now - show[i]->shownTick);
        const float fade = left < kFadeTicks ? (float)left / kFadeTicks : 1.0f;
        const char* lines[1] = {show[i]->text};
        top = Box(h, lines, 1, 0, kColX, top, -1, fade < 0.0f ? 0.0f : fade, kColScale, kColW);
    }
    PcNetCardEnd();
}
