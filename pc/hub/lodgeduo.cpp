// pc/hub/lodgeduo.cpp: the partner in the lodge both riders share (round COLODGE; pc/hub/lodgeduo.h). Host build only.
#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "coopload.h"
#include "hub.h"
#include "hubpage.h"
#include "hubui.h"
#include "lodgeduo.h"
#include "fe/festate.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"
#include "ui/uithing.h"
#include "util/list.h"
#include "../net/teams.h"
#include "../ui/ui.h"
#include "../../host/plat/hostlog.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
int cListNode_isSentinel(cListNode*) __asm__("isSentinel__9cListNode");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag) __asm__("playFrame__9cUIScreenUsi");
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

namespace {

enum {
    kPoints = 5,                ///< an attribute's points a level (pc/hub/hubctm.cpp)
    kLevels = 11,
    kAloneAfterS = 60           ///< ready for so long: Ride on alone is offered
};

const char* const kNames[7] = {"Speed", "Acceleration", "Trick", "Edging", "Spin", "Toughness", "Stability"};
const char* const kMenus[kPcHubLodgeMenus] = {"Lodge", "Equip Gear", "Buy Gear", "Buy Attributes", "Rider Details",
                                              "Riders"};

int gPageFrames;                ///< the page's last picture was so many frames ago (PcLodgePageUp)

/** @p text at @p size, smaller until it fits @p width. @return the size used */
float Fit(float x, float y, float size, float width, unsigned int c, const char* text, int flags)
{
    float s = size;
    while (s > 16.0f && PcUiTextWidth(s, text) > width)
        s -= 1.0f;
    PcUiText(x, y + 0.55f * (size - s), s, c, text, flags);
    return s;
}

int Slot(int side) { return side ? 1 - PcLodgeNow().slot : PcLodgeNow().slot; }

/** The colour of rider @p side's team; @p light: as the names are written on the mountain. */
unsigned int Team(int side, bool light = false)
{
    unsigned int c[2];
    PcDuoColours(Slot(side), PcLodgeNow().slot, c);
    return c[light];
}

/** Where rider @p side is, and its colour. */
const char* Where(int side, unsigned int* c)
{
    const PcLodgeView& v = PcLodgeNow();
    const PcLodgeSide& p = v.side[side];
    *c = kPcUiSoft;
    if (side && v.riding)
        return "On the mountain";
    if (v.riding && !p.ready)
        return "In the lodge";                  // (nobody waits for it)
    if (side && !v.here)
        return *c = kPcUiAmber, "Connection lost";
    if (p.ready)
        return *c = kPcUiLime, "READY";
    if (p.menu == kPcHubLodgeRiders)
        return "Not  ready";                    // (the font's space is narrow at this size)
    return p.menu >= 0 && p.menu < kPcHubLodgeMenus ? kMenus[p.menu] : "Lodge";
}

/** Attribute @p k of @p r in the shop's levels (8.4). */
float Level(const PcHubCtmRider& r, int k)
{
    const float v = (float)r.attributes[k] / kPoints;
    return v < 0.0f ? 0.0f : v > kLevels ? (float)kLevels : v;
}

/** 1: rider @p p has more of attribute @p k than it came in with. */
int Gained(const PcLodgeSide& p, int k)
{
    return p.haveWas && p.haveNow && p.now.attributes[k] > p.was.attributes[k];
}

/** The portrait card of rider @p side in @p r: the picture, the team's edge, the name, where it is. */
void Head(const PcUiRect& r, int side, float a)
{
    const PcLodgeSide& p = PcLodgeNow().side[side];
    const PcUiRect pic = {r.x, r.y, r.w, r.w * 0.5f}, edge = {r.x, r.y + pic.h, r.w, 5.0f};
    const unsigned int team = PcUiAlpha(Team(side), a);
    PcUiBox(r, PcUiAlpha(0xF060460Eu, a), PcUiAlpha(0xF5302005u, a), true, 0.0f, 0, 0.0f);
    PcHubUiPortrait(pic, p.character, side && !PcLodgeNow().here && !PcLodgeNow().riding, a);
    PcUiBox(edge, team, team, false, 0.0f, 0, 0.0f);
    unsigned int c;
    const char* where = Where(side, &c);
    Fit(r.x + 16.0f, edge.y + 14.0f, 32.0f, r.w - 32.0f, PcUiAlpha(Team(side, true), a), p.name,
        kPcUiBold | kPcUiShadow);
    Fit(r.x + 16.0f, edge.y + 52.0f, 24.0f, r.w - 32.0f, PcUiAlpha(c, a), where, p.ready ? kPcUiBold : 0);
}

/** Attribute @p k of rider @p side as a bar in @p r (@p right: it grows to the left), what is new in lime. */
void Bar(const PcUiRect& r, int side, int k, bool right, float a)
{
    const PcLodgeSide& p = PcLodgeNow().side[side];
    PcUiBox(r, PcUiAlpha(0x24FFFFFFu, a), PcUiAlpha(0x24FFFFFFu, a), false, 0.0f, 0, 0.0f);
    if (!p.haveNow)
        return;
    const float now = Level(p.now, k), was = Gained(p, k) ? Level(p.was, k) : now;
    const float step = r.w / kLevels;
    PcUiRect f = {right ? r.x + r.w - was * step : r.x, r.y, was * step, r.h};
    if (was > 0.0f)
        PcUiBox(f, PcUiAlpha(Team(side, right), a), PcUiAlpha(Team(side, !right), a), false, 0.0f, 0, 0.0f);
    f.w = (now - was) * step;
    f.x = right ? r.x + r.w - now * step : r.x + was * step;
    if (now > was)
        PcUiBox(f, PcUiAlpha(kPcUiLime, a), PcUiAlpha(kPcUiLime, a), false, 0.0f, 0, 0.0f);
}

/** Its money as the game writes it: $396,000. */
void Money(const PcLodgeSide& p, char* out, int size)
{
    const int m = p.now.money;
    if (!p.haveNow)
        out[0] = 0;
    else if (m >= 1000000)
        snprintf(out, size, "$%d,%03d,%03d", m / 1000000, m / 1000 % 1000, m % 1000);
    else if (m >= 1000)
        snprintf(out, size, "$%d,%03d", m / 1000, m % 1000);
    else
        snprintf(out, size, "$%d", m);
}

/** What rider @p side bought since it came in: a line each from @p y down, at most @p lines, in its bars' column. */
void News(float x, float y, float w, int side, int lines, float a)
{
    const PcLodgeSide& p = PcLodgeNow().side[side];
    if (!p.items)
        return;
    PcUiText(x, y, 23.0f, PcUiAlpha(kPcUiLime, a), "NEW", kPcUiBold);
    const int shown = p.items > lines ? lines - 1 : p.items;
    for (int i = 0; i < shown; i++)
        Fit(x, y + 30.0f * (i + 1), 23.0f, w, PcUiAlpha(kPcUiWhite, a), p.item[i], 0);
    if (p.items > shown) {
        char more[24];
        snprintf(more, sizeof more, "+%d", p.items - shown);
        PcUiText(x, y + 30.0f * (shown + 1), 23.0f, PcUiAlpha(kPcUiMuted, a), more, 0);
    }
}

/**
 * The panel: a chip in the title's line, between the title and the game's logo. Everything below that line is some shop
 * screen's (a list, a price, the rider's own picture), at 4:3 to the edges; round COLODGE's other two forms, a card at
 * the right and a strip at the bottom, covered prices and prompts there.
 */
void Panel(float a)
{
    const PcLodgeSide& p = PcLodgeNow().side[1];
    const bool narrow = PcUiWidth() < 1600.0f;
    const float w = narrow ? 500.0f : 540.0f, h = 84.0f;
    const PcUiRect r = {PcUiWidth() - (narrow ? 290.0f : 350.0f) - w, 52.0f, w, h};    // (the logo is right of it)
    const PcUiRect pic = {r.x + 6.0f, r.y, 2.0f * h, h}, edge = {r.x, r.y, 6.0f, h};
    PcUiPanel(r, a);
    PcHubUiPortrait(pic, p.character, !PcLodgeNow().here && !PcLodgeNow().riding, a);
    if (p.ready) {                          // (seen from inside a shop's list: the whole strip)
        const PcUiRect strip = {pic.x + pic.w, r.y, r.w - 6.0f - pic.w, h};
        PcUiBox(strip, PcUiAlpha(kPcUiLime, a), PcUiAlpha(kPcUiLime, a), false, 0.0f, 0, 0.0f);
    }
    PcUiBox(edge, PcUiAlpha(Team(1), a), PcUiAlpha(Team(1), a), false, 0.0f, 0, 0.0f);
    unsigned int c;
    const char* where = Where(1, &c);
    const float x = pic.x + pic.w + 16.0f, tw = r.x + r.w - 18.0f - x;
    char money[24];
    Money(p, money, sizeof money);
    const float mw = money[0] ? PcUiTextWidth(22.0f, money) + 12.0f : 0.0f;
    const unsigned int ink = 0xFF30200Eu;       // (on the lime)
    Fit(x, r.y + 10.0f, 30.0f, tw, PcUiAlpha(p.ready ? ink : Team(1, true), a), p.name, kPcUiBold);
    Fit(x, r.y + 48.0f, 23.0f, tw - mw, PcUiAlpha(p.ready ? ink : c, a), where, p.ready ? kPcUiBold : 0);
    PcUiText(x + tw, r.y + 48.0f, 22.0f, PcUiAlpha(p.ready ? ink : kPcUiLime, a), money, kPcUiAlignRight);
}

/** The page's riders: the cards over one table, the two mirrored about the attributes' names. */
void Duo(const PcUiRect& r, float a)
{
    const PcLodgeView& v = PcLodgeNow();
    const float gap = 16.0f, hw = 0.5f * (r.w - gap), headH = 0.5f * hw + 86.0f;
    for (int i = 0; i < 2; i++) {
        const PcUiRect head = {r.x + i * (hw + gap), r.y, hw, headH};
        Head(head, i, a);
        char money[24];
        Money(v.side[i], money, sizeof money);
        PcUiText(head.x + hw - 16.0f, head.y + headH - 36.0f, 28.0f, PcUiAlpha(kPcUiLime, a), money,
                 kPcUiAlignRight | kPcUiBold | kPcUiShadow);
    }
    const float top = r.y + headH + 14.0f, h = r.y + r.h - top;
    const PcUiRect tab = {r.x, top, r.w, h};
    PcUiPanel(tab, a);
    const float nameW = PcUiTextWidth(23.0f, "Acceleration") + 36.0f, mid = r.x + 0.5f * r.w;
    const float bw = 0.5f * (r.w - nameW) - 80.0f, rowH = PcUiWidth() < 1600.0f ? 34.0f : 30.0f;
    for (int k = 0; k < 7; k++) {
        const float cy = top + 14.0f + (k + 0.5f) * rowH;
        PcUiText(mid, cy - 13.0f, 23.0f, PcUiAlpha(kPcUiSoft, a), kNames[k], kPcUiAlignCentre);
        for (int i = 0; i < 2; i++) {
            const PcUiRect bar = {i ? mid + 0.5f * nameW : mid - 0.5f * nameW - bw, cy - 8.0f, bw, 16.0f};
            Bar(bar, i, k, !i, a);
            char n[8];
            snprintf(n, sizeof n, "%.1f", (double)Level(v.side[i].now, k));
            if (v.side[i].haveNow)
                PcUiText(i ? bar.x + bw + 12.0f : bar.x - 12.0f, cy - 14.0f, 24.0f,
                         PcUiAlpha(Gained(v.side[i], k) ? kPcUiLime : kPcUiWhite, a), n,
                         (i ? kPcUiAlignLeft : kPcUiAlignRight) | kPcUiBold);
        }
    }
    const float ny = top + 14.0f + 7.0f * rowH + 12.0f;
    const int lines = (int)((r.y + r.h - ny - 40.0f) / 30.0f);
    for (int i = 0; i < 2; i++)
        News(i ? mid + 0.5f * nameW : r.x + 20.0f, ny, 0.5f * (r.w - nameW) - 20.0f, i, lines < 1 ? 1 : lines, a);
}

/** The page of both riders, with Ready. */
struct cPCLodgeDuo : public cFEState {
    cPCLodgeDuo(cUIEngine* engine)
        : cFEState(engine), mLeaving(false), mFrames(0), mLeaveFrame(0), mGone(-1), mAsk(false)
    {
        mHashName = 9;                      // (the hub pages': the front end's Back from it is handled here)
    }

