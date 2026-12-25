#include "common.h"
#include "ui/uistate.h"
#include "camera/camera.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "sound/ssxaudio.h"
#include "main/inputsync.h"
#include "input/inputpad.h"
#include "input/input.h"
#include "main/gamestate.h"
#include "replay/frameptr.h"
#include "replay/replay.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "be/beintmission.h"
#include "online/gamecomm.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "ui/uiengine.h"
#if !RETAIL_VTABLES
#include "placementnew.h"
#endif
#include "visualfx/cutscenetransitionman.h"
#include "wscript/wscriptman.h"
#include "bx/memnew.h"
#include "bx/memory.h"

//100%
INCLUDE_ASM("main/inputsync", __10cInputSyncii);
#ifdef SKIP_ASM
/**
 * Constructs a networked input synchroniser for a latency and a sample count.
 *
 * Stores sendlimit (+0x0) = @p latencyFrames * @p numSamples, latency (+0x4) = (60 / @p numSamples) * @p numSamples,
 * numsamples (+0x8), and clears tick (+0xC) and the synced-pad count (+0x10). cGame::load builds it.
 *
 * @param latencyFrames  the latency in frames
 * @param numSamples  copies per sample
 */
cInputSync::cInputSync(int latencyFrames, int numSamples)
{
    latency = latencyFrames;
    numsamples = numSamples;
    tick = 0;
    numsyncedpads = 0;
    sendlimit = latencyFrames * numSamples;
    latency = (60 / numSamples) * numSamples;
}
#endif

//100%
INCLUDE_ASM("main/inputsync", _$_10cInputSync);
#ifdef SKIP_ASM
/**
 * Destroys a networked input synchroniser: for each synced pad frees its sample ring (cMemMan_free) and deletes its two
 * input objects (+0x10, +0x14 of the pad), then frees the object when bit 0 of g++'s delete flag is set.
 *
 * cGame::purge calls it.
 */
cInputSync::~cInputSync()
{
    int i;
    for (i = 0; i < numsyncedpads; i++) {
        cInputSync_SyncedPad* entry = &((&syncedpads[0]))[i];
        if (((void*)entry->samples))
            cMemMan_free(((void*)entry->samples));
        operator_delete(((int*)entry->destinationpad));
        operator_delete(((int*)entry->input));
    }
}
#endif

//100%
INCLUDE_ASM("main/inputsync", createlocalinput__10cInputSyncP6cInput);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.
extern "C" void MEM_fill(void* dst, int value, int size);

/**
 * Wraps a local player's input in a network-synchronised input and returns the wrapper.
 *
 * Takes the next synced pad entry, allocates and clears its sample ring ("InputSamples", 100 bytes per sample,
 * each marked 0x18), records the real input's pad as the source, allocates the "SyncedPad" (its button count
 * zeroed) and builds a "SyncedInput" on it with the real input's map.
 *
 * @param realinput  the real input (On Tour realinput)
 * @return the synced input that replaces it
 */
cInput* cInputSync::createlocalinput(cInput* realinput)
{
    cInputSync_SyncedPad* syncedPad = &((&syncedpads[0]))[numsyncedpads++];
    syncedPad->samples = (cInputSync_PadSample*)operator_new(latency * 100, "InputSamples", 0, 0);
    MEM_fill(syncedPad->samples, 0, latency * 100);
    for (int i = 0; i < latency; i++) {
        (syncedPad->samples)[i].NumButtons = 0x18;
    }
    syncedPad->readpos = 0;
    syncedPad->writepos = sendlimit;
    syncedPad->sourcepad = realinput->Pad;
    syncedPad->destinationpad = (cInputPad*)cMemMan_alloc(676, "SyncedPad", 0, 0);
    syncedPad->destinationpad->NumButtons = 0;
    cInput* syncedInput = new ("SyncedInput", 0, 0) cInput(syncedPad->destinationpad, realinput->Map);
    syncedPad->input = syncedInput;
    return syncedInput;
}
#endif

