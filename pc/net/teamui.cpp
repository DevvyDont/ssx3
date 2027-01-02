// pc/net/teamui.cpp: the card, the standings by team and the prompts' sounds (round DUOUI; pc/net/teamui.h).
//
//  - The card is the game's radio box (cOVStateHUD1P::renderBigRadio: its pictures, fonts, colours and place, the bottom
//    left), with our lines: the radio's own text, sizes and phases are put aside for the call and put back. It slides in
//    and its text fades in as the radio's (0.4 s each), and out again. The button line is laid out from the box as
//    drawn, in the radio's group, so it stays in the box at every picture shape.
//  - The standings use the objects of the game's tables, found by the hash names the screens have (measured with the
//    screens' object lists: round DUOPIX), moved by whole columns; the teams' bars, the line and the final's extra
//    column are drawn over the panel once its entrance is over.
//  - The sounds are the game's menu sounds, in the presentation scope of the sound seam (pc/net/sndseam.h): a
//    re-simulated tick neither repeats nor stops them.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "fe/ovstatehud.h"
#include "fe/textpictline.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/font.h"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"
#include "ui/uiscreen.h"
#include "ui/uistate.h"
#include "ui/uitext.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "promptsound.h"
#include "race.h"
#include "sndseam.h"
#include "teams.h"
#include "teamui.h"
#include "viewer.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" unsigned long long HostMonotonicNs(void);    // host/plat: the wall clock
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash) __asm__("getObjectByHashName__9cUIScreenUi");
extern "C" unsigned int BXrandom[6];                    // bx/bxrandom.cpp
extern tHUDPictureDB gTextPictDB[];                     // the line pictures (cOVStateHUD1P::onCreateScreen fills them)
extern cGraphicsMan* sTeamGrMan __asm__("GrMan");

