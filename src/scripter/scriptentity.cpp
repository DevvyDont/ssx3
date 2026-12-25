#include "common.h"
#include "scripter/scriptdatabaseobject.h"
#include "scripter/scriptentitycam.h"
#include "scripter/scriptobjtransition.h"
#include "scripter/scriptentity.h"
#include "inseq/scriptplayerentity.h"
#include "scripter/bxscriptengine.h"
#include "bx/memory.h"
#if !RETAIL_VTABLES
#include "scripter/scriptobjcammgr.h"     // the camera manager's class (Pause / ResumeObjScript's host calls)
#endif

//100%
INCLUDE_ASM("scripter/scriptentity", __13cScriptEntity);
#ifdef SKIP_ASM
/**
 * Constructs a script entity with no database ID (-1) and no bound InSeq entity.
 */
cScriptEntity::cScriptEntity() : mDBID(-1), mpEntity(0)
{
}
#endif

//100%
INCLUDE_ASM("scripter/scriptentity", IsPlaying__13cScriptEntity);
#ifdef SKIP_ASM
/**
 * Returns whether a script entity is bound to an InSeq player entity (mpEntity, set while a script has it locked).
 *
 * @return true when bound
 */
bool cScriptEntity::IsPlaying()
{
    return mpEntity != 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptentity", DetachEntity__13cScriptEntity);
#ifdef SKIP_ASM
/**
 * Cuts the bound InSeq player entity (mpEntity) off from this script entity: cScriptPlayerEntity::SetEntityComm(entity,
 * 0).
 *
 * Does nothing when no entity is bound.
 */
void cScriptEntity::DetachEntity()
{
    cScriptPlayerEntity* entity = mpEntity;
    if (entity != 0) {
        entity->SetEntityComm(0);
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptentity", OnInSeqLock__13cScriptEntityP19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Locks this script entity to InSeq player entity @p pEntity.
 *
 * Stores @p pEntity in mpEntity and registers the lock with the script database object
 * (cScriptDatabaseObject::GetDatabaseObject) through cScriptDatabaseObject::MarkEntityAsUsed, under the ID (mID) of the
 * entity's owner player (mpOwner).
 *
 * @param pEntity  the InSeq player entity
 * @param type  the entity's type (unused here)
 */
void cScriptEntity::OnInSeqLock(cScriptPlayerEntity* pEntity, int type)
{
    mpEntity = pEntity;
    cScriptDatabaseObject::GetDatabaseObject()->MarkEntityAsUsed(this, pEntity->mpOwner->mID);
}
#endif

//100%
INCLUDE_ASM("scripter/scriptentity", OnInSeqRelease__13cScriptEntityP19cScriptPlayerEntityi);
#ifdef SKIP_ASM
/**
 * Releases this script entity's InSeq lock: unregisters it from the script database object
 * (cScriptDatabaseObject::MarkEntityAsFree on cScriptDatabaseObject::GetDatabaseObject()) and clears the bound entity.
 *
 * @param pEntity  the InSeq player entity (unused here)
 * @param type  the entity's type (unused here)
 */
void cScriptEntity::OnInSeqRelease(cScriptPlayerEntity* pEntity, int type)
{
    cScriptDatabaseObject::GetDatabaseObject()->MarkEntityAsFree(this);
    mpEntity = 0;
}
#endif

//100%
INCLUDE_ASM("scripter/scriptentity", PauseEntityScript__13cScriptEntity);
#ifdef SKIP_ASM
/**
 * Pauses the script driving this entity: cScriptPlayerMain::Pause on the bound entity's owner player (mpOwner).
 *
 * Does nothing when no entity is bound.
 */
void cScriptEntity::PauseEntityScript()
{
    cScriptPlayerEntity* entity = mpEntity;
    if (entity != 0) {
        entity->mpOwner->Pause();
    }
}
#endif

//100%
INCLUDE_ASM("scripter/scriptentity", ResumeEntityScript__13cScriptEntity);
#ifdef SKIP_ASM
/**
 * Resumes the script driving this entity: cScriptPlayerMain::Resume on the bound entity's owner player (mpOwner).
 *
 * Does nothing when no entity is bound.
 */
void cScriptEntity::ResumeEntityScript()
{
    cScriptPlayerEntity* entity = mpEntity;
    if (entity != 0) {
        entity->mpOwner->Resume();
    }
}
#endif
