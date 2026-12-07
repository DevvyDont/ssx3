// pc/ui/ui.cpp: the PC port's own menu layer: frame, ids, focus, input, drawing (round UX2; pc/ui/ui.h). Host build
// only.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui.h"
#include "../../host/gfx/prompts.h"
#include "../../host/gfx/uipass.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/input.h"
#include "../../host/plat/pointer.h"
#include "../../host/plat/settings.h"

namespace {

enum {
    kMaxItems = 96,
    kMaxStates = 160,
    kMaxLayers = 4,
    kMaxHits = 16,
    kMaxQueued = 16,
    kHelpMax = 128
};
const float kFrameMs = 1000.0f / 59.94f;
const float kSafe = 64.0f;

struct Item {
    unsigned int id;
    PcUiRect r;
    int layer;
    int flags;
    char help[kHelpMax];
};

/** An id's remembered state: the focus blend, when it was first and last drawn, when it took the focus. */
struct IdState {
    unsigned int id;
    float focus;
    unsigned int first, last, focused;
};

struct Hit {
    PcUiRect r;
    int action;
};

Item gItems[2][kMaxItems];
int gNumItems[2];
Hit gHits[2][kMaxHits];
int gNumHits[2];
int gCur;                               // the frame being built's index into gItems / gHits
IdState gStates[kMaxStates];
unsigned int gFrame;                    // pc/ui frames
unsigned int gFocus;                    // the focused item's id
unsigned int gLayerFocus[kMaxLayers];   // the focus of each layer below the top one, for its return
int gTopLast;                           // the top layer in the last frame
int gDepth;                             // the layer being built
int gQueue[kMaxQueued];
int gQueued;
unsigned int gActions;                  // this frame's actions no item took (bits)
unsigned int gActivated, gRefused, gFlipId;
int gFlip;
float gWidth = 1440.0f;
float gPx, gPy;                         // the mouse on the canvas
int gPointer, gPressed;                 // over the picture; pressed this frame
char gHelp[kHelpMax];
sGfxUiQuad* gQuads;             ///< this frame's list (allocated at the first frame: nothing in .bss)
int gNumQuads;
float gOpacity = 1.0f;

unsigned int Hash(const char* s)
{
    unsigned int h = 2166136261u;           // FNV-1a
    while (*s)
        h = (h ^ (unsigned char)*s++) * 16777619u;
    return h ? h : 1;
}

IdState* State(unsigned int id)
{
    IdState* oldest = &gStates[0];
    for (int i = 0; i < kMaxStates; i++) {
        if (gStates[i].id == id)
            return &gStates[i];
        if (gStates[i].last < oldest->last)
            oldest = &gStates[i];
    }
    memset(oldest, 0, sizeof *oldest);
    oldest->id = id;
    oldest->first = oldest->last = gFrame;
    return oldest;
}

/** Touches @p s this frame: an id not drawn last frame starts its age again. */
void Touch(IdState* s)
{
    if (s->last + 1 < gFrame)
        s->first = gFrame;
    s->last = gFrame;
}

inline bool Inside(const PcUiRect& r, float x, float y)
{
    return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

const Item* LastItem(unsigned int id)
{
    const int last = gCur ^ 1;
    for (int i = 0; i < gNumItems[last]; i++)
        if (gItems[last][i].id == id && gItems[last][i].layer == gTopLast)
            return &gItems[last][i];
    return 0;
}

/** Moves the focus by (@p dx, @p dy) among the top layer's items (the prototype's rule). */
int gMoved;                     ///< PcUiFocusMoved: the pad / keys moved the focus this frame

void Nav(int dx, int dy)
{
    const int last = gCur ^ 1;
    const Item* a = LastItem(gFocus);
    if (!a)
        return;
    float ax = a->r.x + a->r.w * 0.5f, ay = a->r.y + a->r.h * 0.5f, best = 1e9f;
    unsigned int to = 0;
    for (int i = 0; i < gNumItems[last]; i++) {
        const Item& b = gItems[last][i];
        if (b.id == a->id || b.layer != gTopLast)
            continue;
        float bx = b.r.x + b.r.w * 0.5f, by = b.r.y + b.r.h * 0.5f;
        if ((bx - ax) * dx + (by - ay) * dy <= 2.0f)
            continue;
        float gap = dy ? (dy > 0 ? b.r.y - (a->r.y + a->r.h) : a->r.y - (b.r.y + b.r.h))
                       : (dx > 0 ? b.r.x - (a->r.x + a->r.w) : a->r.x - (b.r.x + b.r.w));
        if (gap < -12.0f)
            continue;
        float ov = dy ? fminf(a->r.x + a->r.w, b.r.x + b.r.w) - fmaxf(a->r.x, b.r.x)
                      : fminf(a->r.y + a->r.h, b.r.y + b.r.h) - fmaxf(a->r.y, b.r.y);
        float cd = fabsf(dy ? bx - ax : by - ay);
        float d = fmaxf(0.0f, gap) + (ov > 0.0f ? 0.0f : cd * 2.0f) + cd * 0.01f;
        if (d < best)
            best = d, to = b.id;
    }
    if (to) {
        gMoved = gMoved || to != gFocus;
        gFocus = to;
    }
}

/** The top layer's item to focus when none is: its default, else its first. */
unsigned int DefaultItem()
{
    const int last = gCur ^ 1;
    unsigned int first = 0;
    for (int i = 0; i < gNumItems[last]; i++) {
        const Item& it = gItems[last][i];
        if (it.layer != gTopLast)
            continue;
        if (it.flags & kPcUiDefault)
            return it.id;
        if (!first)
            first = it.id;
    }
    return first;
}

sGfxUiQuad* Quad(int shape)
{
    if (!gQuads || gNumQuads >= kGfxUiMaxQuads)
        return 0;
    sGfxUiQuad* q = &gQuads[gNumQuads++];
    memset(q, 0, sizeof *q);
    q->shape = shape;
    return q;
}

void SetBox(sGfxUiQuad* q, const PcUiRect& r)
{
    q->x0 = r.x, q->y0 = r.y, q->x1 = r.x + r.w, q->y1 = r.y + r.h;
}

/** The pad value (plat/input.h's 24) of @p action: Cross, Triangle, Square, Circle, L1, R1. */
int PadValue(int action)
{
    static const signed char kValue[kPcUiActions] = {10, 8, 11, 9, 12, 13, -1, -1, -1, -1};
    return action >= 0 && action < kPcUiActions ? kValue[action] : -1;
}

/** The pad atlas cell of @p action on @p device (gfx/prompts' rule: the bound input, faces by their label). */
int PadCell(int action, int device)
{
    static const signed char kOwn[kPcUiActions] = {0, 3, 2, 1, 9, 10, -1, -1, -1, -1};
    int value = PadValue(action), src = value >= 0 ? PlatInputPadSource(value) : -1;
    if (src >= kPlatPadSouth && src <= kPlatPadNorth) {
        int label = PlatInputFaceLabel(device, src);
        return label > 0 ? (label - 1) & 3 : kOwn[action];
    }
    if (src == kPlatPadLeftShoulder || src == kPlatPadRightShoulder)
        return src == kPlatPadLeftShoulder ? 9 : 10;
    return action >= 0 && action < kPcUiActions ? kOwn[action] : -1;
}

/** The key cap's text for @p action: the bound key's name. */
const char* KeyName(int action, char* buf, int size)
{
    int value = PadValue(action);
    const char* key = value >= 0 ? PlatInputBindKey(kPlatBindKeys, value) : 0;
    const char* binding = key ? PlatSetting(key) : 0;
    if (!binding || !*binding)
        binding = value >= 0 ? PlatInputBindDefault(kPlatBindKeys, value) : 0;
    if (!binding)
        return "?";
    return PlatInputBindName(kPlatBindKeys, binding, kPlatDeviceKeyboard, buf, size);
}

} // namespace

// ---- frame ----

namespace {

unsigned long long gBuildT0, gBuildNs, gBuildMax;   ///< the frames' build cost (PcUiBegin .. PcUiEnd)
unsigned int gBuildCount;
int gQuadMax;

/** Logs the cost since the last report (a screen closing, or every 3600 frames) and starts over. */
void CostReport(const char* why)
{
    unsigned long long passNs = 0, passMax = 0;
    unsigned int passes = GfxUiPassCost(&passNs, &passMax);
    if (gBuildCount)
        HostLog("ui", "cost (%s): %u frames, build %.1f us mean (max %.1f), %d quads max; pass %.1f us mean (max %.1f) "
                "over %u presents, 1 draw call", why, gBuildCount, gBuildNs / 1e3 / gBuildCount, gBuildMax / 1e3,
                gQuadMax, passes ? passNs / 1e3 / passes : 0.0, passMax / 1e3, passes);
    gBuildNs = gBuildMax = 0, gBuildCount = 0, gQuadMax = 0;
}

} // namespace

int PcUiFocusMoved(void)
{
    return gMoved;
}

void PcUiCostReport(const char* why)
{
    CostReport(why);
}

void PcUiReset(void)
{
    CostReport("the last screen");
    gFocus = 0;
    gTopLast = 0;
    memset(gLayerFocus, 0, sizeof gLayerFocus);
    gNumItems[0] = gNumItems[1] = gNumHits[0] = gNumHits[1] = 0;
    gQueued = 0;
}

void PcUiBegin(void)
{
    gBuildT0 = HostMonotonicNs();
    if (!gQuads)
        gQuads = static_cast<sGfxUiQuad*>(malloc(sizeof(sGfxUiQuad) * kGfxUiMaxQuads));
    gMoved = 0;
    PcUiAssetsLoad();
    gFrame++;
    gCur ^= 1;
    const int last = gCur ^ 1;
    gNumItems[gCur] = gNumHits[gCur] = 0;
    gNumQuads = 0;
    gOpacity = 1.0f;
    gDepth = 0;
    gActions = 0;
    gActivated = gRefused = gFlipId = 0;
    gFlip = 0;
    gWidth = GfxUiCanvasWidth();

    // the layers: a new top layer saves the focus below it; a closed one gives it back
    int top = 0;
    for (int i = 0; i < gNumItems[last]; i++)
        top = gItems[last][i].layer > top ? gItems[last][i].layer : top;
    if (top > gTopLast) {
        for (int l = gTopLast; l < top && l < kMaxLayers; l++)
            gLayerFocus[l] = l == gTopLast ? gFocus : 0;
        gFocus = 0;
    } else if (top < gTopLast && top < kMaxLayers) {
        gFocus = gLayerFocus[top];
    }
    gTopLast = top;
    if (!LastItem(gFocus))
        gFocus = DefaultItem();

    // the mouse: hover focuses, a click selects (or presses a prompt)
    sPlatPointer p;
    PlatPointerTake(&p);
    int rect[4], bw, bh;
    gPointer = p.known;
    if (GfxUiPictureRect(rect, &bw, &bh) && rect[2] > 0 && rect[3] > 0) {
        gPx = (p.x - rect[0]) * gWidth / rect[2], gPy = (p.y - rect[1]) * (float)kGfxUiCanvasHeight / rect[3];
    } else {
        gPx = p.x * gWidth / 640.0f, gPy = p.y * (float)kGfxUiCanvasHeight / 448.0f;     // the software frame
    }
    gPressed = p.pressed > 0;
    const Item* under = 0;
    for (int i = 0; gPointer && i < gNumItems[last]; i++)
        if (gItems[last][i].layer == gTopLast && Inside(gItems[last][i].r, gPx, gPy))
            under = &gItems[last][i];
    const unsigned int before = gFocus;
    if (under && (p.moved || p.pressed))
        gFocus = under->id;
    if (gPressed && under) {
        if (under->flags & kPcUiDisabled)
            gRefused = under->id;
        else
            gActivated = under->id;
    } else if (gPressed) {
        for (int i = 0; i < gNumHits[last]; i++)
            if (Inside(gHits[last][i].r, gPx, gPy))
                PcUiPushAction(gHits[last][i].action);
    }
    for (int s = p.wheel; s != 0; s += s > 0 ? -1 : 1) {
        // the wheel flips the Flip item under the pointer, else the one focused before the pointer moved (a
        // grabbed card that the pointer slid off), else it scrolls
        const Item* f = under && (under->flags & kPcUiFlip) ? under : LastItem(before);
        if (f && (f->flags & kPcUiFlip))
            gFlipId = f->id, gFlip = s > 0 ? 1 : -1;
        else
            PcUiPushAction(s > 0 ? kPcUiUp : kPcUiDown);
    }

    // the queued actions: directions move the focus (or flip), Confirm selects, the rest are the screen's
    int queued = gQueued;
    gQueued = 0;
    for (int i = 0; i < queued; i++) {
        int a = gQueue[i];
        const Item* f = LastItem(gFocus);
        if (a >= kPcUiUp && a <= kPcUiRight) {
            int dx = a == kPcUiLeft ? -1 : a == kPcUiRight ? 1 : 0, dy = a == kPcUiUp ? -1 : a == kPcUiDown ? 1 : 0;
            if (f && dx && (f->flags & kPcUiFlip))
                gFlipId = f->id, gFlip = dx;
            else if (!f)
                gFocus = DefaultItem();
            else
                Nav(dx, dy);
        } else if (a == kPcUiConfirm && f) {
            if (f->flags & kPcUiDisabled)
                gRefused = f->id;
            else
                gActivated = f->id;
        } else {
            gActions |= 1u << a;
        }
    }
    const Item* f = LastItem(gFocus);
    snprintf(gHelp, sizeof gHelp, "%s", f ? f->help : "");
}

namespace {

char gToast[160];                       // the toast showing ("": none)
int gToastTone;
unsigned int gToastStart, gToastMs;     // its first frame's clock (0: not drawn yet) and its time
float gToastBottom;                     // this frame's PcUiToastBottom (0: the default)

/** The toast (PcUiToast) over the frame: it slides up and fades in, holds, then fades out. */
void DrawToast()
{
    if (!gToast[0])
        return;
    unsigned int now = PcUiNowMs();
    if (!gToastStart)
        gToastStart = now ? now : 1;
    unsigned int age = now - gToastStart;
    if (age >= gToastMs) {
        gToast[0] = 0;
        return;
    }
    float in = age < 200 ? age / 200.0f : 1.0f, out = gToastMs - age < 300 ? (gToastMs - age) / 300.0f : 1.0f;
    float a = in < out ? in : out;
    const float size = 25.0f;
    float w = PcUiTextWidth(size, gToast) + 56.0f, h = 58.0f;
    float bottom = gToastBottom > 0.0f ? gToastBottom : (float)kGfxUiCanvasHeight - 132.0f;
    gToastBottom = 0.0f;
    PcUiRect r = {0.5f * (gWidth - w), bottom - h + (1.0f - in) * 16.0f, w, h};
    PcUiShadow(r, PcUiAlpha(0x60000000u, a), 0.0f, 18.0f);
    PcUiPanel(r, a);
    if (gToastTone == kPcUiToneNet || gToastTone == kPcUiToneBad)
        PcUiBox(r, 0, 0, false, -20.0f, PcUiAlpha(gToastTone == kPcUiToneNet ? 0xFFFF8CB1u : kPcUiRed, a), 3.0f);
    PcUiText(r.x + 28.0f, r.y + 0.5f * h - 0.5f * size - 1.0f, size, PcUiAlpha(kPcUiWhite, a), gToast, kPcUiBold);
}

} // namespace

void PcUiToast(const char* text, int tone)
{
    snprintf(gToast, sizeof gToast, "%s", text ? text : "");
    gToastTone = tone;
    gToastStart = 0;
    gToastMs = tone == kPcUiToneNet ? 3200u : 2400u;
}

void PcUiToastBottom(float y)
{
    gToastBottom = y;
}

int PcUiDialog(const char* title, const char* body, const char* const* buttons, int n, int def, int tone)
{
    n = n < 1 ? 1 : n > 3 ? 3 : n;
    float in = PcUiAppear("dialog", 220.0f);
    float ease = 1.0f - (1.0f - in) * (1.0f - in) * (1.0f - in);
    PcUiRect dim = {0.0f, 0.0f, gWidth, (float)kGfxUiCanvasHeight};
    PcUiBox(dim, PcUiAlpha(0x8C0A0602u, in), PcUiAlpha(0x8C0A0602u, in), false, 0.0f, 0, 0.0f);
    const int depth = gDepth;
    gDepth = kMaxLayers - 1;    // a dialog is always the top layer, over any sheet open under it
    PcUiRect safe = PcUiSafe();
    float w = safe.w < 820.0f ? safe.w : 820.0f, pad = 34.0f;
    float bodyH = body && *body ? PcUiTextHeight(w - 2.0f * pad, 24.0f, body) : 0.0f;
    float h = 30.0f + 50.0f + (bodyH > 0.0f ? bodyH + 18.0f : 0.0f) + 24.0f + 64.0f + 32.0f;
    PcUiRect r = {0.5f * (gWidth - w), 0.5f * ((float)kGfxUiCanvasHeight - 108.0f - h) + (1.0f - ease) * 30.0f, w, h};
    PcUiShadow(r, PcUiAlpha(0x70000000u, in), 0.0f, 34.0f);
    PcUiBox(r, PcUiAlpha(0xF8604610u, in), PcUiAlpha(0xFA30200Eu, in), true, -20.0f, PcUiAlpha(0x52F5D678u, in), 2.0f);
    if (tone == kPcUiToneBad || tone == kPcUiToneNet) {
        PcUiRect edge = {r.x, r.y, r.w, 6.0f};
        unsigned int c = tone == kPcUiToneBad ? kPcUiRed : 0xFFFF8CB1u;
        PcUiBox(edge, PcUiAlpha(c, in), PcUiAlpha(c, in), false, 0.0f, 0, 0.0f);
    }
    float y = r.y + 30.0f;
    PcUiText(r.x + 0.5f * w, y, 40.0f, PcUiAlpha(kPcUiWhite, in), title, kPcUiAlignCentre);
    y += 50.0f;
    if (bodyH > 0.0f) {
        PcUiTextWrap(r.x + 0.5f * w, y, w - 2.0f * pad, 24.0f, PcUiAlpha(kPcUiMuted, in), body, kPcUiAlignCentre);
        y += bodyH + 18.0f;
    }
    y += 24.0f;
    float bw[3], total = 0.0f;
    for (int i = 0; i < n; i++) {
        bw[i] = PcUiTextWidth(28.0f, buttons[i]) + 60.0f;
        bw[i] = bw[i] < 220.0f ? 220.0f : bw[i];
        total += bw[i] + (i ? 14.0f : 0.0f);
    }
    float x = r.x + 0.5f * (w - total);
    int chosen = -1;
    for (int i = 0; i < n; i++) {
        char id[16];
        snprintf(id, sizeof id, "dlg%d", i);
        PcUiRect b = {x, y, bw[i], 64.0f};
        PcUiItemState st = PcUiItem(id, b, i == def ? kPcUiDefault : 0, "");
        PcUiRect shown = {b.x, b.y - 4.0f * st.focus, b.w, b.h};
        bool primary = i == n - 1 && n > 1;
        PcUiBox(shown, PcUiAlpha(0x10FFFFFFu, in), PcUiAlpha(0x10FFFFFFu, in), false, -16.0f,
                PcUiAlpha(primary ? kPcUiOrange : 0x52F5D678u, in), primary ? 3.0f : 2.0f);
        PcUiFocusBox(shown, st.focus * in, st.shine, false);
        PcUiText(shown.x + 0.5f * shown.w, shown.y + 17.0f, 28.0f, PcUiAlpha(kPcUiWhite, in), buttons[i],
                 kPcUiAlignCentre | kPcUiBold);
        if (st.activated)
            chosen = i;
        x += bw[i] + 14.0f;
    }
    if (chosen < 0 && PcUiTake(kPcUiBack))
        chosen = 0;
    gDepth = depth;
    return chosen;
}

void PcUiEnd(void)
{
    DrawToast();
    if (gOpacity < 1.0f)
        for (int i = 0; i < gNumQuads; i++) {
            gQuads[i].fill = PcUiAlpha(gQuads[i].fill, gOpacity);
            gQuads[i].fill2 = PcUiAlpha(gQuads[i].fill2, gOpacity);
            gQuads[i].line = PcUiAlpha(gQuads[i].line, gOpacity);
        }
    GfxUiSubmit(gQuads, gNumQuads);
    unsigned long long ns = HostMonotonicNs() - gBuildT0;
    gBuildNs += ns;
    gBuildMax = ns > gBuildMax ? ns : gBuildMax;
    gQuadMax = gNumQuads > gQuadMax ? gNumQuads : gQuadMax;
    if (++gBuildCount == 3600)
        CostReport("a minute");
}

float PcUiWidth(void)
{
    return gWidth;
}

PcUiRect PcUiSafe(void)
{
    float w = gWidth - 2.0f * kSafe;
    const char* cap = PlatSetting("ui_width");
    float num = 0.0f, den = 0.0f;
    if (cap && sscanf(cap, "%f:%f", &num, &den) == 2 && num > 0.0f && den > 0.0f) {
        float most = (float)kGfxUiCanvasHeight * num / den - 2.0f * kSafe;
        w = most < w ? (most > 1440.0f - 2.0f * kSafe ? most : 1440.0f - 2.0f * kSafe) : w;
    }
    PcUiRect r = {0.5f * (gWidth - w), kSafe, w, (float)kGfxUiCanvasHeight - 2.0f * kSafe};
    return r;
}

unsigned int PcUiNowMs(void)
{
    return (unsigned int)(gFrame * kFrameMs);
}

void PcUiSetOpacity(float alpha)
{
    gOpacity = alpha < 0.0f ? 0.0f : alpha > 1.0f ? 1.0f : alpha;
}

// ---- input ----

void PcUiPushAction(int action)
{
    if (action >= 0 && action < kPcUiActions && gQueued < kMaxQueued)
        gQueue[gQueued++] = action;
}

int PcUiTake(int action)
{
    if (action < 0 || action >= kPcUiActions || !(gActions & (1u << action)))
        return 0;
    gActions &= ~(1u << action);
    return 1;
}

int PcUiClicked(const PcUiRect& r)
{
    return gPressed && gPointer && Inside(r, gPx, gPy);
}

// ---- items and layers ----

void PcUiPushLayer(const char* name)
{
    (void)name;
    if (gDepth + 1 < kMaxLayers)
        gDepth++;
}

void PcUiPopLayer(void)
{
    if (gDepth > 0)
        gDepth--;
}

PcUiItemState PcUiItem(const char* id, const PcUiRect& r, int flags, const char* help)
{
    unsigned int h = Hash(id);
    PcUiItemState st;
    memset(&st, 0, sizeof st);
    if (gNumItems[gCur] < kMaxItems) {
        Item& it = gItems[gCur][gNumItems[gCur]++];
        it.id = h, it.r = r, it.layer = gDepth, it.flags = flags;
        snprintf(it.help, sizeof it.help, "%s", help ? help : "");
    }
    IdState* s = State(h);
    Touch(s);
    st.focused = h == gFocus && gDepth == gTopLast;
    st.activated = h == gActivated;
    st.refused = h == gRefused;
    st.flip = h == gFlipId ? gFlip : 0;
    if (st.focused && s->focused == 0)
        s->focused = gFrame;
    if (!st.focused)
        s->focused = 0;
    float step = kFrameMs / 120.0f;
    s->focus = st.focused ? fminf(1.0f, s->focus + step) : fmaxf(0.0f, s->focus - step);
    st.focus = s->focus;
    float since = s->focused ? (gFrame - s->focused) * kFrameMs : 1e9f;
    st.shine = since < 500.0f ? since / 500.0f : 0.0f;
    return st;
}

const char* PcUiHelp(void)
{
    return gHelp;
}

void PcUiFocus(const char* id)
{
    gFocus = Hash(id);
}

float PcUiAppear(const char* id, float ms)
{
    IdState* s = State(Hash(id));
    Touch(s);
    float t = (gFrame - s->first) * kFrameMs / (ms > 0.0f ? ms : 1.0f);
    return t > 1.0f ? 1.0f : t;
}

// ---- drawing ----

unsigned int PcUiAlpha(unsigned int c, float a)
{
    float v = (float)(c >> 24) * (a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a);
    return (c & 0x00FFFFFFu) | ((unsigned int)(v + 0.5f) << 24);
}

unsigned int PcUiMix(unsigned int a, unsigned int b, float t)
{
    unsigned int out = 0;
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    for (int k = 0; k < 4; k++) {
        float x = (float)((a >> (8 * k)) & 0xFF), y = (float)((b >> (8 * k)) & 0xFF);
        out |= (unsigned int)(x + (y - x) * t + 0.5f) << (8 * k);
    }
    return out;
}

void PcUiBox(const PcUiRect& r, unsigned int fill, unsigned int fill2, bool vertical, float radius, unsigned int line,
             float stroke)
{
    sGfxUiQuad* q = Quad(kGfxUiBox | (vertical ? kGfxUiVertical : 0));
    if (!q)
        return;
    SetBox(q, r);
    q->fill = fill, q->fill2 = fill2, q->line = line, q->radius = radius, q->stroke = stroke;
}

void PcUiImage(const PcUiRect& r, const float uv[4], unsigned int tint, float radius, bool grey)
{
    sGfxUiQuad* q = Quad(kGfxUiImage | (grey ? kGfxUiGrey : 0));
    if (!q)
        return;
    SetBox(q, r);
    q->u0 = uv[0], q->v0 = uv[1], q->u1 = uv[2], q->v1 = uv[3];
    q->fill = q->fill2 = tint, q->radius = radius;
}

void PcUiSlantBox(const PcUiRect& r, unsigned int fill, unsigned int fill2, float skew)
{
    sGfxUiQuad* q = Quad(kGfxUiBox | kGfxUiVertical);
    if (!q)
        return;
    SetBox(q, r);
    q->fill = fill, q->fill2 = fill2, q->skew = skew;
}

void PcUiShadow(const PcUiRect& r, unsigned int colour, float radius, float soft)
{
    sGfxUiQuad* q = Quad(kGfxUiBox);
    if (!q)
        return;
    SetBox(q, r);
    q->fill = q->fill2 = colour, q->radius = radius, q->soft = soft;
}

void PcUiCircle(float cx, float cy, float radius, unsigned int fill, unsigned int line, float stroke)
{
    sGfxUiQuad* q = Quad(kGfxUiCircle);
    if (!q)
        return;
    q->x0 = cx - radius, q->y0 = cy - radius, q->x1 = cx + radius, q->y1 = cy + radius;
    q->fill = q->fill2 = fill, q->line = line, q->stroke = stroke;
}

void PcUiHexagon(float cx, float cy, float radius, unsigned int fill, unsigned int line, float stroke)
{
    sGfxUiQuad* q = Quad(kGfxUiHexagon);
    if (!q)
        return;
    q->x0 = cx - radius, q->y0 = cy - radius * 0.866f, q->x1 = cx + radius, q->y1 = cy + radius * 0.866f;
    q->fill = q->fill2 = fill, q->line = line, q->stroke = stroke;
}

void PcUiPanel(const PcUiRect& r, float alpha)
{
    PcUiBox(r, PcUiAlpha(0xE6604610u, alpha), PcUiAlpha(0xF030200Eu, alpha), true, -20.0f,
            PcUiAlpha(0x52F5D678u, alpha), 2.0f);
    PcUiRect top = {r.x + 2.0f, r.y + 2.0f, r.w - 24.0f, 3.0f};
    PcUiBox(top, PcUiAlpha(0x38FFF0C8u, alpha), PcUiAlpha(0x38FFF0C8u, alpha), false, 0.0f, 0, 0.0f);
}

void PcUiFocusBox(const PcUiRect& r, float t, float shine, bool disabled)
{
    if (t <= 0.0f)
        return;
    unsigned int a = disabled ? 0xFF877D6Fu : 0xFF2C7BFFu, b = disabled ? 0xFF6B6153u : 0xFF1A53F0u;
    PcUiBox(r, PcUiAlpha(a, t), PcUiAlpha(b, t), false, -20.0f, PcUiAlpha(0xE0FFFFFFu, t), 3.0f);
    if (shine > 0.0f && shine < 1.0f) {         // one bright band across it, left to right
        float w = r.h * 0.6f, x = r.x - w + (r.w + 2.0f * w) * shine;
        PcUiRect band = {x, r.y + 3.0f, w, r.h - 6.0f};
        if (band.x < r.x + 3.0f)
            band.w -= r.x + 3.0f - band.x, band.x = r.x + 3.0f;
        if (band.x + band.w > r.x + r.w - 3.0f)
            band.w = r.x + r.w - 3.0f - band.x;
        if (band.w > 0.0f) {
            sGfxUiQuad* q = Quad(kGfxUiBox);
            if (q) {
                SetBox(q, band);
                q->fill = q->fill2 = PcUiAlpha(0x80FFFFFFu, (1.0f - shine) * t);
                q->soft = w * 0.35f, q->skew = 0.35f;
            }
        }
    }
}

float PcUiTextWidth(float size, const char* text)
{
    float s = size / kPcUiFontLine, w = 0.0f;
    for (const unsigned char* c = (const unsigned char*)text; c && *c; c++) {
        const PcUiGlyphInfo* g = PcUiFontGlyph(*c);
        w += g ? g->advance * s : 0.0f;
    }
    return w;
}

namespace {

/** One run of glyphs at (@p x, @p y). */
void Glyphs(float x, float y, float size, unsigned int colour, const char* text, float stroke, float soft)
{
    float s = size / kPcUiFontLine;
    for (const unsigned char* c = (const unsigned char*)text; *c; c++) {
        const PcUiGlyphInfo* g = PcUiFontGlyph(*c);
        if (!g)
            continue;
        if (g->ink) {
            sGfxUiQuad* q = Quad(kGfxUiGlyph);
            if (!q)
                return;
            q->x0 = x + g->x * s, q->y0 = y + g->y * s, q->x1 = q->x0 + g->w * s, q->y1 = q->y0 + g->h * s;
            q->u0 = g->u0, q->v0 = g->v0, q->u1 = g->u1, q->v1 = g->v1;
            q->fill = q->fill2 = q->line = colour;
            q->radius = kPcUiFontSpread * s, q->stroke = stroke, q->soft = soft;
        }
        x += g->advance * s;
    }
}

} // namespace

float PcUiText(float x, float y, float size, unsigned int colour, const char* text, int flags)
{
    if (!text || !*text)
        return 0.0f;
    float w = PcUiTextWidth(size, text);
    int align = flags & 3;
    if (align == kPcUiAlignCentre)
        x -= 0.5f * w;
    else if (align == kPcUiAlignRight)
        x -= w;
    float s = size / kPcUiFontLine;                 // canvas units a source pixel; the field reaches 3 of them
    float bold = (flags & kPcUiBold) ? 0.55f * s : 0.0f;
    if (flags & kPcUiShadow)
        Glyphs(x, y + 1.6f * s, size, PcUiAlpha(0x8C1E0E00u, (colour >> 24) / 255.0f), text, bold + 0.5f * s,
               1.2f * s);
    Glyphs(x, y, size, colour, text, bold, 0.0f);
    return w;
}

namespace {

/** PcUiTextWrap's lines: drawn when @p draw. @return the height */
float Wrap(float x, float y, float width, float size, unsigned int colour, const char* text, int flags, bool draw)
{
    char line[256];
    float lh = size * 1.15f, top = y;
    const char* p = text;
    while (p && *p) {
        int n = 0, cut = 0;
        while (p[n] && p[n] != '\n' && n < (int)sizeof line - 1) {
            memcpy(line, p, n + 1);
            line[n + 1] = 0;
            if (PcUiTextWidth(size, line) > width && cut > 0)
                break;
            if (p[n] == ' ')
                cut = n;
            n++;
        }
        int take = p[n] && p[n] != '\n' && cut > 0 ? cut : n;
        memcpy(line, p, take);
        line[take] = 0;
        if (draw)
            PcUiText(x, y, size, colour, line, flags);
        y += lh;
        p += take;
        while (*p == ' ' || *p == '\n')
            p++;
    }
    return y - top;
}

} // namespace

float PcUiTextWrap(float x, float y, float width, float size, unsigned int colour, const char* text, int flags)
{
    return Wrap(x, y, width, size, colour, text, flags, true);
}

float PcUiTextHeight(float width, float size, const char* text)
{
    return Wrap(0.0f, 0.0f, width, size, 0, text, 0, false);
}

namespace {

/**
 * PcUiGlyph's work: draws (when @p draw) the prompt of @p action at (@p x, centre @p cy), @p h high, as the game's own
 * prompts draw it (round H7: cPCGraphicsMan::promptStrip's choice, so pc/ui and the game's screens agree): the family's
 * icon cell for Xbox, PS4, PS5 and Switch, the bound key's cell for the keyboard (the blank key with the key's name
 * when it has none), the game's button page for ps2; without an atlas (the Linux host) a key cap with the key's name,
 * or the page. @return its width
 */
float Glyph(float x, float cy, float h, int action, float alpha, bool draw)
{
    int device = 0, family = PcPromptFamily(-1, &device), blank = 0, cell = -1;
    float uv[4], pw = 0.0f, ph = 0.0f, aspect = 1.0f;
    if (family == kGfxPromptKeyboard)
        cell = GfxPromptKeyCell(PadValue(action), &blank);
    else if (family != kGfxPromptPS2)
        cell = PadCell(action, device);
    if (cell >= 0 && PcUiFamilyCell(family, cell, uv, &aspect)) {
        float w = h * (aspect < 0.5f ? 0.5f : aspect > 3.0f ? 3.0f : aspect);
        char buf[32];
        const char* name = blank ? KeyName(action, buf, sizeof buf) : 0;
        if (name && PcUiTextWidth(h * 0.42f, name) + h * 0.4f > w)
            w = PcUiTextWidth(h * 0.42f, name) + h * 0.4f;      // the blank key stretched to its name
        sGfxUiQuad* q = draw ? Quad(kGfxUiImage) : 0;
        if (q) {
            q->x0 = x, q->y0 = cy - 0.5f * h, q->x1 = x + w, q->y1 = cy + 0.5f * h;
            q->u0 = uv[0], q->v0 = uv[1], q->u1 = uv[2], q->v1 = uv[3];
            q->fill = q->fill2 = PcUiAlpha(kPcUiWhite, alpha);
        }
        if (name && draw)
            PcUiText(x + 0.5f * w, cy - 0.27f * h, h * 0.42f, PcUiAlpha(kPcUiWhite, alpha), name,
                     kPcUiAlignCentre | kPcUiBold);
        return w;
    }
    if (family == kGfxPromptKeyboard) {             // no key atlas: a key cap with the bound key's name
        char buf[32];
        const char* name = KeyName(action, buf, sizeof buf);
        float ts = h * 0.5f, w = PcUiTextWidth(ts, name) + h * 0.5f;
        w = w < h * 1.1f ? h * 1.1f : w;
        if (draw) {
            PcUiRect base = {x, cy - 0.5f * h, w, h}, cap = {x, cy - 0.5f * h, w, h - h * 0.1f};
            PcUiBox(base, PcUiAlpha(0xFFD8C9A9u, alpha), PcUiAlpha(0xFFD8C9A9u, alpha), false, h * 0.18f, 0, 0.0f);
            PcUiBox(cap, PcUiAlpha(0xFFFBF5E8u, alpha), PcUiAlpha(0xFFFBF5E8u, alpha), false, h * 0.18f, 0, 0.0f);
            PcUiText(x + 0.5f * w, cy - 0.5f * ts - h * 0.08f, ts, PcUiAlpha(0xFF3A2A0Bu, alpha), name,
                     kPcUiAlignCentre | kPcUiBold);
        }
        return w;
    }
    if (!PcUiPageGlyph(action, uv, &pw, &ph))       // the game's own button page
        return 0.0f;
    float gh = action == kPcUiTabPrev || action == kPcUiTabNext ? h * 0.7f : h, gw = gh * pw / ph;
    sGfxUiQuad* q = draw ? Quad(kGfxUiImage) : 0;
    if (q) {
        q->x0 = x, q->y0 = cy - 0.5f * gh, q->x1 = x + gw, q->y1 = cy + 0.5f * gh;
        q->u0 = uv[0], q->v0 = uv[1], q->u1 = uv[2], q->v1 = uv[3];
        q->fill = q->fill2 = PcUiAlpha(kPcUiWhite, alpha);
    }
    return gw;
}

} // namespace

float PcUiGlyph(float x, float cy, float h, int action, float alpha)
{
    return Glyph(x, cy, h, action, alpha, true);
}

float PcUiGlyphWidth(float h, int action)
{
    return Glyph(0.0f, 0.0f, h, action, 1.0f, false);
}

void PcUiSpinner(float cx, float cy, float radius)
{
    PcUiCircle(cx, cy, radius, 0, 0x40FFFFFFu, radius * 0.3f);
    float a0 = PcUiNowMs() * 0.0062832f;            // a turn a second
    for (int k = 0; k < 3; k++) {
        float a = a0 - k * 0.45f, r = radius * 0.85f;
        PcUiCircle(cx + cosf(a) * r, cy + sinf(a) * r, radius * (0.24f - k * 0.04f), PcUiAlpha(0xFF2C7BFFu,
                   1.0f - k * 0.25f), 0, 0.0f);
    }
}

void PcUiPromptBar(const char* help, const int* actions, const char* const* labels, int n)
{
    const float h = 108.0f, y = (float)kGfxUiCanvasHeight - h, mid = y + 0.5f * h - 3.0f;
    PcUiRect fade = {0.0f, y, gWidth, 30.0f}, band = {0.0f, y + 30.0f, gWidth, h - 30.0f};
    PcUiBox(fade, 0x00201403u, 0x9E201403u, true, 0.0f, 0, 0.0f);
    PcUiBox(band, 0x9E201403u, 0xF0201403u, true, 0.0f, 0, 0.0f);
    PcUiRect safe = PcUiSafe();
    float x = safe.x + safe.w;
    const float gh = 36.0f, ts = 27.0f, gap = 30.0f;
    float right = x;
    for (int i = n - 1; i >= 0; i--) {              // right to left
        float tw = PcUiTextWidth(ts, labels[i]) + ts * 0.07f * 2.0f, gw = PcUiGlyphWidth(gh, actions[i]);
        float w = gw + 10.0f + tw, x0 = right - w;
        PcUiGlyph(x0, mid, gh, actions[i], 1.0f);
        PcUiText(x0 + gw + 10.0f, mid - 0.5f * ts - 2.0f, ts, kPcUiWhite, labels[i], kPcUiBold);
        if (gNumHits[gCur] < kMaxHits) {
            Hit& hit = gHits[gCur][gNumHits[gCur]++];
            PcUiRect r = {x0 - 8.0f, mid - 28.0f, w + 16.0f, 56.0f};
            hit.r = r, hit.action = actions[i];
        }
        right = x0 - gap;
    }
    if (help && *help) {
        float most = right - safe.x - 40.0f;
        most = most > gWidth * 0.55f ? gWidth * 0.55f : most;
        if (most < 520.0f) {                        // too narrow beside the prompts (4:3): one line above them
            PcUiRect lift = {0.0f, y - 44.0f, gWidth, 44.0f};
            PcUiBox(lift, 0x00201403u, 0x9E201403u, true, 0.0f, 0, 0.0f);
            PcUiText(safe.x, y - 20.0f, 24.0f, 0xFFF9EED5u, help, kPcUiShadow);
        } else {
            float th = PcUiTextHeight(most, 24.0f, help);
            PcUiTextWrap(safe.x, mid - 0.5f * th - 1.0f, most, 24.0f, 0xFFF9EED5u, help, 0);
        }
    }
}
