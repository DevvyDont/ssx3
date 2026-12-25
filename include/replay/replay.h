#ifndef REPLAY_REPLAY_H
#define REPLAY_REPLAY_H

// cReplay: the race replay recorder/player (record the race as key frames + per-rider input caches, play it back,
// instant replays, highlights, saving to the memory card). EA's header is ../source/replay/replay.h (the July 2003
// preview files its inline asserts under it). One instance per game: cGame::Replay (main/game.h 0x028), created in
// main/gameload.cpp by operator new(0x688, "Replay") + the constructor cReplay::cReplay; no global, no vtable, no base.
// Size 0x688 [R] (allocation); the last field, WriteCheckSum, ends exactly there. On Tour's cReplay is 0x8F8: same
// member order, but its cReplayFrame is 0x48 (retail 0x38), its tRiderStats 0xB0 (retail 0xAC), it keeps 4 input
// caches / highlights / chapters (retail 2) and its bools are bytes (retail words).
//
// Methods: retail units replay/frame (0x0026D740-0x0026DBD0), replay/frame (0x0026DBF0-0x0026E568),
// replay/replay (0x0026ED98-0x0026FE50) and replay/replay (0x00270070-0x00271758).
//
// A FLAT layout, like main/game.h: every field at its retail offset. Names are EA's, from SSX On Tour's PSP DWARF
// (class cReplay), placed by:
//   [R] retail's constructor cReplay::cReplay / destructor _$_7cReplay and allocations (tags read from the retail ELF:
//       "Replay", "ReplayCache", "WriteBlock", "WriteTmp");
//   [U] how retail code uses the field (cReplay::init, cReplay::reset and the methods named per field);
//   [O] On Tour's member order. Between the fixed points (PadNum 0x28 = setReplayPadNum's field, Frames 0x2C..0x3AC,
//       the camera indices 0x630/0x634 cycled % 9, WriteBlock/WriteTmp 0x63C/0x640 by their tags) every On Tour
//       member has exactly one 4-byte slot.
// Unnamed fields are unk_XXX; rename only with evidence.

#include "layout.h"
#include "camera/camalgotype.h"
#include "replay/frame.h"
#include "ai/ridermetrix.h" // tRiderStats

struct sReplayFrame;
struct sReplayFrameList;
struct sReplayList;
struct sReplayNode;

struct cReplayFrame;      // replay/frame.h: retail 0x38 bytes (vptr at 0, Next 0x14, Prev 0x18, FrameType 0x1C,
                          // FrameStartTick 0x30)
struct cReplayCache;      // 0x10 bytes ("ReplayCache"): one rider's recorded input
struct tReplayMemCardBlock;
union tControlCmd;
struct tReplayCacheSave;

// tReplayState (On Tour enum; every value below is what retail stores or tests at the same transition).
enum tReplayState {
    kGameRecording = 0,
    kGamePlayback = 1,
    kInstantPlayback = 2,
    kPlaybackInput = 3,
    kPlaybackStep = 4,
    kPlaybackUpdate = 5,
    kPlaybackStepUpdate = 6,
    kPlaybackStart = 7,
    kPlaybackLoad = 8,
    kStartAutoReplay = 9,
    kPreRace = 10,
    kStartRace = 11,
    kStartRace1 = 12,
    kReplayEnd = 13,
    kReplayPaused = 14,
    kReplayInit = 15
};

// A doubly linked list of cReplayFrames (On Tour cReplayFrameList, 0xC): Tail = oldest, Head = newest.
// [R] cReplayFrameList::cReplayFrameList constructs it (zeroes the three words); methods cReplayFrameList::reset, cReplayFrameList_addFrame,
// cReplayFrameList_remFrame, cReplayFrameList_remTail, cReplayFrameList_findFrame.
// A saved input cache's header (On Tour struct tReplayCacheSave : tReplaySaveType, 0x8; base written out inline).
// [O] cReplay::WriteCacheSave is a tReplayCacheSave*; [U] cReplay::writeInput (src/replay/replaysaveload.cpp, view
// sReplayCache1510 header) builds one in WriteTmp: SaveType 0x11111112, RecordCursor = the cache's first word, then
// writes its 8 bytes before the cache data.
struct tReplayCacheSave {
    int SaveType;                   // 0x0 [O] tReplaySaveType::SaveType; [U] writeInput stores 0x11111112
    int RecordCursor;               // 0x4 [O]; [U] writeInput: the cReplayCache's record cursor (its word 0)
};

