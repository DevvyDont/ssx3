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

unsigned int Team(int side)
{
    const int local = PcLodgeNow().slot;
    unsigned char c[3];
    PcTeamsColour(PcTeamOf(side ? 1 - local : local), local, c);
    return 0xFF000000u | (unsigned int)c[2] << 16 | (unsigned int)c[1] << 8 | c[0];
}

/** Where rider @p side is, and its colour. */
const char* Where(int side, unsigned int* c)
{
    const PcLodgeView& v = PcLodgeNow();
    const PcLodgeSide& p = v.side[side];
    *c = kPcUiSoft;
    if (side && v.riding)
        return "On the mountain";
    if (side && !v.here)
        return *c = kPcUiAmber, "Connection lost";
    if (p.ready)
        return *c = kPcUiLime, "READY";
    return p.menu >= 0 && p.menu < kPcHubLodgeMenus ? kMenus[p.menu] : "Lodge";
}

int Level(const PcHubCtmRider& r, int k)
{
    const int v = r.attributes[k] / kPoints;
    return v < 0 ? 0 : v > kLevels ? kLevels : v;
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
    Fit(r.x + 16.0f, edge.y + 14.0f, 32.0f, r.w - 32.0f, PcUiAlpha(kPcUiWhite, a), p.name, kPcUiBold | kPcUiShadow);
    Fit(r.x + 16.0f, edge.y + 52.0f, 24.0f, r.w - 32.0f, PcUiAlpha(c, a), where, p.ready ? kPcUiBold : 0);
}

/** Attribute @p k of rider @p side as a bar in @p r (@p right: it grows to the left), what is new in lime. */
void Bar(const PcUiRect& r, int side, int k, bool right, float a)
{
    const PcLodgeSide& p = PcLodgeNow().side[side];
    PcUiBox(r, PcUiAlpha(0x24FFFFFFu, a), PcUiAlpha(0x24FFFFFFu, a), false, 0.0f, 0, 0.0f);
    if (!p.haveNow)
        return;
    const int now = Level(p.now, k), was = p.haveWas && Level(p.was, k) < now ? Level(p.was, k) : now;
    const float step = r.w / kLevels;
    PcUiRect f = {right ? r.x + r.w - was * step : r.x, r.y, was * step, r.h};
    if (was)
        PcUiBox(f, PcUiAlpha(right ? 0xFF1F6AFFu : 0xFF1FA2FFu, a), PcUiAlpha(right ? 0xFF1FA2FFu : 0xFF1F6AFFu, a), false,
                0.0f, 0, 0.0f);
    f.w = (now - was) * step;
    f.x = right ? r.x + r.w - now * step : r.x + was * step;
    if (now > was)
        PcUiBox(f, PcUiAlpha(kPcUiLime, a), PcUiAlpha(kPcUiLime, a), false, 0.0f, 0, 0.0f);
}

void Money(const PcLodgeSide& p, char* out, int size)
{
    snprintf(out, size, p.haveNow ? "$%d" : "", p.now.money);
}

/** The attributes as rows of name, bar and level in @p r. */
void Rows(const PcUiRect& r, int side, float size, float a)
{
    const PcLodgeSide& p = PcLodgeNow().side[side];
    const float rowH = r.h / 7.0f, nameW = PcUiTextWidth(size, "Acceleration") + 14.0f, numW = 1.6f * size;
    for (int k = 0; k < 7; k++) {
        const float cy = r.y + (k + 0.5f) * rowH;
        PcUiText(r.x, cy - 0.6f * size, size, PcUiAlpha(kPcUiSoft, a), kNames[k], 0);
        const PcUiRect bar = {r.x + nameW, cy - 6.0f, r.w - nameW - numW, 12.0f};
        Bar(bar, side, k, false, a);
        char n[8];
        snprintf(n, sizeof n, "%d", Level(p.now, k));
        if (p.haveNow)
            PcUiText(r.x + r.w, cy - 0.6f * size, size, PcUiAlpha(kPcUiWhite, a), n, kPcUiAlignRight | kPcUiBold);
    }
}

