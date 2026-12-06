// pc/hub/hubplay.cpp: the online hub on pc/ui: its frame and the Play tab (round UX2; notes/online/UX1.md sections
// 2.2 and 5). Host build only.
//
// One thin front-end state (cPCHubPlay) on the game's state stack, as H1's pages: the FE keeps its backdrop, the
// transitions and the sounds; the state's own screen (Custom Rules, "11my_rules", loaded for the FE's focus and
// transition plumbing) is never drawn: onRender2D builds the pc/ui frame instead (the game's 2D for this state is
// suppressed by the override, no game hook). What it shows, after the prototype:
//   - the frame: the orange "Online" title plate, the tabs Play / Riders / Profile on L1 / R1 (clickable), the ping
//     and name chips at the top right, the prompt bar;
//   - Play: Quick Match (one press: Cross on it, or Square anywhere on the tab, starts the search with the saved
//     options; the tile turns into the running search: the time, the riders found as pips, the AI fill countdown;
//     again cancels), Match options (Circle: a sheet from the right: mode, track pool, region; applied and saved at
//     once, Back closes it), Create lobby and Join lobby (H1's lobby pages until UX4; the code through the game's
//     keyboard until UX3's code sheet), the Online now panel (the service's counts and news), the service's error
//     as a banner with Try again;
//   - Riders and Profile: placeholders until UX3 (Riders opens H1's Riders list); the search stays docked at the
//     top right while browsing them (click: back to Play);
//   - Back (Triangle / Y / Esc): closes the sheet, else Play from the other tabs, else the main menu (a search is
//     cancelled; UX3's dialog will ask first).
// Match found hands over to H1's Match Found page (UX4 replaces it).
#include <stdio.h>
#include <string.h>
#define HOST 1
#include "hubpage.h"
#include "fe/fecustom.h"
#include "fe/festate.h"
#include "fe/festatetransition.h"
#include "fe/keyboardpopup.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uithing.h"
#include "util/list.h"
#include "../ui/ui.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/settings.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
int cListNode_isSentinel(cListNode*) __asm__("cListNode_isSentinel__FP9cListNode");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
int cUIScreen_getFrameByLabel(cUIScreen* self, int hash) __asm__("cUIScreen_getFrameByLabel__FP9cUIScreeni");
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

namespace {

/** The page's id: the PS2's online menu (cFECustom::getPrevState(9) builds the main menu offline), as H1's hub. */
const int kPageId = 9;
const char* const kTabs[] = {"Play", "Riders", "Profile"};
enum { kTabPlay, kTabRiders, kTabProfile, kTabCount };
const char* const kPools[] = {"Any track", "SSX 3 only", "Track Packs"};
const char* const kPoolHelp[] = {"Any track all six riders have, SSX 3's and the Track Packs'.",
                                 "SSX 3's own tracks only.", "Track Packs tracks only (everyone needs the pack)."};

/** m:ss of @p ms. */
void Clock(char* buf, int size, int ms)
{
    int s = ms < 0 ? 0 : ms / 1000;
    snprintf(buf, size, "%d:%02d", s / 60, s % 60);
}

/** Leaves for @p next as the FE's own accept does (the wipe, "TransitionOut", the push). */
void Go(cUIState* from, cUIState* next)
{
    cFEStateTransition* c = static_cast<cFECustom*>(from->mpEngine->mpCustom)->mpTransitionState;
    if (c)
        c->handleEvent(1, 0);
    if (from->mpScreen) {
        int frame = cUIScreen_getFrameByLabel(from->mpScreen, GetHashValue32("TransitionOut"));
        if (frame != 0xFFFF)
            cUIScreen_playFrame(from->mpScreen, (unsigned short)frame, 1);
    }
    from->mpEngine->mStateStack.push(next);
}

/** The online hub on pc/ui (see the file comment). */
struct cPCHubPlay : public cFEState {
    cPCHubPlay(cUIEngine* engine, int focus)
        : cFEState(engine), mTab(focus == 3 ? kTabRiders : kTabPlay), mSheet(false), mLeaving(false),
          mLeaveFrame(0), mFrames(0), mCreateReq(0), mJoinReq(0), mStatusReq(0), mKeyboard(0)
    {
        mHashName = kPageId;
        mNote[0] = 0;
    }