namespace {

const float kSlide = 0.4f;          ///< the radio's phases: its box, then its text (s)
/// the button page's Cross and Triangle elements (host/gfx/prompts.cpp kSlotRect: texels of the 256 x 256 page)
const float kCrossRect[4] = {56.5f, 123.5f, 76.5f, 142.5f};
const float kTriangleRect[4] = {12.5f, 123.5f, 32.5f, 142.5f};
const float kButtonScale = 0.68f;   ///< the buttons' line: the skip prompt's size times this
const float kButtonRow = 19.0f;     ///< its height in the box
const float kCardMinW = 150.0f;     ///< the narrowest card's text room

/** The card on the screen (this machine's, never rolled back). */
struct Shown {
    PcCard card;
    int on;
    unsigned long long inNs, textNs, outNs;     ///< since when it slides in, its text fades in, it leaves (0: stays)
};
Shown sCard;
float sCardTop;                     ///< its box's top edge in the 480 rows, as last drawn

enum { kKeys = 64 };
int sKeys[kKeys], sKeyAt, sKeyCount;            ///< the prompts sounded

void SetLayer(int layer)
{
    sDrawState* top = sTeamGrMan->m_pCurrentDrawState;
    top->m_bitGroups[2] = (top->m_bitGroups[2] & ~0x3E0u) | (((unsigned int)layer << 5) & 0x3E0u);
}

/** A picture of the line's square tile (the button page) with the Cross's or the Triangle's texture coordinates. */
tHUDPictureDB* ButtonPicture(int triangle)
{
    static tHUDPictureDB pict[2];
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
    out.uv0.x = r[0] / 256.0f, out.uv0.y = r[1] / 256.0f;
    out.uv1.x = r[2] / 256.0f, out.uv1.y = r[3] / 256.0f;
    return &out;
}

/** The buttons' line @p text (each @cross / @triangle laid out as @square, then its own picture) at (@p x, @p y), its
 *  left edge and middle. @p draw 0: measured only. @return its width */
float ButtonLine(cOVStateHUD1P* h, const char* text, float x, float y, float alpha, int layer, int draw)
{
    char laid[96];
    int pics[2], n = 0, k = 0;
    const char* rest = 0;       // round COCHAL: the game's line holds 6 pieces (2 pictures): the others follow it
    for (const char* p = text; *p && k < (int)sizeof laid - 9;) {
        const int cross = !strncmp(p, "@cross", 6), tri = !strncmp(p, "@triangle", 9);
        if ((cross || tri) && n == 2) {
            rest = p;
            break;
        }
        if (cross || tri) {
            pics[n++] = tri;
            memcpy(laid + k, "@square", 7);
            k += 7;
            p += cross ? 6 : 9;
            if (*p && *p != ' ')        // (a picture's name ends at a space only: "@square:" has none, a null read)
                laid[k++] = ' ';
        } else {
            laid[k++] = *p++;
        }
    }
    laid[k] = 0;
    cFont* font = h->mpFEFont;
    tTextPictLine line;
    makeTextPictLineAscii(&line, laid, font, kSkipTextScaleBase);
    for (int i = 0, seg = 1; i < n && seg < line.numElems; i++, seg += 2)
        if (tHUDPictureDB* pict = ButtonPicture(pics[i]))
            line.elems[seg].pPicture = pict;
    t2Vector scale;
    gHUD1P[kHUD_NISSkip].getScale(scale);
    scale.x *= kButtonScale;
    scale.y *= kButtonScale;
    if (draw) {
        tARGB colour(alpha, 1.0f, 1.0f, 1.0f);
        const t2Vector was = font->ShadowOffset;
        font->ShadowOffset.x = font->ShadowOffset.y = 0.0f;
        SetLayer(layer);
        drawTextPictLine(&line, t2Vector(x, y - 0.5f * line.height * scale.y), scale, colour, -1, -1);
        font->ShadowOffset = was;
        font->setScale(t2Vector(1.0f, 1.0f));
    }
    const float w = line.width * scale.x;
    return rest ? w + ButtonLine(h, rest, x + w, y, alpha, layer, draw) : w;
}

/** The radio's box with card @p c's lines, @p in of its slide and @p text of its text's fade; at (@p x, @p y) with
 *  @p at (its top left), else at the radio's own place. */
void DrawCard(cOVStateHUD1P* h, const PcCard& c, float in, float text, const float* at)
{
    static tHUDDef defs[kHUD_Num];
    memcpy(defs, gHUD1P, sizeof defs);
    tHUDDef& d = defs[kHUD_RadioBig];
    d.layer = 22;                               // (over the speed)
    if (at) {
        d.px = (short)at[0], d.py = (short)at[1];
        d.pivotX = d.pivotY = -1;
    }
    const float s = d.xx, fe = s * 0.75f;
    const float wasIn = h->mBigRadioBkgdAnimFrame, wasText = h->mBigRadioTextAnimFrame;
    static tBigRadioText was[5];
    memcpy(was, h->mBigRadioText, sizeof was);
    const int wasLines = h->mBigRadioTextLinesNum, wasSongs = h->mBigRadioTextLineSongIndexMax;
    const t2Vector wasSize = h->mBigRadioBkgdSize;
    const t2Vector none(0.0f, 0.0f), two(2.0f, 2.0f), one(1.0f, 1.0f);
    h->mpHUDFont->setShadowOffset(none);
    h->mpFEFont->setShadowOffset(none);
    int n = 0, light = 0;
    float w = kCardMinW, ht = 0.0f;
    for (int i = 0; i < kPcCardLines; i++) {
        const char* t = i ? c.line[i - 1] : c.head;
        if (!t[0])
            continue;
        tBigRadioText& l = h->mBigRadioText[n];
        snprintf(l.text, sizeof l.text, "%s", t);
        cFont* font = n ? h->mpFEFont : h->mpHUDFont;
        font->setScale(n ? t2Vector(fe, fe) : t2Vector(s, s));
        l.width = font->textExtent(l.text);
        l.height = n ? h->mpFEFont->getMaxCharHeight() * fe : 21.0f * s;
        w = l.width > w ? l.width : w;
        ht += l.height;
        if (n && !(c.dark >> (i - 1) & 1))
            light = n;
        n++;
    }
    const int buttons = c.buttons[0] && !at;
    if (buttons) {
        const float b = ButtonLine(h, c.buttons, 0.0f, 0.0f, 0.0f, 0, 0) + 6.0f;
        w = b > w ? b : w;
    }
    h->mBigRadioTextLinesNum = n;
    h->mBigRadioTextLineSongIndexMax = light;
    h->mBigRadioBkgdSize = t2Vector(w + 40.0f, ht + (buttons ? kButtonRow : 0.0f) + 28.0f);
    if (!at)
        sCardTop = (float)d.py - h->mBigRadioBkgdSize.y / sTeamGrMan->GetTVDisplayFormat()->mfTVYScale;
    h->mBigRadioBkgdAnimFrame = in;
    h->mBigRadioTextAnimFrame = text;
    h->renderBigRadio(defs, 1);
    if (buttons && text > 0.0f && in >= 1.0f) {
        // the row under the lines, in the box as renderBigRadio placed it (its scale by the picture's lines)
        const float yScale = 1.0f / sTeamGrMan->GetTVDisplayFormat()->mfTVYScale;
        const float top = (float)d.py - h->mBigRadioBkgdSize.y * yScale;
        ButtonLine(h, c.buttons, (float)d.px + 16.0f, top + 14.0f + (ht + 0.5f * kButtonRow) * yScale, text, 24, 1);
    }
    memcpy(h->mBigRadioText, was, sizeof was);
    h->mBigRadioTextLinesNum = wasLines, h->mBigRadioTextLineSongIndexMax = wasSongs;
    h->mBigRadioBkgdSize = wasSize;
    h->mBigRadioBkgdAnimFrame = wasIn, h->mBigRadioTextAnimFrame = wasText;
    h->mpHUDFont->setScale(one);
    h->mpFEFont->setScale(one);
    h->mpHUDFont->setShadowOffset(two);
    h->mpFEFont->setShadowOffset(two);
}

/** 0 .. 1 over the radio's phase length from @p from. */
float Phase(unsigned long long now, unsigned long long from)
{
    const float t = (float)((double)(now - from) / 1e9) / kSlide;
    return now <= from ? 0.0f : t > 1.0f ? 1.0f : t;
}

void CardLog(const PcCard& c, const char* what)
{
    HostLog("card", "%s: \"%s%s%s%s%s%s%s\"%s%s%s", what, c.head, c.line[0][0] ? " | " : "", c.line[0],
            c.line[1][0] ? " | " : "", c.line[1], c.line[2][0] ? " | " : "", c.line[2], c.buttons[0] ? " [" : "",
            c.buttons, c.buttons[0] ? "]" : "");
}

} // namespace

