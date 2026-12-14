// pc/ui/uibrowser.cpp: the track browser's pieces (round FE3; pc/ui/uibrowser.h). Host build only.
//
// Moved from the online lobby's track browser (pc/hub/hublobby.cpp, rounds TB and TO) unchanged in what they draw, so
// the Track Packs menu (pc/fe/trackpacks.cpp) shares them.
#include <string.h>

#include "uibrowser.h"

void PcUiGridLayout(const int* items, const int* groups, int n, float width, PcUiGrid* g)
{
    memset(g, 0, sizeof *g);
    float x = 0.0f;
    int line = 0;
    for (int i = 0; i < n && g->heads < kPcUiGridGroups;) {
        int k = 1;                                      // the group's cards
        while (i + k < n && groups[i + k] == groups[i])
            k++;
        float groupW = k * (kPcUiCardW + kPcUiCardGap) - kPcUiCardGap;
        if (x > 0.0f && x + groupW > width)
            line++, x = 0.0f;
        g->headGroup[g->heads] = groups[i], g->headLine[g->heads] = line, g->headX[g->heads] = x;
        float headR = x;
        for (int j = 0; j < k && g->n < kPcUiGridMax; j++) {
            if (x > 0.0f && x + kPcUiCardW > width)     // (a group wider than the grid wraps)
                line++, x = 0.0f;
            g->item[g->n] = items[i + j], g->line[g->n] = line, g->x[g->n] = x;
            if (line == g->headLine[g->heads])
                headR = x + kPcUiCardW;
            g->n++;
            x += kPcUiCardW + kPcUiCardGap;
        }
        g->headW[g->heads] = headR - g->headX[g->heads];
        g->heads++;
        x += kPcUiGroupGap - kPcUiCardGap;
        i += k;
    }
    g->lines = g->n ? line + 1 : 0;
}

int PcUiGridView(const PcUiGrid& g, float height, int* first)
{
    int vis = (int)((height + kPcUiLineGap) / kPcUiGridLineH);
    vis = vis < 1 ? 1 : vis;
    int maxFirst = g.lines > vis ? g.lines - vis : 0;
    *first = *first > maxFirst ? maxFirst : *first < 0 ? 0 : *first;
    return vis;
}

void PcUiGridHeads(const PcUiGrid& g, float gx, float gy, int first, int vis, const char* const* names, float in)
{
    for (int h = 0; h < g.heads; h++) {
        int ln = g.headLine[h] - first;
        if (ln < 0 || ln >= vis)
            continue;
        float hy = gy + ln * kPcUiGridLineH;
        PcUiText(gx + g.headX[h], hy, 22.0f, PcUiAlpha(kPcUiSmall, in), names[g.headGroup[h]], kPcUiBold);
        PcUiRect rule = {gx + g.headX[h], hy + 24.0f, g.headW[h], 2.0f};
        PcUiBox(rule, PcUiAlpha(0x40F5D678u, in), PcUiAlpha(0x08F5D678u, in), false, 0.0f, 0, 0.0f);
    }
}

void PcUiGridHints(float right, float aboveY, float belowY, int first, int maxFirst, bool live, float in)
{
    if (first > 0) {
        PcUiRect hit = {right - 200.0f, aboveY, 200.0f, 40.0f};
        PcUiText(hit.x + hit.w, hit.y + 8.0f, 20.0f, PcUiAlpha(kPcUiSmall, in), "More above", kPcUiAlignRight);
        if (PcUiClicked(hit) && live)
            PcUiPushAction(kPcUiUp);
    }
    if (first < maxFirst) {
        PcUiRect hit = {right - 200.0f, belowY, 200.0f, 34.0f};
        PcUiText(hit.x + hit.w, hit.y + 6.0f, 20.0f, PcUiAlpha(kPcUiSmall, in), "More below", kPcUiAlignRight);
        if (PcUiClicked(hit) && live)
            PcUiPushAction(kPcUiDown);
    }
}