CHECK_OFFSET(tReplayCacheSave, SaveType, 0x0);
CHECK_OFFSET(tReplayCacheSave, RecordCursor, 0x4);
CHECK_SIZE(tReplayCacheSave, 0x8);

struct cReplayFrameList {
    cReplayFrame* Tail;    // 0x000 [O]; [U] the oldest frame: cReplayFrameList_remTail unlinks it, cReplayFrameList_addFrame
                           //       (addFrame) sets it on an empty list
    cReplayFrame* Head;    // 0x004 [O]; [U] the newest frame: cReplayFrameList_addFrame appends there (frame->Prev = Head)
    int NumFrames;         // 0x008 [O]; [U] ++/-- by cReplayFrameList_addFrame/cReplayFrameList_remFrame; cReplay::allocReplayFrame tests
                           //       FreeFrameList.NumFrames

    cReplayFrameList();

    void reset();
};

// One player's highlight being marked (On Tour cReplayHighlight, 0xB8; retail 0xB4 [R]: cReplayHighlight::reset
// writes +0, +0xB0 and fills +4..+0xB0, cReplay::reset strides 0xB4). Methods cReplayHighlight::begin, cReplayHighlight::end,
// cReplayHighlight::cancel, cReplayHighlight::setRanking.
struct cReplayFrame;
struct tRiderStats;

struct cReplayHighlight {
    int PlayerId;          // 0x000 [O]; [R] cReplayHighlight::reset stores -1; [U] cReplay::reset stores 0 / 1
    tRiderStats Stats;     // 0x004 [O] tRiderStats (On Tour 0xB0; retail 0xAC, ai/ridermetrix.h); [R] ctor MEM_fill(this + 4, 0,
                           //       0xAC); [U] cReplay::reset walks the highlights from +0x498 (Highlight[0].Stats)
    cReplayFrame* Frame;   // 0x0B0 [O]; [R] ctor 0; [U] non-zero = marking (cReplay::beginMarkHighlight begins only when 0,
                           //       cReplay::endMarkHighlight)

    void begin(cReplayFrame* frame, const tRiderStats* stats);
    void end();
    void cancel();
    bool setRanking(const tRiderStats* stats, bool mode);
    void reset();
    ~cReplayHighlight() {}  // [O]; [R] cReplay's destructor runs its (empty) loop over Highlight[2]
};

// The save stream's running size and byte checksum (On Tour tWriteCheckSum, 0x8).
struct tWriteCheckSum {
    int Size;              // 0x000 [O]; [U] cReplay::writeSetup adds every written size; cReplay::initSave zeroes it
    int CheckSum;          // 0x004 [O]; [U] cReplay::writeSetup adds every written (signed) byte; cReplay::initSave
                           //       seeds 0xDEADBEEF
};

struct cBxReplayFrame;
struct tReplayFrameType;