void PcUiSoundOnce(int sound, int key, const char* what)
{
    // (the menus' own sounds by cSSXAudio::MenuSound's patches; back, challenge and mail are in the menus' bank only)
    static const struct {
        const char* name;
        int bank, patch;
    } kSounds[] = {{"none", 0, 0}, {"Transport request (the M-Comm's)", kPcPromptMComm, 1},
                   {"question (challenge)", kPcPromptMenus, 16}, {"news (mail)", kPcPromptMenus, 17},
                   {"accept (forward)", kPcPromptMain, 3}, {"decline (back)", kPcPromptMenus, 4},
                   {"refused (error)", kPcPromptMain, 13}, {"panel (overlay)", kPcPromptMain, 18}};
    for (int i = 0; i < kKeys && i < sKeyCount; i++)
        if (sKeys[i] == key)
            return;
    sKeys[sKeyAt] = key;
    sKeyAt = (sKeyAt + 1) % kKeys;
    sKeyCount++;
    if (sound <= kPcUiSilent || sound > kPcUiPanel) {
        HostLog("card", "sound: the screen's own for \"%s\", prompt %08x", what, (unsigned int)key);
        return;
    }
    const int was = PcSndSeamPresentation(1);
    unsigned int rng[6];                                    // (a sound may draw the presentation's generator)
    memcpy(rng, BXrandom, sizeof rng);
    int bank = kSounds[sound].bank, patch = kSounds[sound].patch, voice = PcPromptSound(bank, patch);
    if (voice < 0 && bank != kPcPromptMain)                 // (no such bank: the overlays' sound, always there)
        voice = PcPromptSound(bank = kPcPromptMain, patch = 18);
    memcpy(BXrandom, rng, sizeof rng);
    PcSndSeamPresentation(was);
    static const char* const kBanks[] = {"the Transport cutscene's", "the menus'", "the ride's main"};
    HostLog("card", "sound: %s, patch %d of %s bank, %s (voice %x), for \"%s\", prompt %08x", kSounds[sound].name, patch,
            kBanks[bank], voice < 0 ? "NOT PLAYED" : "playing", (unsigned int)voice, what, (unsigned int)key);
}

