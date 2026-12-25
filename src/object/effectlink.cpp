#include "common.h"
#include "render/particle.h"
#include "object/instancenode.h"
#include "object/flexbridgenode.h"
#include "object/effectmodifier.h"
#include "object/effectlink.h"
#include "ui/uithing.h"

//100%
INCLUDE_ASM("object/effectlink", add__11cEffectLinkP11cEffectLink);
#ifdef SKIP_ASM
/**
 * Inserts an effect link into the chain directly after another.
 *
 * @param other  link to insert
 */
void cEffectLink::add(cEffectLink* other)
{
    if (Next != 0) {
        Next->Prev = other;
    }
    other->Prev = this;
    other->Next = Next;
    Next = other;
}
#endif

//100%
INCLUDE_ASM("object/effectlink", append__11cEffectLinkP11cEffectLink);
#ifdef SKIP_ASM
/**
 * Appends a link at the end of an effect list.
 *
 * Walks Next from this link to the last link, then sets @p other's Next to 0 and its Prev to that last link and makes
 * it the last link's Next. Callers pass a tModifierBlock's effect list head (+0x10).
 *
 * @param other  the link to append (On Tour effect)
 */
void cEffectLink::append(cEffectLink* other)
{
    cEffectLink* last = this;
    while (last->Next != 0) {
        last = last->Next;
    }
    other->Next = 0;
    other->Prev = last;
    last->Next = other;
}
#endif

//100%
INCLUDE_ASM("object/effectlink", unlink__11cEffectLink);
#ifdef SKIP_ASM
/**
 * Removes a link from its effect list.
 *
 * Points the next link's Prev at this link's Prev and the previous link's Next at this link's Next (each only when
 * present), then clears this link's Next and Prev.
 *
 */
void cEffectLink::unlink()
{
    if (Next != 0) {
        Next->Prev = Prev;
    }
    if (Prev != 0) {
        Prev->Next = Next;
    }
    Next = 0;
    Prev = 0;
}
#endif
