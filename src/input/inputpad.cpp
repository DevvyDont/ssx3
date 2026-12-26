#include "common.h"
#include "input/inputpad.h"
#include "bx/memnew.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, unsigned int value, int size);
#endif

//100%
INCLUDE_ASM("input/inputpad", update__9cInputPadiPCf);
#ifdef SKIP_ASM
/**
 * Updates one controller's button states from this frame's analogue values.
 *
 * Grows the button count to @p n (new entries cleared with MEM_fill), stores each value and, once a button has
 * settled for 3 updates, sets pressed/released on a change of the held state (value > 0). Held buttons repeat
 * after 0x18 updates and then every 0xC.
 *
 * @param n     the number of buttons (On Tour numbuttons)
 * @param vals  one value per button
 */
void cInputPad::update(int n, const float* vals)
{
    if (NumButtons < n) {
        MEM_fill(&Buttons[NumButtons], 0, (n - NumButtons) * sizeof(tButton));
    }
    NumButtons = n;
    for (int i = 0; i < n; i++) {
        Buttons[i].Value = vals[i];
        if (Buttons[i].DebounceCount < 3) {
            Buttons[i].IsPressed = false;
            Buttons[i].DebounceCount++;
            Buttons[i].IsReleased = false;
        } else {
            int on = Buttons[i].Value > 0.0f;
            if (on == Buttons[i].IsHeld) {
                Buttons[i].IsPressed = false;
                Buttons[i].IsReleased = false;
            } else {
                Buttons[i].IsHeld = on;
                if (on) {
                    Buttons[i].IsPressed = true;
                    Buttons[i].IsReleased = false;
                } else {
                    Buttons[i].IsPressed = false;
                    Buttons[i].IsReleased = true;
                }
                Buttons[i].DebounceCount = 0;
            }
        }
        if (Buttons[i].IsHeld) {
            if (Buttons[i].RepeatCount == 0) {
                Buttons[i].IsRepeated = true;
                Buttons[i].RepeatCount = 0x18;
            } else {
                Buttons[i].RepeatCount--;
                if (Buttons[i].RepeatCount <= 0) {
                    Buttons[i].IsRepeated = true;
                    Buttons[i].RepeatCount = 0xC;
                } else {
                    Buttons[i].IsRepeated = false;
                }
            }
        } else {
            Buttons[i].IsRepeated = false;
            Buttons[i].RepeatCount = 0;
        }
    }
}
#endif