void PcCardFrame(cOVStateHUD1P* h, const PcCard* want)
{
    const unsigned long long now = HostMonotonicNs();
    Shown& s = sCard;
    if (want) {
        if (!s.on || s.outNs) {                             // (a card on its way out turns back)
            s.inNs = now - (s.on ? (unsigned long long)(kSlide * 1e9f * (1.0f - Phase(now, s.outNs))) : 0ull);
            s.textNs = s.inNs + (unsigned long long)(kSlide * 1e9f);
        }
        if (!s.on || s.card.key != want->key) {
            CardLog(*want, "shown");
            if (s.on && now > s.textNs)
                s.textNs = now;                             // (the box stays, its new text fades in)
            PcUiSoundOnce(want->sound, want->key, want->head);
        }
        s.on = 1;
        s.outNs = 0;
        s.card = *want;
    } else if (s.on && !s.outNs) {
        s.outNs = now;
    }
    if (!s.on)
        return;
    float in = Phase(now, s.inNs), text = Phase(now, s.textNs);
    if (s.outNs) {
        const float out = Phase(now, s.outNs);
        if (out >= 1.0f) {
            s.on = 0;
            return;
        }
        text *= out < 0.5f ? 1.0f - 2.0f * out : 0.0f;
        in = 1.0f - out;
    }
    DrawCard(h, s.card, in, text, 0);
}

void PcCardAt(cOVStateHUD1P* h, const PcCard* c, float x, float y)
{
    const float at[2] = {x, y};
    PcUiSoundOnce(c->sound, c->key, c->head);
    DrawCard(h, *c, 1.0f, 1.0f, at);
}

int PcCardUp(void)
{
    return sCard.on;
}

float PcCardTop(void)
{
    return sCard.on ? sCardTop / 480.0f : 1.0f;
}

void PcCardReset(void)
{
    memset(&sCard, 0, sizeof sCard);            // (the sounded prompts stay: a player back in the same segment)
}

// ---- texts and bars ----------------------------------------------------------------------------------------------

void PcTeamGroup(float x, float y)
{
    static tHUDDef group[8];
    static int at;
    tHUDDef& d = group[at++ & 7];               // (the group is the element's address and its x)
    d = gHUD1P[kHUD_PointTarget];
    d.px = (short)x, d.py = (short)y;
    t2Vector pos;
    d.getPos(pos);
}

void PcTeamQuad(cOVStateHUD1P* h, float x, float y, float w, float ht, const float argb[4], int layer)
{
    SetLayer(layer);
    h->renderQuad(t2Vector(x, y), t2Vector(w, ht), t2Vector(1.0f, 1.0f), tARGB(argb[0], argb[1], argb[2], argb[3]));
}

void PcTeamText(cOVStateHUD1P* h, int fe, const char* text, float x, float y, int align, float scale,
                const float argb[4], int layer)
{
    cFont* font = fe ? h->mpFEFont : h->mpHUDFont;
    const t2Vector was = font->ShadowOffset;
    const float stroke = fe ? 0.0f : 2.0f * (scale > 1.0f ? 1.0f : scale);
    font->ShadowOffset.x = font->ShadowOffset.y = stroke;
    font->setScale(t2Vector(scale, scale));
    tRect ext;
    font->textExtent(text, &ext, false);
    SetLayer(layer);
    font->setColor(tARGB(argb[0], argb[1], argb[2], argb[3]));
    font->setShadowColour(tARGB(argb[0], 0.0f, 0.0f, 0.0f));
    font->text(align < 0 ? x : align > 0 ? x - ext.W : x - 0.5f * ext.W, y, text);
    font->setShadowColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
    font->setScale(t2Vector(1.0f, 1.0f));
    font->ShadowOffset = was;
}

void PcTeamOutlined(cOVStateHUD1P* h, const char* text, float x, float y, int align, float scale, const float argb[4],
                    int layer)
{
    static const float kAt[4][2] = {{-1.0f, -1.0f}, {1.0f, -1.0f}, {-1.0f, 1.0f}, {1.0f, 1.0f}};
    const float dark[4] = {argb[0] * 0.7f, 0.0f, 0.06f, 0.16f};
    for (int i = 0; i < 4; i++)
        PcTeamText(h, 0, text, x + kAt[i][0], y + kAt[i][1], align, scale, dark, layer);
    PcTeamText(h, 0, text, x, y, align, scale, argb, layer);
}