int PcUiGridFollow(int first, int vis, int focusLine)
{
    if (focusLine >= 0 && focusLine < first)
        return focusLine;
    if (focusLine >= first + vis)
        return focusLine - vis + 1;
    return first;
}

PcUiRect PcUiCardDraw(const PcUiRect& r, const PcUiItemState& st, const PcUiCard& c, float in)
{
    float dimmed = c.ok ? 1.0f : 0.5f;
    PcUiRect shown = {r.x, r.y - 6.0f * st.focus, r.w, r.h};
    PcUiPanel(shown, in * dimmed);
    PcUiFocusBox(shown, (c.picked ? 1.0f : st.focus) * in, st.shine, !c.ok);
    PcUiRect pic = {shown.x + 10.0f, shown.y + 10.0f, kPcUiCardW - 20.0f, kPcUiCardW - 20.0f};
    if (c.picture)
        PcUiImage(pic, c.uv, PcUiAlpha(kPcUiWhite, in * dimmed), 0.0f, false);
    else
        PcUiBox(pic, PcUiAlpha(0xFFB0805Au, in), PcUiAlpha(0xFF50301Au, in), true, 0.0f, PcUiAlpha(0xFFFEFBF4u, in),
                3.0f);
    float ts = 22.0f, tw = PcUiTextWidth(ts, c.title), room = kPcUiCardW - 20.0f;
    if (tw > room)                      // a long name ("Perpendiculous") shrinks to the card
        ts = ts * room / tw;
    // round LU (fork issue #78): the name and the line under it sit 6 and 10 units higher than round FE3's, so the
    // line's first letter (and its shadow) clears the panel's cut bottom-left corner (PcUiPanel's 20-unit chamfer:
    // from 20 above the bottom at the left edge); before, its glyphs, 166-177 below the card's top, crossed the cut
    PcUiText(shown.x + 10.0f, shown.y + kPcUiCardW - 8.0f + (22.0f - ts) * 0.5f, ts, PcUiAlpha(kPcUiWhite, in), c.title,
             kPcUiBold);
    if (c.sub && c.sub[0])
        PcUiText(shown.x + 10.0f, shown.y + kPcUiCardW + 12.0f, 17.0f,
                 PcUiAlpha(c.subColour, c.subDims ? in * dimmed : in), c.sub, kPcUiBold);
    return pic;
}

int PcUiFilter(const char* id, const PcUiRect& r, const char* label, const char* value, const char* help, float in)
{
    PcUiItemState st = PcUiItem(id, r, kPcUiFlip, help);
    PcUiRect shown = {r.x, r.y - 4.0f * st.focus, r.w, r.h};
    PcUiBox(shown, PcUiAlpha(0x14FFFFFFu, in), PcUiAlpha(0x14FFFFFFu, in), false, -14.0f, PcUiAlpha(0x30F5D678u, in),
            2.0f);
    PcUiFocusBox(shown, st.focus * in, st.shine, false);
    PcUiText(shown.x + 18.0f, shown.y + 12.0f, 24.0f, PcUiAlpha(kPcUiMuted, in), label, kPcUiBold);
    float vx = shown.x + shown.w - 16.0f;
    PcUiText(vx, shown.y + 12.0f, 24.0f, PcUiAlpha(0xCCFFFFFFu, in), ">", kPcUiAlignRight);
    vx -= 22.0f;
    float vw = PcUiText(vx, shown.y + 12.0f, 24.0f, PcUiAlpha(kPcUiWhite, in), value, kPcUiAlignRight | kPcUiBold);
    PcUiText(vx - vw - 10.0f, shown.y + 12.0f, 24.0f, PcUiAlpha(0xCCFFFFFFu, in), "<", kPcUiAlignRight);
    return st.flip ? st.flip : st.activated ? 1 : 0;
}

