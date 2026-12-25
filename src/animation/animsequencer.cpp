#include "common.h"
#include "eefpu.h"
#include "animation/animdatabase.h"
#include "bx/math3d.h"
#include "animation/animsequencer.h"
#include "animation/rideranimbase.h"
#include "bx/memory.h"
#include "minmax.h"
#include "replay/bxreplayframe.h"
#include "bx/memnew.h"

//100%
INCLUDE_ASM("animation/animsequencer", __13cAnimSequencei);
#ifdef SKIP_ASM
/**
 * Constructs an animation sequence with id @p sequenceID (SequenceID) and default state.
 *
 * The three sub-animations are marked inactive, OrientationOffset becomes tPose::Identity, the bone Mask -1, IsFlipped
 * and Priority 0, TimeScale, CurrentWeight and TargetWeight 1, and the fade timer, fade-out-expire flag, fade times,
 * trigger list, event flags, EndEvent and CheckTriggersAtCurrentFrame are cleared.
 *
 * @param sequenceID  the sequence id (the AI anim id for rider sequences)
 */
// PORT: Mask and Events are 64-bit (sd)
cAnimSequence::cAnimSequence(int sequenceID)
{
    SequenceID = sequenceID;
    for (int i = 2; i >= 0; i--)
    {
        SubAnims[i].IsActive = 0;
    }
    OrientationOffset = tPose::Identity;
    Mask = -1;
    IsFlipped = 0;
    Priority = 0;
    TimeScale = 1.0f;
    WeightTimer = 0.0f;
    CurrentWeight = 1.0f;
    TargetWeight = 1.0f;
    IsFadeOutExpire = 0;
    EndFadeTime = 0;
    StartFadeTime = 0;
    Events.IsJustChanged = 0;
    Events.IsSet = 0;
    Triggers = 0;
    EndEvent = 0;
    CheckTriggersAtCurrentFrame = 0;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", updateSubAnim__13cAnimSequenceif);
#ifdef SKIP_ASM
extern "C" void checkTriggers__13cAnimSequenceff(cAnimSequence* self, float from, float to);
extern "C" void checkTriggersAtTime__13cAnimSequencef(cAnimSequence* self, float time);
extern "C" void setEndTriggers__13cAnimSequence(cAnimSequence* self);

static inline void fire_003135B0(cAnimSequence* self, float from, float to)
{
    self->checkTriggers(from, to);
}

/**
 * Advances sub-animation @p i of the sequence by @p dt, holding or wrapping at its ends and firing its triggers.
 *
 * The step is dt x the slot's TimeScale x the sequence's TimeScale. For slot 0 only: the just-changed event bits
 * (Events.IsJustChanged) and EndEvent are cleared first, and if CheckTriggersAtCurrentFrame is set (by
 * cAnimSequence::setSubAnimTime) the triggers at the old time fire (cAnimSequence::checkTriggersAtTime) and the flag is cleared. A hold slot (type 0)
 * clamps to [0, length] and at either end sets the end triggers (cAnimSequence::setEndTriggers); a loop slot outside the range is
 * wrapped by whole lengths, the end triggers are set, and the timed triggers over the wrapped span fire
 * (cAnimSequence::checkTriggers, split at the wrap point). Triggers fire only for slot 0. Stores the new time in the slot.
 *
 * @param i  the sub-animation slot, 0-2
 * @param dt  the time step
 * @return always 0
 */
int cAnimSequence::updateSubAnim(int i, float dt)
{
    float startTime = SubAnims[i].Time;
    float len = SubAnims[i].TotalTime;
    float newTime = startTime + SubAnims[i].TimeScale * TimeScale * dt;
    if (i == 0) {
        Events.IsJustChanged = 0;
        EndEvent = 0;
        if (CheckTriggersAtCurrentFrame != 0) {
            checkTriggersAtTime(startTime);
            CheckTriggersAtCurrentFrame = 0;
        }
    }
    if (SubAnims[i].Type == 0) {
        if (newTime <= 0.0f) {
            newTime = 0.0f;
            if (i == 0) {
                setEndTriggers();
            }
        } else if (len <= newTime) {
            newTime = len;
            if (i == 0) {
                setEndTriggers();
            }
        }
        if (i == 0) {
            fire_003135B0(this, startTime, newTime);
        }
    } else if (newTime < 0.0f || len <= newTime) {
        int n = (int)FloorF(newTime / len);
        newTime -= len * (float)n;
        if (i == 0) {
            setEndTriggers();
            if (n >= 2) {
                fire_003135B0(this, 0.0f, len);
            } else if (n < -1) {
                fire_003135B0(this, len, 0.0f);
            } else if (n == 1) {
                if (startTime <= newTime) {
                    fire_003135B0(this, 0.0f, len);
                } else {
                    fire_003135B0(this, startTime, len);
                    fire_003135B0(this, 0.0f, newTime);
                }
            } else if (n == -1) {
                if (newTime <= startTime) {
                    fire_003135B0(this, len, 0.0f);
                } else {
                    fire_003135B0(this, startTime, 0.0f);
                    fire_003135B0(this, len, newTime);
                }
            }
        }
    } else if (i == 0) {
        fire_003135B0(this, startTime, newTime);
    }
    SubAnims[i].Time = newTime;
    return 0;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", updateWeight__13cAnimSequencef);
#ifdef SKIP_ASM
/**
 * Steps the sequence's weight fade by @p dt; returns true when the fade ends on a sequence marked to expire.
 *
 * While the fade time left (+0x9C) is nonzero the current weight (+0x94) moves linearly toward the target (+0x98): by
 * dt / time left of the remaining difference. When @p dt reaches the time left the weight snaps to the target, the
 * timer is cleared, and the result is true if the fade-out-expire flag (+0xA0, set by cAnimSequence::fadeOutAndExpire)
 * is set.
 *
 * @param dt  the time step
 * @return true when a fade-out-and-expire just finished
 */
// Moves value toward target over the remaining time; returns true when the blend
// finishes and notify is set.
bool cAnimSequence::updateWeight(float dt)
{
    float timeLeft = WeightTimer;
    if (timeLeft != 0.0f)
    {
        if (timeLeft <= dt)
        {
            CurrentWeight = TargetWeight;
            WeightTimer = 0.0f;
            if (IsFadeOutExpire != 0)
            {
                return true;
            }
        }
        else
        {
            float current = CurrentWeight;
            WeightTimer = timeLeft - dt;
            CurrentWeight = current + (dt / timeLeft) * (TargetWeight - current);
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", checkTriggers__13cAnimSequenceff);
#ifdef SKIP_ASM
/**
 * Fires every timed trigger whose time lies in (@p from, @p to], or in [@p to, @p from) when playing backwards.
 *
 * Walks the trigger list (+0xAC) and skips end triggers. Firing sets the trigger's id bit in the event flags (+0xB0)
 * and, if it was clear, also in the just-changed flags (+0xB8). Does nothing when @p from equals @p to.
 *
 * @param from  the time before the step
 * @param to  the time after the step
 */
// Fires every kind-0 event whose time lies in (from, to] (or [to, from) when
// playing backwards).
void cAnimSequence::checkTriggers(float from, float to)
{
    if (from == to)
    {
        return;
    }
    int forward = from <= to;
    for (tTrigger* event = Triggers; event != 0; event = event->Next)
    {
        if (event->IsEndTrigger == 0)
        {
            float eventTime = event->TriggerTime;
            if (forward)
            {
                if (!(from < eventTime && eventTime <= to))
                    continue;
            }
            else
            {
                if (!(to <= eventTime && eventTime < from))
                    continue;
            }
            ulong bit = (ulong)1 << event->ID;
            ulong old = Events.IsSet;
            Events.IsSet = old | bit;
            Events.IsJustChanged |= bit & ~old;
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", checkTriggersAtTime__13cAnimSequencef);
#ifdef SKIP_ASM
/**
 * Fires every timed trigger whose time equals @p time exactly (used after the playback time is set directly).
 *
 * Sets each match's id bit in the event flags (+0xB0) and, if newly set, in the just-changed flags (+0xB8).
 *
 * @param time  the time to check
 */
void cAnimSequence::checkTriggersAtTime(float time)
{
    for (tTrigger* event = Triggers; event != 0; event = event->Next)
    {
        if (event->IsEndTrigger == 0 && event->TriggerTime == time)
        {
            ulong bit = (ulong)1 << event->ID;
            ulong old = Events.IsSet;
            Events.IsSet = old | bit;
            Events.IsJustChanged |= bit & ~old;
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", setEndTriggers__13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Marks the sequence ended (+0xC0 = 1) and fires every end trigger of its list (+0xAC).
 *
 * Each end trigger's id bit is set in the event flags (+0xB0) and, if newly set, in the just-changed flags (+0xB8).
 */
void cAnimSequence::setEndTriggers()
{
    EndEvent = 1;
    for (tTrigger* event = Triggers; event != 0; event = event->Next)
    {
        if (event->IsEndTrigger != 0)
        {
            ulong bit = (ulong)1 << event->ID;
            ulong old = Events.IsSet;
            Events.IsSet = old | bit;
            Events.IsJustChanged |= bit & ~old;
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", fadeWeight__13cAnimSequenceff);
#ifdef SKIP_ASM
/**
 * Starts fading the sequence's blend weight towards @p targetWeight over @p time.
 *
 * Stores TargetWeight and WeightTimer and clears IsFadeOutExpire (On Tour's cAnimSequence::fadeWeight(float
 * targetWeight, float time) with the same field layout).
 *
 * @param targetWeight  the weight to reach
 * @param time  the fade time
 */
void cAnimSequence::fadeWeight(float targetWeight, float time)
{
    TargetWeight = targetWeight;
    WeightTimer = time;
    IsFadeOutExpire = 0;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", fadeOutAndExpire__13cAnimSequencef);
#ifdef SKIP_ASM
/**
 * Starts fading the sequence out and marks it to be removed when the fade ends.
 *
 * The fade-out time (+0x9C) becomes @p time unless a fade-out is already running (fade-in +0x98 is 0, +0x9C nonzero) and
 * is shorter; then the fade-in (+0x98) is cleared and the expire flag (+0xA0) set.
 *
 * @param time  the fade-out time in seconds (On Tour time)
 */
void cAnimSequence::fadeOutAndExpire(float time)
{
    if (TargetWeight != 0.0f || WeightTimer == 0.0f || time < WeightTimer)
    {
        WeightTimer = time;
    }
    TargetWeight = 0.0f;
    IsFadeOutExpire = 1;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", addTrigger__13cAnimSequencefi);
#ifdef SKIP_ASM
/**
 * Adds a timed trigger to the sequence: an event to fire when playback reaches a time.
 *
 * Pushes a 16-byte node (tag 'AnimTrigger') on the list at +0xAC: {@p key, 0 = timed trigger, @p weight, next}.
 *
 * @param key  the trigger's event id (On Tour id)
 * @param weight  the time it fires at (On Tour time); the current name is misleading
 */
void cAnimSequence::addTrigger(float weight, int key)
{
    tTrigger* n = (tTrigger*)cMemMan_alloc(0x10, "AnimTrigger", 0x20000000, 0);
    tTrigger* old = Triggers;
    Triggers = (tTrigger*)n;
    n->ID = key;
    n->TriggerTime = weight;
    n->Next = old;
    n->IsEndTrigger = 0;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", addEndTrigger__13cAnimSequencei);
#ifdef SKIP_ASM
/**
 * Adds a trigger that fires when the sequence ends.
 *
 * Pushes a 16-byte node (tag 'AnimTrigger') on the list at +0xAC: {@p key, 1 = end trigger, 0, next}.
 *
 * @param key  the trigger's event id (On Tour id)
 */
void cAnimSequence::addEndTrigger(int key)
{
    tTrigger* n = (tTrigger*)cMemMan_alloc(0x10, "AnimTrigger", 0x20000000, 0);
    tTrigger* old = Triggers;
    Triggers = (tTrigger*)n;
    n->ID = key;
    n->IsEndTrigger = 1;
    n->Next = old;
    (*(int*)&n->TriggerTime) = 0;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", removeTrigger__13cAnimSequenceif);
#ifdef SKIP_ASM
/**
 * Removes the sequence's first timed trigger with event id @p id and time @p time.
 *
 * Walks the trigger list at +0xAC (16-byte nodes: id, end-trigger flag, time, next); a node matches when its id and
 * time are equal and its end-trigger flag is 0. The match is unlinked and freed with operator_delete. Counterpart of
 * cAnimSequence::addTrigger, as cAnimSequence::removeEndTrigger is of cAnimSequence::addEndTrigger.
 *
 * @param id  the trigger's event id
 * @param time  the time the trigger fires at
 */
void cAnimSequence::removeTrigger(int id, float time)
{
    tTrigger** link;
    for (link = (tTrigger**)(&Triggers); *link != 0; link = &(*link)->Next) {
        tTrigger* n = *link;
        if (n->ID == id && n->TriggerTime == time && n->IsEndTrigger == 0) {
            *link = n->Next;
            operator_delete((int*)n);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", removeEndTrigger__13cAnimSequencei);
#ifdef SKIP_ASM
/**
 * Removes the sequence's first end trigger with the given id.
 *
 * Walks the trigger list (+0xAC); timed triggers with the same id are skipped.
 *
 * @param key  the trigger's event id (On Tour id)
 */
void cAnimSequence::removeEndTrigger(int key)
{
    tTrigger** pp;
    for (pp = (tTrigger**)&Triggers; *pp != 0; pp = &(*pp)->Next)
    {
        if ((*pp)->ID == key)
        {
            tTrigger* n = *pp;
            if (n->IsEndTrigger != 0)
            {
                *pp = n->Next;
                operator_delete((int*)n);
                return;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", removeAllTriggers__13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Frees all of the sequence's triggers.
 *
 * Pops and deletes nodes from the list at +0xAC until it is empty.
 */
void cAnimSequence::removeAllTriggers()
{
    while ((char*)Triggers != 0)
    {
        tTrigger* node = Triggers;
        Triggers = (tTrigger*)node->Next;
        operator_delete((int*)node);
    }
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", cAnimSequence_setSubAnim);
#ifdef SKIP_ASM
/**
 * Puts an animation into one of the sequence's sub-animation slots.
 *
 * SubAnims[@p i] gets @p anim as its AnimID and its TotalTime, (frame count - 1) / 30 s, read from the bank (@p anim &
 * 0xFF) of cAnimDataBase_TheAnimDataBase, clip (@p anim >> 8). An inactive slot is also reset (Time 0, TimeScale and
 * Weight 1, IsActive, Type 0) and CheckTriggersAtCurrentFrame is set.
 *
 * @param i  the sub-animation slot (On Tour sub)
 * @param anim  the animation: bank in the low byte, clip above it (On Tour tAnimID)
 */
void cAnimSequence::setSubAnim(int i, int anim)
{
    (SubAnims + i)->AnimID = anim;
    char* clip = (char*)cAnimDataBase_TheAnimDataBase->DataSources[anim & 0xFF];
    char* clipEntry = (char*)(((unsigned)anim >> 8) * 0x14 + *(int*)(clip + 0x8));
    SubAnims[i].TotalTime = (*(unsigned short*)(clipEntry + 0xC) - 1) * (1.0f / 30.0f);
    if (SubAnims[i].IsActive == 0)
    {
        SubAnims[i].Time = 0;
        SubAnims[i].TimeScale = 1.0f;
        SubAnims[i].Weight = 1.0f;
        SubAnims[i].IsActive = 1;
        SubAnims[i].Type = 0;
        CheckTriggersAtCurrentFrame = 1;
    }
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", setSubAnimTime__13cAnimSequenceif);
#ifdef SKIP_ASM
/**
 * Sets the current time of sub-animation slot @p index and sets CheckTriggersAtCurrentFrame.
 *
 * Stores SubAnims[@p index].Time. CheckTriggersAtCurrentFrame is also set by cAnimSequence_setSubAnim when it activates
 * a slot. cAnimSequencer_playAndHold and playAndLoop use it
 * for the start time; riders use it to jump to a frame.
 *
 * @param index  the sub-animation slot
 * @param val  the time in seconds
 */
void cAnimSequence::setSubAnimTime(int index, float val)
{
    SubAnims[index].Time = val;
    CheckTriggersAtCurrentFrame = 1;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", setSubAnimTimeScale__13cAnimSequenceif);
#ifdef SKIP_ASM
/**
 * Sets the time scale (playback speed) of sub-animation slot @p index of @p sequence.
 *
 * Stores @p fparg0 at +0x8 of the 0x1C-byte slot (at +0xC + index * 0x1C of the sequence), the field
 * cAnimSequence_setSubAnim resets to 1.
 *
 * @param index  the sub-animation slot
 * @param fparg0  the time scale
 */
void cAnimSequence::setSubAnimTimeScale(int index, float fparg0)
{
    SubAnims[index].TimeScale = fparg0;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", setSubAnimWeight__13cAnimSequenceif);
#ifdef SKIP_ASM
/**
 * Sets the blend weight of sub-animation slot @p index.
 *
 * Stores @p val in SubAnims[@p index].Weight; cAnimSequence::getNetWeight multiplies it into the slot's net weight.
 * ai/rideranim cross-fades two slots with it (w and 1 - w).
 *
 * @param index  the sub-animation slot
 * @param val  the weight, normally 0-1
 */
void cAnimSequence::setSubAnimWeight(int index, float val)
{
    SubAnims[index].Weight = val;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", setSubAnimType__13cAnimSequenceii);
#ifdef SKIP_ASM
/**
 * Sets the play type of sub-animation slot @p index: 0 plays once and holds the last frame, 1 loops.
 *
 * Stores @p val in SubAnims[@p index].Type. cAnimSequencer_playAndHold passes 0 and cAnimSequencer_playAndLoop 1.
 *
 * @param index  the sub-animation slot
 * @param val  the play type (0 hold, 1 loop)
 */
void cAnimSequence::setSubAnimType(int index, int val)
{
    SubAnims[index].Type = val;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", resetSubAnim__13cAnimSequencei);
#ifdef SKIP_ASM
/**
 * Marks sub-animation slot @p index of @p sequence inactive.
 *
 * Clears the active flag at +0x14 of the 0x1C-byte slot (+0x18 + index * 0x1C); cAnimSequencer::getAnimBlendFrames
 * skips inactive slots, and cAnimSequence_setSubAnim reinitialises the slot the next time it fills it.
 *
 * @param index  the sub-animation slot
 */
void cAnimSequence::resetSubAnim(int index)
{
    SubAnims[index].IsActive = 0;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", getNetWeight__13cAnimSequencei);
#ifdef SKIP_ASM
/**
 * Returns the effective blend weight of sub-animation slot @p i, with the sequence's start and end fades applied.
 *
 * The weight is the sequence's CurrentWeight times the slot's Weight. While the slot's Time is below StartFadeTime it
 * is limited to time / start fade; while the time left (the slot's TotalTime minus its Time) is below EndFadeTime it
 * is limited to time left / end fade.
 *
 * @param i  the sub-animation slot
 * @return the net weight
 */
float cAnimSequence::getNetWeight(int i)
{
    float time = SubAnims[i].Time;
    float w = CurrentWeight * SubAnims[i].Weight;
    float end = SubAnims[i].TotalTime;
    if (time < StartFadeTime)
    {
        w = MinOf(time / StartFadeTime, w);
    }
    float rem = end - time;
    if (rem < EndFadeTime)
    {
        w = MinOf(rem / EndFadeTime, w);
    }
    return w;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", writeToReplayFrame__13cAnimSequenceP14cBxReplayFrame);
#ifdef SKIP_ASM
// Writes n bytes at p to the stream (its write, slot 1).
static inline void Ser_313DD0(cBxReplayFrame* s, const void* p, int n)
{
    s->write((const char*)p, n);
}

class cAsStream;

/**
 * Writes an animation sequence to @p stream: its fields, then the number of triggers and each trigger.
 *
 * Each write goes through the stream's write (slot 1: data, size). Fields written: SequenceID, the
 * three SubAnims (84), OrientationOffset (0x20), IsFlipped, Priority, Mask (8), TimeScale .. StartFadeTime (4 each),
 * Events (0x10), EndEvent and CheckTriggersAtCurrentFrame. Then the count of the Triggers list and each 16-byte
 * tTrigger, Next pointer included. cAnimSequence_readFromReplayFrame reads the same format back.
 *
 * @param stream  the output stream
 */
void cAnimSequence::writeToReplayFrame(cBxReplayFrame* stream)
{
    cAnimSequence* self = (cAnimSequence*)this;
    cBxReplayFrame* streamPtr = stream;
    Ser_313DD0(streamPtr, &self->SequenceID, 0x4);
    Ser_313DD0(streamPtr, &self->SubAnims[0], 84);
    Ser_313DD0(streamPtr, &self->OrientationOffset, 0x20);
    Ser_313DD0(streamPtr, &self->IsFlipped, 0x4);
    Ser_313DD0(streamPtr, &self->Priority, 0x4);
    Ser_313DD0(streamPtr, &self->Mask, 0x8);
    Ser_313DD0(streamPtr, &self->TimeScale, 0x4);
    Ser_313DD0(streamPtr, &self->CurrentWeight, 0x4);
    Ser_313DD0(streamPtr, &self->TargetWeight, 0x4);
    Ser_313DD0(streamPtr, &self->WeightTimer, 0x4);
    Ser_313DD0(streamPtr, &self->IsFadeOutExpire, 0x4);
    Ser_313DD0(streamPtr, &self->EndFadeTime, 0x4);
    Ser_313DD0(streamPtr, &self->StartFadeTime, 0x4);
    Ser_313DD0(streamPtr, &self->Events, 0x10);
    Ser_313DD0(streamPtr, &self->EndEvent, 0x4);
    Ser_313DD0(streamPtr, &self->CheckTriggersAtCurrentFrame, 0x4);
    int n = 0;
    tTrigger* trigger = self->Triggers;
    if (trigger != 0) {
        int count = 0;
        do {
            trigger = trigger->Next;
            count++;
        } while (trigger != 0);
        n = count;
    }
    Ser_313DD0(streamPtr, &n, 4);
    for (trigger = self->Triggers; trigger; trigger = trigger->Next) {
        Ser_313DD0(streamPtr, trigger, 0x10);
    }
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", cAnimSequence_readFromReplayFrame);
#ifdef SKIP_ASM
// Reads n bytes from the stream into p (its read, slot 2).
static inline void Read_314050(cBxReplayFrame* s, void* p, int n)
{
    s->read((char*)p, n);
}

/**
 * Reads an animation sequence from @p stream in the format cAnimSequence::writeToReplayFrame writes, rebuilding its trigger list.
 *
 * Each read goes through the stream's read (slot 2: data, size), into the same fields cAnimSequence::writeToReplayFrame
 * writes. Then it reads the trigger count and, for each trigger, allocates a 16-byte node tagged "AnimTrigger"
 * (cMemMan_alloc, flags 0x20000000), reads it and appends it to the list at +0xAC, keeping file order. The read next
 * pointer of the last node is not cleared, so the list relies on the saved value being 0.
 *
 * @param node  the sequence to fill (zeroed by the caller)
 * @param stream  the input stream
 */
extern "C" void cAnimSequence_readFromReplayFrame(void* node, cBxReplayFrame* stream)
{
    cAnimSequence* self = (cAnimSequence*)node;
    cBxReplayFrame* streamPtr = stream;
    Read_314050(streamPtr, &self->SequenceID, 0x4);
    Read_314050(streamPtr, &self->SubAnims[0], 84);
    Read_314050(streamPtr, &self->OrientationOffset, 0x20);
    Read_314050(streamPtr, &self->IsFlipped, 0x4);
    Read_314050(streamPtr, &self->Priority, 0x4);
    Read_314050(streamPtr, &self->Mask, 0x8);
    Read_314050(streamPtr, &self->TimeScale, 0x4);
    Read_314050(streamPtr, &self->CurrentWeight, 0x4);
    Read_314050(streamPtr, &self->TargetWeight, 0x4);
    Read_314050(streamPtr, &self->WeightTimer, 0x4);
    Read_314050(streamPtr, &self->IsFadeOutExpire, 0x4);
    Read_314050(streamPtr, &self->EndFadeTime, 0x4);
    Read_314050(streamPtr, &self->StartFadeTime, 0x4);
    Read_314050(streamPtr, &self->Events, 0x10);
    Read_314050(streamPtr, &self->EndEvent, 0x4);
    Read_314050(streamPtr, &self->CheckTriggersAtCurrentFrame, 0x4);
    int n;
    Read_314050(streamPtr, &n, 4);
    tTrigger* tail = self->Triggers;
    for (int i = 0; i < n; i++) {
        char* trigger = (char*)cMemMan_alloc(0x10, "AnimTrigger", 0x20000000, 0);
        Read_314050(streamPtr, trigger, 0x10);
        if ((char*)self->Triggers != 0) {
            tail->Next = (tTrigger*)trigger;
        } else {
            self->Triggers = (tTrigger*)trigger;
        }
        tail = (tTrigger*)trigger;
    }
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", init__14cAnimSequencer);
#ifdef SKIP_ASM
/**
 * Initialises an animation sequencer as empty: zeroes its count (On Tour NumPlaying) and its sequence list
 * head.
 */
void cAnimSequencer::init()
{
    *(int*)this = 0;
    PlayList = 0;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", newSequence__14cAnimSequenceri);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.

/**
 * Creates a new animation sequence and adds it to the sequencer.
 *
 * Allocates 0xD0 bytes tagged 'AnimSequence' and constructs it (cAnimSequence(@p sequenceID)), links it at the head
 * of the list (+0x4, next at +0xC8) and increments the count (+0x0).
 *
 * @param sequenceID  the new sequence's id (On Tour sequenceID)
 * @return the new sequence
 */
void* cAnimSequencer::newSequence(int sequenceID)
{
    cAnimSequencer* self = this;
    cAnimSequence* node = new ("AnimSequence", 0x20000000, 0) cAnimSequence(sequenceID);
    node->Next = self->PlayList;
    *(cAnimSequence**)&self->PlayList = node;
    self->NumPlaying++;
    return node;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", appendSequence__14cAnimSequencerP13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Appends @p node at the end of the sequencer's list (+0x4, linked through +0xC8) and increments the count (+0x0).
 *
 * Clears the node's next pointer. cAnimSequencer::newSequence links new sequences at the head instead; cAnimSequencer::readFromReplayFrame
 * uses this to keep the saved order.
 *
 * @param node  the sequence to append
 */
void cAnimSequencer::appendSequence(cAnimSequence* node)
{
    if (PlayList != 0)
    {
        cAnimSequence* tail = PlayList;
        while (tail->Next != 0)
        {
            tail = tail->Next;
        }
        tail->Next = node;
    }
    else
    {
        PlayList = (cAnimSequence*)node;
    }
    node->Next = 0;
    NumPlaying++;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", removeSequence__14cAnimSequencerP13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Unlinks @p node from the sequencer's list (+0x4, linked through +0xC8) and decrements the count (+0x0).
 *
 * The node is not freed; its next pointer is cleared. Likely bug: a node that is not in the list ends the search with a
 * null predecessor, which is then written through.
 *
 * @param node  the sequence to unlink
 */
void cAnimSequencer::removeSequence(cAnimSequence* node)
{
    if (PlayList == node) {
        PlayList = (cAnimSequence*)node->Next;
    } else {
        cAnimSequence* cur = PlayList;
        while (cur != 0) {
            if (cur->Next == node) {
                break;
            }
            cur = cur->Next;
        }
        cur->Next = node->Next;
    }
    node->Next = 0;
    NumPlaying--;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", getAnimBlendFrames__14cAnimSequencerP15tAnimBlendFrame);
#ifdef SKIP_ASM
/**
 * Collects the weighted animation frames of all playing sequences for blending.
 *
 * For each sequence (PlayList) and each of its 3 sub-animations with IsActive set, writes a tAnimBlendFrame to @p out:
 * AnimID, Time, the OrientationOffset (two vectors), IsFlipped, Priority, Mask and the net weight from
 * cAnimSequence::getNetWeight. Unlike On Tour there is no bound check on @p out.
 *
 * @param out  receives the frames (On Tour tAnimBlendFrame *frames); must be large enough
 * @return the number of frames written
 */
// PORT: Mask is 64-bit (ld/sd).
int cAnimSequencer::getAnimBlendFrames(tAnimBlendFrame* out)
{
    int count = 0;
    cAnimSequence* n = PlayList;
    while (n != 0)
    {
        for (int j = 0; j < 3; j++)
        {
            if (n->SubAnims[j].IsActive != 0)
            {
                tAnimBlendFrame* blendFrame = &out[count];
                blendFrame->SourceFrame.AnimID = n->SubAnims[j].AnimID;
                blendFrame->SourceFrame.Time = n->SubAnims[j].Time;
                blendFrame->OrientationOffset.P = n->OrientationOffset.P;
                blendFrame->OrientationOffset.Q = n->OrientationOffset.Q;
                blendFrame->IsFlipped = n->IsFlipped;
                blendFrame->Priority = n->Priority;
                blendFrame->Weight = n->getNetWeight(j);
                blendFrame->Mask = n->Mask;
                count++;
            }
        }
        n = n->Next;
    }
    return count;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/animsequencer", cAnimSequencer_playAndHold);
#ifdef SKIP_ASM
/**
 * Starts a new sequence that plays an animation once and holds its last frame.
 *
 * cAnimSequencer::newSequence, then sub-animation 0 gets @p anim (cAnimSequence_setSubAnim), time @p val (cAnimSequence::setSubAnimTime) and type
 * 0, hold (cAnimSequence::setSubAnimType).
 *
 * @param sequenceID  the sequence id (On Tour sequenceID)
 * @param anim  the animation to play (On Tour tAnimID)
 * @param val  the start time in seconds (On Tour starttime)
 * @return the new sequence
 */
void* cAnimSequencer::playAndHold(int sequenceID, int anim, float val)
{
    cAnimSequence* node = (cAnimSequence*)newSequence(sequenceID);
    node->setSubAnim(0, anim);
    node->setSubAnimTime(0, val);
    node->setSubAnimType(0, 0);
    return node;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/animsequencer", cAnimSequencer_playAndLoop);
#ifdef SKIP_ASM
/**
 * Starts a new sequence that loops an animation.
 *
 * cAnimSequencer::newSequence, then sub-animation 0 gets @p anim (cAnimSequence_setSubAnim), time @p val (cAnimSequence::setSubAnimTime) and type
 * 1, loop (cAnimSequence::setSubAnimType).
 *
 * @param sequenceID  the sequence id (On Tour sequenceID)
 * @param anim  the animation to loop (On Tour tAnimID)
 * @param val  the start time in seconds (On Tour starttime)
 * @return the new sequence
 */
void* cAnimSequencer::playAndLoop(int sequenceID, int anim, float val)
{
    cAnimSequence* node = (cAnimSequence*)newSequence(sequenceID);
    node->setSubAnim(0, anim);
    node->setSubAnimTime(0, val);
    node->setSubAnimType(0, 1);
    return node;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", expire__14cAnimSequencerP13cAnimSequence);
#ifdef SKIP_ASM
/**
 * Removes a sequence from the sequencer and deletes it.
 *
 * Finds @p node in the list (+0x4, next at +0xC8), unlinks it, frees its triggers (cAnimSequence::removeAllTriggers), deletes it and
 * decrements the count. A sequence not in the list is left alone (On Tour asserts).
 *
 * @param node  the sequence to remove (On Tour seq)
 */
void cAnimSequencer::expire(cAnimSequence* node)
{
    cAnimSequence** pp;
    for (pp = (cAnimSequence**)&PlayList; *pp != 0; pp = &(*pp)->Next)
    {
        cAnimSequence* n = *pp;
        if (n == node)
        {
            *pp = n->Next;
            if (n != 0)
            {
                n->removeAllTriggers();
                operator_delete((int*)n);
            }
            NumPlaying--;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", expireAll__14cAnimSequencer);
#ifdef SKIP_ASM
/**
 * Removes and deletes every sequence in the animation sequencer.
 *
 * Each sequence is unlinked from the list head, has its triggers removed (cAnimSequence::removeAllTriggers, On Tour
 * cAnimSequence::removeAllTriggers) and is freed with operator delete; the count drops by one for each.
 */
void cAnimSequencer::expireAll()
{
    while (PlayList != 0)
    {
        cAnimSequence* n = PlayList;
        PlayList = (cAnimSequence*)n->Next;
        if (n != 0)
        {
            n->removeAllTriggers();
            operator_delete((int*)n);
        }
        NumPlaying--;
    }
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", fadeOutAndExpireAll__14cAnimSequencerf);
#ifdef SKIP_ASM
/**
 * Fades out every sequence of the sequencer and marks them all to expire.
 *
 * cAnimSequence::fadeOutAndExpire on each sequence of the PlayList.
 *
 * @param time  the fade-out time in seconds (On Tour time)
 */
void cAnimSequencer::fadeOutAndExpireAll(float time)
{
    for (cAnimSequence* node = PlayList; node != 0; node = node->Next)
    {
        node->fadeOutAndExpire(time);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/animsequencer", removeAllEndTriggers__14cAnimSequenceri);
#ifdef SKIP_ASM
/**
 * Removes the given end trigger from every sequence of the sequencer.
 *
 * cAnimSequence::removeEndTrigger on each sequence of the PlayList.
 *
 * @param trig  the end trigger's event id (On Tour trig)
 */
void cAnimSequencer::removeAllEndTriggers(int trig)
{
    for (cAnimSequence* node = PlayList; node != 0; node = node->Next)
    {
        node->removeEndTrigger(trig);
    }
}
#endif



//100%
INCLUDE_ASM("animation/animsequencer", getSequence__14cAnimSequenceri);
#ifdef SKIP_ASM
/**
 * Returns the sequence node at a position in the sequencer's list.
 *
 * Follows @p index next links from mFirstSequence; a negative index returns the first node.
 *
 * @param index  zero-based position in the list
 * @return the node, or 0 if the list has no node at that position
 */
cAnimSequence* cAnimSequencer::getSequence(int index)
{
    cAnimSequence* cur = PlayList;
    while (cur != 0 && index-- > 0) {
        cur = cur->Next;
    }
    return cur;
}
#endif

//100%
INCLUDE_ASM("animation/animsequencer", isPlaying__14cAnimSequenceri);
#ifdef SKIP_ASM
/**
 * Tells whether a sequence with the given id is in the sequencer's list (mFirstSequence chain).
 *
 * @param id  the sequence id (the node's first word)
 * @return true when found
 */
bool cAnimSequencer::isPlaying(int id)
{
    for (cAnimSequence *n = PlayList; n != 0; n = n->Next) {
        if (*(int *)n == id) {
            return true;
        }
    }
    return false;
}
#endif
//100%
INCLUDE_ASM("animation/animsequencer", getPosition__14cAnimSequenceri);
#ifdef SKIP_ASM
/**
 * Returns where a sequence sits in the sequencer's list.
 *
 * @param id  the sequence id (the node's first word; On Tour sequenceID)
 * @return the sequence's zero-based position from mFirstSequence, or -1 when it is not queued
 */
int cAnimSequencer::getPosition(int id)
{
    int index = 0;
    for (cAnimSequence *n = PlayList; n != 0; n = n->Next) {
        if (*(int *)n == id) {
            return index;
        }
        index++;
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/animsequencer", writeToReplayFrame__14cAnimSequencerP14cBxReplayFrame);
#ifdef SKIP_ASM
class cAsStream {
public:
    virtual void serialize(void* data, int size);
};



/**
 * Writes the sequencer to @p stream: its 4-byte count, then each of its sequences (cAnimSequence::writeToReplayFrame) in list order.
 *
 * The count goes through the stream's first virtual (vtable slot 1). cRiderAnim::writeToReplayFrame writes a rider's six sequencers
 * with it; cAnimSequencer::readFromReplayFrame reads the format back.
 *
 * @param stream  the output stream
 */
void cAnimSequencer::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((const char*)this, 4);
    cAnimSequence* n = PlayList;
    for (int i = 0; i < NumPlaying; i++)
    {
        n->writeToReplayFrame(stream);
        n = n->Next;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("animation/animsequencer", readFromReplayFrame__14cAnimSequencerP14cBxReplayFrame);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.
extern "C" void MEM_fill(void* dst, int value, int size);


/**
 * Reads a sequencer from @p stream in the format cAnimSequencer::writeToReplayFrame writes, recreating each sequence.
 *
 * Reads the count through the stream's read (slot 2) and zeroes the sequencer's NumPlaying, then for
 * each sequence allocates 0xD0 bytes tagged "AnimSequence" (flags 0x20000000), zero-fills them (MEM_fill), reads the
 * sequence (cAnimSequence_readFromReplayFrame) and appends it (cAnimSequencer::appendSequence). The PlayList head is
 * not cleared here: cRiderAnim::readFromReplayFrame empties the sequencer with cAnimSequencer::expireAll first.
 *
 * @param stream  the input stream
 */
void cAnimSequencer::readFromReplayFrame(cBxReplayFrame* stream)
{
    int n;
    stream->read((char*)&n, 4);
    NumPlaying = 0;
    for (int i = 0; i < n; i++)
    {
        cAnimSequence* node = new ("AnimSequence", 0x20000000, 0) cAnimSequence;
        MEM_fill(node, 0, 208);
        cAnimSequence_readFromReplayFrame(node, stream);
        appendSequence(node);
    }
}
#endif