float PcTeamWidth(cOVStateHUD1P* h, const char* text)
{
    tRect ext;
    h->mpHUDFont->setScale(t2Vector(1.0f, 1.0f));
    h->mpHUDFont->textExtent(text, &ext, false);
    return ext.W;
}

void PcCountText(int seconds, char* out, int size)
{
    seconds = seconds < 0 ? 0 : seconds;
    snprintf(out, (size_t)size, "%d:%02d", seconds / 60, seconds % 60);
}

// ---- the standings -----------------------------------------------------------------------------------------------

namespace {

// the two screens' objects by their hash names (their numbered rows follow each other: row i is base + i, from 1)
enum {
    kHeatRank = 0x07885120, kHeatRider = 0x08FAC8C0, kHeatRun1 = 0x09C424F0, kHeatRun2 = 0x09C425F0,
    kHeatTotal = 0x0B6A82C0,                                            // 43heat_standings' rows
    kHeadRun1 = 0x006EB871, kHeadRun2 = 0x006EB872, kHeadTotal = 0x007B6A7C,    // its heads
    kColRank = 0x01243D83, kColRider = 0x01283B63, kColRun1 = 0x07109B9E, kColRun2 = 0x0306F23E,
    kColTotal = 0x012712DC,                                             // its columns' groups
    kHelpSorry = 0x0667B1F9, kHelpAdvance = 0x0A642835, kHelpPlace = 0x01E8F910,    // its help lines
    kButtonIcon = 0x00077698,                                           // the menu's button picture
    kTrackEvent = 0x01ABC714, kTitle = 0x007B0B25, kMenuRow = 0x0263FE50,       // both screens'
    kFinRank = 0x007884E0, kFinRider = 0x078FAC50, kFinScore = 0x07AA5C20,      // 43final_standings' rows
    kFinGold = 0x0006E624, kFinSilver = 0x07A03CC2, kFinBronze = 0x06996605, kFinHead = 0x061A88B5,
    kFinHelp = 0x0C37A134
};
const float kRowText[4] = {1.0f, 0.373f, 0.663f, 0.706f};       // the tables' blue-green row text
const float kWhite[4] = {1.0f, 1.0f, 1.0f, 1.0f};
const float kFinalStep = 20.0f, kHeatStep = 24.0f;              ///< a row's height in the two tables
const float kFinalPointsX = 508.0f;                             ///< the final's extra column (the points)
const float kFinalTimeDx = -46.0f;                              ///< its time column's move to the left

/** An object moved from where the screen has it (an entrance's frames set it back). */
struct Move {
    cUIThing* thing;
    float dx, dy, x, y;             ///< the move; where it was put last
};

/** A name's size beside the screen's own (Fit); an entrance's frames set the screen's back. */
struct Size {
    float fit;                      ///< of the screen's (0: not ours)
    float x, y, last;               ///< the screen's scale; the x we put last
};

struct Filled {
    cUIState* state;
    int final;
    PcTable t;
    Move move[24];
    int moves;
    Size name[kPcTableRows];
    unsigned long long upNs;        ///< its entrance over since (0: not yet)
} sTab;

cUIThing* Find(cUIState* s, int hash)
{
    return s && s->mpScreen ? cUIScreen_getObjectByHashName(s->mpScreen, hash) : 0;
}

/** Text object @p hash of @p s shown with @p text (""/null: hidden). Its animation stays: the screen's entrance fades
 *  it in with its panel (round COSCREEN: taken off before, the rows stood there before the panel). */
cUIText* Put(cUIState* s, int hash, const char* text)
{
    cUIThing* t = Find(s, hash);
    if (!t)
        return 0;
    t->setVisible(text && text[0]);
    if (!text || !text[0] || t->getType() != 0x17)
        return 0;
    ((cUIText*)t)->setAsciiString(text);
    return (cUIText*)t;
}

void MoveBy(cUIState* s, int hash, float dx, float dy)
{
    cUIThing* t = Find(s, hash);
    if (!t || sTab.moves >= (int)(sizeof sTab.move / sizeof sTab.move[0]))
        return;
    Move& m = sTab.move[sTab.moves++];
    m.thing = t, m.dx = dx, m.dy = dy;
    m.x = m.y = -9999.0f;
}

/** A name in @p room (the font's extent units at scale 1): smaller, down to 4/5; still too long, cut with "..".
 *  @return its size */
float Fit(cUIText* t, const char* full, float room)
{
    const t3Vector own = t->mScale;
    t3Vector ext;
    char cut[40];
    t->mScale.x = t->mScale.y = 1.0f;       // (the entrance's own, about 0.7, comes with its frames)
    t->getTextExtent(&ext);
    float fit = ext.x > room ? room * 0.99f / ext.x : 1.0f;
    fit = fit < 0.8f ? 0.8f : fit;
    for (int len = (int)strlen(full) - 1; len > 0 && ext.x * fit > room; len--) {
        snprintf(cut, sizeof cut, "%.*s..", len, full);
        t->setAsciiString(cut);
        t->getTextExtent(&ext);
    }
    t->mScale = own;
    return fit;
}

/** The names' sizes put on the screen's own (@p back: taken off again). */
void HoldSizes(int back)
{
    for (int r = 0; r < kPcTableRows; r++) {
        Size& z = sTab.name[r];
        if (!(z.fit > 0.0f && z.fit < 1.0f))
            continue;
        cUIThing* t = Find(sTab.state, (sTab.final ? kFinRider : kHeatRider) + r + 1);
        if (!t)
            continue;
        if (t->mScale.x != z.last)
            z.x = t->mScale.x, z.y = t->mScale.y;
        t->mScale.x = z.last = back ? z.x : z.x * z.fit;
        t->mScale.y = back ? z.y : z.y * z.fit;
    }
}

void TeamArgb(int team, float argb[4])
{
    unsigned char rgb[3];
    PcTeamsColour(team, PcNetViewRider(), rgb);
    argb[0] = 1.0f;
    for (int i = 0; i < 3; i++)
        argb[1 + i] = rgb[i] / 255.0f;
}

/** Object @p hash in @p rgb (red, green, blue), its opacity the screen's. */
void Tint(cUIState* s, int hash, const float* rgb)
{
    if (cUIThing* t = Find(s, hash))
        t->mColour.R = rgb[0], t->mColour.G = rgb[1], t->mColour.B = rgb[2];
}

/** SSX3_TABLE_LOG=1 (a test): a table's opacities in each frame of its entrance. */
void EntranceLog(cUIState* s)
{
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("SSX3_TABLE_LOG");
        on = e && *e == '1';
    }
    if (!on || s->mAttrBits.mMode > cUIState::kUPDATE || sTab.upNs)
        return;
    float a[4];
    const int f = sTab.final, hash[4] = {kTitle, (f ? kFinRank : kHeatRank) + 1, (f ? kFinRider : kHeatRider) + 1,
                                         (f ? kFinScore : kHeatRun1) + 1};
    for (int i = 0; i < 4; i++) {
        cUIThing* t = Find(s, hash[i]);
        a[i] = t ? t->mColour.A : -1.0f;
    }
    HostLog("card", "entrance: mode %d title %.2f rank %.2f name %.2f value %.2f", s->mAttrBits.mMode, a[0], a[1], a[2],
            a[3]);
}