    virtual void onCreateScreen()
    {
        mpScreen = (cUIScreen*)cUIEngine_addScreenByHashName(mpEngine, this, GetHashValue32("11my_rules"), 0);
        if (mpScreen)
            cUIScreen_playFrame(mpScreen, 0, 0);
        PcUiReset();
        PcHubFlush();
        const PcHubStatus& s = PcHubGetStatus();
        if (!s.known || s.error)
            mStatusReq = PcHubRequestStatus();
        if (!PcHubGetMe().known)
            PcHubRequestMe();
        HostLog("hub", "ui: the hub opens (pc/ui, tab %s)", kTabs[mTab]);
    }

    virtual void onUpdate()
    {
        cFEState::onUpdate();                       // the game's input reaches onInputBegin
        mFrames++;
        if (mLeaving)
            return;
        PcHubUpdate();
        PcHubEvent ev;
        while (!mLeaving && PcHubPoll(&ev))
            onHubEvent(ev);
    }

    /** The game's input as pc/ui's actions (the FE's own mapping: Cross next, Triangle previous ...). */
    virtual bool onInputBegin(cUIInput* input)
    {
        if (!input || mLeaving)
            return true;
        if (input->isNext())
            PcUiPushAction(kPcUiConfirm);
        if (input->isPrevious())
            PcUiPushAction(kPcUiBack);
        if (input->isOption())
            PcUiPushAction(kPcUiAlt);
        if (input->isMisc())
            PcUiPushAction(kPcUiOption);
        if (input->isLShift1())
            PcUiPushAction(kPcUiTabPrev);
        if (input->isRShift1())
            PcUiPushAction(kPcUiTabNext);
        if (input->isUp())
            PcUiPushAction(kPcUiUp);
        if (input->isDown())
            PcUiPushAction(kPcUiDown);
        if (input->isLeft())
            PcUiPushAction(kPcUiLeft);
        if (input->isRight())
            PcUiPushAction(kPcUiRight);
        return true;                                // the screen's widgets never see it
    }

    /** The game's keyboard (the lobby code until UX3's code sheet) reports here. */
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event)
    {
        if (event == cUIState::kONKEYBOARDEND || event == cUIState::kONKEYBOARDCANCEL) {
            bool ok = mKeyboard && event == cUIState::kONKEYBOARDEND && mKeyboard->mbAcceptText;
            char text[sizeof mKeyboard->mszEditString + 1];
            text[0] = 0;
            if (ok)
                snprintf(text, sizeof text, "%s", mKeyboard->mszEditString);
            mKeyboard = 0;
            if (ok)
                join(text);
            return;
        }
        cFEState::onWidgetEvent(widget, event);
    }

    /**
     * The screen's backdrop only (the sky "bg" and the ice-mountain art, as the FE's menus show them, with the host's
     * wide-picture rules), none of its widgets; then the pc/ui frame over it.
     */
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

    void go(cUIState* next)
    {
        if (!next || mLeaving)
            return;
        mLeaving = true;
        mLeaveFrame = mFrames;
        PcUiCostReport("the hub leaves");
        Go(this, next);
    }

    void leave()
    {
        if (PcHubGetQueue().state == kPcHubQueueSearching)
            PcHubQueueCancel();
        HostLog("hub", "ui: back to the main menu");
        go(mpEngine->mpCustom->getPrevState(this, 0));
    }

    void join(const char* text)
    {
        char code[kPcHubCodeLen + 1];
        int n = 0;
        for (int i = 0; text[i] && n < kPcHubCodeLen; i++)
            if (text[i] != ' ' && text[i] != '-')
                code[n++] = text[i] >= 'a' && text[i] <= 'z' ? (char)(text[i] - 32) : text[i];
        code[n] = 0;
        if (n != kPcHubCodeLen) {
            snprintf(mNote, sizeof mNote, "A lobby code has 6 letters and digits.");
            return;
        }
        mJoinReq = PcHubLobbyJoin(code);
        HostLog("hub", "ui: join lobby %s: request %d", code, mJoinReq);
    }

    void openKeyboard()
    {
        if (mKeyboard)
            return;
        cKeyboardPopup* kb = new ("cKeyboardPopup", 0x100, 0) cKeyboardPopup(mpEngine, this, 0, mCtrlBits);
        kb->setInputText("");
        kb->setStatic2("Lobby code");
        kb->setMaxCharacters(kPcHubCodeLen);
        mKeyboard = kb;
        mpEngine->mStateStack.pushPopup(kb);
    }