struct cReplay {
    int State;                           // 0x000 [O] tReplayState (values below); [U] cReplay_setReplayState stores
                                         //       it; every method tests it
    int SaveState;                       // 0x004 [O]; [U] cReplay::reset stores 15; cPlaybackMan cPlaybackMan::startPreview saves
                                         //       State here before pausing (14), cPlaybackMan::stopPreview restores it
    int MaxFrames;                       // 0x008 [O]; [U] cReplay::init: 0xC9800 / FrameBlockSize (= 10); bounds the
                                         //       Frames loops (cReplay::init, cReplay::reset, cReplay::purge)
    int MaxPlayerHighlights;             // 0x00C [O]; [U] cReplay::reset: 3 with one rider, else 1; cReplay::maxHighlights
                                         //       (maxHighlights(land)) returns it
    int MaxChapters;                     // 0x010 [O]; [U] cReplay::reset: 3 with one rider, else 0;
                                         //       cReplay::eventChapter (eventChapter) bounds the chapter bit by it
    int FrameBlockSize;                  // 0x014 [O]; [U] cReplay::init stores 0x14000 and passes it to
                                         //       cReplayFramePtr::initBlock
    int SaveFrameTicks;                  // 0x018 [O]; [U] cReplay::init 0; cReplay::update saves a full (type 1) frame
                                         //       when RecordTick % SaveFrameTicks == 0; written by cReplay::writeHeaderStart,
                                         //       read by cReplay::load
    int SkipFrameTicks;                  // 0x01C [O]; [U] cReplay::updateInput sets 10 and counts it down;
                                         //       cReplay::reset zeroes it
    int SkipFrame;                       // 0x020 [O] (On Tour: bool); [U] cReplay::updateInput toggles it (^= 1);
                                         //       cReplay::update clears it outside states 3/4
    int RestoreCamera;                   // 0x024 [O] (On Tour: bool); no retail access seen (placed by the order:
                                         //       SkipFrame 0x20, PadNum 0x28)
    int PadNum;                          // 0x028 [O]; [U] cReplay::setReplayPadNum stores it;
                                         //       cReplay::updateCameraSelect/cReplay::updateInput/cReplay::update read SSXApp's pad[PadNum]
                                         //       (+0xB0)
    cReplayFrame Frames[16];             // 0x02C [O] cReplayFrame Frames[16] (retail 0x38 each, On Tour 0x48); [R]
                                         //       ctor cReplay::cReplay constructs 16 x 0x38 (cReplayFrame::cReplayFrame), dtor
                                         //       ~cReplay destroys them through vtable slot 7; each frame's
                                         //       vptr is at +0
    cReplayFrame* NextCandidate;         // 0x3AC [O]; [U] cReplay::freeOneReplayFrame walks from it for a
                                         //       frame to free; cReplay::reset zeroes it
    cReplayFrameList FrameList;          // 0x3B0 [O]; [R] ctor cReplayFrameList::cReplayFrameList(this + 0x3B0); [U] the recorded frames,
                                         //       oldest first
    cReplayFrameList FreeFrameList;      // 0x3BC [O]; [R] ctor cReplayFrameList::cReplayFrameList(this + 0x3BC); [U] cReplay::reset adds
                                         //       every Frames[i]; cReplay::allocReplayFrame takes one
    int RecordTick;                      // 0x3C8 [O]; [U] cReplay::update counts it up while recording; cReplay_saveReplayFrame
                                         //       stamps new frames (+0x30) with it
    int EndRecordTick;                   // 0x3CC [O]; [U] cReplay::update counts it while no ReplayError; playback
                                         //       stops there (cReplay::stepFrame, cReplay::isPauseAI, cReplay::updateInput)
    cReplayFrame* SaveFrame;             // 0x3D0 [O]; [U] cReplay::pushReplaySaveFrame saves it (frame type 1), cReplay::popReplaySaveFrame
                                         //       restores and frees it; playback and the writer skip it
                                         //       (cReplay::stepFrame, cReplay::writeFrameCount, cReplay::writeFrames)
    cReplayFrame* InstantReplayFrame;    // 0x3D4 [O]; [U] tested by cReplay::endMarkInstantReplay, cleared by
                                         //       cReplay_cancelMarkInstantReplay; cReplay::update starts the
                                         //       instant replay from it
    tRiderStats InstantReplayStats;      // 0x3D8 [O] tRiderStats (retail 0xAC like cReplayHighlight::Stats, On Tour
                                         //       0xB0; ai/ridermetrix.h); [U] cReplay::endMarkInstantReplay compares the rider's
                                         //       stats with TotalPoints (+0x9C, 0x474) on a landing and TotalPointsLostToWipeouts
                                         //       (+0xA4, 0x47C) on a wipeout, as On Tour's does at +0xA0 / +0xA8 (its BestTrick
                                         //       is 4 bytes longer)
    int PlaybackTick;                    // 0x484 [O]; [U] the playback cursor: cReplay::rewind, cReplay::stepFrame
                                         //       (stepFrame), cReplay::rewindFrame/E528/E568
    cReplayFrame* PlaybackFrame;         // 0x488 [O]; [U] ditto: the frame PlaybackTick lies in
    cReplayCache* InputCache[2];         // 0x48C [O] (On Tour 4); [R] cReplay::addCache: cMemMan_alloc(0x10,
                                         //       "ReplayCache") into the first free slot of 2, ctor cReplay::cReplay
                                         //       zeroes 2; [U] moved with the playback cursor (cReplayCache::moveTo)
    cReplayHighlight Highlight[2];       // 0x494 [O] (On Tour 4 x 0xB8); [R] reset by cReplayHighlight::reset in cReplay::cReplay
                                         //       on 2 x 0xB4; [U] cReplay::reset sets PlayerId 0/1;
                                         //       cReplay::beginMarkHighlight/cReplay::endMarkHighlight/cReplay::cancelMarkHighlight index it by player
    int Chapters[2];                     // 0x5FC [O] (On Tour 4); [U] cReplay::eventChapter sets bit `pos` of
                                         //       Chapters[player] (a bit mask)
    int NextFrame;                       // 0x604 [O] (On Tour: bool); [U] cReplay::update clears it every update;
                                         //       cReplay::isPauseAI tests it; cReplay::rewind/cReplay::lastFrame clear
                                         //       it
    int Loaded;                          // 0x608 [O] (On Tour: bool); [U] cReplay::load sets it,
                                         //       cReplay::reset clears it; fe/ovstatereplay.cpp,
                                         //       fe/ovtemplatedialog.cpp test it
    int EndReplay;                       // 0x60C [O] (On Tour: bool); [U] cReplay::endReplay sets it;
                                         //       cReplay::update ends the recording (state 13) on it
    int ReplayError;                     // 0x610 [O] (On Tour: bool); [U] while set cReplay::update stops saving
                                         //       frames and EndRecordTick; blocks event marking (cReplay::eventJump,
                                         //       cReplay::eventChapter); saved by cReplay::writeHeaderStart, loaded by cReplay::load
    int ShowError;                       // 0x614 [O]; [U] cReplay::update counts it down to 0
    // Cmd values (names ours). [U] cReplay::processInput: Rewind goes to the start, LastFrame to the last frame,
    // PrevFrame / NextFrame to the previous / next key frame, Step steps one frame, TogglePause switches between
    // kPlaybackInput and kGamePlayback, Pause enters kPlaybackInput (cReplay::update does too), Stop does nothing
    // (cReplay::updateInput sets it after cGame::stopReplay).
    enum eReplayCmd {
        kReplayCmd_None = 0, kReplayCmd_Rewind = 1, kReplayCmd_LastFrame = 2, kReplayCmd_PrevFrame = 3,
        kReplayCmd_NextFrame = 4, kReplayCmd_Step = 5, kReplayCmd_TogglePause = 6, kReplayCmd_Pause = 7,
        kReplayCmd_Stop = 8
    };
    int Cmd;                             // 0x618 [O] eReplayCmd; [U] cReplay::updateInput stores the replay-menu
                                         //       command (0..8); cReplay::processInput switches on it
    int AutoReplay;                      // 0x61C [O] (On Tour: bool); [U] cReplay::update sets it (state 9);
                                         //       cReplay::startAutoReplay, cReplay::stopAutoReplay, cReplay::stepFrame (loop at the
                                         //       end)
    int InstantReplay;                   // 0x620 [O] (On Tour: bool); [U] cReplay::startReplay stores its
                                         //       instantReplay argument; cReplay::stopInstantReplay
    int StartInstantReplay;              // 0x624 [O] (On Tour: bool); [U] cReplay::startInstantReplay sets it
                                         //       unless InstantReplay; cReplay::update acts on it
    int PauseRecord;                     // 0x628 [O] (On Tour: bool); [U] cReplay::reset clears it (no other retail
                                         //       access seen)
    int PauseRecordTick;                 // 0x62C [O]; [U] cReplay::reset clears it (no other retail access seen)
    int CurrentReplayCamIndex;           // 0x630 [O]; [U] cReplay::cycleReplayCameraAlgorithm steps it % 9;
                                         //       cReplay::setCurrentReplayCamera indexes camSubset with it
    int CurrentInstantReplayCamIndex;    // 0x634 [O]; [U] cReplay::setupInstantReplayCameras steps it % 9
    int WriteState;                      // 0x638 [O]; [U] the save writer's state (0..11): cReplay_getSaveData switches on
                                         //       it, every step ++ it
    // WriteState values (names ours; On Tour's WriteState is a plain int): [U] cReplay_getSaveData runs the writer
    // step named by each (writeHeaderStart .. writeCheckSum), steps kWrite_Finish on by itself and stops at
    // kWrite_Done.
    enum eWriteState {
        kWrite_HeaderStart = 0, kWrite_Header = 1, kWrite_FramesStart = 2, kWrite_Frames = 3, kWrite_InputStart = 4,
        kWrite_Input = 5, kWrite_PadStart = 6, kWrite_Pad = 7, kWrite_CheckSumStart = 8, kWrite_CheckSum = 9,
        kWrite_Finish = 10, kWrite_Done = 11
    };
    tReplayMemCardBlock* WriteBlock;     // 0x63C [O]; [R] cReplay::allocSaveSpace: cMemMan_alloc(0x4000, "WriteBlock"); [U]
                                         //       cReplay_getSaveData fills and returns it
    char* WriteTmp;                      // 0x640 [O]; [R] cReplay::allocSaveSpace: operator new(0xC800, "WriteTmp");
                                         //       [U] header/frame staging buffer (cReplay::writeHeaderStart,
                                         //       cReplay::writeFrames)
    char* WriteSrc;                      // 0x644 [O]; [U] cReplay::writeSetup points it at the data to write,
                                         //       cReplay::writeBuffered copies from it
    int WriteSrcSize;                    // 0x648 [O]; [U] bytes left in WriteSrc (cReplay::writeBuffered)
    int WriteSize;                       // 0x64C [O]; [U] bytes used in WriteBlock (cReplay_getSaveData, cReplay::writeBuffered)
    char* WriteData;                     // 0x650 [O]; [U] write cursor in WriteBlock (cReplay::writeBuffered)
    int WriteIndex;                      // 0x654 [O]; [U] cReplay::writeInput walks InputCache[WriteIndex]
    int WriteIndexMax;                   // 0x658 [O]; [U] cReplay::writeInputStart stores 2 (the InputCache count)
    cReplayFrame* WriteFrame;            // 0x65C [O]; [U] frame being written (cReplay::writeFramesStart, cReplay::writeFrames,
                                         //       cReplay::writeFrameCount)
    char* WriteBlockData;                // 0x660 [O]; [U] cReplay::writeFrames: the frame block pending compression
    int WriteBlockDataSize;              // 0x664 [O]; [U] its size
    int WriteFrameCount;                 // 0x668 [O]; [U] frames written (cReplay::writeFramesStart, cReplay::writeFrames)
    tControlCmd* WriteCmdFrame;          // 0x66C [O]; [U] cReplay::writeInput: an input cache's command data pending
                                         //       compression
    int WriteCmdFrameSize;               // 0x670 [O]; [U] cReplay::writeInput (0x8000)
    tReplayCacheSave* WriteCacheSave;    // 0x674 [O]; [U] cReplay::writeInput: the 8-byte cache header pending write
                                         //       (points into WriteTmp)
    int WriteSaveSize;                   // 0x678 [O]; [U] cReplay::writeSetup adds every written size; cReplay::writePadStart sizes
                                         //       the padding from it
    int WriteRemaining;                  // 0x67C [O]; [U] cReplay::writePadStart sets 0x7FFF8 - used, cReplay::writePad writes it
                                         //       out as padding
    tWriteCheckSum WriteCheckSum;        // 0x680 [O]; [U] cReplay::writeSetup updates it, cReplay::writeCheckSum writes its 8 bytes
                                         //       last

