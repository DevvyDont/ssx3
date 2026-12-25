#include "common.h"
#include "object/instancenode.h"
#include "replay/frame.h"
#include "sound/ssxaudio.h"
#include "main/gameviewman.h"
#include "ui/uiengine.h"
#include "camera/trigger/cameratriggerman.h"
#include "replay/replay.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "pc_hook.h"
#include "input/input.h"
#include "bx/memory.h"
#include "fe/festaterewards.h"
#include "sound/audiointerface.h"
#include "replay/replaycache.h"
#include "ai/ridermetrix.h"
#include "ai/rider.h"
#include "inseq/scriptplayerchannel.h"
#include "ai/player.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "scripter/scanimmgr.h"

//100%
INCLUDE_ASM("replay/replay", cycleReplayCameraAlgorithm__7cReplay);
#ifdef SKIP_ASM
extern "C" void setCurrentReplayCamera__7cReplay(cReplay* self);

/**
 * Steps the replay camera to the next of the 9 (CurrentReplayCamIndex + 1, mod 9) and applies it to every view.
 */
void cReplay::cycleReplayCameraAlgorithm()
{
    CurrentReplayCamIndex = (CurrentReplayCamIndex + 1) % 9;
    setCurrentReplayCamera();
}
#endif

//100%
INCLUDE_ASM("replay/replay", setCurrentReplayCamera__7cReplay);
#ifdef SKIP_ASM
/**
 * Switches every view's chase camera (rider + 0xA8) to replay camera camSubset[CurrentReplayCamIndex].
 *
 * The views are the game's ViewMan list; each switch is cChaseCameraController_switchCamera_ReplayToggle.
 */
void cReplay::setCurrentReplayCamera()
{
    cGameViewMan* viewMan = SSXApp->Game->ViewMan;
    int numPlayers = viewMan->m_uiNumPlayers;
    for (int i = 0; i < numPlayers; i++)
        viewMan->PlayerCamera[i]->ChaseController->switchCamera_ReplayToggle(camSubset[CurrentReplayCamIndex]);
}
#endif

//100%
INCLUDE_ASM("replay/replay", setupReplayCameras__7cReplay);
#ifdef SKIP_ASM
/**
 * Puts the cameras into replay mode: the camera triggers' replay set (cCameraTriggerMan::setReplayTriggers, setReplayTriggers), then the
 * current replay camera.
 */
void cReplay::setupReplayCameras()
{
    gCamTriggerMan.setReplayTriggers();
    setCurrentReplayCamera();
}
#endif

//100%
INCLUDE_ASM("replay/replay", setupGameCamerasOnExitReplay__7cReplay);
#ifdef SKIP_ASM
struct sRiderList_EEA0 {
    int count;
    char* riders[1];
};

/**
 * Gives the cameras back to the game after a replay.
 *
 * Restores the in-game camera triggers, sets each view's current controller to 2 and ends its replay camera
 * (cChaseCameraController::switchCamera_EndReplay), and resets CurrentReplayCamIndex to 0.
 */
void cReplay::setupGameCamerasOnExitReplay()
{
    gCamTriggerMan.setInGameTriggers();
    sRiderList_EEA0* list = (sRiderList_EEA0*)SSXApp->Game->ViewMan;
    int n = list->count;
    int i;
    for (i = 0; i < n; i++) {
        cCamera* camera = (cCamera*)list->riders[i];
        cChaseCameraController* cam = camera->ChaseController;
        camera->setCurrentController(CAMERA_CONTROLLER_CHASE);
        cam->switchCamera_EndReplay();
    }
    CurrentReplayCamIndex = 0;
}
#endif

//100%
INCLUDE_ASM("replay/replay", setupInstantReplayCameras__7cReplay);
#ifdef SKIP_ASM
/**
 * Sets up the instant-replay cameras: installs the replay camera triggers (cCameraTriggerMan::setReplayTriggers, cCameraTriggerMan::
 * setReplayTriggers, on gCamTriggerMan) and steps CurrentInstantReplayCamIndex to the next of 9.
 */
void cReplay::setupInstantReplayCameras()
{
    gCamTriggerMan.setReplayTriggers();
    CurrentInstantReplayCamIndex = (CurrentInstantReplayCamIndex + 1) % 9;
}
#endif

//100%
INCLUDE_ASM("replay/replay", setupGameCamerasOnExitInstantReplay__7cReplay);
#ifdef SKIP_ASM
/**
 * Gives the cameras back to the game after an instant replay.
 *
 * Restores the in-game camera triggers (cCameraTriggerMan::setInGameTriggers on gCamTriggerMan) and sets the current
 * controller of the view manager's first camera (+0x4) to 2. cReplay::stopReplay calls it instead of
 * cReplay::setupGameCamerasOnExitReplay when InstantReplay is set after the save frame is restored.
 */
void cReplay::setupGameCamerasOnExitInstantReplay()
{
    gCamTriggerMan.setInGameTriggers();
    SSXApp->Game->ViewMan->PlayerCamera[0]->setCurrentController(CAMERA_CONTROLLER_CHASE);
}
#endif

//100%
INCLUDE_ASM("replay/replay", __7cReplay);
#ifdef SKIP_ASM
/**
 * Constructs the replay manager.
 *
 * The members are built first: the 16 frames (Frames, cReplayFrame's constructor), FrameList and FreeFrameList
 * (cReplayFrameList's). Then the body resets the two Highlight records (cReplayHighlight::reset), sets the state to
 * 15 (kReplayInit) and clears both InputCache pointers.
 */