int PcUiTabs(float x, float y, const char* const* names, int n, int current, float in)
{
    int clicked = -1;
    float tx = x;
    tx += PcUiGlyph(tx, y + 20.0f, 36.0f, kPcUiTabPrev, in) + 14.0f;
    for (int t = 0; t < n; t++) {
        float tw = PcUiTextWidth(26.0f, names[t]);
        PcUiRect hit = {tx - 6.0f, y - 4.0f, tw + 12.0f, 48.0f};
        if (PcUiClicked(hit) && t != current)
            clicked = t;
        PcUiText(tx, y + 6.0f, 26.0f, PcUiAlpha(t == current ? kPcUiWhite : kPcUiMuted, in), names[t], kPcUiBold);
        if (t == current) {
            PcUiRect line = {tx, y + 40.0f, tw, 4.0f};
            PcUiBox(line, kPcUiOrange, kPcUiOrange, false, 0.0f, 0, 0.0f);
        }
        tx += tw + 24.0f;
    }
    PcUiGlyph(tx - 8.0f, y + 20.0f, 36.0f, kPcUiTabNext, in);
    return clicked;
}

float PcUiPopOutWidth(float minW, const char* title, const char* const* labels, int n)
{
    float pw = minW;
    for (int k = 0; k < n; k++) {       // as wide as its longest button ("Backcountry Showoff") and the title
        // + the button's margins, its slanted corners (14 each) and the focus shift (6): "Slopestyle Showoff"
        // clipped at +80
        float lw = PcUiTextWidth(28.0f, labels[k]) + 116.0f;
        pw = lw > pw ? lw : pw;
    }
    float tw = PcUiTextWidth(26.0f, title) + 48.0f;
    return tw > pw ? tw : pw;
}

PcUiPopOut PcUiPopOutBegin(const PcUiRect& pick, float w, float h, const PcUiRect& sheet, float bottom,
                           const char* title, const char* sub, float in)
{
    PcUiPopOut p;
    PcUiRect to = {pick.x + pick.w + 14.0f, pick.y - 8.0f, w, h};
    if (to.x + to.w > sheet.x + sheet.w - 16.0f)
        to.x = pick.x - 14.0f - w;
    if (to.y + to.h > bottom - 16.0f)
        to.y = bottom - 16.0f - to.h;
    float grow = PcUiAppear("popout", 180.0f), e = 1.0f - (1.0f - grow) * (1.0f - grow) * (1.0f - grow);
    PcUiRect pr = {pick.x + (to.x - pick.x) * e, pick.y + (to.y - pick.y) * e, pick.w + (to.w - pick.w) * e,
                   pick.h + (to.h - pick.h) * e};
    float a = in * (grow < 0.5f ? 0.0f : (grow - 0.5f) * 2.0f);
    PcUiPushLayer("modes");
    PcUiShadow(pr, PcUiAlpha(0x70000000u, in), 0.0f, 24.0f);
    PcUiBox(pr, PcUiAlpha(0xF8604610u, in), PcUiAlpha(0xFA30200Eu, in), true, -16.0f, PcUiAlpha(kPcUiOrange, in),
            2.5f);
    PcUiText(pr.x + 20.0f, pr.y + 16.0f, 26.0f, PcUiAlpha(kPcUiWhite, a), title, kPcUiBold);
    PcUiText(pr.x + 20.0f, pr.y + 50.0f, 18.0f, PcUiAlpha(kPcUiLime, a), sub, kPcUiBold);
    p.to = to, p.now = pr, p.grow = grow, p.a = a;
    return p;
}

PcUiRect PcUiPopOutRow(const PcUiPopOut& p, int k)
{
    PcUiRect b = {p.to.x + 16.0f, p.to.y + 82.0f + k * 66.0f, p.to.w - 32.0f, 56.0f};
    if (p.grow < 1.0f)                  // (the buttons follow the panel as it grows)
        b.x += p.now.x - p.to.x, b.y += p.now.y - p.to.y;
    return b;
}
