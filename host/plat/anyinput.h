/**
 * @file anyinput.h
 * @brief Host platform layer: "any input" for the title screen (round T1, notes/port/TEXT.md). Never compiled by the
 * PS2 build.
 *
 * The PS2's title continues on Start or Cross. With the setting title_any_input (pc/title.cpp) any fresh press does:
 * a key, a gamepad button, a left mouse click, or a scripted button. This module notes such presses, skipping the
 * ones that are Start or Cross themselves (the game takes those on its own), and on request holds Start on a
 * player's samples, so the game's own Start path runs (the menu's sound and animation, the next state).
 *
 * Threads: PlatAnyInputSdlEvent runs on the window's thread, PlatAnyInputSample on the EE thread that samples the
 * pads (the vblank tick), PlatAnyInputTake / PlatAnyInputPressStart on the EE main thread (the title's update).
 *
 * Test hook: SSX3_CLICK_SCRIPT=frame[,frame...] (pad frames, as SSX3_PAD_SCRIPT counts them) pushes a left mouse
 * button press and release through SDL's event queue at those frames (Windows; the headless Linux host has no SDL).
 */
#ifndef HOST_PLAT_ANYINPUT_H
#define HOST_PLAT_ANYINPUT_H
#ifdef __cplusplus
extern "C" {
#endif

/** Notes a key press (not a repeat) or a left mouse button press. Called with every SDL event (plat/window). */
void PlatAnyInputSdlEvent(const void* sdlEvent);

/**
 * Called with each pad sample once it is filled (plat/input, PlatInputSample): notes a fresh press, and sets Start
 * (value 1) while PlatAnyInputPressStart's hold lasts. @p values holds @p count of the 24 values (input.h).
 * @p heldBack: a rebinding's capture holds the inputs back (PlatInputCaptureBegin): nothing is noted, and a key or
 * click seen meanwhile is dropped.
 */
void PlatAnyInputSample(int player, float* values, int count, int heldBack);

/**
 * The player (0 or 1) of a fresh press, other than Start or Cross, since the last call, or -1. Each call also keeps
 * the recording on for the next few samples; presses made while nobody calls are dropped.
 */
int PlatAnyInputTake(void);

/** Holds Start on @p player's next samples, long enough for the game to count one press (cInputPad::update). */
void PlatAnyInputPressStart(int player);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_ANYINPUT_H */