    virtual void onCreateScreen()
    {
        mpScreen = (cUIScreen*)cUIEngine_addScreenByHashName(mpEngine, this, GetHashValue32("11my_rules"), 0);
        if (mpScreen)
            cUIScreen_playFrame(mpScreen, 0, 0);
        PcUiReset();
        HostLog("hub", "ui: lodge: the riders' page opens");
    }

    virtual void onUpdate()
    {
        cFEState::onUpdate();
        mFrames++;
    }

    virtual bool onInputBegin(cUIInput* input)
    {
        if (!input || mLeaving || PcCoopLoadOn())
            return true;
        if (input->isNext())
            PcUiPushAction(kPcUiConfirm);
        if (input->isPrevious())
            PcUiPushAction(kPcUiBack);
        if (input->isUp())
            PcUiPushAction(kPcUiUp);
        if (input->isDown())
            PcUiPushAction(kPcUiDown);
        if (input->isLeft())
            PcUiPushAction(kPcUiLeft);
        if (input->isRight())
            PcUiPushAction(kPcUiRight);
        return true;
    }

    virtual void onRender2D()
    {
        if (mpScreen) {
            static const int kKeep[] = {0x00000687, 0x00006894, 0x08FD646E, 0x0832D0CE};  // bg, art, the ice art
            for (cListNode* n = mpScreen->mRootGroup.mList.first(); n && !cListNode_isSentinel(n); n = n->mpNext) {
                cUIThing* thing = static_cast<cUIThing*>(n);
                bool keep = false;
                for (unsigned i = 0; i < sizeof kKeep / sizeof kKeep[0]; i++)
                    keep = keep || thing->mHashName == kKeep[i];
                thing->setVisible(keep);
            }
            cFEState::onRender2D();
        }
        build();
    }

