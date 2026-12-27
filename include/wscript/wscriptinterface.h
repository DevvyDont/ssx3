#ifndef WSCRIPT_WSCRIPTINTERFACE_H
#define WSCRIPT_WSCRIPTINTERFACE_H

// The small functions between the world-script functions (wscript/wscriptfunc.cpp) and the game: EA's own
// wscript/wscriptinterface.h, by On Tour's debug data (docs/classes/wscriptfunc.md).

#include "ai/ai.h"
#include "ai/missionrider.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "bx/math3d.h"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintnewrace.h"
#include "camera/camera.h"
#include "main/crowdman2d.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/sectionman.h"
#include "main/ssxapp.h"
#include "object/instancenode.h"
#include "object/railmannode.h"
#include "replay/replay.h"
#include "scripter/nislistid.h"
#include "scripter/ssxscriptengine.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "wscript/wscriptman.h"

extern cWScriptMan* cWScriptMan_TheWScriptMan;

// EA's cWScriptMan::getTheWScriptMan, whose retail body lies in wscript/all_in_one_wscript.
static inline cWScriptMan* getTheWScriptMan() { return cWScriptMan_TheWScriptMan; }

// tRiderActionData::Type / tRiderMetricData::Cmd (RiderActionFunc, RiderMetricFunc): each names the eMissionQuery
// (ai/rider.h) it is mapped to.
enum eScriptRiderQuery {
    kRiderQuery_Ground = 0,
    kRiderQuery_Air = 1,
    kRiderQuery_Railslide = 2,
    kRiderQuery_Wipeout = 3,
    kRiderQuery_Reset = 4,
    kRiderQuery_GrabHeld = 5,
    kRiderQuery_TweakHeld = 6,
    kRiderQuery_UberHeld = 7,
    kRiderQuery_TotalStylePoints = 8,
    kRiderQuery_TotalPoints = 9,
    kRiderQuery_NosePress = 10,
    kRiderQuery_TailPress = 11,
    kRiderQuery_Boosting = 12,
    kRiderQuery_Stall = 13,
    kRiderQuery_OffAxis = 14,
    kRiderQuery_Inverted = 15,
    kRiderQuery_NumPerfectLanding = 16,
    kRiderQuery_NumLastSecondLanding = 17,
    kRiderQuery_Punching = 18
};

// tIsIconEnabledData::Type (IsIconEnabledFunc): the custom race rule each tests, by the rule's name text
// (cFEStateRuleSelect_ruleTextIDs: rule 10 kT_11Multipliers, bit 6; rule 12 kT_11PowerUps, bit 8; rule 11
// kT_OVRCMNNoPtIcons, bit 7).
enum eScriptIconType { kScriptIcon_Multiplier = 0, kScriptIcon_PowerUp = 1, kScriptIcon_Points = 2 };

// tRailData::Cmd (RailFunc): cRailManNode_addRail's on flag.
enum eRailCmd { kRailCmd_Off = 0, kRailCmd_On = 1 };

// tSectionData::Cmd (SectionFunc): cSectionMan_load; nothing (1 is handled and ignored); cSectionMan_activate; game
// state kGFSM_UserSelect with startup flag 2 and a scripted DJ line (cSSXAudio::BeginScriptedDJLine), or with flag 0; a
// sky swap.
enum eSectionCmd {
    kSectionCmd_Load = 0,
    kSectionCmd_Ignored = 1,
    kSectionCmd_Activate = 2,
    kSectionCmd_UserSelectDJ = 3,
    kSectionCmd_UserSelect = 4,
    kSectionCmd_SkySwap = 5
};

// tCrowd2dData::Cmd (Crowd2dFunc): a bone of the instance follows the crowd's shared movement; nothing; the instance
// gets a place among the crowd's quads, or gives it back.
enum eCrowd2dCmd {
    kCrowd2dCmd_Attach = 0,
    kCrowd2dCmd_Ignored = 1,
    kCrowd2dCmd_AddQuad = 2,
    kCrowd2dCmd_RemoveQuad = 3
};