    // Methods bound to their retail symbols by asm labels.
    void cycleReplayCameraAlgorithm();
    void setCurrentReplayCamera();
    void setupReplayCameras();
    void setupGameCamerasOnExitReplay();
    void setupGameCamerasOnExitInstantReplay();
    void setupInstantReplayCameras();
    void init();
    void reset();
    void purge();
    void setReplayState(int val) __asm__("cReplay_setReplayState__FPvi");
    bool isRecording() const;
    bool isPlayback() const { return State != kGameRecording && State < kPreRace; }
    bool isStartOfPlayback() const { return isPlayback() && PlaybackTick == 0; }
    void update();
    void pushReplaySaveFrame();
    void popReplaySaveFrame();
    void setReplayPadNum(int val);
    void startReplay(cReplayFrame* frame, bool instantReplay, bool autoReplay);
    void stopReplay();
    void endReplay();
    void processInput();
    void addReplayFrame(void* frame) __asm__("cReplay_addReplayFrame__FPv");
    void* saveReplayFrame(tReplayFrameType* src) __asm__("cReplay_saveReplayFrame");
    void saveFrame(cReplayFramePtr* stream);
    void saveBucket(cReplayFramePtr* data, int bucket);
    void saveDeadBucket(cReplayFramePtr* data);
    void restoreReplayFrame(void* frame) __asm__("cReplay_restoreReplayFrame");
    void restoreFrame1(cReplayFrame* stream);
    void restoreFrame(cReplayFramePtr* stream);
    void restoreBucket(int bucket, cReplayFramePtr* stream);
    void applyBucket(int bucket);
    void restoreObject(int bucket, cReplayFramePtr* stream);
    void restoreDeadBucket(cReplayFramePtr* stream);
    void* findFrame(int tick);
    void* findNextFrame(int tick);
    void* findPrevFrame(int tick);
    void rewindFrame();
    void nextFrame();
    void prevFrame();
    void* addCache();
    void removeCache(cReplayCache* pCache);
    void* allocReplayFrame();
    void freeOneReplayFrame();
    void freeReplayFrame(cReplayFrame* node);
    bool isPlaybackInput() const { return State == kPlaybackInput; } // the viewer has stopped the picture
    bool isLoaded() const { return Loaded; }
    int isPauseAI() const;
    void rewind(cReplayFrame* frame);
    void lastFrame();
    void stepFrame(bool reset);
    void purgeIdleFrames();
    void endMarkInstantReplay(const tRiderStats* stats, bool land);
    void startInstantReplay();
    void stopInstantReplay();
    void startAutoReplay();
    void stopAutoReplay();
    void eventJump(int key, const tRiderStats& stats);
    void eventLand(int key, const tRiderStats& stats);
    void eventWipeout(int key, const tRiderStats& stats);
    void eventReset(int key);
    // eventWScript's command (names ours; On Tour's cmd is a plain int): [U] cReplay::eventWScript begins an
    // instant-replay mark for kWScriptReplay_MarkInstantReplay and a highlight mark for kWScriptReplay_MarkHighlight.
    enum { kWScriptReplay_MarkInstantReplay = 0, kWScriptReplay_MarkHighlight = 1 };
    void eventWScript(int key, int mode);
    void eventChapter(int key, int bit);
    void beginMarkHighlight(int playerId, const tRiderStats* stats);
    int countHighlights(int i, bool positive) const;
    int maxHighlights(bool land) const;
    void endMarkHighlight(int playerId, const tRiderStats* stats, bool positive);
    void cancelMarkHighlight(int i);
    void cancelMarkHighlights();
    void initSave();
    void allocSaveSpace();
    void* purgeSaveSpace();
    void writeBuffered();
    void writeSetup(char* data, int size);
    bool getSaveData(char** block, int& size) __asm__("cReplay_getSaveData");
    void writeHeaderStart();
    void writeHeader();
    int writeFrameCount();
    void writeFramesStart();
    void writeFrames();
    void writeInputStart();
    void writeInput();
    void writePadStart();
    void writePad();
    void writeCheckSumStart();
    void writeCheckSum();
    bool load(char* buf);
    void frameSync();
    void startRace();
    void updateCameraSelect();
    void beginMarkInstantReplay(const tRiderStats* stats);
    void* purgeSave();
    void initLoad();
    void purgeLoad();
    cReplayFrame* compareHighlights(int i, cReplayFrame* best, bool positive) const;
    bool updateInput(bool debug);
    void saveFrame1(cReplayFrame* out, tReplayFrameType* src);

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    cReplay() __asm__("__7cReplay");
    ~cReplay();
};

