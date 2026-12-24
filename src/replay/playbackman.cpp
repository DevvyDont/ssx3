#include "common.h"
#include "ealib/hlafile.h"
#include "ai/missionrider.h"
#include "ai/ai.h"
#include "main/gameviewman.h"
#include "replay/frame.h"
#include "replay/playbackman.h"
#include "replay/replay.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "input/input.h"
#include "input/inputpad.h"
#include "object/instancenode.h"
#include "bx/bigfile.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "camera/camera.h"
#include "visualfx/avalanche.h"
#include "wscript/wscriptman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/filesys.h"
#include "ealib/mem.h"
#include "ealib/threads.h"
#include "fe/ovstate.h"
#include "libc.h"

//100%
INCLUDE_ASM("replay/playbackman", __12cPlaybackMani);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.


/**
 * Constructs the mission playback manager and opens the playback archive.
 *
 * Builds the embedded replay frame SaveFramePtr (+0x14, its constructor), keeps SSXApp->Game (+0x5C) and its AI
 * (+0x60), clears the state words and sets the current entry (+0x74) and async handle (+0x78) to -1. From player 1's
 * input (AI->Players[0]->Input) it keeps the first word at +0x64 and builds an 8-byte "cInput" (+0x6C)
 * holding a new 0x2A4-byte "cInputPad" block (+0x68) and the input's second word. Finally opens
 * "|data\missions\playback.big" through a new cBigFile (+0x0).
 *
 * @param maxPlaybackFiles  number of playback-file entries cPlaybackMan_initLocation() allocates (cGame
 *                          passes 40)
 */