extern "C" void cRailManNode_addRail(tResourceID rid, int add);
extern int SetGameModeFunc_sectionModeTable[8]; // the section manager's mode (eSectionManMode) for each script mode
extern eCamShakeType CameraShakeFunc_shakeTypeTable[2]; // the camera's shake type for each of the script's

static inline tInstanceRecord* getInstance(tResourceID instId)
{
    return cWorld_m_pTheWorld->getInstanceResource(instId);
}

static inline cInstanceNode* getInstanceNode(tResourceID instId)
{
    tInstanceRecord* inst = getInstance(instId);
    return inst ? inst->m_pActiveNode : 0;
}

static inline cBeing* getBeing(int being) { return SSXApp->Game->AI->getRider(being); }

static inline void aiEvent(int eventId, int being, float arg)
{
    SSXApp->Game->AI->getRider(being)->flagEventWorld(eventId, arg);
}

static inline void worldSound(tInstanceRecord* inst, int audiopatch)
{
    cAudioInterface::bxAudio()->WorldSound(inst, audiopatch);
}

static inline void attachSound(tInstanceRecord* inst, int audiopatch, int mesh)
{
    cAudioInterface::bxAudio()->AttachSound(inst, audiopatch, mesh);
}

static inline void detachSound(tInstanceRecord* inst, int audiopatch, int mesh)
{
    cAudioInterface::bxAudio()->DetachSound(inst, audiopatch, mesh);
}

static inline void setRail(tResourceID splineId, int cmd)
{
    if (cmd == kRailCmd_On)
        cRailManNode_addRail(splineId, kRailCmd_On);
    else if (cmd == kRailCmd_Off)
        cRailManNode_addRail(splineId, kRailCmd_Off);
}

static inline void collectPool(unsigned int poolId, int size)
{
    cWScriptMan_TheWScriptMan->collectPool(poolId, size);
}

static inline void collect(int being, unsigned int poolId, tResourceID instId)
{
    cWScriptMan_TheWScriptMan->collect(being, poolId, instId.m_uiRID);
}

static inline int collectCount(unsigned int poolId) { return cWScriptMan_TheWScriptMan->collectCount(poolId); }

static inline int mission(unsigned int missionId, int cmd)
{
    return cWScriptMan_TheWScriptMan->doMissionCmd(missionId, cmd, -1);
}

static inline void movie(tInstanceRecord*, int) {}

static inline void transport(int being, const t4Matrix& mat) { SSXApp->Game->AI->getRider(being)->transport(mat); }

static inline void initForMission(int being, const t4Matrix& mat)
{
    SSXApp->Game->AI->getRider(being)->initForMission(mat);
}

static inline tInstanceRecord* getCurrentInst() { return cWScriptMan_TheWScriptMan->Inst; }

static inline void setInstId(tResourceID instId)
{
    cWScriptMan* scriptMan = cWScriptMan_TheWScriptMan;
    scriptMan->Inst = getInstance(instId);
}

static inline void process(unsigned int processId, int cmd)
{
    cWScriptMan_TheWScriptMan->doProcessCmd(processId, cmd);
}