CHECK_OFFSET(cReplayFrameList, Tail, 0x0);
CHECK_OFFSET(cReplayFrameList, Head, 0x4);
CHECK_OFFSET(cReplayFrameList, NumFrames, 0x8);
CHECK_SIZE(cReplayFrameList, 0xC);
CHECK_OFFSET(cReplayHighlight, PlayerId, 0x0);
CHECK_OFFSET(cReplayHighlight, Stats, 0x4);
CHECK_OFFSET(cReplayHighlight, Frame, 0xB0);
CHECK_SIZE(cReplayHighlight, 0xB4);
CHECK_OFFSET(tWriteCheckSum, Size, 0x0);
CHECK_OFFSET(tWriteCheckSum, CheckSum, 0x4);
CHECK_SIZE(tWriteCheckSum, 0x8);
CHECK_OFFSET(cReplay, State, 0x0);
CHECK_OFFSET(cReplay, SaveState, 0x4);
CHECK_OFFSET(cReplay, MaxFrames, 0x8);
CHECK_OFFSET(cReplay, MaxPlayerHighlights, 0xC);
CHECK_OFFSET(cReplay, MaxChapters, 0x10);
CHECK_OFFSET(cReplay, FrameBlockSize, 0x14);
CHECK_OFFSET(cReplay, SaveFrameTicks, 0x18);
CHECK_OFFSET(cReplay, SkipFrameTicks, 0x1C);
CHECK_OFFSET(cReplay, SkipFrame, 0x20);
CHECK_OFFSET(cReplay, RestoreCamera, 0x24);
CHECK_OFFSET(cReplay, PadNum, 0x28);
CHECK_OFFSET(cReplay, Frames, 0x2C);
CHECK_OFFSET(cReplay, NextCandidate, 0x3AC);
CHECK_OFFSET(cReplay, FrameList, 0x3B0);
CHECK_OFFSET(cReplay, FreeFrameList, 0x3BC);
CHECK_OFFSET(cReplay, RecordTick, 0x3C8);
CHECK_OFFSET(cReplay, EndRecordTick, 0x3CC);
CHECK_OFFSET(cReplay, SaveFrame, 0x3D0);
CHECK_OFFSET(cReplay, InstantReplayFrame, 0x3D4);
CHECK_OFFSET(cReplay, InstantReplayStats, 0x3D8);
CHECK_OFFSET(cReplay, PlaybackTick, 0x484);
CHECK_OFFSET(cReplay, PlaybackFrame, 0x488);
CHECK_OFFSET(cReplay, InputCache, 0x48C);
CHECK_OFFSET(cReplay, Highlight, 0x494);
CHECK_OFFSET(cReplay, Chapters, 0x5FC);
CHECK_OFFSET(cReplay, NextFrame, 0x604);
CHECK_OFFSET(cReplay, Loaded, 0x608);
CHECK_OFFSET(cReplay, EndReplay, 0x60C);
CHECK_OFFSET(cReplay, ReplayError, 0x610);
CHECK_OFFSET(cReplay, ShowError, 0x614);
CHECK_OFFSET(cReplay, Cmd, 0x618);
CHECK_OFFSET(cReplay, AutoReplay, 0x61C);
CHECK_OFFSET(cReplay, InstantReplay, 0x620);
CHECK_OFFSET(cReplay, StartInstantReplay, 0x624);
CHECK_OFFSET(cReplay, PauseRecord, 0x628);
CHECK_OFFSET(cReplay, PauseRecordTick, 0x62C);
CHECK_OFFSET(cReplay, CurrentReplayCamIndex, 0x630);
CHECK_OFFSET(cReplay, CurrentInstantReplayCamIndex, 0x634);
CHECK_OFFSET(cReplay, WriteState, 0x638);
CHECK_OFFSET(cReplay, WriteBlock, 0x63C);
CHECK_OFFSET(cReplay, WriteTmp, 0x640);
CHECK_OFFSET(cReplay, WriteSrc, 0x644);
CHECK_OFFSET(cReplay, WriteSrcSize, 0x648);
CHECK_OFFSET(cReplay, WriteSize, 0x64C);
CHECK_OFFSET(cReplay, WriteData, 0x650);
CHECK_OFFSET(cReplay, WriteIndex, 0x654);
CHECK_OFFSET(cReplay, WriteIndexMax, 0x658);
CHECK_OFFSET(cReplay, WriteFrame, 0x65C);
CHECK_OFFSET(cReplay, WriteBlockData, 0x660);
CHECK_OFFSET(cReplay, WriteBlockDataSize, 0x664);
CHECK_OFFSET(cReplay, WriteFrameCount, 0x668);
CHECK_OFFSET(cReplay, WriteCmdFrame, 0x66C);
CHECK_OFFSET(cReplay, WriteCmdFrameSize, 0x670);
CHECK_OFFSET(cReplay, WriteCacheSave, 0x674);
CHECK_OFFSET(cReplay, WriteSaveSize, 0x678);
CHECK_OFFSET(cReplay, WriteRemaining, 0x67C);
CHECK_OFFSET(cReplay, WriteCheckSum, 0x680);
CHECK_SIZE(cReplay, 0x688);