void TableBegin(cUIState* state, const PcTable* t, int final)
{
    if (sTab.state == state)
        HoldSizes(1);                       // (filled again)
    memset(&sTab, 0, sizeof sTab);
    sTab.state = state;
    sTab.final = final;
    sTab.t = *t;
    char line[400];
    int n = 0;
    for (int r = 0; r < t->rows && n < (int)sizeof line - 90; r++) {
        const PcTableRow& w = t->row[r];
        n += snprintf(line + n, sizeof line - (size_t)n, "%s%s,%s,%s,%s,%s", r ? " / " : "", w.cell[0], w.cell[1],
                      w.cell[2], w.cell[3], w.cell[4]);
    }
    HostLog("card", "%s \"%s\" (%s,%s,%s): %s; \"%s\"; \"%s\"", final ? "results" : "standings", t->title, t->head[0],
            t->head[1], t->head[2], line, t->help, t->menu);
}

/** Row @p r's top (0-based), where the screen has its rank now (a rival event's final has its table higher). */
float RowY(cUIState* s, int r)
{
    cUIThing* t = Find(s, (sTab.final ? kFinRank : kHeatRank) + r + 1);
    t3Vector p;
    if (!t)
        return 185.0f + kFinalStep * (float)r;
    t->getAbsPosition(&p);
    return p.y;
}

} // namespace

