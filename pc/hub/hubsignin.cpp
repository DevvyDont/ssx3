// pc/hub/hubsignin.cpp: the online hub's sign-in screen on pc/ui (round H5; notes/online/HUB.md sections 2.1 and 16,
// UX1.md section 2.2's "Sign-in": one panel, three steps). Host build only.
//
// A thin front-end state as the hub's (pc/hub/hubplay.cpp): the FE's backdrop, transitions and sounds; the pc/ui frame
// drawn over it. The step follows the sign-in's state (PcHubGetAuth):
//   1. Account (signed out): Sign in with Discord, Sign in with email, Play offline (the main menu). Why the player
//      is here, when a sign-in ended (expired, revoked, the code expired or declined), shows as a toast and a line.
//   2. Confirm (a code is waiting): the code in large cells, the page's address for another device, the time left, a
//      spinner while the client polls; Open the page again; Cancel (and Back) go to step 1. The system browser opens
//      the page once when the code arrives (not in hidden runs).
//   3. Rider name (signed in, no name yet): the name typed with the pad's key grid or the PC keyboard
//      (plat/textinput), the rules, the service's availability (asked 0.5 s after the typing stops), three suggestions
//      (the service's for a taken name, else made from the #1 rider), Continue. Back asks first: the account stays
//      signed in, and the name comes next time.
// Signed in with a name: the hub (pc/hub/hubplay.cpp; round H6: H1's pages with online_ui = h1) with a toast. The hub
// and the lobby screens (H1's pages too, since H6) come here whenever the sign-in ends (PcHubNeedsSignIn).
#include <stdio.h>
#include <string.h>
#define HOST 1
#include "hubpage.h"
#include "hubui.h"
#include "fe/fecustom.h"
#include "fe/festate.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"
#include "ui/uistatestack.h"
#include "ui/uithing.h"
#include "ui/virtualkey.h"
#include "util/list.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/textinput.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
int cListNode_isSentinel(cListNode*) __asm__("cListNode_isSentinel__FP9cListNode");
extern "C" void* cUIScreen_playFrame(void* self, unsigned short frame, int flag);
extern "C" void* cUIEngine_addScreenByHashName(void* engine, void* owner, int hash, int a3);
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");

