#include "vtable.h"
#include "common.h"
#include "scripter/scriptdatabaseobject.h"
#include "scripter/scriptentitycam.h"
#include "scripter/scriptobjtransition.h"
#include "scripter/scriptobj.h"
#include "scripter/bxscriptengine.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#if !RETAIL_VTABLES
#include "scripter/scriptobjcammgr.h"     // the camera manager's class (Pause / ResumeObjScript's host calls)
#endif
#include "scripter/ssxscriptengine.h"

//100%
INCLUDE_ASM("scripter/scriptobj", __13cScriptObjecti);
#ifdef SKIP_ASM
/**
 * Constructs a script object of a given type that is not yet registered in the script database.
 *
 * After cScriptObject's vtable, stores @p objType (mObjType), no database handle (kScriptObjectID_None) and a use
 * count (mInUse) of 0.
 *
 * @param objType  the object's script type
 */
cScriptObject::cScriptObject(int objType)
{
    mObjType = objType;
    mObjID = kScriptObjectID_None;
    mInUse = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobj", _$_13cScriptObject);
#ifdef SKIP_ASM
/**
 * Destroys a script object, first removing it from the script database if it is still registered.
 *
 * Restores cScriptObject's vtable. When the database handle (mObjID) is neither -1 nor 0 it calls
 * DeInitScriptObject() and sets the handle to -1.
 */
cScriptObject::~cScriptObject()
{
    if (mObjID != kScriptObjectID_None && mObjID != 0) {
        DeInitScriptObject();
        mObjID = kScriptObjectID_None;
    }
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cScriptObject__cScriptObject(cScriptObject* self, int flags) __asm__("_$_13cScriptObject");
extern "C" void cScriptObject__cScriptObject(cScriptObject* self, int flags)
{
    self->cScriptObject::~cScriptObject();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("scripter/scriptobj", InitScriptObject__13cScriptObject);
#ifdef SKIP_ASM
/**
 * Registers a script object with the script database and stores the handle it gets.
 *
 * Calls virtual slot 2 (AddObject) of the database object returned by cScriptDatabaseObject::GetDatabaseObject (On
 * Tour cScriptDatabaseObject::GetDatabaseObject), passing the object, and stores the result in the object's database
 * handle (mObjID); DeInitScriptObject undoes it with slot 3. On Tour asserts the handle is >= 0 afterwards; retail
 * does not. cSSXScriptEngine::Load registers its script objects with it, and cRider::cRider the rider's.
 */
void cScriptObject::InitScriptObject()
{
    cScriptDatabaseObject* database = (cScriptDatabaseObject*)cScriptDatabaseObject::GetDatabaseObject();
    mObjID = database->AddObject(this);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobj", DeInitScriptObject__13cScriptObject);
#ifdef SKIP_ASM
/**
 * Removes the script object from the script engine's object database and marks it unregistered.
 *
 * Calls virtual slot 3 (RemoveObject) of the script database object (cScriptDatabaseObject::GetDatabaseObject()),
 * passing the object's database handle (mObjID); cScriptDatabaseObject::RemoveObjectAll() uses the same slot to remove
 * each entry. The handle is then set to -1.
 */
void cScriptObject::DeInitScriptObject()
{
    cScriptDatabaseObject* database = (cScriptDatabaseObject*)cScriptDatabaseObject::GetDatabaseObject();
    database->RemoveObject(mObjID);
    mObjID = kScriptObjectID_None;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/scriptobj", PauseObjScript__13cScriptObject);
#ifdef SKIP_ASM
/**
 * Pauses the scripts of every script entity the object owns.
 *
 * Loops over the object's virtual GetNumScriptEntities() (slot 6) and calls cScriptEntity::PauseEntityScript on each
 * virtual GetScriptEntity(i) (slot 7). It is the base implementation that classes without their own PauseObjScript
 * inherit (cScriptObjRider's vtable cScriptObjRider_cScriptObject_vtbl). On Tour asserts each entity is non-null; retail does not.
 */
void cScriptObject::PauseObjScript()
{
    int i = 0;
    int n = GetNumScriptEntities();
    for (; i < n; i++) {
        GetScriptEntity(i)->PauseEntityScript();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("scripter/scriptobj", ResumeObjScript__13cScriptObject);
#ifdef SKIP_ASM
/**
 * Resumes the scripts of every script entity the object owns.
 *
 * Loops over the object's virtual GetNumScriptEntities() (slot 6) and calls cScriptEntity::ResumeEntityScript on each
 * virtual GetScriptEntity(i) (slot 7); the base implementation that cScriptObjRider (vtable cScriptObjRider_cScriptObject_vtbl) inherits. The
 * counterpart of PauseObjScript.
 */
void cScriptObject::ResumeObjScript()
{
    int i = 0;
    int n = GetNumScriptEntities();
    for (; i < n; i++) {
        GetScriptEntity(i)->ResumeEntityScript();
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobj", OnStartObjectUse__13cScriptObjecti);
#ifdef SKIP_ASM
/**
 * Marks a script object as taken by one more user: increments its use count (mInUse).
 *
 * The subclass overrides (cScriptObjCamera::OnStartObjectUse, cScriptObjRider::OnStartObjectUse,
 * cScriptObjEvent::OnStartObjectUse, cScriptObjCameraManager::OnStartObjectUse, cTransitionMan::OnStartObjectUse) call
 * it on their cScriptObject part.
 *
 * @param playerID  the player starting to use it (unused here)
 */
void cScriptObject::OnStartObjectUse(int playerID)
{
    mInUse++;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptobj", OnEndObjectUse__13cScriptObjecti);
#ifdef SKIP_ASM
/**
 * Drops a script object's use count (mInUse) by one.
 *
 * @param playerID  the player that stops using it (unused here)
 */
void cScriptObject::OnEndObjectUse(int playerID)
{
    mInUse--;
}
#endif
