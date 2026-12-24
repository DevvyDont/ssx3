#ifndef MAIN_PAUSESTATE_H
#define MAIN_PAUSESTATE_H
#pragma interface

// cPauseState: who holds the game paused. The holders form a stack (a menu over a replay, for example); Flags are those
// of the one on top and say what stands still. Evidence: docs/classes/pausestate.md.

enum tPauseState {
    kPauseState_Init = 0, kPauseState_EventOverlay = 1, kPauseState_Menu = 2, kPauseState_Mission = 3,
    kPauseState_Viewer = 4, kPauseState_PathEditor = 5, kPauseState_PathEditorRecord = 6, kPauseState_ManualCam = 7,
    kPauseState_Replay = 8, kPauseState_AudioComm = 9, kPauseState_NIS = 10, kPauseState_Preview = 11,
    kPauseState_MessageCenter = 12, kPauseState_NetworkError = 13, kPauseState_Num = 14
};

struct cPauseState {
    // What a holder stops (names ours).
    enum {
        kStopAI = 1, kStopWorldObjects = 2, kStopEffects = 4, kStopScripts = 8, kStopWeather = 0x10,
        kStopGameFlow = 0x20
    };

    static unsigned int FlagsTable[kPauseState_Num] __asm__("cPauseState_FlagsTable");
    static unsigned int Flags __asm__("cPauseState_Flags");
    static int StackIdx __asm__("cPauseState_StackIdx");
    static tPauseState Stack[8] __asm__("cPauseState_Stack");

    cPauseState() { StackIdx = 0; set(kPauseState_Init); }

    static void set(tPauseState owner) __asm__("cPauseState_set");  // replaces the top of the stack
    // Neither checks the stack's bounds.
    static void push(tPauseState owner) { Stack[++StackIdx] = owner; Flags = FlagsTable[owner]; }
    static void pop() { Flags = FlagsTable[Stack[--StackIdx]]; }
    static bool isPaused(unsigned int what = kStopAI) { return (Flags & what) != 0; }
    static bool isActive(unsigned int what) { return (Flags & what) == 0; }
};

inline void cPauseState::set(tPauseState owner)
{
    Flags = FlagsTable[owner];
    Stack[StackIdx] = owner;
}

#endif // MAIN_PAUSESTATE_H