namespace {

/** The page id: the PS2's online menu, as the hub's (cFECustom::getPrevState(9) builds the main menu). */
const int kPageId = 9;
/** The name's key grid: 4 rows of 10 (the letters, - and _, the case key, Del, the digits). */
const char kNameKeys[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ-_\x01\x02" "0123456789";
const int kNameKeyCount = (int)sizeof kNameKeys - 1;
const char kKeyCase = '\x01', kKeyDel = '\x02';
enum { kAvailUnknown, kAvailChecking, kAvailFree, kAvailTaken, kAvailBad };
enum { kDlgNone, kDlgLeaveName };

/** "m:ss" of @p ms. */
void Clock(char* buf, int size, int ms)
{
    int s = ms < 0 ? 0 : (ms + 999) / 1000;
    snprintf(buf, size, "%d:%02d", s / 60, s % 60);
}

/** The sign-in screen (see the file comment). */
struct cPCHubSignIn : public cFEState {
    cPCHubSignIn(cUIEngine* engine)
        : cFEState(engine), mLeaving(false), mFrames(0), mLeaveFrame(0), mStartReq(0), mCheckReq(0), mSetReq(0),
          mAvail(kAvailUnknown), mCheckAt(0), mShift(true), mOpened(false), mUnreachable(false), mDialog(kDlgNone),
          mShownStep(-1)
    {
        mHashName = kPageId;
        mName[0] = mChecked[0] = mAvailText[0] = 0;
    }

    virtual void onCreateScreen()
    {
        mpScreen = (cUIScreen*)cUIEngine_addScreenByHashName(mpEngine, this, GetHashValue32("11my_rules"), 0);
        if (mpScreen)
            cUIScreen_playFrame(mpScreen, 0, 0);
        PcUiReset();
        PcHubFlush();
        const PcHubAuth& a = PcHubGetAuth();
        if (a.state == kPcHubAuthSignedOut && a.why == kPcHubWhyEnded)     // an expired or revoked sign-in
            PcUiToast(a.text[0] ? a.text : "You were signed out. Sign in again.", kPcUiToneBad);
        HostLog("hub", "ui: sign-in opens (step %d%s%s)", step() + 1, a.text[0] ? ": " : "", a.text);
    }

    virtual void onUpdate()
    {
        cFEState::onUpdate();
        mFrames++;
        if (mLeaving)
            return;
        if (step() == 2 && !mDialog) {          // the PC keyboard types the name (plat/textinput)
            sPlatTextEntry entry;
            memset(&entry, 0, sizeof entry);
            entry.up = mpEngine->mStateStack.getTopState() == (void*)this;
            for (int c = 0; c < 128; c++)
                if (NameChar(c))
                    entry.allowed[c >> 5] |= 1u << (c & 31);
            entry.length = entry.cursor = (int)strlen(mName);
            entry.maxChars = kPcHubNameMax - 1;
            PlatTextEntryReport(&entry);
        }
        PcHubUpdate();
        PcHubEvent ev;
        while (!mLeaving && PcHubPoll(&ev))
            onHubEvent(ev);
        if (mLeaving)
            return;
        const PcHubAuth& a = PcHubGetAuth();
        if (a.state == kPcHubAuthSignedIn) {
            char t[64];
            snprintf(t, sizeof t, mShownStep == 2 ? "Welcome to SSX 3 Online, %s" : "Signed in as %s",
                     PcHubGetMe().name);
            PcUiToast(t, kPcUiToneInfo);
            HostLog("hub", "ui: signed in as %s: the hub", PcHubGetMe().name);
            go(PcHubNewHub(mpEngine, 0));       // round H6: the hub online_ui picks (pc/ui, or H1's pages)
            return;
        }
        if (a.state == kPcHubAuthWaiting && !mOpened) {
            mOpened = true;                     // the browser opens the page once per code (never when hidden)
            PcHubOpenSignInPage();
        }
        if (a.state != kPcHubAuthWaiting)
            mOpened = false;
        // the name's availability: asked once the typing stops for 0.5 s
        if (step() == 2 && mAvail == kAvailUnknown && mName[0] && !mCheckReq && PcHubNowMs() >= mCheckAt) {
            if (PcHubNameValid(mName, mAvailText, sizeof mAvailText)) {
                snprintf(mChecked, sizeof mChecked, "%s", mName);
                mCheckReq = PcHubCheckName(mName);
                mAvail = kAvailChecking;
            } else {
                mAvail = kAvailBad;
            }
        }
    }

    virtual bool onInputBegin(cUIInput* input)
    {
        if (!input || mLeaving)
            return true;
        if (step() == 2 && !mDialog && input->getKeyReady())
            typed(input->getAsciiKey(), input->getVKey());
        if (input->isNext())
            PcUiPushAction(kPcUiConfirm);
        if (input->isPrevious())
            PcUiPushAction(kPcUiBack);
        if (input->isOption())
            PcUiPushAction(kPcUiAlt);
        if (input->isMisc())
            PcUiPushAction(kPcUiOption);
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
        if (!PcUiAssetsLoad())
            return;
        PcUiBegin();
        if (mLeaving) {
            float t = (mFrames - mLeaveFrame) / 12.0f;
            PcUiSetOpacity(t >= 1.0f ? 0.0f : 1.0f - t);
        }
        build();
        if (PcUiFocusMoved())
            sound(cUISoundInterface::kMenuNavVertical);
        PcUiEnd();
    }

  private:
    static bool NameChar(int c)
    {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
    }

    /** The step the sign-in's state shows: 0 Account, 1 Confirm, 2 Rider name. */
    static int step()
    {
        int s = PcHubGetAuth().state;
        return s == kPcHubAuthStarting || s == kPcHubAuthWaiting ? 1 : s == kPcHubAuthNeedName ? 2 : 0;
    }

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
        PcUiCostReport("sign-in leaves");
        PcHubGo(this, next);
    }

    void leave()
    {
        HostLog("hub", "ui: sign-in: back to the main menu");
        go(mpEngine->mpCustom->getPrevState(this, 0));
    }

    void onHubEvent(const PcHubEvent& ev)
    {
        if (ev.type == kPcHubAuthChanged) {
            const PcHubAuth& a = PcHubGetAuth();
            if (a.state == kPcHubAuthSignedOut && (a.why == kPcHubWhyCodeExpired || a.why == kPcHubWhyDeclined
                                                   || a.why == kPcHubWhyFailed || a.why == kPcHubWhyEnded)) {
                PcUiToast(a.text[0] ? a.text : "Sign-in stopped.", kPcUiToneBad);
                sound(cUISoundInterface::kMenuError);
            }
            if (a.state == kPcHubAuthNeedName && a.suggest[0][0] && mAvail == kAvailChecking)
                mAvail = kAvailTaken;           // the suggestions came with a taken name
            mUnreachable = false;
            return;
        }
        if (ev.type != kPcHubReply)
            return;
        if (ev.kind == kPcHubReqSignInPoll)
            mUnreachable = ev.error == kPcHubUnreachable;
        if (ev.request == mStartReq)
            mStartReq = 0;
        if (ev.request == mCheckReq) {
            mCheckReq = 0;
            if (strcmp(mChecked, mName) != 0) {
                mAvail = kAvailUnknown;         // typed on meanwhile: ask again
            } else {
                mAvail = ev.error == kPcHubOk ? kAvailFree : ev.error == kPcHubNameTaken ? kAvailTaken : kAvailBad;
                snprintf(mAvailText, sizeof mAvailText, "%s", ev.error ? ev.text : "Available");
            }
        }
        if (ev.request == mSetReq) {
            mSetReq = 0;
            if (ev.error) {
                mAvail = ev.error == kPcHubNameTaken ? kAvailTaken : kAvailBad;
                snprintf(mChecked, sizeof mChecked, "%s", mName);
                snprintf(mAvailText, sizeof mAvailText, "%s", ev.text);
                sound(cUISoundInterface::kMenuError);
            }
        }
    }

    // ---- the name ----

    void setName(const char* name)
    {
        snprintf(mName, sizeof mName, "%s", name);
        mAvail = kAvailUnknown;
        mCheckAt = PcHubNowMs() + 500;
        mAvailText[0] = 0;
    }

    void nameKey(int c)
    {
        int n = (int)strlen(mName);
        if (c == kKeyDel) {
            if (n > 0) {
                char t[kPcHubNameMax];
                snprintf(t, sizeof t, "%.*s", n - 1, mName);
                setName(t);
                mShift = n == 1;
            }
        } else if (c == kKeyCase) {
            mShift = !mShift;
        } else if (n < kPcHubNameMax - 1 && NameChar(c)) {
            char t[kPcHubNameMax];
            snprintf(t, sizeof t, "%s%c", mName, c);
            setName(t);
        } else {
            sound(cUISoundInterface::kMenuError);
            return;
        }
        sound(cUISoundInterface::kMenuNavHorizontal);
    }

    /** A key the PC keyboard typed: a name character, Backspace or Enter. */
    void typed(int ascii, int vkey)
    {
        if (vkey == kVK_Back || vkey == kVK_Delete)
            nameKey(kKeyDel);
        else if (vkey == kVK_Return)
            submit();
        else if (ascii > 0 && ascii < 128 && NameChar(ascii))
            nameKey(ascii);
    }

    bool canSubmit() const
    {
        return PcHubNameValid(mName, 0, 0) && mAvail != kAvailTaken && mAvail != kAvailBad && !mSetReq;
    }

    void submit()
    {
        if (!canSubmit()) {
            sound(cUISoundInterface::kMenuError);
            return;
        }
        mSetReq = PcHubSetName(mName);
        sound(cUISoundInterface::kMenuSelect);
        HostLog("hub", "ui: sign-in: the rider name %s (request %d)", mName, mSetReq);
    }

    /** The availability line's words and colour (Checking... / Available / the refusal). */
    const char* availText(unsigned int* colour)
    {
        *colour = mAvail == kAvailChecking ? kPcUiAmber : mAvail == kAvailFree ? kPcUiLime : kPcUiRed;
        if (mAvail == kAvailChecking)
            return "Checking...";
        if (mAvail == kAvailFree)
            return "Available";
        if (mAvail == kAvailTaken || mAvail == kAvailBad)
            return mAvailText[0] ? mAvailText : "Not available";
        return "";
    }

    /** True when the availability line and "Try:" with the suggestions do not fit on one row @p w wide. */
    bool twoRows(float w)
    {
        unsigned int colour;
        float need = PcUiTextWidth(23.0f, availText(&colour)) + PcUiTextWidth(23.0f, "Try:") + 40.0f;
        for (int i = 0; i < 3; i++) {
            char s[kPcHubNameMax];
            suggestion(i, s, sizeof s);
            need += s[0] ? PcUiTextWidth(23.0f, s) + 42.0f : 0.0f;
        }
        return need > w;
    }

    /** The three suggestions: the service's for a taken name, else the #1 rider's name with a number. */
    void suggestion(int i, char* out, int size)
    {
        const PcHubAuth& a = PcHubGetAuth();
        if (a.suggest[0][0]) {
            snprintf(out, size, "%s", a.suggest[i]);
            return;
        }
        static const int kAdd[3] = {7, 23, 412};
        int id = PcHubGetMe().id > 0 ? PcHubGetMe().id : 1000;
        const char* rider = PcHubCharacterName(PcHubGetRiders().rank[i].character);
        snprintf(out, size, i == 1 ? "%s_%d" : "%s%d", rider, (id * 7 + kAdd[i]) % 1000);
    }

    // ---- drawing ----

    /** The three steps' pills at the panel's top. */
    void steps(float x, float y, int at, float in)
    {
        static const char* const kSteps[3] = {"1  Account", "2  Confirm", "3  Rider name"};
        for (int i = 0; i < 3; i++) {
            float w = PcUiTextWidth(22.0f, kSteps[i]) + 36.0f;
            PcUiRect r = {x, y, w, 40.0f};
            unsigned int fill = i == at ? kPcUiOrange : i < at ? PcUiAlpha(kPcUiLime, 0.25f) : 0x18FFFFFFu;
            PcUiBox(r, PcUiAlpha(fill, in), PcUiAlpha(fill, in), false, 20.0f, 0, 0.0f);
            PcUiText(r.x + 18.0f, r.y + 8.0f, 22.0f, PcUiAlpha(i <= at ? kPcUiWhite : kPcUiMuted, in), kSteps[i],
                     kPcUiBold);
            x += w + 12.0f;
        }
    }

    void account(const PcUiRect& r, float y, float in)
    {
        const PcHubAuth& a = PcHubGetAuth();
        float x = r.x + 40.0f, w = r.w - 80.0f;
        PcUiText(x, y, 44.0f, PcUiAlpha(kPcUiWhite, in), "Sign in to SSX 3 Online", kPcUiBold);
        y += 62.0f;
        y += PcUiTextWrap(x, y, w, 24.0f, PcUiAlpha(kPcUiMuted, in),
                          "Your account keeps your rider name and your Riders list (later your friends and records). "
                          "You sign in on a web page with a code: the game never sees a password.", 0) + 14.0f;
        bool checking = a.state == kPcHubAuthChecking || a.state == kPcHubAuthUnknown;
        if (checking) {
            PcUiSpinner(x + 14.0f, y + 16.0f, 12.0f);
            PcUiText(x + 40.0f, y + 2.0f, 24.0f, PcUiAlpha(kPcUiAmber, in), "Signing in...", kPcUiBold);
            y += 44.0f;
        } else if (a.why != kPcHubWhyNone && a.why != kPcHubWhyPlayer && a.why != kPcHubWhyCancelled && a.text[0]) {
            y += PcUiTextWrap(x, y, w, 24.0f, PcUiAlpha(kPcUiAmber, in), a.text, kPcUiBold) + 14.0f;
        }
        static const char* const kRows[3] = {"Sign in with Discord", "Sign in with email", "Play offline"};
        static const char* const kHelp[3] = {
            "Opens SSX 3 Online's sign-in page in your browser; it shows a code to confirm.",
            "Opens SSX 3 Online's sign-in page for an email account; it shows a code to confirm.",
            "Back to the main menu: everything offline stays as it is."};
        static const char* const kIds[3] = {"sd", "se", "so"};
        for (int i = 0; i < 3; i++) {
            PcUiRect row = {x, y, w, 70.0f};
            int flags = (i == 0 ? kPcUiDefault : 0) | (checking && i < 2 ? kPcUiDisabled : 0);
            PcUiItemState st = PcHubUiButton(kIds[i], row, kRows[i], flags, kHelp[i], i == 0, in);
            if (st.activated && i < 2) {
                mStartReq = PcHubSignIn(i == 0 ? kPcHubDiscord : kPcHubEmail);
                sound(cUISoundInterface::kMenuSelect);
                HostLog("hub", "ui: sign-in with %s", i == 0 ? "Discord" : "email");
            } else if (st.activated) {
                sound(cUISoundInterface::kMenuSelect);
                leave();
            } else if (st.refused) {
                sound(cUISoundInterface::kMenuError);
            }
            y += 82.0f;
        }
        if (!mDialog && PcUiTake(kPcUiBack)) {
            sound(cUISoundInterface::kMenuCancel);
            leave();
        }
    }

    void confirm(const PcUiRect& r, float y, float in)
    {
        const PcHubAuth& a = PcHubGetAuth();
        float x = r.x + 40.0f, w = r.w - 80.0f;
        bool waiting = a.state == kPcHubAuthWaiting;
        PcUiText(x, y, 44.0f, PcUiAlpha(kPcUiWhite, in), "Confirm the code", kPcUiBold);
        y += 62.0f;
        char line[200];
        const char* page = a.verifyUrl;
        if (!strncmp(page, "http://", 7))
            page += 7;
        else if (!strncmp(page, "https://", 8))
            page += 8;
        snprintf(line, sizeof line, "Your browser shows SSX 3 Online's sign-in page: check that it shows this code, "
                 "then sign in with %s. On another device, open %s", a.provider == kPcHubEmail ? "email" : "Discord",
                 waiting ? page : "...");
        y += PcUiTextWrap(x, y, w, 24.0f, PcUiAlpha(kPcUiMuted, in), line, 0) + 22.0f;
        // the code: 8 cells, a dash after the fourth
        const char* code = a.userCode;
        float cellW = 78.0f, gap = 10.0f, dash = 26.0f;
        float total = 8.0f * cellW + 7.0f * gap + dash + gap;
        float cx = r.x + 0.5f * (r.w - total);
        for (int i = 0, k = 0; i < 8; i++, k++) {
            if (i == 4) {
                PcUiText(cx + 0.5f * dash, y + 26.0f, 44.0f, PcUiAlpha(kPcUiMuted, in), "-", kPcUiAlignCentre);
                cx += dash + gap;
                if (code[k] == '-')
                    k++;
            }
            PcUiRect c = {cx, y, cellW, 100.0f};
            PcUiBox(c, PcUiAlpha(0x14FFFFFFu, in), PcUiAlpha(0x14FFFFFFu, in), false, 0.0f,
                    PcUiAlpha(0x66F5D678u, in), 2.0f);
            char t[2] = {waiting && k < (int)strlen(code) ? code[k] : 0, 0};
            if (t[0])
                PcUiText(c.x + 0.5f * cellW, c.y + 18.0f, 62.0f, PcUiAlpha(kPcUiWhite, in), t,
                         kPcUiAlignCentre | kPcUiBold);
            cx += cellW + gap;
        }
        y += 100.0f + 26.0f;
        char clock[16], wait[96];
        int left = waiting ? (int)(a.expiresAt - PcHubNowMs()) : 0;
        Clock(clock, sizeof clock, left);
        if (!waiting)
            snprintf(wait, sizeof wait, "Getting a code...");
        else if (mUnreachable)
            snprintf(wait, sizeof wait, "Can't reach SSX 3 Online. Still trying (the code expires in %s).", clock);
        else
            snprintf(wait, sizeof wait, "Waiting for you to confirm. The code expires in %s.", clock);
        PcUiSpinner(x + 14.0f, y + 16.0f, 12.0f);
        PcUiText(x + 40.0f, y + 2.0f, 24.0f, PcUiAlpha(mUnreachable ? kPcUiAmber : kPcUiSoft, in), wait, kPcUiBold);
        y += 58.0f;
        float bw = 0.5f * (w - 16.0f);
        PcUiRect again = {x, y, bw, 70.0f}, cancel = {x + bw + 16.0f, y, bw, 70.0f};
        PcUiItemState st = PcHubUiButton("so2", again, "Open the page again", waiting ? kPcUiDefault : kPcUiDisabled,
                                         "Opens the sign-in page in your browser again.", false, in);
        if (st.activated) {
            sound(cUISoundInterface::kMenuSelect);
            if (!PcHubOpenSignInPage())
                PcUiToast("Open the address shown above in a browser.", kPcUiToneInfo);
        }
        PcUiItemState cs = PcHubUiButton("sc", cancel, "Cancel", 0, "Stops this sign-in; the code stops working.",
                                         false, in);
        if (cs.activated || (!mDialog && PcUiTake(kPcUiBack))) {
            sound(cUISoundInterface::kMenuCancel);
            PcHubSignInCancel();
            HostLog("hub", "ui: sign-in cancelled");
        }
    }

    void nameStep(const PcUiRect& r, float y, float in)
    {
        float x = r.x + 40.0f, w = r.w - 80.0f;
        PcUiText(x, y, 44.0f, PcUiAlpha(kPcUiWhite, in), "Pick your rider name", kPcUiBold);
        y += 62.0f;
        y += PcUiTextWrap(x, y, w, 23.0f, PcUiAlpha(kPcUiMuted, in),
                          "3 to 12 characters: letters, digits, - and _. Other riders see it on name tags and in "
                          "results. It changes once a month.", 0) + 16.0f;
        // the field and its availability
        PcUiRect field = {x, y, w, 76.0f};
        PcUiBox(field, PcUiAlpha(0x18FFFFFFu, in), PcUiAlpha(0x18FFFFFFu, in), false, -14.0f,
                PcUiAlpha(kPcUiOrange, in), 3.0f);
        float tw = PcUiText(field.x + 24.0f, field.y + 16.0f, 44.0f, PcUiAlpha(kPcUiWhite, in), mName, kPcUiBold);
        if ((mFrames / 30) % 2 == 0) {
            PcUiRect caret = {field.x + 28.0f + tw, field.y + 16.0f, 4.0f, 44.0f};
            PcUiBox(caret, PcUiAlpha(kPcUiOrange, in), PcUiAlpha(kPcUiOrange, in), false, 0.0f, 0, 0.0f);
        }
        unsigned int ac = kPcUiMuted;
        const char* avail = availText(&ac);
        y += 76.0f + 10.0f;
        PcUiText(x + 4.0f, y, 23.0f, PcUiAlpha(ac, in), avail, kPcUiBold);
        if (twoRows(w))
            y += 46.0f;                         // a long refusal: the suggestions go on a row of their own
        // suggestions
        float sx = x + w;
        for (int i = 2; i >= 0; i--) {
            char s[kPcHubNameMax], id[8];
            suggestion(i, s, sizeof s);
            if (!s[0])
                continue;
            snprintf(id, sizeof id, "sg%d", i);
            float sw = PcUiTextWidth(23.0f, s) + 32.0f;
            sx -= sw;
            PcUiRect sr = {sx, y - 8.0f, sw, 42.0f};
            PcUiItemState st = PcUiItem(id, sr, 0, "A suggestion: Select takes it.");
            PcUiBox(sr, PcUiAlpha(0x20FFFFFFu, in), PcUiAlpha(0x20FFFFFFu, in), false, 21.0f, 0, 0.0f);
            PcUiFocusBox(sr, st.focus * in, st.shine, false);
            PcUiText(sr.x + 16.0f, sr.y + 9.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), s, kPcUiBold);
            if (st.activated) {
                setName(s);
                mCheckAt = PcHubNowMs();
                sound(cUISoundInterface::kMenuSelect);
            }
            sx -= 10.0f;
        }
        PcUiText(sx - 6.0f, y, 23.0f, PcUiAlpha(kPcUiSmall, in), "Try:", kPcUiAlignRight);
        y += 48.0f;
        // the key grid: 4 rows of 10
        float keyW = (w - 9.0f * 8.0f) / 10.0f, keyH = 56.0f;
        for (int k = 0; k < kNameKeyCount; k++) {
            int c = kNameKeys[k];
            char id[8], t[8];
            snprintf(id, sizeof id, "n%02d", k);
            if (c == kKeyCase)
                snprintf(t, sizeof t, "%s", mShift ? "ABC" : "abc");
            else if (c == kKeyDel)
                snprintf(t, sizeof t, "Del");
            else
                snprintf(t, sizeof t, "%c", c >= 'A' && c <= 'Z' && !mShift ? c + 32 : c);
            PcUiRect kr = {x + (k % 10) * (keyW + 8.0f), y + (k / 10) * (keyH + 8.0f), keyW, keyH};
            const char* help = c == kKeyCase ? "Capitals or small letters (Circle)." : c == kKeyDel
                                   ? "Delete the last character (Square)." : "On a keyboard, type the name.";
            PcUiItemState st = PcUiItem(id, kr, k == 0 && !mName[0] ? kPcUiDefault : 0, help);
            PcUiRect shown = {kr.x, kr.y - 4.0f * st.focus, kr.w, kr.h};
            PcUiBox(shown, PcUiAlpha(0x14FFFFFFu, in), PcUiAlpha(0x14FFFFFFu, in), false, -10.0f, 0, 0.0f);
            PcUiFocusBox(shown, st.focus * in, st.shine, false);
            PcUiText(shown.x + 0.5f * keyW, shown.y + 0.5f * keyH - 15.0f, c < 32 ? 23.0f : 30.0f,
                     PcUiAlpha(kPcUiWhite, in), t, kPcUiAlignCentre | kPcUiBold);
            if (st.activated) {
                int ch = c >= 'A' && c <= 'Z' && !mShift ? c + 32 : c;
                nameKey(ch);
                if (c >= 'A' && c <= 'Z' && mShift && mName[1] == 0)
                    mShift = false;             // a capital first, then small letters (the case key switches)
            }
        }
        y += 4.0f * (keyH + 8.0f) + 10.0f;
        PcUiRect go = {x, y, w, 70.0f};
        bool ok = canSubmit();
        PcUiItemState st = PcHubUiButton("cn", go, mSetReq ? "Saving..." : "Continue", ok ? 0 : kPcUiDisabled,
                                         ok ? "Take this name and go online." : "Pick a name the rules allow.", true,
                                         in);
        if (st.activated)
            submit();
        else if (st.refused)
            sound(cUISoundInterface::kMenuError);
        if (!mDialog && PcUiTake(kPcUiAlt))
            nameKey(kKeyDel);
        if (!mDialog && PcUiTake(kPcUiOption)) {
            mShift = !mShift;
            sound(cUISoundInterface::kMenuNavHorizontal);
        }
        if (!mDialog && PcUiTake(kPcUiBack)) {
            mDialog = kDlgLeaveName;
            sound(cUISoundInterface::kMenuSelect);
        }
    }

