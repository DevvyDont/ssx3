#include "pc_hook.h"
#include "common.h"
#include "vu0.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "wscript/wscriptman.h"
#include "world/instancerecord.h"
#include "object/instancenode.h"
#include "world/worldcache.h"
#include "wscript/wscriptmission.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "world/world.h"
#include "object/flagset.h"
#include "scripter/ssxscriptengine.h"
#include "main/ssxapp.h"
#include "luno/lunovar.h"
#include "main/game.h"
#include "ai/ai.h"
#include "ai/dangerman.h"
#include "ai/rider.h"
#include "ai/player.h"
#include "ai/missionrider.h"
#include "main/sectionman.h"
#include "object/movenode.h"
#include "main/gameviewman.h"
#include "wscript/wscriptprocess.h"
#include "ai/ridermetrix.h"
#include "object/animdeltanode.h"
#include "object/animcombonode.h"
#include "object/animteeternode.h"
#include "object/conveyornode.h"
#include "object/counternode.h"
#include "object/animobject.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "object/debouncenode.h"
#include "object/fencenode.h"
#include "object/rollermodifier.h"
#include "object/texflipmodifier.h"
#include "object/boostmodifier.h"
#include "object/splinemodifier.h"
#include "object/multisplinemodifier.h"
#include "object/floatrailnode.h"
#include "object/springrailnode.h"
#include "object/floatingnode.h"
#include "object/effectmodifier.h"
#include "object/spring.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "camera/camera.h"
#include "main/gamemode.h"
#include "object/modifierblock.h"
#include "object/multiparticle.h"
#include "replay/replay.h"
#include "visualfx/avalanche.h"
#include "scripter/nislistid.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "main/crowdman3d.h"
#include "render/lightman.h"
#include "sound/audiointerface.h"
#include "wscript/wscriptfunc.h"
#include "wscript/wscriptfuncdata.h"
#include "wscript/wscriptinterface.h"
#include "ealib/mem.h"
#include "object/flexbridgenode.h"
#include "object/particlenode.h"
#include "object/deadnode.h"
#include "object/flagnode.h"
#include "object/hidenode.h"
#include "object/meshanimnode.h"
#include "object/objectnode.h"
#include "object/restorenode.h"
#include "fe/messagecenter.h"
#include "main/crowdman2d.h"

// The script functions' command and type arguments (names ours, from what each function does with the value; the On
// Tour parameter blocks (tExpireData, tRailData, ...) type them int). Evidence: [U] the function each is used in.
// tMakeDeadData::Type (makeDead): a cDeadNode, the node deleted and m_iFlags reset from the copy in their upper half,
// or a cRestoreNode.
enum eMakeDeadType { kMakeDead_Dead = 0, kMakeDead_ResetFlags = 1, kMakeDead_Restore = 3 };

// tExpireData::Type (ExpireFunc): the node's expire(runscript) argument ([O] cInstanceNode::expire(const bool
// runscript)).
enum eExpireType { kExpire_Silent = 0, kExpire_RunScript = 1 };

// tNISData::Cmd (NISFunc): queue the NIS of a script hash or of a script category on list 0, or play list 0.
enum eNISCmd { kNISCmd_QueueScript = 0, kNISCmd_QueueCategory = 1, kNISCmd_Play = 2 };

// tRemoveModifierData::Type (RemoveModifierFunc): tModifierBlock::fadeEffectModifier or remHaloModifier.
enum eRemoveModifierType { kRemoveModifier_Effect = 0, kRemoveModifier_Halo = 1 };

// tCrowd3dData::Cmd (Crowd3dFunc): cCrowdMan3d::addMember joins the instance's crowd, removeMember leaves it.
enum eCrowd3dCmd { kCrowd3dCmd_Join = 0, kCrowd3dCmd_Leave = 1 };

// Stores an argument in the field it names: an int where the field's type is float is converted (On Tour's
// cLunoVar::getData; as that member retail's loop comes out differently).
static inline void setArgField(int* field, const luno_cLunoCArg* scriptArg, eLunoVarType type)
{
    if (scriptArg->Arg.Type != type && type == eLunoVar_Float)
        *(float*)field = (float)scriptArg->Arg.Data.Int;
    else
        *field = scriptArg->Arg.Data.Int;
}

// The script functions (On Tour's names, parameter blocks and shape; docs/classes/wscriptfunc.md). Each reads its
// arguments over the block's defaults; an instance id of -1 names the instance the running script is about.

// The start of a script function: block, its parameters' block, is filled from the static block init and then from the
// arguments, each of which names the field it sets.
#define READ_SCRIPT_ARGS(Type)                                                                                         \
    Type block;                                                                                                        \
    Type* data = &block;                                                                                               \
    FILL_SCRIPT_ARGS()
#define FILL_SCRIPT_ARGS()                                                                                             \
    MEM_copy(data, &init, sizeof(init));                                                                               \
    int* fields = (int*)data;                                                                                          \
    const luno_cLunoCArg* dp = params;                                                                                 \
    for (int i = 0; i < numArgs; i++, dp++)                                                                            \
        setArgField(&fields[dp->Index], dp, types[dp->Index])

//100%
INCLUDE_ASM("wscript/wscriptfunc", checkActiveNode);
#ifdef SKIP_ASM
// What becomes of an object's node before a script gives the object one of another type. 1: it stays (a fence, a dead
// or fading object; one of the same type starts again); -1: a new node, made here, takes it over; 0: it is deleted,
// and the caller makes the new one.
extern "C" int checkActiveNode(void* node, int type, void* buf) {
    cInstanceNode* n = (cInstanceNode*)node;
    if (n->isType(ATYPE_FENCE) || n->isType(ATYPE_DEAD) || n->isType(ATYPE_DEADFADE))
        return 1;
    if (n->isType(type)) {
        n->makeActive();
        return 1;
    }
    tInstanceRecord* inst = n->Instance;
    switch (type) {
    case ATYPE_PARTICLE:
        inst->m_pActiveNode = 0;
        new ("cParticleNode", 0x20000000, 0) cParticleNode(1, inst, (tParticleData*)buf, n);
        return -1;
    case ATYPE_MESHANIM:
        inst->m_pActiveNode = 0;
        new ("cMeshAnim", 0x20000000, 0) cMeshAnimNode(1, inst, (tMakeMeshAnimData*)buf,
                cWScriptMan_TheWScriptMan->CollideInfo, n);
        return -1;
    case ATYPE_DEBOUNCE:
        inst->m_pActiveNode = 0;
        new ("cDebounce", 0x20000000, 0) cDebounceNode(1, inst, (tMakeDebounceData*)buf, n);
        return -1;
    case ATYPE_DEADFADE:
        inst->m_pActiveNode = 0;
        new ("cDeadFade", 0x20000000, 0) cDeadFadeNode(1, inst, (tMakeDeadFadeData*)buf, n);
        return -1;
    }
    delete n;
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeAnimDeltaFunc);
#ifdef SKIP_ASM
// Animates an instance with a new AnimDelta node, unless its current node is busy.
extern "C" luno_cLunoVar MakeAnimDeltaFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeAnimDeltaData init(tResourceID::Invalid(), 1, 0, -1.0f, -1.0f, 30.0f, 0.0f, -1.0f, 0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeAnimDeltaData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_ANIMDELTA, data))
        return luno::gLunoNil;
    new ("AnimDelta", 0x20000000, 0) cAnimDeltaNode(1, inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeAnimComboFunc);
#ifdef SKIP_ASM
// Plays a two-stage animation on an instance with a new AnimCombo node, unless its current node is busy.
extern "C" luno_cLunoVar MakeAnimComboFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeAnimComboData init(tResourceID::Invalid(), 1, 0, -1.0f, 30.0f, 30.0f, 0.0f, -1.0f, 0, 0, 31.0f, -1.0f,
            30.0f, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeAnimComboData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_ANIMCOMBO, data))
        return luno::gLunoNil;
    new ("AnimCombo", 0x20000000, 0) cAnimComboNode(1, inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeAnimTeeterFunc);
#ifdef SKIP_ASM
// Makes an instance teeter (a new AnimTeeter node), unless its current node is busy.
extern "C" luno_cLunoVar MakeAnimTeeterFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeAnimTeeterData init(tResourceID::Invalid(), 0.6f, 0.0f, 60.0f, 0.02f, -10.0f, 0.6f, 0, -1.0f, -1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeAnimTeeterData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_ANIMTEETER, data))
        return luno::gLunoNil;
    new ("AnimTeeter", 0x20000000, 0) cAnimTeeterNode(1, inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeConveyorFunc);
