#include "pc_hook.h"
#include "common.h"
#include "be/beintoption.h"
#include "wscript/wscriptman.h"
#include "object/instancenode.h"
#include "wscript/wscriptmission.h"
#include "wscript/wscriptcache.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "object/flagset.h"
#include "scripter/ssxscriptengine.h"
#include "main/ssxapp.h"
#include "main/game.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/player.h"
#include "ai/missionrider.h"
#include "object/movenode.h"
#include "wscript/wscriptprocess.h"
#include "object/animdeltanode.h"
#include "object/animcombonode.h"
#include "object/animteeternode.h"
#include "object/conveyornode.h"
#include "object/counternode.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "object/debouncenode.h"
#include "object/fencenode.h"
#include "object/rollermodifier.h"
#include "object/boostmodifier.h"
#include "object/splinemodifier.h"
#include "object/multisplinemodifier.h"
#include "object/floatrailnode.h"
#include "object/springrailnode.h"
#include "object/floatingnode.h"
#include "object/effectmodifier.h"
#include "be/be.h"
#include "be/beintecon.h"
#include "be/beintmission.h"
#include "camera/camera.h"
#include "replay/replay.h"
#include "visualfx/avalanche.h"
#include "render/lightman.h"
#include "sound/audiointerface.h"
#include "object/flexbridgenode.h"
#include "object/particlenode.h"

//100%
INCLUDE_ASM("wscript/wscriptmission", __15cWScriptMissionP11cWScriptManiPC19tWScriptMissionDatai);
#ifdef SKIP_ASM
extern "C" char* cWScriptMan_getScriptCode_7128(cWScriptMan*, int) __asm__("cWScriptMan_getScriptCode");
/**
 * Constructs a mission script process: the script-process base, the mission's ID and key, and its four script
 * entry points.
 *
 * @param man  the script manager (On Tour cWScriptMan* manager)
 * @param sectionId  the world section the script belongs to
 * @param data  the mission data (On Tour const tWScriptMissionData*)
 * @param key  the mission key
 */
