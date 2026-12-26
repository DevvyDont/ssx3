#include "common.h"
#include "main/gameviewman.h"
#include "render/font.h"
#include "bx/math3d.h"
#include "ui/uiinput.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "util/menu.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "camera/camera.h"
#include "be/be.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "util/objectinterface.h"
#include "wscript/wscriptfunc.h"
#include "wscript/wscriptman.h"
#include "render/occlusionman.h"
#include "units.h"
#include "visualfx/avalanche.h"
#include "bx/memnew.h"
#include "render/graphicsman.h"

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_runCollideScript);
#ifdef SKIP_ASM
extern "C" void doOnCollideScript__11cWScriptManPC12tCollideInfoPC14tIntersectInfoP6cBeing(void* self, int a, int b,
                                                                                              int c);

/**
 * Runs a world object's collision script through the world script manager.
 *
 * Calls cWScriptMan::doOnCollideScript on cWScriptMan::TheWScriptMan with the three arguments.
 *
 * @param collideInfo  collision info (On Tour tc)
 * @param intersectInfo  intersection info (On Tour ti)
 * @param pBeing  the being that collided (On Tour pBeing)
 */
extern "C" void cObjectInterface_runCollideScript(int collideInfo, int intersectInfo, int pBeing)
{
    doOnCollideScript__11cWScriptManPC12tCollideInfoPC14tIntersectInfoP6cBeing(
        cWScriptMan::TheWScriptMan, collideInfo, intersectInfo, pBeing);
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_runExpireScript);
#ifdef SKIP_ASM
extern "C" int hasOnExpireScript__C11cWScriptManP15tInstanceRecord(void* self, int id);
extern "C" void doOnExpireScript__11cWScriptManP15tInstanceRecord(void* self, int id);

/**
 * Runs the expire script of world instance @p id, if it has one, through the world script manager.
 *
 * Asks cWScriptMan::hasOnExpireScript on cWScriptMan::TheWScriptMan and, when it says yes, runs
 * cWScriptMan::doOnExpireScript. cInstanceNode's expire handler calls it with its instance.
 *
 * @param id  the instance (record)
 * @return true when a script ran
 */