    void onHubEvent(const PcHubEvent& ev)
    {
        if (ev.type == kPcHubMatchFound) {
            HostLog("hub", "ui: match found: H1's Match Found page");
            go(PcHubNewMatchFound(mpEngine));
            return;
        }
        if (ev.type != kPcHubReply)
            return;
        if (ev.request == mStatusReq) {
            mStatusReq = 0;
        } else if (ev.request == mCreateReq || ev.request == mJoinReq) {
            bool joining = ev.request == mJoinReq;
            mCreateReq = mJoinReq = 0;
            if (ev.error == kPcHubOk)
                go(PcHubNewLobby(mpEngine, 0));
            else
                snprintf(mNote, sizeof mNote, "%s", joining && ev.error == kPcHubLobbyNotFound
                                                        ? "No lobby has that code." : ev.text);
        } else if (ev.kind == kPcHubReqQueue && ev.error) {
            snprintf(mNote, sizeof mNote, "%s", ev.text);
        }
    }

    void startOrCancel()
    {
        if (PcHubGetQueue().state == kPcHubQueueSearching) {
            PcHubQueueCancel();
            HostLog("hub", "ui: quick match cancelled");
        } else {
            PcHubQueueStart(PcHubGetQueueChoices());
            mNote[0] = 0;
            HostLog("hub", "ui: quick match: searching (%s)", kPools[PcHubGetQueueChoices().pool % 3]);
        }
    }

    /** The frame around every tab: the title plate, the tabs, the chips. */
    void chrome(const PcUiRect& safe, float in)
    {
        const float top = 54.0f, h = 96.0f, slide = (1.0f - in) * -120.0f;
        float tw = PcUiTextWidth(54.0f, "Online");
        float plateR = safe.x + tw + 74.0f + slide;
        PcUiRect plate = {slide - 40.0f, top, plateR - 50.0f + 40.0f - slide, h};
        PcUiShadow(plate, 0x40000000u, 0.0f, 14.0f);
        PcUiBox(plate, 0xFF3886FFu, 0xFF0F53E9u, true, 0.0f, 0, 0.0f);
        PcUiRect tip = {plateR - 125.0f, top, 100.0f, h};       // the slanted end: 50 units in at the bottom
        PcUiSlantBox(tip, 0xFF3886FFu, 0xFF0F53E9u, 50.0f / h);
        PcUiText(safe.x + slide, top + 0.5f * h - 0.5f * 54.0f + 2.0f, 54.0f, kPcUiWhite, "Online", kPcUiShadow);
        float x = plateR + 30.0f, cy = top + 0.5f * h;
        x += PcUiGlyph(x, cy, 40.0f, kPcUiTabPrev, in) + 16.0f;
        for (int i = 0; i < kTabCount; i++) {
            float w = PcUiTextWidth(34.0f, kTabs[i]);
            PcUiRect hit = {x - 6.0f, cy - 30.0f, w + 12.0f, 60.0f};
            if (PcUiClicked(hit) && i != mTab)
                setTab(i);
            unsigned int c = i == mTab ? kPcUiWhite : PcUiAlpha(0xFFFDF8EEu, 0.72f);
            PcUiText(x, cy - 0.5f * 34.0f - 2.0f, 34.0f, PcUiAlpha(c, in), kTabs[i], kPcUiBold | kPcUiShadow);
            if (i == mTab) {
                PcUiRect line = {x, cy + 22.0f, w, 5.0f};
                PcUiBox(line, kPcUiOrange, kPcUiOrange, false, 0.0f, 0, 0.0f);
            }
            x += w + 26.0f;
        }
        x += PcUiGlyph(x - 10.0f, cy, 40.0f, kPcUiTabNext, in);
        // the chips at the top right: the region and ping, and you (not at 4:3, as the prototype)
        const PcHubStatus& s = PcHubGetStatus();
        const PcHubMe& me = PcHubGetMe();
        float right = safe.x + safe.w;
        char ping[48];
        if (s.known && !s.error)
            snprintf(ping, sizeof ping, "%s, %d ms", s.region[0] ? s.region : "Auto", s.pingMs);
        else
            snprintf(ping, sizeof ping, "%s", s.known ? "Offline" : "Connecting");
        if (PcUiWidth() > 1500.0f && me.known) {
            float nw = PcUiTextWidth(23.0f, me.name) + 40.0f + 40.0f + 16.0f;
            PcUiRect chip = {right - nw, 64.0f, nw, 52.0f};
            PcUiPanel(chip, in);
            PcUiHexagon(chip.x + 20.0f + 14.0f, chip.y + 26.0f, 15.0f, 0xFF7A4A12u, 0xFFF5D678u, 2.5f);
            PcUiText(chip.x + 20.0f + 28.0f + 12.0f, chip.y + 26.0f - 13.0f, 23.0f, kPcUiWhite, me.name, kPcUiBold);
            right = chip.x - 12.0f;
        }
        float pw = PcUiTextWidth(23.0f, ping) + 40.0f + 22.0f + 12.0f;
        PcUiRect chip = {right - pw, 64.0f, pw, 52.0f};
        PcUiPanel(chip, in);
        int bars = !s.known || s.error ? 0 : s.pingMs < 60 ? 4 : s.pingMs < 120 ? 3 : 2;
        for (int b = 0; b < 4; b++) {
            float bh = 6.0f + 4.0f * b;
            PcUiRect bar = {chip.x + 20.0f + b * 6.0f, chip.y + 36.0f - bh, 4.0f, bh};
            unsigned int c = b < bars ? kPcUiLime : 0x50FFFFFFu;
            PcUiBox(bar, c, c, false, 0.0f, 0, 0.0f);
        }
        PcUiText(chip.x + 20.0f + 22.0f + 12.0f, chip.y + 26.0f - 13.0f, 23.0f, kPcUiWhite, ping, kPcUiBold);
    }