cWScriptMission::cWScriptMission(cWScriptMan* man, int sectionId, const tWScriptMissionData* data, int key)
    : cWScriptProcess(man, sectionId, data)
{
    Scope = data->Scope;
    SortKey = key;
    for (int i = 0; i < 4; i++)
        MissionScriptCode[i] = cWScriptMan_getScriptCode_7128(Manager, data->MissionScriptId[i]);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptmission", _$_15cWScriptMission);
#ifdef SKIP_ASM
/**
 * Destroys a mission script process: nothing of its own to release; the script-process base destructor runs next
 * (it gets the destructor flags, so it frees the object when asked to).
 */
cWScriptMission::~cWScriptMission()
{
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptmission", processStart__15cWScriptMission);
#ifdef SKIP_ASM
/**
 * Starts a mission: shows HUD effect 0x1A for one second on the manager's rider (cRider::flagEventMissionStart), then
 * runs the base process start.
 */
void cWScriptMission::processStart()
{
    SSXApp->Game->AI->Riders[Manager->Being]->flagEventMissionStart();
    cWScriptProcess::processStart();   // qualified: not a virtual call
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptmission", processComplete__15cWScriptMission);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_BigChallengeComplete_7240(void*) __asm__("BigChallengeComplete__9cSSXAudio");
/**
 * Completes a mission that the script manager still lists: runs its virtuals processEnd and missionPass (slots 6 and
 * 18), then calls cSSXAudio::BigChallengeComplete on the sound system.
 */
void cWScriptMission::processComplete()
{
    if (Manager->isProcessActive(this)) {
        processEnd();
        missionPass();
        cSSXAudio_BigChallengeComplete_7240(cAudioInterface::bxAudio());
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptmission", missionRestart__15cWScriptMission);
#ifdef SKIP_ASM
/**
 * Restarts a mission script: ends it if it is running, then starts it again.
 *
 * When the State is kTaskState_Update (running) it calls the process's virtual processEnd (vtable +0x30,
 * cWScriptProcess::processEnd), then processStart (vtable +0x20, cWScriptMission::processStart).
 */
void cWScriptMission::missionRestart()
{
    if (State == kTaskState_Update)
        processEnd();
    processStart();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptmission", missionPass__15cWScriptMission);
#ifdef SKIP_ASM
extern "C" int cBENewRaceInterface_getLocationPeak1(void* iface);
extern "C" void cWScriptMan_runScriptCode(cWScriptMan*, void *, char* scriptCode);

/**
 * Handles a passed mission: records it and pays the reward, unlocks the next mission and runs the pass script.
 *
 * On BE interface 0xA (missions), for the mission ID (ProcessId): if not yet completed,
 * cBEMissionInterface::setIsCompleted marks it completed and the reward is cBEEconInterface::getMissionCash (econ
 * interface 0xB) of its cBEMissionInterface::getDiffLevel level. cRider::flagEventMissionSuccess flags the success on
 * the script's rider with the BE interface 0 value from cBENewRaceInterface_getLocationPeak1 and the money. If there is
 * a next mission (cBEMissionInterface::getNextMissionID != -1) this one's icon is hidden
 * (cBEMissionInterface::setIsShowIcon), the pass script (MissionScriptCode[1]) runs through cWScriptMan_runScriptCode,
 * and a locked next mission is unlocked, made ready and shown (cBEMissionInterface::setIsLocked,
 * cBEMissionInterface::setIsReady, cBEMissionInterface::setIsShowIcon); with no next mission only the pass script runs.
 * Ends with cWScriptMan::updateWorld and cWScriptMan::processPass on the script manager (Manager), then cReplay::reset
 * and cReplay::startRace on SSXApp->Game->Replay.
 *
 * On Tour also awards leaderboard points and a medal and triggers an overlay; retail has none of that.
 */
// Mission completed: pays the reward the first time, unlocks the follow-up mission and resets the script.
void cWScriptMission::missionPass()
{
    int money = 0;
    if (PC_HOOK_HANDLED(career_mission_end, this, 1)) // PC: an online co-op career: credited to both (pc/ctm)
        return;
    cBEMissionInterface* missions = (cBEMissionInterface*)cBE::getBE()->getInterface(10);
    if (missions->isMissionCompleted(ProcessId) == 0) {
        missions->setIsCompleted(ProcessId, true);
        int reward = missions->getDiffLevel(ProcessId);
        money = ((cBEEconInterface*)cBE::getBE()->getInterface(11))->getMissionCash(reward);
    }
    int pl = cBENewRaceInterface_getLocationPeak1(cBE::getBE()->getInterface(0));
    cAI* ai = SSXApp->Game->AI;
    ai->Riders[Manager->Being]->flagEventMissionSuccess(pl, money);
    unsigned int next = missions->getNextMissionID(ProcessId);
    if (next != kWScriptId_None) {
        missions->setIsShowIcon(ProcessId, false);
        if (MissionScriptCode[1] != 0) {
            cWScriptMan_runScriptCode(Manager, this, MissionScriptCode[1]);
        }
        if (missions->isMissionLocked(next) != 0) {
            missions->setIsLocked(next, false);
            missions->setIsReady(next, true);
            missions->setIsShowIcon(next, true);
        }
    } else if (MissionScriptCode[1] != 0) {
        cWScriptMan_runScriptCode(Manager, this, MissionScriptCode[1]);
    }
    Manager->updateWorld();
    Manager->processPass(this);
    SSXApp->Game->Replay->reset();
    SSXApp->Game->Replay->startRace();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptmission", missionFail__15cWScriptMission);
#ifdef SKIP_ASM
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
extern "C" int cBE_getBE_74C0(void) __asm__("cBE_getBE");
int cBE_getInterface_Fv_74C0(int be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBEMissionInterface_isMissionAvailable_74C0(int, int) __asm__("isMissionAvailable__C19cBEMissionInterfaceUi");
extern "C" void cBEMissionInterface_setIsAvailable_74C0(int, int, bool) __asm__("setIsAvailable__19cBEMissionInterfaceUib");
/**
 * Handles a failed mission: makes it available again, runs the fail script and ends the process.
 *
 * If the mission (ProcessId) is not available on BE interface 0xA, cBEMissionInterface::setIsAvailable sets it
 * available. The fail script (MissionScriptCode[2]) runs through cWScriptMan_runScriptCode if there is one; otherwise
 * the virtual at vtable +0xA0 (cWScriptMission::missionUpdateWorld, missionUpdateWorld) runs. A running process (State
 * kTaskState_Update) is then ended with cWScriptProcess::end (end()).
 */
void cWScriptMission::missionFail()
{
    if (PC_HOOK_HANDLED(career_mission_end, this, 0)) // PC: an online co-op career: the owner's record (pc/ctm)
        return;
    int iface = cBE_getInterface_Fv_74C0(cBE_getBE_74C0(), 10);
    if (!cBEMissionInterface_isMissionAvailable_74C0(iface, ProcessId))
        cBEMissionInterface_setIsAvailable_74C0(iface, ProcessId, true);
    char* failScript = MissionScriptCode[2];
    if (failScript)
        cWScriptMan_runScriptCode(Manager, this, failScript);
    else
        missionUpdateWorld();
    if (State == kTaskState_Update)
        end();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptmission", missionUpdateWorld__15cWScriptMission);
#ifdef SKIP_ASM
/**
 * Runs the mission's update-world script, if it has one.
 *
 * Calls cWScriptMan_runScriptCode(Manager, this, code) with the fourth script entry point (MissionScriptCode[3]).
 * cWScriptMission::missionFail calls it through the vtable when the mission has no fail script.
 *
 */
void cWScriptMission::missionUpdateWorld()
{
    char* worldScript = MissionScriptCode[3];
    if (worldScript != 0) {
        cWScriptMan_runScriptCode(Manager, this, worldScript);
    }
}
#endif
