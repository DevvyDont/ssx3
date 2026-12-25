#include "common.h"
#include "replay/replaycache.h"
#include "replay/frame.h"
#include "ai/rider.h"
#include "inseq/scriptplayerchannel.h"
#include "replay/replay.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "be/be.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "scripter/scanimmgr.h"
#include "util/huff.h"

#ifdef SKIP_ASM
void cReplayFrameList_addFrame_view(cReplayFrameList* list, void* node) __asm__("cReplayFrameList_addFrame");
extern "C" void allocSaveSpace__7cReplay(cReplay* self);
#endif
extern "C" void* purgeSaveSpace__7cReplay(cReplay* self);

//100%
INCLUDE_ASM("replay/replaysaveload", allocSaveSpace__7cReplay);
#ifdef SKIP_ASM
/**
 * Allocates the save buffers: WriteBlock, a 0x4000-byte memory-card block (cMemMan_alloc, tag str_WriteBlock
 * "WriteBlock"), and WriteTmp, a 0xC800-byte staging buffer (operator_new, tag str_WriteTmp "WriteTmp").
 */
void cReplay::allocSaveSpace()
{
    WriteBlock = (tReplayMemCardBlock*)cMemMan_alloc(0x4000, "WriteBlock", 0x20000000, 0);
    WriteTmp = (char*)operator_new(51200, "WriteTmp", 0x20000000, 0);
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", purgeSaveSpace__7cReplay);
#ifdef SKIP_ASM
/**
 * Frees the save buffers and clears WriteBlock and WriteTmp.
 *
 * WriteBlock (from cMemMan_alloc) goes to operator_delete and WriteTmp (from operator_new) to cMemMan_free: each
 * is released by the other allocator's partner.
 *
 * @return nothing meaningful (declared void*; the unit's tail-call wrapper cReplay::purgeSave uses this declaration)
 */
// The unit declares this as returning void* (line ~198, used by the tail-call
// wrapper cReplay::purgeSave); nothing meaningful is returned.
void* cReplay::purgeSaveSpace()
{
    operator_delete((int*)WriteBlock);
    void* tmpBuffer = WriteTmp;
    if (tmpBuffer != 0) {
        cMemMan_free(tmpBuffer);
    }
    WriteBlock = 0;
    WriteTmp = 0;
#ifdef HOST
    return 0; // retail returns no value here ($v0 holds a leftover)
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", writeBuffered__7cReplay);
#ifdef SKIP_ASM
/**
 * Copies as much pending save data (WriteSrc, WriteSrcSize bytes) as fits into the rest of the 0x4000-byte
 * WriteBlock, advancing WriteData, WriteSrc and WriteSize.
 */
void cReplay::writeBuffered()
{
    if (WriteSrc != 0) {
        if (WriteSrcSize > 0) {
            int space = 0x4000 - WriteSize;
            int n = space < WriteSrcSize ? space : WriteSrcSize;
            if (n > 0) {
                MEM_copy(WriteData, WriteSrc, n);
                WriteData += n;
                WriteSrc += n;
                WriteSrcSize -= n;
                WriteSize += n;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", writeSetup__7cReplayPci);
#ifdef SKIP_ASM
/**
 * Queues @p size bytes of @p data for saving: adds the size to WriteCheckSum.Size and WriteSaveSize and every
 * (signed) byte to WriteCheckSum.CheckSum, then points WriteSrc / WriteSrcSize at it.
 *
 * @param data  the bytes to save
 * @param size  how many bytes
 */
void cReplay::writeSetup(char* data, int size)
{
    WriteCheckSum.Size += size;
    for (int i = 0; i < size; i++) {
        WriteCheckSum.CheckSum += data[i];
    }
    WriteSrc = data;
    WriteSrcSize = size;
    WriteSaveSize += size;
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", cReplay_getSaveData);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void writeHeaderStart__7cReplay(cReplay* self);
extern "C" void writeHeader__7cReplay(cReplay* self);
extern "C" void writeFramesStart__7cReplay(cReplay* self);
extern "C" void writeFrames__7cReplay(cReplay* self);
extern "C" void writeInputStart__7cReplay(cReplay* self);
extern "C" void writeInput__7cReplay(cReplay* self);
extern "C" void writePadStart__7cReplay(cReplay* self);
extern "C" void writePad__7cReplay(cReplay* self);
extern "C" void writeCheckSum__7cReplay(cReplay* self);


/**
 * Produces the next block of the replay save (On Tour getSaveData(tReplayMemCardBlock** data, int& size)).
 *
 * Unless the writer is done (WriteState kWrite_Done), fills WriteBlock from its start: copies pending data
 * (writeBuffered) and runs the writer step for WriteState (0 header start, 1 header, 2 frames start, 3 frames, 4 input
 * start, 5 input, 6 pad start, 7 pad, 8 checksum start, 9 checksum, 10 finish; cReplay::eWriteState) until the
 * 0x4000-byte block is full or the writer is done.
 *
 * @param block  receives WriteBlock
 * @param size  receives the bytes in the block (0 when done)
 * @return true when a block was produced, false when the save is complete
 */
bool cReplay::getSaveData(char** block, int& size)
{
    if (WriteState == kWrite_Done) {
        size = 0;
        return false;
    }
    WriteSize = 0;
    WriteData = (char*)WriteBlock;
    while (WriteSize < 0x4000 && WriteState != kWrite_Done) {
        writeBuffered();
        if (WriteSize >= 0x4000) {
            goto done;
        }
        switch (WriteState) {
        case kWrite_HeaderStart: writeHeaderStart(); break;
        case kWrite_Header: writeHeader(); break;
        case kWrite_FramesStart: writeFramesStart(); break;
        case kWrite_Frames: writeFrames(); break;
        case kWrite_InputStart: writeInputStart(); break;
        case kWrite_Input: writeInput(); break;
        case kWrite_PadStart: writePadStart(); break;
        case kWrite_Pad: writePad(); break;
        case kWrite_CheckSumStart: writeCheckSumStart(); break;
        case kWrite_CheckSum: writeCheckSum(); break;
        case kWrite_Finish: WriteState++; break;
        case kWrite_Done: break;
        }
    }
done:
    size = WriteSize;
    *block = (char*)WriteBlock;
    return true;
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", writeHeaderStart__7cReplay);
#ifdef SKIP_ASM
extern "C" int writeFrameCount__7cReplay(cReplay* self);


/**
 * Builds the 0x28-byte save header in WriteTmp and advances WriteState.
 *
 * Header: magic 0xABCD0002, the frame count (writeFrameCount), SaveFrameTicks, ReplayError, RecordTick,
 * EndRecordTick, the number of players (cAI NumberOfPlayersAllocated) and at +0x20 the podium actor list
 * (cAI_getPodiumActorList). The word at +0x1C is not written, so it keeps whatever WriteTmp held.
 */
void cReplay::writeHeaderStart()
{
    tReplayManSaveHeader* hdr = (tReplayManSaveHeader*)WriteTmp;
    hdr->NumSaveFrames = writeFrameCount();
    cSSXApp* app = SSXApp;
    hdr->SaveFrameTicks = SaveFrameTicks;
    hdr->ReplayError = ReplayError;
    hdr->RecordTick = RecordTick;
    hdr->EndRecordTick = EndRecordTick;
    int mode = app->Game->AI->NumberOfPlayersAllocated;
    hdr->Version = 0xABCD0002;
    hdr->Players = mode;
    app->Game->AI->getPodiumActorList(hdr->PodiumActorList);
    WriteSrc = 0;
    WriteSrcSize = 0;
    WriteState = WriteState + 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/replaysaveload", writeHeader__7cReplay);
#ifdef SKIP_ASM
/**
 * Queues the 0x28-byte header from WriteTmp (writeSetup) and advances WriteState.
 */
void cReplay::writeHeader()
{
    writeSetup(WriteTmp, 40);
    WriteState += 1;
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", writeFrameCount__7cReplay);
#ifdef SKIP_ASM
/**
 * Counts the recorded frames that will be saved: walks FrameList from the oldest frame, leaving out SaveFrame. Leaves
 * WriteFrame null.
 *
 * When it meets SaveFrame it skips it and then steps once more without counting, so the frame after SaveFrame is not
 * counted either; the count is only right when SaveFrame is the newest frame (or absent).
 *
 * @return the number of frames
 */
int cReplay::writeFrameCount()
{
    int count = 0;
    WriteFrame = FrameList.Tail;
    while (WriteFrame) {
        if (WriteFrame == SaveFrame) {
            WriteFrame = WriteFrame->Next;
        } else {
            count++;
        }
        if (WriteFrame) {
            WriteFrame = WriteFrame->Next;
        }
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", writeFramesStart__7cReplay);
#ifdef SKIP_ASM
/**
 * Starts writing frames: WriteFrame = the oldest recorded frame (or the next one when the oldest is SaveFrame),
 * clears WriteBlockData, WriteSrc, WriteSrcSize and WriteFrameCount, and advances WriteState.
 */
void cReplay::writeFramesStart()
{
    cReplayFrame* oldest = FrameList.Tail;
    WriteFrame = oldest;
    if (oldest == SaveFrame) {
        WriteFrame = (cReplayFrame*)(oldest->Next);
    }
    WriteBlockData = 0;
    WriteState += 1;
    WriteSrc = 0;
    WriteSrcSize = 0;
    WriteFrameCount = 0;
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", writeFrames__7cReplay);
#ifdef SKIP_ASM
// PORT: cReplayFramePtr::getFrameBlock is mangled with no parameters (__Fv) but is
// called with (frame, n); bind the 2-arg form to the symbol.
void cReplayFramePtr_getFrameBlock_2(void* frame, int n) __asm__("getFrameBlock__15cReplayFramePtr");



/**
 * Writes the next piece of the recorded frames to the replay save data; one call per step of cReplay_getSaveData.
 *
 * If a frame block is pending (WriteBlockData) it is compressed with HUFF_encode into WriteTmp after a size word and
 * written (cReplay::writeSetup), and the pending block is cleared. Otherwise, while WriteFrame is set, it counts the
 * frame (WriteFrameCount), fetches its block, writes a 40-byte header (tag 0x11111113, size, the words at +0x30/+0x34
 * and +0x20..+0x2C, end tag 0x11111111), makes the block pending and moves WriteFrame to the next frame, skipping
 * SaveFrame. With no frame left it clears WriteSrc / WriteSrcSize and advances WriteState.
 */
void cReplay::writeFrames()
{
    if (((void*)WriteBlockData) != 0) {
        int state = 0;
        int* sized = (int*)WriteTmp;  // a size word, then the encoded bytes
        int n = HUFF_encode(((void*)WriteBlockData), WriteBlockDataSize, sized + 1, &state);
        *((int*)WriteTmp) = n;
        writeSetup((char*)((int*)WriteTmp), n + 4);
        WriteBlockData = 0;
        return;
    }
    if (WriteFrame != 0) {
        WriteFrameCount++;
        cReplayFramePtr_getFrameBlock_2(WriteFrame, 1);
        int* hdr = ((int*)WriteTmp);
        hdr[0] = 0x11111113;
        hdr[2] = WriteFrame->FrameStartTick;
        hdr[3] = WriteFrame->FrameEndTick;
        hdr[1] = WriteFrame->Size;
        hdr[9] = 0x11111111;
        hdr[5] = WriteFrame->Ranking[0];
        hdr[6] = WriteFrame->Ranking[1];
        hdr[7] = WriteFrame->HighlightEndTick[0];
        hdr[8] = WriteFrame->HighlightEndTick[1];
        hdr[7] = WriteFrame->HighlightEndTick[0];
        hdr[8] = WriteFrame->HighlightEndTick[1];
        writeSetup((char*)hdr, 40);
        cReplayFrame* currentFrame = WriteFrame;
        WriteBlockData = currentFrame->Block;
        WriteBlockDataSize = currentFrame->Size;
        cReplayFrame* next = currentFrame->Next;
        WriteFrame = next;
        if (next != 0 && next == SaveFrame) {
            WriteFrame = next->Next;
        }
        return;
    }
    WriteSrc = 0;
    WriteSrcSize = 0;
    WriteState++;
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", writeInputStart__7cReplay);
#ifdef SKIP_ASM
/**
 * Starts writing the input caches: WriteIndexMax = 2 (the InputCache count), WriteIndex 0, no pending cache header or
 * command data, and advances WriteState.
 */
void cReplay::writeInputStart()
{
    WriteIndexMax = 2;
    WriteState += 1;
    WriteCacheSave = 0;
    WriteCmdFrame = 0;
    WriteCmdFrameSize = 0;
    WriteSrc = 0;
    WriteSrcSize = 0;
    WriteIndex = 0;
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", writeInput__7cReplay);
#ifdef SKIP_ASM
/**
 * Writes the next piece of the input caches to the replay save data; one call per step of cReplay_getSaveData.
 *
 * A pending 8-byte cache header (WriteCacheSave) is written first, then the pending command data (WriteCmdFrame,
 * WriteCmdFrameSize) compressed with HUFF_encode after a size word. Otherwise the next InputCache[WriteIndex] is taken:
 * a present cache gets its header prepared in WriteTmp (tag 0x11111112, its chunk count) and its 0x8000-byte buffer
 * (+0xC) queued; a missing one is skipped. After the last cache WriteState is advanced. The words at +0x644 and +0x648
 * are cleared when moving on.
 */
void cReplay::writeInput()
{
    if (((int*)WriteCacheSave) != 0) {
        writeSetup((char*)((int*)WriteCacheSave), 8);
        WriteCacheSave = 0;
        return;
    }
    if (((void*)WriteCmdFrame) != 0) {
        int state = 0;
        int* sized = (int*)WriteTmp;  // a size word, then the encoded bytes
        int n = HUFF_encode(((void*)WriteCmdFrame), WriteCmdFrameSize, sized + 1, &state);
        *((int*)WriteTmp) = n;
        writeSetup((char*)((int*)WriteTmp), n + 4);
        WriteCmdFrame = 0;
        return;
    }
    int cur = WriteIndex;
    if (cur < WriteIndexMax) {
        WriteCmdFrame = 0;
        WriteCacheSave = 0;
        WriteCmdFrameSize = 0;
        cReplayCache* inputCache = InputCache[cur];
        if (inputCache != 0) {
            WriteCmdFrame = inputCache->CmdFrame;
            WriteCacheSave = (tReplayCacheSave*)WriteTmp;
            WriteCmdFrameSize = 0x8000;
            *((int*)WriteTmp) = 0x11111112;
            WriteCacheSave->RecordCursor = inputCache->RecordCursor;
            WriteIndex++;
        } else {
            WriteIndex = cur + 1;
            WriteSrcSize = 0;
            WriteSrc = 0;
        }
    } else {
        WriteState++;
        WriteSrcSize = 0;
        WriteSrc = 0;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", writePadStart__7cReplay);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);

/**
 * Starts the padding: clears WriteTmp and sets WriteRemaining so the save fills 0x7FFF8 bytes (minus the BE data size
 * from cBE::getDataSize and WriteSaveSize); advances WriteState. With the 8-byte checksum that makes 512 KB.
 */
void cReplay::writePadStart()
{
    MEM_fill(WriteTmp, 0, 51200);
    int used = cBE::getBE()->getDataSize() + WriteSaveSize;
    WriteRemaining = 0x7FFF8 - used;
    WriteState += 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/replaysaveload", writePad__7cReplay);
#ifdef SKIP_ASM
/**
 * Queues up to 0x4000 zero bytes of padding from WriteTmp per call until WriteRemaining is used up, then advances
 * WriteState.
 */
void cReplay::writePad()
{
    int left = WriteRemaining;
    if (left > 0) {
        int n = (left < 16385) ? left : 0x4000;
        writeSetup(WriteTmp, n);
        WriteRemaining -= n;
    } else {
        WriteState += 1;
    }
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", writeCheckSumStart__7cReplay);
#ifdef SKIP_ASM
/**
 * Starts the checksum step: advances WriteState and clears WriteSrc / WriteSrcSize.
 */
void cReplay::writeCheckSumStart()
{
    WriteSrc = 0;
    WriteSrcSize = 0;
    WriteState++;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("replay/replaysaveload", writeCheckSum__7cReplay);
#ifdef SKIP_ASM
/**
 * Queues the 8-byte WriteCheckSum (Size, CheckSum) from a copy in WriteTmp and advances WriteState. writeSetup adds
 * the copied bytes to the checksum afterwards, which does not change the bytes already copied.
 */
void cReplay::writeCheckSum()
{
    MEM_copy(WriteTmp, (char*)&WriteCheckSum, 8);
    writeSetup(WriteTmp, 8);
    WriteState += 1;
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", load__7cReplayPc);
#ifdef SKIP_ASM
/**
 * Loads a saved replay from a memory-card buffer and starts playing it.
 *
 * Fails unless its rider count matches the race's AI manager. Sets Loaded, SaveFrameTicks, ReplayError (+0xC != 0),
 * RecordTick and EndRecordTick from the header, clears SaveFrame and PlaybackTick, empties FrameList, then loads each
 * frame (cReplayFrame::loadFrame, from offset 0x28) into a fresh frame added to FrameList and each input cache
 * (cReplayCache::load). Ends in state 8 (kPlaybackLoad) with Cmd 1.
 *
 * @param buf  the saved replay (On Tour char* data)
 * @return true when loaded, false when the rider count differs (On Tour returns bool)
 */
bool cReplay::load(char* buf)
{
    tReplayManSaveHeader* data = (tReplayManSaveHeader*)buf;
    char** pp = &buf;
    if (data->Players != SSXApp->Game->AI->NumberOfPlayersAllocated) {
        return false;
    }
    {
        Loaded = 1;
        SaveFrameTicks = data->SaveFrameTicks;
        ReplayError = data->ReplayError != 0;
        RecordTick = data->RecordTick;
        EndRecordTick = data->EndRecordTick;
        SaveFrame = 0;
        PlaybackTick = 0;
        FrameList.reset();
        *pp = (char*)&data[1];
        for (int i = 0; i < data->NumSaveFrames; i++) {
            cReplayFrame* node = (cReplayFrame*)allocReplayFrame();
            node->loadFrame(pp);
            cReplayFrameList_addFrame_view(&FrameList, node);
        }
        for (int i = 0; i < data->Players; i++) {
            if (InputCache[i] != 0) {
                InputCache[i]->load(pp);
            }
        }
        State = 8;
        Cmd = 1;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("replay/replaysaveload", func_002718A8);
#ifdef SKIP_ASM
/**
 * Returns its first argument; the variadic body only spills its register arguments and does nothing else.
 *
 * No retail caller was found.
 *
 * @return @p self
 */
extern "C" void* func_002718A8(void* self, ...)
{
    return self;
}
#endif