    void setTab(int tab)
    {
        if (tab == mTab)
            return;
        mTab = (tab + kTabCount) % kTabCount;
        mSheet = false;
        sound(cUISoundInterface::kMenuNavHorizontal);
        HostLog("hub", "ui: tab %s", kTabs[mTab]);
    }

    /** A tile: a small caption, a title, a line; focusable. @return its height */
    float tile(const char* id, float x, float y, float w, const char* small, const char* title, float titleSize,
               const char* body, int flags, const char* help, PcUiItemState* out, float in, bool pips = false)
    {
        const float padX = 30.0f;
        float h = 22.0f + (small ? 28.0f : 0.0f) + titleSize * 1.1f + 6.0f + 24.0f * 1.3f + 24.0f;
        PcUiRect r = {x, y, w, h};
        PcUiItemState st = PcUiItem(id, r, flags, help);
        bool dis = (flags & kPcUiDisabled) != 0;
        float a = in * (dis ? 0.45f : 1.0f);
        PcUiRect shown = {x + 6.0f * st.focus, y, w, h};
        PcUiPanel(shown, a);
        PcUiFocusBox(shown, st.focus * in, st.shine, dis);
        float ty = y + 22.0f;
        unsigned int smallC = PcUiMix(kPcUiSmall, 0xFFEAF3FFu, st.focus);
        if (small) {
            PcUiText(shown.x + padX, ty, 20.0f, PcUiAlpha(smallC, a), small, kPcUiBold);
            ty += 28.0f;
        }
        PcUiText(shown.x + padX, ty, titleSize, PcUiAlpha(kPcUiWhite, a), title, 0);
        ty += titleSize * 1.1f + 6.0f;
        unsigned int bodyC = PcUiMix(kPcUiSoft, 0xFFEAF3FFu, st.focus);
        float bx = shown.x + padX;
        if (pips) {                                 // the search's riders: six slanted pips
            const PcHubQueue& q = PcHubGetQueue();
            for (int i = 0; i < kPcHubSlots; i++) {
                PcUiRect pip = {bx + i * 24.0f, ty + 6.0f, 18.0f, 18.0f};
                unsigned int c = i < q.found ? kPcUiLime : 0x38FFFFFFu;
                PcUiSlantBox(pip, PcUiAlpha(c, a), PcUiAlpha(c, a), 0.25f);
            }
            bx += kPcHubSlots * 24.0f + 8.0f;
        }
        if (body)
            PcUiText(bx, ty, 24.0f, PcUiAlpha(bodyC, a), body, 0);
        if (out)
            *out = st;
        return h;
    }

