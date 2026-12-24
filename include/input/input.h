#ifndef INPUT_INPUT_H
#define INPUT_INPUT_H

// cInput: a player's input: a pad (cInputPad, the raw controller state) and the input map (cInputMap, input/inputmap.h)
// whose compiled statements turn the pad into game input states. cInput_getState / cInput_getValue evaluate one state
// through the map on the pad; cInput_setPad / cInput_setMap install the two. The front end (fe/feinput.h mpInput), the
// menu system (util/menusys.h Input) and the replay player (cPlaybackMan) each hold one. Methods in input/input.
//
// Size 0x8 [R] (cPlaybackMan's cMemMan_alloc(8, "cInput"), next to its 676-byte "cInputPad"; On Tour's is the same).
// Member names are EA's, from SSX On Tour's PSP DWARF ([O]); every retail access through `this` falls on a member
// start (tools/gen/self_offsets.py). [U] how retail code uses the field.

#include "layout.h"

struct cInputPad;
struct cInputMap;

struct cInput {
    cInputPad* Pad;                 // 0x00 [O]; [U] passed as the pad to cInputMap_getState / getValue
    cInputMap* Map;                 // 0x04 [O]; [U] the map whose statements getState / getValue evaluate

    // [O] cInput(cInputPad * pad, cInputMap * map); [R] inlined after each new "Input" in cSSXApp::initload as the two
    // out-of-line setter calls.
    cInput(cInputPad* inputPad, cInputMap* map) { setPad(inputPad); setMap(map); }

    // Methods bound to their retail symbols by asm labels.
    float getValue(int state) __asm__("cInput_getValue");   // [O] float getValue(eInputStates)
    float getValue1(int state, int modifier, float config0, float config1, float config2, float config3, float config4,
                    float config5, float config6, float config7) __asm__("cInput_getValue1");
    bool getState1(int state, int modifier, float config0, float config1, float config2, float config3, float config4,
                   float config5, float config6, float config7) __asm__("cInput_getState1");
    void setPad(cInputPad* inputPad) __asm__("cInput_setPad__FPvi");   // [O] void setPad(cInputPad * pad)
    void setMap(cInputMap* map) __asm__("cInput_setMap__FPvi");   // [O] void setMap(cInputMap * map)
    void* getState(int state) __asm__("cInput_getState__FPvi");
};

CHECK_OFFSET(cInput, Pad, 0x00);
CHECK_OFFSET(cInput, Map, 0x04);
CHECK_SIZE(cInput, 0x8);

#endif /* INPUT_INPUT_H */