#ifdef SKIP_ASM
// Turns an instance into a conveyor (a new Conveyor node), unless its current node is busy.
extern "C" luno_cLunoVar MakeConveyorFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeConveyorData init(tResourceID::Invalid(), 100.0f, 0.0f, 0.0f, 0, 0, 0, 0, 0, 0, 0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeConveyorData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_CONVEYOR, data))
        return luno::gLunoNil;
    new ("Conveyor", 0x20000000, 0) cConveyorNode(1, inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeCounterFunc);
#ifdef SKIP_ASM
// Gives an instance a hit counter (a new Counter node), unless its current node is busy.
extern "C" luno_cLunoVar MakeCounterFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeCounterData init(tResourceID::Invalid(), 3);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeCounterData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_COUNTER, data))
        return luno::gLunoNil;
    new ("Counter", 0x20000000, 0) cCounterNode(1, inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeFloatingFunc);
#ifdef SKIP_ASM
// Makes an instance float on springs (a new Floating node), unless its current node is busy.
extern "C" luno_cLunoVar MakeFloatingFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeFloatingData init(tResourceID::Invalid(), 10.0f, 10.0f, 40.0f, 10.0f, 0.2f, 10.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeFloatingData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_FLOATING, data))
        return luno::gLunoNil;
    new ("Floating", 0x20000000, 0) cFloatingNode(1, inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeAnimObjectFunc);
#ifdef SKIP_ASM
// Animates an instance as an animated object (a new AnimObject node), unless its current node is busy.
extern "C" luno_cLunoVar MakeAnimObjectFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeAnimObjectData init(tResourceID::Invalid(), 1, 0, -1.0f, -1.0f, 30.0f, 0.0f, -1.0f, 0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeAnimObjectData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_ANIMOBJECT, data))
        return luno::gLunoNil;
    new ("AnimObject", 0x20000000, 0)
        cAnimObjectNode(1, ATYPE_ANIMOBJECT, inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeBoostFunc);
#ifdef SKIP_ASM
// Turns an instance into a boost object (a new Boost node), unless its current node is busy.
extern "C" luno_cLunoVar MakeBoostFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeBoostData init(tResourceID::Invalid(), 0, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeBoostData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_BOOST, data))
        return luno::gLunoNil;
    new ("Boost", 0x20000000, 0) cBoostNode(1, ATYPE_BOOST, inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeObjectFunc);
#ifdef SKIP_ASM
// Gives an instance a plain object node (a new Object node), unless its current node is busy.
extern "C" luno_cLunoVar MakeObjectFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeObjectData init(tResourceID::Invalid(), 0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeObjectData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_OBJECT, data))
        return luno::gLunoNil;
    new ("Object", 0x20000000, 0) cObjectNode(1, inst, data->Solid, data->ForceVisible != 0);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", makeDead);
#ifdef SKIP_ASM
// Makes an object dead, brings it back, or deletes its node and gives it its first flags again (their copy is in the
// upper half). A dead object stays as it is.
extern "C" void makeDead(tInstanceRecord* inst, const tMakeDeadData* data) {
    switch (data->Type) {
    case kMakeDead_ResetFlags: {
        cInstanceNode* node = inst->m_pActiveNode;
        if (node) {
            if (node->ObjNodeType == ATYPE_DEAD)
                break;
            delete node;
        }
        int maskedFlags = inst->m_iFlags & 0xFFFF0300;
        inst->m_iFlags = maskedFlags | (maskedFlags >> 16) | 2;
        break;
    }
    case kMakeDead_Dead: {
        cInstanceNode* node = inst->m_pActiveNode;
        if (node) {
            if (node->ObjNodeType == ATYPE_DEAD)
                break;
            delete node;
        }
        new ("DeadNode", 0x20000000, 0) cDeadNode(inst);
        break;
    }
    case kMakeDead_Restore: {
        cInstanceNode* node = inst->m_pActiveNode;
        if (node) {
            short ty = node->ObjNodeType;
            if (ty == ATYPE_DEAD || ty == ATYPE_RESTORE)
                break;
            delete node;
        }
        new ("RestoreNode", 0x20000000, 0) cRestoreNode(inst);
        break;
    }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("wscript/wscriptfunc", MakeDeadFunc);
#ifdef SKIP_ASM
// Makes an instance dead or restores it, unless its current node is busy.
extern "C" luno_cLunoVar MakeDeadFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeDeadData init(tResourceID::Invalid(), 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeDeadData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (!activeNode || !checkActiveNode(activeNode, ATYPE_DEAD, data))
        makeDead(inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeDeadFadeFunc);
#ifdef SKIP_ASM
// Makes an instance fade out and die (a new "DeadFade" node), unless it is already busy.
extern "C" luno_cLunoVar MakeDeadFadeFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeDeadFadeData init(tResourceID::Invalid(), 0, 2.0f, 25.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeDeadFadeData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_DEADFADE, data))
        return luno::gLunoNil;
    new ("DeadFade", 0x20000000, 0) cDeadFadeNode(1, inst, data, 0);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeDebounceFunc);
#ifdef SKIP_ASM
// Turns an instance into a debounce node.
extern "C" luno_cLunoVar MakeDebounceFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeDebounceData init(tResourceID::Invalid(), 1.0f, 1, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeDebounceData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_DEBOUNCE, data))
        return luno::gLunoNil;
    new ("Debounce", 0x20000000, 0) cDebounceNode(1, inst, data, 0);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeFlagFunc);
#ifdef SKIP_ASM
// Makes an instance wave like a flag (a new Flag node), unless its current node is busy.
extern "C" luno_cLunoVar MakeFlagFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeFlagData init(tResourceID::Invalid(), 1, 0, 0, 1.0f, 25.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
            1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeFlagData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_FLAG, data))
        return luno::gLunoNil;
    new ("Flag", 0x20000000, 0) cFlagNode(1, inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeFenceFunc);
#ifdef SKIP_ASM
// Settles an instance's current node as a fence request; builds no node.
extern "C" luno_cLunoVar MakeFenceFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeFenceData init(tResourceID::Invalid(), 0, 0.5f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeFenceData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* node = inst->m_pActiveNode;
    if (node && checkActiveNode(node, ATYPE_FENCE, data))
        return luno::gLunoNil;
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeFlexBridgeFunc);
#ifdef SKIP_ASM
// Turns an instance into a flexing bridge (a new "FlexBridge" node), unless it is already busy.
extern "C" luno_cLunoVar MakeFlexBridgeFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeFlexBridgeData init(500.0f, 1.0f, 2400.0f, 0.1f, 0.1f, 10.0f, 0.0f, 16, tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeFlexBridgeData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_FLEXBRIDGE, data))
        return luno::gLunoNil;
    new ("FlexBridge", 0x20000000, 0) cFlexBridgeNode(1, inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeMeshAnimFunc);
#ifdef SKIP_ASM
// Turns an instance into an animated-mesh node.
extern "C" luno_cLunoVar MakeMeshAnimFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeMeshAnimData init(tResourceID::Invalid(), 0, 0.1f, 1.0f, 2.0f, 600.0f, 600.0f, 300.0f, 0.0f, 0.0f,
            0.0f, 360.0f, -1.0f, tResourceID::Invalid(), -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeMeshAnimData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_MESHANIM, data))
        return luno::gLunoNil;
    new ("MeshAnim", 0x20000000, 0) cMeshAnimNode(1, inst, data, cWScriptMan_TheWScriptMan->CollideInfo, 0);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddRollerFunc);