static inline int getRiderInt(int being, int type)
{
    cRider* rider = static_cast<cRider*>(getBeing(being));
    switch (type) {
    case kRiderQuery_Wipeout: return rider->getMissionInt(kMQ_Wipeout);
    case kRiderQuery_Reset: return rider->getMissionInt(kMQ_Reset);
    case kRiderQuery_Air: return rider->getMissionInt(kMQ_Air);
    case kRiderQuery_Ground: return rider->getMissionInt(kMQ_Ground);
    case kRiderQuery_Railslide: return rider->getMissionInt(kMQ_Railslide);
    case kRiderQuery_GrabHeld: return rider->getMissionInt(kMQ_GrabHeld);
    case kRiderQuery_TweakHeld: return rider->getMissionInt(kMQ_TweakHeld);
    case kRiderQuery_UberHeld: return rider->getMissionInt(kMQ_UberHeld);
    case kRiderQuery_TotalPoints: return rider->getMissionInt(kMQ_TotalPoints);
    case kRiderQuery_NosePress: return rider->getMissionInt(kMQ_NosePress);
    case kRiderQuery_TailPress: return rider->getMissionInt(kMQ_TailPress);
    case kRiderQuery_Boosting: return rider->getMissionInt(kMQ_Boosting);
    case kRiderQuery_Stall: return rider->getMissionInt(kMQ_Stall);
    case kRiderQuery_OffAxis: return rider->getMissionInt(kMQ_OffAxis);
    case kRiderQuery_Inverted: return rider->getMissionInt(kMQ_Inverted);
    case kRiderQuery_NumPerfectLanding: return rider->getMissionInt(kMQ_NumPerfectLanding);
    case kRiderQuery_NumLastSecondLanding: return rider->getMissionInt(kMQ_NumLastSecondLanding);
    case kRiderQuery_TotalStylePoints: return rider->getMissionInt(kMQ_TotalStylePoints);
    case kRiderQuery_Punching: return rider->getMissionInt(kMQ_Punching);
    }
    return 0;
}

// The rider the running script is about (EA writes it out in each function: static_cast from getBeing).
static inline cRider* getCurrentRider() { return static_cast<cRider*>(getBeing(cWScriptMan_TheWScriptMan->Being)); }

static inline float getDistance() { return Vec4Length(*getCurrentRider()->getVelocity()) * SSXApp->TimerPeriod; }

static inline float getSpeed() { return Vec4Length(*getCurrentRider()->getVelocity()); }

static inline tResourceID getCurrentInstance()
{
    if (cWScriptMan_TheWScriptMan->Inst)
        return tResourceID(cWScriptMan_TheWScriptMan->Inst->m_RID);
    return tResourceID::Invalid();
}

static inline unsigned int getCurrentTask()
{
    cWScriptProcess* process = cWScriptMan_TheWScriptMan->CurrentProcess;
    return process ? process->getRunningTaskId() : 0xFFFFFFFF;
}

static inline tResourceID getCurrentRail()
{
    cRider* rider = getCurrentRider();
    if (rider->getMissionInt(kMQ_Railslide))
        return rider->mRiderHandler->SplineID;
    return tResourceID::Invalid();
}

static inline float animFrame(tInstanceRecord* inst)
{
    return inst->m_pActiveNode ? inst->m_pActiveNode->getAnimFrame() : -1.0f;
}

static inline int animDir(tInstanceRecord* inst)
{
    return inst->m_pActiveNode ? inst->m_pActiveNode->getAnimDir() : 0;
}

static inline int frameUpdateEvent(tInstanceRecord* inst, float frame)
{
    if (inst->m_pActiveNode) {
        frame *= 1.0f / 30.0f; // to seconds of animation
        return inst->m_pActiveNode->frameUpdateEvent(frame);
    }
    return 0;
}

static inline void gotoTask(unsigned int taskId) { cWScriptMan_TheWScriptMan->gotoTask(taskId); }

static inline void advanceToTask(unsigned int taskId) { cWScriptMan_TheWScriptMan->advanceToTask(taskId); }

static inline bool riderInVolume(tInstanceRecord* inst)
{
    if (getCurrentRider()->isIntersecting(inst))
        return true;
    return false;
}

static inline bool riderIsHuman(int being)
{
    if (being != kWScriptBeing_None)
        return !static_cast<cRider*>(getBeing(being))->isComputer();
    return false;
}

static inline void riderInTunnel(int being)
{
    if (being != kWScriptBeing_None)
        static_cast<cRider*>(getBeing(being))->InTunnel = 1;
}

static inline void replayCmd(int being, int cmd) { SSXApp->Game->Replay->eventWScript(being, cmd); }

