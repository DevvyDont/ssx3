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
#include "object/crowdman3d.h"
#include "render/lightman.h"
#include "sound/audiointerface.h"
#include "wscript/wscriptfunc.h"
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

// tRemoveModifierData::Type (RemoveModifierFunc): tModifierBlock_fadeEffectModifier or remHaloModifier.
enum eRemoveModifierType { kRemoveModifier_Effect = 0, kRemoveModifier_Halo = 1 };

// tCrowd3dData::Cmd (Crowd3dFunc): func_00343C60 joins the instance's crowd block, cCrowdMan3d_removeMember leaves it.
enum eCrowd3dCmd { kCrowd3dCmd_Join = 0, kCrowd3dCmd_Leave = 1 };

// tCrowd2dData::Cmd (Crowd2dFunc): cCrowdMan2d_attachBoneToCrowdPose points a bone at the shared crowd record; 1 is handled and ignored;
// cCrowdMan2d_addQuad takes a crowd quad slot, cCrowdMan2d_removeQuad releases it.
enum eCrowd2dCmd {
    kCrowd2dCmd_Attach = 0,
    kCrowd2dCmd_Ignored = 1,
    kCrowd2dCmd_AddQuad = 2,
    kCrowd2dCmd_RemoveQuad = 3
};

extern luno_cLunoVar luno_gLunoNil;
// The instance record a world-cache data tag points at: m_bfuiMemLoc holds its address / 4 (On Tour's
// cWorld::getInstanceResource, inlined into these functions, decodes the same packed pointer).
static inline tInstanceRecord* instanceAtMemLoc(unsigned memLoc) {
    return (tInstanceRecord*)(memLoc << 2); // PORT: packed pointer in a 32-bit handle
}