cPlaybackMan::cPlaybackMan(int maxPlaybackFiles)
{
    cGame* world = SSXApp->Game;
    Game = world;
    cAI* level = world->AI;
    AI = level;
    AsyncFileNum = -1;
    MaxPlaybackFiles = maxPlaybackFiles;
    AsyncHandle = cPlaybackMan::kNoAsyncHandle;
    SaveFrame = 0;
    SaveFrameData = 0;
    CurrentFrame = 0;
    NumPlaybackFiles = 0;
    PlaybackFiles = 0;
    State = 0;
    cInput* playerInput = level->Players[0]->Input;
    cInputMap* map = playerInput->Map;
    RealInputPad = playerInput->Pad;
    InputPad = (cInputPad*)cMemMan_alloc(676, "cInputPad", 0x20000000, 0);
    InputPad->NumButtons = 0;
    cInput* replayStream = new ("cInput", 0x20000000, 0) cInput(InputPad, map);
    Input = replayStream;
    char name[0x100];
    sprintf(name, kPlaybackBigFmt, kPlaybackPath);
    cBigFile* bf = new ("BigFile", 0, 0) cBigFile;
    BigFile = bf;
    bf->open(name, 0);
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", _$_12cPlaybackMan);
#ifdef SKIP_ASM
/**
 * Destroys the playback manager: frees its big file, input pads and location data, then itself if asked.
 *
 * Deletes BigFile (+0x0), deletes the playback input objects at +0x6C and +0x68 (+0x68 is the pad
 * cPlaybackMan_isPauseAI feeds) and purges the location (cPlaybackMan_purgeLocation). Then the saved frame SaveFramePtr
 * (+0x14) is destroyed (its inline destructor) and cGame_purge's delete frees the manager.
 */
cPlaybackMan::~cPlaybackMan()
{
    delete BigFile;
    operator_delete((int*)Input);
    operator_delete((int*)InputPad);
    purgeLocation();
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_update);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

// Gives a playback-file entry a new "PlaybackFile" buffer of size bytes. (The entry passed to an inline function is
// addressed before the call, index first, as retail does; a store straight into PlaybackFiles[i] calls first.)
static inline void allocPackData(tPlaybackFile& entry, int size)
{
    entry.PackData = (char*)operator_new(size, "PlaybackFile", 0x20000000, 0);
}

/**
 * Finishes a pending playback-file load by copying the file into the current entry.
 *
 * When the async request (AsyncHandle) has completed (ASYNCFILE_getstatus() == kASYNCFILE_Done), releases it, copies
 * a non-empty result into a new "PlaybackFile" buffer stored with its size in entries[cur], frees the loaded buffer
 * and sets the handle to kNoAsyncHandle. cPlaybackMan_load starts these loads.
 */
void cPlaybackMan::update()
{
    if (AsyncHandle >= 0 && ASYNCFILE_getstatus(AsyncHandle) == kASYNCFILE_Done) {
        void* data = 0;
        int size = 0;
        ASYNCFILE_release(AsyncHandle, (int*)(&data), &size);
        if (data != 0 && size > 0) {
            allocPackData(PlaybackFiles[AsyncFileNum], size);
            PlaybackFiles[AsyncFileNum].Size = size;
            MEM_copy(PlaybackFiles[AsyncFileNum].PackData, data, size);
            MEM_free(data);
        }
        AsyncHandle = kNoAsyncHandle;
    }
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_initLocation);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
extern "C" void cReplayFrame_clearFrame(cReplayFrame* self);
extern "C" void MEM_fill(void* dst, int c, int n);

/**
 * Prepares the playback manager for a location: frame buffers and one playback-file entry per mission.
 *
 * Copies @p name to Location, resets the counters, allocates the 0x14000-byte "SaveFrameData" buffer and attaches
 * it to the embedded replay frame, allocates the zeroed 0x1C22C-byte "CurrentFrame" block (Version 0xDBAC0101,
 * Buffer.Size 0x1C200) and MaxPlaybackFiles "tPlaybackFile" entries (Id -1, no data), then gives the first
 * cBEMissionInterface_getNumberMissions() entries their mission ids (cBEMissionInterface_getMissionID). The mission count is not
 * checked against the number of entries.
 *
 * @param name  location name (cWScriptMan_setupMissions passes the BE location record + 0x34)
 */
void cPlaybackMan::initLocation(const char* name)
{
    strcpy(Location, name);
    SaveFrame = 0;
    AsyncFileNum = -1;
    AsyncHandle = kNoAsyncHandle;
    SaveFrameData = (char*)operator_new(0x14000, "SaveFrameData", 0, 0);
    SaveFramePtr.clearFrame();
    SaveFramePtr.setBlock(SaveFrameData, 0);
    tPlaybackFrame* frame = (tPlaybackFrame*)cMemMan_alloc(0x1C22C, "CurrentFrame", 0, 0);
    CurrentFrame = frame;
    MEM_fill(frame, 0, 0x1C22C);
    int n = MaxPlaybackFiles;
    frame->Version = 0xDBAC0101;
    frame->Buffer.Size = 0x1C200;
    PlaybackFiles = (tPlaybackFile*)operator_new(n * 12, "tPlaybackFile", 0x20000000, 0);
    for (int i = 0; i < MaxPlaybackFiles; i++) {
        PlaybackFiles[i].Id = 0xFFFFFFFF;
        PlaybackFiles[i].PackData = 0;
        PlaybackFiles[i].Size = 0;
    }
    cBEMissionInterface* iface = (cBEMissionInterface*)cBE::getBE()->getInterface(10);
    NumPlaybackFiles = iface->getNumberMissions();
    for (int j = 0; j < NumPlaybackFiles; j++)
        PlaybackFiles[j].Id = iface->getMissionID(j);
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_purgeLocation);
#ifdef SKIP_ASM
/**
 * Releases everything the current playback location loaded.
 *
 * Cancels the pending async read (+0x78, ASYNCFILE_cancel) and resets the handle to kNoAsyncHandle; frees each playback
 * file's data and clears its state (table +0x58, count +0x50), then the table; frees the frame buffer (+0x4C); clears
 * +0x10 and deletes the input stream (+0x4); clears +0x70 (kIdle). Called by the destructor and by
 * cWScriptMan_setupMissions.
 *
 */
void cPlaybackMan::purgeLocation()
{
    cPlaybackMan* self = this;
    if (self->AsyncHandle != kNoAsyncHandle) {
        ASYNCFILE_cancel(self->AsyncHandle);
        self->AsyncHandle = kNoAsyncHandle;
    }
    if (self->PlaybackFiles != 0) {
        for (int i = 0; i < self->NumPlaybackFiles; i++) {
            if (((void*)(self->PlaybackFiles)[i].PackData) != 0) {
                cMemMan_free(((void*)(self->PlaybackFiles)[i].PackData));
                (self->PlaybackFiles)[i].PackData = 0;
            }
            (self->PlaybackFiles)[i].Size = 0;
        }
        if (self->PlaybackFiles != 0) {
            cMemMan_free(self->PlaybackFiles);
        }
        self->PlaybackFiles = 0;
    }
    if (((void*)self->SaveFrameData) != 0) {
        cMemMan_free(((void*)self->SaveFrameData));
        self->SaveFrameData = 0;
    }
    self->SaveFrame = 0;
    if (((int*)self->CurrentFrame) != 0) {
        operator_delete(((int*)self->CurrentFrame));
        self->CurrentFrame = 0;
    }
    self->State = 0;
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_isLoaded);
#ifdef SKIP_ASM
/**
 * Returns whether playback file @p fileId is ready to use: 1 when it is listed and its load has finished.
 *
 * Looks the id up with cPlaybackMan_findFileById. The file counts as ready when its entry's data pointer (+0x4) is
 * set, or when no async load is pending (handle +0x78 negative), so a failed load also reports ready. An unknown id
 * gives 0.
 *
 * @param fileId  the playback file id
 * @return true when the file is loaded or no load is pending, false otherwise
 */
bool cPlaybackMan::isLoaded(int fileId)
{
    int idx = findFileById(fileId);
    if (idx >= 0) {
        if (PlaybackFiles[idx].PackData != 0)
            return true;
        if (AsyncHandle < 0)
            return true;
    }
    return false;
}
#endif
//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_load);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).



extern "C" int ASYNCFILE_load(char* path, int flags);

/**
 * Starts loading playback file @p key asynchronously; returns 1 when it is already loaded or the load has started.
 *
 * Looks the id up with cPlaybackMan_findFileById. A listed file whose data pointer (PackData) is set needs nothing.
 * Otherwise the entry index becomes the current async file (AsyncFileNum), the path is built with sprintf from the
 * format at cPlaybackMan::fileNameFormat, str_bar_c, kPlaybackPath, the location name (Location) and the file id, and
 * ASYNCFILE_load(path, 0x100) is started; its handle is kept in AsyncHandle (-1 on failure). cPlaybackMan_update
 * copies the finished file into the entry.
 *
 * @param key  the playback file id
 * @return true when loaded or the load started, false for an unknown id or a failed start
 */
bool cPlaybackMan::load(int key)
{
    char path[0x100];
    int idx = findFileById(key);
    if (idx >= 0) {
        if (PlaybackFiles[idx].PackData != 0)
            return true;
        AsyncFileNum = idx;
        AsyncHandle = kNoAsyncHandle;
        int num = kPlaybackPath;
        sprintf(path, cPlaybackMan::fileNameFormat, "|", num, Location, PlaybackFiles[idx].Id);
        int asyncHandle = ASYNCFILE_load(path, 0x100);
        AsyncHandle = asyncHandle;
        if (asyncHandle >= 0)
            return true;
        AsyncHandle = kNoAsyncHandle;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_restart);
#ifdef SKIP_ASM
extern "C" void cPlaybackMan_stop(cPlaybackMan* self);

/**
 * Restarts the playback manager: ends the active playback mode and clears the CurrentFrame buffer.
 *
 * cPlaybackMan_stop ends playback mode 1 or 2; then the words at +0x10 and +0x70 (the mode) are zeroed. If the
 * CurrentFrame buffer at +0x4 exists, its 0x1C22C bytes are cleared and its header rewritten (0xDBAC0101,
 * 0x1C200), as cPlaybackMan_initLocation() does. cGame_resetWorld() and cGame_partialRestart() call it.
 */
void cPlaybackMan::restart()
{
    stop();
    unsigned int* buf = (unsigned int*)CurrentFrame;
    SaveFrame = 0;
    State = 0;
    if (buf != 0) {
        MEM_fill(buf, 0, 0x1C22C);
        buf[0] = 0xDBAC0101;
        buf[1] = 0x1C200;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/playbackman", cPlaybackMan_setupPreview);
#ifdef SKIP_ASM
extern "C" bool cPlaybackMan_setupFile(cPlaybackMan* self, int idx);

/**
 * Loads playback file @p fileId and unpacks it into the current frame, waiting for the load; returns 1 if it holds input.
 *
 * Only while the manager is idle (mode +0x70 == 0) and the id is listed (cPlaybackMan_findFileById): starts the load
 * (cPlaybackMan_load), then blocks until cPlaybackMan_isLoaded reports it ready, running cPlaybackMan_update, SYNCTASK_run(0) and
 * THREAD_yieldticks(1) each pass. cPlaybackMan_setupFile then unpacks the file into the current frame (+0x4). cWScriptMan_previewLocalMission
 * (wscript) calls it before starting a preview.
 *
 * @param fileId  the playback file id
 * @return true when the file was unpacked and its recorded input end (current frame +0xC) is above 0, else false
 */
bool cPlaybackMan::setupPreview(int fileId)
{
    int idx;
    if (State == kIdle && (idx = findFileById(fileId)) >= 0 && load(fileId) != 0) {
        while (isLoaded(fileId) == 0) {
            update();
            SYNCTASK_run(0);
            THREAD_yieldticks(1);
        }
        if (setupFile(idx) != 0) {
            if (CurrentFrame->Buffer.IndexMax > 0)
                return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_reset__FPv);
#ifdef SKIP_ASM
/**
 * Forgets the saved replay frame.
 *
 * Clears the saved-frame flag (+0x10) that cPlaybackMan_saveFrame sets and cPlaybackMan_restoreFrame tests. The mission
 * scripts call it after cPlaybackMan_stop when a local mission is cancelled or quit.
 */
void cPlaybackMan::reset()
{
    SaveFrame = 0;
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_saveFrame);
#ifdef SKIP_ASM
extern "C" void cReplay_saveFrame1(cReplay* self, cReplayFrame* out, tReplayFrameType* src);


/**
 * Saves the replay's current state into the playback manager's frame, once.
 *
 * Unless the saved-frame flag (+0x10) is already set, calls cReplay_saveFrame1 (On Tour cReplay::saveFrame(frame, type)) on
 * Game->Replay (+0x5C, +0x28) with the frame at +0x14 and a type-1 descriptor, then sets the flag.
 */
void cPlaybackMan::saveFrame()
{
    if (SaveFrame == 0) {
        int one = 1;
        tReplayFrameType desc;
        desc.Type = one;
        desc.Highlights = 0;
        desc.Chapter = 0;
        Game->Replay->saveFrame1(&SaveFramePtr, &desc);
        SaveFrame = one;
    }
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_restoreFrame);
#ifdef SKIP_ASM
// cReplay::restoreFrame1 under its C name, taking the saved frame as an untyped pointer.

/**
 * Restores the replay from the playback manager's saved frame, if one was saved.
 *
 * When the saved-frame flag (+0x10) is set, calls cReplay_restoreFrame1 on Game->Replay with the frame at +0x14. The
 * flag stays set (cPlaybackMan_reset clears it).
 *
 * @return nothing meaningful: declared void* in this unit, the body returns no value
 */
void* cPlaybackMan::restoreFrame()
{
    if (SaveFrame) {
        Game->Replay->restoreFrame1(&SaveFramePtr);
    }
#ifdef HOST
    return 0; // retail returns no value here ($v0 holds SaveFrame or restoreFrame1's leftover)
#endif /* HOST */
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/playbackman", cPlaybackMan_startPreview);
#ifdef SKIP_ASM
/**
 * Starts previewing a recorded run: resets the mission riders, saves the replay state and plays the recording.
 *
 * Only in mode 0 (+0x70) with recorded input (input buffer +0x4, end +0xC > 0): purges and reinits the AI's (+0x60)
 * mission riders, saves the replay State into SaveState and sets state 14, saves the frame (cPlaybackMan_saveFrame),
 * rewinds the input buffer (+0x8 = 0), reseeds the AI random generator from the recording (AIsetseed__FPv on buffer +
 * 0x1C214; AI + 0x8 = the word at buffer + 0x1C210), sets mode 1 and switches the chase camera's target
 * (cCamera_switchChaseControllerTargetRider) to the AI's mission rider (+0x70).
 */
void cPlaybackMan::startPreview()
{
    if (State == 0 && CurrentFrame->Buffer.IndexMax > 0) {
        AI->purgeMissionRiders();
        AI->reinitMissionRiders();
        cReplay* replay = Game->Replay;
        replay->SaveState = *(int*)replay;
        replay->setReplayState(14);
        saveFrame();
        CurrentFrame->Buffer.Index = 0;
        AIsetseed(&CurrentFrame->AISeed[0]);
        AI->AITick = CurrentFrame->AITick;
        State = 1;
        cMissionRider* x = AI->MissionRiders[0];
        cRider* targetRider = x;
        Game->ViewMan->PlayerCamera[0]->switchChaseControllerTargetRider(targetRider);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/playbackman", cPlaybackMan_stopPreview);
#ifdef SKIP_ASM
/**
 * Ends a preview: resets the mission riders, restores the replay state and frame, and refocuses the camera.
 *
 * Only in mode 1 (+0x70): purges and reinits the AI's mission riders, restores the replay state from SaveState,
 * restores the frame (cPlaybackMan_restoreFrame), sets mode 0 and switches the chase camera back to the first rider (AI
 * + 0x28).
 */
void cPlaybackMan::stopPreview()
{
    if (State == kPreview) {
        AI->purgeMissionRiders();
        AI->reinitMissionRiders();
        cReplay* replay = Game->Replay;
        replay->setReplayState(replay->SaveState);
        restoreFrame();
        State = 0;
        cRider* targetRider = AI->Riders[0];
        Game->ViewMan->PlayerCamera[0]->switchChaseControllerTargetRider(targetRider);
    }
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_startPerform);
#ifdef SKIP_ASM
/**
 * Starts a performance: saves the replay frame, rewinds the recorded input and sets the playback mode to 2.
 *
 * Calls cPlaybackMan_saveFrame, sets the current frame's input position (+0x8) to 0 and the mode (+0x70) to 2, which
 * cPlaybackMan_stop ends with cPlaybackMan_stopPerform. Unlike cPlaybackMan_startPreview it checks no mode and does not
 * reseed the AI. No retail caller was found.
 */
void cPlaybackMan::startPerform()
{
    saveFrame();
    CurrentFrame->Buffer.Index = 0;
    State = 2;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/playbackman", cPlaybackMan_stopPerform__FPv);
#ifdef SKIP_ASM
/**
 * Ends a performance: restores the saved replay frame and clears the playback mode.
 *
 * Calls cPlaybackMan_restoreFrame, then sets the mode (+0x70) to 0. cPlaybackMan_stop uses it for mode 2.
 */
void cPlaybackMan::stopPerform()
{
    restoreFrame();
    State = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/playbackman", cPlaybackMan_stop);
#ifdef SKIP_ASM
/**
 * Stops whatever the playback manager is doing.
 *
 * State kPreview calls cPlaybackMan_stopPreview, kPerform cPlaybackMan_stopPerform; other states do nothing. Called by
 * cPlaybackMan_restart and the mission scripts.
 */
void cPlaybackMan::stop()
{
    switch (State) {
    case kIdle:
    default:
        break;
    case kPreview:
        stopPreview();
        break;
    case kPerform:
        stopPerform();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_isPauseAI);
#ifdef SKIP_ASM
/**
 * Steps the recorded pad input by one frame and says whether the AI should pause.
 *
 * kPreview (playback): reads one packed frame from CurrentFrame's input buffer (a count byte, then one byte per value,
 * scaled by 1/255) and feeds it to the playback pad (InputPad) with cInputPad_update (On Tour cInputPad::update).
 * kRecord: packs the live pad's button values (RealInputPad) into the buffer the same way and feeds the
 * quantised values to the playback pad. cGame_update pauses the AI while it returns nonzero.
 *
 * @return true when the buffer is exhausted (kPreview) or full (kRecord), else false
 */
// Replay channel step: kPreview plays back one packed frame of axis values, kRecord records one.
// Returns true when the buffer is exhausted (or full), false otherwise.
bool cPlaybackMan::isPauseAI()
{
    float vals[24];
    if (State == kPreview) {
        tPlaybackFrame* buf = CurrentFrame;
        if (buf->Buffer.Index < buf->Buffer.IndexMax) {
            unsigned char* cursor = &buf->Buffer.Buffer[buf->Buffer.Index];
            int n = *cursor++;
            for (int i = 0; i < n; i++)
                vals[i] = *cursor++ * (1.0f / 255.0f);
            CurrentFrame->Buffer.Index += 1 + n;
            InputPad->update(n, vals);
            return false;
        } else {
            return true;
        }
    } else if (State == kRecord) {
        tPlaybackFrame* buf = CurrentFrame;
        if (buf->Buffer.Index < buf->Buffer.Size - 0x18) {
            unsigned char* cursor = &buf->Buffer.Buffer[buf->Buffer.Index];
            int n = RealInputPad->NumButtons;
            *cursor++ = n;
            for (int i = 0; i < n; i++) {
                cInputPad* axes = RealInputPad;
                float axisValue;
                if (i < axes->NumButtons)
                    axisValue = axes->Buttons[i].Value;
                else
                    axisValue = 0.0f;
                *cursor = (int)(axisValue * 255.0f);
                vals[i] = *cursor++ * (1.0f / 255.0f);
            }
            CurrentFrame->Buffer.Index += 1 + n;
            CurrentFrame->Buffer.IndexMax += 1 + n;
            InputPad->update(n, vals);
            return false;
        } else {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_findFileById);
#ifdef SKIP_ASM
/**
 * Returns the index of the playback file whose id is @p id, or -1.
 *
 * Searches the first NumPlaybackFiles (+0x50) 12-byte entries of the playback file table (+0x58), comparing each
 * entry's first word.
 *
 * @param id  the playback file id
 * @return the entry index, or -1 when no entry has that id
 */
int cPlaybackMan::findFileById(int id)
{
    int count = NumPlaybackFiles;
    for (int i = 0; i < count; i++) {
        tPlaybackFile *entries = PlaybackFiles;
        if (((int)entries[i].Id) == id) {
            return i;
        }
    }
    return -1;
}
#endif
//100%
INCLUDE_ASM("replay/playbackman", cPlaybackMan_setupFile);
#ifdef SKIP_ASM
extern "C" int HUFF_decode(void* src, int a, void* dst);

/**
 * Unpacks playback file entry @p idx into the current frame (CurrentFrame), or clears that frame when the file has
 * no data.
 *
 * With data (the entry's PackData) it is decoded into the frame with HUFF_decode and the result is 1. Otherwise the
 * 0x1C22C-byte frame is zeroed, its Version set to 0xDBAC0101 and its input buffer size (Buffer.Size) to 0x1C200, and
 * the result is 0.
 *
 * @param idx  the index in the playback file table (PlaybackFiles)
 * @return true when the file's data was unpacked, false when the frame was reset instead
 */
bool cPlaybackMan::setupFile(int idx)
{
    char* data = PlaybackFiles[idx].PackData;
    if (data != 0) {
        HUFF_decode(data, 0, CurrentFrame);
        return true;
    }
    tPlaybackFrame* buf = CurrentFrame;
    MEM_fill(buf, 0, 0x1C22C);
    buf->Version = 0xDBAC0101;
    buf->Buffer.Size = 0x1C200;
    return false;
}
#endif