static inline float riderHeight(int being, tInstanceRecord* inst)
{
    cRider* rider = static_cast<cRider*>(getBeing(being));
    if (rider) {
        float z = rider->getPosition()->z;
        return z - t4Vector(as4Matrix(inst->m_fmTransform).getOffset()).z;
    }
    return 0.0f;
}

static inline void cameraShake(int being, int type, tInstanceRecord* inst, float scale)
{
    if (type == 0) {
        cGame* game = SSXApp->Game;
        int numPlayers = game->AI->getNumPlayers();
        if (inst) {
            for (int i = 0; i < numPlayers; i++) {
                const t4Vector& pos = *game->AI->getPlayer(i)->getPosition();
                const t4Matrix& mat = inst->m_pActiveNode ? *inst->m_pActiveNode->getRootTransform()
                                                          : as4Matrix(inst->m_fmTransform);
                float dist = Vec4Length(pos - t4Vector(mat.getOffset()));
                cRider& rider = *game->AI->getPlayer(i);
                int view = rider.mViewIndex;
                if (rider.mIsLocal)
                    game->ViewMan->PlayerCamera[view]->shakeCamera(CameraShakeFunc_shakeTypeTable[type], 1.0f,
                                                                   dist * scale);
            }
        } else {
            for (int i = 0; i < numPlayers; i++) {
                if (game->AI->getPlayer(i)->getAIIndex() == being) {
                    cRider& rider = *game->AI->getPlayer(i);
                    int view = rider.mViewIndex;
                    if (rider.mIsLocal)
                        game->ViewMan->PlayerCamera[view]->shakeCamera(CameraShakeFunc_shakeTypeTable[type], 1.0f,
                                                                       0.0f);
                    break;
                }
            }
        }
    }
}

static inline void crowd2d(tInstanceRecord* inst, int cmd, int mesh, int context)
{
    unsigned int instId = inst->m_RID;
    if (cmd == kCrowd2dCmd_Attach)
        TheCrowdMan2d->attachBoneToCrowdPose(instId, mesh, context);
    else if (cmd == kCrowd2dCmd_Ignored) {
    } else if (cmd == kCrowd2dCmd_AddQuad)
        TheCrowdMan2d->addQuad(instId);
    else if (cmd == kCrowd2dCmd_RemoveQuad)
        TheCrowdMan2d->removeQuad(instId);
}

// Whether a rider is near enough to pos (300 m) for new particles to be worth it; always so while a cutscene plays.
static inline bool isNearRider(const t4Vector& pos)
{
    const float kParticleDistance = 30000.0f;
    bool isNISPlaying = ScriptEngine->mPlayingNISList != keNISList_Num;
    if (isNISPlaying)
        return true;
    int numPlayers = SSXApp->Game->AI->NumberOfPlayersAllocated;
    for (int i = 0; i < numPlayers; i++) {
        t4Vector toRider = pos - *SSXApp->Game->AI->Players[i]->getPosition();
        if (Vec4Length(toRider) < kParticleDistance)
            return true;
    }
    int numMissionRiders = SSXApp->Game->AI->NumberOfMissionRidersLoaded;
    for (int i = 0; i < numMissionRiders; i++) {
        t4Vector toRider = pos - *SSXApp->Game->AI->MissionRiders[i]->getPosition();
        if (Vec4Length(toRider) < kParticleDistance)
            return true;
    }
    return false;
}

static inline void dangerStart(tResourceID instId, float radius, float delay)
{
    SSXApp->Game->AI->getDangerMan()->AddDangerElem(instId, radius, delay);
}

static inline void dangerEnd(tResourceID instId) { SSXApp->Game->AI->getDangerMan()->RemoveDangerElem(instId); }

static inline void enableDangerZone(tResourceID& instID, int level)
{
    SSXApp->Game->AI->getDangerMan()->AddDangerVolume(instID, level);
}

static inline void disableDangerZone(tResourceID& instID)
{
    SSXApp->Game->AI->getDangerMan()->RemoveDangerVolume(instID);
}

#endif /* WSCRIPT_WSCRIPTINTERFACE_H */