// The replay save header (On Tour struct tReplayManSaveHeader, 0x28). [U] cReplay::writeHeaderStart fills it in
// WriteTmp field by field from the same cReplay members (view sReplayHdr_1228: Version 0xABCD0002, the frame count,
// SaveFrameTicks, ReplayError, RecordTick, EndRecordTick, the player count, then cAI_getPodiumActorList fills the
// actor list at +0x20); cReplay::writeHeader queues these 0x28 bytes.
struct tReplayManSaveHeader {
    int Version;                    // 0x00 [O]; [U] 0xABCD0002
    int NumSaveFrames;              // 0x04 [O]; [U] cReplay::writeFrameCount
    int SaveFrameTicks;             // 0x08 [O]; [U] cReplay::SaveFrameTicks
    int ReplayError;                // 0x0C [O]; [U] cReplay::ReplayError
    int RecordTick;                 // 0x10 [O]; [U] cReplay::RecordTick
    int EndRecordTick;              // 0x14 [O]; [U] cReplay::EndRecordTick
    int Players;                    // 0x18 [O]; [U] the AI's NumberOfPlayersAllocated
    int Player;                     // 0x1C [O]; no write in writeHeaderStart
    int PodiumActorList[2];         // 0x20 [O] eBECharacters[2]; [U] cAI_getPodiumActorList fills it
};