// Stores an argument in the field it names: an int where the field's type is float is converted (On Tour's
// cLunoVar::getData; as that member retail's loop comes out differently).
static inline void setArgField(int* field, const luno_cLunoCArg* arg, eLunoVarType type)
{
    if (arg->Arg.Type != type && type == eLunoVar_Float)
        *(float*)field = (float)arg->Arg.Data.Int;
    else
        *field = arg->Arg.Data.Int;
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
/**
 * Decides what to do with an object's existing node before a script attaches a node of the given type.
 *
 * Returns 1 (leave it) when the node is a dead-fade or another busy kind (ATYPE_FENCE, ATYPE_DEAD, ATYPE_DEADFADE),
 * or already of @p type (it is retriggered through slot 37). Particle (ATYPE_PARTICLE), mesh-anim (ATYPE_MESHANIM),
 * debounce (ATYPE_DEBOUNCE) and dead-fade (ATYPE_DEADFADE) requests replace it with a new node built from @p buf and
 * return -1; any other type deletes it and returns 0.
 *
 * @param node  the object's current node
 * @param type  the node type being requested
 * @param buf  the new node's parameter block
 * @return 1, -1 or 0 as above
 */
extern "C" int checkActiveNode(void* node, int type, void* buf) {
    cInstanceNode *n = (cInstanceNode*)node;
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
/**
 * Script function (gLunoCFunctions[4]): animates a world instance with a new AnimDelta node, unless its current node is
 * busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeAnimDeltaFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeAnimDeltaData init(0xFFFFFFFF, 1, 0, -1.0f, -1.0f, 30.0f, 0.0f, -1.0f, 0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
            eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeAnimDeltaData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_ANIMDELTA, data))
        return luno_gLunoNil;
    new ("AnimDelta", 0x20000000, 0) cAnimDeltaNode(1, inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeAnimComboFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[5]): plays a two-stage animation on a world instance with a new AnimCombo node,
 * unless its current node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeAnimComboFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeAnimComboData init(0xFFFFFFFF, 1, 0, -1.0f, 30.0f, 30.0f, 0.0f, -1.0f, 0, 0, 31.0f, -1.0f,
                                   30.0f, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
            eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float,
                                           eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeAnimComboData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_ANIMCOMBO, data))
        return luno_gLunoNil;
    new ("AnimCombo", 0x20000000, 0) cAnimComboNode(1, inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeAnimTeeterFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[6]): makes a world instance teeter (a new AnimTeeter node), unless its current node
 * is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeAnimTeeterFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeAnimTeeterData init(0xFFFFFFFF, 0.6f, 0.0f, 60.0f, 0.02f, -10.0f, 0.6f, 0, -1.0f, -1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeAnimTeeterData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_ANIMTEETER, data))
        return luno_gLunoNil;
    new ("AnimTeeter", 0x20000000, 0) cAnimTeeterNode(1, inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeConveyorFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[8]): turns a world instance into a conveyor (a new Conveyor node), unless its
 * current node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeConveyorFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeConveyorData init(0xFFFFFFFF, 100.0f, 0.0f, 0.0f, 0, 0, 0, 0, 0, 0, 0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int,
            eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeConveyorData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_CONVEYOR, data))
        return luno_gLunoNil;
    new ("Conveyor", 0x20000000, 0) cConveyorNode(1, inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeCounterFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[9]): gives a world instance a hit counter (a new Counter node), unless its current
 * node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeCounterFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeCounterData init(0xFFFFFFFF, 3);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeCounterData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_COUNTER, data))
        return luno_gLunoNil;
    new ("Counter", 0x20000000, 0) cCounterNode(1, inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeFloatingFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[14]): makes a world instance float on springs (a new Floating node), unless its
 * current node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeFloatingFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeFloatingData init(0xFFFFFFFF, 10.0f, 10.0f, 40.0f, 10.0f, 0.2f, 10.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeFloatingData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_FLOATING, data))
        return luno_gLunoNil;
    new ("Floating", 0x20000000, 0) cFloatingNode(1, inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeAnimObjectFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[3]): animates a world instance as an animated object (a new AnimObject node), unless
 * its current node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeAnimObjectFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeAnimObjectData init(0xFFFFFFFF, 1, 0, -1.0f, -1.0f, 30.0f, 0.0f, -1.0f, 0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
            eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeAnimObjectData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_ANIMOBJECT, data))
        return luno_gLunoNil;
    new ("AnimObject", 0x20000000, 0)
        cAnimObjectNode(1, ATYPE_ANIMOBJECT, inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeBoostFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[7]): turns a world instance into a boost object (a new Boost node), unless its
 * current node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeBoostFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeBoostData init(0xFFFFFFFF, 0, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
            eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeBoostData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_BOOST, data))
        return luno_gLunoNil;
    new ("Boost", 0x20000000, 0) cBoostNode(1, ATYPE_BOOST, inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeObjectFunc);
#ifdef SKIP_ASM
// World-script data that makes an object node (On Tour tMakeObjectData, 0x10; same offsets): the block below fills
// it and passes Solid and ForceVisible to cObjectNode_cObjectNode.
struct tMakeObjectData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    int Solid;                      // 0x04 [O]
    int ForceVisible;               // 0x08 [O]
    WScriptNullType null;           // 0x0C [O]

    tMakeObjectData() {}
    tMakeObjectData(tResourceID _InstId, int _Solid, int _ForceVisible,
                    const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Solid(_Solid), ForceVisible(_ForceVisible), null(_null)
    {
    }
};

CHECK_SIZE(tMakeObjectData, 0x10);
/**
 * Script function (gLunoCFunctions[0]): gives a world instance a plain object node (a new Object node), unless its
 * current node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeObjectFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeObjectData init(0xFFFFFFFF, 0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeObjectData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_OBJECT, data))
        return luno_gLunoNil;
    new ("Object", 0x20000000, 0) cObjectNode(1, inst, data->Solid, data->ForceVisible != 0);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", makeDead);
#ifdef SKIP_ASM
extern "C" void cDeadNode_cDeadNode(void*, void*);
extern "C" void cRestoreNode_cRestoreNode(void*, void*);

/**
 * Applies a dead/restore request to a world instance by the request's Type.
 *
 * @p data is the request (On Tour tMakeDeadData: InstId, Type). Type kMakeDead_Dead replaces the instance's node
 * (m_pActiveNode) with a new cDeadNode (cMemMan_alloc 0x1C, "DeadNode"); kMakeDead_Restore replaces it with a new
 * cRestoreNode (0x1C, "RestoreNode"); kMakeDead_ResetFlags deletes the node and rewrites the instance flags (m_iFlags)
 * as (f & 0xFFFF0300) | ((f & 0xFFFF0300) >> 16) | 2. An existing node is deleted through its virtual destructor
 * first, except that a dead node (ATYPE_DEAD) is never touched (and a restore node, ATYPE_RESTORE, is kept for
 * kMakeDead_Restore), which ends the request. Other types do nothing.
 *
 * MakeDeadFunc calls it for the script, cObjectInterface_makeDead for cDeadFadeNode when its fade ends.
 *
 * @param inst  the instance
 * @param data  the request: its Type picks what happens
 */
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
/**
 * Script function (gLunoCFunctions[2]): makes a world instance dead or restores it, unless its current node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeDeadFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeDeadData init(0xFFFFFFFF, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeDeadData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (!activeNode || !checkActiveNode(activeNode, ATYPE_DEAD, data))
        makeDead(inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeDeadFadeFunc);
#ifdef SKIP_ASM
/**
 * Script function: makes a world instance fade out and die (a new "DeadFade" node), unless it is already
 * busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeDeadFadeFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeDeadFadeData init(0xFFFFFFFF, 0, 2.0f, 25.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeDeadFadeData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_DEADFADE, data))
        return luno_gLunoNil;
    new ("DeadFade", 0x20000000, 0) cDeadFadeNode(1, inst, data, 0);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeDebounceFunc);
#ifdef SKIP_ASM
/**
 * Script command MakeDebounce: turns an instance into a debounce node.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeDebounceFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeDebounceData init(0xFFFFFFFF, 1.0f, 1, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeDebounceData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_DEBOUNCE, data))
        return luno_gLunoNil;
    new ("Debounce", 0x20000000, 0) cDebounceNode(1, inst, data, 0);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeFlagFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[12]): makes a world instance wave like a flag (a new Flag node), unless its current
 * node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeFlagFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeFlagData init(0xFFFFFFFF, 1, 0, 0, 1.0f, 25.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
                              1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float,
            eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeFlagData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_FLAG, data))
        return luno_gLunoNil;
    new ("Flag", 0x20000000, 0) cFlagNode(1, inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeFenceFunc);
#ifdef SKIP_ASM

/**
 * Script function (gLunoCFunctions[10]): settles a world instance's current node as a fence request; builds no node.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the answer as a script value
 */
// PORT: struct return written with the hidden return pointer explicit.
extern "C" luno_cLunoVar MakeFenceFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeFenceData init(0xFFFFFFFF, 0, 0.5f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeFenceData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode* node = inst->m_pActiveNode;
    if (node && checkActiveNode(node, ATYPE_FENCE, data))
        return luno_gLunoNil;
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeFlexBridgeFunc);
#ifdef SKIP_ASM
// World-script data that makes a flex bridge node (On Tour tMakeFlexBridgeData; same offsets): the block below fills
// it. Its first 0x20 bytes are the spring's tSpringData (On Tour lists the same fields flat), which the flex bridge
// constructor hands to cSpring::setupSpring.
struct tMakeFlexBridgeData : public tSpringData {
    tResourceID InstId;             // 0x20 [O] tResourceID
    WScriptNullType null;           // 0x24 [O]

    tMakeFlexBridgeData() {}
    tMakeFlexBridgeData(float _LSpring, float _LDamp, float _ASpring, float _ADamp, float _ForceScale,
                        float _TorqueScale, float _LengthScale, int _Width, tResourceID _InstId,
                        const WScriptNullType& _null = WScriptNullType())
        : tSpringData(_LSpring, _LDamp, _ASpring, _ADamp, _ForceScale, _TorqueScale, _LengthScale, _Width),
          InstId(_InstId), null(_null)
    {
    }
};

CHECK_SIZE(tMakeFlexBridgeData, 0x28);
/**
 * Script function: turns a world instance into a flexing bridge (a new "FlexBridge" node), unless it is
 * already busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeFlexBridgeFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeFlexBridgeData init(500.0f, 1.0f, 2400.0f, 0.1f, 0.1f, 10.0f, 0.0f, 16, 0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeFlexBridgeData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_FLEXBRIDGE, data))
        return luno_gLunoNil;
    new ("FlexBridge", 0x20000000, 0) cFlexBridgeNode(1, inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeMeshAnimFunc);
#ifdef SKIP_ASM
// World-script data that makes a mesh-anim node (On Tour tMakeMeshAnimData; same offsets): the block below fills it.
struct tMakeMeshAnimData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    int Type;                       // 0x04 [O]
    float Drag;                     // 0x08 [O]
    float VelScale;                 // 0x0C [O]
    float Life;                     // 0x10 [O]
    float DisperseX;                // 0x14 [O]
    float DisperseY;                // 0x18 [O]
    float DisperseZ;                // 0x1C [O]
    float VelX;                     // 0x20 [O]
    float VelY;                     // 0x24 [O]
    float VelZ;                     // 0x28 [O]
    float AngVel;                   // 0x2C [O]
    float FadeTime;                 // 0x30 [O]
    tResourceID RootInstId;         // 0x34 [O] tResourceID
    int RootMesh;                   // 0x38 [O]
    WScriptNullType null;           // 0x3C [O]

    tMakeMeshAnimData() {}
    tMakeMeshAnimData(tResourceID _InstId, int _Type, float _Drag, float _VelScale, float _Life,
                      float _DisperseX, float _DisperseY, float _DisperseZ, float _VelX, float _VelY,
                      float _VelZ, float _AngVel, float _FadeTime, tResourceID _RootInstId, int _RootMesh,
                      const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Type(_Type), Drag(_Drag), VelScale(_VelScale), Life(_Life), DisperseX(_DisperseX),
          DisperseY(_DisperseY), DisperseZ(_DisperseZ), VelX(_VelX), VelY(_VelY), VelZ(_VelZ), AngVel(_AngVel),
          FadeTime(_FadeTime), RootInstId(_RootInstId), RootMesh(_RootMesh), null(_null)
    {
    }
};

CHECK_SIZE(tMakeMeshAnimData, 0x40);
/**
 * Script command MakeMeshAnim: turns an instance into an animated-mesh node.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeMeshAnimFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeMeshAnimData init(0xFFFFFFFF, 0, 0.1f, 1.0f, 2.0f, 600.0f, 600.0f, 300.0f, 0.0f, 0.0f,
                                  0.0f, 360.0f, -1.0f, 0xFFFFFFFF, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
            eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMakeMeshAnimData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_MESHANIM, data))
        return luno_gLunoNil;
    new ("MeshAnim", 0x20000000, 0) cMeshAnimNode(1, inst, data, cWScriptMan_TheWScriptMan->CollideInfo, 0);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddRollerFunc);
#ifdef SKIP_ASM
/**
 * Script function: adds a roller modifier to a moving world instance, with the script's current collision.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddRollerFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddRollerData init(0xFFFFFFFF, 1.0f, 0.7f, 0.5f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddRollerData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
    if (activeNode) {
        if (activeNode->isMoveNode())
            activeNode->addRoller(data, cWScriptMan_TheWScriptMan->IntersectInfo,
                                  cWScriptMan_TheWScriptMan->CollideInfo);
    }
    return luno_gLunoNil;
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

// World-script data that makes a particle node (On Tour tMakeParticleData; same offsets): the block below fills it.
// Its first 0xD8 bytes are the effect's tParticleData (On Tour lists the same fields flat), which the particle
// node hands to cMoveNode::addParticle.
struct tMakeParticleData : public tParticleData {
    tResourceID InstId;             // 0xD8 [O] tResourceID
    WScriptNullType null;           // 0xDC [O]

    tMakeParticleData() {}
    tMakeParticleData(int _NumParticles, int _NumBlur, float _Duration, float _Damp, float _Size, float _Life,
                      float _SizeR, float _LifeR, float _BlurStep, float _OffX, float _OffY, float _OffZ,
                      float _R0X, float _R0Y, float _R0Z, float _R1X, float _R1Y, float _R1Z, float _VelX,
                      float _VelY, float _VelZ, float _R0VX, float _R0VY, float _R0VZ, float _R1VX, float _R1VY,
                      float _R1VZ, float _R2VX, float _R2VY, float _R2VZ, float _ForceX, float _ForceY,
                      float _ForceZ, float _StartColA, float _StartColR, float _StartColG, float _StartColB,
                      float _EndColA, float _EndColR, float _EndColG, float _EndColB, float _R0A, float _R0R,
                      float _R0G, float _R0B, float _R1A, float _R1R, float _R1G, float _R1B, int _TextureId,
                      int _BlendMode, float _SizeFinal, int _NumFlipTextures, float _FlipTextureRate,
                      tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : tParticleData(_NumParticles, _NumBlur, _Duration, _Damp, _Size, _Life, _SizeR, _LifeR, _BlurStep,
          _OffX, _OffY, _OffZ, _R0X, _R0Y, _R0Z, _R1X, _R1Y, _R1Z, _VelX, _VelY, _VelZ, _R0VX, _R0VY, _R0VZ,
          _R1VX, _R1VY, _R1VZ, _R2VX, _R2VY, _R2VZ, _ForceX, _ForceY, _ForceZ, _StartColA, _StartColR,
          _StartColG, _StartColB, _EndColA, _EndColR, _EndColG, _EndColB, _R0A, _R0R, _R0G, _R0B, _R1A, _R1R,
          _R1G, _R1B, _TextureId, _BlendMode, _SizeFinal, _NumFlipTextures, _FlipTextureRate), InstId(_InstId),
          null(_null)
    {
    }
};

CHECK_SIZE(tMakeParticleData, 0xE0);
/**
 * Script function (gLunoCFunctions[16]): attaches a particle effect to a world instance (a new Particle node), unless
 * its current node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeParticleFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeParticleData init(PARTICLE_DEFAULTS, 0xFFFFFFFF);
    static eLunoVarType types[] = {PARTICLE_TYPES, eLunoVar_Int};
    tMakeParticleData* data = new ("MakeParticleData", 0x20000000, 0) tMakeParticleData;
    FILL_SCRIPT_ARGS();
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0) {
        delete data;
        return luno_gLunoNil;
    }
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode) {
        int checkResult = checkActiveNode(activeNode, ATYPE_PARTICLE, data);
        if (checkResult != 0) {
            if (checkResult > 0)
                delete data;
            return luno_gLunoNil;
        }
    }
    if (data->LifeR > data->Life)
        data->LifeR = data->Life;
    new ("ParticleNode", 0x20000000, 0) cParticleNode(1, inst, data, 0);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddRiderPositionFunc);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
struct V4_D758 { float x, y, z, w; V4_D758() {} V4_D758(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {} } __attribute__((aligned(16)));
// World-script data that adds a rider-position modifier (On Tour tAddRiderPositionData; same offsets): the block below
// fills it.
struct tAddRiderPositionData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    int Being;                      // 0x04 [O]
    float OffsetX;                  // 0x08 [O]
    float OffsetY;                  // 0x0C [O]
    float OffsetZ;                  // 0x10 [O]
    WScriptNullType null;           // 0x14 [O]

    tAddRiderPositionData() {}
    tAddRiderPositionData(tResourceID _InstId, int _Being, float _OffsetX, float _OffsetY, float _OffsetZ,
                          const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Being(_Being), OffsetX(_OffsetX), OffsetY(_OffsetY), OffsetZ(_OffsetZ), null(_null)
    {
    }
};

CHECK_SIZE(tAddRiderPositionData, 0x18);
/**
 * Script function (gLunoCFunctions[23]): adds a position modifier that puts a moving world instance at a rider, with an
 * offset.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer. An empty rider slot is
 * not checked either.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddRiderPositionFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddRiderPositionData init(0xFFFFFFFF, -1, 0.0f, 0.0f, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddRiderPositionData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* node = (cMoveNode*)inst->m_pActiveNode;
    if (node && node->isMoveNode()) {
        if (data->Being != kWScriptBeing_None) {
            t4Vector pos = *getBeing(data->Being)->getPosition();
            Vec4AddInPlaceNoReorder(pos, *getBeing(data->Being)->getTransform()
                    * t4Vector(data->OffsetX, data->OffsetY, data->OffsetZ, 0.0f));
            node->addPosition(pos);
        }
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddParentFunc);
#ifdef SKIP_ASM
// World-script data that parents one instance's node to another (On Tour tAddParentData; same offsets).
struct tAddParentData {
    tResourceID InstId;
    tResourceID ParentId;
    int Mesh;
    float OffsetX;
    float OffsetY;
    float OffsetZ;
    WScriptNullType null;

    tAddParentData() {}
    tAddParentData(unsigned int _InstId, unsigned int _ParentId, int _Mesh, float _OffsetX, float _OffsetY,
                   float _OffsetZ,
                   const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), ParentId(_ParentId), Mesh(_Mesh), OffsetX(_OffsetX), OffsetY(_OffsetY), OffsetZ(_OffsetZ),
                null(_null)
    {
    }
};
CHECK_SIZE(tAddParentData, 0x1C);

/**
 * Script function (gLunoCFunctions[17]): hangs a moving world instance on another one (a parent modifier).
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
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
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddChildFunc);
#ifdef SKIP_ASM
// World-script data that adds a child instance to a node (On Tour tAddChildData; same offsets): the block below fills
// it.
struct tAddChildData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    tResourceID ChildId;            // 0x04 [O] tResourceID
    int Mesh;                       // 0x08 [O]
    float OffsetX;                  // 0x0C [O]
    float OffsetY;                  // 0x10 [O]
    float OffsetZ;                  // 0x14 [O]
    WScriptNullType null;           // 0x18 [O]

    tAddChildData() {}
    tAddChildData(tResourceID _InstId, tResourceID _ChildId, int _Mesh, float _OffsetX, float _OffsetY,
                  float _OffsetZ, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), ChildId(_ChildId), Mesh(_Mesh), OffsetX(_OffsetX), OffsetY(_OffsetY),
          OffsetZ(_OffsetZ), null(_null)
    {
    }
};

CHECK_SIZE(tAddChildData, 0x1C);
/**
 * Script function (gLunoCFunctions[18]): makes a world instance the parent of a moving child instance (a parent
 * modifier on the child).
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddChildFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddChildData init(0xFFFFFFFF, 0xFFFFFFFF, 0, 0.0f, 0.0f, 0.0f);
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
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddSplineFunc);
#ifdef SKIP_ASM
/**
 * Script function: puts a moving world instance on a spline path (a single-spline description).
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddSplineFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddSplineData init(0xFFFFFFFF, 0xFFFFFFFF, 1, 3, 20.0f, 0.0f, 0.0f, 0.0f, 1, 0.0f, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float,
            eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddSplineData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (data->SplineId != tResourceID::Invalid()) {
        cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
        if (activeNode) {
            if (activeNode->isMoveNode())
                activeNode->addSpline1(data);
        }
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddMultiSplineFunc);
#ifdef SKIP_ASM
/**
 * Script function: puts a moving world instance on a multi-spline path.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddMultiSplineFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddMultiSplineData init(0xFFFFFFFF, 0xFFFFFFFF, 3, 20.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
                                    1, 2);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
            eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Int,
                                           eLunoVar_Int};
    READ_SCRIPT_ARGS(tAddMultiSplineData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (data->SplineId != tResourceID::Invalid()) {
        cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
        if (activeNode) {
            if (activeNode->isMoveNode())
                activeNode->addSpline(*data);
        }
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddUVScrollFunc);
#ifdef SKIP_ASM
// World-script data that adds a UV-scroll modifier (On Tour tAddUVScrollData; same offsets): the block below fills it.
struct tAddUVScrollData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    int Type;                       // 0x04 [O]
    float UStart;                   // 0x08 [O]
    float VStart;                   // 0x0C [O]
    float UScroll;                  // 0x10 [O]
    float VScroll;                  // 0x14 [O]
    float TimeOn;                   // 0x18 [O]
    float TimeOff;                  // 0x1C [O]
    float AngVel;                   // 0x20 [O]
    float AxisX;                    // 0x24 [O]
    float AxisY;                    // 0x28 [O]
    float AxisZ;                    // 0x2C [O]
    WScriptNullType null;           // 0x30 [O]

    tAddUVScrollData() {}
    tAddUVScrollData(tResourceID _InstId, int _Type, float _UStart, float _VStart, float _UScroll,
                     float _VScroll, float _TimeOn, float _TimeOff, float _AngVel, float _AxisX, float _AxisY,
                     float _AxisZ, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Type(_Type), UStart(_UStart), VStart(_VStart), UScroll(_UScroll), VScroll(_VScroll),
          TimeOn(_TimeOn), TimeOff(_TimeOff), AngVel(_AngVel), AxisX(_AxisX), AxisY(_AxisY), AxisZ(_AxisZ),
          null(_null)
    {
    }
};

CHECK_SIZE(tAddUVScrollData, 0x34);
/**
 * Script function (gLunoCFunctions[21]): adds a UV-scroll modifier to a moving world instance.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddUVScrollFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddUVScrollData init(0xFFFFFFFF, 5, 0.0f, 0.0f, 0.0166667f, 0.0166667f, 1.0f, 0.0f, 0.0f, 0.0f,
                                 0.0f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
            eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddUVScrollData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
    if (activeNode) {
        if (activeNode->isMoveNode())
            activeNode->addUVScroll(*data);
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddTexFlipFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[22]): adds a texture-flip modifier to a moving world instance.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddTexFlipFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddTexFlipData init(0xFFFFFFFF, 0, 0, 0, 2.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddTexFlipData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
    if (activeNode) {
        if (activeNode->isMoveNode())
            activeNode->addTexFlip(data);
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddBoostFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[24]): adds a boost modifier to a moving world instance.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddBoostFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddBoostData init(0xFFFFFFFF, 1, 0.0f, 0.1f, 20.0f, 0.0f, 0.0f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
            eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddBoostData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
    if (activeNode) {
        if (activeNode->isMoveNode())
            activeNode->addBoost(data);
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddParticleFunc);
#ifdef SKIP_ASM
static inline cAI *lvl_E840() { return SSXApp->Game->AI; }
static inline int nearViewer_E840(const t4Vector &pos) {
    int notEdit = ScriptEngine->mPlayingNISList != 2;
    if (notEdit)
        return 1;
    int n = lvl_E840()->NumberOfPlayersAllocated;
    for (int i = 0; i < n; i++) {
        t4Vector d = pos - *lvl_E840()->Players[i]->getPosition();
        if (Vec4Length(d) < 30000.0f)
            return 1;
    }
    n = lvl_E840()->NumberOfMissionRidersLoaded;
    for (int i = 0; i < n; i++) {
        t4Vector d = pos - *lvl_E840()->MissionRiders[i]->getPosition();
        if (Vec4Length(d) < 30000.0f)
            return 1;
    }
    return 0;
}
// World-script data that adds a particle effect to a node (On Tour tAddParticleData; same offsets): the block below
// fills it. Its first 0xD8 bytes are the effect's tParticleData (On Tour lists the same fields flat), which
// cMoveNode::addParticle hands to the cParticleModifier.
struct tAddParticleData : public tParticleData {
    tResourceID InstId;             // 0xD8 [O] tResourceID
    WScriptNullType null;           // 0xDC [O]

    tAddParticleData() {}
    tAddParticleData(int _NumParticles, int _NumBlur, float _Duration, float _Damp, float _Size, float _Life,
                     float _SizeR, float _LifeR, float _BlurStep, float _OffX, float _OffY, float _OffZ,
                     float _R0X, float _R0Y, float _R0Z, float _R1X, float _R1Y, float _R1Z, float _VelX,
                     float _VelY, float _VelZ, float _R0VX, float _R0VY, float _R0VZ, float _R1VX, float _R1VY,
                     float _R1VZ, float _R2VX, float _R2VY, float _R2VZ, float _ForceX, float _ForceY,
                     float _ForceZ, float _StartColA, float _StartColR, float _StartColG, float _StartColB,
                     float _EndColA, float _EndColR, float _EndColG, float _EndColB, float _R0A, float _R0R,
                     float _R0G, float _R0B, float _R1A, float _R1R, float _R1G, float _R1B, int _TextureId,
                     int _BlendMode, float _SizeFinal, int _NumFlipTextures, float _FlipTextureRate,
                     tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : tParticleData(_NumParticles, _NumBlur, _Duration, _Damp, _Size, _Life, _SizeR, _LifeR, _BlurStep,
          _OffX, _OffY, _OffZ, _R0X, _R0Y, _R0Z, _R1X, _R1Y, _R1Z, _VelX, _VelY, _VelZ, _R0VX, _R0VY, _R0VZ,
          _R1VX, _R1VY, _R1VZ, _R2VX, _R2VY, _R2VZ, _ForceX, _ForceY, _ForceZ, _StartColA, _StartColR,
          _StartColG, _StartColB, _EndColA, _EndColR, _EndColG, _EndColB, _R0A, _R0R, _R0G, _R0B, _R1A, _R1R,
          _R1G, _R1B, _TextureId, _BlendMode, _SizeFinal, _NumFlipTextures, _FlipTextureRate), InstId(_InstId),
          null(_null)
    {
    }
};

CHECK_SIZE(tAddParticleData, 0xE0);
/**
 * Script function AddParticle (gLunoCFunctions, between AddBoost and AddDynamicParticle): adds a particle emitter
 * to a world instance near the viewer.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddParticleFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddParticleData init(PARTICLE_DEFAULTS, 0xFFFFFFFF);
    static eLunoVarType types[] = {PARTICLE_TYPES, eLunoVar_Int};
    tAddParticleData* data = new ("AddParticleData", 0x20000000, 0) tAddParticleData;
    FILL_SCRIPT_ARGS();
    if (data->LifeR > data->Life)
        data->LifeR = data->Life;
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
    if (activeNode) {
        if (activeNode->isMoveNode()) {
            t4Vector pos = activeNode->getRootTransform()->row[3];
            if (nearViewer_E840(pos)) {
                activeNode->addParticle((tParticleData*)data);
                return luno_gLunoNil;
            }
        }
    } else {
        t4Vector pos = *(t4Vector*)inst->m_fmTransform.m[3];
        if (nearViewer_E840(pos)) {
            new ("ParticleNode", 0x20000000, 0) cParticleNode(1, inst, data, 0);
            return luno_gLunoNil;
        }
    }
    delete data;
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddDynamicParticleFunc);
#ifdef SKIP_ASM
// World-script data that adds a dynamic particle effect to a node (On Tour tAddDynamicParticleData; same offsets): the
// block below fills it.
struct tAddDynamicParticleData : public tParticleData {
    tResourceID InstId;             // 0xD8 [O] tResourceID
    int Mesh;                       // 0xDC [O]
    float OffsetX;                  // 0xE0 [O]
    float OffsetY;                  // 0xE4 [O]
    float OffsetZ;                  // 0xE8 [O]
    WScriptNullType null;           // 0xEC [O]

    tAddDynamicParticleData() {}
    tAddDynamicParticleData(int _NumParticles, int _NumBlur, float _Duration, float _Damp, float _Size,
                            float _Life, float _SizeR, float _LifeR, float _BlurStep, float _OffX, float _OffY,
                            float _OffZ, float _R0X, float _R0Y, float _R0Z, float _R1X, float _R1Y, float _R1Z,
                            float _VelX, float _VelY, float _VelZ, float _R0VX, float _R0VY, float _R0VZ,
                            float _R1VX, float _R1VY, float _R1VZ, float _R2VX, float _R2VY, float _R2VZ,
                            float _ForceX, float _ForceY, float _ForceZ, float _StartColA, float _StartColR,
                            float _StartColG, float _StartColB, float _EndColA, float _EndColR, float _EndColG,
                            float _EndColB, float _R0A, float _R0R, float _R0G, float _R0B, float _R1A,
                            float _R1R, float _R1G, float _R1B, int _TextureId, int _BlendMode, float _SizeFinal,
                            int _NumFlipTextures, float _FlipTextureRate, tResourceID _InstId, int _Mesh,
                            float _OffsetX, float _OffsetY, float _OffsetZ,
                            const WScriptNullType& _null = WScriptNullType())
        : tParticleData(_NumParticles, _NumBlur, _Duration, _Damp, _Size, _Life, _SizeR, _LifeR, _BlurStep,
                        _OffX, _OffY, _OffZ, _R0X, _R0Y, _R0Z, _R1X, _R1Y, _R1Z, _VelX, _VelY, _VelZ, _R0VX,
                        _R0VY, _R0VZ, _R1VX, _R1VY, _R1VZ, _R2VX, _R2VY, _R2VZ, _ForceX, _ForceY, _ForceZ,
                        _StartColA, _StartColR, _StartColG, _StartColB, _EndColA, _EndColR, _EndColG, _EndColB,
                        _R0A, _R0R, _R0G, _R0B, _R1A, _R1R, _R1G, _R1B, _TextureId, _BlendMode, _SizeFinal,
                        _NumFlipTextures, _FlipTextureRate),
          InstId(_InstId), Mesh(_Mesh), OffsetX(_OffsetX), OffsetY(_OffsetY), OffsetZ(_OffsetZ), null(_null)
    {
    }
};

CHECK_SIZE(tAddDynamicParticleData, 0xF0);
/**
 * Script function (gLunoCFunctions[26]): adds a dynamic (moving) particle emitter to a moving world instance.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddDynamicParticleFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddDynamicParticleData init(PARTICLE_DEFAULTS, 0xFFFFFFFF, 0, 0.0f,
                                        0.0f, 0.0f);
    static eLunoVarType types[] = {PARTICLE_TYPES, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float};
    tAddDynamicParticleData* data = new ("AddDynamicParticleData", 0x20000000, 0) tAddDynamicParticleData;
    FILL_SCRIPT_ARGS();
    if (data->LifeR > data->Life)
        data->LifeR = data->Life;
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
    if (activeNode && activeNode->isMoveNode()) {
        float one = 1.0f;
        t4Vector offset(data->OffsetX, data->OffsetY, data->OffsetZ, one);
        activeNode->addDynamicParticle(data, data->Mesh, (t4Vector*)&offset);
        return luno_gLunoNil;
    }
    delete data;
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddRailFunc);
#ifdef SKIP_ASM
/**
 * Script function: adds a rail to a moving world instance.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddRailFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddRailData init(0xFFFFFFFF, 0xFFFFFFFF, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tAddRailData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (data->SplineId != tResourceID::Invalid()) {
        cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
        if (activeNode) {
            if (activeNode->isMoveNode())
                activeNode->addRail(data);
        }
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeFloatRailFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[49]): hangs a world instance on up to eight others as a floating rail (a new
 * FloatRail node), unless its current node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeFloatRailFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeFloatRailData init(0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
                                   0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, -1, -1, -1, -1, -1, -1, -1, -1, 1,
                                   0.5f, 0.5f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeFloatRailData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_FLOATRAIL, data))
        return luno_gLunoNil;
    new ("FloatRail", 0x20000000, 0) cFloatRailNode(inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MakeSpringRailFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[70]): hangs a world instance on up to eight others as a springy rail (a new
 * SpringRail node), unless its current node is busy.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MakeSpringRailFunc(int numArgs, luno_cLunoCArg* params) {
    static tMakeSpringRailData init(0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
                                    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, -1, -1, -1, -1, -1, -1, -1, -1, 1,
                                    0.5f, 0.5f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tMakeSpringRailData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode && checkActiveNode(activeNode, ATYPE_SPRINGRAIL, data))
        return luno_gLunoNil;
    data->TorqueScale *= 0.001f;
    new ("SpringRail", 0x20000000, 0) cSpringRailNode(inst, data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AIEventFunc);
#ifdef SKIP_ASM
// World-script data that flags a world event on a rider (On Tour tAIEventData; same offsets): the block below fills
// it.
struct tAIEventData {
    int Being;                      // 0x00 [O]
    int EventId;                    // 0x04 [O]
    float Arg;                      // 0x08 [O]
    WScriptNullType null;           // 0x0C [O]

    tAIEventData() {}
    tAIEventData(int _Being, int _EventId, float _Arg, const WScriptNullType& _null = WScriptNullType())
        : Being(_Being), EventId(_EventId), Arg(_Arg), null(_null)
    {
    }
};

CHECK_SIZE(tAIEventData, 0x10);

/**
 * Script function (gLunoCFunctions[27]): flags a world event on a rider (cRider_flagEventWorld).
 *
 * Being -1 means the script's rider (cWScriptMan_TheWScriptMan->Being). Calls
 * cRider_flagEventWorld(SSXApp->Game->AI->Riders[Being], EventId, Arg); the rider slot is not checked.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AIEventFunc(int numArgs, luno_cLunoCArg* params) {
    static tAIEventData init(-1, 0, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAIEventData);
    if (data->Being == kWScriptBeing_None)
        data->Being = cWScriptMan_TheWScriptMan->Being;
    aiEvent(data->EventId, data->Being, data->Arg);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", SignalFunc);
#ifdef SKIP_ASM
// World-script data that signals an instance's node (On Tour tSignalData; same offsets): the block below fills it.
struct tSignalData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    int Signal;                     // 0x04 [O]
    float Arg;                      // 0x08 [O]
    WScriptNullType null;           // 0x0C [O]

    tSignalData() {}
    tSignalData(tResourceID _InstId, int _Signal, float _Arg, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Signal(_Signal), Arg(_Arg), null(_null)
    {
    }
};

CHECK_SIZE(tSignalData, 0x10);
/**
 * Script function (gLunoCFunctions[28]): sends a signal to a world instance's active node.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar SignalFunc(int numArgs, luno_cLunoCArg* params) {
    static tSignalData init(0xFFFFFFFF, -1, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tSignalData);
    tInstanceRecord *inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode)
        activeNode->signal(data->Signal, data->Arg);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", HideInstanceFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tHideInstanceData; same offsets) and its static defaults.
struct tHideInstanceData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tHideInstanceData() {}
    tHideInstanceData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tHideInstanceData, 0x8);
/**
 * Script function (gLunoCFunctions[29]): hides a world instance by giving it a new Hide node.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar HideInstanceFunc(int numArgs, luno_cLunoCArg* params) {
    static tHideInstanceData init(0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tHideInstanceData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst == 0)
        return luno_gLunoNil;
    cInstanceNode* activeNode = inst->m_pActiveNode;
    if (activeNode) {
        if (activeNode->isType(ATYPE_HIDE) || activeNode->isType(ATYPE_DEAD))
            return luno_gLunoNil;
        delete activeNode;
    }
    new ("Hide", 0x20000000, 0) cHideNode(inst);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", ShowInstanceFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tShowInstanceData; same offsets) and its static defaults.
struct tShowInstanceData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tShowInstanceData() {}
    tShowInstanceData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tShowInstanceData, 0x8);
/**
 * Script function (gLunoCFunctions[58]): shows a hidden world instance again by deleting its Hide node.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar ShowInstanceFunc(int numArgs, luno_cLunoCArg* params) {
    static tShowInstanceData init(0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tShowInstanceData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        cInstanceNode* activeNode = inst->m_pActiveNode;
        if (activeNode && activeNode->isType(ATYPE_HIDE))
            delete activeNode;
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", PlayAudioFunc);
#ifdef SKIP_ASM
// World-script data that plays a sound on an instance (On Tour tPlayAudioData; same offsets): the block below fills it.
struct tPlayAudioData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    unsigned int SoundId;           // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tPlayAudioData() {}
    tPlayAudioData(tResourceID _InstId, unsigned int _SoundId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), SoundId(_SoundId), null(_null)
    {
    }
};

CHECK_SIZE(tPlayAudioData, 0xC);
/**
 * Script function (gLunoCFunctions[30]): plays a world sound at a world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar PlayAudioFunc(int numArgs, luno_cLunoCArg* params) {
    static tPlayAudioData init(0xFFFFFFFF, 0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Index};
    READ_SCRIPT_ARGS(tPlayAudioData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        worldSound(inst, data->SoundId);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AttachAudioFunc);
#ifdef SKIP_ASM
// World-script data that attaches a sound to an instance (On Tour tAttachAudioData; same offsets): the block below
// fills it.
struct tAttachAudioData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    unsigned int SoundId;           // 0x04 [O]
    int Mesh;                       // 0x08 [O]
    WScriptNullType null;           // 0x0C [O]

    tAttachAudioData() {}
    tAttachAudioData(tResourceID _InstId, unsigned int _SoundId, int _Mesh,
                     const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), SoundId(_SoundId), Mesh(_Mesh), null(_null)
    {
    }
};

CHECK_SIZE(tAttachAudioData, 0x10);
/**
 * Script function (gLunoCFunctions[31]): attaches a looping sound to a world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AttachAudioFunc(int numArgs, luno_cLunoCArg* params) {
    static tAttachAudioData init(0xFFFFFFFF, 0xFFFFFFFF, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Index, eLunoVar_Int};
    READ_SCRIPT_ARGS(tAttachAudioData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        attachSound(inst, data->SoundId, data->Mesh);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", DetachAudioFunc);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_DetachSound_0260(void*, void*, int, int) __asm__("cSSXAudio_DetachSound");
// World-script data that detaches a sound from an instance (On Tour tDetachAudioData; same offsets): the block below
// fills it.
struct tDetachAudioData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    unsigned int SoundId;           // 0x04 [O]
    int Mesh;                       // 0x08 [O]
    WScriptNullType null;           // 0x0C [O]

    tDetachAudioData() {}
    tDetachAudioData(tResourceID _InstId, unsigned int _SoundId, int _Mesh,
                     const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), SoundId(_SoundId), Mesh(_Mesh), null(_null)
    {
    }
};

CHECK_SIZE(tDetachAudioData, 0x10);
/**
 * Script function (gLunoCFunctions[73]): detaches a sound from a world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar DetachAudioFunc(int numArgs, luno_cLunoCArg* params) {
    static tDetachAudioData init(0xFFFFFFFF, 0xFFFFFFFF, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Index, eLunoVar_Int};
    READ_SCRIPT_ARGS(tDetachAudioData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        int soundId = data->SoundId;
        int meshIndex = data->Mesh;
        cSSXAudio_DetachSound_0260(cAudioInterface_bxAudio(), inst, soundId, meshIndex);
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", ExpireFunc);
#ifdef SKIP_ASM
// World-script data that expires an instance's node (On Tour tExpireData; same offsets): the block below fills it.
struct tExpireData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    int Type;                       // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tExpireData() {}
    tExpireData(tResourceID _InstId, int _Type, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Type(_Type), null(_null)
    {
    }
};

CHECK_SIZE(tExpireData, 0xC);
/**
 * Script function (gLunoCFunctions[32]): expires a world instance's active node.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar ExpireFunc(int numArgs, luno_cLunoCArg* params) {
    static tExpireData init(0xFFFFFFFF, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tExpireData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode) {
        int expireType = data->Type;
        if (expireType == kExpire_Silent)
            activeNode->expire(kExpire_Silent);
        else if (expireType == kExpire_RunScript)
            activeNode->expire(kExpire_RunScript);
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", LoseFocusFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tLoseFocusData; same offsets) and its static defaults.
struct tLoseFocusData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tLoseFocusData() {}
    tLoseFocusData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tLoseFocusData, 0x8);
/**
 * Script function (gLunoCFunctions[33]): tells a world instance's active node that it lost focus.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar LoseFocusFunc(int numArgs, luno_cLunoCArg* params) {
    static tLoseFocusData init(0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tLoseFocusData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cInstanceNode *activeNode = inst->m_pActiveNode;
    if (activeNode)
        activeNode->loseFocus();
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", TransportFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tTransportData; same offsets) and its static defaults.
struct tTransportData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tTransportData() {}
    tTransportData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tTransportData, 0x8);
/**
 * Script function (gLunoCFunctions[34]): transports the script's rider to a world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar TransportFunc(int numArgs, luno_cLunoCArg* params) {
    static tTransportData init(0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tTransportData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    int k = cWScriptMan_TheWScriptMan->Being;
    if (k >= 0 && inst) {
        cInstanceNode *activeNode = inst->m_pActiveNode;
        const t4Matrix *rootTransform = (const t4Matrix*)&inst->m_fmTransform;
        if (activeNode)
            rootTransform = activeNode->getRootTransform();
        cAI *ai = SSXApp->Game->AI;
        ai->Riders[k]->transport(*rootTransform);
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", SetupMissionRiderFunc);
#ifdef SKIP_ASM
// The parameter block (tSetupMissionRiderData, names ours, shaped as the others) and its static defaults.
struct tSetupMissionRiderData {
    tResourceID InstId;             // 0x00 (name ours) tResourceID, as the others
    WScriptNullType null;           // 0x04 [O]

    tSetupMissionRiderData() {}
    tSetupMissionRiderData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tSetupMissionRiderData, 0x8);
/**
 * Script function (gLunoCFunctions[64]): sets the script's rider up for a mission at a world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar SetupMissionRiderFunc(int numArgs, luno_cLunoCArg* params) {
    static tSetupMissionRiderData init(0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tSetupMissionRiderData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    int k = cWScriptMan_TheWScriptMan->Being;
    if (k >= 0 && inst) {
        cInstanceNode *activeNode = inst->m_pActiveNode;
        const t4Matrix *rootTransform = (const t4Matrix*)&inst->m_fmTransform;
        if (activeNode)
            rootTransform = activeNode->getRootTransform();
        cAI *ai = SSXApp->Game->AI;
        ai->Riders[k]->initForMission(*rootTransform);
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RailFunc);
#ifdef SKIP_ASM
// World-script data of RailFunc (On Tour tRailData; same offsets): the block below fills it.
struct tRailData {
    tResourceID SplineId;           // 0x00 [O] tResourceID
    int Cmd;                        // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tRailData() {}
    tRailData(tResourceID _SplineId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : SplineId(_SplineId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tRailData, 0xC);

/**
 * Script function (gLunoCFunctions[35]): switches a rail (spline) on or off.
 *
 * When SplineId is not -1, Cmd kRailCmd_On switches the rail on and kRailCmd_Off off through cRailManNode_addRail (the
 * rail manager); other values do nothing.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar RailFunc(int numArgs, luno_cLunoCArg* params) {
    static tRailData init(0xFFFFFFFF, 1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tRailData);
    if (data->SplineId != tResourceID::Invalid())
        setRail(data->SplineId, data->Cmd);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", NISFunc);
#ifdef SKIP_ASM
// World-script data that queues or plays an NIS (On Tour tNISData; same offsets): the block below fills it.
struct tNISData {
    unsigned int ScriptId;          // 0x00 [O]
    int Cmd;                        // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tNISData() {}
    tNISData(unsigned int _ScriptId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : ScriptId(_ScriptId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tNISData, 0xC);
/**
 * Script function (gLunoCFunctions[36]): queues or plays an in-game cinematic (NIS) through the script engine.
 *
 * Cmd kNISCmd_QueueScript adds the NIS whose script hash is ScriptId to list 0
 * (cSSXScriptEngine_AddToNISListByScriptHashID, mode 3) and readies the list (cSSXScriptEngine_ReadyNISList);
 * kNISCmd_QueueCategory adds the NIS of script category ScriptId instead
 * (cSSXScriptEngine_AddToNISListByScriptCategory) and readies it; kNISCmd_Play plays list 0
 * (cSSXScriptEngine_PlayNISList). Other values do nothing.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar NISFunc(int numArgs, luno_cLunoCArg* params) {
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
        ScriptEngine->AddToNISListByScriptCategory(keNISList_Main, id, 3, 0, -1, -1, -1);
        ScriptEngine->ReadyNISList(keNISList_Main);
        break;
    case kNISCmd_Play:
        ScriptEngine->PlayNISList(keNISList_Main, true, false);
        break;
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CollectPoolFunc);
#ifdef SKIP_ASM
// World-script data of CollectPoolFunc (On Tour tCollectPoolData; same offsets): the block below fills it.
struct tCollectPoolData {
    unsigned int PoolId;            // 0x00 [O]
    int PoolSize;                   // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tCollectPoolData() {}
    tCollectPoolData(unsigned int _PoolId, int _PoolSize, const WScriptNullType& _null = WScriptNullType())
        : PoolId(_PoolId), PoolSize(_PoolSize), null(_null)
    {
    }
};

CHECK_SIZE(tCollectPoolData, 0xC);

/**
 * Script function (gLunoCFunctions[37]): sets up a collection pool (cWScriptMan_collectPool).
 *
 * When PoolId is not -1, cWScriptMan_collectPool(cWScriptMan_TheWScriptMan, PoolId, PoolSize) runs.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar CollectPoolFunc(int numArgs, luno_cLunoCArg* params) {
    static tCollectPoolData init(0xFFFFFFFFu, 1);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Int};
    READ_SCRIPT_ARGS(tCollectPoolData);
    if (data->PoolId != kWScriptId_None)
        collectPool(data->PoolId, data->PoolSize);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CollectInstFunc);
#ifdef SKIP_ASM
// World-script data that fills a collect pool (On Tour tCollectInstData; same offsets): the block below fills it.
struct tCollectInstData {
    unsigned int PoolId;            // 0x00 [O]
    tResourceID InstId1;            // 0x04 [O] tResourceID
    tResourceID InstId2;            // 0x08 [O] tResourceID
    tResourceID InstId3;            // 0x0C [O] tResourceID
    tResourceID InstId4;            // 0x10 [O] tResourceID
    tResourceID InstId5;            // 0x14 [O] tResourceID
    tResourceID InstId6;            // 0x18 [O] tResourceID
    tResourceID InstId7;            // 0x1C [O] tResourceID
    tResourceID InstId8;            // 0x20 [O] tResourceID
    tResourceID InstId9;            // 0x24 [O] tResourceID
    tResourceID InstId10;           // 0x28 [O] tResourceID
    tResourceID InstId11;           // 0x2C [O] tResourceID
    tResourceID InstId12;           // 0x30 [O] tResourceID
    tResourceID InstId13;           // 0x34 [O] tResourceID
    tResourceID InstId14;           // 0x38 [O] tResourceID
    tResourceID InstId15;           // 0x3C [O] tResourceID
    tResourceID InstId16;           // 0x40 [O] tResourceID
    tResourceID InstId17;           // 0x44 [O] tResourceID
    tResourceID InstId18;           // 0x48 [O] tResourceID
    tResourceID InstId19;           // 0x4C [O] tResourceID
    tResourceID InstId20;           // 0x50 [O] tResourceID
    WScriptNullType null;           // 0x54 [O]

    tCollectInstData() {}
    tCollectInstData(unsigned int _PoolId, tResourceID _InstId1, tResourceID _InstId2, tResourceID _InstId3,
                     tResourceID _InstId4, tResourceID _InstId5, tResourceID _InstId6, tResourceID _InstId7,
                     tResourceID _InstId8, tResourceID _InstId9, tResourceID _InstId10, tResourceID _InstId11,
                     tResourceID _InstId12, tResourceID _InstId13, tResourceID _InstId14, tResourceID _InstId15,
                     tResourceID _InstId16, tResourceID _InstId17, tResourceID _InstId18, tResourceID _InstId19,
                     tResourceID _InstId20, const WScriptNullType& _null = WScriptNullType())
        : PoolId(_PoolId), InstId1(_InstId1), InstId2(_InstId2), InstId3(_InstId3), InstId4(_InstId4),
          InstId5(_InstId5), InstId6(_InstId6), InstId7(_InstId7), InstId8(_InstId8), InstId9(_InstId9),
          InstId10(_InstId10), InstId11(_InstId11), InstId12(_InstId12), InstId13(_InstId13),
          InstId14(_InstId14), InstId15(_InstId15), InstId16(_InstId16), InstId17(_InstId17),
          InstId18(_InstId18), InstId19(_InstId19), InstId20(_InstId20), null(_null)
    {
    }
};

CHECK_SIZE(tCollectInstData, 0x58);
/**
 * Script function (gLunoCFunctions[38]): registers up to 20 instances with a collection pool (cWScriptMan_collectInst).
 *
 * When PoolId is not -1, cWScriptMan_collectInst(cWScriptMan_TheWScriptMan, PoolId, &InstId1, 20) runs.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar CollectInstFunc(int numArgs, luno_cLunoCArg* params) {
    static tCollectInstData init(0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
                                 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
                                 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
                                 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tCollectInstData);
    if (data->PoolId != kWScriptId_None)
        cWScriptMan_TheWScriptMan->collectInst(data->PoolId, &data->InstId1.m_uiRID, 20);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CollectFunc);
#ifdef SKIP_ASM
// World-script data of CollectFunc (On Tour tCollectData; same offsets): the block below fills it.
struct tCollectData {
    unsigned int PoolId;            // 0x00 [O]
    tResourceID InstId;             // 0x04 [O] tResourceID
    WScriptNullType null;           // 0x08 [O]

    tCollectData() {}
    tCollectData(unsigned int _PoolId, tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : PoolId(_PoolId), InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tCollectData, 0xC);
/**
 * Script command Collect: makes the script's rider collect an item; returns whether it did.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the answer as a script value
 */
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
// World-script data of MissionFunc (On Tour tMissionData; same offsets): the block below fills it.
struct tMissionData {
    unsigned int MissionId;         // 0x00 [O]
    int Cmd;                        // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tMissionData() {}
    tMissionData(unsigned int _MissionId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : MissionId(_MissionId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tMissionData, 0xC);

/**
 * Script function (gLunoCFunctions[40]): runs a mission command and returns its result (cWScriptMan_doMissionCmd).
 *
 * When MissionId is not -1, the result of cWScriptMan_doMissionCmd(cWScriptMan_TheWScriptMan, MissionId, Cmd, -1) is
 * returned as an int script value (type 1); otherwise nil.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return an int script value, or nil
 */
extern "C" luno_cLunoVar MissionFunc(int numArgs, luno_cLunoCArg* params) {
    static tMissionData init(-1, -1);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMissionData);
    if (data->MissionId != kWScriptId_None)
        return mission(data->MissionId, data->Cmd);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MovieFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tMovieData; same offsets).
struct tMovieData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    int Cmd;                        // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tMovieData() {}
    tMovieData(tResourceID _InstId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Cmd(_Cmd), null(_null)
    {
    }
};
CHECK_SIZE(tMovieData, 0xC);
/**
 * Script function (gLunoCFunctions[41]): looks up a world instance and does nothing else (a stubbed movie command).
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MovieFunc(int numArgs, luno_cLunoCArg* params) {
    static tMovieData init(0xFFFFFFFF, 1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMovieData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    movie(inst, data->Cmd);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CollectCountFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tCollectCountData; same offsets) and its static defaults.
struct tCollectCountData {
    unsigned int PoolId;            // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tCollectCountData() {}
    tCollectCountData(unsigned int _PoolId, const WScriptNullType& _null = WScriptNullType())
        : PoolId(_PoolId), null(_null)
    {
    }
};
CHECK_SIZE(tCollectCountData, 0x8);
/**
 * Script function (gLunoCFunctions[53]): returns how many items of a collection pool are collected
 * (cWScriptMan_collectCount).
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return an int script value
 */
extern "C" luno_cLunoVar CollectCountFunc(int numArgs, luno_cLunoCArg* params) {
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
// The parameter block (On Tour tAnimFrameData; same offsets) and its static defaults.
struct tAnimFrameData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tAnimFrameData() {}
    tAnimFrameData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tAnimFrameData, 0x8);
/**
 * Script function (gLunoCFunctions[54]): returns a world instance's current animation frame as a float.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the answer as a script value
 */
extern "C" luno_cLunoVar AnimFrameFunc(int numArgs, luno_cLunoCArg* params) {
    static tAnimFrameData init(0xFFFFFFFF);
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
// The parameter block (On Tour tAnimDirData; same offsets) and its static defaults.
struct tAnimDirData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tAnimDirData() {}
    tAnimDirData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tAnimDirData, 0x8);
/**
 * Script function (gLunoCFunctions[109]): returns a world instance's animation direction as an int.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the answer as a script value
 */
extern "C" luno_cLunoVar AnimDirFunc(int numArgs, luno_cLunoCArg* params) {
    static tAnimDirData init(0xFFFFFFFF);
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
// World-script data that sets an instance's frame-update event (On Tour tFrameUpdateEventData; same offsets): the block
// below fills it.
struct tFrameUpdateEventData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    float Frame;                    // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tFrameUpdateEventData() {}
    tFrameUpdateEventData(tResourceID _InstId, float _Frame, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Frame(_Frame), null(_null)
    {
    }
};

CHECK_SIZE(tFrameUpdateEventData, 0xC);
/**
 * Script function (gLunoCFunctions[55]): asks a world instance's active node whether its animation has passed a frame
 * (frameUpdateEvent).
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the answer as a script value
 */
extern "C" luno_cLunoVar FrameUpdateEventFunc(int numArgs, luno_cLunoCArg* params) {
    static tFrameUpdateEventData init(0xFFFFFFFF, -1.0f);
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
// The parameter block (On Tour tGotoTaskData; same offsets) and its static defaults.
struct tGotoTaskData {
    unsigned int TaskId;            // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tGotoTaskData() {}
    tGotoTaskData(unsigned int _TaskId, const WScriptNullType& _null = WScriptNullType())
        : TaskId(_TaskId), null(_null)
    {
    }
};
CHECK_SIZE(tGotoTaskData, 0x8);


/**
 * Script function (gLunoCFunctions[56]): makes the script's process jump to a task (cWScriptMan_gotoTask).
 *
 * Calls cWScriptMan_gotoTask(cWScriptMan_TheWScriptMan, TaskId), even for the default -1, and returns int 0 in the
 * hidden result slot self.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return int 0
 */
extern "C" luno_cLunoVar GotoTaskFunc(int numArgs, luno_cLunoCArg* params) {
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
// The parameter block (On Tour tAdvanceToTaskData; same offsets) and its static defaults.
struct tAdvanceToTaskData {
    unsigned int TaskId;            // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tAdvanceToTaskData() {}
    tAdvanceToTaskData(unsigned int _TaskId, const WScriptNullType& _null = WScriptNullType())
        : TaskId(_TaskId), null(_null)
    {
    }
};
CHECK_SIZE(tAdvanceToTaskData, 0x8);


/**
 * Script function (gLunoCFunctions[57]): advances the script's process to a task (cWScriptMan_advanceToTask).
 *
 * Calls cWScriptMan_advanceToTask(cWScriptMan_TheWScriptMan, TaskId), even for the default -1, and returns int 0 in the
 * hidden result slot self.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return int 0
 */
extern "C" luno_cLunoVar AdvanceToTaskFunc(int numArgs, luno_cLunoCArg* params) {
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
// The parameter block (On Tour tRiderInVolumeData; same offsets) and its static defaults.
struct tRiderInVolumeData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tRiderInVolumeData() {}
    tRiderInVolumeData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tRiderInVolumeData, 0x8);
/**
 * Script function (gLunoCFunctions[65]): returns whether the script's rider has the world instance in its list of
 * visited ids.
 *
 * The rider slot is not checked for -1 or an empty entry.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return int 1 or 0
 */
extern "C" luno_cLunoVar RiderInVolumeFunc(int numArgs, luno_cLunoCArg* params) {
    static tRiderInVolumeData init(0xFFFFFFFF);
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
// The parameter block (On Tour tSetGamePathData; same offsets) and its static defaults.
struct tSetGamePathData {
    int Path;                       // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tSetGamePathData() {}
    tSetGamePathData(int _Path, const WScriptNullType& _null = WScriptNullType())
        : Path(_Path), null(_null)
    {
    }
};
CHECK_SIZE(tSetGamePathData, 0x8);
extern "C" void setGamePath_1F48(int) __asm__("setGamePath");


/**
 * Script function (gLunoCFunctions[66]): does nothing in effect: it hands Path to the empty stub setGamePath.
 *
 * Calls setGamePath(Path), which has an empty body in this build, so the game path is not changed.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar SetGamePathFunc(int numArgs, luno_cLunoCArg* params) {
    static tSetGamePathData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tSetGamePathData);
    setGamePath_1F48(data->Path);
    return luno_gLunoNil;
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

// World-script data that sets a game mode (On Tour tSetGameModeData; same offsets): the block below fills it.
struct tSetGameModeData {
    int Mode;                       // 0x00 [O]
    int Cmd;                        // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tSetGameModeData() {}
    tSetGameModeData(int _Mode, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : Mode(_Mode), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tSetGameModeData, 0xC);
/**
 * Script command SetGameMode: switches the section manager to a game mode, failing the running mission first.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar SetGameModeFunc(int numArgs, luno_cLunoCArg* params) {
    static tSetGameModeData init(-1, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tSetGameModeData);
    if (riderIsHuman(cWScriptMan_TheWScriptMan->Being))
        setGameMode(data->Mode, data->Cmd);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", SectionFunc);
#ifdef SKIP_ASM
// EA's takes no being: it is here for the PC's hook.
static inline void sectionCommand(int being, int location, int cmd, int mode)
{
    int sectionMode = 0;
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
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
        cAudioInterface_bxAudio()->BeginScriptedDJLine();
        break;
    case kSectionCmd_UserSelect:
        SSXApp->Game->setState(kGFSM_UserSelect, 0, 0);
        break;
    case kSectionCmd_SkySwap:
        sectionMan->m_bTriggerSkySwap = 1;
        break;
    }
}

// From peak3project's fork (github.com/peak3project/ssx3).
// World-script data of SectionFunc (On Tour tSectionData; same offsets): the block below fills it.
struct tSectionData {
    int Location;                   // 0x00 [O]
    int Cmd;                        // 0x04 [O]
    int Mode;                       // 0x08 [O]
    WScriptNullType null;           // 0x0C [O]

    tSectionData() {}
    tSectionData(int _Location, int _Cmd, int _Mode, const WScriptNullType& _null = WScriptNullType())
        : Location(_Location), Cmd(_Cmd), Mode(_Mode), null(_null)
    {
    }
};

CHECK_SIZE(tSectionData, 0x10);


/**
 * Script command Section: loads or activates a location's world sections, or switches the game state.
 *
 * The view types SetGameModeFunc_sectionModeTable as strings (name) and the location as a hash, but the table is the eSectionManMode one that
 * SetGameModeFunc reads as ints, and the value is the location ID.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar SectionFunc(int numArgs, luno_cLunoCArg* params)
{
    static tSectionData init(-1, -1, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tSectionData);
    int being = cWScriptMan_TheWScriptMan->Being;
    if (riderIsHuman(being))
        sectionCommand(being, data->Location, data->Cmd, data->Mode);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RemoveModifierFunc);
#ifdef SKIP_ASM
// World-script data of RemoveModifierFunc (On Tour tRemoveModifierData; same offsets): the block below fills it.
struct tRemoveModifierData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    int Type;                       // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tRemoveModifierData() {}
    tRemoveModifierData(tResourceID _InstId, int _Type, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Type(_Type), null(_null)
    {
    }
};

CHECK_SIZE(tRemoveModifierData, 0xC);
/**
 * Script function (gLunoCFunctions[69]): removes a modifier (effect fade or halo) from a moving world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar RemoveModifierFunc(int numArgs, luno_cLunoCArg* params) {
    static tRemoveModifierData init(0xFFFFFFFF, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tRemoveModifierData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        cInstanceNode *activeNode = inst->m_pActiveNode;
        int mode = data->Type;
        if (activeNode) {
            if (activeNode->isMoveNode()) {
                cMoveNode *moveNode = (cMoveNode*)inst->m_pActiveNode;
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
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", IsGamePathFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tIsGamePathData; same offsets).
struct tIsGamePathData {
    int Path;                       // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tIsGamePathData() {}
    tIsGamePathData(int _Path, const WScriptNullType& _null = WScriptNullType()) : Path(_Path), null(_null) {}
};
CHECK_SIZE(tIsGamePathData, 0x8);
/**
 * Script function (gLunoCFunctions[42]): returns whether the game is on a given game path.
 *
 * Stores isGamePath(Path) (1 when the race DB's cGamePath matches) in @p ret as an int script value.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the answer as a script value
 */
extern "C" luno_cLunoVar IsGamePathFunc(int numArgs, luno_cLunoCArg* params) {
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
// The parameter block (On Tour tIsGameModeData; same offsets).
struct tIsGameModeData {
    int Mode;                       // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tIsGameModeData() {}
    tIsGameModeData(int _Mode, const WScriptNullType& _null = WScriptNullType()) : Mode(_Mode), null(_null) {}
};
CHECK_SIZE(tIsGameModeData, 0x8);
/**
 * Script function (gLunoCFunctions[43]): returns whether the game is in a given game mode.
 *
 * Stores isGameMode(Mode) (1 when the race DB's cGameMode matches) in @p ret as an int script value.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the answer as a script value
 */
extern "C" luno_cLunoVar IsGameModeFunc(int numArgs, luno_cLunoCArg* params) {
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
// The parameter block (On Tour tIsGameEventData; same offsets).
struct tIsGameEventData {
    int Event;                      // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tIsGameEventData() {}
    tIsGameEventData(int _Event, const WScriptNullType& _null = WScriptNullType()) : Event(_Event), null(_null) {}
};
CHECK_SIZE(tIsGameEventData, 0x8);
/**
 * Script function (gLunoCFunctions[108]): returns whether the game is running a given game event.
 *
 * Stores isGameEvent(Event) (1 when the race DB's cGameEvent matches) in @p ret as an int script value. It sits at
 * table index 108, after the On Tour-era entries.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the answer as a script value
 */
extern "C" luno_cLunoVar IsGameEventFunc(int numArgs, luno_cLunoCArg* params) {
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

// The parameter block (On Tour tSetCurrentInstanceData; same offsets) and its static defaults.
struct tSetCurrentInstanceData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tSetCurrentInstanceData() {}
    tSetCurrentInstanceData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tSetCurrentInstanceData, 0x8);
/**
 * Script function (gLunoCFunctions[44]): makes a world instance the script's current instance.
 *
 * Sets cWScriptMan_TheWScriptMan->Inst to the instance InstId names (its low byte picks a world-cache section, the rest
 * an instance in it), or to 0 when it is not found. -1 is not special here: it looks in section 0xFF.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar SetCurrentInstanceFunc(int numArgs, luno_cLunoCArg* params) {
    static tSetCurrentInstanceData init(0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tSetCurrentInstanceData);
    setInstId(data->InstId);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", ProcessFunc);
#ifdef SKIP_ASM
// World-script data of ProcessFunc (On Tour tProcessData; same offsets): the block below fills it.
struct tProcessData {
    unsigned int ProcessId;         // 0x00 [O]
    int Cmd;                        // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tProcessData() {}
    tProcessData(unsigned int _ProcessId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : ProcessId(_ProcessId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tProcessData, 0xC);

/**
 * Script function (gLunoCFunctions[45]): sends a command to a script process (cWScriptMan_doProcessCmd).
 *
 * Calls cWScriptMan_doProcessCmd(cWScriptMan_TheWScriptMan, ProcessId, Cmd): -1 is the current process; Cmd 1 starts
 * it, 0 stops it, 2 ends its task, 18 ends it.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar ProcessFunc(int numArgs, luno_cLunoCArg* params) {
    static tProcessData init(-1, 0);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Int};
    READ_SCRIPT_ARGS(tProcessData);
    process(data->ProcessId, data->Cmd);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", EndMissionFunc);
#ifdef SKIP_ASM

extern "C" void cWScriptMan_doMissionCmd(cWScriptMan*, int, int, int);
// The parameter block (On Tour tEndMissionData; same offsets) and its static defaults.
struct tEndMissionData {
    unsigned int MissionId;         // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tEndMissionData() {}
    tEndMissionData(unsigned int _MissionId, const WScriptNullType& _null = WScriptNullType())
        : MissionId(_MissionId), null(_null)
    {
    }
};
CHECK_SIZE(tEndMissionData, 0x8);
/**
 * Script function (gLunoCFunctions[51]): ends a mission (mission command 0).
 *
 * Calls cWScriptMan_doMissionCmd(cWScriptMan_TheWScriptMan, MissionId, 0, -1); -1 is the current mission.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar EndMissionFunc(int numArgs, luno_cLunoCArg* params) {
    static tEndMissionData init(-1);
    static eLunoVarType types[] = {eLunoVar_Index};
    READ_SCRIPT_ARGS(tEndMissionData);
    cWScriptMan_doMissionCmd(cWScriptMan_TheWScriptMan, data->MissionId, 0, -1);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", EndProcessFunc);
#ifdef SKIP_ASM

// The parameter block (On Tour tEndProcessData; same offsets) and its static defaults.
struct tEndProcessData {
    unsigned int ProcessId;         // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tEndProcessData() {}
    tEndProcessData(unsigned int _ProcessId, const WScriptNullType& _null = WScriptNullType())
        : ProcessId(_ProcessId), null(_null)
    {
    }
};
CHECK_SIZE(tEndProcessData, 0x8);
/**
 * Script function (gLunoCFunctions[46]): stops a script process (process command 0).
 *
 * Calls cWScriptMan_doProcessCmd(cWScriptMan_TheWScriptMan, ProcessId, 0); -1 is the current process.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar EndProcessFunc(int numArgs, luno_cLunoCArg* params) {
    static tEndProcessData init(-1);
    static eLunoVarType types[] = {eLunoVar_Index};
    READ_SCRIPT_ARGS(tEndProcessData);
    cWScriptMan_TheWScriptMan->doProcessCmd(data->ProcessId, 0);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", EndTaskFunc);
#ifdef SKIP_ASM

// The parameter block (On Tour tEndTaskData; same offsets) and its static defaults.
struct tEndTaskData {
    unsigned int ProcessId;         // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tEndTaskData() {}
    tEndTaskData(unsigned int _ProcessId, const WScriptNullType& _null = WScriptNullType())
        : ProcessId(_ProcessId), null(_null)
    {
    }
};
CHECK_SIZE(tEndTaskData, 0x8);
/**
 * Script function (gLunoCFunctions[47]): ends a script process's current task (process command 2).
 *
 * Calls cWScriptMan_doProcessCmd(cWScriptMan_TheWScriptMan, ProcessId, 2); -1 is the current process.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar EndTaskFunc(int numArgs, luno_cLunoCArg* params) {
    static tEndTaskData init(-1);
    static eLunoVarType types[] = {eLunoVar_Index};
    READ_SCRIPT_ARGS(tEndTaskData);
    cWScriptMan_TheWScriptMan->doProcessCmd(data->ProcessId, 2);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderActionFunc);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// The parameter block (On Tour tRiderActionData; same offsets) and its static defaults.
struct tRiderActionData {
    int Type;                       // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tRiderActionData() {}
    tRiderActionData(int _Type, const WScriptNullType& _null = WScriptNullType())
        : Type(_Type), null(_null)
    {
    }
};
CHECK_SIZE(tRiderActionData, 0x8);
/**
 * Script function (gLunoCFunctions[50]): answers a rider-action question about the script's rider
 * (cRider_getMissionInt).
 *
 * Cmd/Type (eScriptRiderQuery) is mapped to the cRider_getMissionInt query (eMissionQuery) of the same name (0
 * ground kMQ_Ground, 1 air, 2 railslide, 3 wipeout, 4 reset, 5-7 grab/tweak/uber held, 8 TotalStylePoints, 9
 * TotalPoints, 10 and 11 nose and tail press, 12 boosting, 13-17 stall ... NumLastSecondLanding, 18 punching); any
 * other value gives 0. The answer for the script's rider
 * (SSXApp->Game->AI->Riders[cWScriptMan_TheWScriptMan->Being]) is returned as an int in the hidden result slot self.
 * RiderMetricFunc does the same.
 *
 * The rider slot is not checked for -1 or an empty entry.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the int answer
 */
// Script call: maps the script condition id to a rider condition and returns whether the current rider meets it.
extern "C" luno_cLunoVar RiderActionFunc(int numArgs, luno_cLunoCArg* params) {
    static tRiderActionData init(0);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tRiderActionData);
    return getRiderInt(cWScriptMan_TheWScriptMan->Being, data->Type);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", HasActiveObjectFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[52]): returns whether a world instance has an active node.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the answer as a script value
 */
extern "C" luno_cLunoVar HasActiveObjectFunc(int numArgs, luno_cLunoCArg* params) {
    static tMovieData init(0xFFFFFFFF, 1);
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
/**
 * Script function (gLunoCFunctions[59]): returns how far the script's rider moves per frame.
 *
 * Takes no script arguments. The float result is the length of the velocity (cRider virtual getVelocity) of the
 * script's rider (SSXApp->Game->AI->Riders[cWScriptMan_TheWScriptMan->Being]) times the frame time
 * (SSXApp->TimerPeriod), stored in the hidden result slot self.
 *
 * The rider slot is not checked for -1 or an empty entry.
 *
 * @param numArgs  the number of script arguments (none are read)
 * @param params  the script arguments
 * @return self
 */
extern "C" luno_cLunoVar RiderDistanceFunc(int numArgs, luno_cLunoCArg* params) {
    return getDistance();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderSpeedFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[60]): returns the script's rider's speed.
 *
 * Takes no script arguments. The float result is the length of the velocity (cRider virtual getVelocity) of the
 * script's rider (SSXApp->Game->AI->Riders[cWScriptMan_TheWScriptMan->Being]), stored in the hidden result slot self.
 *
 * The rider slot is not checked for -1 or an empty entry.
 *
 * @param numArgs  the number of script arguments (none are read)
 * @param params  the script arguments
 * @return self
 */
extern "C" luno_cLunoVar RiderSpeedFunc(int numArgs, luno_cLunoCArg* params) {
    return getSpeed();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CurrentInstanceFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[61]): returns the id of the script's current instance.
 *
 * Takes no script arguments. The int result stored in @p ret is the resource id (m_RID) of
 * cWScriptMan_TheWScriptMan->Inst, or -1 when there is none.
 *
 * @param ret  the result slot
 * @param numArgs  the number of script arguments (none are read)
 * @param params  the script arguments
 * @return the answer as a script value
 */
extern "C" luno_cLunoVar CurrentInstanceFunc(int numArgs, luno_cLunoCArg* params) {
    return getCurrentInstance();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CurrentTaskFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[62]): returns the id of the running task of the current script process.
 *
 * Takes no script arguments. The result is cWScriptProcess_getRunningTaskId on
 * cWScriptMan_TheWScriptMan->CurrentProcess, or -1 without a process, stored as an index script value (type 3) in the
 * hidden result slot self.
 *
 * @param numArgs  the number of script arguments (none are read)
 * @param params  the script arguments
 * @return self
 */
extern "C" luno_cLunoVar CurrentTaskFunc(int numArgs, luno_cLunoCArg* params) {
    return getCurrentTask();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CurrentRailFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[63]): returns the rail the script's rider is grinding.
 *
 * Takes no script arguments. When the script's rider (SSXApp->Game->AI->Riders[cWScriptMan_TheWScriptMan->Being])
 * railslides (cRider_getMissionInt query 4), the int result is the rail spline id of its rider handler
 * (mRiderHandler->SplineID); otherwise -1. It is stored in the hidden result slot self.
 *
 * The rider slot is not checked for -1 or an empty entry.
 *
 * @param numArgs  the number of script arguments (none are read)
 * @param params  the script arguments
 * @return self
 */
extern "C" luno_cLunoVar CurrentRailFunc(int numArgs, luno_cLunoCArg* params) {
    return getCurrentRail();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AIRandomFunc);
#ifdef SKIP_ASM
// World-script data of AIRandomFunc (On Tour tAIRandomData; same offsets): the block below fills it.
struct tAIRandomData {
    float Lo;                       // 0x00 [O]
    float Hi;                       // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tAIRandomData() {}
    tAIRandomData(float _Lo, float _Hi, const WScriptNullType& _null = WScriptNullType())
        : Lo(_Lo), Hi(_Hi), null(_null)
    {
    }
};
CHECK_SIZE(tAIRandomData, 0xC);
/**
 * Script function (gLunoCFunctions[77]): returns a random float between two bounds (AIrandf).
 *
 * Returns AIrandf(Lo, Hi) as a float script value in the hidden result slot self.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the random float
 */
extern "C" luno_cLunoVar AIRandomFunc(int numArgs, luno_cLunoCArg* params) {
    static tAIRandomData init(0.0f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAIRandomData);
    return AIrandf(data->Lo, data->Hi);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CurrentTrickFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tCurrentTrickData; same offsets) and its static defaults.
struct tCurrentTrickData {
    int Cmd;                        // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tCurrentTrickData() {}
    tCurrentTrickData(int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : Cmd(_Cmd), null(_null)
    {
    }
};
CHECK_SIZE(tCurrentTrickData, 0x8);


/**
 * Script function (gLunoCFunctions[78]): returns a field of the current trick definition (cWScriptMan_getCurrentTrick).
 *
 * Returns cWScriptMan_getCurrentTrick(cWScriptMan_TheWScriptMan, Being, Cmd), field Cmd of cWScriptMan::TrickDef (0 for
 * the default -1), as an int in the hidden result slot self.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the field value
 */
extern "C" luno_cLunoVar CurrentTrickFunc(int numArgs, luno_cLunoCArg* params) {
    static tCurrentTrickData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tCurrentTrickData);
    return luno_cLunoVar(cWScriptMan_TheWScriptMan->getCurrentTrick(cWScriptMan_TheWScriptMan->Being, data->Cmd));
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderMetricFunc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The parameter block (On Tour tRiderMetricData; same offsets) and its static defaults.
struct tRiderMetricData {
    int Cmd;                        // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tRiderMetricData() {}
    tRiderMetricData(int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : Cmd(_Cmd), null(_null)
    {
    }
};
CHECK_SIZE(tRiderMetricData, 0x8);


/**
 * Script function (gLunoCFunctions[79]): answers a rider-metric question about the script's rider
 * (cRider_getMissionInt).
 *
 * Cmd/Type (eScriptRiderQuery) is mapped to the cRider_getMissionInt query (eMissionQuery) of the same name (0
 * ground kMQ_Ground, 1 air, 2 railslide, 3 wipeout, 4 reset, 5-7 grab/tweak/uber held, 8 TotalStylePoints, 9
 * TotalPoints, 10 and 11 nose and tail press, 12 boosting, 13-17 stall ... NumLastSecondLanding, 18 punching); any
 * other value gives 0. The answer for the script's rider
 * (SSXApp->Game->AI->Riders[cWScriptMan_TheWScriptMan->Being]) is returned as an int in the hidden result slot self.
 * Same body as RiderActionFunc.
 *
 * The rider slot is not checked for -1 or an empty entry.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the int answer
 */
extern "C" luno_cLunoVar RiderMetricFunc(int numArgs, luno_cLunoCArg* params) {
    static tRiderMetricData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tRiderMetricData);
    return getRiderInt(cWScriptMan_TheWScriptMan->Being, data->Cmd);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", Crowd3dFunc);
#ifdef SKIP_ASM
extern int TheCrowdMan3d_39F0 __asm__("TheCrowdMan3d");
extern "C" void cCrowdMan3d_removeMember_39F0(int, int) __asm__("cCrowdMan3d_removeMember");
// World-script data that joins or leaves a 3D crowd (On Tour tCrowd3dData; same offsets): the block below fills it.
struct tCrowd3dData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    int Cmd;                        // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tCrowd3dData() {}
    tCrowd3dData(tResourceID _InstId, int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tCrowd3dData, 0xC);
/**
 * Script function (gLunoCFunctions[80]): adds a world instance to, or removes it from, its 3D crowd.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar Crowd3dFunc(int numArgs, luno_cLunoCArg* params) {
    static tCrowd3dData init(0xFFFFFFFF, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tCrowd3dData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        int crowdCmd = data->Cmd;
        int w = inst->m_RID;
        if (crowdCmd == kCrowd3dCmd_Join)
            func_00343C60(TheCrowdMan3d_39F0, w);
        else if (crowdCmd == kCrowd3dCmd_Leave)
            cCrowdMan3d_removeMember_39F0(TheCrowdMan3d_39F0, w);
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", Crowd2dFunc);
#ifdef SKIP_ASM
// World-script data of Crowd2dFunc (On Tour tCrowd2dData; same offsets): the block below fills it.
struct tCrowd2dData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    int Cmd;                        // 0x04 [O]
    int Mesh;                       // 0x08 [O]
    int Context;                    // 0x0C [O]
    WScriptNullType null;           // 0x10 [O]

    tCrowd2dData() {}
    tCrowd2dData(tResourceID _InstId, int _Cmd, int _Mesh, int _Context,
                 const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Cmd(_Cmd), Mesh(_Mesh), Context(_Context), null(_null)
    {
    }
};

CHECK_SIZE(tCrowd2dData, 0x14);
extern int TheCrowdMan2d_3BA0 __asm__("TheCrowdMan2d");
extern "C" void cCrowdMan2d_attachBoneToCrowdPose_3BA0(int, unsigned, int, int) __asm__("cCrowdMan2d_attachBoneToCrowdPose");
extern "C" void cCrowdMan2d_addQuad_3BA0(int, unsigned, int, int) __asm__("cCrowdMan2d_addQuad");
extern "C" void cCrowdMan2d_removeQuad_3BA0(int, unsigned, int, int) __asm__("cCrowdMan2d_removeQuad");
/**
 * Script function (gLunoCFunctions[88]): runs a 2D-crowd command on a world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar Crowd2dFunc(int numArgs, luno_cLunoCArg* params) {
    static tCrowd2dData init(0xFFFFFFFF, -1, 0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tCrowd2dData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        int mode = data->Cmd;
        int meshIndex = data->Mesh;
        int contextIndex = data->Context;
        unsigned instId = inst->m_RID;
        if (mode == kCrowd2dCmd_Attach)
            cCrowdMan2d_attachBoneToCrowdPose_3BA0(TheCrowdMan2d_3BA0, instId, meshIndex, contextIndex);
        else if (mode == kCrowd2dCmd_Ignored) {
        } else if (mode == kCrowd2dCmd_AddQuad)
            cCrowdMan2d_addQuad_3BA0(TheCrowdMan2d_3BA0, instId, meshIndex, contextIndex);
        else if (mode == kCrowd2dCmd_RemoveQuad)
            cCrowdMan2d_removeQuad_3BA0(TheCrowdMan2d_3BA0, instId, meshIndex, contextIndex);
    }
    return luno_gLunoNil;
}
#endif

/**
 * Does nothing (an empty function).
 *
 * SetGamePathFunc, the script command that takes a game path, calls it with the path, so setting the game path from a
 * script has no effect in this build.
 */
extern "C" void setGamePath(void) {
}

//100%
INCLUDE_ASM("wscript/wscriptfunc", isGamePath);
#ifdef SKIP_ASM
extern const int isGamePath_map[]; // the race setup's value for each of the script's
/**
 * Returns whether script game path @p i is the current game path.
 *
 * For @p i below 4 it maps @p i through isGamePath_map (0, 1, 2, 0) and compares it with the race DB's cGamePath
 * (newRace.cGamePath); 4 and above give false. The cBE_getInterface call before it has no effect on the result.
 *
 * @param i  the script game path (0-3)
 * @return true when it matches
 */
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
extern const int isGameMode_map[]; // the race setup's value for each of the script's
/**
 * Returns whether script game mode @p i is the current game mode.
 *
 * For @p i below 8 it maps @p i through isGameMode_map (0-6, then 0) and compares it with the race DB's cGameMode
 * (newRace.cGameMode); 8 and above give false. The cBE_getInterface call before it has no effect on the result.
 *
 * @param i  the script game mode (0-7)
 * @return true when it matches
 */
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
extern const int isGameEvent_map[]; // the race setup's value for each of the script's
/**
 * Returns whether script game event @p i is the current game event.
 *
 * For @p i below 15 it maps @p i through isGameEvent_map (0-13, then 0) and compares it with the race DB's cGameEvent
 * (newRace.cGameEvent); 15 and above give false. The cBE_getInterface call before it has no effect on the result.
 *
 * @param i  the script game event (0-14)
 * @return true when it matches
 */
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
/**
 * Script function (gLunoCFunctions[72]): returns whether the script's rider is human.
 *
 * Takes no script arguments. The int result in the hidden result slot self is 1 when cWScriptMan_TheWScriptMan->Being
 * is not -1 and that rider (SSXApp->Game->AI->Riders[Being]) is not a computer rider (cRider virtual isComputer), else
 * 0.
 *
 * @param numArgs  the number of script arguments (none are read)
 * @param params  the script arguments
 * @return self
 */
extern "C" luno_cLunoVar RiderIsHumanFunc(int numArgs, luno_cLunoCArg* params) {
    if (riderIsHuman(cWScriptMan_TheWScriptMan->Being))
        return 1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderInTunnelFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[74]): marks the script's rider as being in a tunnel.
 *
 * Takes no script arguments. When cWScriptMan_TheWScriptMan->Being is not -1, sets that rider's InTunnel (the word
 * cRider_setInTunnel and cRider_isInTunnel use) to 1. cRider_updateSplit1 clears it again.
 *
 * @param numArgs  the number of script arguments (none are read)
 * @param params  the script arguments
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar RiderInTunnelFunc(int numArgs, luno_cLunoCArg* params) {
    riderInTunnel(cWScriptMan_TheWScriptMan->Being);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", UpdateDisplayPointsFunc);
#ifdef SKIP_ASM
// World-script data of UpdateDisplayPointsFunc (On Tour tUpdateDisplayPointsData; same offsets): the block below fills
// it.
struct tUpdateDisplayPointsData {
    int Points;                     // 0x00 [O]
    int Goal;                       // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tUpdateDisplayPointsData() {}
    tUpdateDisplayPointsData(int _Points, int _Goal, const WScriptNullType& _null = WScriptNullType())
        : Points(_Points), Goal(_Goal), null(_null)
    {
    }
};

CHECK_SIZE(tUpdateDisplayPointsData, 0xC);

/**
 * Script function (gLunoCFunctions[98]): shows the mission points display with a value and a goal.
 *
 * Calls cWScriptMan_updateMissionPoints(cWScriptMan_TheWScriptMan, Points, Goal), which sets MissionPointsEnable,
 * MissionPoints and MissionPointsGoal.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar UpdateDisplayPointsFunc(int numArgs, luno_cLunoCArg* params) {
    static tUpdateDisplayPointsData init(0, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tUpdateDisplayPointsData);
    cWScriptMan_TheWScriptMan->updateMissionPoints(data->Points, data->Goal);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", UpdateDisplayCountFunc);
#ifdef SKIP_ASM
// World-script data of UpdateDisplayCountFunc (On Tour tUpdateDisplayCountData; same offsets): the block below fills
// it.
struct tUpdateDisplayCountData {
    int Count;                      // 0x00 [O]
    int Max;                        // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tUpdateDisplayCountData() {}
    tUpdateDisplayCountData(int _Count, int _Max, const WScriptNullType& _null = WScriptNullType())
        : Count(_Count), Max(_Max), null(_null)
    {
    }
};

CHECK_SIZE(tUpdateDisplayCountData, 0xC);

/**
 * Script function (gLunoCFunctions[75]): shows the mission count display with a count and a maximum.
 *
 * Calls cWScriptMan_updateMissionCount(cWScriptMan_TheWScriptMan, Count, Max), which sets MissionCountEnable,
 * MissionCount and MissionCountMax.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar UpdateDisplayCountFunc(int numArgs, luno_cLunoCArg* params) {
    static tUpdateDisplayCountData init(0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tUpdateDisplayCountData);
    cWScriptMan_TheWScriptMan->updateMissionCount(data->Count, data->Max);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", UpdateDisplayTicksFunc);
#ifdef SKIP_ASM
// World-script data of UpdateDisplayTicksFunc (On Tour tUpdateDisplayTicksData; same offsets): the block below fills
// it.
struct tUpdateDisplayTicksData {
    int Ticks;                      // 0x00 [O]
    int Dir;                        // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tUpdateDisplayTicksData() {}
    tUpdateDisplayTicksData(int _Ticks, int _Dir, const WScriptNullType& _null = WScriptNullType())
        : Ticks(_Ticks), Dir(_Dir), null(_null)
    {
    }
};

CHECK_SIZE(tUpdateDisplayTicksData, 0xC);

/**
 * Script function (gLunoCFunctions[76]): shows the mission clock with a tick count and a direction.
 *
 * Calls cWScriptMan_updateMissionTicks(cWScriptMan_TheWScriptMan, Ticks, Dir), which sets MissionTicksEnable,
 * MissionTicks and MissionTicksDir.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar UpdateDisplayTicksFunc(int numArgs, luno_cLunoCArg* params) {
    static tUpdateDisplayTicksData init(0, -1);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tUpdateDisplayTicksData);
    cWScriptMan_TheWScriptMan->updateMissionTicks(data->Ticks, data->Dir);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", UpdateDisplayHeightFunc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// The parameter block (On Tour tUpdateDisplayHeightData; same offsets) and its static defaults.
struct tUpdateDisplayHeightData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tUpdateDisplayHeightData() {}
    tUpdateDisplayHeightData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tUpdateDisplayHeightData, 0x8);
/**
 * Script function (gLunoCFunctions[81]): shows the mission height display for the script's rider above a world
 * instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar UpdateDisplayHeightFunc(int numArgs, luno_cLunoCArg* params) {
    static tUpdateDisplayHeightData init(0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tUpdateDisplayHeightData);
    int being = getTheWScriptMan()->Being;
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getTheWScriptMan()->Inst
            : getInstance(data->InstId);
    if (inst)
        getTheWScriptMan()->updateMissionHeight(being, inst);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", PassthroughGateFunc);
#ifdef SKIP_ASM

// The parameter block (On Tour tPassthroughGateData; same offsets) and its static defaults.
struct tPassthroughGateData {
    int GateId;                     // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tPassthroughGateData() {}
    tPassthroughGateData(int _GateId, const WScriptNullType& _null = WScriptNullType())
        : GateId(_GateId), null(_null)
    {
    }
};
CHECK_SIZE(tPassthroughGateData, 0x8);
/**
 * Script function (gLunoCFunctions[82]): reports that the script's rider passed a gate.
 *
 * Calls cGameModeMan_riderGateHit(SSXApp->GameModeMan, cWScriptMan_TheWScriptMan->Being, GateId), which forwards it to
 * the current game-mode handler.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar PassthroughGateFunc(int numArgs, luno_cLunoCArg* params) {
    static tPassthroughGateData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tPassthroughGateData);
    int beingIndex = cWScriptMan_TheWScriptMan->Being;
    SSXApp->GameModeMan->riderGateHit(beingIndex, data->GateId);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", UpdateDisplayTrickFunc);
#ifdef SKIP_ASM
// PORT: 64-bit bitfield container (unsigned long is 8 bytes on the EE).
// World-script data that names the mission's current trick (On Tour tUpdateDisplayTrickData; same offsets): the
// block below fills it.
struct tUpdateDisplayTrickData {
    int Rail;                       // 0x00 [O]
    int RailSpin;                   // 0x04 [O]
    int TakeOff;                    // 0x08 [O]
    int Orient;                     // 0x0C [O]
    int Spin;                       // 0x10 [O]
    int Reps;                       // 0x14 [O]
    int Flip;                       // 0x18 [O]
    int Special;                    // 0x1C [O]
    int PostSpin;                   // 0x20 [O]
    int UberGrind;                  // 0x24 [O]
    int Grab;                       // 0x28 [O]
    int ToLate;                     // 0x2C [O]
    int LateGrab;                   // 0x30 [O]
    int HandPlant;                  // 0x34 [O]
    int Land;                       // 0x38 [O]
    int Press;                      // 0x3C [O]
    WScriptNullType null;           // 0x40 [O]

    tUpdateDisplayTrickData() {}
    tUpdateDisplayTrickData(int _Rail, int _RailSpin, int _TakeOff, int _Orient, int _Spin, int _Reps, int _Flip,
                            int _Special, int _PostSpin, int _UberGrind, int _Grab, int _ToLate, int _LateGrab,
                            int _HandPlant, int _Land, int _Press,
                            const WScriptNullType& _null = WScriptNullType())
        : Rail(_Rail), RailSpin(_RailSpin), TakeOff(_TakeOff), Orient(_Orient), Spin(_Spin), Reps(_Reps),
          Flip(_Flip), Special(_Special), PostSpin(_PostSpin), UberGrind(_UberGrind), Grab(_Grab),
          ToLate(_ToLate), LateGrab(_LateGrab), HandPlant(_HandPlant), Land(_Land), Press(_Press), null(_null)
    {
    }
};

CHECK_SIZE(tUpdateDisplayTrickData, 0x44);
/**
 * Script function (gLunoCFunctions[83]): shows the mission trick display for a trick built from script arguments.
 *
 * Packs the 16 values into an 8-byte trick definition (bit fields; Land and Press are stored in the opposite order of
 * the block) and passes it to cWScriptMan_updateMissionTrick, which sets MissionTrickEnable and MissionTrick.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar UpdateDisplayTrickFunc(int numArgs, luno_cLunoCArg* params) {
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
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddFadeFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[84]): adds a fade modifier to a moving world instance.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddFadeFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddFadeData init(0xFFFFFFFF, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddFadeData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
    if (activeNode == 0)
        return luno_gLunoNil;
    if (activeNode->isMoveNode())
        activeNode->addFade(data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", ReplayFunc);
#ifdef SKIP_ASM

// The parameter block (On Tour tReplayData; same offsets) and its static defaults.
struct tReplayData {
    int Cmd;                        // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tReplayData() {}
    tReplayData(int _Cmd, const WScriptNullType& _null = WScriptNullType())
        : Cmd(_Cmd), null(_null)
    {
    }
};
CHECK_SIZE(tReplayData, 0x8);
/**
 * Script function (gLunoCFunctions[85]): records a world-script event in the replay.
 *
 * Calls cReplay_eventWScript(SSXApp->Game->Replay, cWScriptMan_TheWScriptMan->Being, Cmd).
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar ReplayFunc(int numArgs, luno_cLunoCArg* params) {
    static tReplayData init(-1);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tReplayData);
    replayCmd(cWScriptMan_TheWScriptMan->Being, data->Cmd);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", RiderHeightFunc);
#ifdef SKIP_ASM
// The parameter block (as the others; its name is ours).
struct tRiderHeightData {
    tResourceID InstId;             // 0x00 (name ours) tResourceID, as the others
    WScriptNullType null;           // 0x04

    tRiderHeightData() {}
    tRiderHeightData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tRiderHeightData, 0x8);
/**
 * Script function (gLunoCFunctions[86]): returns how high the script's rider is above a world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the height difference
 */
extern "C" luno_cLunoVar RiderHeightFunc(int numArgs, luno_cLunoCArg* params) {
    static tRiderHeightData init(0xFFFFFFFF);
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
/**
 * Script function (gLunoCFunctions[87]): adds a debounce modifier to a moving world instance.
 *
 * Quirk: an instance that is not found is not checked; its node is read through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddDebounceFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddDebounceData init(0xFFFFFFFF, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddDebounceData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
    if (activeNode == 0)
        return luno_gLunoNil;
    if (activeNode->isMoveNode())
        activeNode->addDebounce(*data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CameraFunc);
#ifdef SKIP_ASM
// World-script data of CameraFunc (On Tour tCameraData; same offsets): the block below fills it.
struct tCameraData {
    int Cmd;                        // 0x00 [O]
    int Type;                       // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tCameraData() {}
    tCameraData(int _Cmd, int _Type, const WScriptNullType& _null = WScriptNullType())
        : Cmd(_Cmd), Type(_Type), null(_null)
    {
    }
};

CHECK_SIZE(tCameraData, 0xC);


/**
 * Script function (gLunoCFunctions[89]): reads its arguments and does nothing else (a stubbed camera command).
 *
 * No camera call follows; the block is unused.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar CameraFunc(int numArgs, luno_cLunoCArg* params) {
    static tCameraData init(0, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tCameraData);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CameraShakeFunc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// World-script data that shakes the camera (On Tour tCameraShakeData; same offsets): the block below fills it.
struct tCameraShakeData {
    int Type;                       // 0x00 [O]
    int Proximity;                  // 0x04 [O]
    tResourceID InstId;             // 0x08 [O] tResourceID
    float Scale;                    // 0x0C [O]
    WScriptNullType null;           // 0x10 [O]

    tCameraShakeData() {}
    tCameraShakeData(int _Type, int _Proximity, tResourceID _InstId, float _Scale,
                     const WScriptNullType& _null = WScriptNullType())
        : Type(_Type), Proximity(_Proximity), InstId(_InstId), Scale(_Scale), null(_null)
    {
    }
};

CHECK_SIZE(tCameraShakeData, 0x14);
#include "bx/math3d.h"
// One script argument as the VM passes it to a binding: the slot index in the defaults record, then the value
// (cLunoValue layout: value word, second word, type).

// True when the race slot (-1 = none) holds a rider that is not computer-controlled.
// Defaults record of this camera-shake binding; keyword indexes the shake keyword table (the prototype asserts
// dp->Index < kNumCameraShakeKeywords).
extern int CameraShakeFunc_shakeTypeTable[2];  // shake type per camera-shake keyword
/**
 * Script function (gLunoCFunctions[91]): shakes the cameras of local riders, scaled by their distance from a world
 * instance, or of the script's rider only.
 *
 * Only Type 0 does anything (shake type CameraShakeFunc_shakeTypeTable[Type]). With Proximity set the instance is looked up (InstId -1:
 * cWScriptMan_TheWScriptMan->Inst). With an instance, each race player's rider (SSXApp->Game->AI->Players[i],
 * NumberOfPlayersAllocated of them) that is local (mIsLocal) gets cCamera_shakeCamera on its view's camera
 * (ViewMan->PlayerCamera[mViewIndex]) with weight 1 and its distance to the instance's root transform (node virtual
 * getRootTransform, or the instance's own transform) times Scale. Without one, only the player whose rider's AI index
 * (virtual getAIIndex) is the script's Being shakes, at distance 0.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar CameraShakeFunc(int numArgs, luno_cLunoCArg* params) {
    static tCameraShakeData init(0, 1, 0xFFFFFFFF, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float};
    READ_SCRIPT_ARGS(tCameraShakeData);
    tInstanceRecord* inst = 0;
    if (data->Proximity)
        inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    cameraShake(cWScriptMan_TheWScriptMan->Being, data->Type, inst, data->Scale);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddMagnetFunc);
#ifdef SKIP_ASM
// World-script data that makes a node a magnet (On Tour tAddMagnetData; same offsets): the block below fills it.
struct tAddMagnetData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    float Radius;                   // 0x04 [O]
    float Speed;                    // 0x08 [O]
    WScriptNullType null;           // 0x0C [O]

    tAddMagnetData() {}
    tAddMagnetData(tResourceID _InstId, float _Radius, float _Speed,
                   const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Radius(_Radius), Speed(_Speed), null(_null)
    {
    }
};

CHECK_SIZE(tAddMagnetData, 0x10);
/**
 * Script function (gLunoCFunctions[90]): adds a magnet modifier to a moving world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddMagnetFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddMagnetData init(0xFFFFFFFF, 400.0f, 30.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tAddMagnetData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
        if (activeNode) {
            if (activeNode->isMoveNode())
                activeNode->addMagnet(*activeNode->getRootTransform(), data->Radius, data->Speed);
        }
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", LightningFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tLightningData; same offsets) and its static defaults.
struct tLightningData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tLightningData() {}
    tLightningData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tLightningData, 0x8);
/**
 * Script function (gLunoCFunctions[92]): starts a lightning flash when the script's rider is human.
 *
 * InstId is not used. When cWScriptMan_TheWScriptMan->Being is not -1 and that rider (SSXApp->Game->AI->Riders[Being])
 * is human (cRider virtual isHuman), DoLightningFlash(0) starts a flash at distance 0.
 *
 * Quirk: an empty rider slot is not checked; its virtual call goes through a null pointer.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar LightningFunc(int numArgs, luno_cLunoCArg* params) {
    static tLightningData init(0xFFFFFFFF);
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
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddHaloFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[97]): adds a halo modifier to a moving world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddHaloFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddHaloData init(0xFFFFFFFF, 0, -1, 1.0f, 1.0f, 1.0f, 1.0f, 100.0f, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float,
            eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Int};
    READ_SCRIPT_ARGS(tAddHaloData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        cMoveNode* activeNode = (cMoveNode*)inst->m_pActiveNode;
        if (activeNode) {
            if (activeNode->isMoveNode())
                activeNode->addHalo(*data);
        }
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MiniAvalancheFunc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// World-script data that adds up to 8 instances to a mini avalanche, one cAvalanche_addAvalancheNode call per slot.
// On Tour's MiniAvalancheFunc is an empty stub, so the type name is ours; the members take the names of
// addAvalancheNode's On Tour parameters (avalancheId, inst, life, fadein, fadeout, speed, type) that each one feeds.
struct tMiniAvalancheData {
    int AvalancheId;                // 0x00 [U] -> addAvalancheNode's avalancheId
    tResourceID InstId1;            // 0x04 [U] tResourceID of each slot's instance; an invalid one skips the slot
    tResourceID InstId2;            // 0x08
    tResourceID InstId3;            // 0x0C
    tResourceID InstId4;            // 0x10
    tResourceID InstId5;            // 0x14
    tResourceID InstId6;            // 0x18
    tResourceID InstId7;            // 0x1C
    tResourceID InstId8;            // 0x20
    int Type[8];                    // 0x24 [U] -> type
    float Life[8];                  // 0x44 [U] -> life
    float FadeIn[8];                // 0x64 [U] -> fadein
    float FadeOut[8];               // 0x84 [U] -> fadeout
    float Speed[8];                 // 0xA4 [U] -> speed
    WScriptNullType null;           // 0xC4 the block's end marker

    tMiniAvalancheData() {}
    tMiniAvalancheData(int _AvalancheId, tResourceID _InstId, int _Type, float _Life, float _FadeIn, float _FadeOut,
                       float _Speed, const WScriptNullType& _null = WScriptNullType())
        : AvalancheId(_AvalancheId), InstId1(_InstId), InstId2(_InstId), InstId3(_InstId), InstId4(_InstId),
          InstId5(_InstId), InstId6(_InstId), InstId7(_InstId), InstId8(_InstId)
    {
        Type[7] = Type[6] = Type[5] = Type[4] = Type[3] = Type[2] = Type[1] = Type[0] = _Type;
        Life[7] = Life[6] = Life[5] = Life[4] = Life[3] = Life[2] = Life[1] = Life[0] = _Life;
        FadeIn[7] = FadeIn[6] = FadeIn[5] = FadeIn[4] = FadeIn[3] = FadeIn[2] = FadeIn[1] = FadeIn[0] = _FadeIn;
        FadeOut[7] = FadeOut[6] = FadeOut[5] = FadeOut[4] = FadeOut[3] = FadeOut[2] = FadeOut[1] = FadeOut[0] =
                _FadeOut;
        Speed[7] = Speed[6] = Speed[5] = Speed[4] = Speed[3] = Speed[2] = Speed[1] = Speed[0] = _Speed;
        null = _null;
    }
};
CHECK_OFFSET(tMiniAvalancheData, InstId1, 0x04);
CHECK_OFFSET(tMiniAvalancheData, Speed, 0xA4);
CHECK_OFFSET(tMiniAvalancheData, null, 0xC4);
CHECK_SIZE(tMiniAvalancheData, 0xC8);
/**
 * Script function (gLunoCFunctions[93]): adds up to eight world instances as falling nodes of an avalanche.
 *
 * For each instance id that is not -1, the instance is looked up (a missing one passes 0) and
 * cAvalanche_addAvalancheNode(avalanche id, instance, life, fade-in, fade-out, speed, type) adds it.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MiniAvalancheFunc(int numArgs, luno_cLunoCArg* params) {
    static tMiniAvalancheData init(0, 0xFFFFFFFF, 0, 10.0f, 0.0f, 3.0f, 1.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int, eLunoVar_Int,
                                   eLunoVar_Int, eLunoVar_Int, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float,
                                   eLunoVar_Float, eLunoVar_Float, eLunoVar_Float, eLunoVar_Float};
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
            cAvalanche_addAvalancheNode(avalancheId, getInstance(instId[i]), *life, *fadeIn, *fadeOut, *speed, *type);
        type++; speed++; fadeOut++; fadeIn++; life++;
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", TriggerMiniAvalancheFunc);
#ifdef SKIP_ASM

// The parameter block (tTriggerMiniAvalancheData, names ours, shaped as the others) and its static defaults.
struct tTriggerMiniAvalancheData {
    int AvalancheId;                // 0x00 (names ours) the avalanche id
    WScriptNullType null;           // 0x04 [O]

    tTriggerMiniAvalancheData() {}
    tTriggerMiniAvalancheData(int _AvalancheId, const WScriptNullType& _null = WScriptNullType())
        : AvalancheId(_AvalancheId), null(_null)
    {
    }
};
CHECK_SIZE(tTriggerMiniAvalancheData, 0x8);
/**
 * Script function (gLunoCFunctions[94]): triggers an avalanche (cAvalanche_triggerAvalanche).
 *
 * Calls cAvalanche_triggerAvalanche with the avalanche id when cAvalanche_m_badCookie is 0.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar TriggerMiniAvalancheFunc(int numArgs, luno_cLunoCArg* params) {
    static tTriggerMiniAvalancheData init(0);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tTriggerMiniAvalancheData);
    int avalancheId = data->AvalancheId;
    if (cAvalanche::m_badCookie == 0)
        cAvalanche::triggerAvalanche(avalancheId);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", AddAvaSplineFunc);
#ifdef SKIP_ASM
extern "C" void cMoveNode_addAvaSpline_5D90(void*, void*) __asm__("cMoveNode_addAvaSpline");
// The parameter block (tAddAvaSplineData, names ours, shaped as the others) and its static defaults.
struct tAddAvaSplineData {
    tResourceID InstId;             // 0x00 (name ours) tResourceID, as the others
    WScriptNullType null;           // 0x04 [O]

    tAddAvaSplineData() {}
    tAddAvaSplineData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tAddAvaSplineData, 0x8);
/**
 * Script function (gLunoCFunctions[95]): puts a moving world instance on the avalanche spline.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar AddAvaSplineFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddAvaSplineData init(0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tAddAvaSplineData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        cInstanceNode *activeNode = inst->m_pActiveNode;
        if (activeNode) {
            if (activeNode->isMoveNode())
                cMoveNode_addAvaSpline_5D90(activeNode, inst);
        }
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", SetAvalancheEmitterDataFunc);
#ifdef SKIP_ASM
/**
 * Script function (gLunoCFunctions[96]): sets the particle-emitter parameters of the avalanche node bound to a world
 * instance.
 *
 * When InstId is not -1 the instance is looked up (no current-instance shortcut; a missing one passes 0) and
 * cAvalanche_setAvalancheNodeEmitterData copies the parameters to its node.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar SetAvalancheEmitterDataFunc(int numArgs, luno_cLunoCArg* params) {
    static tAddParticleData init(PARTICLE_DEFAULTS, 0xFFFFFFFF);
    static eLunoVarType types[] = {PARTICLE_TYPES, eLunoVar_Int};
    READ_SCRIPT_ARGS(tAddParticleData);
    if (data->InstId != tResourceID::Invalid())
        cAvalanche::setAvalancheNodeEmitterData(getInstance(data->InstId), data);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", IsIconEnabledFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tIsIconEnabledData; same offsets).
struct tIsIconEnabledData {
    int Type;                       // 0x00 [O]
    WScriptNullType null;           // 0x04 [O]

    tIsIconEnabledData() {}
    tIsIconEnabledData(int _Type, const WScriptNullType& _null = WScriptNullType()) : Type(_Type), null(_null) {}
};
CHECK_SIZE(tIsIconEnabledData, 0x8);
/**
 * Script function (gLunoCFunctions[99]): returns whether a type of on-course icon is enabled by the custom race rules.
 *
 * Type kScriptIcon_Multiplier, kScriptIcon_PowerUp and kScriptIcon_Points test bits 6,
         8 and 7 of the rule word D_005308D0
 * (rules 10, 12 and 11 of cFEStateRuleSelect_updateBE): the int result in @p ret is 1 when the bit is clear, else 0.
 * Other types give 1.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the answer as a script value
 */
extern "C" luno_cLunoVar IsIconEnabledFunc(int numArgs, luno_cLunoCArg* params) {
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
// World-script data of MessageCenterFunc (On Tour tMessageCenterData; same offsets): the block below fills it.
struct tMessageCenterData {
    unsigned int TitleId;           // 0x00 [O]
    unsigned int MsgId;             // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tMessageCenterData() {}
    tMessageCenterData(unsigned int _TitleId, unsigned int _MsgId,
                       const WScriptNullType& _null = WScriptNullType())
        : TitleId(_TitleId), MsgId(_MsgId), null(_null)
    {
    }
};

CHECK_SIZE(tMessageCenterData, 0xC);

extern "C" void requestMessageCenter(int, int);
/**
 * Script function (gLunoCFunctions[100]): shows a message-centre popup, except in a network game.
 *
 * Unless cBENetworkInterface_networkOpt.bIsNetworkGame is set, calls requestMessageCenter(TitleId, MsgId) (fe/fepopup3). The
 * cBE_getInterface call before it has no effect.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MessageCenterFunc(int numArgs, luno_cLunoCArg* params) {
    static tMessageCenterData init(0, 0);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Index};
    READ_SCRIPT_ARGS(tMessageCenterData);
    int x = data->TitleId;
    int y = data->MsgId;
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame == 0)
        requestMessageCenter(x, y);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", DangerStartFunc);
#ifdef SKIP_ASM
// World-script data that starts a danger zone (On Tour tDangerStartData; same offsets): the block below fills it.
struct tDangerStartData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    float Radius;                   // 0x04 [O]
    float Delay;                    // 0x08 [O]
    WScriptNullType null;           // 0x0C [O]

    tDangerStartData() {}
    tDangerStartData(tResourceID _InstId, float _Radius, float _Delay,
                     const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Radius(_Radius), Delay(_Delay), null(_null)
    {
    }
};

CHECK_SIZE(tDangerStartData, 0x10);
/**
 * Script function (gLunoCFunctions[101]): registers a world instance as a danger the AI riders track.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar DangerStartFunc(int numArgs, luno_cLunoCArg* params) {
    static tDangerStartData init(0xFFFFFFFF, 1000.0f, 0.0f);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Float, eLunoVar_Float};
    READ_SCRIPT_ARGS(tDangerStartData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        dangerStart(inst->m_RID, data->Radius, data->Delay);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", DangerEndFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tDangerEndData; same offsets) and its static defaults.
struct tDangerEndData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tDangerEndData() {}
    tDangerEndData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tDangerEndData, 0x8);
/**
 * Script function (gLunoCFunctions[102]): stops tracking a world instance as a danger.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar DangerEndFunc(int numArgs, luno_cLunoCArg* params) {
    static tDangerEndData init(0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tDangerEndData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        dangerEnd(inst->m_RID);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", EnableDangerZoneFunc);
#ifdef SKIP_ASM
// World-script data that enables a danger zone (On Tour tEnableDangerZoneData; same offsets): the block below fills it.
struct tEnableDangerZoneData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    int Level;                      // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tEnableDangerZoneData() {}
    tEnableDangerZoneData(tResourceID _InstId, int _Level, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), Level(_Level), null(_null)
    {
    }
};

CHECK_SIZE(tEnableDangerZoneData, 0xC);
/**
 * Script function (gLunoCFunctions[103]): enables a danger zone around a world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar EnableDangerZoneFunc(int numArgs, luno_cLunoCArg* params) {
    static tEnableDangerZoneData init(0xFFFFFFFF, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tEnableDangerZoneData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        enableDangerZone((tResourceID&)inst->m_RID, data->Level);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", DisableDangerZoneFunc);
#ifdef SKIP_ASM
// The parameter block (On Tour tDisableDangerZoneData; same offsets) and its static defaults.
struct tDisableDangerZoneData {
    tResourceID InstId;             // 0x00 [O] tResourceID
    WScriptNullType null;           // 0x04 [O]

    tDisableDangerZoneData() {}
    tDisableDangerZoneData(tResourceID _InstId, const WScriptNullType& _null = WScriptNullType())
        : InstId(_InstId), null(_null)
    {
    }
};
CHECK_SIZE(tDisableDangerZoneData, 0x8);
/**
 * Script function (gLunoCFunctions[104]): disables a danger zone around a world instance.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar DisableDangerZoneFunc(int numArgs, luno_cLunoCArg* params) {
    static tDisableDangerZoneData init(0xFFFFFFFF);
    static eLunoVarType types[] = {eLunoVar_Int};
    READ_SCRIPT_ARGS(tDisableDangerZoneData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst)
        disableDangerZone((tResourceID&)inst->m_RID);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MultiParticleFunc);
#ifdef SKIP_ASM
// World-script data that adds a multi-particle effect (On Tour tMultiParticleData; same offsets): the block below
// fills it.
struct tMultiParticleData : public tParticleData {
    int Id;                         // 0xD8 [O]
    int MaxInst;                    // 0xDC [O]
    WScriptNullType null;           // 0xE0 [O]

    tMultiParticleData() {}
    tMultiParticleData(int _NumParticles, int _NumBlur, float _Duration, float _Damp, float _Size, float _Life,
                       float _SizeR, float _LifeR, float _BlurStep, float _OffX, float _OffY, float _OffZ,
                       float _R0X, float _R0Y, float _R0Z, float _R1X, float _R1Y, float _R1Z, float _VelX,
                       float _VelY, float _VelZ, float _R0VX, float _R0VY, float _R0VZ, float _R1VX, float _R1VY,
                       float _R1VZ, float _R2VX, float _R2VY, float _R2VZ, float _ForceX, float _ForceY,
                       float _ForceZ, float _StartColA, float _StartColR, float _StartColG, float _StartColB,
                       float _EndColA, float _EndColR, float _EndColG, float _EndColB, float _R0A, float _R0R,
                       float _R0G, float _R0B, float _R1A, float _R1R, float _R1G, float _R1B, int _TextureId,
                       int _BlendMode, float _SizeFinal, int _NumFlipTextures, float _FlipTextureRate, int _Id,
                       int _MaxInst, const WScriptNullType& _null = WScriptNullType())
        : tParticleData(_NumParticles, _NumBlur, _Duration, _Damp, _Size, _Life, _SizeR, _LifeR, _BlurStep,
                        _OffX, _OffY, _OffZ, _R0X, _R0Y, _R0Z, _R1X, _R1Y, _R1Z, _VelX, _VelY, _VelZ, _R0VX,
                        _R0VY, _R0VZ, _R1VX, _R1VY, _R1VZ, _R2VX, _R2VY, _R2VZ, _ForceX, _ForceY, _ForceZ,
                        _StartColA, _StartColR, _StartColG, _StartColB, _EndColA, _EndColR, _EndColG, _EndColB,
                        _R0A, _R0R, _R0G, _R0B, _R1A, _R1R, _R1G, _R1B, _TextureId, _BlendMode, _SizeFinal,
                        _NumFlipTextures, _FlipTextureRate),
          Id(_Id), MaxInst(_MaxInst), null(_null)
    {
    }
};

CHECK_SIZE(tMultiParticleData, 0xE4);
/**
 * Script command MultiParticle: adds a particle system to the multi-particle manager.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MultiParticleFunc(int numArgs, luno_cLunoCArg* params) {
    static tMultiParticleData init(PARTICLE_DEFAULTS, 0, 0x80);
    static eLunoVarType types[] = {PARTICLE_TYPES, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMultiParticleData);
    ((cMultiParticleMan*)cMultiParticleMan::TheMultiParticleMan)->addParticle(data->Id, data, data->MaxInst);
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", MultiParticleInstFunc);
#ifdef SKIP_ASM
// World-script data that adds or removes a multi-particle instance (On Tour tMultiParticleInstData; same offsets): the
// block below fills it.
struct tMultiParticleInstData {
    int Id;                         // 0x00 [O]
    tResourceID InstId;             // 0x04 [O] tResourceID
    int Cmd;                        // 0x08 [O]
    WScriptNullType null;           // 0x0C [O]

    tMultiParticleInstData() {}
    tMultiParticleInstData(int _Id, tResourceID _InstId, int _Cmd,
                           const WScriptNullType& _null = WScriptNullType())
        : Id(_Id), InstId(_InstId), Cmd(_Cmd), null(_null)
    {
    }
};

CHECK_SIZE(tMultiParticleInstData, 0x10);
/**
 * Script function (gLunoCFunctions[106]): attaches a world instance to a multi-particle effect, or detaches it.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the nil script value (luno_gLunoNil)
 */
extern "C" luno_cLunoVar MultiParticleInstFunc(int numArgs, luno_cLunoCArg* params) {
    static tMultiParticleInstData init(0, 0xFFFFFFFF, 0);
    static eLunoVarType types[] = {eLunoVar_Int, eLunoVar_Int, eLunoVar_Int};
    READ_SCRIPT_ARGS(tMultiParticleInstData);
    tInstanceRecord* inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId);
    if (inst) {
        if (data->Cmd == 0)
            ((cMultiParticleMan*)cMultiParticleMan::TheMultiParticleMan)->addInst(data->Id, inst->m_RID);
        else
            ((cMultiParticleMan*)cMultiParticleMan::TheMultiParticleMan)->remInst(data->Id, inst->m_RID);
    }
    return luno_gLunoNil;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptfunc", CheckGateFunc);
#ifdef SKIP_ASM
// World-script data that checks a gate (On Tour tCheckGateData; same offsets): the block below fills it.
struct tCheckGateData {
    tResourceID InstId1;            // 0x00 [O] tResourceID
    tResourceID InstId2;            // 0x04 [O] tResourceID
    tResourceID InstId3;            // 0x08 [O] tResourceID
    WScriptNullType null;           // 0x0C [O]

    tCheckGateData() {}
    tCheckGateData(tResourceID _InstId1, tResourceID _InstId2, tResourceID _InstId3,
                   const WScriptNullType& _null = WScriptNullType())
        : InstId1(_InstId1), InstId2(_InstId2), InstId3(_InstId3), null(_null)
    {
    }
};

CHECK_SIZE(tCheckGateData, 0x10);
/**
 * Script function (gLunoCFunctions[107]): checks the script's rider against a gate (cWScriptMan_checkGate) and plays a
 * sound when it passed.
 *
 * Returns cWScriptMan_checkGate(cWScriptMan_TheWScriptMan, InstId1, InstId2, InstId3) (previous, gate, next: 1 passed,
 * 0 near, -1 missed) as an int in @p ret; on 1 it plays world sound 92 at the gate instance InstId2
 * (cSSXAudio_WorldSound).
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return the answer as a script value
 */
extern "C" luno_cLunoVar CheckGateFunc(int numArgs, luno_cLunoCArg* params) {
    static tCheckGateData init(0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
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
// World-script data of ShowMessageIconFunc (On Tour tShowMessageIconData; same offsets): the block below fills it.
struct tShowMessageIconData {
    unsigned int TitleId;           // 0x00 [O]
    unsigned int MsgId;             // 0x04 [O]
    WScriptNullType null;           // 0x08 [O]

    tShowMessageIconData() {}
    tShowMessageIconData(unsigned int _TitleId, unsigned int _MsgId,
                         const WScriptNullType& _null = WScriptNullType())
        : TitleId(_TitleId), MsgId(_MsgId), null(_null)
    {
    }
};

CHECK_SIZE(tShowMessageIconData, 0xC);

extern "C" int canOpenMessageCenter(int, int);
/**
 * Script function (gLunoCFunctions[110]): shows a message icon and returns whether it was shown.
 *
 * Returns 1 when canOpenMessageCenter(TitleId, MsgId) (fe/fepopup3) returns non-zero, else 0, as an int in the hidden result
 * slot self.
 *
 * @param numArgs  the number of script arguments
 * @param params  the script arguments (each: field index, value, value type)
 * @return int 1 or 0
 */
extern "C" luno_cLunoVar ShowMessageIconFunc(int numArgs, luno_cLunoCArg* params) {
    static tShowMessageIconData init(0, 0);
    static eLunoVarType types[] = {eLunoVar_Index, eLunoVar_Index};
    READ_SCRIPT_ARGS(tShowMessageIconData);
    return luno_cLunoVar(canOpenMessageCenter(data->TitleId, data->MsgId) != 0);
}
#endif