  private:
    void sound(int which)
    {
        if (mpEngine->mpSound)
            mpEngine->mpSound->playSound(which);
    }

    void want(int goal, int arg, const char* what)
    {
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: lodge: %s", what);
        PcLodgeWant(goal, arg);
    }

    void build()
    {
        gPageFrames = 0;
        const PcLodgeView& v = PcLodgeNow();
        PcUiBegin();
        const PcUiRect safe = PcUiSafe();
        float in = PcUiAppear("lodge", 300.0f);
        in = 1.0f - (1.0f - in) * (1.0f - in);
        if (mLeaving)
            PcUiSetOpacity(1.0f - (mFrames - mLeaveFrame) / 12.0f);
        if (PcUiFocusMoved())
            sound(cUISoundInterface::kMenuNavVertical);
        PcHubUiPlate("Lodge", in);
        const bool narrow = PcUiWidth() < 1600.0f;
        const float bw = narrow ? 340.0f : 440.0f, gap = narrow ? 24.0f : 40.0f;
        const PcUiRect both = {safe.x, 172.0f, safe.w - bw - gap, 780.0f};
        if (v.partner) {
            Duo(both, in);
        } else {                            // (the partner left the session: this player's own card)
            const PcUiRect r = {safe.x, 172.0f, 720.0f, 680.0f};
            PcHubCtmCard(r, v.side[0].haveNow ? &v.side[0].now : 0, v.side[0].character, v.side[0].name, in);
        }
        // the choices
        const float x = safe.x + safe.w - bw;
        float y = both.y;
        const bool ready = v.goal == kPcLodgeReady, busy = v.goal != kPcLodgeShop && !ready;
        const bool together = v.partner && !v.riding;
        PcUiRect b = {x, y, bw, 72.0f};
        PcUiItemState st;
        // The partner's connection lost: Ride on alone in Ready's place, if it was so as the page opened. Lost later,
        // the two stay as they are: nothing else comes under a thumb that is on Ready. Back again: Ready.
        const int gone = together && !v.here;
        if (mGone < 0)
            mGone = gone;
        if (mGone && !gone) {
            mGone = 0;
            PcUiFocus("ready");
        }
        if (!mGone) {
            st = PcHubUiButton("ready", b, !together ? "Ride on" : ready ? "Cancel ready" : "Ready",
                               kPcUiDefault | (busy ? kPcUiDisabled : 0), "", !ready, in);
            if (st.activated)
                want(ready ? kPcLodgeShop : kPcLodgeReady, 0, ready ? "not ready" : "ready");
            b.y += 88.0f;
        }
        if (gone || (together && ready && v.readyS >= kAloneAfterS)) {
            st = PcHubUiButton("alone", b, "Ride on alone", (mGone ? kPcUiDefault : 0) | (busy ? kPcUiDisabled : 0), "",
                               mGone != 0, in);
            if (st.activated)
                want(kPcLodgeAlone, 0, "ride on alone");
            b.y += 88.0f;
        }
        st = PcHubUiButton("shop", b, "Shop", busy ? kPcUiDisabled : 0, "", false, in);
        const bool shop = st.activated;
        b.y += 88.0f;
        // who rides on: the account's career, that rider's own attributes and gear (round K18); not while ready
        char line[64];
        if (!ready) {
            const int ch = v.side[0].character, still = busy ? kPcUiDisabled : 0;
            st = PcUiItem("rider", b, kPcUiFlip | still, "");
            PcUiBox(b, PcUiAlpha(0x40000000u, in), PcUiAlpha(0x40000000u, in), false, -12.0f, 0, 0.0f);
            PcUiFocusBox(b, st.focus * in, st.shine, still != 0);
            snprintf(line, sizeof line, "<   %s   >", PcHubCharacterName(ch));
            PcUiText(b.x + 0.5f * b.w, b.y + 19.0f, 30.0f, PcUiAlpha(still ? kPcUiMuted : kPcUiWhite, in), line,
                     kPcUiAlignCentre);
            if (st.flip && !still)
                want(kPcLodgeRider, (ch + st.flip + kPcHubCharacters) % kPcHubCharacters, "another rider");
            b.y += 88.0f;
        }
        st = PcHubUiButton("end", b, "Leave session", busy ? kPcUiDisabled : 0, "", false, in);
        if (st.activated)
            mAsk = true;
        b.y += 88.0f;
        // what it waits for, in white on a dark box of its own (the snow is light; no button)
        const bool saving = v.saving || (busy && !mLeaving), waits = ready && together;
        if (v.note[0] || saving || waits) {
            snprintf(line, sizeof line, saving ? "Saving" : "Waiting for %s", v.side[1].name);
            const char* text = v.note[0] ? v.note : line;       // (a wide name: on a line of its own)
            const float in0 = v.note[0] ? 20.0f : 62.0f, tw = bw - in0 - 16.0f;
            b.y += 20.0f;
            b.h = PcUiTextHeight(tw, 26.0f, text) + 32.0f;
            PcUiBox(b, PcUiAlpha(0xD030200Eu, in), PcUiAlpha(0xD030200Eu, in), false, 0.0f, 0, 0.0f);
            if (!v.note[0])
                PcUiSpinner(x + 34.0f, b.y + 0.5f * b.h, 14.0f);
            PcUiTextWrap(x + in0, b.y + 14.0f, tw, 26.0f, PcUiAlpha(v.note[0] ? kPcUiAmber : kPcUiWhite, in), text, 0);
        }
        bool back = false;
        if (mAsk) {
            static const char* const kAnswers[2] = {"Leave", "Stay"};
            const int n = PcUiDialog("Leave session?", "Your progress is kept.", kAnswers, 2, 1, kPcUiToneInfo);
            if (n >= 0) {
                mAsk = false;
                if (n == 0)
                    want(kPcLodgeEnd, 0, "leave the session");
                else
                    sound(cUISoundInterface::kMenuCancel);
            }
        } else {
            back = PcUiTake(kPcUiBack) != 0;
        }
        if ((shop || (back && !busy)) && !mLeaving) {
            sound(back ? cUISoundInterface::kMenuCancel : cUISoundInterface::kMenuSelect);
            HostLog("hub", "ui: lodge: back to the shop");
            mLeaving = true;
            mLeaveFrame = mFrames;
            PcLodgeWant(kPcLodgeShop, 0);
            PcLodgeBackToShop(this);
        }
        const int actions[2] = {kPcUiConfirm, kPcUiBack};
        const char* const labels[2] = {"Select", mAsk ? "Stay" : "Shop"};
        PcUiPromptBar("", actions, labels, 2);
        PcCoopLoadOver();
        PcUiEnd();
    }