    void build()
    {
        PcUiRect safe = PcUiSafe();
        float in = PcUiAppear("signin", 300.0f);
        in = 1.0f - (1.0f - in) * (1.0f - in);
        int at = step();
        if (at != mShownStep) {
            if (at == 2 && !mName[0])
                mCheckAt = PcHubNowMs();
            mShownStep = at;
        }
        PcHubUiPlate("Online", in);
        float w = safe.w < 1000.0f ? safe.w : 1000.0f;
        float h = at == 2 ? (twoRows(w - 80.0f) ? 792.0f : 746.0f) : at == 1 ? 600.0f : 560.0f;
        PcUiRect r = {0.5f * (PcUiWidth() - w), 0.5f * (1080.0f - 108.0f - h) + 40.0f + (1.0f - in) * 30.0f, w, h};
        if (r.y < 170.0f)
            r.y = 170.0f;
        PcUiPanel(r, in);
        steps(r.x + 40.0f, r.y + 28.0f, at, in);
        float y = r.y + 96.0f;
        if (at == 0)
            account(r, y, in);
        else if (at == 1)
            confirm(r, y, in);
        else
            nameStep(r, y, in);
        if (mDialog == kDlgLeaveName) {
            static const char* const kButtons[2] = {"Stay", "Leave"};
            int b = PcUiDialog("Leave without a rider name?", "You stay signed in: pick your name next time you go "
                               "online.", kButtons, 2, 0, kPcUiToneInfo);
            if (b == 0) {
                mDialog = kDlgNone;
                sound(cUISoundInterface::kMenuCancel);
            } else if (b == 1) {
                mDialog = kDlgNone;
                sound(cUISoundInterface::kMenuSelect);
                leave();
            }
        }
        int actions[4];
        const char* labels[4];
        int n = 0;
        actions[n] = kPcUiConfirm, labels[n++] = "Select";
        if (mDialog) {
            actions[n] = kPcUiBack, labels[n++] = "Stay";
        } else if (at == 2) {
            actions[n] = kPcUiAlt, labels[n++] = "Delete";
            actions[n] = kPcUiOption, labels[n++] = "Capitals";
            actions[n] = kPcUiBack, labels[n++] = "Leave";
        } else {
            actions[n] = kPcUiBack, labels[n++] = at == 1 ? "Cancel" : "Main menu";
        }
        PcUiPromptBar(mDialog ? "" : PcUiHelp(), actions, labels, n);
    }

    bool mLeaving;
    int mFrames, mLeaveFrame;
    int mStartReq, mCheckReq, mSetReq;
    int mAvail;                     ///< kAvail*: the name's availability as last heard
    unsigned int mCheckAt;          ///< when to ask about the name typed (0.5 s after the last key)
    bool mShift;                    ///< the key grid types capitals
    bool mOpened;                   ///< the browser was asked to open this code's page
    bool mUnreachable;              ///< the last poll could not reach the service
    int mDialog;
    int mShownStep;
    char mName[kPcHubNameMax];      ///< the name typed
    char mChecked[kPcHubNameMax];   ///< the name the availability is about
    char mAvailText[kPcHubTextMax];
};

} // namespace

int PcHubNeedsSignIn(void)
{
    int s = PcHubGetAuth().state;
    return s == kPcHubAuthSignedOut || s == kPcHubAuthStarting || s == kPcHubAuthWaiting || s == kPcHubAuthNeedName;
}

cUIState* PcHubNewSignIn(cUIEngine* engine)
{
    return new ("cPCHubSignIn", 0, 0) cPCHubSignIn(engine);
}