#ifdef SKIP_ASM
// Adds a roller modifier to a moving world instance, with the script's current collision.
extern "C" luno_cLunoVar AddRollerFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddRollerData init(tResourceID::Invalid(), 1.0f, 0.7f, 0.5f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddRollerData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
    if (activeNode) {
        if (activeNode->isMoveNode())
            activeNode->addRoller(data, cWScriptMan_TheWScriptMan->IntersectInfo,
                                  cWScriptMan_TheWScriptMan->CollideInfo);
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeParticleFunc);
#ifdef SKIP_ASM
// The start values and argument types of a particle effect (tParticleData), which five functions take.
#define PARTICLE_DEFAULTS                                                                                              \
    1, 0, -1.0f, 1.0f, 4.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,       \
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,        \
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 16, 0, 0.0f, 1, 20.0f
#define PARTICLE_TYPES                                                                                                 \
    eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,        \
    eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,                    \
    eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,                    \
    eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,                    \
    eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,                    \
    eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,                    \
    eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,                    \
    eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int,      \
    eLunoVar_Int, eLunoVar_Float, eLunoVar_Int, eLunoVar_Float

// Attaches a particle effect to an instance (a new Particle node), unless its current node is busy.
extern "C" luno_cLunoVar MakeParticleFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeParticleData init(PARTICLE_DEFAULTS, tResourceID::Invalid());
    static eLunoVarType types[] = {PARTICLE_TYPES, eLunoVar_Int};
    tMakeParticleData* data = new ("MakeParticleData", 0x20000000, 0) tMakeParticleData;
    FILL_SCRIPT_ARGS();
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0) {
        delete data;
        return luno::gLunoNil;
    }
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode) {
        int checkResult = checkActiveNode(activeNode, ATYPE_PARTICLE, data);
        if (checkResult != 0) {
            if (checkResult > 0)
                delete data;
            return luno::gLunoNil;
        }
    }
    if (data->LifeR > data->Life)
        data->LifeR = data->Life;
    new ("ParticleNode", 0x20000000, 0) cParticleNode(1, inst, data, 0);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddRiderPositionFunc);