void PcTableHeatMenu(cUIState* state, const char* text)
{
    for (int i = 0; i < 5; i++) {
        cUIThing* b = Find(state, kMenuRow + i);
        if (!b)
            continue;
        b->setStatic(1);                        // (nothing to choose: the next heat comes by itself)
        b->mMiscData = 0;
        Put(state, kMenuRow + i, i ? 0 : text);
    }
    if (cUIThing* icon = Find(state, kButtonIcon))
        icon->setVisible(0);
}

void PcTableHeatFill(cUIState* state, const PcTable* t)
{
    TableBegin(state, t, 0);
    Put(state, kTitle, t->title);
    Put(state, kHeadRun1, t->head[0]);
    Put(state, kHeadRun2, t->head[1]);
    Put(state, kHeadTotal, t->head[2]);
    static const int kBase[kPcTableCells] = {kHeatRank, kHeatRider, kHeatRun1, kHeatRun2, kHeatTotal};
    for (int r = 0; r < kPcTableRows; r++) {
        const PcTableRow* w = r < t->rows ? &t->row[r] : 0;
        for (int c = 0; c < kPcTableCells; c++) {
            cUIText* x = Put(state, kBase[c] + r + 1, w ? w->cell[c] : 0);
            if (x && c == 1)
                sTab.name[r].fit = Fit(x, w->cell[c], (t->wide ? 234.0f : 200.0f) - (w->member ? 20.0f : 0.0f));
        }
        if (w && w->member)
            MoveBy(state, kHeatRider + r + 1, 12.0f, 0.0f);
    }
    MoveBy(state, kColRank, -7.0f, 0.0f);
    MoveBy(state, kColRider, -15.0f, 0.0f);
    MoveBy(state, kColRun1, t->wide ? 44.0f : 30.0f, 0.0f);
    MoveBy(state, kColRun2, t->wide ? 29.0f : 20.0f, 0.0f);
    MoveBy(state, kColTotal, 14.0f, 0.0f);
    for (int i = 1; i <= 6; i++)
        Put(state, kHelpPlace + i, 0);
    Put(state, kHelpAdvance, 0);
    Put(state, kHelpSorry, t->help);
    PcTableHeatMenu(state, t->menu);
    PcTableFrame(state);
}

void PcTableFinalFill(cUIState* state, const PcTable* t)
{
    TableBegin(state, t, 1);
    Put(state, kTitle, t->title);
    Put(state, kFinHead, t->head[0]);
    const int extra = t->head[1][0] != 0;
    if (extra)
        MoveBy(state, kFinHead, kFinalTimeDx, 0.0f);
    for (int r = 0; r < kPcTableRows; r++) {
        const PcTableRow* w = r < t->rows ? &t->row[r] : 0;
        Put(state, kFinRank + r + 1, w ? w->cell[0] : 0);
        cUIText* x = Put(state, kFinRider + r + 1, w ? w->cell[1] : 0);
        if (x)
            sTab.name[r].fit = Fit(x, w->cell[1], extra ? 230.0f : 280.0f);
        Put(state, kFinScore + r + 1, w ? w->cell[2] : 0);
        if (w && w->member)
            MoveBy(state, kFinRider + r + 1, 12.0f, 0.0f);
        if (extra)
            MoveBy(state, kFinScore + r + 1, kFinalTimeDx, 0.0f);
    }
    if (cUIThing* help = Find(state, kFinHelp))
        help->setVisible(1);
    Put(state, kFinHelp, t->help);
    if (t->menu[0])
        Put(state, kMenuRow, t->menu);       // (the one choice stays the game's: leave)
    PcTableFrame(state);
}

void PcTableFinalMenu(cUIState* state, const char* text)
{
    if (cUIThing* icon = Find(state, kButtonIcon))
        icon->setVisible(text[0] != 0);
    if (PcTableOn(state))
        snprintf(sTab.t.menu, sizeof sTab.t.menu, "%s", text);
    Put(state, kMenuRow, text);
}

void PcTableFinalDuo(cUIState* state, int team)
{
    float name[4];
    TeamArgb(team, name);
    for (int r = 1; r <= 2; r++) {
        Tint(state, kFinRank + r, kWhite + 1);
        Tint(state, kFinRider + r, name + 1);
        Tint(state, kFinScore + r, kRowText + 1);
    }
}

