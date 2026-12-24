#ifndef MAIN_STREAMPAUSE_H
#define MAIN_STREAMPAUSE_H
#pragma interface

// cStreamPause: how the game waits for the world streamer. cGame::StreamPause (main/game.h) holds the one instance,
// built by cStreamPause::construct (a cGenericStreamPause). cGame::render asks it StreamFocusRender(stream ready)
// before drawing a frame, cGame::loseFocus asks it Flush(), cGame::purge deletes it.
//
// Real polymorphic classes: no data, the vptr at 0 ([O] SSX On Tour's DWARF: both 4 bytes, the methods below with
// these types). `#pragma interface`: no unit emits their vtables (the equates below bind g++'s names to the retail
// tables). Retail code: unit main/streampause (construct), main/all_in_one_main (cGenericStreamPause's members).
//   cStreamPause_vtbl:        slot 1 ~cStreamPause, slots 2 / 3 __pure_virtual.
//   cGenericStreamPause_vtbl: slot 1 ~cGenericStreamPause, 2 StreamFocusRender, 3 Flush.
// ~cStreamPause is inline: [R] ~cGenericStreamPause stores cStreamPause_vtbl itself; retail's out-of-line copy
// cStreamPause__cStreamPause (main/all_in_one_main.cpp) stays a C function.

#include "bx/memman.h"
#include "vtable.h"

struct cStreamPause {
    // [O] a static member; the label is the project's earlier free-function name (gameload's cGame_load still
    // calls it by that name).
    static cStreamPause* construct() __asm__("cStreamPause_construct__Fv");

    cStreamPause() {}
    virtual ~cStreamPause() {}                                  // slot 1
    virtual bool StreamFocusRender(bool bStreamReady) = 0;      // slot 2
    virtual bool Flush() = 0;                                   // slot 3
};
RETAIL_VTABLE_ALIAS("_vt$12cStreamPause", "cStreamPause_vtbl")

struct cGenericStreamPause : cStreamPause {
    cGenericStreamPause() {}
    virtual ~cGenericStreamPause();                                                          // slot 1
    virtual bool StreamFocusRender(bool bStreamReady) __asm__("cGenericStreamPause_StreamFocusRender"); // slot 2
    virtual bool Flush() __asm__("cGenericStreamPause_Flush__FPv");                          // slot 3
};
RETAIL_VTABLE_ALIAS("_vt$19cGenericStreamPause", "cGenericStreamPause_vtbl")

extern int kNullNameField_main;
extern int kNullNameField_main_word1;
extern void* cStreamPause_vtbl[];

extern "C" void func_00242EB8(int init, int prio);

#endif /* MAIN_STREAMPAUSE_H */
