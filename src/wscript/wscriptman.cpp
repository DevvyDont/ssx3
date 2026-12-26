#include "common.h"
#include "wscript/wscriptman.h"

#include "ai/ai.h"
#include "ai/rider.h"
#include "be/be.h"
#include "be/beintecon.h"
#include "be/beintmission.h"
#include "be/beintnewrace.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "luno/lunofunc.h"
#include "luno/lunotable.h"
#include "luno/lunovar.h"
#include "luno/lunovm.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "object/deadnode.h"
#include "object/instancenode.h"
#include "pc_hook.h"
#include "replay/frameptr.h"
#include "replay/playbackman.h"
#include "replay/replay.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "wscript/wscriptcache.h"
#include "wscript/wscriptmission.h"
#include "wscript/wscriptprocess.h"


//100%
INCLUDE_ASM("wscript/wscriptman", __11cWScriptMan);
#ifdef SKIP_ASM
cWScriptMan::cWScriptMan()
{
    TheWScriptMan = this;
    World = cWorld_m_pTheWorld;
    MEM_fill(GlobalTables, 0, sizeof(GlobalTables));
    init();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", _$_11cWScriptMan);
#ifdef SKIP_ASM
cWScriptMan::~cWScriptMan()
{
    purgeGlobalTables();
    TheWScriptMan = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", init__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::init()
{
    Inst = 0;
    Being = 0;
    CollideInfo = 0;
    IntersectInfo = 0;
    CurrentProcess = 0;
    CurrentTask = 0;
    TrickDef = 0;
    LocalMissionCmd = kLocalMissionCmd_None;
    MissionPointsEnable = false;
    MissionPoints = 0;
    MissionCountEnable = false;
    MissionCount = 0;
    MissionCountMax = 0;
    MissionTicksEnable = false;
    MissionTicks = 0;
    MissionHeightEnable = false;
    MissionHeightBeing = 0;
    MissionTrickEnable = false;
    LocalMissionId = kWScriptId_None;
    LocalMissionCmdId = kWScriptId_None;
    MissionPointsGoal = -1;
    MissionTicksDir = -1;
    MissionHeightInstId = tResourceID::Invalid();
    MEM_fill(&MissionTrick, 0, sizeof(MissionTrick));
    MissionMenuQueue.init();
    Events.init();
    rebuildGlobalTables();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", purgeGlobalTables__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::purgeGlobalTables()
{
    for (int i = 0; i < kNumGlobalTables; i++) {
        if (GlobalTables[i] != 0) {
            delete GlobalTables[i];
            GlobalTables[i] = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", rebuildGlobalTables__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::rebuildGlobalTables()
{
    int i = 0;
    purgeGlobalTables();
    int numSections = World->m_pWorldCache->m_WorldView.getNumSections();
    for (; i < numSections; i++) {
        if (World->m_pWScriptCache->isLoaded(i)) allocateGlobalTable(i);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", loadSection__11cWScriptManUi);
#ifdef SKIP_ASM
void cWScriptMan::loadSection(unsigned int sectionId)
{
    allocateGlobalTable(sectionId);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", allocateGlobalTable__11cWScriptManUi);
#ifdef SKIP_ASM
void cWScriptMan::allocateGlobalTable(unsigned int sectionId)
{
    delete GlobalTables[sectionId];
    GlobalTables[sectionId] = new ("cLunoTable", 0x20000000, 0) luno_cLunoTable(64);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", activeSection__11cWScriptManUi);
#ifdef SKIP_ASM
void cWScriptMan::activeSection(unsigned int sectionId)
{
    int numProcesses = World->getNumProcessScripts(sectionId);
    const tWScriptProcessData* processes = World->getProcessScripts(sectionId);
    for (int i = 0; i < numProcesses; i++) {
        addProcess(sectionId, &processes[i], false);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", setupMissions__11cWScriptMan);
#ifdef SKIP_ASM
// The Big Challenges: only for a rider alone on the mountain.
void cWScriptMan::setupMissions()
{
    if (PC_HOOK_HANDLED(career_missions_setup, this)) // PC: an online co-op career: both riders' (pc/ctm)
        return;
    SSXApp->Game->PlaybackMan->purgeLocation();
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE
        && SSXApp->Game->AI->NumberOfPlayersAllocated == 1) {
        int i = 0;
        int numSections = World->m_pWorldCache->m_WorldView.getNumSections();
        for (; i < numSections; i++) {
            int numMissions = World->getNumMissionScripts(i);
            const tWScriptMissionData* missions = World->getMissionScripts(i);
            for (int j = 0; j < numMissions; j++) {
                addProcess(i, &missions[j], (i << 16) + i, false);
            }
        }
        cPlaybackMan* playbackMan = SSXApp->Game->PlaybackMan;
        playbackMan->initLocation(newRace->getLocation()->fileName);
    }
    updateWorld();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", updateWorld__11cWScriptMan);
#ifdef SKIP_ASM
// Has every mission put its things in the world, or away; not the one the player is in.
void cWScriptMan::updateWorld()
{
    int i = 0;
    int numSections = World->m_pWorldCache->m_WorldView.getNumSections();
    for (; i < numSections; i++) {
        int numMissions = World->getNumMissionScripts(i);
        const tWScriptMissionData* missions = World->getMissionScripts(i);
        for (int j = 0; j < numMissions; j++) {
            if (PC_HOOK_HANDLED(career_mission_skip, (int)missions[j].ProcessId)) // PC: co-op: either rider's (pc/ctm)
                continue;
            if (missions[j].ProcessId != LocalMissionId) {
                luno_cLunoTable* locals = new ("SetupLocalTable", 0x20000000, 0) luno_cLunoTable(8);
                const char* data = getScriptCode(missions[j].MissionScriptId[3]);
                if (data != 0) {
                    luno_cLunoFunc func;
                    luno_cLunoVar result;
                    func.init(data, 0);
                    result.setNil();
                    luno_cLunoVM vm;
                    vm.run(func, *locals, result);
                }
                delete locals;
            }
        }
    }
    PC_HOOK(career_mission_skip, -1); // PC: the world-update scripts are over (pc/ctm)
    Inst = 0;
    CollideInfo = 0;
    IntersectInfo = 0;
    CurrentProcess = 0;
    CurrentTask = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", purgeMissions__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::purgeMissions()
{
    ActiveList.deleteAll();
    AddList.deleteAll();
    IdleList.deleteAll();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", purgeSection__11cWScriptManUi);
#ifdef SKIP_ASM
void cWScriptMan::purgeSection(unsigned int sectionId)
{
    PC_HOOK(career_mission_section, sectionId); // PC: a co-op career: the other rider's bank's processes too (pc/ctm)
    IdleList.unloadSection(sectionId);
    ActiveList.unloadSection(sectionId);
    AddList.unloadSection(sectionId);
    if (GlobalTables[sectionId] != 0) {
        delete GlobalTables[sectionId];
        GlobalTables[sectionId] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", unloadSection__11cWScriptManUi);
#ifdef SKIP_ASM
void cWScriptMan::unloadSection(unsigned int sectionId)
{
    purgeSection(sectionId);
    World->m_pWScriptCache->mpCache[sectionId].unload();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", initMissions__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::initMissions()
{
    int i = 0;
    ActiveList.deleteAll();
    AddList.deleteAll();
    IdleList.deleteAll();
    init();
    int numSections = World->m_pWorldCache->m_WorldView.getNumSections();
    for (; i < numSections; i++) {
        if (World->m_pWScriptCache->isLoaded(i)) {
            activeSection(i);
        } else {
            purgeSection(i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", processLocalMissionCmd__11cWScriptMan);
#ifdef SKIP_ASM
// Matched by peak3project (github.com/peak3project/ssx3).
void cWScriptMan::processLocalMissionCmd()
{
    switch (LocalMissionCmd) {
    case kLocalMissionCmd_Start:
        updateWorld();
        doMissionCmd(LocalMissionCmdId, kMissionCmd_Start, 0);
        cAudioInterface::bxAudio()->BigChallengeBegin(LocalMissionId);
        SSXApp->Game->Replay->startRace();
        break;
    case kLocalMissionCmd_Restart:
        doMissionCmd(LocalMissionCmdId, kMissionCmd_Restart, 0);
        break;
    case kLocalMissionCmd_Cancel:
        doMissionCmd(LocalMissionCmdId, kMissionCmd_End, 0);
        updateWorld();
        cAudioInterface::bxAudio()->BigChallengeFailed(true);
        break;
    case kLocalMissionCmd_Quit:
        doMissionCmd(LocalMissionCmdId, kMissionCmd_Fail, 0);
        updateWorld();
        cAudioInterface::bxAudio()->BigChallengeFailed(true);
        break;
    case kLocalMissionCmd_Preview:
        SSXApp->Game->PlaybackMan->startPreview();
        doMissionCmd(LocalMissionCmdId, kMissionCmd_Start, 1);
        updateWorld();
        break;
    case kLocalMissionCmd_CancelPreview:
        doMissionCmd(LocalMissionCmdId, kMissionCmd_End, 0);
        updateWorld();
        break;
    }
    LocalMissionCmd = kLocalMissionCmd_None;
    LocalMissionCmdId = kWScriptId_None;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", update__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::update()
{
    if (PC_HOOK_HANDLED(career_missions_update, this)) // PC: an online co-op career: each rider's bank in turn (pc/ctm)
        return;
    processLocalMissionCmd();
    MissionPointsEnable = false;
    MissionCountEnable = false;
    MissionTicksEnable = false;
    MissionHeightEnable = false;
    MissionTrickEnable = false;

    cWScriptProcess* process;
    while ((process = AddList.removeHead()) != 0) {
        IdleList.addProcess(process);
        startProcess(process);
    }

    // The scripts may cause events of their own: those are for the next frame.
    tWScriptEventList events = Events;
    Events.NumEvents = 0;
    for (int i = 0; i < events.NumEvents; i++) {
        const tWScriptEvent& event = events.Events[i];
        if ((unsigned short)event.EventId == kWSEvent_Collide)
            Inst = World->getInstanceResource(event.Collide.InstId);
        cWScriptProcess* next = ActiveList.List;
        while (next != 0) {
            cWScriptProcess* process = next;
            next = process->Next;
            CurrentProcess = process;
            if (event.EventId & kWSEvent_ToProcess) process->dispatchProcessEvent(event);
            if (event.EventId & kWSEvent_ToTask) process->dispatchTaskEvent(event);
        }
        Inst = 0;
        CurrentProcess = 0;
    }

    // A process may leave the list in its update: next is read before.
    cWScriptProcess* next = ActiveList.List;
    while (next != 0) {
        cWScriptProcess* process = next;
        next = process->Next;
        CurrentProcess = process;
        process->update();
    }
    CurrentProcess = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", addProcess__11cWScriptManUiPC19tWScriptProcessDatab);
#ifdef SKIP_ASM
cWScriptProcess* cWScriptMan::addProcess(unsigned int sectionId, const tWScriptProcessData* data, bool start)
{
    cWScriptProcess* process = new ("WScriptProcess", 0x20000000, 0) cWScriptProcess(this, sectionId, data);
    if (start) {
        AddList.addProcess(process);
    } else {
        IdleList.addProcess(process);
    }
    return process;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", addProcess__11cWScriptManUiPC19tWScriptMissionDataib);
#ifdef SKIP_ASM
cWScriptProcess* cWScriptMan::addProcess(unsigned int sectionId, const tWScriptMissionData* data, int key, bool start)
{
    cWScriptMission* mission = new ("WScriptMission", 0x20000000, 0) cWScriptMission(this, sectionId, data, key);
    if (start) {
        AddList.addProcess(mission);
    } else {
        IdleList.addProcess(mission);
    }
    return mission;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", remProcess__11cWScriptManUi);
#ifdef SKIP_ASM
void cWScriptMan::remProcess(unsigned int processId)
{
    cWScriptProcess* process = ActiveList.findProcess(processId);
    if (process != 0) {
        ActiveList.removeProcess(process);
        delete process;
        return;
    }
    process = AddList.findProcess(processId);
    if (process != 0) {
        AddList.removeProcess(process);
        delete process;
        return;
    }
    process = IdleList.findProcess(processId);
    if (process != 0) {
        IdleList.removeProcess(process);
        delete process;
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", removeProcess__11cWScriptManP15cWScriptProcess);
#ifdef SKIP_ASM
void cWScriptMan::removeProcess(cWScriptProcess* process)
{
    if (ActiveList.removeProcess(process)) return;
    if (IdleList.removeProcess(process)) return;
    AddList.removeProcess(process);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", startProcess__11cWScriptManP15cWScriptProcess);
#ifdef SKIP_ASM
void cWScriptMan::startProcess(cWScriptProcess* process)
{
    cWScriptProcess* savedProcess = CurrentProcess;
    CurrentProcess = process;
    process->processStart();
    CurrentProcess = savedProcess;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", stopProcess__11cWScriptManP15cWScriptProcess);
#ifdef SKIP_ASM
void cWScriptMan::stopProcess(cWScriptProcess* process)
{
    cWScriptProcess* savedProcess = CurrentProcess;
    CurrentProcess = process;
    process->processEnd();
    CurrentProcess = savedProcess;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", eventCollide__11cWScriptManG11tResourceID);
#ifdef SKIP_ASM
void cWScriptMan::eventCollide(tResourceID instId)
{
    tWScriptEvent event;
    event.EventId = kWSEvent_ToAll | kWSEvent_Collide;
    event.Collide.InstId = instId.m_uiRID;
    Events.push(event);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", eventJump__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::eventJump()
{
    tWScriptEvent event;
    event.EventId = kWSEvent_ToAll | kWSEvent_Jump;
    Events.push(event);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", eventLand__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::eventLand()
{
    tWScriptEvent event;
    event.EventId = kWSEvent_ToAll | kWSEvent_Land;
    Events.push(event);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", eventTrick__11cWScriptManPC13tTrickNameDef);
#ifdef SKIP_ASM
void cWScriptMan::eventTrick(const tTrickNameDef* td)
{
    tWScriptEvent event;
    event.EventId = kWSEvent_ToAll | kWSEvent_Trick;
    event.Trick = *td;
    Events.push(event);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", eventWipeout__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::eventWipeout()
{
    tWScriptEvent event;
    event.EventId = kWSEvent_ToAll | kWSEvent_Wipeout;
    Events.push(event);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", eventReset__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::eventReset()
{
    tWScriptEvent event;
    event.EventId = kWSEvent_ToAll | kWSEvent_Reset;
    Events.push(event);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", processStart__11cWScriptManP15cWScriptProcess);
#ifdef SKIP_ASM
void cWScriptMan::processStart(cWScriptProcess* process)
{
    IdleList.removeProcess(process);
    ActiveList.addProcess(process);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", processEnd__11cWScriptManP15cWScriptProcess);
#ifdef SKIP_ASM
void cWScriptMan::processEnd(cWScriptProcess* process)
{
    if (ActiveList.findProcess(process)) {
        ActiveList.removeProcess(process);
        IdleList.addProcess(process);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", processPass__11cWScriptManP15cWScriptProcess);
#ifdef SKIP_ASM
void cWScriptMan::processPass(cWScriptProcess* process)
{
    if (ActiveList.findProcess(process)) {
        ActiveList.removeProcess(process);
        IdleList.addProcess(process);
    }
    LocalMissionId = kWScriptId_None;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", getScriptCode__C11cWScriptManG11tResourceID);
#ifdef SKIP_ASM
const char* cWScriptMan::getScriptCode(tResourceID scriptId) const
{
    if (scriptId != tResourceID::Invalid()) return World->getWScriptScript(scriptId);
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", getHeightCurr__11cWScriptMan);
#ifdef SKIP_ASM
// (name ours)
static inline t4Vector InstancePos(const tInstanceRecord* inst)
{
    return as4Matrix(inst->m_fmTransform).getOffset();
}

float cWScriptMan::getHeightCurr()
{
    if (!MissionHeightEnable) return 0.0f;
    tInstanceRecord* inst = World->getInstanceResource(MissionHeightInstId);
    cRider* rider = SSXApp->Game->AI->Riders[MissionHeightBeing];
    float riderZ = rider->getPosition()->z;
    t4Vector instPos = InstancePos(inst);
    float height = riderZ - instPos.z;
    if (height >= 0.0f) return height;
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", runScript__11cWScriptManRC11tResourceID);
#ifdef SKIP_ASM
// With the globals of the script's section.
void cWScriptMan::runScript(const tResourceID& scriptId)
{
    luno_cLunoFunc func;
    luno_cLunoVar result;
    func.init(World->getWScriptScript(scriptId), 0);
    result.setNil();
    luno_cLunoTable* globals = GlobalTables[scriptId.m_bfRID.m_uiSectionID];
    luno_cLunoVM vm;
    vm.run(func, *globals, result);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", runScript__11cWScriptManRC11tResourceIDP15tInstanceRecord);
#ifdef SKIP_ASM
void cWScriptMan::runScript(const tResourceID& scriptId, tInstanceRecord* inst)
{
    luno_cLunoFunc func;
    luno_cLunoVar result;
    tInstanceRecord* savedInst = Inst;
    Inst = inst;
    func.init(World->getWScriptScript(scriptId), 0);
    result.setNil();
    luno_cLunoTable* globals = GlobalTables[scriptId.m_bfRID.m_uiSectionID];
    luno_cLunoVM vm;
    vm.run(func, *globals, result);
    Inst = savedInst;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", isFunc__C11cWScriptManUiUi);
#ifdef SKIP_ASM
bool cWScriptMan::isFunc(unsigned int sectionId, unsigned int funcId) const
{
    if (GlobalTables[sectionId] != 0) {
        luno_cLunoVar key(funcId);
        return GlobalTables[sectionId]->get(key).Type == eLunoVar_Func;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", runFunc__11cWScriptManUiUi);
#ifdef SKIP_ASM
void cWScriptMan::runFunc(unsigned int sectionId, unsigned int funcId)
{
    luno_cLunoVar key(funcId);
    luno_cLunoFunc func = GlobalTables[sectionId]->get(key).castFunc();
    luno_cLunoVar result;
    result.setNil();
    luno_cLunoVM vm;
    vm.run(func, *GlobalTables[sectionId], result);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", runGlobalScripts__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::runGlobalScripts()
{
    int i;
    cAvalanche::reset();
    for (int pool = 0; pool < kNumCollectPools; pool++) {
        CollectPools[pool].init();
    }
    int savedBeing = Being;
    Being = kWScriptBeing_None;
    Inst = 0;
    CollideInfo = 0;
    IntersectInfo = 0;
    CurrentProcess = 0;
    CurrentTask = 0;
    int numSections = World->m_pWorldCache->m_WorldView.getNumSections();
    for (i = 0; i < numSections; i++) {
        if (World->m_pWScriptCache->mpCache[i].isReady()) {
            const tWScriptGlobalData* script = World->getGlobalScripts(i);
            if (script != 0) {
                int numScripts = World->getNumGlobalScripts(i);
                for (int j = 0; j < numScripts; j++, script++) {
                    runScript(script->ScriptId);
                }
            }
        }
    }
    Inst = 0;
    CollideInfo = 0;
    IntersectInfo = 0;
    CurrentProcess = 0;
    CurrentTask = 0;
    Being = savedBeing;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", doOnCollideScript__11cWScriptManPC12tCollideInfoPC14tIntersectInfoP6cBeing);
#ifdef SKIP_ASM
// A hit inside a script (it moved something) runs with that script's locals.
void cWScriptMan::doOnCollideScript(const tCollideInfo* tc, const tIntersectInfo* ti, cBeing* pBeing)
{
    int savedBeing = Being;
    Being = pBeing->getAIIndex();
    Inst = ti->Inst;
    CollideInfo = tc;
    IntersectInfo = ti;
    if (pBeing->isHuman()) {
        // Nothing once the race is over for the rider.
        if (SSXApp->Game->mCurrentStateID != kGFSM_Riding && static_cast<cRider*>(pBeing)->mDidNotFinish) {
            Being = savedBeing;
            goto done;
        }
        eventCollide(Inst->m_RID);
    }
    {
        tResourceID scriptId = World->getWScriptHeaderId(Inst, kInstScript_Collide);
        if (scriptId != tResourceID::Invalid()) {
            if (CurrentProcess == 0 && CurrentTask == 0) {
                runScript(scriptId);
            } else {
                luno_cLunoFunc func;
                luno_cLunoVar result;
                func.init(World->getWScriptScript(scriptId), 0);
                result.setNil();
                luno_cLunoVM vm;
                cWScriptProcess* process = CurrentTask != 0 ? CurrentTask->Process : CurrentProcess;
                luno_cLunoTable* locals = process->Local;
                if (locals != 0) {
                    vm.run(func, *locals, result);
                } else {
                    locals = new ("SetupLocalTable", 0x20000000, 0) luno_cLunoTable(8);
                    vm.run(func, *locals, result);
                    delete locals;
                }
            }
        }
    }
    if (Inst->m_pActiveNode != 0) Inst->m_pActiveNode->setDebounce(0.5f);
    Being = savedBeing;
done:
    CollideInfo = 0;
    IntersectInfo = 0;
    Inst = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", hasOnFocusScript__C11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
bool cWScriptMan::hasOnFocusScript(tInstanceRecord* inst) const
{
    return tResourceID(World->getWScriptHeaderId(inst, kInstScript_Focus)) != tResourceID::Invalid();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", doOnFocusScript__11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
void cWScriptMan::doOnFocusScript(tInstanceRecord* inst)
{
    Inst = inst;
    tResourceID scriptId = World->getWScriptHeaderId(inst, kInstScript_Focus);
    if (scriptId != tResourceID::Invalid()) runScript(scriptId);
    Inst = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", hasOnLoseFocusScript__C11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
bool cWScriptMan::hasOnLoseFocusScript(tInstanceRecord* inst) const
{
    return tResourceID(World->getWScriptHeaderId(inst, kInstScript_LoseFocus)) != tResourceID::Invalid();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", isFocusInstance__C11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
// Can the player's nearness (ai/focusbox.cpp) mean something to it?
bool cWScriptMan::isFocusInstance(tInstanceRecord* inst) const
{
    if (inst->m_pActiveNode != 0) return true;
    if (World->m_pWScriptCache->mpCache[inst->m_bfRID.m_uiSectionID].isReady()) {
        if (hasOnFocusScript(inst) || hasOnLoseFocusScript(inst)) return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", upFocusScript__11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
void cWScriptMan::upFocusScript(tInstanceRecord* inst)
{
    if (inst->m_pActiveNode != 0) {
        if (inst->m_pActiveNode->hasFocusCount()) inst->m_pActiveNode->incFocusCount(inst);
    } else if (World->m_pWScriptCache->mpCache[inst->m_bfRID.m_uiSectionID].isReady()) {
        if (hasOnFocusScript(inst)) doOnFocusScript(inst);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", downFocusScript__11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
void cWScriptMan::downFocusScript(tInstanceRecord* inst)
{
    if (inst->m_pActiveNode != 0) {
        if (inst->m_pActiveNode->hasFocusCount()) {
            inst->m_pActiveNode->decFocusCount(inst);
            return;
        }
        if (inst->m_pActiveNode->ObjNodeType == ATYPE_DEAD) return;
        inst = inst->m_pActiveNode->Instance;
        if (hasOnLoseFocusScript(inst)) {
            doOnLoseFocusScript(inst);
            return;
        }
        inst->m_pActiveNode->loseFocus();
        return;
    }
    if (hasOnLoseFocusScript(inst)) doOnLoseFocusScript(inst);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", doOnLoseFocusScript__11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
void cWScriptMan::doOnLoseFocusScript(tInstanceRecord* inst)
{
    Inst = inst;
    tResourceID scriptId = World->getWScriptHeaderId(inst, kInstScript_LoseFocus);
    if (scriptId != tResourceID::Invalid()) runScript(scriptId);
    Inst = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", hasOnExpireScript__C11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
bool cWScriptMan::hasOnExpireScript(tInstanceRecord* inst) const
{
    return tResourceID(World->getWScriptHeaderId(inst, kInstScript_Expire)) != tResourceID::Invalid();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", doOnExpireScript__11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
void cWScriptMan::doOnExpireScript(tInstanceRecord* inst)
{
    Inst = inst;
    tResourceID scriptId = World->getWScriptHeaderId(inst, kInstScript_Expire);
    if (scriptId != tResourceID::Invalid()) runScript(scriptId);
    Inst = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", doOnInitScript__11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
void cWScriptMan::doOnInitScript(tInstanceRecord* inst)
{
    Inst = inst;
    tResourceID scriptId = World->getWScriptHeaderId(inst, kInstScript_Init);
    if (scriptId != tResourceID::Invalid()) runScript(scriptId);
    Inst = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", hasOnFrameUpdateScript__11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
bool cWScriptMan::hasOnFrameUpdateScript(tInstanceRecord* inst)
{
    return tResourceID(World->getWScriptHeaderId(inst, kInstScript_FrameUpdate)) != tResourceID::Invalid();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", doOnFrameUpdateScript__11cWScriptManP15tInstanceRecord);
#ifdef SKIP_ASM
void cWScriptMan::doOnFrameUpdateScript(tInstanceRecord* inst)
{
    Inst = inst;
    tResourceID scriptId = World->getWScriptHeaderId(inst, kInstScript_FrameUpdate);
    if (scriptId != tResourceID::Invalid()) runScript(scriptId);
    Inst = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", gotoTask__11cWScriptManUi);
#ifdef SKIP_ASM
void cWScriptMan::gotoTask(unsigned int taskId)
{
    if (CurrentProcess != 0) CurrentProcess->gotoTask(taskId);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", advanceToTask__11cWScriptManUi);
#ifdef SKIP_ASM
void cWScriptMan::advanceToTask(unsigned int taskId)
{
    if (CurrentProcess != 0) CurrentProcess->advanceToTask(taskId);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", doProcessCmd__11cWScriptManUii);
#ifdef SKIP_ASM
// kWScriptId_None: the process whose script asks.
void cWScriptMan::doProcessCmd(unsigned int processId, int cmd)
{
    cWScriptProcess* process = CurrentProcess;
    switch (cmd) {
    case kMissionCmd_Start:
        if (processId != kWScriptId_None) process = IdleList.findProcess(processId);
        if (process != 0) startProcess(process);
        break;
    case kMissionCmd_Stop:
        if (processId != kWScriptId_None) process = ActiveList.findProcess(processId);
        if (process != 0) stopProcess(process);
        break;
    case kMissionCmd_EndTask:
        if (processId != kWScriptId_None) process = ActiveList.findProcess(processId);
        if (process != 0) process->endTask();
        break;
    case kMissionCmd_End:
        if (processId != kWScriptId_None) process = ActiveList.findProcess(processId);
        if (process != 0) process->end();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", doMissionCmd__11cWScriptManUiii);
#ifdef SKIP_ASM
// The first switch is for any process, the second for missions only. kWScriptId_None: the mission whose script asks.
// Away from the mountain, or with two riders, only the last two questions have an answer.
int cWScriptMan::doMissionCmd(unsigned int missionId, int cmd, int being)
{
    bool32 force = false;
    if (PC_HOOK_HANDLED(freeroam_mission, cmd)) // PC: no missions in a multi-rider free ride (pc/net)
        return 0;
    int pcAnswer;
    if (PC_HOOK_HANDLED(career_mission_cmd, (int)missionId, cmd, &being, &pcAnswer, &force))
        return pcAnswer;                // PC: an online co-op career's Big Challenges, per rider (pc/ctm)
    if (cmd == kMissionCmd_IsCompleted || cmd == kMissionCmd_IsLast) force = true;
    cBE::getBE()->getInterface(kInt_Newrace);
    if (!force) {
        if (cBENewRaceInterface_newRace.cGameMode != kGAMEMODE_FREERIDE) return 0;
        if (SSXApp->Game->AI->NumberOfPlayersAllocated != 1) return 0;
    }
    int savedBeing = Being;
    if (being != kWScriptBeing_None) Being = being;

    switch (cmd) {
    case kMissionCmd_Stop:
    case kMissionCmd_Start:
    case kMissionCmd_EndTask:
    case kMissionCmd_End:
        doProcessCmd(missionId, cmd);
        break;
    case kMissionCmd_MenuStart:
    case kMissionCmd_MenuFail:
    case kMissionCmd_MenuUnused: {
        int replayState = SSXApp->Game->Replay->State;
        bool isReplay = replayState != kGameRecording && replayState < kPreRace;
        if (!isReplay) MissionMenuQueue.addEntry(missionId, cmd, Being);
        break;
    }
    }

    int answer = 0;
    cWScriptMission* mission = getCurrentMission();
    cBEMissionInterface* missions = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
    switch (cmd) {
    case kMissionCmd_Stop:
        break;
    case kMissionCmd_Restart:
        if (missionId != kWScriptId_None) {
            mission = ActiveList.findMission(missionId);
            if (mission == 0) mission = IdleList.findMission(missionId);
        }
        if (mission != 0) {
            mission->missionRestart();
            cAudioInterface::bxAudio()->BigChallengeBegin(missionId);
        }
        break;
    case kMissionCmd_Complete:
        if (missionId != kWScriptId_None) mission = ActiveList.findMission(missionId);
        if (mission != 0) mission->processComplete();
        break;
    case kMissionCmd_Fail:
        if (missionId != kWScriptId_None) mission = ActiveList.findMission(missionId);
        if (mission != 0) {
            mission->missionFail();
            cAudioInterface::bxAudio()->BigChallengeFailed(false);
        }
        break;
    case kMissionCmd_UpdateWorld:
        if (missionId != kWScriptId_None) {
            mission = ActiveList.findMission(missionId);
            if (mission == 0) mission = IdleList.findMission(missionId);
        }
        if (mission != 0) mission->missionUpdateWorld();
        break;
    case kMissionCmd_IsLocked:
        if (missionId == kWScriptId_None) {
            if (mission != 0) missionId = mission->ProcessId;
            if (missionId == kWScriptId_None) break;
        }
        answer = missions->isMissionLocked(missionId) != 0;
        break;
    case kMissionCmd_IsReady:
        if (missionId == kWScriptId_None) {
            if (mission != 0) missionId = mission->ProcessId;
            if (missionId == kWScriptId_None) break;
        }
        answer = missions->isMissionReady(missionId) != 0;
        break;
    case kMissionCmd_IsShowIcon:
        if (missionId == kWScriptId_None) {
            if (mission != 0) missionId = mission->ProcessId;
            if (missionId == kWScriptId_None) break;
        }
        if (LocalMissionCmd == kLocalMissionCmd_Start) break;
        if (isLocalMissionActive()) break;
        if (missions->isMissionShowIcon(missionId)) {
            answer = 1;
        } else {
            answer = 0;
        }
        break;
    case kMissionCmd_IsLast:
        if (missionId == kWScriptId_None) {
            if (mission != 0) missionId = mission->ProcessId;
            if (missionId == kWScriptId_None) break;
        }
        answer = missions->getNextMissionID(missionId) == kWScriptId_None;
        break;
    case kMissionCmd_IsAvailable:
        if (missionId == kWScriptId_None) {
            if (mission != 0) missionId = mission->ProcessId;
            if (missionId == kWScriptId_None) break;
        }
        answer = missions->isMissionAvailable(missionId) != 0;
        break;
    case kMissionCmd_IsCompleted:
        if (missionId == kWScriptId_None) {
            if (mission != 0) missionId = mission->ProcessId;
            if (missionId == kWScriptId_None) break;
        }
        answer = missions->isMissionCompleted(missionId) != 0;
        break;
    }
    Being = savedBeing;
    return answer;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", runScriptCode__11cWScriptManP15cWScriptProcessPCc);
#ifdef SKIP_ASM
void cWScriptMan::runScriptCode(cWScriptProcess* process, const char* data)
{
    luno_cLunoFunc func;
    luno_cLunoVar result;
    tInstanceRecord* savedInst;
    cWScriptProcess* savedProcess = CurrentProcess;
    CurrentProcess = process;
    savedInst = Inst;
    func.init(data, 0);
    result.setNil();
    luno_cLunoVM vm;
    luno_cLunoTable* locals = CurrentProcess->Local;
    if (locals != 0) {
        vm.run(func, *locals, result);
    } else {
        locals = new ("SetupLocalTable", 0x20000000, 0) luno_cLunoTable(8);
        vm.run(func, *locals, result);
        delete locals;
    }
    CurrentProcess = savedProcess;
    Inst = savedInst;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", runScriptCode__11cWScriptManP12cWScriptTaskPCc);
#ifdef SKIP_ASM
void cWScriptMan::runScriptCode(cWScriptTask* task, const char* data)
{
    luno_cLunoFunc func;
    luno_cLunoVar result;
    tInstanceRecord* savedInst;
    cWScriptTask* savedTask = CurrentTask;
    CurrentTask = task;
    savedInst = Inst;
    func.init(data, 0);
    result.setNil();
    luno_cLunoVM vm;
    luno_cLunoTable* locals = CurrentTask->Process->Local;
    if (locals != 0) {
        vm.run(func, *locals, result);
    } else {
        locals = new ("SetupLocalTable", 0x20000000, 0) luno_cLunoTable(8);
        vm.run(func, *locals, result);
        delete locals;
    }
    CurrentTask = savedTask;
    Inst = savedInst;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", getCurrentMission__11cWScriptMan);
#ifdef SKIP_ASM
cWScriptMission* cWScriptMan::getCurrentMission()
{
    if (CurrentProcess != 0 && CurrentProcess->isMission()) return static_cast<cWScriptMission*>(CurrentProcess);
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", getCurrentTrick__C11cWScriptManii);
#ifdef SKIP_ASM
// Of the trick the scripts are being told about, whoever did it.
// Matched by peak3project (github.com/peak3project/ssx3).
int cWScriptMan::getCurrentTrick(int being, int cmd) const
{
    if (TrickDef != 0) {
        switch (cmd) {
        case kTrickField_Rail: return TrickDef->rail;
        case kTrickField_RailSpin: return TrickDef->railSpin;
        case kTrickField_Takeoff: return TrickDef->takeoff;
        case kTrickField_Orient: return TrickDef->orient;
        case kTrickField_Spin: return TrickDef->spin;
        case kTrickField_Reps: return TrickDef->reps;
        case kTrickField_Flip: return TrickDef->flip;
        case kTrickField_Special: return TrickDef->special;
        case kTrickField_PostSpin: return TrickDef->postSpin;
        case kTrickField_UberGrind: return TrickDef->uberGrind;
        case kTrickField_Grab: return TrickDef->grab;
        case kTrickField_ToLate: return TrickDef->toLate;
        case kTrickField_Handplant: return TrickDef->handplant;
        case kTrickField_Land: return TrickDef->land;
        case kTrickField_Press: return TrickDef->press;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", __12cProcessList);
#ifdef SKIP_ASM
cProcessList::cProcessList()
{
    List = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", _$_12cProcessList);
#ifdef SKIP_ASM
cProcessList::~cProcessList()
{
    cWScriptProcess* next = List;
    while (next != 0) {
        cWScriptProcess* process = next;
        next = process->Next;
        delete process;
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", unloadSection__12cProcessListUi);
#ifdef SKIP_ASM
// Only finds the section's processes at the front and right behind the first other one, and doesn't unlink the latter:
// EA must have counted on a section's processes being together.
void cProcessList::unloadSection(unsigned int sectionId)
{
    if (List == 0) return;
    cWScriptProcess* next = List->Next;
    if (List->SectionId == sectionId) {
        for (;;) {
            delete List;
            List = next;
            cWScriptProcess* process = next;
            if (process == 0) return;
            next = process->Next;
            if (process->SectionId != sectionId) break;
        }
    }
    if (List == 0) return;
    next = List->Next;
    while (next != 0) {
        cWScriptProcess* process = next;
        next = process->Next;
        if (process->SectionId != sectionId) break;
        delete process;
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", deleteAll__12cProcessList);
#ifdef SKIP_ASM
void cProcessList::deleteAll()
{
    cWScriptProcess* process;
    while ((process = removeHead()) != 0) delete process;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", removeHead__12cProcessList);
#ifdef SKIP_ASM
cWScriptProcess* cProcessList::removeHead()
{
    cWScriptProcess* process = List;
    if (process != 0) List = process->Next;
    return process;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", getCount__C12cProcessList);
#ifdef SKIP_ASM
int cProcessList::getCount() const
{
    int count = 0;
    for (cWScriptProcess* process = List; process != 0; process = process->Next) count++;
    return count;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", addProcess__12cProcessListP15cWScriptProcess);
#ifdef SKIP_ASM
void cProcessList::addProcess(cWScriptProcess* process)
{
    process->Next = List;
    List = process;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", appendProcess__12cProcessListP15cWScriptProcess);
#ifdef SKIP_ASM
void cProcessList::appendProcess(cWScriptProcess* process)
{
    process->Next = 0;
    cWScriptProcess* last = List;
    if (last != 0) {
        while (last->Next != 0) last = last->Next;
        last->Next = process;
    } else {
        List = process;
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", addProcess__12cProcessListP15cWScriptMission);
#ifdef SKIP_ASM
void cProcessList::addProcess(cWScriptMission* process)
{
    process->Next = List;
    List = process;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", removeProcess__12cProcessListP15cWScriptProcess);
#ifdef SKIP_ASM
bool cProcessList::removeProcess(cWScriptProcess* process)
{
    if (process == List) {
        List = process->Next;
        return true;
    }
    cWScriptProcess* current = List;
    if (current != 0) {
        cWScriptProcess* prev = current;
        do {
            current = current->Next;
            if (current == process) {
                prev->Next = current->Next;
                return true;
            }
            prev = current;
        } while (current != 0);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", findProcess__C12cProcessListUi);
#ifdef SKIP_ASM
cWScriptProcess* cProcessList::findProcess(unsigned int processId) const
{
    for (cWScriptProcess* process = List; process != 0; process = process->Next) {
        if (process->ProcessId == processId) return process;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", findProcess__C12cProcessListPCc);
#ifdef SKIP_ASM
cWScriptProcess* cProcessList::findProcess(const char* name) const
{
    return findProcess(GetHashValue32(name));
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", findMission__C12cProcessListUi);
#ifdef SKIP_ASM
cWScriptMission* cProcessList::findMission(unsigned int missionId) const
{
    cWScriptMission* mission = 0;
    if (missionId != kWScriptId_None) {
        cWScriptProcess* process = findProcess(missionId);
        if (process != 0 && process->isMission()) mission = static_cast<cWScriptMission*>(process);
    }
    return mission;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", findMission__C12cProcessListPCc);
#ifdef SKIP_ASM
cWScriptMission* cProcessList::findMission(const char* name) const
{
    return findMission(GetHashValue32(name));
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", findProcess__C12cProcessListP15cWScriptProcess);
#ifdef SKIP_ASM
bool cProcessList::findProcess(cWScriptProcess* process) const
{
    for (cWScriptProcess* current = List; current != 0; current = current->Next) {
        if (current == process) return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", findMission__11cWScriptManUi);
#ifdef SKIP_ASM
cWScriptMission* cWScriptMan::findMission(unsigned int missionId)
{
    cWScriptMission* mission = ActiveList.findMission(missionId);
    if (mission == 0) mission = IdleList.findMission(missionId);
    if (mission == 0) mission = AddList.findMission(missionId);
    return mission;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", render__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::render()
{
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", updateMissionPoints__11cWScriptManii);
#ifdef SKIP_ASM
void cWScriptMan::updateMissionPoints(int points, int goal)
{
    MissionPointsEnable = true;
    MissionPoints = points;
    MissionPointsGoal = goal;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", updateMissionCount__11cWScriptManii);
#ifdef SKIP_ASM
void cWScriptMan::updateMissionCount(int count, int max)
{
    MissionCountEnable = true;
    MissionCount = count;
    MissionCountMax = max;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", updateMissionTicks__11cWScriptManii);
#ifdef SKIP_ASM
void cWScriptMan::updateMissionTicks(int ticks, int dir)
{
    MissionTicksEnable = true;
    MissionTicks = ticks;
    MissionTicksDir = dir;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", updateMissionHeight__11cWScriptManiP15tInstanceRecord);
#ifdef SKIP_ASM
void cWScriptMan::updateMissionHeight(int being, tInstanceRecord* inst)
{
    MissionHeightEnable = true;
    MissionHeightBeing = being;
    MissionHeightInstId = inst->m_RID;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", updateMissionTrick__11cWScriptManRC13tTrickNameDef);
#ifdef SKIP_ASM
void cWScriptMan::updateMissionTrick(const tTrickNameDef& trickdef)
{
    MissionTrickEnable = true;
    MissionTrick = trickdef;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", startLocalMission__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::startLocalMission()
{
    SSXApp->Game->PlaybackMan->stop();
    SSXApp->Game->Replay->reset();
    LocalMissionCmd = kLocalMissionCmd_Start;
    LocalMissionCmdId = LocalMissionId;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", previewLocalMission__11cWScriptMan);
#ifdef SKIP_ASM
bool cWScriptMan::previewLocalMission()
{
    if (PC_HOOK_HANDLED(career_preview, (int)LocalMissionId)) // PC: no preview (a world rewind) in an online career
        return false;
    SSXApp->Game->PlaybackMan->stop();
    SSXApp->Game->Replay->reset();
    if (SSXApp->Game->PlaybackMan->setupPreview(LocalMissionId)) {
        LocalMissionCmd = kLocalMissionCmd_Preview;
        LocalMissionCmdId = LocalMissionId;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", cancelPreviewLocalMission__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::cancelPreviewLocalMission()
{
    SSXApp->Game->PlaybackMan->stop();
    SSXApp->Game->PlaybackMan->reset();
    LocalMissionCmd = kLocalMissionCmd_CancelPreview;
    LocalMissionCmdId = LocalMissionId;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", cancelLocalMission__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::cancelLocalMission()
{
    SSXApp->Game->PlaybackMan->stop();
    SSXApp->Game->PlaybackMan->reset();
    SSXApp->Game->Replay->reset();
    SSXApp->Game->Replay->startRace();
    SSXApp->Game->AI->Riders[Being]->resetForMission();
    LocalMissionCmd = kLocalMissionCmd_Cancel;
    LocalMissionCmdId = LocalMissionId;
    LocalMissionId = kWScriptId_None;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", restartLocalMission__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::restartLocalMission()
{
    SSXApp->Game->PlaybackMan->stop();
    SSXApp->Game->Replay->reset();
    SSXApp->Game->Replay->startRace();
    LocalMissionCmd = kLocalMissionCmd_Restart;
    LocalMissionCmdId = LocalMissionId;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", quitLocalMission__11cWScriptMan);
#ifdef SKIP_ASM
void cWScriptMan::quitLocalMission()
{
    SSXApp->Game->PlaybackMan->stop();
    SSXApp->Game->PlaybackMan->reset();
    SSXApp->Game->Replay->reset();
    SSXApp->Game->Replay->startRace();
    SSXApp->Game->AI->Riders[Being]->resetForMission();
    LocalMissionCmd = kLocalMissionCmd_Quit;
    LocalMissionCmdId = LocalMissionId;
    LocalMissionId = kWScriptId_None;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", failActiveLocalMission__11cWScriptMan);
#ifdef SKIP_ASM
// Stops every other process too.
void cWScriptMan::failActiveLocalMission()
{
    if (LocalMissionId != kWScriptId_None) {
        cWScriptMission* mission = ActiveList.findMission(LocalMissionId);
        if (mission != 0) mission->end();
        LocalMissionCmd = kLocalMissionCmd_None;
        LocalMissionCmdId = kWScriptId_None;
        LocalMissionId = kWScriptId_None;
    }
    cWScriptProcess* process;
    while ((process = ActiveList.removeHead()) != 0) {
        process->State = 0;
        IdleList.addProcess(process);
    }
    MissionMenuQueue.empty();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", isProcessActive__C11cWScriptManP15cWScriptProcess);
#ifdef SKIP_ASM
bool cWScriptMan::isProcessActive(cWScriptProcess* process) const
{
    return ActiveList.findProcess(process->ProcessId) != 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", isLocalMissionActive__C11cWScriptMan);
#ifdef SKIP_ASM
bool cWScriptMan::isLocalMissionActive() const
{
    int count = 0;
    for (cWScriptProcess* process = ActiveList.List; process != 0; process = process->Next) {
        if (process->isMission() && static_cast<cWScriptMission*>(process)->Scope == kMissionScope_Local) count++;
    }
    return count != 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", collectPool__11cWScriptManUii);
#ifdef SKIP_ASM
void cWScriptMan::collectPool(unsigned int poolId, int size)
{
    for (int i = 0; i < kNumCollectPools; i++) {
        if (CollectPools[i].PoolId == poolId) return;
        if (CollectPools[i].PoolId == kWScriptId_None) {
            CollectPools[i].init();
            CollectPools[i].PoolId = poolId;
            CollectPools[i].Size = size;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", collect__11cWScriptManiUiG11tResourceID);
#ifdef SKIP_ASM
void cWScriptMan::collect(int being, unsigned int poolId, tResourceID instId)
{
    // PC: an online co-op career's shared credit (pc/ctm)
    if (PC_HOOK_HANDLED(career_collect, being, poolId, instId.m_uiRID))
        return;
    cCollectPool* pool = CollectPools;
    for (int i = 0; i < kNumCollectPools; i++, pool++) {
        if (pool->PoolId == poolId) {
            pool->collect(instId);
            cAudioInterface::bxAudio()->PlayIconSound(keIcon_Collectable, 0, 1.0f);
            cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
            cBEEconInterface* econ = (cBEEconInterface*)cBE::getBE()->getInterface(kInt_Economy);
            int peak = newRace->getLocationPeak();
            int cash = econ->getCollectableCash(peak);
            SSXApp->Game->AI->Riders[being]->flagEventAddCollectible(peak, cash);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", collectCount__11cWScriptManUi);
#ifdef SKIP_ASM
int cWScriptMan::collectCount(unsigned int poolId)
{
    cCollectPool* pool = CollectPools;
    for (int i = 0; i < kNumCollectPools; i++, pool++) {
        if (pool->PoolId == poolId) return pool->collectCount();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", collectInst__11cWScriptManUiP11tResourceIDi);
#ifdef SKIP_ASM
void cWScriptMan::collectInst(unsigned int poolId, tResourceID* instIds, int size)
{
    cCollectPool* pool = CollectPools;
    for (int i = 0; i < kNumCollectPools; i++, pool++) {
        if (pool->PoolId == poolId) {
            pool->collectInst(instIds, size);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", writeToReplayFrame__11cWScriptManP15cReplayFramePtr);
#ifdef SKIP_ASM
void cWScriptMan::writeToReplayFrame(cReplayFramePtr* data)
{
    int numTables;
    int i;
    data->write((const char*)static_cast<cWScriptManState*>(this), sizeof(cWScriptManState));
    for (int pool = 0; pool < kNumCollectPools; pool++) {
        CollectPools[pool].writeToReplayFrame(data);
    }
    writeReplayProcessList(ActiveList, data);
    writeReplayProcessList(AddList, data);

    numTables = 0;
    for (int table = 0; table < kNumGlobalTables; table++) {
        if (GlobalTables[table] != 0) numTables++;
    }
    data->write((const char*)&numTables, sizeof(numTables));
    for (i = 0; i < kNumGlobalTables; i++) {
        if (GlobalTables[i] != 0) {
            data->write((const char*)&i, sizeof(i));
            int base = (int)World->m_pWScriptCache->getScriptBase(i);
            GlobalTables[i]->writeToReplayFrame(data, base);
        }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", writeReplayProcessList__11cWScriptManRC12cProcessListP15cReplayFramePtr);
#ifdef SKIP_ASM
void cWScriptMan::writeReplayProcessList(const cProcessList& list, cReplayFramePtr* data)
{
    int count = list.getCount();
    data->write((const char*)&count, sizeof(count));
    for (cWScriptProcess* process = list.List; process != 0; process = process->Next) {
        unsigned int processId = process->ProcessId;
        data->write((const char*)&processId, sizeof(processId));
        process->writeToReplayFrame(data);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", readFromReplayFrame__11cWScriptManP15cReplayFramePtr);
#ifdef SKIP_ASM
void cWScriptMan::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)static_cast<cWScriptManState*>(this), sizeof(cWScriptManState));
    for (int pool = 0; pool < kNumCollectPools; pool++) {
        CollectPools[pool].readFromReplayFrame(data);
    }

    cWScriptProcess* process;
    while ((process = ActiveList.removeHead()) != 0) {
        process->State = 0;
        IdleList.addProcess(process);
    }
    while ((process = AddList.removeHead()) != 0) {
        process->State = 0;
        IdleList.addProcess(process);
    }
    readReplayProcessList(ActiveList, data);
    readReplayProcessList(AddList, data);

    for (int table = 0; table < kNumGlobalTables; table++) {
        if (GlobalTables[table] != 0) GlobalTables[table]->emptyTable();
    }
    int numTables;
    data->read((char*)&numTables, sizeof(numTables));
    for (int i = 0; i < numTables; i++) {
        int sectionId;
        data->read((char*)&sectionId, sizeof(sectionId));
        int base = (int)World->m_pWScriptCache->getScriptBase(sectionId);
        GlobalTables[sectionId]->readFromReplayFrame(data, base);
    }
    Inst = 0;
    CollideInfo = 0;
    IntersectInfo = 0;
    CurrentProcess = 0;
    CurrentTask = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", readReplayProcessList__11cWScriptManR12cProcessListP15cReplayFramePtr);
#ifdef SKIP_ASM
void cWScriptMan::readReplayProcessList(cProcessList& list, cReplayFramePtr* data)
{
    int count;
    unsigned int processId;
    int i = 0;
    data->read((char*)&count, sizeof(count));
    for (; i < count; i++) {
        data->read((char*)&processId, sizeof(processId));
        cWScriptProcess* process = IdleList.findProcess(processId);
        IdleList.removeProcess(process);
        process->readFromReplayFrame(data);
        list.appendProcess(process);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", checkGate__11cWScriptManG11tResourceIDN21);
#ifdef SKIP_ASM
// The gate is instId2, between the ones before and after it (one of them may be missing). Missed: the rider is farther
// from the gate before than the gate is, and farther from the gate than the next one is, with something to spare.
int cWScriptMan::checkGate(tResourceID instId1, tResourceID instId2, tResourceID instId3)
{
    tInstanceRecord* prevGate = 0;
    tInstanceRecord* gate = 0;
    tInstanceRecord* nextGate = 0;
    if (instId1 != tResourceID::Invalid()) prevGate = cWorld_m_pTheWorld->getInstanceResource(instId1);
    if (instId2 != tResourceID::Invalid()) gate = cWorld_m_pTheWorld->getInstanceResource(instId2);
    if (instId3 != tResourceID::Invalid()) nextGate = cWorld_m_pTheWorld->getInstanceResource(instId3);
    cBeing& being = *SSXApp->Game->AI->Riders[Being];
    if (being.isIntersecting(gate)) return kGate_Passed;

    t4Vector* pos = being.getPosition();
    float distance;
    float limit;
    if (prevGate != 0) {
        distance = Vec4Length(*pos - InstancePos(prevGate));
        limit = Vec4Length(InstancePos(gate) - InstancePos(prevGate)) * 1.1f;
    } else {
        distance = Vec4Length(*pos - InstancePos(gate));
        limit = Vec4Length(InstancePos(nextGate) - InstancePos(gate)) * 1.5f;
    }
    if (distance <= limit) return kGate_Near;
    if (nextGate != 0) {
        distance = Vec4Length(*pos - InstancePos(gate));
        limit = Vec4Length(InstancePos(nextGate) - InstancePos(gate)) * 1.1f;
    } else {
        distance = Vec4Length(*pos - InstancePos(gate));
        limit = Vec4Length(InstancePos(gate) - InstancePos(prevGate)) * 1.5f;
    }
    if (distance <= limit) return kGate_Near;
    return kGate_Missed;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", init__12cCollectPool);
#ifdef SKIP_ASM
void cCollectPool::init()
{
    PoolId = kWScriptId_None;
    Size = 0;
    NumInstIds = 0;
    for (int i = 0; i < 64; i++) {
        InstIds[i] = tResourceID::Invalid();
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", collect__12cCollectPoolG11tResourceID);
#ifdef SKIP_ASM
void cCollectPool::collect(tResourceID instId)
{
    for (int i = 0; i < NumInstIds; i++) {
        if (InstIds[i] == instId) {
            // PC: an imported track's collectibles stay out of the save (pc/tracks)
            if (PC_HOOK_HANDLED(track_save, 4, cBENewRaceInterface_newRace.iLocationIdx))
                return;
            ((cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission))->setBit(0, i, PoolId);
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", collectCount__12cCollectPool);
#ifdef SKIP_ASM
int cCollectPool::collectCount()
{
    int pcCount;
    if (PC_HOOK_HANDLED(career_collect_count, PoolId, &pcCount))
        return pcCount;                 // PC: an online co-op career's count: both records' (pc/ctm); never on the PS2
    return ((cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission))->getCurrentCollectByType(0, PoolId);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", collectInst__12cCollectPoolP11tResourceIDi);
#ifdef SKIP_ASM
// Takes a collectible out of the world (name ours).
static inline void RemoveInstance(tResourceID instId)
{
    tInstanceRecord* inst = cWorld_m_pTheWorld->getInstanceResource(instId);
    delete inst->m_pActiveNode;
    new ("DeadNode", 0x20000000, 0) cDeadNode(inst);
}

// The pool's instances. The ones the player has are not there, and on a course's path there are none at all.
void cCollectPool::collectInst(tResourceID* instIds, int size)
{
    cBEMissionInterface* missions = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
    for (int i = 0; i < size; i++) {
        if (instIds[i] == tResourceID::Invalid()) continue;
        InstIds[NumInstIds] = instIds[i];
        cBE::getBE()->getInterface(kInt_Newrace);
        if (cBENewRaceInterface_newRace.cGamePath == 0
            && !PC_HOOK_HANDLED(freeroam_collect_inst, instIds[i].m_uiRID)) { // PC: online Free Ride (pc/net)
            if (missions->isBitSet(0, NumInstIds, PoolId)
                && !PC_HOOK_HANDLED(career_collect_keep, NumInstIds, PoolId)) // PC: co-op: both (pc/ctm)
                RemoveInstance(instIds[i]);
        } else {
            RemoveInstance(instIds[i]);
        }
        NumInstIds++;
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", writeToReplayFrame__12cCollectPoolP15cReplayFramePtr);
#ifdef SKIP_ASM
void cCollectPool::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)this, sizeof(cCollectPool));
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", readFromReplayFrame__12cCollectPoolP15cReplayFramePtr);
#ifdef SKIP_ASM
void cCollectPool::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)this, sizeof(cCollectPool));
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", __17tMissionMenuQueue);
#ifdef SKIP_ASM
tMissionMenuQueue::tMissionMenuQueue()
{
    init();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", init__17tMissionMenuQueue);
#ifdef SKIP_ASM
void tMissionMenuQueue::init()
{
    Current = 0;
    Next = 0;
    MEM_fill(Queue, 0, sizeof(Queue));
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", empty__17tMissionMenuQueue);
#ifdef SKIP_ASM
void tMissionMenuQueue::empty()
{
    Current = 0;
    Next = 0;
    MEM_fill(Queue, 0, sizeof(Queue));
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", addEntry__17tMissionMenuQueueUiii);
#ifdef SKIP_ASM
// Nothing looks whether the queue is full.
void tMissionMenuQueue::addEntry(unsigned int missionId, int cmd, int being)
{
    Queue[Next].MissionId = missionId;
    Queue[Next].Cmd = cmd;
    Queue[Next].Being = being;
    Next = (Next + 1) % 16;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", getNextEntry__17tMissionMenuQueue);
#ifdef SKIP_ASM
tMissionMenuQueueEntry* tMissionMenuQueue::getNextEntry()
{
    int current = Current;
    if (current == Next) return 0;
    Current = (current + 1) % 16;
    return &Queue[current];
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", getEntry__17tMissionMenuQueue);
#ifdef SKIP_ASM
tMissionMenuQueueEntry* tMissionMenuQueue::getEntry()
{
    if (Current == Next) return 0;
    return &Queue[Current];
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptman", func_0030C898);
#ifdef SKIP_ASM
// Nothing calls it (a print of a build with debug output?).
extern "C" void* func_0030C898(void* self, ...)
{
    return self;
}
#endif