/** What rider @p side bought since it came in: a line each from @p y down, at most @p lines. */
void News(float x, float y, float w, int side, int lines, float a)
{
    const PcLodgeSide& p = PcLodgeNow().side[side];
    PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiSmall, a), "NEW", kPcUiBold);
    const int shown = p.items > lines ? lines - 1 : p.items;
    for (int i = 0; i < shown; i++)
        Fit(x, y + 28.0f + 28.0f * i, 23.0f, w, PcUiAlpha(kPcUiWhite, a), p.item[i], 0);
    if (p.items > shown) {
        char more[24];
        snprintf(more, sizeof more, "+%d", p.items - shown);
        PcUiText(x, y + 28.0f + 28.0f * shown, 23.0f, PcUiAlpha(kPcUiMuted, a), more, 0);
    }
}

int Layout()
{
    static int which = -1;
    if (which < 0) {
        const char* e = getenv("SSX3_LODGE_LAYOUT");
        which = e && *e >= 'A' && *e <= 'C' ? *e - 'A' : 0;
    }
    return which;
}

/** The panel, layout A: a card at the picture's right edge. */
void PanelCard(float a)
{
    const PcLodgeSide& p = PcLodgeNow().side[1];
    const PcUiRect safe = PcUiSafe();
    const bool narrow = PcUiWidth() < 1600.0f;
    const float w = narrow ? 260.0f : 340.0f;
    const PcUiRect r = {safe.x + safe.w - w, 200.0f, w, 0.5f * w + 300.0f};
    PcUiPanel(r, a);
    const PcUiRect head = {r.x, r.y, w, 0.5f * w + 86.0f};
    Head(head, 1, a);
    char money[24];
    Money(p, money, sizeof money);
    PcUiText(r.x + 16.0f, head.y + head.h + 10.0f, 24.0f, PcUiAlpha(kPcUiLime, a), money, kPcUiBold);
    const PcUiRect rows = {r.x + 16.0f, head.y + head.h + 42.0f, w - 32.0f, 160.0f};
    Rows(rows, 1, 18.0f, a);
}

/** Layout B: a strip along the bottom. */
void PanelStrip(float a)
{
    const PcLodgeSide& p = PcLodgeNow().side[1];
    const PcUiRect safe = PcUiSafe();
    const float w = 760.0f, h = 92.0f;
    const PcUiRect r = {safe.x + safe.w - w, 1080.0f - 64.0f - h, w, h}, pic = {r.x + 8.0f, r.y, 2.0f * h, h};
    const PcUiRect edge = {r.x, r.y, 8.0f, h};
    PcUiPanel(r, a);
    PcHubUiPortrait(pic, p.character, !PcLodgeNow().here, a);
    PcUiBox(edge, PcUiAlpha(Team(1), a), PcUiAlpha(Team(1), a), false, 0.0f, 0, 0.0f);
    unsigned int c;
    const char* where = Where(1, &c);
    Fit(pic.x + pic.w + 20.0f, r.y + 14.0f, 32.0f, 340.0f, PcUiAlpha(kPcUiWhite, a), p.name, kPcUiBold);
    PcUiText(pic.x + pic.w + 20.0f, r.y + 52.0f, 24.0f, PcUiAlpha(c, a), where, 0);
    char money[24];
    Money(p, money, sizeof money);
    PcUiText(r.x + r.w - 20.0f, r.y + 30.0f, 28.0f, PcUiAlpha(kPcUiLime, a), money, kPcUiAlignRight | kPcUiBold);
}