//100%
INCLUDE_ASM("main/inputsync", createremoteinput__10cInputSyncP9cInputMap);
#ifdef SKIP_ASM
/**
 * Creates a network-synchronised input for a remote player, fed only from received samples.
 *
 * Like cInputSync::createlocalinput, but the entry has no source pad (0) and the "SyncedInput" is built on
 * @p realinputmap, the input map to use.
 *
 * @param realinputmap  the input map (On Tour realinputmap)
 * @return the synced input
 */
cInput* cInputSync::createremoteinput(cInputMap* realinputmap)
{
    cInputSync_SyncedPad* syncedPad = &((&syncedpads[0]))[numsyncedpads++];
    syncedPad->samples = (cInputSync_PadSample*)operator_new(latency * 100, "InputSamples", 0, 0);
    MEM_fill(syncedPad->samples, 0, latency * 100);
    for (int i = 0; i < latency; i++) {
        (syncedPad->samples)[i].NumButtons = 0x18;
    }
    syncedPad->readpos = 0;
    syncedPad->writepos = sendlimit;
    syncedPad->sourcepad = 0;
    syncedPad->destinationpad = (cInputPad*)cMemMan_alloc(676, "SyncedPad", 0, 0);
    syncedPad->destinationpad->NumButtons = 0;
    cInput* syncedInput = new ("SyncedInput", 0, 0) cInput(syncedPad->destinationpad, realinputmap);
    syncedPad->input = syncedInput;
    return syncedInput;
}
#endif

extern "C" void decompressinput__10cInputSyncP20cInputSync_PadSamplePc(cInputSync* self, cInputSync_PadSample* out, char* buf);

//100%
INCLUDE_ASM("main/inputsync", cInputSync_preupdate);
#ifdef SKIP_ASM
// FAKEMATCH: redundant pointer local `psp` (`SyncedPad* psp = &syncedpads[i]; SyncedPad& sp = *psp;`) adds the one RTL
// insn
// that puts the outer loop over loop.c's 257-insn hoist threshold, so the constant 24 is not hoisted into s5; plain
// form 97.12%
// (99.69% with a ternary clamp). Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
struct sPackSrc_7B28;
extern "C" void decompressinput__10cInputSyncP20cInputSync_PadSamplePc(cInputSync* self, cInputSync_PadSample* src, char* buf);
extern "C" void sendClientInput__10cInputSyncP20cInputSync_PadSample(cInputSync* self, cInputSync_PadSample* src);
extern "C" void MEM_fill(void* dst, int value, int size);
extern "C" int readPacket__9cGameCommiPvi(void* self, int ch, void* dst, int size);
extern "C" float getLatency__9cGameComm(void* self);

// cInputSync::preupdate (On Tour name and member names; the SSX 3 version differs in structure).
// cGameComm::mGameComm through On Tour's GameComm() accessor.
static inline cGameComm* GameComm() { return cGameComm_mGameComm; }



// On Tour's inline cInputPad::getNumButtons / getButtonValue (a value past NumButtons reads 0).
static inline int cInputPad_getNumButtonsInline(cInputPad* pad)
{
    return pad->NumButtons;
}

static inline float cInputPad_getButtonValueInline(cInputPad* pad, int k)
{
    return k < pad->NumButtons ? pad->Buttons[k].Value : 0.0f;
}


struct cInputSync_2373B8 {
    int sendlimit;                      // 0x00
    int latency;                        // 0x04: ring size
    int numsamples;                     // 0x08: copies per sample
    int tick;                           // 0x0C
    int numsyncedpads;                  // 0x10
    cInputSync_SyncedPad syncedpads[1];     // 0x14
};

/**
 * Fills the synced pads' sample rings for this frame: reads remote samples from the network and samples the local pads.
 *
 * Does nothing until cGameComm_mGameComm's mState is 14 or more. A remote pad (no source pad) takes compressed samples
 * from cGameComm::readPacket while its ring has room, or, offline, neutral samples; each is decompressed (cInputSync::decompressinput)
 * and written numsamples times. A local pad, while under the send limit, samples its buttons every numsamples ticks,
 * sends them (cInputSync::sendClientInput), queues them, and recomputes the send limit from the connection's latency (cGameComm::getLatency)
 * divided by the frame time (SSXApp->TimerPeriod), at least 2 samples, capped at the ring size. cGame::update calls it.
 */