CHECK_OFFSET(tReplayManSaveHeader, Version, 0x00);
CHECK_OFFSET(tReplayManSaveHeader, NumSaveFrames, 0x04);
CHECK_OFFSET(tReplayManSaveHeader, SaveFrameTicks, 0x08);
CHECK_OFFSET(tReplayManSaveHeader, ReplayError, 0x0C);
CHECK_OFFSET(tReplayManSaveHeader, RecordTick, 0x10);
CHECK_OFFSET(tReplayManSaveHeader, EndRecordTick, 0x14);
CHECK_OFFSET(tReplayManSaveHeader, Players, 0x18);
CHECK_OFFSET(tReplayManSaveHeader, Player, 0x1C);
CHECK_OFFSET(tReplayManSaveHeader, PodiumActorList, 0x20);
CHECK_SIZE(tReplayManSaveHeader, 0x28);

extern eCamAlgoType camSubset[];

extern "C" int findPlayerId(int id);
extern "C" sReplayFrame* cReplayFrameList_findFrame(sReplayFrameList* list, int time);
extern "C" void cReplay_cancelMarkInstantReplay(cReplay* self);
extern "C" void cReplayFrameList_addFrame(sReplayList* list, sReplayNode* node);

#endif /* REPLAY_REPLAY_H */
