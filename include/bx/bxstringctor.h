#ifndef BX_BXSTRINGCTOR_H
#define BX_BXSTRINGCTOR_H

// bx/bxstringctor.cpp: its functions and data outside a class.

#include "online/onlineevent.h"

struct LobbyApiMsgT;
struct LobbyMan;

extern "C" void _$_Q26online14SetupLockEvent(online_SetupLockEvent* self, int flags);
extern "C" void _$_Q26online16SetupUnlockEvent(online_SetupUnlockEvent* self, int flags);
extern "C" void func_00268CC0(void* self, LobbyApiMsgT* message, LobbyMan* lobbyMan);
extern "C" void func_00268E50(void* self, LobbyApiMsgT* message, LobbyMan* lobbyMan);
extern "C" void func_00268EC8(void* self, void* message, LobbyMan* lobbyMan);

#endif // BX_BXSTRINGCTOR_H