extern "C" void cInputSync_preupdate(cInputSync* self)
{
    cInputSync_PadSample sample;
    cInputSync_CompressedSample compsample;
    if (GameComm()->mState < 14) {
        return;
    }
    for (int i = 0; i < self->numsyncedpads; i++) {
        cInputSync_SyncedPad* psp = &((&self->syncedpads[0]))[i];
        cInputSync_SyncedPad& sp = *psp;
        if (sp.sourcepad == 0) {
            cGameComm* gc = GameComm();
            int net = gc->mSyncInput != 0 && gc->mError == 0 && gc->mConnected != 0;
            if (net) {
                while (sp.writepos - sp.readpos < self->latency - (self->numsamples - 1) &&
                       readPacket__9cGameCommiPvi(GameComm(), 0, &compsample, sizeof(compsample))) {
                    decompressinput__10cInputSyncP20cInputSync_PadSamplePc(self, (&sample), (char*)&compsample);
                    for (int j = 0; j < self->numsamples; j++) {
                        (sp.samples)[sp.writepos % self->latency] = sample;
                        sp.writepos++;
                    }
                }
            } else {
                MEM_fill(&compsample, 0, sizeof(compsample));
                compsample.NumButtons = 24;
                decompressinput__10cInputSyncP20cInputSync_PadSamplePc(self, (&sample), (char*)&compsample);
                while (sp.writepos - sp.readpos < self->latency - (self->numsamples - 1)) {
                    for (int j = 0; j < self->numsamples; j++) {
                        (sp.samples)[sp.writepos % self->latency] = sample;
                        sp.writepos++;
                    }
                }
            }
        } else if (sp.writepos - sp.readpos < self->sendlimit - (self->numsamples - 1)) {
            self->tick++;
            if (self->tick % self->numsamples == 0) {
                cInputSync_PadSample localsample;
                localsample.NumButtons = cInputPad_getNumButtonsInline(sp.sourcepad);
                for (int j = 0; j < localsample.NumButtons; j++) {
                    localsample.Buttons[j] = cInputPad_getButtonValueInline(sp.sourcepad, j);
                }
                sendClientInput__10cInputSyncP20cInputSync_PadSample(self, (&localsample));
                for (int j = 0; j < self->numsamples; j++) {
                    (sp.samples)[sp.writepos % self->latency] = localsample;
                    sp.writepos++;
                }
                int n = (int)(getLatency__9cGameComm(GameComm()) / SSXApp->TimerPeriod);
                if (!(1 < n)) {
                    n = 2;
                }
                self->sendlimit = n * self->numsamples;
                if (self->latency < self->sendlimit) {
                    self->sendlimit = self->latency;
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/inputsync", postupdate__10cInputSync);
#ifdef SKIP_ASM
/**
 * Input sync step after the game update: does nothing in this build.
 */
void cInputSync::postupdate()
{
}
#endif

//100%
INCLUDE_ASM("main/inputsync", cInputSync_aiinputready);
#ifdef SKIP_ASM
/**
 * Tells whether every synced pad has a sample ready for the AI update.
 *
 * False while cGameComm_mGameComm's state is below 14, while it is unpausing (flag or timer), or when any pad's
 * read position equals its write position.
 *
 * @return true when input is ready
 */
bool cInputSync::aiinputready()
{
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm->mState < 14) {
        return false;
    }
    int busy = gameComm->mUnPauseFlag != 0 || gameComm->mUnPauseTimer > 0;
    if (busy) {
        return false;
    }
    int i;
    for (i = 0; i < numsyncedpads; i++) {
        cInputSync_SyncedPad* slot = &((&syncedpads[0]))[i];
        if (slot->readpos == slot->writepos) {
            return false;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("main/inputsync", aiupdate__10cInputSync);
#ifdef SKIP_ASM
/**
 * Feeds the synced pads their next received input sample, once every player's input for the frame is there.
 *
 * Returns false while cGameComm_mGameComm's state is below 14 or cInputSync_aiinputready says inputs are not ready;
 * otherwise, for each synced pad, passes the current sample (cursor modulo the ring size) to cInputPad::update and
 * advances it.
 *
 * @return true when the pads were updated
 */
bool cInputSync::aiupdate()
{
    if (cGameComm_mGameComm->mState < 14) {
        return false;
    }
    if (!aiinputready()) {
        return false;
    }
    int i;
    for (i = 0; i < numsyncedpads; i++) {
        cInputSync_SyncedPad* syncedPad = &((&syncedpads[0]))[i];
        cInputSync_PadSample* inputSample = &(syncedPad->samples)[syncedPad->readpos % latency];
        syncedPad->destinationpad->update(inputSample->NumButtons, &inputSample->Buttons[0]);
        syncedPad->readpos++;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("main/inputsync", sendClientInput__10cInputSyncP20cInputSync_PadSample);
#ifdef SKIP_ASM
extern "C" int compressinput__10cInputSyncP20cInputSync_PadSampleP27cInputSync_CompressedSample(cInputSync* self, cInputSync_PadSample* src, cInputSync_CompressedSample* dst);

/**
 * Sends one local pad sample: compresses it, decompresses it back into @p src, and posts it on the network when the
 * session is synced, error-free and connected.
 *
 * Uses cInputSync::compressinput and cInputSync::decompressinput, then cGameComm::writePacket(cGameComm_mGameComm, 0, buffer, length). Decompressing back
 * makes the local copy match what the peer receives.
 *
 * @param src  the pad sample (button count and values)
 */
void cInputSync::sendClientInput(cInputSync_PadSample* src)
{
    char buf[32];
    int len = compressinput(src, (cInputSync_CompressedSample*)buf);
    decompressinput(src, buf);
    cGameComm* gameComm = cGameComm_mGameComm;
    int ok = gameComm->mSyncInput != 0 && gameComm->mError == 0 && gameComm->mConnected != 0;
    if (ok) {
        cGameComm_mGameComm->writePacket(0, buf, len);
    }
}
#endif

//100%
INCLUDE_ASM("main/inputsync", compressinput__10cInputSyncP20cInputSync_PadSampleP27cInputSync_CompressedSample);
#ifdef SKIP_ASM
/**
 * Compresses a pad sample: each button value times 255 becomes a byte, and only the non-zero bytes are kept, with a bit
 * mask.
 *
 * Writes the button count, three mask bytes (bit i set for a non-zero button i) and the kept bytes to @p dst.
 *
 * @param src  the pad sample (count, float values)
 * @param dst  the compressed sample
 * @return the compressed size in bytes (4 + the kept bytes)
 */
int cInputSync::compressinput(cInputSync_PadSample* src, cInputSync_CompressedSample* dst)
{
    int i;
    int j;
    int n;
    dst->NumButtons = src->NumButtons;
    for (j = 0; j < 3; j++) {
        dst->NonZeroBitBytes[j] = 0;
    }
    n = 0;
    for (i = 0; i < src->NumButtons; i++) {
        unsigned char quantized = (int)(src->Buttons[i] * 255.0f);
        if (quantized != 0) {
            dst->NonZeroBitBytes[i >> 3] |= 1 << (i & 7);
            dst->NonZeroBytes[n++] = quantized;
        }
    }
    return n + 4;
}
#endif

//100%
INCLUDE_ASM("main/inputsync", decompressinput__10cInputSyncP20cInputSync_PadSamplePc);
#ifdef SKIP_ASM
/**
 * Decompresses a pad sample: buttons whose mask bit is set take the next byte / 255, the others 0.
 *
 * Clears the 24 button values first.
 *
 * @param out  the pad sample written
 * @param buf  the compressed sample
 */
void cInputSync::decompressinput(cInputSync_PadSample* out, char* buf)
{
    cInputSync_CompressedSample* in = (cInputSync_CompressedSample*)buf;
    out->NumButtons = in->NumButtons;
    MEM_fill(out->Buttons, 0, 0x60);
    int k = 0;
    int i;
    for (i = 0; i < out->NumButtons; i++) {
        if ((in->NonZeroBitBytes[i >> 3] >> (i & 7)) & 1) {
            out->Buttons[i] = in->NonZeroBytes[k++] * (1.0f / 255.0f);
        } else {
            out->Buttons[i] = 0.0f;
        }
    }
}
#endif
