#ifndef EALIB_PATHLIB_H
#define EALIB_PATHLIB_H

// EA's Pathfinder, the interactive-music library (src/ealib/path): what the game calls (PATH_), and what the library
// calls of its glue (pathxSND_, sound/pathfinderplat). The inside is in ealib/pathi.h.

struct sPathVoice;
struct PATHFILE;            // ealib/pathi.h
struct tPathPlayer;

// What a voice plays (PATH_status); milliseconds.
typedef struct PATHSTATUS {
    int node;                       // 0x00 -1: none
    int length;                     // 0x04 -1; never filled in
    int beat;                       // 0x08 the first one that was queued with it
    unsigned int nodelength;        // 0x0C
    unsigned int barlength;         // 0x10
    unsigned int beatlength;        // 0x14
    unsigned int left;              // 0x18 of the node
    unsigned int leftofbar;         // 0x1C
    unsigned int leftofbeat;        // 0x20
    int curnode;                    // 0x24 the voice's, which may be queued only; -1: none
    int unk_28;
} PATHSTATUS;

#ifdef __cplusplus
extern "C" {
#endif
extern void (*pathxSND_syncCallback)();
extern void (*pathxSND_timerClientId)();
extern void*(*pathxSND_allocHook)(const char*, int, int);
extern void*(*pathxSND_freeHook)(void*);
extern void*(*pathxSND_resizeHook)(void*, int);

int PATH_getPlayerMemSize(int n, int maxChunks);
int PATH_getVoiceMonitor(unsigned int pathId);
int PATH_releaseRequest(int pathId, int requestIndex);
int PATH_requestPart(int pathId, int idx, int userHandle);
// Opens a voice in mem (PATH_getPlayerMemSize): a player on a stream, or one that plays banks when maxChunks is 0.
int PATH_openVoice(int id, char* name, int queueAhead, void* playOpts, int nrequests, int maxChunks, void* mem,
                   int size);
int PATH_create(struct PATHFILE* file);
int PATH_postEvent(int mask, short prog);
int PATH_setVolume(unsigned int mask, unsigned int val);
int PATH_status(unsigned int id, PATHSTATUS* status);
int PATH_setVoicePosition(int mask, int value);
int pathxSND_addBank(int slotIndex, char* bankName, int bankIndex, int bankHandle);
int pathxSND_evictOldestBank(int slotIndex);
int pathxSND_fadeVolume(int idx, int targetVolume, int fadeMs, char busy);
int pathxSND_findBank(int bank, int id);
int pathxSND_findFreePlayer();
int pathxSND_getDryLevel(int idx);
int pathxSND_getFxLevel(int idx);
int pathxSND_getPlayerSize(int n, int maxChunks);
int pathxSND_getRequestPosition(int idx, int sub);
int pathxSND_getStatus(int idx, int* elapsedOut, int* remainingOut, int unused);
int pathxSND_getVolume(int idx);
int pathxSND_isBusy(int idx);
int pathxSND_play(int idx, int holdTime, char* fileName, unsigned int key, int requestLength, signed char vol,
                  int patchOffset, int purgeFirst);
int pathxSND_refreshPlayer(int idx, int* outA, int* outB);
int pathxSND_removeBank(int slotIndex, int bankIndex);
int pathxSND_setDryLevel(int idx, int dryLevel);
int pathxSND_setFxLevel(int idx, int effectBus, int sendLevel);
int pathxSND_setPaused(int idx, int reset);
int pathxSND_setVolume(int idx, int volume);
int pathxSND_stop(int idx);
int pathxSND_syncTask(int mode, int late);
struct sPathVoice* PATH_closeVoice(int mask);
unsigned int pathxSND_getTimeMs(void);
void PATH_setLevel(unsigned int mask, signed char val);
void PATH_setPaused(unsigned int mask, unsigned char val);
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
