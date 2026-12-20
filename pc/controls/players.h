// pc/controls/players.h: the controllers' game side (round C5; see players.cpp). Host build only.
#ifndef PC_CONTROLS_PLAYERS_H
#define PC_CONTROLS_PLAYERS_H
#ifdef __cplusplus
extern "C" {
#endif
struct cFEStateMainMenu;
struct cUIThing;
/** Each main menu frame (hook main_menu_online): no row chosen, so Multi Play is left. */
void PcControlsMainMenu(struct cFEStateMainMenu* state);
/** A main menu row chosen (hook main_menu_select): Multi Play entered when it is the Multi Play row, else left. */
void PcControlsMainMenuSelect(struct cFEStateMainMenu* state, struct cUIThing* widget);
/** game_start: each human's layout and vibration flag from its controller (CONTROLS.md 6.3 rule 8). */
void PcControlsGameStart(void);
#ifdef __cplusplus
}
#endif
#endif /* PC_CONTROLS_PLAYERS_H */
