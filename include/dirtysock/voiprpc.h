#ifndef DIRTYSOCK_VOIPRPC_H
#define DIRTYSOCK_VOIPRPC_H

// The voice chat's module on the IOP (VOIPF.IRX): it talks to the headset and to the other player's console.

#ifdef __cplusplus
extern "C" {
#endif
void voipRpc_bind(void);
void voipRpc_unbind(void);                          // from now on the calls do nothing
void voipRpc_connect(int address, unsigned short localPort, int remotePort);
void voipRpc_disconnect(void);
void voipRpc_turnVoiceOn(void);
void voipRpc_turnVoiceOff(void);
int voipRpc_getStatusBit0(void);
void voipRpc_getVoiceLevel(int* level, int* maxLevel);
void voipRpc_setVoiceLevel(int level, int maxLevel);
int voipRpc_getStatusWord(void);
#ifdef __cplusplus
}
#endif

#endif // DIRTYSOCK_VOIPRPC_H
