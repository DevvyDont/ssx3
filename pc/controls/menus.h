// pc/controls/menus.h: round C2, the menus' layout and the held-across-switch idle (docs/port/CONTROLS.md 3, 12).
// Host build only.
//
// The menus read the PS2 layout by position, whatever the player's bindings (south select, north back, west option,
// east misc, the shoulders change tabs, the d-pad and the left stick move; the Menu back button, setting menu_back,
// swaps north and east), and the keyboard's menu keys are fixed: plat/input makes that line beside each sample
// (sPlatPadLine::menu). At the consume (pc/controls/state.cpp, hook pad_line) PcControlsMenus gives the game the menu
// line in menu context; PcControlsMenusIdle, after every filter, keeps a button held across a switch between the
// menus and gameplay at 0 until it is released (no jump on unpause; the Cross that chose Continue never jumps).
// classic = 1: neither runs (the PS2's menus read the line itself).
#ifndef PC_CONTROLS_MENUS_H
#define PC_CONTROLS_MENUS_H

#include "state.h"

#ifdef __cplusplus
extern "C" {
#endif

/** The values the idle watches: the 16 buttons (the PS2's 0..15: the d-pad and L2 / R2 included; not the sticks). */
enum { kPcMenuIdleValues = 16 };

/** One port's idle (PcMenuIdleStep): its last context, and the values held across the switch, not yet released. */
typedef struct PcMenuIdle {
    int started;                    ///< a line was seen (the first one only notes its context)
    int context;                    ///< ePlatInputContext of the last line
    unsigned idle;                  ///< bit v: value v reads 0 until it is released
} PcMenuIdle;

/**
 * The idle's pure step for one consumed line: at a change of @p context every button value held in the new line
 * (> 0) goes idle; an idle value reads 0 until the line has it at 0 (released), then it passes again.
 * @param values the line (written in place), @p count its values. @return the bits of the values set to 0 here
 */
unsigned PcMenuIdleStep(PcMenuIdle* s, int context, float* values, int count);

/** The filter at round C2's place (state.cpp): in menu context the line becomes the menu layout's (side->menu). */
void PcControlsMenus(PcPadLine* pl);

/** The idle, after every filter (a filter that composes the line again from the side data must not undo it). */
void PcControlsMenusIdle(PcPadLine* pl);

#ifdef __cplusplus
}
#endif
#endif /* PC_CONTROLS_MENUS_H */
