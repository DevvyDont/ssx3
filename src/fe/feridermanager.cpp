#include "vtable.h"
#include "common.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "fe/feridermanager.h"
#include "fe/ferider.h"
#include "render/ps2graphicsman.h"
#include "main/ssxapp.h"
#include "render/graphicsman.h"
#include "ai/rideranim.h"
#include "visualfx/boltonfx.h"
#include "visualfx/attachedemitterfx.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("fe/feridermanager", __15cFERiderManager);
#ifdef SKIP_ASM
/**
 * Constructs the front end's rider manager: constructs its two riders (cFERider_cFERider, 0xCE0 bytes each).
 */
cFERiderManager::cFERiderManager()
{
    char* slot = (char*)this;
    int i;
    for (i = kMaxHumans - 1; i != -1; i--, slot += 0xCE0) {
        cFERider_cFERider((cFERider*)slot);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feridermanager", _$_15cFERiderManager);
#ifdef SKIP_ASM
/**
 * Destroys the front end's rider manager, freeing it when asked.
 *
 * Purges both riders (purge); the two riders in mHumans are then destroyed as members. cFE's destructor runs it on its
 * mRiderManager.
 */
cFERiderManager::~cFERiderManager()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("fe/feridermanager", cFERiderManager_init);
#ifdef SKIP_ASM
/**
 * Numbers the front end's two riders: sets each one's profile index (+0x4) to its slot (0, 1).
 *
 * cRealFE_load calls it on the rider manager.
 */
void cFERiderManager::init()
{
    int i;
    cFERider* slot = ((cFERider*)this);
    for (i = 0; i < kMaxHumans; i++) {
        slot->mProfileIndex = i;
        slot++;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feridermanager", cFERiderManager_purge);
#ifdef SKIP_ASM
/**
 * Purges both of the front end's riders (cFERider purge, cFERider_purge).
 *
 * cRealFE_purge calls it on the rider manager.
 */
void cFERiderManager::purge()
{
    int i;
    for (i = 0; i < kMaxHumans; i++) {
        mHumans[i].purge();
    }
}
#endif

//100%
INCLUDE_ASM("fe/feridermanager", cFERiderManager_setHumanCharacter);
#ifdef SKIP_ASM
/**
 * Sets the character of front-end rider @p idx (cFERider_setCharID on that rider).
 *
 * @param idx  the rider (human index)
 * @param charId   the character id
 * @param loadAll   nonzero to load everything
 */
void cFERiderManager::setHumanCharacter(int idx, int charId, int loadAll)
{
    mHumans[idx].setCharID(charId, loadAll);
}
#endif

//100%
INCLUDE_ASM("fe/feridermanager", cFERiderManager_getHuman);
#ifdef SKIP_ASM
/**
 * Returns front-end rider @p index (the manager plus 0xCE0 x index).
 *
 * @param index  the rider
 * @return the rider
 */
void* cFERiderManager::getHuman(int index)
{
    return (char*)&mHumans[index];
}
#endif

//100%
INCLUDE_ASM("fe/feridermanager", cFERiderManager_getHuman1);
#ifdef SKIP_ASM
/**
 * Returns front-end rider @p index (the manager plus 0xCE0 x index).
 *
 * @param index  the rider
 * @return the rider
 */
cFERider* cFERiderManager::getHuman1(int index)
{
    return (cFERider*)(char*)&mHumans[index];
}
#endif

//100%
INCLUDE_ASM("fe/feridermanager", cFERiderManager_isHumanVisible);
#ifdef SKIP_ASM
/**
 * Reports whether front-end rider @p index is shown (its +0xCC8).
 *
 * @param index  the rider
 * @return the shown flag
 */
int cFERiderManager::isHumanVisible(int index)
{
    return mHumans[index].mVisible;
}
#endif

//100%
INCLUDE_ASM("fe/feridermanager", cFERiderManager_setHumanVisible);
#ifdef SKIP_ASM
/**
 * Shows or hides front-end rider @p i (cFERider_setVisible on that rider).
 *
 * @param i  the rider
 * @param visible  nonzero to show it
 */
void cFERiderManager::setHumanVisible(int i, int visible)
{
    mHumans[i].setVisible(visible);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feridermanager", cFERiderManager_render);
#ifdef SKIP_ASM
/**
 * Renders the front end's shown riders.
 *
 * Sets the graphics manager's front-end textures (cGraphicsMan members: viewport 6's specular texture id to 46 and
 * rim texture id to 47, the specular texture mSpecTexID to effect texture 46), then renders each rider whose
 * mVisible is set (cFERider_render).
 */
void cFERiderManager::render()
{
#if RETAIL_VTABLES
    // The same stores by the retail offsets: one byte pointer for the graphics manager and the riders gives retail's
    // register allocation (the member form swaps two registers). The host's cGraphicsMan members sit 4 bytes later.
    char* riderBase = (char*)GrMan;
    *(int*)(riderBase + 0x24) = 46;
    *(int*)(riderBase + 0x84) = 47;
    *(int*)(riderBase + 0x10A8) = *(int*)(riderBase + 0x1008);
    for (int i = 0; i < kMaxHumans; i++) {
        riderBase = (char*)&mHumans[i];
        if (*(int*)(riderBase + 0xCC8) != 0)
            ((cFERider*)riderBase)->render();
    }
#else
    cGraphicsMan* gfx = GrMan;
    gfx->m_SpecularTextureId[6] = 46;
    gfx->m_RimTextureId[6] = 47;
    gfx->mSpecTexID = gfx->_EffectTexMap[46];
    for (int i = 0; i < kMaxHumans; i++) {
        cFERider* rider = &mHumans[i];
        if (rider->mVisible != 0)
            rider->render();
    }
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("fe/feridermanager", cFERiderManager_update);
#ifdef SKIP_ASM
/**
 * Updates both front-end riders (cFERider_update).
 */
void cFERiderManager::update()
{
    int i;
    for (i = 0; i < kMaxHumans; i++) {
        mHumans[i].update();
    }
}
#endif