/** Layout C: a chip at the top right. */
void PanelChip(float a)
{
    const PcLodgeSide& p = PcLodgeNow().side[1];
    const PcUiRect safe = PcUiSafe();
    const float w = 400.0f, h = 84.0f;
    const PcUiRect r = {safe.x + safe.w - w, 56.0f, w, h}, pic = {r.x + 8.0f, r.y, 120.0f, h}, edge = {r.x, r.y, 8.0f, h};
    PcUiPanel(r, a);
    PcHubUiPortrait(pic, p.character, !PcLodgeNow().here, a);
    PcUiBox(edge, PcUiAlpha(Team(1), a), PcUiAlpha(Team(1), a), false, 0.0f, 0, 0.0f);
    unsigned int c;
    const char* where = Where(1, &c);
    Fit(pic.x + pic.w + 16.0f, r.y + 10.0f, 30.0f, w - 160.0f, PcUiAlpha(kPcUiWhite, a), p.name, kPcUiBold);
    PcUiText(pic.x + pic.w + 16.0f, r.y + 46.0f, 24.0f, PcUiAlpha(c, a), where, 0);
}

/** The page's riders, layouts A and C: the cards over one table, the two mirrored about the attributes' names. */
void DuoMirrored(const PcUiRect& r, float a)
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
    const float bw = 0.5f * (r.w - nameW) - 68.0f, rowH = 34.0f;
    for (int k = 0; k < 7; k++) {
        const float cy = top + 14.0f + (k + 0.5f) * rowH;
        PcUiText(mid, cy - 13.0f, 23.0f, PcUiAlpha(kPcUiSoft, a), kNames[k], kPcUiAlignCentre);
        for (int i = 0; i < 2; i++) {
            const PcUiRect bar = {i ? mid + 0.5f * nameW : mid - 0.5f * nameW - bw, cy - 8.0f, bw, 16.0f};
            Bar(bar, i, k, !i, a);
            char n[8];
            snprintf(n, sizeof n, "%d", Level(v.side[i].now, k));
            if (v.side[i].haveNow)
                PcUiText(i ? bar.x + bw + 12.0f : bar.x - 12.0f, cy - 14.0f, 24.0f, PcUiAlpha(kPcUiWhite, a), n,
                         (i ? kPcUiAlignLeft : kPcUiAlignRight) | kPcUiBold);
        }
    }
    const float ny = top + 14.0f + 7.0f * rowH + 12.0f;
    const int lines = (int)((r.y + r.h - ny - 40.0f) / 28.0f);
    for (int i = 0; i < 2; i++)
        News(r.x + 20.0f + i * (hw + gap), ny, hw - 40.0f, i, lines < 1 ? 1 : lines, a);
}

/** Layout B: a column each, everything of a rider in it. */
void DuoColumns(const PcUiRect& r, float a)
{
    const PcLodgeView& v = PcLodgeNow();
    const float gap = 16.0f, hw = 0.5f * (r.w - gap);
    for (int i = 0; i < 2; i++) {
        const PcLodgeSide& p = v.side[i];
        const PcUiRect col = {r.x + i * (hw + gap), r.y, hw, r.h}, pic = {col.x + 16.0f, col.y + 20.0f, 200.0f, 100.0f};
        const PcUiRect edge = {col.x, col.y, col.w, 5.0f};
        PcUiPanel(col, a);
        PcUiBox(edge, PcUiAlpha(Team(i), a), PcUiAlpha(Team(i), a), false, 0.0f, 0, 0.0f);
        PcHubUiPortrait(pic, p.character, false, a);
        unsigned int c;
        const char* where = Where(i, &c);
        const float tx = pic.x + pic.w + 16.0f, tw = col.x + col.w - 16.0f - tx;
        Fit(tx, pic.y, 30.0f, tw, PcUiAlpha(kPcUiWhite, a), p.name, kPcUiBold);
        Fit(tx, pic.y + 36.0f, 22.0f, tw, PcUiAlpha(c, a), where, 0);
        char money[24];
        Money(p, money, sizeof money);
        PcUiText(tx, pic.y + 66.0f, 28.0f, PcUiAlpha(kPcUiLime, a), money, kPcUiBold);
        const PcUiRect rows = {col.x + 20.0f, pic.y + pic.h + 24.0f, col.w - 40.0f, 330.0f};
        Rows(rows, i, 23.0f, a);
        News(col.x + 20.0f, rows.y + rows.h + 20.0f, col.w - 40.0f, i, 6, a);
    }
}

