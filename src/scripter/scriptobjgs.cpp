#include "common.h"
#include "scripter/scriptobjtransition.h"
#include "camera/camera.h"
#include "camera/cameracontroller.h"
#include "camera/script/scriptcontroller.h"
#include "ui/uithing.h"
#include "visualfx/transitionobj.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "scripter/scriptobjgs.h"
#include "scripter/scriptobjrider.h"
#include "ai/player.h"
#include "inseq/scriptplayerentity.h"
#include "scripter/scriptobjcamera.h"
#include "scripter/scriptobj.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/computer.h"
#include "be/belibrary.h"
#include "camera/race/racecontroller.h"
#include "wscript/wscriptman.h"
#include "bx/memory.h"
#include "scripter/scriptdbobject.h"

//100%
INCLUDE_ASM("scripter/scriptobjgs", __12cScriptObjGS);
#ifdef SKIP_ASM
/**
 * Constructs the game-state script object: a script entity plus a type-4 (game state) script object.
 */
cScriptObjGS::cScriptObjGS() : cScriptObject(keScriptObjectType_GameState)
{
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjgs", OnEndObjectUse__12cScriptObjGSi);
#ifdef SKIP_ASM
/**
 * Drops the game-state script object's use count: the base cScriptObject::OnEndObjectUse for the player.
 *
 * @param playerID  the player that stops using the object
 */
void cScriptObjGS::OnEndObjectUse(int playerID)
{
    cScriptObject::OnEndObjectUse(playerID);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobjgs", IsMatchingEntity__12cScriptObjGSP19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Returns whether the game-state script object takes an InSeq entity: only a game state manager entity (type 6).
 *
 * @param pEntity  the InSeq player entity (unused)
 * @param type  the entity type
 * @return whether it is a game state manager entity
 */
bool cScriptObjGS::IsMatchingEntity(cScriptPlayerEntity* pEntity, int type)
{
    return type == keSSXEntityType_GameStateManager;
}
#endif


//100%
INCLUDE_ASM("scripter/scriptobjgs", OnInSeqKeyEvent__12cScriptObjGSP19cScriptPlayerEntityifi);
#ifdef SKIP_ASM
/**
 * Handles an in-sequence key event for the game-state script object: fetches the entity's game-state frame and ignores
 * it.
 *
 * Calls GetSSXGameStateManagerFrame(@p pEntity, frame) with a 16-byte stack buffer and returns; nothing reads the
 * result. On Tour's version (GetSSXGameStateManagerFrame plus asserts on the event bits and frame count) does no more
 * in a release build. Virtual slot 3 of cScriptObjGS_vtbl (the cScriptEntity part).
 *
 * @param pEntity  the script player entity the event is for
 * @param type  the entity type (unused)
 * @param currFrame  the script frame (unused)
 * @param eventBits  the key events that fired (unused)
 */
void cScriptObjGS::OnInSeqKeyEvent(cScriptPlayerEntity* pEntity, int type, float currFrame, int eventBits)
{
    char buf[16];
    GetSSXGameStateManagerFrame(pEntity, buf);
}
#endif