#ifdef SKIP_ASM
// Adds a position modifier that puts a moving world instance at a rider, with an offset.
extern "C" luno_cLunoVar AddRiderPositionFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddRiderPositionData init(tResourceID::Invalid(), -1, 0.0f, 0.0f, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddRiderPositionData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* node = static_cast<cMoveNode*>(inst->m_pActiveNode);
    if (node && node->isMoveNode()) {
        if (data->Being != kWScriptBeing_None) {
            t4Vector pos = *getBeing(data->Being)->getPosition();
            Vec4AddInPlaceNoReorder(pos, *getBeing(data->Being)->getTransform()
                    * t4Vector(data->OffsetX, data->OffsetY, data->OffsetZ, 0.0f));
            node->addPosition(pos);
        }
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddParentFunc);
#ifdef SKIP_ASM
// Hangs a moving world instance on another one (a parent modifier).
extern "C" luno_cLunoVar AddParentFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddParentData init(0xFFFFFFFF, 0xFFFFFFFF, 0, 0.0f, 0.0f, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddParentData);

    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (data->ParentId != tResourceID::Invalid()) {
        cInstanceNode* parent = getInstanceNode(data->ParentId);
        if (parent && !parent->isType(ATYPE_DEAD)) {
            cInstanceNode* node = inst->m_pActiveNode;
            if (node && node->isMoveNode()) {
                tInstanceRecord* parentInst = parent->Instance;
                t4Vector offset(data->OffsetX, data->OffsetY, data->OffsetZ, 0.0f);
                ((cMoveNode*)node)->addParent(parentInst, data->Mesh, offset);
            }
        }
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddChildFunc);
#ifdef SKIP_ASM
// Makes an instance the parent of a moving child instance (a parent modifier on the child).
extern "C" luno_cLunoVar AddChildFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddChildData init(tResourceID::Invalid(), tResourceID::Invalid(), 0, 0.0f, 0.0f, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddChildData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (data->ChildId != tResourceID::Invalid()) {
        cInstanceNode* parent = inst->m_pActiveNode;
        if (parent && !parent->isType(ATYPE_DEAD)) {
            cMoveNode* child = (cMoveNode*)getInstanceNode(data->ChildId);
            if (child && child->isMoveNode()) {
                tInstanceRecord* parentInst = parent->Instance;
                t4Vector offset(data->OffsetX, data->OffsetY, data->OffsetZ, 0.0f);
                child->addParent(parentInst, data->Mesh, offset);
            }
        }
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddSplineFunc);
#ifdef SKIP_ASM
// Puts a moving world instance on a spline path (a single-spline description).
extern "C" luno_cLunoVar AddSplineFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddSplineData init(tResourceID::Invalid(), tResourceID::Invalid(), 1, 3, 20.0f, 0.0f, 0.0f, 0.0f, 1, 0.0f,
            0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Float,
                                   eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddSplineData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (data->SplineId != tResourceID::Invalid()) {
        cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
        if (activeNode) {
            if (activeNode->isMoveNode())
                activeNode->addSpline1(data);
        }
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddMultiSplineFunc);
#ifdef SKIP_ASM
// Puts a moving world instance on a multi-spline path.
extern "C" luno_cLunoVar AddMultiSplineFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddMultiSplineData init(tResourceID::Invalid(), tResourceID::Invalid(), 3, 20.0f, 0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 1, 2);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tAddMultiSplineData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (data->SplineId != tResourceID::Invalid()) {
        cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
        if (activeNode) {
            if (activeNode->isMoveNode())
                activeNode->addSpline(*data);
        }
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddUVScrollFunc);
#ifdef SKIP_ASM
// Adds a UV-scroll modifier to a moving world instance.
extern "C" luno_cLunoVar AddUVScrollFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddUVScrollData init(tResourceID::Invalid(), 5, 0.0f, 0.0f, 0.0166667f, 0.0166667f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddUVScrollData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
    if (activeNode) {
        if (activeNode->isMoveNode())
            activeNode->addUVScroll(*data);
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddTexFlipFunc);
#ifdef SKIP_ASM
// Adds a texture-flip modifier to a moving world instance.
extern "C" luno_cLunoVar AddTexFlipFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddTexFlipData init(tResourceID::Invalid(), 0, 0, 0, 2.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddTexFlipData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
    if (activeNode) {
        if (activeNode->isMoveNode())
            activeNode->addTexFlip(data);
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddBoostFunc);
#ifdef SKIP_ASM
// Adds a boost modifier to a moving world instance.
extern "C" luno_cLunoVar AddBoostFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddBoostData init(tResourceID::Invalid(), 1, 0.0f, 0.1f, 20.0f, 0.0f, 0.0f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddBoostData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
    if (activeNode) {
        if (activeNode->isMoveNode())
            activeNode->addBoost(data);
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddParticleFunc);
#ifdef SKIP_ASM
// Adds a particle emitter to an instance near the viewer.
extern "C" luno_cLunoVar AddParticleFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddParticleData init(PARTICLE_DEFAULTS, tResourceID::Invalid());
    static eLunoVarType types[] = {PARTICLE_TYPES, eLunoVar_Int};
    tAddParticleData* data = new ("AddParticleData", 0x20000000, 0) tAddParticleData;
    FILL_SCRIPT_ARGS();
    if (data->LifeR > data->Life)
        data->LifeR = data->Life;
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
    if (activeNode) {
        if (activeNode->isMoveNode()) {
            t4Vector pos = activeNode->getRootTransform()->row[3];
            if (isNearRider(pos)) {
                activeNode->addParticle(data);
                return luno::gLunoNil;
            }
        }
    } else {
        t4Vector pos = *(t4Vector*)inst->m_fmTransform.m[3];
        if (isNearRider(pos)) {
            new ("ParticleNode", 0x20000000, 0) cParticleNode(1, inst, data, 0);
            return luno::gLunoNil;
        }
    }
    delete data;
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddDynamicParticleFunc);
#ifdef SKIP_ASM
// Adds a dynamic (moving) particle emitter to a moving world instance.
extern "C" luno_cLunoVar AddDynamicParticleFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddDynamicParticleData init(PARTICLE_DEFAULTS, tResourceID::Invalid(), 0, 0.0f, 0.0f, 0.0f);
    static eLunoVarType types[] = {PARTICLE_TYPES, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float};
    tAddDynamicParticleData* data = new ("AddDynamicParticleData", 0x20000000, 0) tAddDynamicParticleData;
    FILL_SCRIPT_ARGS();
    if (data->LifeR > data->Life)
        data->LifeR = data->Life;
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
    if (activeNode && activeNode->isMoveNode()) {
        float one = 1.0f;
        t4Vector offset(data->OffsetX, data->OffsetY, data->OffsetZ, one);
        activeNode->addDynamicParticle(data, data->Mesh, &offset);
        return luno::gLunoNil;
    }
    delete data;
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddRailFunc);
#ifdef SKIP_ASM
// Adds a rail to a moving world instance.
extern "C" luno_cLunoVar AddRailFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddRailData init(tResourceID::Invalid(), tResourceID::Invalid(), -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tAddRailData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (data->SplineId != tResourceID::Invalid()) {
        cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
        if (activeNode) {
            if (activeNode->isMoveNode())
                activeNode->addRail(data);
        }
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeFloatRailFunc);
#ifdef SKIP_ASM
// Hangs an instance on up to eight others as a floating rail (a new FloatRail node), unless its current node is busy.
extern "C" luno_cLunoVar MakeFloatRailFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeFloatRailData init(tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(),
            tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(),
            tResourceID::Invalid(), tResourceID::Invalid(), -1, -1, -1, -1, -1, -1, -1, -1, 1, 0.5f, 0.5f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeFloatRailData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_FLOATRAIL, data))
        return luno::gLunoNil;
    new ("FloatRail", 0x20000000, 0) cFloatRailNode(inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeSpringRailFunc);
#ifdef SKIP_ASM
// Hangs an instance on up to eight others as a springy rail (a new SpringRail node), unless its current node is busy.
extern "C" luno_cLunoVar MakeSpringRailFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMakeSpringRailData init(tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(),
            tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(),
            tResourceID::Invalid(), tResourceID::Invalid(), -1, -1, -1, -1, -1, -1, -1, -1, 1, 0.5f, 0.5f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeSpringRailData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_SPRINGRAIL, data))
        return luno::gLunoNil;
    data->TorqueScale *= 0.001f;
    new ("SpringRail", 0x20000000, 0) cSpringRailNode(inst, data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AIEventFunc);
#ifdef SKIP_ASM
// Flags a world event on a rider.
extern "C" luno_cLunoVar AIEventFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAIEventData init(-1, 0, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAIEventData);
    if (data->Being == kWScriptBeing_None)
        data->Being = cWScriptMan_TheWScriptMan->Being;
    aiEvent(data->EventId, data->Being, data->Arg);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", SignalFunc);
#ifdef SKIP_ASM
// Sends a signal to an instance's active node.
extern "C" luno_cLunoVar SignalFunc(int numArgs, luno_cLunoCArg* params)
{
    static tSignalData init(tResourceID::Invalid(), -1, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tSignalData);
    tInstanceRecord *inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode)
        activeNode->signal(data->Signal, data->Arg);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", HideInstanceFunc);
#ifdef SKIP_ASM
// Hides an instance by giving it a new Hide node.
extern "C" luno_cLunoVar HideInstanceFunc(int numArgs, luno_cLunoCArg* params)
{
    static tHideInstanceData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tHideInstanceData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno::gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode) {
        if (activeNode->isType(ATYPE_HIDE) || activeNode->isType(ATYPE_DEAD))
            return luno::gLunoNil;
        delete activeNode;
    }
    new ("Hide", 0x20000000, 0) cHideNode(inst);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", ShowInstanceFunc);
#ifdef SKIP_ASM
// Shows a hidden world instance again by deleting its Hide node.
extern "C" luno_cLunoVar ShowInstanceFunc(int numArgs, luno_cLunoCArg* params)
{
    static tShowInstanceData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tShowInstanceData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        cInstanceNode* activeNode = inst->m_pActiveNode;
        if (activeNode && activeNode->isType(ATYPE_HIDE))
            delete activeNode;
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", PlayAudioFunc);
#ifdef SKIP_ASM
// Plays a world sound at an instance.
extern "C" luno_cLunoVar PlayAudioFunc(int numArgs, luno_cLunoCArg* params)
{
    static tPlayAudioData init(tResourceID::Invalid(), 0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Index};
    READ_SCRIPT_ARGS(tPlayAudioData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        worldSound(inst, data->SoundId);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AttachAudioFunc);
#ifdef SKIP_ASM
// Attaches a looping sound to an instance.
extern "C" luno_cLunoVar AttachAudioFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAttachAudioData init(tResourceID::Invalid(), 0xFFFFFFFF, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Index, eLunoVar_Int};
    READ_SCRIPT_ARGS(tAttachAudioData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        attachSound(inst, data->SoundId, data->Mesh);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", DetachAudioFunc);
#ifdef SKIP_ASM
// Detaches a sound from an instance.
extern "C" luno_cLunoVar DetachAudioFunc(int numArgs, luno_cLunoCArg* params)
{
    static tDetachAudioData init(tResourceID::Invalid(), 0xFFFFFFFF, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Index, eLunoVar_Int};
    READ_SCRIPT_ARGS(tDetachAudioData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        detachSound(inst, data->SoundId, data->Mesh);
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", ExpireFunc);
#ifdef SKIP_ASM
// Expires an instance's active node.
extern "C" luno_cLunoVar ExpireFunc(int numArgs, luno_cLunoCArg* params)
{
    static tExpireData init(tResourceID::Invalid(), 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tExpireData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode) {
        int expireType = data->Type;
        if (expireType == kExpire_Silent)
            activeNode->expire(kExpire_Silent);
        else if (expireType == kExpire_RunScript)
            activeNode->expire(kExpire_RunScript);
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", LoseFocusFunc);
#ifdef SKIP_ASM
// Tells an instance's active node that it lost focus.
extern "C" luno_cLunoVar LoseFocusFunc(int numArgs, luno_cLunoCArg* params)
{
    static tLoseFocusData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tLoseFocusData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode)
        activeNode->loseFocus();
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", TransportFunc);
#ifdef SKIP_ASM
// Transports the script's rider to an instance.
extern "C" luno_cLunoVar TransportFunc(int numArgs, luno_cLunoCArg* params)
{
    static tTransportData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tTransportData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    int k = cWScriptMan_TheWScriptMan->Being;
    if (k >= 0 && inst) {
        cInstanceNode* activeNode = inst->m_pActiveNode;
        const t4Matrix *rootTransform = (const t4Matrix*)&inst->m_fmTransform;
        if (activeNode)
            rootTransform = activeNode->getRootTransform();
        cAI *ai = SSXApp->Game->AI;
        ai->Riders[k]->transport(*rootTransform);
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", SetupMissionRiderFunc);
#ifdef SKIP_ASM
// Sets the script's rider up for a mission at an instance.
extern "C" luno_cLunoVar SetupMissionRiderFunc(int numArgs, luno_cLunoCArg* params)
{
    static tSetupMissionRiderData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tSetupMissionRiderData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    int k = cWScriptMan_TheWScriptMan->Being;
    if (k >= 0 && inst) {
        cInstanceNode* activeNode = inst->m_pActiveNode;
        const t4Matrix *rootTransform = (const t4Matrix*)&inst->m_fmTransform;
        if (activeNode)
            rootTransform = activeNode->getRootTransform();
        cAI *ai = SSXApp->Game->AI;
        ai->Riders[k]->initForMission(*rootTransform);
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RailFunc);
#ifdef SKIP_ASM
// Switches a rail (spline) on or off.
extern "C" luno_cLunoVar RailFunc(int numArgs, luno_cLunoCArg* params)
{
    static tRailData init(tResourceID::Invalid(), 1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tRailData);
    if (data->SplineId != tResourceID::Invalid())
        setRail(data->SplineId, data->Cmd);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", NISFunc);
#ifdef SKIP_ASM
// Queues or plays an in-game cinematic (NIS) through the script engine.
extern "C" luno_cLunoVar NISFunc(int numArgs, luno_cLunoCArg* params)
{
    static tNISData init(0xFFFFFFFF, 0);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Int};
    READ_SCRIPT_ARGS(tNISData);
    unsigned id = data->ScriptId;
    switch (data->Cmd) {
    case kNISCmd_QueueScript:
        ScriptEngine->AddToNISListByScriptHashID(keNISList_Main, id, 3, -1, -1, -1);
        ScriptEngine->ReadyNISList(keNISList_Main);
        break;
    case kNISCmd_QueueCategory:
        ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, (eSSXScriptCategory)id, 3, 0, -1, -1, -1);
        ScriptEngine->ReadyNISList(keNISList_Main);
        break;
    case kNISCmd_Play:
        ScriptEngine->PlayNISList(keNISList_Main, true, false);
        break;
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CollectPoolFunc);
#ifdef SKIP_ASM
// Sets up a collection pool.
extern "C" luno_cLunoVar CollectPoolFunc(int numArgs, luno_cLunoCArg* params)
{
    static tCollectPoolData init(0xFFFFFFFFu, 1);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Int};
    READ_SCRIPT_ARGS(tCollectPoolData);
    if (data->PoolId != kWScriptId_None)
        collectPool(data->PoolId, data->PoolSize);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CollectInstFunc);
#ifdef SKIP_ASM
// Registers up to 20 instances with a collection pool.
extern "C" luno_cLunoVar CollectInstFunc(int numArgs, luno_cLunoCArg* params)
{
    static tCollectInstData init(0xFFFFFFFF, tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(),
            tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(),
            tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(),
            tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(),
            tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid(),
            tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tCollectInstData);
    if (data->PoolId != kWScriptId_None)
        cWScriptMan_TheWScriptMan->collectInst(data->PoolId, &data->InstId1, 20);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CollectFunc);
#ifdef SKIP_ASM
// Makes the script's rider collect an item; returns whether it did.
extern "C" luno_cLunoVar CollectFunc(int numArgs, luno_cLunoCArg* params) {
    int being = cWScriptMan_TheWScriptMan->Being;
    if (riderIsHuman(being)) {
        static tCollectData init(-1, 0xFFFFFFFF);
        static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Int};
        READ_SCRIPT_ARGS(tCollectData);
        if (data->PoolId != kWScriptId_None) {
            if (data->InstId == tResourceID::Invalid())
                data->InstId = tResourceID(getCurrentInst()->m_RID);
            collect(being, data->PoolId, data->InstId);
            return 1;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MissionFunc);
#ifdef SKIP_ASM
// Runs a mission command and returns its result.
extern "C" luno_cLunoVar MissionFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMissionData init(-1, -1);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMissionData);
    if (data->MissionId != kWScriptId_None)
        return mission(data->MissionId, data->Cmd);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MovieFunc);
#ifdef SKIP_ASM
// Looks up an instance and does nothing else (a stubbed movie command).
extern "C" luno_cLunoVar MovieFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMovieData init(tResourceID::Invalid(), 1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMovieData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    movie(inst, data->Cmd);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CollectCountFunc);
#ifdef SKIP_ASM
// Returns how many items of a collection pool are collected.
extern "C" luno_cLunoVar CollectCountFunc(int numArgs, luno_cLunoCArg* params)
{
    static tCollectCountData init(-1);
    static eLunoVarType types[] = {eLunoVar_Index};
    READ_SCRIPT_ARGS(tCollectCountData);
    if (data->PoolId != kWScriptId_None)
        return collectCount(data->PoolId);
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AnimFrameFunc);
#ifdef SKIP_ASM
// Returns an instance's current animation frame as a float.
extern "C" luno_cLunoVar AnimFrameFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAnimFrameData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tAnimFrameData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        return animFrame(inst);
    return -1.0f;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AnimDirFunc);
#ifdef SKIP_ASM
// Returns an instance's animation direction as an int.
extern "C" luno_cLunoVar AnimDirFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAnimDirData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tAnimDirData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        return animDir(inst);
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", FrameUpdateEventFunc);
#ifdef SKIP_ASM
// Asks an instance's active node whether its animation has passed a frame (frameUpdateEvent).
extern "C" luno_cLunoVar FrameUpdateEventFunc(int numArgs, luno_cLunoCArg* params)
{
    static tFrameUpdateEventData init(tResourceID::Invalid(), -1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tFrameUpdateEventData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        return frameUpdateEvent(inst, data->Frame);
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", GotoTaskFunc);
#ifdef SKIP_ASM
// Makes the script's process jump to a task.
extern "C" luno_cLunoVar GotoTaskFunc(int numArgs, luno_cLunoCArg* params)
{
    static tGotoTaskData init(-1);
    static eLunoVarType types[] = {eLunoVar_Index};
    READ_SCRIPT_ARGS(tGotoTaskData);
    cWScriptMan_TheWScriptMan->gotoTask(data->TaskId);
    return luno_cLunoVar(0);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AdvanceToTaskFunc);
#ifdef SKIP_ASM
// Advances the script's process to a task.
extern "C" luno_cLunoVar AdvanceToTaskFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAdvanceToTaskData init(-1);
    static eLunoVarType types[] = {eLunoVar_Index};
    READ_SCRIPT_ARGS(tAdvanceToTaskData);
    cWScriptMan_TheWScriptMan->advanceToTask(data->TaskId);
    return luno_cLunoVar(0);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderInVolumeFunc);
#ifdef SKIP_ASM
// Whether the script's rider touches the instance.
extern "C" luno_cLunoVar RiderInVolumeFunc(int numArgs, luno_cLunoCArg* params)
{
    static tRiderInVolumeData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tRiderInVolumeData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst && riderInVolume(inst))
        return true;
    return false;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", SetGamePathFunc);
#ifdef SKIP_ASM
// Would set the game path; setGamePath is empty.
extern "C" luno_cLunoVar SetGamePathFunc(int numArgs, luno_cLunoCArg* params)
{
    static tSetGamePathData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tSetGamePathData);
    setGamePath(data->Path);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", SetGameModeFunc);
#ifdef SKIP_ASM
// These two are wscriptinterface.h's in EA's code; they stand here for their PC hooks.
static inline void setGameMode(int mode, int cmd)
{
    cSectionMan* sectionMan = SSXApp->Game->SectionMan;
    int sectionMode = 0;
    if ((unsigned int)mode < 8)
        sectionMode = SetGameModeFunc_sectionModeTable[mode];
    if (PC_HOOK_HANDLED(freeroam_game_mode, sectionMode)) // PC: a multi-rider free ride's gates (pc/net/freeride.cpp)
        return;
    if (cmd == 0) {
        if (sectionMode != kSMMode_Freeride)
            cWScriptMan_TheWScriptMan->failActiveLocalMission();
        sectionMan->eventbegin(sectionMode);
    }
}

// Switches the section manager to a game mode, failing the running mission first.
extern "C" luno_cLunoVar SetGameModeFunc(int numArgs, luno_cLunoCArg* params)
{
    static tSetGameModeData init(-1, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tSetGameModeData);
    if (riderIsHuman(cWScriptMan_TheWScriptMan->Being))
        setGameMode(data->Mode, data->Cmd);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", SectionFunc);
#ifdef SKIP_ASM
// EA's takes no being: it is here for the PC's hook.
static inline void sectionCommand(int being, int location, int cmd, int mode)
{
    int sectionMode = 0;
    cBENewRaceInterface* newRace = static_cast<cBENewRaceInterface*>(cBE::getBE()->getInterface(0));
    cSectionMan* sectionMan = SSXApp->Game->SectionMan;
    if ((unsigned int)mode < 8)
        sectionMode = SetGameModeFunc_sectionModeTable[mode];
    int locationID = newRace->getLocationIDFromScript(location);
    if (PC_HOOK_HANDLED(freeroam_section, being, cmd, locationID)) // PC: per-rider locations (pc/net/freeride.cpp)
        return;
    switch ((unsigned int)cmd) {
    case kSectionCmd_Load:
        sectionMan->load(locationID, (eSectionManMode)sectionMode);
        break;
    case kSectionCmd_Ignored:
        break;
    case kSectionCmd_Activate:
        sectionMan->activate(locationID, (eSectionManMode)sectionMode);
        break;
    case kSectionCmd_UserSelectDJ:
        SSXApp->Game->setState(kGFSM_UserSelect, 2, 0);
        cAudioInterface::bxAudio()->BeginScriptedDJLine();
        break;
    case kSectionCmd_UserSelect:
        SSXApp->Game->setState(kGFSM_UserSelect, 0, 0);
        break;
    case kSectionCmd_SkySwap:
        sectionMan->m_bTriggerSkySwap = 1;
        break;
    }
}

// Loads or activates a location's part of the mountain, or changes the game's state.
extern "C" luno_cLunoVar SectionFunc(int numArgs, luno_cLunoCArg* params)
{
    static tSectionData init(-1, -1, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tSectionData);
    int being = cWScriptMan_TheWScriptMan->Being;
    if (riderIsHuman(being))
        sectionCommand(being, data->Location, data->Cmd, data->Mode);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RemoveModifierFunc);
#ifdef SKIP_ASM
// Removes a modifier (effect fade or halo) from a moving world instance.
extern "C" luno_cLunoVar RemoveModifierFunc(int numArgs, luno_cLunoCArg* params)
{
    static tRemoveModifierData init(tResourceID::Invalid(), -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tRemoveModifierData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        cInstanceNode* activeNode = inst->m_pActiveNode;
        int mode = data->Type;
        if (activeNode) {
            if (activeNode->isMoveNode()) {
                cMoveNode *moveNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
                switch (mode) {
                case kRemoveModifier_Effect: {
                    tModifierBlock *modBlock = moveNode->ModifierBlock;
                    if (modBlock)
                        modBlock->fadeEffectModifier();
                    break;
                }
                case kRemoveModifier_Halo: {
                    tModifierBlock *modBlock = moveNode->ModifierBlock;
                    if (modBlock)
                        modBlock->remHaloModifier();
                    break;
                }
                }
            }
        }
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", IsGamePathFunc);
#ifdef SKIP_ASM
// Returns whether the game is on a given game path.
extern "C" luno_cLunoVar IsGamePathFunc(int numArgs, luno_cLunoCArg* params)
{
    static tIsGamePathData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    // the reading and the return as blocks (do ... while (0), as a macro has them): to the compiler these are loops,
    // which gives the saved registers another order
    tIsGamePathData* data;
    tIsGamePathData block;
    do {
        data = &block;
        MEM_copy(data, &init, sizeof(init));
        int* fields = (int*)data;
        const luno_cLunoCArg* dp = params;
        for (int i = 0; i < numArgs; i++, dp++)
            setArgField(&fields[dp->Index], dp, types[dp->Index]);
    } while (0);
    do {
        return isGamePath(data->Path);
    } while (0);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", IsGameModeFunc);
#ifdef SKIP_ASM
// Returns whether the game is in a given game mode.
extern "C" luno_cLunoVar IsGameModeFunc(int numArgs, luno_cLunoCArg* params)
{
    static tIsGameModeData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    // blocks as in IsGamePathFunc
    tIsGameModeData* data;
    tIsGameModeData block;
    do {
        data = &block;
        MEM_copy(data, &init, sizeof(init));
        int* fields = (int*)data;
        const luno_cLunoCArg* dp = params;
        for (int i = 0; i < numArgs; i++, dp++)
            setArgField(&fields[dp->Index], dp, types[dp->Index]);
    } while (0);
    do {
        return isGameMode(data->Mode);
    } while (0);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", IsGameEventFunc);
#ifdef SKIP_ASM
// Returns whether the game is running a given game event.
extern "C" luno_cLunoVar IsGameEventFunc(int numArgs, luno_cLunoCArg* params)
{
    static tIsGameEventData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    // blocks as in IsGamePathFunc
    tIsGameEventData* data;
    tIsGameEventData block;
    do {
        data = &block;
        MEM_copy(data, &init, sizeof(init));
        int* fields = (int*)data;
        const luno_cLunoCArg* dp = params;
        for (int i = 0; i < numArgs; i++, dp++)
            setArgField(&fields[dp->Index], dp, types[dp->Index]);
    } while (0);
    do {
        return isGameEvent(data->Event);
    } while (0);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", SetCurrentInstanceFunc);
#ifdef SKIP_ASM
// Makes an instance the script's current instance.
extern "C" luno_cLunoVar SetCurrentInstanceFunc(int numArgs, luno_cLunoCArg* params)
{
    static tSetCurrentInstanceData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tSetCurrentInstanceData);
    setInstId(data->InstId);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", ProcessFunc);
#ifdef SKIP_ASM
// Sends a command to a script process.
extern "C" luno_cLunoVar ProcessFunc(int numArgs, luno_cLunoCArg* params)
{
    static tProcessData init(-1, 0);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Int};
    READ_SCRIPT_ARGS(tProcessData);
    process(data->ProcessId, data->Cmd);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", EndMissionFunc);
#ifdef SKIP_ASM
// Ends a mission (mission command 0).
extern "C" luno_cLunoVar EndMissionFunc(int numArgs, luno_cLunoCArg* params)
{
    static tEndMissionData init(-1);
    static eLunoVarType types[] = {eLunoVar_Index};
    READ_SCRIPT_ARGS(tEndMissionData);
    mission(data->MissionId, kMissionCmd_Stop);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", EndProcessFunc);
#ifdef SKIP_ASM
// Stops a script process (process command 0).
extern "C" luno_cLunoVar EndProcessFunc(int numArgs, luno_cLunoCArg* params)
{
    static tEndProcessData init(-1);
    static eLunoVarType types[] = {eLunoVar_Index};
    READ_SCRIPT_ARGS(tEndProcessData);
    cWScriptMan_TheWScriptMan->doProcessCmd(data->ProcessId, 0);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", EndTaskFunc);
#ifdef SKIP_ASM
// Ends a script process's current task (process command 2).
extern "C" luno_cLunoVar EndTaskFunc(int numArgs, luno_cLunoCArg* params)
{
    static tEndTaskData init(-1);
    static eLunoVarType types[] = {eLunoVar_Index};
    READ_SCRIPT_ARGS(tEndTaskData);
    cWScriptMan_TheWScriptMan->doProcessCmd(data->ProcessId, 2);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderActionFunc);
#ifdef SKIP_ASM
// Answers a question about the script's rider (eScriptRiderQuery).
extern "C" luno_cLunoVar RiderActionFunc(int numArgs, luno_cLunoCArg* params)
{
    static tRiderActionData init(0);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tRiderActionData);
    return getRiderInt(cWScriptMan_TheWScriptMan->Being, data->Type);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", HasActiveObjectFunc);
#ifdef SKIP_ASM
// Returns whether an instance has an active node.
extern "C" luno_cLunoVar HasActiveObjectFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMovieData init(tResourceID::Invalid(), 1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMovieData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst && inst->m_pActiveNode)
        return luno_cLunoVar(1);
    return luno_cLunoVar(0);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderDistanceFunc);
#ifdef SKIP_ASM
// Returns how far the script's rider moves per frame.
extern "C" luno_cLunoVar RiderDistanceFunc(int numArgs, luno_cLunoCArg* params) {
    return getDistance();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderSpeedFunc);
#ifdef SKIP_ASM
// Returns the script's rider's speed.
extern "C" luno_cLunoVar RiderSpeedFunc(int numArgs, luno_cLunoCArg* params) {
    return getSpeed();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CurrentInstanceFunc);
#ifdef SKIP_ASM
// Returns the id of the script's current instance.
extern "C" luno_cLunoVar CurrentInstanceFunc(int numArgs, luno_cLunoCArg* params) {
    return getCurrentInstance();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CurrentTaskFunc);
#ifdef SKIP_ASM
// Returns the id of the running task of the current script process.
extern "C" luno_cLunoVar CurrentTaskFunc(int numArgs, luno_cLunoCArg* params) {
    return getCurrentTask();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CurrentRailFunc);
#ifdef SKIP_ASM
// Returns the rail the script's rider is grinding.
extern "C" luno_cLunoVar CurrentRailFunc(int numArgs, luno_cLunoCArg* params) {
    return getCurrentRail();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AIRandomFunc);
#ifdef SKIP_ASM
// Returns a random float between two bounds (AIrandf).
extern "C" luno_cLunoVar AIRandomFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAIRandomData init(0.0f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAIRandomData);
    return AIrandf(data->Lo, data->Hi);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CurrentTrickFunc);
#ifdef SKIP_ASM
// Returns a field of the current trick definition.
extern "C" luno_cLunoVar CurrentTrickFunc(int numArgs, luno_cLunoCArg* params)
{
    static tCurrentTrickData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tCurrentTrickData);
    return luno_cLunoVar(cWScriptMan_TheWScriptMan->getCurrentTrick(cWScriptMan_TheWScriptMan->Being, data->Cmd));
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderMetricFunc);
#ifdef SKIP_ASM
// The same as RiderActionFunc.
extern "C" luno_cLunoVar RiderMetricFunc(int numArgs, luno_cLunoCArg* params)
{
    static tRiderMetricData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tRiderMetricData);
    return getRiderInt(cWScriptMan_TheWScriptMan->Being, data->Cmd);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", Crowd3dFunc);
#ifdef SKIP_ASM
// Adds an instance to, or removes it from, its 3D crowd.
extern "C" luno_cLunoVar Crowd3dFunc(int numArgs, luno_cLunoCArg* params)
{
    static tCrowd3dData init(tResourceID::Invalid(), -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tCrowd3dData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        int crowdCmd = data->Cmd;
        int w = inst->m_RID;
        if (crowdCmd == kCrowd3dCmd_Join)
            TheCrowdMan3d->addMember(w);
        else if (crowdCmd == kCrowd3dCmd_Leave)
            TheCrowdMan3d->removeMember(w);
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", Crowd2dFunc);
#ifdef SKIP_ASM
// Runs a 2D-crowd command on an instance.
extern "C" luno_cLunoVar Crowd2dFunc(int numArgs, luno_cLunoCArg* params)
{
    static tCrowd2dData init(tResourceID::Invalid(), -1, 0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tCrowd2dData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        crowd2d(inst, data->Cmd, data->Mesh, data->Context);
    return luno::gLunoNil;
}
#endif

// Empty in the finished game.
extern "C" void setGamePath(int path) {
}

//100%
INCLUDE_ASM("wscript/wscriptfunc", isGamePath);
#ifdef SKIP_ASM
// Whether the script's game path i is the one being played.
extern "C" bool isGamePath(unsigned int i) {
    if (i < 4) {
        cBE::getBE()->getInterface(0);
        return isGamePath_map[i] == cBENewRaceInterface_newRace.cGamePath;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", isGameMode);
#ifdef SKIP_ASM
// Whether the script's game mode i is the one being played.
extern "C" bool isGameMode(unsigned int i) {
    if (i < 8) {
        cBE::getBE()->getInterface(0);
        return isGameMode_map[i] == cBENewRaceInterface_newRace.cGameMode;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", isGameEvent);
#ifdef SKIP_ASM
// Whether the script's event i is the one being played.
extern "C" bool isGameEvent(unsigned int i) {
    if (i < 15) {
        cBE::getBE()->getInterface(0);
        return isGameEvent_map[i] == cBENewRaceInterface_newRace.cGameEvent;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderIsHumanFunc);
#ifdef SKIP_ASM
// Returns whether the script's rider is human.
extern "C" luno_cLunoVar RiderIsHumanFunc(int numArgs, luno_cLunoCArg* params) {
    if (riderIsHuman(cWScriptMan_TheWScriptMan->Being))
        return 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderInTunnelFunc);
#ifdef SKIP_ASM
// Marks the script's rider as being in a tunnel.
extern "C" luno_cLunoVar RiderInTunnelFunc(int numArgs, luno_cLunoCArg* params) {
    riderInTunnel(cWScriptMan_TheWScriptMan->Being);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", UpdateDisplayPointsFunc);
#ifdef SKIP_ASM
// Shows the mission points display with a value and a goal.
extern "C" luno_cLunoVar UpdateDisplayPointsFunc(int numArgs, luno_cLunoCArg* params)
{
    static tUpdateDisplayPointsData init(0, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tUpdateDisplayPointsData);
    cWScriptMan_TheWScriptMan->updateMissionPoints(data->Points, data->Goal);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", UpdateDisplayCountFunc);
#ifdef SKIP_ASM
// Shows the mission count display with a count and a maximum.
extern "C" luno_cLunoVar UpdateDisplayCountFunc(int numArgs, luno_cLunoCArg* params)
{
    static tUpdateDisplayCountData init(0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tUpdateDisplayCountData);
    cWScriptMan_TheWScriptMan->updateMissionCount(data->Count, data->Max);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", UpdateDisplayTicksFunc);
#ifdef SKIP_ASM
// Shows the mission clock with a tick count and a direction.
extern "C" luno_cLunoVar UpdateDisplayTicksFunc(int numArgs, luno_cLunoCArg* params)
{
    static tUpdateDisplayTicksData init(0, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tUpdateDisplayTicksData);
    cWScriptMan_TheWScriptMan->updateMissionTicks(data->Ticks, data->Dir);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", UpdateDisplayHeightFunc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Shows the mission height display for the script's rider above an instance.
extern "C" luno_cLunoVar UpdateDisplayHeightFunc(int numArgs, luno_cLunoCArg* params)
{
    static tUpdateDisplayHeightData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tUpdateDisplayHeightData);
    int being = getTheWScriptMan()->Being;
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getTheWScriptMan()->Inst
            : getInstance(data->InstId);
    if (inst)
        getTheWScriptMan()->updateMissionHeight(being, inst);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", PassthroughGateFunc);
#ifdef SKIP_ASM
// Reports that the script's rider passed a gate.
extern "C" luno_cLunoVar PassthroughGateFunc(int numArgs, luno_cLunoCArg* params)
{
    static tPassthroughGateData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tPassthroughGateData);
    int beingIndex = cWScriptMan_TheWScriptMan->Being;
    SSXApp->GameModeMan->riderGateHit(beingIndex, data->GateId);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", UpdateDisplayTrickFunc);
#ifdef SKIP_ASM
// Shows the mission trick display for a trick built from script arguments.
extern "C" luno_cLunoVar UpdateDisplayTrickFunc(int numArgs, luno_cLunoCArg* params)
{
    static tUpdateDisplayTrickData init(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tUpdateDisplayTrickData);
    tTrickNameDef trick;
    trick.rail = data->Rail;
    trick.railSpin = data->RailSpin;
    trick.takeoff = data->TakeOff;
    trick.orient = data->Orient;
    trick.spin = data->Spin;
    trick.reps = data->Reps;
    trick.flip = data->Flip;
    trick.special = data->Special;
    trick.postSpin = data->PostSpin;
    trick.uberGrind = data->UberGrind;
    trick.grab = data->Grab;
    trick.toLate = data->ToLate;
    trick.lateGrab = data->LateGrab;
    trick.handplant = data->HandPlant;
    trick.land = data->Land;
    trick.press = data->Press;
    trick.monster = 0;
    cWScriptMan_TheWScriptMan->updateMissionTrick(trick);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddFadeFunc);
#ifdef SKIP_ASM
// Adds a fade modifier to a moving world instance.
extern "C" luno_cLunoVar AddFadeFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddFadeData init(tResourceID::Invalid(), 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddFadeData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
    if (activeNode == 0)
        return luno::gLunoNil;
    if (activeNode->isMoveNode())
        activeNode->addFade(data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", ReplayFunc);
#ifdef SKIP_ASM
// Records a world-script event in the replay.
extern "C" luno_cLunoVar ReplayFunc(int numArgs, luno_cLunoCArg* params)
{
    static tReplayData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tReplayData);
    replayCmd(cWScriptMan_TheWScriptMan->Being, data->Cmd);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderHeightFunc);
#ifdef SKIP_ASM
// Returns how high the script's rider is above an instance.
extern "C" luno_cLunoVar RiderHeightFunc(int numArgs, luno_cLunoCArg* params)
{
    static tRiderHeightData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tRiderHeightData);
    int being = cWScriptMan_TheWScriptMan->Being;
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        return riderHeight(being, inst);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddDebounceFunc);
#ifdef SKIP_ASM
// Adds a debounce modifier to a moving world instance.
extern "C" luno_cLunoVar AddDebounceFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddDebounceData init(tResourceID::Invalid(), 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddDebounceData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
    if (activeNode == 0)
        return luno::gLunoNil;
    if (activeNode->isMoveNode())
        activeNode->addDebounce(*data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CameraFunc);
#ifdef SKIP_ASM
// Reads its arguments and does nothing else (a stubbed camera command).
extern "C" luno_cLunoVar CameraFunc(int numArgs, luno_cLunoCArg* params)
{
    static tCameraData init(0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tCameraData);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CameraShakeFunc);
#ifdef SKIP_ASM
// Shakes the cameras of this machine's riders, by their distance from an instance, or only the camera of the script's
// rider.
extern "C" luno_cLunoVar CameraShakeFunc(int numArgs, luno_cLunoCArg* params)
{
    static tCameraShakeData init(0, 1, tResourceID::Invalid(), 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tCameraShakeData);
    tInstanceRecord* inst = 0;
    if (data->Proximity)
        inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cameraShake(cWScriptMan_TheWScriptMan->Being, data->Type, inst, data->Scale);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddMagnetFunc);
#ifdef SKIP_ASM
// Adds a magnet modifier to a moving world instance.
extern "C" luno_cLunoVar AddMagnetFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddMagnetData init(tResourceID::Invalid(), 400.0f, 30.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddMagnetData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
        if (activeNode) {
            if (activeNode->isMoveNode())
                activeNode->addMagnet(*activeNode->getRootTransform(), data->Radius, data->Speed);
        }
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", LightningFunc);
#ifdef SKIP_ASM
// Starts a flash of lightning when the script's rider is a player.
extern "C" luno_cLunoVar LightningFunc(int numArgs, luno_cLunoCArg* params)
{
    static tLightningData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tLightningData);
    int k = cWScriptMan_TheWScriptMan->Being;
    if (k != kWScriptBeing_None) {
        cAI *ai = SSXApp->Game->AI;
        cRider *riderEntry = ai->Riders[k];
        cBeing *sh = riderEntry;
        if (sh->isHuman() && !PC_HOOK_HANDLED(world_flash, k)) // PC: online, the shown rider's only (pc/net/viewer.cpp)
            DoLightningFlash(0.0f);
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddHaloFunc);
#ifdef SKIP_ASM
// Adds a halo modifier to a moving world instance.
extern "C" luno_cLunoVar AddHaloFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddHaloData init(tResourceID::Invalid(), 0, -1, 1.0f, 1.0f, 1.0f, 1.0f, 100.0f, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int};
    READ_SCRIPT_ARGS(tAddHaloData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        cMoveNode* activeNode = static_cast<cMoveNode*>(inst->m_pActiveNode);
        if (activeNode) {
            if (activeNode->isMoveNode())
                activeNode->addHalo(*data);
        }
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MiniAvalancheFunc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Adds up to eight world instances as falling nodes of an avalanche.
extern "C" luno_cLunoVar MiniAvalancheFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMiniAvalancheData init(0, tResourceID::Invalid(), 0, 10.0f, 0.0f, 3.0f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMiniAvalancheData);
    int avalancheId = data->AvalancheId;
    const tResourceID* instId = &data->InstId1;
    int* type = data->Type;
    float* speed = data->Speed;
    float* fadeOut = data->FadeOut;
    float* fadeIn = data->FadeIn;
    float* life = data->Life;
    for (int i = 0; i < 8; i++) {
        if (instId[i] != tResourceID::Invalid())
            cAvalanche::addAvalancheNode(avalancheId, getInstance(instId[i]), *life, *fadeIn, *fadeOut, *speed, *type);
        type++; speed++; fadeOut++; fadeIn++; life++;
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", TriggerMiniAvalancheFunc);
#ifdef SKIP_ASM
// Triggers an avalanche (cAvalanche::triggerAvalanche).
extern "C" luno_cLunoVar TriggerMiniAvalancheFunc(int numArgs, luno_cLunoCArg* params)
{
    static tTriggerMiniAvalancheData init(0);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tTriggerMiniAvalancheData);
    int avalancheId = data->AvalancheId;
    if (cAvalanche::m_badCookie == 0)
        cAvalanche::triggerAvalanche(avalancheId);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddAvaSplineFunc);
#ifdef SKIP_ASM
// Puts a moving world instance on the avalanche spline.
extern "C" luno_cLunoVar AddAvaSplineFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddAvaSplineData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tAddAvaSplineData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        cInstanceNode* activeNode = inst->m_pActiveNode;
        if (activeNode) {
            if (activeNode->isMoveNode())
                static_cast<cMoveNode*>(activeNode)->addAvaSpline(inst);
        }
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", SetAvalancheEmitterDataFunc);
#ifdef SKIP_ASM
// Sets the particle-emitter parameters of the avalanche node bound to an instance.
extern "C" luno_cLunoVar SetAvalancheEmitterDataFunc(int numArgs, luno_cLunoCArg* params)
{
    static tAddParticleData init(PARTICLE_DEFAULTS, tResourceID::Invalid());
    static eLunoVarType types[] = {PARTICLE_TYPES, eLunoVar_Int};
    READ_SCRIPT_ARGS(tAddParticleData);
    if (data->InstId != tResourceID::Invalid())
        cAvalanche::setAvalancheNodeEmitterData(getInstance(data->InstId), data);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", IsIconEnabledFunc);
#ifdef SKIP_ASM
// Whether the custom race's rules allow a type of icon on the course.
extern "C" luno_cLunoVar IsIconEnabledFunc(int numArgs, luno_cLunoCArg* params)
{
    static tIsIconEnabledData init(0);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tIsIconEnabledData);
    int enabled;
    switch (data->Type) {
    case kScriptIcon_Multiplier: {
        int flags = cBERules_mRules.MyRules.Flags >> 6;
        enabled = 0;
        if ((flags & 1) == 0)
            enabled++;
        break;
    }
    case kScriptIcon_PowerUp: {
        int flags = cBERules_mRules.MyRules.Flags >> 8;
        enabled = 0;
        if ((flags & 1) == 0)
            enabled++;
        break;
    }
    case kScriptIcon_Points: {
        int flags = cBERules_mRules.MyRules.Flags >> 7;
        enabled = 0;
        if ((flags & 1) == 0)
            enabled++;
        break;
    }
    default:
        enabled = 1;
        break;
    }
    return enabled;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MessageCenterFunc);
#ifdef SKIP_ASM
// Shows a message-centre popup, except in a network game.
extern "C" luno_cLunoVar MessageCenterFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMessageCenterData init(0, 0);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Index};
    READ_SCRIPT_ARGS(tMessageCenterData);
    unsigned int titleId = data->TitleId;
    unsigned int msgId = data->MsgId;
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame == 0)
        requestMessageCenter(titleId, msgId);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", DangerStartFunc);
#ifdef SKIP_ASM
// Registers an instance as a danger the AI riders track.
extern "C" luno_cLunoVar DangerStartFunc(int numArgs, luno_cLunoCArg* params)
{
    static tDangerStartData init(tResourceID::Invalid(), 1000.0f, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tDangerStartData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        dangerStart(inst->m_RID, data->Radius, data->Delay);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", DangerEndFunc);
#ifdef SKIP_ASM
// Stops tracking an instance as a danger.
extern "C" luno_cLunoVar DangerEndFunc(int numArgs, luno_cLunoCArg* params)
{
    static tDangerEndData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tDangerEndData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        dangerEnd(inst->m_RID);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", EnableDangerZoneFunc);
#ifdef SKIP_ASM
// Enables a danger zone around an instance.
extern "C" luno_cLunoVar EnableDangerZoneFunc(int numArgs, luno_cLunoCArg* params)
{
    static tEnableDangerZoneData init(tResourceID::Invalid(), 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tEnableDangerZoneData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        enableDangerZone((tResourceID&)inst->m_RID, data->Level);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", DisableDangerZoneFunc);
#ifdef SKIP_ASM
// Disables a danger zone around an instance.
extern "C" luno_cLunoVar DisableDangerZoneFunc(int numArgs, luno_cLunoCArg* params)
{
    static tDisableDangerZoneData init(tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tDisableDangerZoneData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        disableDangerZone((tResourceID&)inst->m_RID);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MultiParticleFunc);
#ifdef SKIP_ASM
// Adds a particle system to the multi-particle manager.
extern "C" luno_cLunoVar MultiParticleFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMultiParticleData init(PARTICLE_DEFAULTS, 0, 0x80);
    static eLunoVarType types[] = {PARTICLE_TYPES, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMultiParticleData);
    ((cMultiParticleMan*)cMultiParticleMan::TheMultiParticleMan)->addParticle(data->Id, data, data->MaxInst);
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MultiParticleInstFunc);
#ifdef SKIP_ASM
// Attaches an instance to a multi-particle effect, or detaches it.
extern "C" luno_cLunoVar MultiParticleInstFunc(int numArgs, luno_cLunoCArg* params)
{
    static tMultiParticleInstData init(0, tResourceID::Invalid(), 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMultiParticleInstData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        if (data->Cmd == 0)
            ((cMultiParticleMan*)cMultiParticleMan::TheMultiParticleMan)->addInst(data->Id, inst->m_RID);
        else
            ((cMultiParticleMan*)cMultiParticleMan::TheMultiParticleMan)->remInst(data->Id, inst->m_RID);
    }
    return luno::gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CheckGateFunc);
#ifdef SKIP_ASM
// Whether the script's rider passed the gate between two others: 1 passed, 0 near, -1 missed. Passing it plays a
// sound.
extern "C" luno_cLunoVar CheckGateFunc(int numArgs, luno_cLunoCArg* params)
{
    static tCheckGateData init(tResourceID::Invalid(), tResourceID::Invalid(), tResourceID::Invalid());
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tCheckGateData);
    int gateId = data->InstId2.m_uiRID;
    int nextGateId = data->InstId3.m_uiRID;
    int gate = cWScriptMan_TheWScriptMan->checkGate(data->InstId1.m_uiRID, gateId, nextGateId);
    if (gate == kGate_Passed) {
        tInstanceRecord* inst = getInstance(data->InstId2);
        if (inst)
            worldSound(inst, 92);
    }
    return gate;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", ShowMessageIconFunc);
#ifdef SKIP_ASM
// Shows a message icon and returns whether it was shown.
extern "C" luno_cLunoVar ShowMessageIconFunc(int numArgs, luno_cLunoCArg* params)
{
    static tShowMessageIconData init(0, 0);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Index};
    READ_SCRIPT_ARGS(tShowMessageIconData);
    return luno_cLunoVar(canOpenMessageCenter(data->TitleId, data->MsgId) != 0);
}
#endif