    /** The Play tab. */
    void play(const PcUiRect& safe, float in)
    {
        const PcHubStatus& s = PcHubGetStatus();
        const PcHubQueue& q = PcHubGetQueue();
        const PcHubQueueRequest& choice = PcHubGetQueueChoices();
        bool searching = q.state == kPcHubQueueSearching || q.state == kPcHubQueueFound;
        bool down = s.known && s.error != kPcHubOk;
        float x = safe.x + (1.0f - in) * -60.0f, y = 186.0f, w = 600.0f;
        char small[64], body[128], clock[16], fill[16];
        PcUiItemState st;
        if (down) {                                 // the service's trouble as a banner
            PcUiRect ban = {x, y, w, 120.0f};
            PcUiPanel(ban, in);
            PcUiBox(ban, 0, 0, false, -20.0f, PcUiAlpha(kPcUiAmber, in), 3.0f);
            PcUiText(ban.x + 26.0f, ban.y + 18.0f, 26.0f, PcUiAlpha(kPcUiAmber, in), PcHubErrorText(s.error),
                     kPcUiBold);
            PcUiTextWrap(ban.x + 26.0f, ban.y + 54.0f, w - 52.0f, 22.0f, PcUiAlpha(kPcUiInk, in),
                         s.message[0] ? s.message : "Quick Match and lobbies are paused.", 0);
            y += 134.0f;
            if (s.error == kPcHubUnreachable) {
                PcUiRect r = {x, y, 240.0f, 52.0f};
                st = PcUiItem("retry", r, kPcUiDefault, "Ask the service again.");
                PcUiRect shown = {r.x + 6.0f * st.focus, r.y, r.w, r.h};
                PcUiPanel(shown, in);
                PcUiFocusBox(shown, st.focus * in, st.shine, false);
                PcUiText(shown.x + 22.0f, shown.y + 12.0f, 23.0f, kPcUiWhite, "Try again", kPcUiBold);
                if (st.activated && !mStatusReq) {
                    mStatusReq = PcHubRequestStatus();
                    sound(cUISoundInterface::kMenuSelect);
                }
                y += 66.0f;
            }
        }
        // Quick Match: the hero tile
        int qmFlags = kPcUiDefault | (down ? kPcUiDisabled : 0);
        const char* qmHelp = down ? "Not available right now."
                             : searching ? "Select cancels the search. You can keep browsing while it runs."
                                         : "Find five riders. AI riders fill the empty spots after a minute.";
        if (searching) {
            Clock(clock, sizeof clock, q.elapsedMs);
            snprintf(small, sizeof small, "      Searching %s", clock);
            if (q.state == kPcHubQueueFound)
                snprintf(body, sizeof body, "%d of %d found. Starting...", q.found, q.needed);
            else if (q.aiFillInMs >= 0) {
                Clock(fill, sizeof fill, q.aiFillInMs);
                snprintf(body, sizeof body, "%d of %d found. AI fills in %s", q.found, q.needed, fill);
            } else
                snprintf(body, sizeof body, "%d of %d found.", q.found, q.needed);
        } else {
            snprintf(small, sizeof small, "Race  -  6 riders  -  maxed stats");
            snprintf(body, sizeof body, "%s  -  Auto region", kPools[choice.pool % 3]);
        }
        float h = tile("qm", x, y, w, small, "Quick Match", 56.0f, body, qmFlags, qmHelp, &st, in, searching);
        if (searching)
            PcUiSpinner(x + 6.0f * st.focus + 30.0f + 11.0f, y + 22.0f + 12.0f, 11.0f);
        if (st.activated) {
            sound(cUISoundInterface::kMenuSelect);
            startOrCancel();
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        y += h + 14.0f;
        // Match options: a small button that opens the sheet
        {
            float bw = PcUiTextWidth(23.0f, "Match options") + 44.0f + 30.0f;
            PcUiRect r = {x, y, bw, 52.0f};
            PcUiItemState b = PcUiItem("mo", r, down ? kPcUiDisabled : 0,
                                       "Mode, track pool and region for Quick Match.");
            float a = in * (down ? 0.45f : 1.0f);
            PcUiRect shown = {r.x + 6.0f * b.focus, r.y, r.w, r.h};
            PcUiPanel(shown, a);
            PcUiFocusBox(shown, b.focus * in, b.shine, down);
            PcUiCircle(shown.x + 22.0f + 10.0f, shown.y + 26.0f, 10.0f, 0, PcUiAlpha(kPcUiWhite, a), 3.0f);
            PcUiCircle(shown.x + 22.0f + 10.0f, shown.y + 26.0f, 3.5f, PcUiAlpha(kPcUiWhite, a), 0, 0.0f);
            PcUiText(shown.x + 22.0f + 30.0f, shown.y + 13.0f, 23.0f, PcUiAlpha(kPcUiWhite, a), "Match options",
                     kPcUiBold);
            if (b.activated)
                openSheet();
            y += 52.0f + 14.0f;
        }
        bool busy = down || searching;
        const char* why = down ? "Not available right now." : "Cancel the search first.";
        h = tile("cl", x, y, w, 0, "Create lobby", 40.0f, "Private, with a code to share", busy ? kPcUiDisabled : 0,
                 busy ? why : "Host a private lobby and pick the tracks.", &st, in);
        if (st.activated && !mCreateReq) {
            sound(cUISoundInterface::kMenuSelect);
            mCreateReq = PcHubLobbyCreate(PcHubGetLobbyChoices());
            HostLog("hub", "ui: create lobby: request %d", mCreateReq);
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        y += h + 14.0f;
        h = tile("jl", x, y, w, 0, "Join lobby", 40.0f, "Enter a friend's code", busy ? kPcUiDisabled : 0,
                 busy ? why : "Join with a 6-character code.", &st, in);
        if (st.activated) {
            sound(cUISoundInterface::kMenuSelect);
            openKeyboard();
        }
        if (st.refused)
            sound(cUISoundInterface::kMenuError);
        y += h + 14.0f;
        if (mNote[0])
            PcUiTextWrap(x, y, w, 23.0f, kPcUiAmber, mNote, kPcUiShadow);
        // Online now
        float sx = safe.x + safe.w - 400.0f + (1.0f - in) * 60.0f;
        float sideIn = mSheet ? in * (1.0f - PcUiAppear("sheet-over", 150.0f)) : in;
        char line[64];
        PcUiRect side = {sx, 140.0f, 400.0f, 0.0f};
        float ty = side.y + 20.0f;
        const char* news = s.known ? (s.message[0] ? s.message : "Track Packs tracks are in the Quick Match pool "
                                                                  "when all six riders have them.") : "Connecting...";
        if (s.known && !s.error)
            snprintf(line, sizeof line, "%d riders  -  %d races", s.ridersOnline, s.racesRunning);
        else
            line[0] = 0;
        float newsH = PcUiTextHeight(400.0f - 52.0f, 22.0f, news);
        side.h = 20.0f + 30.0f + (line[0] ? 30.0f : 0.0f) + 8.0f + newsH + 20.0f;
        in = sideIn;                                // the panel fades under the options sheet
        PcUiPanel(side, in);
        PcUiText(sx + 26.0f, ty, 24.0f, PcUiAlpha(kPcUiWhite, in), "Online now", 0);
        ty += 30.0f;
        if (line[0]) {
            PcUiText(sx + 26.0f, ty, 22.0f, PcUiAlpha(kPcUiInk, in), line, 0);
            ty += 30.0f;
        }
        PcUiTextWrap(sx + 26.0f, ty + 8.0f, 400.0f - 52.0f, 22.0f, PcUiAlpha(kPcUiMuted, in), news, 0);
        if (!down && PcUiTake(kPcUiAlt)) {          // Square anywhere on the tab: Quick Match (or its cancel)
            sound(cUISoundInterface::kMenuSelect);
            startOrCancel();
        }
        if (!down && PcUiTake(kPcUiOption))
            openSheet();
    }

    void openSheet()
    {
        if (mSheet)
            return;
        mSheet = true;
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: match options");
    }

    /** The Match options sheet (a layer over the screen, from the right). */
    void sheet(const PcUiRect& safe)
    {
        float in = PcUiAppear("sheet", 220.0f);
        float ease = 1.0f - (1.0f - in) * (1.0f - in) * (1.0f - in);
        float w = 660.0f, x = safe.x + safe.w - w + (1.0f - ease) * (w + 80.0f);
        PcUiRect r = {x, 150.0f, w, (float)1080 - 128.0f - 150.0f};
        PcUiPushLayer("sheet");
        PcUiShadow(r, 0x60000000u, 0.0f, 30.0f);
        PcUiBox(r, 0xF8604610u, 0xFA30200Eu, true, -20.0f, 0x52F5D678u, 2.0f);
        PcUiText(x + 34.0f, r.y + 30.0f, 40.0f, kPcUiWhite, "Match options", 0);
        PcUiTextWrap(x + 34.0f, r.y + 82.0f, w - 68.0f, 23.0f, kPcUiMuted,
                     "For Quick Match. Changes apply to your next search.", 0);
        PcHubQueueRequest q = PcHubGetQueueChoices();
        const char* labels[3] = {"Mode", "Track pool", "Region"};
        const char* values[3] = {"Race", kPools[q.pool % 3], "Auto"};
        const char* helps[3] = {"Race first; more modes later.", kPoolHelp[q.pool % 3], "Auto picks the lowest ping."};
        const char* ids[3] = {"om", "op", "or"};
        float y = r.y + 140.0f;
        for (int i = 0; i < 3; i++) {
            PcUiRect row = {x + 34.0f, y, w - 68.0f, 70.0f};
            PcUiItemState st = PcUiItem(ids[i], row, kPcUiFlip | (i == 0 ? kPcUiDefault : 0), helps[i]);
            PcUiRect shown = {row.x + 6.0f * st.focus, row.y, row.w, row.h};
            PcUiBox(shown, 0x10FFFFFFu, 0x10FFFFFFu, false, -20.0f, 0, 0.0f);
            PcUiFocusBox(shown, st.focus, st.shine, false);
            PcUiText(shown.x + 22.0f, shown.y + 22.0f, 26.0f, kPcUiInk, labels[i], kPcUiBold);
            float vx = shown.x + shown.w - 22.0f;
            PcUiText(vx, shown.y + 22.0f, 26.0f, 0xCCFFFFFFu, ">", kPcUiAlignRight);
            vx -= 24.0f;
            float vw = PcUiText(vx, shown.y + 22.0f, 26.0f, kPcUiWhite, values[i], kPcUiAlignRight | kPcUiBold);
            PcUiText(vx - vw - 10.0f, shown.y + 22.0f, 26.0f, 0xCCFFFFFFu, "<", kPcUiAlignRight);
            int flip = st.flip ? st.flip : st.activated ? 1 : 0;
            if (flip && i == 1) {
                q.pool = (q.pool + 3 + flip) % 3;
                PcHubSetQueueChoices(q);
                sound(cUISoundInterface::kMenuNavHorizontal);
                HostLog("hub", "ui: track pool %s", kPools[q.pool]);
            } else if (flip) {
                sound(cUISoundInterface::kMenuError);   // one mode and one region for now
            }
            y += 78.0f;
        }
        PcUiRect done = {x + 34.0f, y + 16.0f, w - 68.0f, 64.0f};
        PcUiItemState st = PcUiItem("od", done, 0, "Close the options.");
        PcUiRect shown = {done.x + 6.0f * st.focus, done.y, done.w, done.h};
        PcUiBox(shown, 0x10FFFFFFu, 0x10FFFFFFu, false, -20.0f, kPcUiOrange, 3.0f);
        PcUiFocusBox(shown, st.focus, st.shine, false);
        PcUiText(shown.x + 22.0f, shown.y + 18.0f, 28.0f, kPcUiWhite, "Done", kPcUiBold);
        if (st.activated || PcUiTake(kPcUiBack) || PcUiTake(kPcUiOption)) {
            mSheet = false;
            sound(st.activated ? cUISoundInterface::kMenuSelect : cUISoundInterface::kMenuCancel);
        }
        PcUiPopLayer();
    }

    /** A placeholder tab (Riders, Profile) until UX3. */
    void later(const PcUiRect& safe, float in)
    {
        float x = safe.x, y = 186.0f, w = 600.0f;
        PcUiRect r = {x, y, w, 0.0f};
        if (mTab == kTabRiders) {
            const PcHubRiders& rd = PcHubGetRiders();
            r.h = 30.0f + 40.0f + 6.0f * 36.0f + 20.0f;
            PcUiPanel(r, in);
            PcUiText(x + 34.0f, y + 26.0f, 30.0f, kPcUiWhite, "Your six riders", 0);
            for (int i = 0; i < kPcHubSlots; i++) {
                char line[48];
                snprintf(line, sizeof line, "%d   %s", i + 1, PcHubCharacterName(rd.rank[i].character));
                PcUiText(x + 34.0f, y + 76.0f + i * 36.0f, 24.0f, kPcUiInk, line, 0);
            }
            PcUiRect b = {x, y + r.h + 14.0f, w, 64.0f};
            PcUiItemState st = PcUiItem("rl", b, kPcUiDefault, "The ranked list, its riders and their looks.");
            PcUiRect shown = {b.x + 6.0f * st.focus, b.y, b.w, b.h};
            PcUiPanel(shown, in);
            PcUiFocusBox(shown, st.focus, st.shine, false);
            PcUiText(shown.x + 30.0f, shown.y + 17.0f, 28.0f, kPcUiWhite, "Change riders", 0);
            if (st.activated) {
                sound(cUISoundInterface::kMenuSelect);
                go(PcHubNewRiders(mpEngine, 0));
            }
        } else {
            const PcHubMe& me = PcHubGetMe();
            const char* labels[3] = {"Rider name", "Online level", "Region"};
            const char* values[3] = {me.known ? me.name : "-", "Later", "Auto"};
            const char* helps[3] = {"Your name on the name tags and in results.",
                                    "A slot for your level and progress icon: empty until online progression.",
                                    "Auto picks the lowest ping."};
            const char* ids[3] = {"pn", "pl", "pr"};
            r.h = 34.0f + 3.0f * 78.0f + 26.0f;
            PcUiPanel(r, in);
            float ry = y + 30.0f;
            for (int i = 0; i < 3; i++) {
                PcUiRect row = {x + 34.0f, ry, w - 68.0f, 70.0f};
                PcUiItemState st = PcUiItem(ids[i], row, i == 0 ? kPcUiDefault : 0, helps[i]);
                PcUiRect shown = {row.x + 6.0f * st.focus, row.y, row.w, row.h};
                PcUiBox(shown, 0x10FFFFFFu, 0x10FFFFFFu, false, -20.0f, 0, 0.0f);
                PcUiFocusBox(shown, st.focus, st.shine, false);
                PcUiText(shown.x + 22.0f, shown.y + 22.0f, 26.0f, kPcUiInk, labels[i], kPcUiBold);
                PcUiText(shown.x + shown.w - 22.0f, shown.y + 22.0f, 26.0f, kPcUiWhite, values[i],
                         kPcUiAlignRight | kPcUiBold);
                ry += 78.0f;
            }
        }
    }

    /** The docked search (top right) while another tab is up; a click goes back to Play. */
    void docked(const PcUiRect& safe)
    {
        const PcHubQueue& q = PcHubGetQueue();
        if (q.state != kPcHubQueueSearching)
            return;
        char text[64], clock[16];
        Clock(clock, sizeof clock, q.elapsedMs);
        snprintf(text, sizeof text, "Searching %s  -  %d of %d", clock, q.found, q.needed);
        float w = PcUiTextWidth(23.0f, text) + 44.0f + 36.0f;
        PcUiRect r = {safe.x + safe.w - w, 136.0f, w, 52.0f};
        float in = PcUiAppear("pill", 220.0f);
        r.x += (1.0f - in) * 80.0f;
        PcUiPanel(r, in);
        PcUiSpinner(r.x + 22.0f + 12.0f, r.y + 26.0f, 12.0f);
        PcUiText(r.x + 22.0f + 36.0f, r.y + 13.0f, 23.0f, kPcUiWhite, text, kPcUiBold);
        if (PcUiClicked(r))
            setTab(kTabPlay);
    }

    void build()
    {
        PcUiBegin();
        PcUiRect safe = PcUiSafe();
        float in = PcUiAppear("hub", 300.0f);
        in = 1.0f - (1.0f - in) * (1.0f - in);
        if (mLeaving) {
            float out = 1.0f - (mFrames - mLeaveFrame) / 12.0f;
            PcUiSetOpacity(out);
        }
        if (PcUiFocusMoved())
            sound(cUISoundInterface::kMenuNavVertical);
        chrome(safe, in);
        if (mTab == kTabPlay)
            play(safe, in);
        else
            later(safe, in), docked(safe);
        if (mSheet)
            sheet(safe);
        if (!mSheet && PcUiTake(kPcUiTabPrev))
            setTab(mTab - 1);
        if (!mSheet && PcUiTake(kPcUiTabNext))
            setTab(mTab + 1);
        if (!mSheet && PcUiTake(kPcUiBack)) {
            sound(cUISoundInterface::kMenuCancel);
            if (mTab != kTabPlay)
                setTab(kTabPlay);
            else
                leave();
        }
        // the prompt bar: only what works here
        const PcHubQueue& q = PcHubGetQueue();
        bool searching = q.state == kPcHubQueueSearching;
        int actions[4];
        const char* labels[4];
        int n = 0;
        actions[n] = kPcUiConfirm, labels[n++] = "Select";
        if (mSheet) {
            actions[n] = kPcUiBack, labels[n++] = "Back";
        } else if (mTab == kTabPlay) {
            actions[n] = kPcUiAlt, labels[n++] = searching ? "Cancel search" : "Quick Match";
            actions[n] = kPcUiOption, labels[n++] = "Match options";
            actions[n] = kPcUiBack, labels[n++] = "Main menu";
        } else {
            actions[n] = kPcUiBack, labels[n++] = "Play";
        }
        PcUiPromptBar(PcUiHelp(), actions, labels, n);
        PcUiEnd();
    }

    int mTab;
    bool mSheet;
    bool mLeaving;
    int mLeaveFrame;
    int mFrames;
    int mCreateReq, mJoinReq, mStatusReq;
    cKeyboardPopup* mKeyboard;
    char mNote[kPcHubTextMax];
};

} // namespace

/** 1 when the setting online_ui picks the pc/ui screens (new, the default); h1: H1's pages. */
int PcHubNewUi(void)
{
    const char* v = PlatSetting("online_ui");
    return !(v && strcmp(v, "h1") == 0);
}

cUIState* PcHubNewPlay(cUIEngine* engine, int focus)
{
    return new ("cPCHubPlay", 0, 0) cPCHubPlay(engine, focus);
}
