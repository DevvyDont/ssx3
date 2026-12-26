#ifndef BX_BXSTRINGCTOR_H
#define BX_BXSTRINGCTOR_H

// bx/bxstringctor.cpp: its functions and data outside a class.

#include "online/onlineevent.h"

struct LobbyApiMsgT;
struct LobbyMan;

extern "C" void _$_Q26online14SetupLockEvent(online_SetupLockEvent* self, int flags);
extern "C" void _$_Q26online16SetupUnlockEvent(online_SetupUnlockEvent* self, int flags);
extern "C" void LobbyFunctor_handleStatsReply_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv(void* self,
        LobbyApiMsgT* message, LobbyMan* lobbyMan);
extern "C" void LobbyFunctor_handlePlayerInfoReply_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv(void* self,
        LobbyApiMsgT* message, LobbyMan* lobbyMan);
extern "C" void LobbyFunctor_onmessagesent_invoke__8LobbyManP12LobbyApiRefTP12LobbyApiMsgTPv(void* self, void* message,
        LobbyMan* lobbyMan);

#endif // BX_BXSTRINGCTOR_H