extern "C" bool cObjectInterface_runExpireScript(int id)
{
    if (hasOnExpireScript__C11cWScriptManP15tInstanceRecord(cWScriptMan::TheWScriptMan, id) != 0) {
        doOnExpireScript__11cWScriptManP15tInstanceRecord(cWScriptMan::TheWScriptMan, id);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_runOnLoseFocusScript);
#ifdef SKIP_ASM
extern "C" int hasOnLoseFocusScript__C11cWScriptManP15tInstanceRecord(void* self, int id);
extern "C" void doOnLoseFocusScript__11cWScriptManP15tInstanceRecord(void* self, int id);

/**
 * Runs a world instance's on-lose-focus script, when it has one.
 *
 * Asks the world script manager (TheWScriptMan) whether the instance has an on-lose-focus script
 * (cWScriptMan::hasOnLoseFocusScript) and runs it (cWScriptMan::doOnLoseFocusScript).
 *
 * @param id  the instance record (On Tour tInstanceRecord*)
 * @return true when a script was run
 */
extern "C" bool cObjectInterface_runOnLoseFocusScript(int id)
{
    if (hasOnLoseFocusScript__C11cWScriptManP15tInstanceRecord(cWScriptMan::TheWScriptMan, id) != 0) {
        doOnLoseFocusScript__11cWScriptManP15tInstanceRecord(cWScriptMan::TheWScriptMan, id);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_runInitScript);
#ifdef SKIP_ASM
extern "C" void doOnInitScript__11cWScriptManP15tInstanceRecord(int, int);

/**
 * Runs the init script of world instance @p inst: cWScriptMan::doOnInitScript on cWScriptMan::TheWScriptMan.
 *
 * cInstanceNode's init handler calls it with its Instance.
 *
 * @param inst  the instance record
 */
extern "C" void cObjectInterface_runInitScript(int inst) {
    doOnInitScript__11cWScriptManP15tInstanceRecord(*(int*)(void**)(&cWScriptMan::TheWScriptMan), inst);
}
#endif
//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_runScript);
#ifdef SKIP_ASM
extern "C" void runScript__11cWScriptManRC11tResourceIDP15tInstanceRecord(int, int, int);

/**
 * Runs world script @p scriptId for instance @p inst: cWScriptMan::runScript1 on cWScriptMan::TheWScriptMan.
 *
 * @param scriptId  the script to run
 * @param inst  the instance record it runs for
 */
extern "C" void cObjectInterface_runScript(int scriptId, int inst) {
    runScript__11cWScriptManRC11tResourceIDP15tInstanceRecord(*(int*)(void**)(&cWScriptMan::TheWScriptMan), scriptId,
                                                              inst);
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_runFrameUpdateScript);
#ifdef SKIP_ASM
extern "C" void doOnFrameUpdateScript__11cWScriptManP15tInstanceRecord(void* self, int id);

/**
 * Runs the frame-update script of world instance @p id: cWScriptMan::doOnFrameUpdateScript on
 * cWScriptMan::TheWScriptMan.
 *
 * cAnimNode's update passes its Instance.
 *
 * @param id  the instance record
 */
extern "C" void cObjectInterface_runFrameUpdateScript(int id)
{
    doOnFrameUpdateScript__11cWScriptManP15tInstanceRecord(cWScriptMan::TheWScriptMan, id);
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getNumBeings);
#ifdef SKIP_ASM
/**
 * Returns how many riders the AI has allocated: cAI::NumberOfRidersAllocated (+0x78) of SSXApp->Game->AI.
 *
 * The world-sphere tree loops over the riders with it. (The neighbouring cObjectInterface_getBeing returns a
 * rider's being instead.)
 *
 * @return the number of riders
 */
extern "C" void* cObjectInterface_getNumBeings()
{
    return (void*)SSXApp->Game->AI->NumberOfRidersAllocated;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getBeing);
#ifdef SKIP_ASM
/**
 * Returns rider @p i's being interface: Riders[@p i] + 0x6C0, or 0.
 *
 * Reads cAI::Riders[i] of SSXApp->Game->AI; +0x6C0 is a base-class subobject of cRider whose virtuals the
 * boost nodes call. The count of beings is cObjectInterface_getNumBeings (cAI::NumberOfRidersAllocated), just before it, as
 * On Tour's getNumBeings comes just before its getBeing(int).
 *
 * @param i  rider index, 0 to 5
 * @return that rider's +0x6C0 subobject, or 0 when the slot is empty
 */
extern "C" cBeing* cObjectInterface_getBeing(int i)
{
    return SSXApp->Game->AI->Riders[i];
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getAIIndex);
#ifdef SKIP_ASM
/**
 * Returns being @p obj's AI index (cBeing::getAIIndex, slot 7).
 *
 * cMoveNode::onCollide passes the colliding being's index to its root transform modifier's slot-9 test.
 *
 * @param obj  the being interface (a rider's +0x6C0 subobject, as cObjectInterface_getBeing returns)
 * @return the being's AI index
 */
extern "C" int cObjectInterface_getAIIndex(cBeing* obj)
{
    return obj->getAIIndex();
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getPosition);
#ifdef SKIP_ASM
/**
 * Returns rider @p i's position: calls cBeing::getPosition (slot 5) on the cBeing base (+0x6C0) of
 * SSXApp->Game->AI->Riders[@p i].
 *
 * Unlike cObjectInterface_getBeing it does not check for an empty rider slot.
 *
 * @param i  rider index
 * @return the rider's position
 */
extern "C" t4Vector* cObjectInterface_getPosition(int i)
{
    cBeing& being = *SSXApp->Game->AI->Riders[i];
    return being.getPosition();
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getPeakNumber);
#ifdef SKIP_ASM
extern "C" int cBENewRaceInterface_getLocationPeak1(void* iface);

/**
 * Returns the current peak's number: cBENewRaceInterface_getLocationPeak1 of the new-race interface (cBE_getInterface
 * kind 0 of cBE_getBE()) plus 1.
 *
 * cFlagSet uses it to pick its wind range (0.15, 0.3 or 0.45).
 *
 * @return the peak number (1-based)
 */
extern "C" int cObjectInterface_getPeakNumber()
{
    return cBENewRaceInterface_getLocationPeak1(cBE::getBE()->getInterface(0)) + 1;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getWorld);
#ifdef SKIP_ASM
/**
 * Returns the current world, for world objects that only see the object interface.
 *
 * @return cWorld_m_pTheWorld
 */
extern "C" cWorld* cObjectInterface_getWorld()
{
    return cWorld_m_pTheWorld;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getNash);
#ifdef SKIP_ASM
/**
 * Returns the game's BXNash object (SSXApp->Game->BXNash).
 *
 * @return the BXNash pointer
 */
extern "C" cBXNash* cObjectInterface_getNash()
{
    return SSXApp->Game->BXNash;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_addToFocusBox);
#ifdef SKIP_ASM
extern "C" void addfocusinstance__9cFocusManP15tInstanceRecord(void* self, int a);

/**
 * Hands instance record @p instanceRecord to the AI's focus manager (cFocusMan::addfocusinstance on SSXApp->Game->AI->FocusMan), which marks it
 * (record flags bit 0x100) and adds it to the focus boxes.
 *
 * cInstanceNode's constructor calls it for records without that bit, except types 6, 0x10 and 22.
 *
 * @param instanceRecord  the instance record
 */
extern "C" void cObjectInterface_addToFocusBox(int instanceRecord)
{
    addfocusinstance__9cFocusManP15tInstanceRecord(SSXApp->Game->AI->FocusMan, instanceRecord);
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getCameraPosition);
#ifdef SKIP_ASM
/**
 * Returns the position of game camera @p i: SSXApp->Game->ViewMan->PlayerCamera[@p i]->Pose.P.
 *
 * cModifierBlock's render takes the current camera's (cObjectInterface_getCurrentCameraNum) position with it.
 *
 * @param i  camera (view) index
 * @return pointer to the camera's position vector
 */
extern "C" t4Vector* cObjectInterface_getCameraPosition(int i)
{
    return &SSXApp->Game->ViewMan->PlayerCamera[i]->Pose.P;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getNumCameras);
#ifdef SKIP_ASM
/**
 * Returns the game view manager's view count, the int at SSXApp->Game->ViewMan + 0x10 (cGame's render tests it for
 * split screen).
 *
 * @return the number of views (cameras)
 */
extern "C" int cObjectInterface_getNumCameras(void) {
    return SSXApp->Game->ViewMan->m_uiNumView;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getCurrentCameraNum);
#ifdef SKIP_ASM
/**
 * Returns the game view manager's current view number, the word at SSXApp->Game->ViewMan + 0x14.
 *
 * Declared returning a pointer; cModifierBlock uses it as the camera index for cObjectInterface_getCameraPosition.
 *
 * @return the current camera number
 */
extern "C" void* cObjectInterface_getCurrentCameraNum()
{
    return (void*)SSXApp->Game->ViewMan->m_uiCurrentView;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getUpdateTime);
#ifdef SKIP_ASM
/**
 * Returns the length of the current update step, for world objects.
 *
 * @return the float at SSXApp+0x14
 */
extern "C" float cObjectInterface_getUpdateTime()
{
    return SSXApp->TimerPeriod;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getUpdateHz);
#ifdef SKIP_ASM
/**
 * Returns the update rate as a float: the int at SSXApp + 0x10 (the frames per second that cMoveNode halves for a
 * half-second debounce).
 *
 * @return updates per second
 */
extern "C" float cObjectInterface_getUpdateHz(void) {
    return (float) (SSXApp->TimerHz);
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getAITick);
#ifdef SKIP_ASM
/**
 * Returns the AI tick counter, cAI::AITick (+0x8) of SSXApp->Game->AI.
 *
 * Declared returning a pointer; cFlagSet takes it modulo 2 to update its grid on alternate ticks.
 *
 * @return the AI tick
 */
extern "C" void* cObjectInterface_getAITick()
{
    return (void*)SSXApp->Game->AI->AITick;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getFlagManager);
#ifdef SKIP_ASM
/**
 * Returns the game's flag manager, SSXApp->Game->FlagManager (+0x70).
 *
 * The flag-rail nodes add and remove flags through it and cFlagSet reads its wind factor (+0x10).
 *
 * @return the cFlagManager
 */
extern "C" void* cObjectInterface_getFlagManager()
{
    return SSXApp->Game->FlagManager;
}
#endif

struct tInstanceRecord;
struct tMakeDeadData;

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_makeDead__FPv);
#ifdef SKIP_ASM
/**
 * Applies an instance event: forwards to makeDead.
 *
 * cDeadFadeNode calls it with its instance record (+0x18) and stored event (+0x1C) once the fade ends or the node loses
 * focus; makeDead acts by the event's kind (e.g. 1 deletes the record's node).
 *
 * @param record  the instance
 * @param data  the event
 */
void cObjectInterface_makeDead(tInstanceRecord* record, const tMakeDeadData* data)
{
    makeDead(record, data);
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getInstanceMan__Fv);
#ifdef SKIP_ASM
/**
 * Returns the game's instance manager.
 *
 * @return mInstanceMan of SSXApp->Game
 */
void* cObjectInterface_getInstanceMan()
{
    return ((void*)(SSXApp->Game)->InstanceMan);
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_getAvaSplineTransform__FPv);
#ifdef SKIP_ASM
/**
 * Gets an instance's avalanche-spline transform: forwards to cAvalanche::getTransform.
 *
 * cAvaSplineModifier's update calls it with its Instance and its Transform (+0x40).
 *
 * @param record  the instance
 * @param out  where the transform goes
 */
void cObjectInterface_getAvaSplineTransform(tInstanceRecord* record, t4Matrix* out)
{
    cAvalanche::getTransform(record, *out);
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_renderSimpleLightHalo);
#ifdef SKIP_ASM
static inline void setA_1D10(sDrawState* drawState, int v, int mask, int shift)
{
    drawState->m_bitGroups[1] = (((int)drawState->m_bitGroups[1]) & ~(mask << shift)) | ((v << shift) & (mask << shift));
}

static inline void setB_1D10(sDrawState* drawState, int v, int mask, int shift)
{
    drawState->m_bitGroups[2] = (((int)drawState->m_bitGroups[2]) & ~(mask << shift)) | ((v << shift) & (mask << shift));
}

// t2Vector with a const float& constructor (ctor only): 8 bytes, BLKmode, so its temporaries share 16-byte frame
// slots that combine when freed. A by-value float ctor (t2Vector's own) folds the 1.0f into the inlined stores, which
// then fail to validate and leave the uv1 temp addressed through a register.
struct t2VectorRef : t2Vector {
    t2VectorRef(const float& ax, const float& ay)
    {
        x = ax;
        y = ay;
    }
};


/**
 * Draws a light halo sprite at a world position.
 *
 * Returns early when the graphics manager's GetOutCode (virtual slot 91) says the position is outside the view.
 * Otherwise pushes a copy of the default draw state with additive-style blend bits, binds effect texture
 * _EffectTexMap[@p kind + 0x25] and draws a @p size square sprite in the colour @p src: rotated by @p angle degrees
 * through DrawRotatedSprite (slot 79; a second, counter-rotated sprite for kinds 1 and 4) or unrotated through
 * DrawSprite (slot 78). The draw state is popped at the end.
 *
 * @param obj  the halo's world position (On Tour P)
 * @param src  the colour as r, g, b, a floats (On Tour color)
 * @param kind  halo type; selects the texture (On Tour type)
 * @param size  sprite width and height (On Tour Radius)
 * @param angle  rotation in degrees, 0 for none (On Tour Angle)
 */
extern "C" void cObjectInterface_renderSimpleLightHalo(t4Vector* obj, float* src, int kind, float size, float angle)
{
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    if (ps2GraphicsMan->GetOutCode(*obj) != 0) {
        return;
    }
    tARGB col;
    col.A = src[3];
    col.R = src[0];
    col.G = src[1];
    col.B = src[2];
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    (ctx->m_pCurrentDrawState)[1] = (ctx->m_pCurrentDrawState)[0];
    (*(sDrawState**)&ctx->m_pCurrentDrawState)++;
    *(ctx->m_pCurrentDrawState) = sDrawState::s_defaultDrawState;
    setA_1D10((ctx->m_pCurrentDrawState), 1, 1, 22);
    setA_1D10((ctx->m_pCurrentDrawState), 0, 3, 0);
    setB_1D10((ctx->m_pCurrentDrawState), 0, 0x7FFFF, 10);
    setA_1D10((ctx->m_pCurrentDrawState), 7, 0x1F, 2);
    setB_1D10((ctx->m_pCurrentDrawState), 8, 0x1F, 5);
    setA_1D10((ctx->m_pCurrentDrawState), 1, 3, 23);
    setA_1D10((ctx->m_pCurrentDrawState), 0, 3, 20);
    setA_1D10((ctx->m_pCurrentDrawState), 20, 0xFF, 12);
    int texId = ctx->_EffectTexMap[kind + 37];
    (ctx->m_pCurrentDrawState)->m_textureState.m_texid[0] = texId;
    if (angle != 0.0f) {
        ctx->DrawRotatedSprite(*obj, t2VectorRef(size, size), t2VectorRef(0.0f, 0.0f), t2VectorRef(1.0f, 1.0f), col,
                               deg2rad(angle), 1);
        if (kind == 1 || kind == 4) {
            ctx->DrawRotatedSprite(*obj, t2VectorRef(size, size), t2VectorRef(0.0f, 0.0f), t2VectorRef(1.0f, 1.0f),
                                   col, deg2rad(-angle), 1);
        }
    } else {
        ctx->DrawSprite(*obj, t2VectorRef(size, size), t2VectorRef(0.0f, 0.0f), t2VectorRef(1.0f, 1.0f), col);
    }
    (*(sDrawState**)&ctx->m_pCurrentDrawState)--;
}
#endif

//100%
INCLUDE_ASM("util/objectinterface", cObjectInterface_isSphereOccluded);
#ifdef SKIP_ASM
// Whether an occluder in view hides the whole sphere (centre, and the radius in w): then a node isn't drawn.
extern "C" bool cObjectInterface_isSphereOccluded(t4Vector* sphere)
{
    cOcclusionMan* occlusionMan = SSXApp->Game->OcclusionMan;
    return occlusionMan->isSphereOccluded(*sphere, occlusionMan->m_uiVisMask);
}
#endif
