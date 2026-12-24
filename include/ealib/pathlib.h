#ifndef EALIB_PATHLIB_H
#define EALIB_PATHLIB_H

// EA's library code around pathlib.

struct sPathVoice;
struct tPathPlayer;

#ifdef __cplusplus
extern "C" {
#endif
extern void (*pathxSND_syncCallback)();
extern void (*pathxSND_timerClientId)();
extern void*(*pathxSND_allocHook)(void*, int, int);
extern void*(*pathxSND_freeHook)(void*);
extern void*(*pathxSND_resizeHook)(void*, int);

int PATH_getPlayerMemSize(int n, int maxChunks);
int PATH_getVoiceMonitor(unsigned int pathId);
int PATH_releaseRequest(int pathId, int requestIndex);
int PATH_requestPart(int pathId, int idx, int userHandle);
int PATH_setVoicePosition(int mask, int value);
int PATHI_countVoices(unsigned int mask);
int PATHI_followPath(int id, int start, int vel);
int PATHI_getDebugFlags(void);
int PATHI_getQueuedAmount(char* pathVoice);
int PATHI_pickBranch(int node, int selector);
int PATHI_remapNode(int id, int value);
int PATHI_runEventItems(int n);
int PATHI_selectPlayerById(int id);
int PATHI_serviceEvents(void);
int pathxSND_evictOldestBank(int slotIndex);
int pathxSND_fadeVolume(int idx, int targetVolume, int fadeMs, char busy);
int pathxSND_findBank(int bank, int id);
int pathxSND_findFreePlayer();
int pathxSND_getDryLevel(int idx);
int pathxSND_getFxLevel(int idx);
int pathxSND_getPlayerSize(int n, int maxChunks);
int pathxSND_getRequestPosition(int idx, int sub);
int pathxSND_getStatus(int idx, int* elapsedOut, int* remainingOut);
int pathxSND_getVolume(int idx);
int pathxSND_isBusy(int idx);
int pathxSND_refreshPlayer(int idx, int* outA, int* outB);
int pathxSND_removeBank(int slotIndex, int bankIndex);
int pathxSND_setDryLevel(int idx, int dryLevel);
int pathxSND_setFxLevel(int idx, int effectBus, int sendLevel);
int pathxSND_setPaused(int idx, int reset);
int pathxSND_setVolume(int idx, int volume);
int pathxSND_stop(int idx);
int pathxSND_syncTask();
struct sPathVoice* PATH_closeVoice(unsigned int mask);
unsigned int pathxSND_getTimeMs(void);
void PATH_setLevel(unsigned int mask, signed char val);
void PATH_setPaused(unsigned int mask, unsigned char val);
void PATHI_advanceVoice(int idx);
void PATHI_debugPrintf(const char* fmt, ...);
void PATHI_findLeadingVoice(void);
void PATHI_removeEvent(int idx, int mode);
void PATHI_serviceVoices(void);
void PATHI_setVoiceLevel(void* channel, signed char volume);
void PATHI_setVoiceSendTarget(void* channel, int sendTarget, int arg2, int rampFlag);
void PATHI_skipToBlockEnd(char* base, int n, char* lim);
void PATHI_sortPlayers(void);
void PATHI_startVolumeFade(char* self, int level, int w);
void PATHI_stepDryRamp(struct sPathVoice* pathVoice);
void PATHI_stepSendRamp(struct sPathVoice* pathVoice);
void PATHI_stepVolumeRamp(struct sPathVoice* pathVoice);
void pathxSND_closePlayer(int idx);
void pathxSND_initPlayer(struct tPathPlayer* self);
void pathxSND_refreshAll(int reset);
void pathxSND_releaseHold(int i, int holdTime);
void pathxSND_setPreload(unsigned int idx, int preloadData, int preloadSize);
void pathxSND_shutdown(void);
#ifdef __cplusplus
}
#endif

#endif // EALIB_PATHLIB_H
