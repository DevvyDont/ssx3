#ifndef INPUT_INPUT_H
#define INPUT_INPUT_H

// cInput: a player's input: a pad (cInputPad, the raw controller state) and the input map (cInputMap, input/inputmap.h)
// whose compiled statements turn the pad into game input states. cInput_getState / cInput_getValue evaluate one state
// through the map on the pad; cInput::setPad / cInput::setMap install the two. The front end (fe/feinput.h mpInput),
// the menu system (util/menusys.h Input) and the replay player (cPlaybackMan) each hold one. Methods in input/input.
//
// Size 0x8 [R] (cPlaybackMan's cMemMan_alloc(8, "cInput"), next to its 676-byte "cInputPad"; On Tour's is the same).
// Member names are EA's, from SSX On Tour's PSP DWARF ([O]); every retail access through `this` falls on a member
// start (tools/gen/self_offsets.py). [U] how retail code uses the field.

#include "layout.h"
#include "input/inputpad.h"

struct cInputMap;

// The inputs of a rider, as the input maps name them. [O] On Tour's enum eInputStates, whose first 47 are retail's:
// cPlayer::getControlCmd fills each command field from the input of its name. The numbers from 47 on (camera, menus,
// replays) are not checked against retail and left out, but for the menus'.
enum eInputStates {
    kIS_CruiseTurn = 0, kIS_CruiseCrouch = 1, kIS_CruiseBrake = 2, kIS_BoardPress = 3, kIS_BoardPivot = 4,
    kIS_AttackLeft = 5, kIS_AttackRight = 6, kIS_PrewindTurn = 7, kIS_PrewindSpin = 8, kIS_PrewindFlip = 9,
    kIS_AirAdjRotFB = 10, kIS_AirAdjRotLR = 11, kIS_LateSpin = 12, kIS_RailSpin = 13, kIS_Spin = 14, kIS_Flip = 15,
    kIS_WipeoutRecover = 16, kIS_JumpPressed = 17, kIS_JumpHeld = 18, kIS_BoostPressed = 19, kIS_BoostHeld = 20,
    kIS_Tweak = 21, kIS_OllieHeld = 22, kIS_RailBalance = 23, kIS_HandplantBalance = 24, kIS_Handplant = 25,
    kIS_GateAnticipate = 26, kIS_UberGrind1 = 27, kIS_UberGrind2 = 28, kIS_UberGrind3 = 29, kIS_UberGrind4 = 30,
    kIS_Trick1 = 31, kIS_Trick2 = 32, kIS_Trick3 = 33, kIS_Trick4 = 34, kIS_Trick5 = 35, kIS_Trick6 = 36,
    kIS_Trick7 = 37, kIS_Trick8 = 38, kIS_Trick9 = 39, kIS_Trick10 = 40, kIS_Trick11 = 41, kIS_Trick12 = 42,
    kIS_Trick13 = 43, kIS_Trick14 = 44, kIS_Trick15 = 45, kIS_ResetPath = 46,
    kIS_MenuButton = 60,
    kIS_MenuKey = 61,           // [O] its value is a tMenuKeys (util/menusys.h)
    kIS_MenuLeft = 62, kIS_MenuRight = 63, kIS_MenuUp = 64, kIS_MenuDown = 65, kIS_MenuLeftShift = 66,
    kIS_MenuRightShift = 67,
    kIS_FEAdvance = 101,        // (ours: On Tour's cInput::getFEAdvanceState)
    kIS_NISSkip = 111           // [O]; [U] cSSXScriptEngine::Update
};

struct cInput {
    cInputPad* Pad;                 // 0x00 [O]; [U] passed as the pad to cInputMap::getState / getValue
    cInputMap* Map;                 // 0x04 [O]; [U] the map whose statements getState / getValue evaluate

    // [O] cInput(cInputPad * pad, cInputMap * map); [R] inlined after each new "Input" in cSSXApp::initload as the two
    // out-of-line setter calls.
    cInput(cInputPad* inputPad, cInputMap* map) { setPad(inputPad); setMap(map); }

    // Methods bound to their retail symbols by asm labels.
    float getValue(int state) __asm__("cInput_getValue");   // [O] float getValue(eInputStates)
    // With what a button without a modifier stands for, and the map script's arg0 to arg7. Nothing calls them.
    float getValue1(int state, eButtonModifiers modifier, float c0, float c1, float c2, float c3, float c4, float c5,
                    float c6, float c7);
    bool getState1(int state, eButtonModifiers modifier, float c0, float c1, float c2, float c3, float c4, float c5,
                   float c6, float c7);
    void setPad(cInputPad* inputPad);   // [O] void setPad(cInputPad * pad)
    void setMap(cInputMap* map);   // [O] void setMap(cInputMap * map)
    bool isActive() { return Pad && Pad->NumButtons; }
    bool getMenuButtonState() { return getState(kIS_MenuButton); }
    bool getState(int state) __asm__("cInput_getState__FPvi");
};

CHECK_OFFSET(cInput, Pad, 0x00);
CHECK_OFFSET(cInput, Map, 0x04);
CHECK_SIZE(cInput, 0x8);

#endif /* INPUT_INPUT_H */
