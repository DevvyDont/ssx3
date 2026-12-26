#ifndef INPUT_INPUTPAD_H
#define INPUT_INPUTPAD_H

// cInputPad: one controller's button / axis states as the game reads them (a count, then one tButton per value).
// EA's header: ../source/input/inputpad.h ([P] the preview's inline assert "btn >= 0" files under it).
// Size 0x2A4: [R] cPlaybackMan's ctor allocates cMemMan_alloc(0x2A4, "cInputPad"); [O] On Tour's cInputPad is
// {int NumButtons; tButton Buttons[24]} (0x184 with 1-byte bools; retail's bools are words, tButton 0x1C:
// 4 + 24 x 0x1C = 0x2A4). Retail code: cInputPad::update (unit input/inputpad) writes a value per entry 0x1C apart
// (Value at +0, the flag words at +4 / +8 / +0xC, a counter at +0x18).
// Users here: cPlaybackMan::isPauseAI packs / unpacks the live pad (cPlaybackMan::RealInputPad, view sPbAxes_26CE50:
// count, then 0x1C-byte entries with the value at +0).
//
// Evidence tags: [O] On Tour's DWARF; [P] the preview; [R] the allocation; [U] retail use.

#include "bool32.h"
#include "layout.h"

// A button's modifier: what of the button a Reference / Button node reads (cInputExec::getButton). [O] On Tour's
// enum eButtonModifiers, names and values; [P] preview asserts "DefaultButtonModifier != kButtonModifier_Default";
// [U] buttonToRegister packs 6 (kButtonModifier_Num) per button, compileParseNode replaces kButtonModifier_Default by
// the statement's default, and getButton reads held, pressed, released or repeat for 1 to 4.
enum eButtonModifiers {
    kButtonModifier_Value = 0,
    kButtonModifier_Held = 1,
    kButtonModifier_Pressed = 2,
    kButtonModifier_Released = 3,
    kButtonModifier_Repeat = 4,
    kButtonModifier_Default = 5,
    kButtonModifier_Num = 6
};


struct tButton {
    float Value;                    // 0x00 [O]; [U] cInputPad::update stores the value (swc1); isPauseAI packs it * 255
    bool32 IsPressed;               // 0x04 [O]; [U] cInputPad::update
    bool32 IsReleased;              // 0x08 [O]; [U] cInputPad::update
    bool32 IsHeld;                  // 0x0C [O]; [U] cInputPad::update
    bool32 IsRepeated;              // 0x10 [O]
    int RepeatCount;                // 0x14 [O]
    int DebounceCount;              // 0x18 [O]; [U] cInputPad::update counts it
};

CHECK_OFFSET(tButton, Value, 0x00);
CHECK_OFFSET(tButton, IsPressed, 0x04);
CHECK_OFFSET(tButton, IsReleased, 0x08);
CHECK_OFFSET(tButton, IsHeld, 0x0C);
CHECK_OFFSET(tButton, IsRepeated, 0x10);
CHECK_OFFSET(tButton, RepeatCount, 0x14);
CHECK_OFFSET(tButton, DebounceCount, 0x18);
CHECK_SIZE(tButton, 0x1C);

struct cInputPad {
    int NumButtons;                 // 0x000 [O]; [U] cInputPad::update stores its count; isPauseAI loops to it
    tButton Buttons[24];            // 0x004 [O] MaxButtons = 24; [U] cInputPad::update, isPauseAI

    void update(int n, const float* vals);

    /** A button's value, 0 when the pad has no such button. */
    float getButtonValue(int btn) const { return btn < NumButtons ? Buttons[btn].Value : 0.0f; }
    bool isButtonPressed(int btn) const { return btn < NumButtons ? Buttons[btn].IsPressed : false; }
    bool isButtonReleased(int btn) const { return btn < NumButtons ? Buttons[btn].IsReleased : false; }
    bool isButtonHeld(int btn) const { return btn < NumButtons ? Buttons[btn].IsHeld : false; }
    bool isButtonRepeated(int btn) const { return btn < NumButtons ? Buttons[btn].IsRepeated : false; }
};

CHECK_OFFSET(cInputPad, NumButtons, 0x000);
CHECK_OFFSET(cInputPad, Buttons, 0x004);
CHECK_SIZE(cInputPad, 0x2A4);

#endif /* INPUT_INPUTPAD_H */