    bool mLeaving;
    int mFrames, mLeaveFrame;
    int mGone;                  ///< 1: the partner's connection was lost as the page opened (Ride on alone first)
    bool mAsk;                  ///< Leave session asked: its dialog
};

} // namespace

void PcDuoColours(int slot, int local, unsigned int out[2])
{
    unsigned char c[3];
    PcTeamsColour(PcTeamOf(slot), local, c);
    for (int i = 0; i < 2; i++) {
        out[i] = 0xFF000000u | (unsigned int)c[2] << 16 | (unsigned int)c[1] << 8 | c[0];
        PcTeamsLight(c);
    }
}

int PcLodgePageUp(void) { return gPageFrames < 3; }

void PcLodgePanelFrame(void)
{
    if (gPageFrames < 1000)
        gPageFrames++;
    if (PcLodgePageUp() || !PcUiAssetsLoad())
        return;
    PcUiBegin();
    const PcLodgeView& v = PcLodgeNow();
    if (v.partner) {
        const float a = PcUiAppear("partner", 300.0f);
        Panel(a);
    }
    if (v.note[0]) {                        // (over the help line)
        const float h = PcUiTextHeight(620.0f, 25.0f, v.note) + 32.0f;
        const PcUiRect r = {PcUiSafe().x, 872.0f - h, 660.0f, h};
        PcUiPanel(r, 1.0f);
        PcUiTextWrap(r.x + 20.0f, r.y + 14.0f, r.w - 40.0f, 25.0f, kPcUiAmber, v.note, 0);
    }
    PcCoopLoadOver();
    PcUiEnd();
}

cUIState* PcLodgeNewPage(cUIEngine* engine)
{
    return new ("cPCLodgeDuo", 0, 0) cPCLodgeDuo(engine);
}
