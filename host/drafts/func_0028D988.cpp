// Host (round S0b): func_0028D988 by cSSXAudio's members. The earlier host copy (.s0b.orig) still viewed cSSXAudio at
// retail offsets: the trigger fields (+0x6264 ...), cMusicSys::mSongPlaying (+0x530), the cMusicSys vtable at
// +0x118 + 0x5440 and the cBankManager's monitor through the virtual-base pointers at +0x118 (RACE.md crash 27: it
// passed a thunk address as the cMonitor). The calls now go through the classes: virtual calls through the cMusicSys
// base, MONITOR_Create on the cMonitor part of the shared cBankManager.
#include "sound/ssxaudio.h"     // cSSXAudio, cMusicSys, cBankManager, cMonitor
#include "sound/bankmanager.h"
#include "ai/rider.h"

extern "C" cSSXAudio* bxAudio_D988() __asm__("cAudioInterface_bxAudio");
extern "C" bool IsPeakChallengeEvent_D988() __asm__("cSSXAudio_IsPeakChallengeEvent");

// The world-painter music trigger: a region's tWPInGameData (Type() -1 / 0 / 1 / 2, Value() the event).
class tWPInGameData_D988 {
public:
    float m_wpTravelDistance;
    virtual const int& Type() const;
    virtual const int& Value() const;
};

/** True when @p msg is not the trigger that ran last. */
static inline bool isNewTrigger_D988(cSSXAudio* audio, tWPInGameData_D988* msg)
{
    return audio->mLastMusicTriggerType != msg->Type() || audio->mLastMusicTriggerValue != msg->Value();
}

/** Records music state @p state; when it changed and the trigger is new, moves to the next song. */
static inline void restoreMusic_D988(cSSXAudio* audio, tWPInGameData_D988* msg, int state)
{
    if (audio->SetLastMusicState(state)) {
        if (isNewTrigger_D988(audio, msg)) {
            audio->SwitchToNextSong(0);
        }
        audio->mMusicTriggerReady = 0;
    }
}

/**
 * Handles the music trigger of the world-painter region @p rider entered (cSSXAudio_UpdateAudioWorldPainter):
 * -1 releases the rider's music event, 0 changes the music state of the focus rider's music, 1 / 2 start / end a
 * rider music event. Remembers the trigger.
 *
 * @param self   the cSSXAudio
 * @param rider  the rider in the region
 * @param msg    the region's music trigger, or null
 */
extern "C" void func_0028D988(char* self, cRider* rider, tWPInGameData_D988* msg)
{
    cSSXAudio* audio = (cSSXAudio*)self;
    cMusicSys& music = *audio;
    cMonitor& monitor = (cBankManager&)*audio;
    int ev;
    if (msg == 0) {
        return;
    }
    int upd = 1;
    switch (msg->Type()) {
    case -1:
        if (audio->mLastMusicTriggerType == 1 || audio->mLastMusicTriggerType == 2) {
            upd = bxAudio_D988()->ReleaseRiderMusicEvent(rider);
        }
        audio->mMusicTriggerReady = 1;
        break;
    case 0: {
        if (rider != audio->GetFocusRider(-1)) {
            return;
        }
        ev = msg->Value();
        if (ev == 0) {
            if (music.mSongPlaying == 0) {
                audio->StartLocationMusic(0, 0, -1, 0);
            } else {
                music.SetMusicState(0);
            }
        } else if (ev == 11) {
            if (!IsPeakChallengeEvent_D988()) {
                if (audio->mMusicTriggerReady != 0 && audio->SetLastMusicState(0xB)) {
                    music.SetMusicState(0xB);
                    int loud = 0;
                    if (audio->mDJSpeech != 0) {
                        loud = 1;
                    }
                    monitor.MONITOR_Create(0x7D0, (tMonitorCallback)&cSSXAudio::PostMusicRequest, 0, 0, loud, 0, 0);
                    if (isNewTrigger_D988(audio, msg)) {
                        monitor.MONITOR_Create(0x5DC, static_cast<tMonitorCallback>(&cSSXAudio::HandleMusicChangeEvent),
                                               0, audio->mPeakIntroDone == 0 ? 0 : 1, 0, 0, 0);
                    }
                    audio->mMusicTriggerReady = 0;
                }
            } else if (audio->mMusicTriggerReady != 0) {
                restoreMusic_D988(audio, msg, 0xB);
            }
        } else if (ev == 13) {
            if (audio->SetLastMusicState(0xD)) {
                if (isNewTrigger_D988(audio, msg) && !IsPeakChallengeEvent_D988()) {
                    audio->mPendingBetweenEventsLine2 = 1;
                }
                music.SetMusicState(0xD);
            }
        } else if (ev == 14 || ev == 15 || ev == 16 || ev == 17) {
            if (audio->SetLastMusicState(ev) && isNewTrigger_D988(audio, msg) && !IsPeakChallengeEvent_D988()) {
                audio->mPendingLocationPart = ev;
                audio->mPendingLocationPartLine = 1;
                audio->mPendingLine8422 = 1;
            }
        } else if (ev == 18) {
            if (audio->IsFreeride() && !IsPeakChallengeEvent_D988() && audio->mMusicTriggerReady != 0) {
                restoreMusic_D988(audio, msg, 0x12);
            }
        } else if (ev == 42) {
            if (isNewTrigger_D988(audio, msg)) {
                music.SendMusicEvent(0x2A);
            }
        } else {
            music.SetMusicState(ev);
        }
        break;
    }
    case 1:
        audio->StartRiderMusicEvent(msg->Value(), rider);
        break;
    case 2:
        audio->EndRiderMusicEvent(msg->Value(), rider);
        break;
    }
    if (upd) {
        audio->mLastMusicTriggerType = msg->Type();
        audio->mLastMusicTriggerValue = msg->Value();
    }
}