void PcTableMedal(cUIState* state, int icon, int row)
{
    static const int kIcon[3] = {kFinGold, kFinSilver, kFinBronze};
    cUIThing* t = icon >= 0 && icon < 3 ? Find(state, kIcon[icon]) : 0;
    if (!t)
        return;
    t->setVisible(row >= 0);
    if (row >= 0 && row != icon)
        MoveBy(state, kIcon[icon], 0.0f, kFinalStep * (float)(row - icon));
}

int PcTableOn(const cUIState* state)
{
    return state && sTab.state == state;
}

int PcTableUp(void)
{
    return sTab.state != 0;
}

void PcTableFrame(cUIState* top)
{
    if (!sTab.state)
        return;
    if (top != sTab.state) {
        memset(&sTab, 0, sizeof sTab);          // (gone, its objects with it)
        return;
    }
    for (int i = 0; i < sTab.moves; i++) {
        Move& m = sTab.move[i];
        t3Vector& p = m.thing->mPosition;
        if (p.x == m.x && p.y == m.y)
            continue;
        p.x = m.x = p.x + m.dx;
        p.y = m.y = p.y + m.dy;
    }
    if (sTab.final && !sTab.upNs && sTab.t.menu[0])
        Put(top, kMenuRow, sTab.t.menu);     // (its focus names the choice after the fill: "Quit")
    static const int kHeat[kPcTableCells] = {kHeatRank, kHeatRider, kHeatRun1, kHeatRun2, kHeatTotal};
    static const int kFinal[3] = {kFinRank, kFinRider, kFinScore};
    for (int r = 0; r < sTab.t.rows; r++) {     // (an entrance's frames put the texts' own colours back)
        const int team = sTab.t.row[r].team;
        float name[4];
        memcpy(name, kRowText, sizeof name);
        if (team >= 0)
            TeamArgb(team, name);
        for (int c = 0; c < (sTab.final ? 3 : (int)kPcTableCells); c++)
            Tint(top, (sTab.final ? kFinal : kHeat)[c] + r + 1,
                 (c == 1 ? name : c == 0 || c == 4 ? kWhite : kRowText) + 1);
    }
    HoldSizes(0);
    EntranceLog(top);
}

void PcTableDraw(cOVStateHUD1P* h, cUIState* state)
{
    if (!PcTableOn(state) || !h)
        return;
    const unsigned long long now = HostMonotonicNs();
    if (state->mAttrBits.mMode != cUIState::kUPDATE) {
        if (state->mAttrBits.mMode > cUIState::kUPDATE)
            return;
        sTab.upNs = 0;                          // (its entrance: the bars come once the panel stands)
        return;
    }
    if (!sTab.upNs)
        sTab.upNs = now;
    const float a = Phase(now, sTab.upNs);
    const PcTable& t = sTab.t;
    PcTeamGroup(320.0f, 240.0f);
    float argb[4];
    for (int i = 0; i < t.bars; i++) {
        TeamArgb(t.barTeam[i], argb);
        argb[0] = a;
        PcTeamQuad(h, sTab.final ? 186.0f : 76.0f, RowY(state, t.barFrom[i]) - 1.0f, 5.0f,
                   (sTab.final ? kFinalStep : kHeatStep) * (float)t.barRows[i] - 6.0f, argb, 17);
    }
    if (t.line > 0) {
        const float line[4] = {0.56f * a, 1.0f, 1.0f, 1.0f};
        PcTeamQuad(h, 84.0f, RowY(state, t.line) - 4.75f, 458.0f, 1.5f, line, 17);  // (the middle of the bars' gap)
    }
    if (sTab.final && t.head[1][0]) {
        const float head[4] = {a, 1.0f, 1.0f, 1.0f}, text[4] = {a, kRowText[1], kRowText[2], kRowText[3]};
        PcTeamText(h, 1, t.head[1], kFinalPointsX, RowY(state, 0) - 24.0f, -1, 0.6f, head, 17);
        for (int r = 0; r < t.rows; r++)
            if (t.row[r].cell[3][0])
                PcTeamText(h, 1, t.row[r].cell[3], kFinalPointsX, RowY(state, r), -1, 0.6f, text, 17);
    }
}