cReplay::cReplay()
{
    cReplayHighlight* highlight = Highlight;
    for (int i = 1; i != -1; i--, highlight++) {
        highlight->reset();
    }
    setReplayState(15);
    for (int i = 1; i >= 0; i--) {
        InputCache[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", _$_7cReplay);
#ifdef SKIP_ASM
/**
 * Destroys the replay system: stops any playback, purges it, then destroys its members.
 *
 * Calls stopReplay when State is 1..9, then frameSync (cReplay::frameSync) and purge. The members go after the
 * body: Highlight[2] (+0x494, 0xB4 each; empty destructors, an empty loop), then Frames[16] (+0x2C, 0x38 each) last
 * to first through their virtual destructor (slot 7, flags 0). cGame::purge's delete then frees the manager.
 */
cReplay::~cReplay()
{
    int ok = 0;
    int state = State;
    if (state != 0) {
        ok = state;
        ok = ok < 10;
    }
    if (ok) {
        stopReplay();
    }
    frameSync();
    purge();
}
#endif

//100%
INCLUDE_ASM("replay/replay", init__7cReplay);
#ifdef SKIP_ASM
extern "C" void reset__7cReplay(cReplay* self);

/**
 * Sets up the replay system: allocates its frame blocks, enters the pre-race state and resets.
 *
 * Uses 0x14000-byte blocks, as many as fit in 0xC9800 bytes (10), clears SaveFrameTicks, sets the state to
 * kPreRace (10) and calls cReplay::reset().
 */
void cReplay::init()
{
    FrameBlockSize = 0x14000;
    MaxFrames = 0xC9800 / FrameBlockSize;
    PC_HOOK(replay_frame_blocks, this); // PC: room for an online race's riders in each frame (pc/net/race.cpp)
    SaveFrameTicks = 0;
    int i = 0;
    do {
        ((&Frames[0]))[i].initBlock(FrameBlockSize);
        i++;
    } while (i < MaxFrames);
    setReplayState(10);
    reset();
}
#endif

//100%
INCLUDE_ASM("replay/replay", reset__7cReplay);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
void cReplayCache_reset(void* self) __asm__("reset__12cReplayCache");
void cReplayFrameList_addFrame_view(void* list, void* block) __asm__("cReplayFrameList_addFrame");
extern "C" void MEM_fill(void* dst, int c, int n);


/**
 * Resets the replay for a new race: clears the recording, playback and save state and refills the free frame
 * list.
 *
 * Does nothing in kReplayPaused (14) or kReplayInit (15). Otherwise sets SaveState 15 and State kPreRace
 * (10), zeroes the playback, record and writer fields, resets both input caches (cReplayCache::reset) and
 * highlights (PlayerId 0 / 1, no frame, stats cleared), empties FrameList and FreeFrameList and adds all
 * MaxFrames frames to the free list. With one human player (cAI NumberOfPlayersAllocated == 1) it keeps 3
 * highlights and 3 chapters, else 1 and 0.
 */
void cReplay::reset()
{
    unsigned int st = State - 14;
    bool resettable = !(st < 2);
    if (!resettable) return;
    this->frameSync();
    int i = 0;
    cReplayFrameList* frameList = &FrameList;
    cReplayFrameList* freeList = &FreeFrameList;
    int none = -1;
    SaveState = 15;
    setReplayState(10);
    EndReplay = 0;
    ReplayError = 0;
    ShowError = 0;
    PauseRecord = 0;
    PauseRecordTick = 0;
    PadNum = 0;
    Loaded = 0;
    PlaybackTick = 0;
    RecordTick = 0;
    EndRecordTick = 0;
    PlaybackFrame = 0;
    InstantReplayFrame = 0;
    NextCandidate = 0;
    SaveFrame = 0;
    SkipFrameTicks = 0;
    SkipFrame = 0;
    Cmd = 0;
    AutoReplay = 0;
    InstantReplay = 0;
    StartInstantReplay = 0;
    WriteBlock = 0;
    WriteData = 0;
    WriteTmp = 0;
    WriteSrc = 0;
    WriteSrcSize = 0;
    WriteState = 0;
    WriteSize = 0;
    WriteIndex = 0;
    WriteIndexMax = 0;
    WriteFrame = 0;
    WriteBlockData = 0;
    WriteBlockDataSize = 0;
    WriteCmdFrame = 0;
    WriteCacheSave = 0;
    WriteSaveSize = 0;
    WriteRemaining = 0;
    WriteFrameCount = 0;
    cReplayHighlight* highlight = ((&Highlight[0]));
    char* highlightData = (char*)&Highlight[0].Stats;
    void** pp = (void**)(&InputCache[0]);
    do {
        if (*pp) cReplayCache_reset(*pp);
        highlight->Frame = 0;
        highlight->PlayerId = none;
        MEM_fill(highlightData, 0, 172);
        highlightData += 0xB4;
        pp++;
        highlight->PlayerId = i;
        i++;
        highlight++;
    } while (i < 2);
    frameList->reset();
    freeList->reset();
    for (i = 0; i < MaxFrames; i++) {
        cReplayFrameList_addFrame_view(freeList, &Frames[i]);
    }
    int three = 3;
    CurrentReplayCamIndex = 0;
    CurrentInstantReplayCamIndex = 0;
    if (SSXApp->Game->AI->NumberOfPlayersAllocated == cAI::kOnePlayer) {
        MaxPlayerHighlights = three;
        MaxChapters = three;
    } else {
        MaxPlayerHighlights = 1;
        MaxChapters = 0;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", purge__7cReplay);
#ifdef SKIP_ASM
/**
 * Frees the data block of each of the MaxFrames frames and empties FrameList and FreeFrameList.
 */
void cReplay::purge()
{
    int i;
    for (i = 0; i < MaxFrames; i++) {
        ((&Frames[0]))[i].purgeBlock();
    }
    FrameList.reset();
    FreeFrameList.reset();
}
#endif

//100%
INCLUDE_ASM("replay/replay", frameSync__7cReplay);
#ifdef SKIP_ASM
/**
 * Waits for pending frame transfers: a no-op on the PS2.
 *
 * An empty stub, as in On Tour. cReplay::reset and the destructor ~cReplay call it before touching the frames.
 */
void cReplay::frameSync()
{
}
#endif

//100%
INCLUDE_ASM("replay/replay", cReplay_setReplayState__FPvi);
#ifdef SKIP_ASM
/**
 * Sets the replay state (State, +0x0).
 *
 * @param val  the new state (On Tour tReplayState)
 */
void cReplay::setReplayState(int val)
{
    State = val;
}
#endif

//100%
INCLUDE_ASM("replay/replay", update__7cReplay);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sFrameDesc_F4A8 {
    short type;
    char a;
    char b;
};
// PORT: local views of callees declared with other parameter types later in the unit
// PORT: cReplay_addReplayFrame is mangled with one parameter (__FPv) but is called here
// with (self, block); bind the 2-arg form to the symbol.
extern "C" void updateInput__7cReplayb(void* self, bool a1);
extern "C" void processInput__7cReplay(cReplay* self);
int cInput_getState(void* obj, int id) __asm__("cInput_getState__FPvi");
struct sApp_F4A8 {
    char pad0[0xB0];
    void* players[4];       // 0xB0
};
// PORT: typed view of the app global
extern sApp_F4A8* SSXApp_F4A8 __asm__("SSXApp");


static inline void addFrame_F4A8(cReplay* self, short type)
{
    sFrameDesc_F4A8 desc;
    desc.type = type;
    desc.a = 0;
    desc.b = 0;
    self->addReplayFrame(self->saveReplayFrame((tReplayFrameType*)&desc));
}

/**
 * Runs one frame of the replay state machine: records the race, plays instant replays and drives replay playback (On
 * Tour cReplay::update).
 *
 * Does nothing while paused or uninitialised (kReplayPaused / kReplayInit). Counts ShowError down, clears NextFrame,
 * turns Cmd kReplayCmd_Pause into kPlaybackInput (3) and clears SkipFrame outside states 3 / 4. Then by State:
 * - 11 (kStartRace) moves to 12; 12 and 0 (recording) set state 0 and clear SaveFrame. On EndReplay (ignored once a
 *   replay is Loaded) it cancels the instant-replay and highlight marks, purges idle frames, saves a final full frame
 *   and enters kReplayEnd (13). On StartInstantReplay it starts the replay at InstantReplayFrame and enters
 *   kInstantPlayback (2). Otherwise every 60 ticks without ReplayError it purges idle frames and saves a frame, a
 *   full one (type 1) at tick 0 and every SaveFrameTicks ticks; EndRecordTick (without ReplayError) and RecordTick
 *   advance.
 * - 2 (instant replay) reads input (cReplay::updateInput, updateInput) and runs processInput until PlaybackTick reaches
 *   RecordTick minus 1, then stops the instant replay and falls into recording.
 * - 3 (kPlaybackInput) reads input when the replay pad (PadNum) has button state 0x6B, then processInput.
 * - 9 starts an auto replay (startReplay(0, 0, 1)), enters kGamePlayback (1) and sets AutoReplay; 8 starts a replay
 *   from the beginning and, like 4..7, enters kPlaybackInput.
 * - 10 and 13 do nothing; any other state (1) runs processInput.
 */
// Replay recorder/player: per-frame update of the replay state machine.
void cReplay::update()
{
    int state = State;
    bool ok = !(state == kReplayPaused || state == kReplayInit);
    if (!ok)
        return;
    if (ShowError > 0)
        ShowError--;
    NextFrame = 0;
    if (Cmd == kReplayCmd_Pause)
        setReplayState(kPlaybackInput);
    if (!(State == kPlaybackInput || State == kPlaybackStep))
        SkipFrame = 0;
    switch (State) {
    case kStartRace:
        setReplayState(kStartRace1);
        return;
    case kInstantPlayback:
        if (PlaybackTick < RecordTick - 1) {
            updateInput(false);
            processInput();
            return;
        }
        stopInstantReplay();
    case kGameRecording:
    case kStartRace1:
        setReplayState(kGameRecording);
        SaveFrame = 0;
        if (EndReplay != 0) {
            if (Loaded != 0)
                return;
            cReplay_cancelMarkInstantReplay((this));
            cancelMarkHighlights();
            purgeIdleFrames();
            addFrame_F4A8((this), 1);
            setReplayState(kReplayEnd);
            return;
        }
        if (StartInstantReplay != 0) {
            startReplay(InstantReplayFrame, true, false);
            setReplayState(kInstantPlayback);
            StartInstantReplay = 0;
            InstantReplay = 1;
            return;
        }
        if (ReplayError == 0 && RecordTick % 60 == 0) {
            purgeIdleFrames();
            if (RecordTick == 0 || (SaveFrameTicks != 0 && RecordTick % SaveFrameTicks == 0))
                addFrame_F4A8((this), 1);
            else
                addFrame_F4A8((this), 0);
        }
        if (ReplayError == 0)
            EndRecordTick++;
        RecordTick++;
        return;
    case kPlaybackInput: {
        void* input = SSXApp_F4A8->players[PadNum];
        if (input != 0 && cInput_getState(input, 107))
            updateInput(false);
        processInput();
        return;
    }
    case kStartAutoReplay:
        startReplay(0, false, true);
        setReplayState(kGamePlayback);
        AutoReplay = 1;
        return;
    case kPlaybackLoad:
        startReplay(0, false, false);
    case kPlaybackStep:
    case kPlaybackUpdate:
    case kPlaybackStepUpdate:
    case kPlaybackStart:
        setReplayState(kPlaybackInput);
        return;
    default:
        processInput();
    case kPreRace:
    case kReplayEnd:
        return;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", startRace__7cReplay);
#ifdef SKIP_ASM
/**
 * Marks the race start for the replay: moves the state from kPreRace (10) to kStartRace (11).
 *
 * Any other state is left alone.
 */
void cReplay::startRace()
{
    int replayState = *((int*)this);
    bool ok = !(replayState == kReplayPaused || replayState == kReplayInit);
    if (ok) {
        if (replayState == kPreRace) {
            setReplayState(kStartRace);
        }
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", pushReplaySaveFrame__7cReplay);
#ifdef SKIP_ASM
// PORT: cReplay_addReplayFrame is mangled with one parameter (__FPv) but is called here
// with (self, block); bind the 2-arg form to the symbol.

/**
 * Saves the live game into SaveFrame (a full, type 1 frame) so it can be restored after a replay; does nothing when
 * one is already saved.
 *
 * The frame is also added to the replay (cReplay_addReplayFrame, addReplayFrame).
 */
void cReplay::pushReplaySaveFrame()
{
    if (SaveFrame == 0) {
        tReplayFrameType desc;
        desc.Type = 1;
        desc.Highlights = 0;
        desc.Chapter = 0;
        void* block = saveReplayFrame(&desc);
        SaveFrame = (cReplayFrame*)block;
        addReplayFrame(block);
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", popReplaySaveFrame__7cReplay);
#ifdef SKIP_ASM
/**
 * Restores the live game from SaveFrame and frees that frame, when one was saved.
 */
void cReplay::popReplaySaveFrame()
{
    void* frame = SaveFrame;
    if (frame != 0) {
        restoreReplayFrame(frame);
        freeReplayFrame(SaveFrame);
        SaveFrame = 0;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", setReplayPadNum__7cReplayi);
#ifdef SKIP_ASM
/**
 * Sets the replay's PadNum, the controller whose pad drives the replay controls.
 *
 * @param val  the pad number
 */
void cReplay::setReplayPadNum(int val)
{
    PadNum = val;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/replay", startReplay__7cReplayP12cReplayFramebT2);
#ifdef SKIP_ASM
/**
 * Starts playing back the replay from @p frame, unless the replay is paused (14) or not set up (15).
 *
 * Saves the live game first unless a loaded replay is playing (cReplay::pushReplaySaveFrame), sets state 7
 * (kPlaybackStart), clears Cmd and AutoReplay, stores @p instantReplay, rewinds to @p frame and steps one frame. An
 * instant replay sets up its cameras with cReplay::setupInstantReplayCameras, any other with cReplay::setupReplayCameras. A replay that is
 * neither instant nor automatic also calls the sound bank manager's cSSXAudio::BeginReplayMusic. AutoReplay is cleared even when @p
 * autoReplay is set.
 *
 * @param frame  the frame to start from (On Tour cReplayFrame*)
 * @param instantReplay  nonzero for an instant replay
 * @param autoReplay  nonzero for an automatic (attract) replay; only decides the sound call
 */
void cReplay::startReplay(cReplayFrame* frame, bool instantReplay, bool autoReplay)
{
    int ok = !(State == kReplayPaused || State == kReplayInit);
    if (ok) {
        if (Loaded == 0) {
            pushReplaySaveFrame();
        }
        setReplayState(7);
        Cmd = 0;
        AutoReplay = 0;
        InstantReplay = instantReplay;
        rewind(frame);
        stepFrame(true);
        if (instantReplay) {
            setupInstantReplayCameras();
        } else {
            setupReplayCameras();
        }
        if (instantReplay == 0 && autoReplay == 0) {
            cAudioInterface::bxAudio()->BeginReplayMusic();
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/replay", stopReplay__7cReplay);
#ifdef SKIP_ASM
/**
 * Stops playback, unless the replay is paused (14) or not set up (15).
 *
 * Cancels a marked instant replay, calls the sound bank manager's cSSXAudio::EndReplayMusic unless the replay was automatic or
 * instant, and clears AutoReplay, InstantReplay and StartInstantReplay. Unless a loaded replay is playing, restores
 * the live game (cReplay::popReplaySaveFrame), gives the cameras back and sets state 13 (kReplayEnd) when EndReplay is
 * set, else 0 (kGameRecording). InstantReplay is cleared before it is tested, so cReplay::setupGameCamerasOnExitInstantReplay (the instant-replay
 * camera exit) runs only if restoring the save frame sets InstantReplay again.
 */
void cReplay::stopReplay()
{
    int ok = !(State == kReplayPaused || State == kReplayInit);
    if (ok) {
        cReplay_cancelMarkInstantReplay((this));
        if (AutoReplay == 0 && InstantReplay == 0) {
            cAudioInterface::bxAudio()->EndReplayMusic();
        }
        AutoReplay = 0;
        InstantReplay = 0;
        StartInstantReplay = 0;
        if (Loaded == 0) {
            popReplaySaveFrame();
            if (InstantReplay) {
                setupGameCamerasOnExitInstantReplay();
            } else {
                setupGameCamerasOnExitReplay();
            }
            if (EndReplay) {
                setReplayState(13);
            } else {
                setReplayState(0);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", endReplay__7cReplay);
#ifdef SKIP_ASM
/**
 * Requests the end of the recording: sets EndReplay unless the replay is paused or uninitialised (kReplayPaused /
 * kReplayInit).
 * cReplay::update acts on it.
 */
void cReplay::endReplay()
{
    int curState = State;
    bool ok = !(curState == kReplayPaused || curState == kReplayInit);
    if (ok) {
        EndReplay = 1;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", updateCameraSelect__7cReplay);
#ifdef SKIP_ASM
static inline bool isStateFA78(int* self, int s)
{
    return *self == s;
}

/**
 * Lets the replay viewer change the camera while a replay plays.
 *
 * Only in kPlaybackInput (3). Reads the replay pad (SSXApp's input at +0xB0 + PadNum * 4): input state 0x6C refreshes
 * every game view (cGameViewMan::updateAll). When the current replay camera's algorithm
 * (camSubset[CurrentReplayCamIndex], On Tour camSubset) is CAMERA_ALGORITHM_CHASE_MANUAL (11), any movement on axes
 * 0x30..0x33 (cInput_getValue) refreshes the views too.
 */
void cReplay::updateCameraSelect()
{
    if (!isStateFA78(((int*)this), kPlaybackInput)) {
        return;
    }
    cInput* input = SSXApp->Inputs[(this)->PadNum];
    if (cInput_getState(input, 108) != 0) {
        SSXApp->Game->ViewMan->updateAll();
    }
    if (camSubset[(this)->CurrentReplayCamIndex] != CAMERA_ALGORITHM_CHASE_MANUAL) {
        return;
    }
    if (input->getValue(49) != 0.0f || input->getValue(0x30) != 0.0f ||
        input->getValue(50) != 0.0f || input->getValue(51) != 0.0f) {
        SSXApp->Game->ViewMan->updateAll();
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", updateInput__7cReplayb);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

static inline bool isStateFB88(char* s, int st)
{
    return *(int*)s == st;
}

static inline bool isActiveFB88(char* s)
{
    int st = *(int*)s;
    return st != 0 && st < 10;
}

static inline bool isIdleFB88(char* vvs)
{
    cReplay* vs = (cReplay*)vvs;
    cReplay* s = (cReplay*)vs;
    bool r = false;
    if (isActiveFB88(((char*)s))) r = s->PlaybackTick == s->EndRecordTick;
    return r;
}

static inline bool isIdleNoCamFB88(char* s)
{
    bool r = false;
    if (isActiveFB88(s)) r = *(int*)(s + 0x484) == 0;
    return r;
}

/**
 * Reads the replay menu buttons into the next replay command.
 *
 * Does nothing while a command is pending (Cmd, +0x618). Outside auto and instant replays (+0x61C/+0x620): input 0x6A
 * (SkipFrameTicks = 10, SkipFrame = 0) and 0x6B (counts SkipFrameTicks down and toggles SkipFrame, acting once both are
 * 0) give kReplayCmd_Step, 0x67 kReplayCmd_TogglePause, 0x68 kReplayCmd_NextFrame and 0x69 kReplayCmd_PrevFrame; each
 * gives kReplayCmd_Pause outside kPlaybackInput and none when the playback cursor is already at the end (0x69: at the
 * start). 0x66 stops the replay through cGame (cGame::stopReplay, Cmd kReplayCmd_Stop) when @p debug is set, else
 * queues kReplayCmd_Pause outside kPlaybackInput, and returns false; 0x6C cycles the camera algorithm
 * (cReplay::cycleReplayCameraAlgorithm). Menu sounds go through the front end's sound interface (gUISoundNull when
 * there is none), cUISoundInterface::playSound. Stores the command in Cmd.
 *
 * @param debug  nonzero to stop the replay at once on input 0x66 (On Tour: bool debug)
 * @return true when a command was queued
 */
bool cReplay::updateInput(bool debug)
{
    cReplay* replay = (cReplay*)this;
    cSSXApp* app = SSXApp;
    cUISoundInterface* uiSound = &gUISoundNull;
    cUISoundInterface* cur = app->Game->UI->mpSound;
    if (cur != 0) uiSound = cur;
    if (replay->Cmd != cReplay::kReplayCmd_None) return false;
    int command = cReplay::kReplayCmd_None;
    void* input = (void*)app->Inputs[replay->PadNum];
    if (replay->AutoReplay == 0 && replay->InstantReplay == 0) {
        if (cInput_getState(input, 106)) {
            replay->SkipFrameTicks = 10;
            replay->SkipFrame = 0;
            if (!isStateFB88(((char*)replay), kPlaybackInput)) command = cReplay::kReplayCmd_Pause;
            else command = isIdleFB88(((char*)replay)) ? cReplay::kReplayCmd_None : cReplay::kReplayCmd_Step;
        } else if (cInput_getState(input, 107)) {
            if (replay->SkipFrameTicks > 0) replay->SkipFrameTicks -= 1;
            replay->SkipFrame ^= 1;
            if (replay->SkipFrameTicks <= 0 && replay->SkipFrame == 0) {
                if (!isStateFB88(((char*)replay), kPlaybackInput)) command = cReplay::kReplayCmd_Pause;
                else command = isIdleFB88(((char*)replay)) ? cReplay::kReplayCmd_None : cReplay::kReplayCmd_Step;
            }
        } else if (cInput_getState(input, 103)) {
            if (!isStateFB88(((char*)replay), kPlaybackInput)) command = cReplay::kReplayCmd_Pause;
            else command = isIdleFB88(((char*)replay)) ? cReplay::kReplayCmd_None : cReplay::kReplayCmd_TogglePause;
        } else if (cInput_getState(input, 102)) {
            if (debug) {
                SSXApp->Game->stopReplay();
                replay->Cmd = cReplay::kReplayCmd_Stop;
            } else if (!isStateFB88(((char*)replay), kPlaybackInput)) {
                replay->Cmd = cReplay::kReplayCmd_Pause;
            }
            return false;
        } else if (cInput_getState(input, 104)) {
            if (!isStateFB88(((char*)replay), kPlaybackInput)) command = cReplay::kReplayCmd_Pause;
            else if (!isIdleFB88(((char*)replay))) {
                uiSound->playSound(2);
                command = cReplay::kReplayCmd_NextFrame;
            } else {
                uiSound->playSound(4);
            }
        } else if (cInput_getState(input, 105)) {
            if (isStateFB88(((char*)replay), kPlaybackInput)) {
                if (!isIdleNoCamFB88(((char*)replay))) {
                    uiSound->playSound(2);
                    command = cReplay::kReplayCmd_PrevFrame;
                } else {
                    uiSound->playSound(4);
                }
            } else {
                command = cReplay::kReplayCmd_Pause;
            }
        } else if (cInput_getState(input, 108)) {
            uiSound->playSound(2);
            this->cycleReplayCameraAlgorithm();
        }
    }
    replay->Cmd = command;
    return command != cReplay::kReplayCmd_None;
}
#endif

//100%
INCLUDE_ASM("replay/replay", processInput__7cReplay);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Applies the pending replay-menu command (Cmd, set by updateInput) and clears it (On Tour processInput).
 *
 * - kReplayCmd_Rewind rewinds to the start; kReplayCmd_LastFrame jumps to the last frame; kReplayCmd_PrevFrame goes
 *   back to the previous key frame (to the start of the frame PlaybackTick is in, or the one before when already at a
 *   frame start). Each then steps once with setframe and enters kPlaybackStepUpdate (6) at tick 0, else
 *   kPlaybackUpdate (5).
 * - kReplayCmd_NextFrame: when PlaybackFrame has a next frame, moves to it, steps with setframe and enters
 *   kPlaybackUpdate.
 * - kReplayCmd_Step steps one frame and enters kPlaybackStep (4).
 * - kReplayCmd_TogglePause: kPlaybackInput (3) goes to kGamePlayback (1), any other state to kPlaybackInput.
 * - kReplayCmd_Pause enters kPlaybackInput; kReplayCmd_Stop does nothing.
 * - kReplayCmd_None (and any other value): unless paused (State kPlaybackInput), sets NextFrame and steps one frame.
 *
 * Commands Rewind to NextFrame (1 to 4) also redraw: they switch the first view's chase camera
 * (cChaseCameraController::switchCamera_Chapter on ViewMan's PlayerCamera[0]->ChaseController), call its snapCurrent
 * (virtual slot 4) and update all views (cGameViewMan::updateAll).
 */
void cReplay::processInput()
{
    int redraw = 0;
    switch (Cmd) {
    case kReplayCmd_Rewind:
        rewind(0);
        redraw = 1;
        stepFrame(true);
        if (PlaybackTick == 0) {
            setReplayState(kPlaybackStepUpdate);
        } else {
            setReplayState(kPlaybackUpdate);
        }
        break;
    case kReplayCmd_LastFrame:
        lastFrame();
        redraw = 1;
        stepFrame(true);
        if (PlaybackTick == 0) {
            setReplayState(kPlaybackStepUpdate);
        } else {
            setReplayState(kPlaybackUpdate);
        }
        break;
    case kReplayCmd_PrevFrame: {
        redraw = 1;
        cReplayFrame* frame = (cReplayFrame*)findFrame(PlaybackTick);
        PlaybackFrame = (cReplayFrame*)frame;
        if (PlaybackTick == frame->FrameStartTick) {
            prevFrame();
        } else {
            cReplayFrame* n = frame->Next;
            if (((char*)n) != 0 && n->FrameStartTick == PlaybackTick) {
                prevFrame();
            }
        }
        stepFrame(true);
        if (PlaybackTick == 0) {
            setReplayState(kPlaybackStepUpdate);
        } else {
            setReplayState(kPlaybackUpdate);
        }
        break;
    }
    case kReplayCmd_NextFrame:
        redraw = 1;
        if (PlaybackFrame->Next != 0) {
            nextFrame();
            stepFrame(true);
            setReplayState(kPlaybackUpdate);
        }
        break;
    case kReplayCmd_Step:
        stepFrame(false);
        setReplayState(kPlaybackStep);
        break;
    case kReplayCmd_TogglePause:
        if (State == kPlaybackInput) {
            setReplayState(kGamePlayback);
        } else {
            setReplayState(kPlaybackInput);
        }
        break;
    case kReplayCmd_Pause:
        setReplayState(kPlaybackInput);
        break;
    case kReplayCmd_Stop:
        break;
    default:
        if (State != kPlaybackInput) {
            NextFrame = 1;
            stepFrame(false);
        }
        break;
    }
    Cmd = kReplayCmd_None;
    if (redraw) {
        cGameViewMan* views = SSXApp->Game->ViewMan;
        cChaseCameraController* controller = views->PlayerCamera[0]->ChaseController;
        controller->switchCamera_Chapter();
        controller->snapCurrent();
        views->updateAll();
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", addCache__7cReplay);
#ifdef SKIP_ASM
/**
 * Adds a recorded-input cache to the replay: builds a new cReplayCache in the first free InputCache slot.
 *
 * Checks InputCache[0] and [1] (+0x48C); for the first empty one it allocates 0x10 bytes tagged "ReplayCache"
 * and runs the cache constructor cReplayCache::cReplayCache (which allocates its 0x8000-byte "CmdFrame" buffer and clears
 * its counters). Nothing is allocated when both slots are in use.
 *
 * @return the new cache, or 0 when both slots were already taken
 */
void* cReplay::addCache()
{
    void** slot = (void**)&InputCache;
    for (int i = 0; i < 2; i++, slot++) {
        if (*slot == 0) {
            return *slot = new ("ReplayCache", 0, 0) cReplayCache;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("replay/replay", removeCache__7cReplayP12cReplayCache);
#ifdef SKIP_ASM
/**
 * Removes a rider's input cache: finds @p pCache in InputCache[2], destroys it (cReplayCache::~cReplayCache, flags 3) and clears
 * the slot. A cache that is not registered is left alone.
 *
 * @param pCache  the cReplayCache to remove
 */
void cReplay::removeCache(cReplayCache* pCache)
{
    if (pCache != 0) {
        void** slot = (void**)&InputCache;
        for (int i = 0; i < 2; i++, slot++) {
            if (*slot == pCache) {
                delete (cReplayCache*)(*slot);
                *slot = 0;
                return;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", allocReplayFrame__7cReplay);
#ifdef SKIP_ASM
extern "C" void freeOneReplayFrame__7cReplay(cReplay* self);
extern "C" void* cReplayFrameList_remTail(void* list);


/**
 * Takes a frame off FreeFrameList, first freeing a recorded one (cReplay::freeOneReplayFrame) when the free list is empty.
 *
 * The frame (cReplayFrameList_remTail, the free list's oldest) gets frame type 0, -1 in the words at +0x20, +0x24 and +0x34, and
 * FrameStartTick (+0x30) 0.
 *
 * @return the frame (On Tour cReplayFrame*)
 */
void* cReplay::allocReplayFrame()
{
    void* list = &FreeFrameList;
    if (FreeFrameList.NumFrames <= 0) {
        freeOneReplayFrame();
    }
    cReplayFrame* node = (cReplayFrame*)cReplayFrameList_remTail(list);
    tReplayFrameType desc;
    desc.Type = 0;
    desc.Highlights = 0;
    desc.Chapter = 0;
    node->FrameType = desc;
    node->Ranking[0] = -1;
    node->Ranking[1] = -1;
    node->FrameEndTick = -1;
    node->FrameStartTick = 0;
    return ((void*)node);
}
#endif

//100%
INCLUDE_ASM("replay/replay", freeOneReplayFrame__7cReplay);
#ifdef SKIP_ASM
extern "C" void freeReplayFrame__7cReplayP12cReplayFrame(cReplay* self, void* node);


/**
 * Frees one recorded frame to make room (On Tour freeOneReplayFrame).
 *
 * Walks the frame list from NextCandidate, looking past the candidate for a frame that is neither a highlight nor a
 * chapter (FrameType bytes +0x1E and +0x1F both 0) and is not the newest; it moves NextCandidate past that frame and
 * frees it. When the walk reaches the end it restarts from the oldest frame, once; if nothing qualifies nothing is
 * freed.
 */
void cReplay::freeOneReplayFrame()
{
    cReplay* replay = this;
    int i;
    for (i = 0; i < 2; i++) {
        while (replay->NextCandidate != 0 && replay->NextCandidate->Next != 0
               && replay->NextCandidate->Next->Next != 0) {
            cReplayFrame* n = replay->NextCandidate->Next;
            if (n->FrameType.Chapter == 0) {
                if (n->FrameType.Highlights == 0) {
                    replay->NextCandidate = n->Next;
                    freeReplayFrame(n);
                    return;
                }
            }
            replay->NextCandidate = replay->NextCandidate->Next;
        }
        replay->NextCandidate = replay->FrameList.Tail;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", freeReplayFrame__7cReplayP12cReplayFrame);
#ifdef SKIP_ASM
extern "C" void cReplayFrameList_remFrame(cReplayFrameList* list, void* node);
void cReplayFrameList_addFrame_view(cReplayFrameList* list, void* node) __asm__("cReplayFrameList_addFrame");

/**
 * Gives a frame back: unlinks it from FrameList (cReplayFrameList_remFrame), clears it (cReplayFrame::clearFrame) and adds it to
 * FreeFrameList (cReplayFrameList_addFrame).
 *
 * @param node  the frame (On Tour cReplayFrame*)
 */
void cReplay::freeReplayFrame(cReplayFrame* node)
{
    cReplayFrameList_remFrame(&FrameList, node);
    node->clearFrame();
    cReplayFrameList_addFrame_view(&FreeFrameList, node);
}
#endif

//100%
INCLUDE_ASM("replay/replay", isPauseAI__C7cReplay);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Says whether the AI should hold still for the current replay state.
 *
 * Never while recording or in states 2 and 10-15. Always in 3, 5, 6, 8 and 9. In 1 and 7 when NextFrame is clear or
 * playback has reached EndRecordTick; in 4 only at EndRecordTick.
 *
 * @return 1 to pause the AI, else 0 (On Tour returns bool)
 */
int cReplay::isPauseAI() const
{
    int paused = 0;
    switch (State) {
    case kGameRecording: case kInstantPlayback: case kPreRace: case kStartRace: case kStartRace1: case kReplayEnd:
    case kReplayPaused: case kReplayInit:
        break;
    case kGamePlayback:
    case kPlaybackStart:
        if (NextFrame == 0)
            paused = 1;
        if (PlaybackTick >= EndRecordTick)
            paused = 1;
        break;
    case kPlaybackStep:
        paused = PlaybackTick >= EndRecordTick;
        break;
    case kPlaybackInput: case kPlaybackUpdate: case kPlaybackStepUpdate: case kPlaybackLoad: case kStartAutoReplay:
        paused = 1;
        break;
    }
    return paused;
}
#endif

//100%
INCLUDE_ASM("replay/replay", rewind__7cReplayP12cReplayFrame);
#ifdef SKIP_ASM
/**
 * Moves playback to the start of @p frame, or of the oldest recorded frame when it is null.
 *
 * Clears NextFrame, sets PlaybackFrame, takes PlaybackTick from the frame's FrameStartTick and moves each input cache
 * to it (cReplayCache::moveTo, cReplayCache::moveTo).
 *
 * @param frame  the frame to start from, or 0 for the first
 */
void cReplay::rewind(cReplayFrame* frame)
{
    int i;
    NextFrame = 0;
    if (frame != 0) {
        PlaybackFrame = frame;
    } else {
        PlaybackFrame = FrameList.Tail;
    }
    PlaybackTick = PlaybackFrame->FrameStartTick;
    for (i = 0; i < 2; i++) {
        if (InputCache[i] != 0) {
            InputCache[i]->moveTo(PlaybackTick);
        }
    }
    PC_HOOK(replay_caches_move, this); // PC: the online humans' own caches too (pc/net/race.cpp)
}
#endif

//100%
INCLUDE_ASM("replay/replay", lastFrame__7cReplay);
#ifdef SKIP_ASM
/**
 * Moves the playback cursor to the newest recorded frame: clears NextFrame, PlaybackFrame = the frame containing tick
 * 100000000, PlaybackTick = its FrameStartTick, and every input cache moves there (cReplayCache::moveTo,
 * cReplayCache::moveTo).
 */
void cReplay::lastFrame()
{
    int i;
    NextFrame = 0;
    cReplayFrame* frame = (cReplayFrame*)findFrame(100000000);
    PlaybackFrame = frame;
    PlaybackTick = frame->FrameStartTick;
    for (i = 0; i < 2; i++) {
        if (InputCache[i] != 0) {
            InputCache[i]->moveTo(PlaybackTick);
        }
    }
    PC_HOOK(replay_caches_move, this); // PC: the online humans' own caches too (pc/net/race.cpp)
}
#endif

//100%
INCLUDE_ASM("replay/replay", stepFrame__7cReplayb);
#ifdef SKIP_ASM
/**
 * Advances playback by one tick, or (@p reset) jumps to the frame holding PlaybackTick and restores it.
 *
 * With @p reset, PlaybackFrame becomes the frame for PlaybackTick (cReplay::findFrame); SaveFrame is skipped (its +0x18
 * link); PlaybackTick moves to that frame's start, the input caches follow and the frame is restored. Otherwise the
 * tick advances until EndRecordTick: there an automatic replay rewinds, steps, switches the first view's chase camera
 * to its chapter camera (slot 4 of its controller) and updates every view; any other replay stops at EndRecordTick in
 * state 3 (kPlaybackInput).
 *
 * @param reset  nonzero to jump to and restore the frame for PlaybackTick (On Tour bool setframe)
 */
void cReplay::stepFrame(bool reset)
{
    int i;
    if (reset) {
        PlaybackFrame = (cReplayFrame*)findFrame(PlaybackTick);
    }
    cReplayFrame* frame = PlaybackFrame;
    if (((void*)frame) != 0 && ((void*)frame) == (void*)SaveFrame) {
        PlaybackFrame = (cReplayFrame*)(frame->Prev);
    }
    if (reset) {
        PlaybackTick = PlaybackFrame->FrameStartTick;
        for (i = 0; i < 2; i++) {
            if (InputCache[i] != 0) {
                InputCache[i]->moveTo(PlaybackTick);
            }
        }
        PC_HOOK(replay_caches_move, this); // PC: the online humans' own caches too (pc/net/race.cpp)
        restoreReplayFrame(PlaybackFrame);
        return;
    }
    if (PlaybackTick >= EndRecordTick) {
        if (AutoReplay != 0) {
            rewind(0);
            stepFrame(true);
            cGameViewMan* views = SSXApp->Game->ViewMan;
            cChaseCameraController* controller = views->PlayerCamera[0]->ChaseController;
            controller->switchCamera_Chapter();
            controller->snapCurrent();
            views->updateAll();
        } else {
            PlaybackTick = EndRecordTick;
            setReplayState(3);
        }
    } else {
        PlaybackTick++;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", purgeIdleFrames__7cReplay);
#ifdef SKIP_ASM
/**
 * Frees every recorded frame that carries nothing: plain frames (FrameType.Type 0) that are not marked as a highlight
 * or a chapter (bytes +0x1E and +0x1F both 0).
 */
void cReplay::purgeIdleFrames()
{
    cReplayFrame* node = FrameList.Tail;
    while (node != 0) {
        cReplayFrame* next = node->Next;
        if (node->FrameType.Type != 0) {
        } else if (node->FrameType.Chapter != 0) {
        } else if (node->FrameType.Highlights != 0) {
        } else {
            freeReplayFrame(node);
        }
        node = next;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", beginMarkInstantReplay__7cReplayPC11tRiderStats);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body).
 *
 * cReplay::eventJump and cReplay::eventWScript call it where an instant-replay mark would begin;
 * cReplay::endMarkInstantReplay and cReplay_cancelMarkInstantReplay do the real work.
 *
 * @param stats  the rider's stats ([O] const tRiderStats* stats; unused)
 */
void cReplay::beginMarkInstantReplay(const tRiderStats* stats)
{
}
#endif

//100%
INCLUDE_ASM("replay/replay", endMarkInstantReplay__7cReplayPC11tRiderStatsb);
#ifdef SKIP_ASM
extern "C" void startInstantReplay__7cReplay(cReplay* self);

/**
 * Finishes marking an instant replay after a landing or wipeout (On Tour endMarkInstantReplay(const tRiderStats*
 * stats, bool land)).
 *
 * Only when a mark is open (InstantReplayFrame) and exactly one player is allocated (cAI NumberOfPlayersAllocated, AI
 * + 0x7C): compares a stats counter with its value when the mark began (InstantReplayStats), the int at +0x9C for a
 * landing or +0xA4 for a wipeout. A gain of 1000 or more starts the instant replay; otherwise the mark is dropped
 * (InstantReplayFrame = 0).
 *
 * @param stats  the rider's stats ([O] stats)
 * @param land  non-zero for a landing, 0 for a wipeout ([O] land)
 */
void cReplay::endMarkInstantReplay(const tRiderStats* stats, bool land)
{
    if (InstantReplayFrame == 0) {
        return;
    }
    if (SSXApp->Game->AI->NumberOfPlayersAllocated != cAI::kOnePlayer) {
        return;
    }
    int now;
    int start;
    if (land != 0) {
        now = stats->TotalPoints;
        start = InstantReplayStats.TotalPoints;
    } else {
        now = stats->TotalPointsLostToWipeouts;
        start = InstantReplayStats.TotalPointsLostToWipeouts;
    }
    now -= start;
    if (now >= 1000) {
        startInstantReplay();
    } else {
        InstantReplayFrame = 0;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", cReplay_cancelMarkInstantReplay);
#ifdef SKIP_ASM

/**
 * Drops a marked instant replay (InstantReplayFrame) when the AI manager's +0x7C word is 1.
 */
// FAKEMATCH: the clear is written as three identical arms on the sign of v (`if (v > 0) {*on = 0;} else if (v < 0)
// {*on = 0;} else {*on = 0;}`), which keeps v a global pseudo with priority over self; plain form 97.92%.
// Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern "C" void cReplay_cancelMarkInstantReplay(cReplay* self)
{
    int* on = (int*)&self->InstantReplayFrame;
    int markFrame = *on;
    if (markFrame != 0) {
        int x = SSXApp->Game->AI->NumberOfPlayersAllocated;
        if (x == 1) {
            if (markFrame > 0) {
                *on = 0;
            } else if (markFrame < 0) {
                *on = 0;
            } else {
                *on = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", startInstantReplay__7cReplay);
#ifdef SKIP_ASM
/**
 * Requests an instant replay: sets StartInstantReplay unless one is already playing (InstantReplay). cReplay::update
 * starts it.
 */
void cReplay::startInstantReplay()
{
    if (InstantReplay == 0) {
        StartInstantReplay = 1;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", stopInstantReplay__7cReplay);
#ifdef SKIP_ASM
/**
 * Stops a playing instant replay: stopReplay, then resets the HUD effects of player 0's rider metrix
 * (cRiderMetrix::resetHUDfx on Players[0] + 0x18, then + 0x790). Does nothing when no instant replay is playing.
 */
void cReplay::stopInstantReplay()
{
    if (InstantReplay != 0) {
        stopReplay();
        SSXApp->Game->AI->Players[0]->mMetrix->resetHUDfx();
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", startAutoReplay__7cReplay);
#ifdef SKIP_ASM
/**
 * Switches to kStartAutoReplay unless an automatic replay is already on or the state is already kStartAutoReplay.
 */
void cReplay::startAutoReplay()
{
    if (AutoReplay == 0 && *(int*)this != kStartAutoReplay) {
        setReplayState(kStartAutoReplay);
    }
}
#endif


//100%
INCLUDE_ASM("replay/replay", stopAutoReplay__7cReplay);
#ifdef SKIP_ASM
/**
 * Stops an auto replay and puts the replay into the kReplayEnd state (13).
 *
 * When AutoReplay (+0x61C) is set it first calls cReplay::stopReplay (probably stopReplay: it clears AutoReplay,
 * InstantReplay and StartInstantReplay and, unless Loaded, restores the saved frame). The state is then set
 * to 13 either way, overriding the one cReplay::stopReplay chose.
 */
void cReplay::stopAutoReplay()
{
    if (AutoReplay != 0) {
        stopReplay();
    }
    setReplayState(13);
}
#endif

//100%
INCLUDE_ASM("replay/replay", findPlayerId);
#ifdef SKIP_ASM
// The race's AI manager (an inline call: retail reloads SSXApp->Game->AI for each use).
static inline cAI* replayAI()
{
    return SSXApp->Game->AI;
}

/**
 * Finds the AI rider slot that belongs to a given player id.
 *
 * Walks SSXApp->Game->AI's Players (NumberOfPlayersAllocated of them) and asks each player's rider (its cRider base)
 * for its
 * AI index (cRider::getAIIndex, vtable slot 7). The cReplay event recorders (cReplay::eventJump, _eventLand,
 * _eventWipeout, _eventReset, _eventWScript, _eventChapter) use it to file events per rider.
 *
 * The replay keeps highlights for two players (cReplay::Highlight[2]). The host's online races seat up to 6 humans
 * (cAI::Players, docs/online/DESIGN.md section 6): there the players past those two get -1, no highlights.
 *
 * @param id  the player id to look for
 * @return the rider index, or -1 when no rider has that id
 */
extern "C" int findPlayerId(int id)
{
    int i;
    for (i = 0; i < replayAI()->NumberOfPlayersAllocated; i++) {
        if (replayAI()->Players[i]->getAIIndex() == id) {
#ifdef HOST
            const cReplay* replay = 0;      // (C++98: no sizeof of a member by name)
            if (i >= (int)(sizeof replay->Highlight / sizeof replay->Highlight[0]))
                return -1;                  // past the replay's two players (the host's online races)
#endif /* HOST */
            return i;
        }
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/replay", eventJump__7cReplayiRC11tRiderStats);
#ifdef SKIP_ASM
/**
 * Records a rider's jump while recording (On Tour eventJump(int rider, const tRiderStats& stats)).
 *
 * Ignored during auto or instant replays, after ReplayError or EndReplay, or outside kGameRecording. Otherwise, for a
 * rider that is a player (findPlayerId, findPlayerId), begins a highlight mark for that player (cReplay::beginMarkHighlight) and
 * an instant-replay mark (cReplay::beginMarkInstantReplay).
 *
 * @param key  the rider index (On Tour rider)
 * @param stats  the rider's stats ([O] const tRiderStats& stats)
 */
void cReplay::eventJump(int key, const tRiderStats& stats)
{
    if (AutoReplay == 0 && InstantReplay == 0 &&
        ReplayError == 0 && EndReplay == 0 &&
        State == 0) {
        int slot = findPlayerId(key);
        if (slot >= 0) {
            beginMarkHighlight(slot, &stats);
            beginMarkInstantReplay(&stats);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/replay", eventLand__7cReplayiRC11tRiderStats);
#ifdef SKIP_ASM
/**
 * Records a rider's landing while recording (On Tour eventLand(int rider, const tRiderStats& stats)).
 *
 * Ignored during auto or instant replays or outside kGameRecording. For a player rider (findPlayerId) ends the
 * highlight mark as a landing (cReplay::endMarkHighlight with land 1) and ends the instant-replay mark
 * (cReplay::endMarkInstantReplay with land 1).
 *
 * @param key  the rider index (On Tour rider)
 * @param stats  the rider's stats ([O] const tRiderStats& stats)
 */
void cReplay::eventLand(int key, const tRiderStats& stats)
{
    if (AutoReplay == 0 && InstantReplay == 0 &&
        State == 0) {
        int slot = findPlayerId(key);
        if (slot >= 0) {
            endMarkHighlight(slot, &stats, true);
            endMarkInstantReplay(&stats, true);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/replay", eventWipeout__7cReplayiRC11tRiderStats);
#ifdef SKIP_ASM
/**
 * Records a rider's wipeout while recording (On Tour eventWipeout(int rider, const tRiderStats& stats)).
 *
 * Ignored during auto or instant replays or outside kGameRecording. For a player rider (findPlayerId) ends the
 * highlight mark as a wipeout (cReplay::endMarkHighlight with land 0) and ends the instant-replay mark
 * (cReplay::endMarkInstantReplay with land 0).
 *
 * @param key  the rider index (On Tour rider)
 * @param stats  the rider's stats ([O] const tRiderStats& stats)
 */
void cReplay::eventWipeout(int key, const tRiderStats& stats)
{
    if (AutoReplay == 0 && InstantReplay == 0 &&
        State == 0) {
        int slot = findPlayerId(key);
        if (slot >= 0) {
            endMarkHighlight(slot, &stats, false);
            endMarkInstantReplay(&stats, false);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/replay", eventReset__7cReplayi);
#ifdef SKIP_ASM
struct sRcSlots;
extern "C" void cancelMarkHighlight__7cReplayi(cReplay* self, int i);

/**
 * Records a rider's reset during live recording: cancels that rider's marked highlight and any marked instant replay.
 *
 * Only while recording (state 0) outside automatic and instant replays, and when findPlayerId (findPlayerId) finds
 * the rider.
 *
 * @param key  the rider (On Tour int rider)
 */
void cReplay::eventReset(int key)
{
    if (AutoReplay == 0 && InstantReplay == 0 &&
        State == 0) {
        int slot = findPlayerId(key);
        if (slot >= 0) {
            cancelMarkHighlight(slot);
            cReplay_cancelMarkInstantReplay(this);
        }
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", eventWScript__7cReplayii);
#ifdef SKIP_ASM
/**
 * Handles a world-script replay command for a rider while recording (On Tour eventWScript(int rider, int cmd)).
 *
 * Ignored during auto or instant replays, after ReplayError or EndReplay, or outside kGameRecording. For a player
 * rider (findPlayerId) it takes the rider's stats (mMetrix->Totals of cAI Riders[rider]): command 0
 * begins an instant-replay mark (cReplay::beginMarkInstantReplay), command 1 begins a highlight mark (cReplay::beginMarkHighlight); others are
 * ignored.
 *
 * @param key  the rider index (On Tour rider)
 * @param mode  the command, 0 or 1 (On Tour cmd)
 */
void cReplay::eventWScript(int key, int mode)
{
    if (AutoReplay == 0 && InstantReplay == 0 &&
        ReplayError == 0 && EndReplay == 0 &&
        State == 0) {
        int slot = findPlayerId(key);
        if (slot >= 0) {
            cRider* rider = SSXApp->Game->AI->Riders[key];
            switch (mode) {
            case kWScriptReplay_MarkInstantReplay:
                beginMarkInstantReplay(&rider->mMetrix->Totals);
                break;
            case kWScriptReplay_MarkHighlight:
                beginMarkHighlight(slot, &rider->mMetrix->Totals);
                break;
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/replay", eventChapter__7cReplayii);
#ifdef SKIP_ASM
static inline int cReplay_eventChapter_isClear(int v, int bit)
{
    return !((v >> bit) & 1);
}

/**
 * Marks a chapter (a race checkpoint) for a rider during live recording.
 *
 * Only while recording (state 0) with no automatic or instant replay, ReplayError or EndReplay. When the rider is
 * found (findPlayerId) and @p bit is below MaxChapters and not yet set in Chapters[player], sets the player's bit in
 * the newest frame's byte +0x1F and the chapter bit in Chapters[player].
 *
 * @param key  the rider (On Tour int rider)
 * @param bit  the chapter (On Tour int pos)
 */
void cReplay::eventChapter(int key, int bit)
{
    if (AutoReplay == 0 && InstantReplay == 0 &&
        ReplayError == 0 && EndReplay == 0 &&
        State == 0) {
        int slot = findPlayerId(key);
        if (slot >= 0 && bit >= 0 && bit < MaxChapters) {
            int off = slot << 2;
            char* base = (char*)&Chapters;
            int* chapterBits = (int*)(base + off);
            if (cReplay_eventChapter_isClear(*chapterBits, bit)) {
                unsigned char* headFrame = (unsigned char*)FrameList.Head;
                headFrame[0x1F] |= 1 << slot;
                *chapterBits |= 1 << bit;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", beginMarkHighlight__7cReplayiPC11tRiderStats);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Whether a highlight slot is idle (not marking a frame).
static inline bool highlightIsFree(cReplayHighlight* highlight)
{
    return highlight->Frame == 0;
}


/**
 * Begins marking a highlight for player @p playerId on the newest recorded frame, while the replay is recording.
 *
 * Only in kGameRecording (State 0) and when Highlight[playerId] is not already marking (its Frame is null): runs
 * cReplayHighlight::begin on it with FrameList's Head (the newest frame) and @p id. cReplay::eventJump and cReplay::eventWScript
 * call it.
 *
 * @param playerId  the player (0 or 1)
 * @param stats  the rider stats at the start ([O] const tRiderStats* stats)
 */
void cReplay::beginMarkHighlight(int playerId, const tRiderStats* stats)
{
    cReplay* self = this;
    if (self->State == 0 && highlightIsFree(&self->Highlight[playerId])) {
        self->Highlight[playerId].begin(self->FrameList.Head, stats);
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", countHighlights__C7cReplayib);
#ifdef SKIP_ASM
/**
 * Counts player @p i's highlight frames of one kind (On Tour countHighlights(int playerId, bool land)).
 *
 * Counts the frames whose highlight bits (+0x1E) include bit @p i and whose ranking for the player (+0x20 + i * 4) is
 * positive (landings) or negative (wipeouts).
 *
 * @param i  the player index (On Tour playerId)
 * @param positive  non-zero to count landings, 0 for wipeouts (On Tour land)
 * @return the number of matching frames
 */
int cReplay::countHighlights(int i, bool positive) const
{
    int count = 0;
    cReplayFrame* n = FrameList.Tail;
    while (n != 0) {
        if ((n->FrameType.Highlights >> i) & 1) {
            if (positive) {
                if (n->Ranking[i] > 0) count++;
            } else if (n->Ranking[i] < 0) {
                count++;
            }
        }
        n = n->Next;
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("replay/replay", maxHighlights__C7cReplayb);
#ifdef SKIP_ASM
/**
 * Returns how many highlights a player may keep of one kind: MaxPlayerHighlights for landings, 1 for wipeouts.
 *
 * @param land  non-zero for landings (On Tour land)
 * @return the highlight limit
 */
int cReplay::maxHighlights(bool land) const
{
    if (land != 0) {
        return MaxPlayerHighlights;
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("replay/replay", compareHighlights__C7cReplayiP12cReplayFrameb);
#ifdef SKIP_ASM
/**
 * Finds player @p i's weakest highlight of one kind, starting from @p best (On Tour compareHighlights(playerId,
 * frame1, land)).
 *
 * Scans the frames marked for the player that are not chapters (+0x1F zero): for landings keeps the lowest positive
 * ranking, for wipeouts the negative ranking closest to zero (ties go to the later frame).
 *
 * @param i  the player index (On Tour playerId)
 * @param best  the frame to compare against (On Tour frame1)
 * @param positive  non-zero for landings, 0 for wipeouts (On Tour land)
 * @return @p best or a weaker matching frame
 */
cReplayFrame* cReplay::compareHighlights(int i, cReplayFrame* best, bool positive) const
{
    cReplayFrame* result = best;
    cReplayFrame* n = FrameList.Tail;
    while (n != 0) {
        if (((n->FrameType.Highlights >> i) & 1) && n->FrameType.Chapter == 0) {
            if (positive) {
                if (n->Ranking[i] > 0 && !(best->Ranking[i] < n->Ranking[i])) {
                    best = result = n;
                }
            } else {
                if (n->Ranking[i] < 0 && !(n->Ranking[i] < best->Ranking[i])) {
                    best = result = n;
                }
            }
        }
        n = n->Next;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("replay/replay", endMarkHighlight__7cReplayiPC11tRiderStatsb);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Whether a highlight slot is marking a frame.
static inline bool highlightIsMarking(cReplayHighlight* highlight)
{
    return highlight->Frame != 0;
}

// The frame a highlight slot is marking.
static inline cReplayFrame* highlightFrame(cReplayHighlight* highlight)
{
    return highlight->Frame;
}


/**
 * Ends player @p playerId's highlight mark: keeps it if it ranks, replacing the weakest highlight when the list is
 * full.
 *
 * Only when Highlight[playerId] is marking a frame. cReplayHighlight::setRanking ranks it from @p id and @p positive; when it ranks
 * and the player already has cReplay::maxHighlights(@p positive) highlights (cReplay::countHighlights), the frame
 * cReplay::compareHighlights picks loses this player's highlight bit (+0x1E). When it does not rank the mark is
 * cancelled (cReplayHighlight::cancel). Either way the mark ends with cReplayHighlight::end.
 *
 * @param playerId  the player (0 or 1)
 * @param stats  the rider stats at the end ([O] const tRiderStats* stats)
 * @param positive  non-zero for a landing (cReplay::eventLand), 0 for a wipeout (cReplay::eventWipeout)
 */
void cReplay::endMarkHighlight(int playerId, const tRiderStats* stats, bool positive)
{
    cReplay* self = this;
    if (highlightIsMarking(&self->Highlight[playerId])) {
        if (self->Highlight[playerId].setRanking(stats, positive)) {
            if (!(self->countHighlights(playerId, positive) < self->maxHighlights(positive))) {
                cReplayFrame* n =
                    self->compareHighlights(playerId, highlightFrame(&self->Highlight[playerId]), positive);
                n->FrameType.Highlights &= ~(1 << playerId);
            }
        } else {
            self->Highlight[playerId].cancel();
        }
        self->Highlight[playerId].end();
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", cancelMarkHighlight__7cReplayi);
#ifdef SKIP_ASM
struct sRcSlots {
    int state;
    char pad[0x494 - 4];
    cReplayHighlight slots[1];
};

/**
 * Cancels a player's marked highlight (cReplayHighlight::cancel on Highlight[i]), only while recording (state 0).
 *
 * @param i  the player (On Tour int playerId)
 */
void cReplay::cancelMarkHighlight(int i)
{
    if (State == 0) {
        ((&Highlight[0]))[i].cancel();
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", cancelMarkHighlights__7cReplay);
#ifdef SKIP_ASM
/**
 * Cancels both players' open highlight marks (cReplayHighlight::cancel on Highlight[0] and [1]) while recording (State 0).
 */
void cReplay::cancelMarkHighlights()
{
    if (State == 0) {
        for (int i = 0; i < 2; i++) {
            ((&Highlight[0]))[i].cancel();
        }
    }
}
#endif

//100%
INCLUDE_ASM("replay/replay", initSave__7cReplay);
#ifdef SKIP_ASM
/**
 * Prepares the replay for saving: allocates the save buffers (allocSaveSpace), clears every writer field and seeds
 * WriteCheckSum (Size 0, CheckSum 0xDEADBEEF).
 */
void cReplay::initSave()
{
    allocSaveSpace();
    WriteState = 0;
    WriteSrc = 0;
    WriteSrcSize = 0;
    WriteSize = 0;
    WriteData = 0;
    WriteIndex = 0;
    WriteIndexMax = 0;
    WriteFrame = 0;
    WriteBlockData = 0;
    WriteBlockDataSize = 0;
    WriteCmdFrame = 0;
    WriteCacheSave = 0;
    WriteSaveSize = 0;
    WriteRemaining = 0;
    WriteCheckSum.Size = 0;
    WriteCheckSum.CheckSum = (int)0xDEADBEEF;
}
#endif

//100%
INCLUDE_ASM("replay/replay", purgeSave__7cReplay);
#ifdef SKIP_ASM
/**
 * Releases the replay save buffers by calling cReplay::purgeSaveSpace.
 *
 * The replay save screen (cOVState_SAVEREPLAY::onDestroyScreen, _onWidgetEvent, _onPopupEvent) calls it when it drops a
 * held save buffer.
 *
 * @return cReplay::purgeSaveSpace's (meaningless) result
 */
void* cReplay::purgeSave()
{
    return this->purgeSaveSpace();
}
#endif


//100%
INCLUDE_ASM("replay/replay", initLoad__7cReplay);
#ifdef SKIP_ASM
/**
 * Prepares the replay system for loading a saved replay: resets it.
 *
 * Tail call to cReplay::reset. cGame::load calls it, then cReplay::purgeLoad.
 */
void cReplay::initLoad()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("replay/replay", purgeLoad__7cReplay);
#ifdef SKIP_ASM
/**
 * Releases replay-load resources: a no-op in this build.
 *
 * An empty stub, as in On Tour. cGame::load calls it right after cReplay::initLoad.
 */
void cReplay::purgeLoad()
{
}
#endif