/** The page of both riders, with Ready. */
struct cPCLodgeDuo : public cFEState {
    cPCLodgeDuo(cUIEngine* engine) : cFEState(engine), mLeaving(false), mFrames(0), mLeaveFrame(0), mAsk(false)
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
            if (Layout() == 1)
                DuoColumns(both, in);
            else
                DuoMirrored(both, in);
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
        PcUiItemState st = PcHubUiButton("ready", b, !together ? "Ride on" : ready ? "Not ready" : "Ready",
                                         kPcUiDefault | (busy ? kPcUiDisabled : 0), "", !ready, in);
        if (st.activated)
            want(ready ? kPcLodgeShop : kPcLodgeReady, 0, ready ? "not ready" : "ready");
        b.y += 88.0f;
        if (together && (!v.here || (ready && v.readyS >= kAloneAfterS))) {
            st = PcHubUiButton("alone", b, "Ride on alone", busy ? kPcUiDisabled : 0, "", false, in);
            if (st.activated)
                want(kPcLodgeAlone, 0, "ride on alone");
            b.y += 88.0f;
        }
        const int still = ready || busy ? kPcUiDisabled : 0;
        st = PcHubUiButton("shop", b, "Shop", busy ? kPcUiDisabled : 0, "", false, in);
        const bool shop = st.activated;
        b.y += 88.0f;
        // who rides on: the account's career, that rider's own attributes and gear (round K18)
        const int ch = v.side[0].character;
        st = PcUiItem("rider", b, kPcUiFlip | still, "");
        PcUiBox(b, PcUiAlpha(0x40000000u, in), PcUiAlpha(0x40000000u, in), false, -12.0f, 0, 0.0f);
        PcUiFocusBox(b, st.focus * in, st.shine, still != 0);
        char line[64];
        snprintf(line, sizeof line, "<   %s   >", PcHubCharacterName(ch));
        PcUiText(b.x + 0.5f * b.w, b.y + 19.0f, 30.0f, PcUiAlpha(still ? kPcUiMuted : kPcUiWhite, in), line,
                 kPcUiAlignCentre);
        if (st.flip && !still)
            want(kPcLodgeRider, (ch + st.flip + kPcHubCharacters) % kPcHubCharacters, "another rider");
        b.y += 88.0f;
        st = PcHubUiButton("end", b, "Leave session", busy ? kPcUiDisabled : 0, "", false, in);
        if (st.activated)
            mAsk = true;
        b.y += 100.0f;
        // what it waits for
        if (v.note[0]) {
            PcUiTextWrap(x, b.y, bw, 24.0f, PcUiAlpha(kPcUiAmber, in), v.note, 0);
        } else if (v.saving || (busy && !mLeaving)) {
            PcUiSpinner(x + 18.0f, b.y + 16.0f, 16.0f);
            PcUiText(x + 48.0f, b.y, 26.0f, PcUiAlpha(kPcUiMuted, in), "Saving", 0);
        } else if (ready && together) {
            snprintf(line, sizeof line, "Waiting for %s", v.side[1].name);
            Fit(x, b.y, 28.0f, bw, PcUiAlpha(kPcUiAmber, in), line, 0);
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
    bool mAsk;                  ///< Leave session asked: its dialog
};

} // namespace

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
        Layout() == 0 ? PanelCard(a) : Layout() == 1 ? PanelStrip(a) : PanelChip(a);
    }
    if (v.note[0]) {
        const PcUiRect safe = PcUiSafe();
        PcUiTextWrap(safe.x, 960.0f, 0.6f * safe.w, 26.0f, kPcUiAmber, v.note, kPcUiShadow);
    }
    PcCoopLoadOver();
    PcUiEnd();
}

cUIState* PcLodgeNewPage(cUIEngine* engine)
{
    return new ("cPCLodgeDuo", 0, 0) cPCLodgeDuo(engine);
}
