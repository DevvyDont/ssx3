// pc/ui/uibrowser.h: the track browser's pieces (round FE3; docs/online/HUB.md section 37, docs/tracks/FE.md section
// 1). Host build only.
//
// The online lobby's track browser (pc/hub/hublobby.cpp, round TB) and the Track Packs menu (pc/fe/trackpacks.cpp,
// round FE3) pick tracks the same way, from these: a sheet with game tabs (L1 / R1, a click), a row of filters (left /
// right flip them), a grid of course cards grouped under headings (a group beside the one before when it fits),
// whole lines scrolled to follow the focus ("More above" / "More below"), and a mode pop-out grown out of the picked
// card. Each piece draws with pc/ui (pc/ui/ui.h) and keeps no state of its own: the screen keeps its tab, filters, the
// grid's first line and the pick.
#ifndef PC_UI_UIBROWSER_H
#define PC_UI_UIBROWSER_H

#include "ui.h"

/** The cards and their lines, canvas units. */
const float kPcUiCardW = 140.0f, kPcUiCardH = 184.0f, kPcUiCardGap = 14.0f, kPcUiGroupGap = 32.0f;
const float kPcUiHeadH = 30.0f, kPcUiLineGap = 12.0f;
/** A grid line's height: the heading's room, the card, the gap. */
const float kPcUiGridLineH = kPcUiHeadH + kPcUiCardH + kPcUiLineGap;

enum { kPcUiGridMax = 64, kPcUiGridGroups = 8 };

/** A grid's layout (PcUiGridLayout): each card's line and x, each group heading's line, x and width. */
struct PcUiGrid {
    int n, heads, lines;
    int item[kPcUiGridMax], line[kPcUiGridMax];     ///< the screen's item of card i (a table row, a track)
    float x[kPcUiGridMax];
    int headGroup[kPcUiGridGroups], headLine[kPcUiGridGroups];
    float headX[kPcUiGridGroups], headW[kPcUiGridGroups];
};

/**
 * Lays out @p n cards @p width wide: card i is the screen's item @p items[i] in group @p groups[i] (0 .. 7), the cards
 * in their groups' order. Each group goes under its heading, beside the one before when the whole group fits, else on
 * the next line; a group wider than the grid wraps.
 */
void PcUiGridLayout(const int* items, const int* groups, int n, float width, PcUiGrid* g);
/**
 * The lines of a grid @p height high that show (at least 1), and @p first (the first line shown) kept in range for
 * @p g's lines. @return the lines shown
 */
int PcUiGridView(const PcUiGrid& g, float height, int* first);
/** The headings of @p g at (@p gx, @p gy), lines @p first .. @p first + @p vis - 1; @p names[group]: its title. */
void PcUiGridHeads(const PcUiGrid& g, float gx, float gy, int first, int vis, const char* const* names, float in);
/**
 * The hints of a scrolled grid, right-aligned at @p right: "More above" at @p aboveY when lines are hidden above,
 * "More below" at @p belowY when lines are hidden below; with @p live a click on one moves the focus a line (the grid
 * follows: PcUiGridFollow).
 */
void PcUiGridHints(float right, float aboveY, float belowY, int first, int maxFirst, bool live, float in);
/** @p first moved so that line @p focusLine (-1: none) shows among @p vis lines. @return the first line */
int PcUiGridFollow(int first, int vis, int focusLine);

/** What a course card shows. */
struct PcUiCard {
    const char* title;          ///< the course's name (shrunk to the card when long: "Perpendiculous")
    const char* sub;            ///< the line under it (the type, the pack, "3 modes")
    unsigned int subColour;     ///< its colour (kPcUiLime; kPcUiAmber: something this PC lacks)
    bool subDims;               ///< the line greys with the card (false: an amber warning stays lit)
    bool picture;               ///< uv is the picture's atlas rect (else an empty framed box)
    float uv[4];
    bool ok;                    ///< false: greyed (the card's item is kPcUiDisabled)
    bool picked;                ///< its pop-out is open: the focus treatment held
};
/**
 * Draws card @p c in @p r (its item's state @p st: the lift and the focus treatment). Register the item first
 * (PcUiItem with @p r). @return its picture's box (for a badge over it)
 */
PcUiRect PcUiCardDraw(const PcUiRect& r, const PcUiItemState& st, const PcUiCard& c, float in);

/**
 * A filter of the browser's filter row: focusable @p id (a Flip item) in @p r, "LABEL  < VALUE >"; left / right, a
 * wheel step, Confirm or a click step it. @return the step (-1, +1), else 0
 */
int PcUiFilter(const char* id, const PcUiRect& r, const char* label, const char* value, const char* help, float in);
/**
 * The game tabs from (@p x, @p y): L1's glyph, the @p n names (@p current white and underlined, the others muted),
 * R1's glyph. @return the tab clicked this frame (not the current one), else -1
 */
int PcUiTabs(float x, float y, const char* const* names, int n, int current, float in);

/** The mode pop-out as it is drawn this frame (PcUiPopOutBegin). */
struct PcUiPopOut {
    PcUiRect to;                ///< where it ends up (beside the card)
    PcUiRect now;               ///< where it is now, growing out of the card
    float grow;                 ///< 0 .. 1 over its first 180 ms
    float a;                    ///< its contents' opacity (they fade in over the growth's second half)
};
/** The pop-out's width: @p minW, or more for its title (26) or its longest of @p n button labels (28). */
float PcUiPopOutWidth(float minW, const char* title, const char* const* labels, int n);
/**
 * Opens the pop-out's layer ("modes") and draws its frame: @p w x @p h, grown out of the picked card @p pick (180 ms,
 * PcUiAppear("popout")), beside it on the right (on the left when it would leave @p sheet, up when it would pass
 * @p bottom), with @p title and the lime @p sub line. Its buttons then go at PcUiPopOutRow; close it with
 * PcUiPopLayer.
 */
PcUiPopOut PcUiPopOutBegin(const PcUiRect& pick, float w, float h, const PcUiRect& sheet, float bottom,
                           const char* title, const char* sub, float in);
/** The pop-out's button @p k (0 the first): 56 high, 66 apart, under the title (following the growth). */
PcUiRect PcUiPopOutRow(const PcUiPopOut& p, int k);
/** The pop-out's height for @p n buttons. */
inline float PcUiPopOutHeight(int n)
{
    return 92.0f + n * 66.0f;
}

#endif /* PC_UI_UIBROWSER_H */
