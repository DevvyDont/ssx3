#include "common.h"
#include "bx/memman.h"
#include "fe/fereal.h"
#include "be/bestate.h"
#include "camera/cameraalgolist.h"
#include "be/beintaggression.h"
#include "be/beintmission.h"
#include "be/beintbagt.h"
#include "be/beintoption.h"
#include "be/beintstat.h"
#include "be/beintplayer.h"
#include "be/beintscore.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("be/bedbreward_rest", cCameraAlgoList_cCameraAlgoList__FPv);
#ifdef SKIP_ASM
/**
 * Constructs an empty camera algorithm list: Head and Length are 0.
 */
cCameraAlgoList::cCameraAlgoList()
{
    Head = 0;
    Length = 0;
}
#endif

//100%
INCLUDE_ASM("be/bedbreward_rest", _$_15cCameraAlgoList);
#ifdef SKIP_ASM
/**
 * Destroys a camera algorithm list: frees its nodes, then the object itself when asked to.
 *
 * cCameraAlgoList_removeAll() deletes every node and the algorithms the list owns.
 */
cCameraAlgoList::~cCameraAlgoList()
{
    removeAll();
}
#endif
