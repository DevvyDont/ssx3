#include "vtable.h"
#include "common.h"
#include "movie/videodriver.h"
#include "render/ps2graphicsman.h"
#include "online/commchannel.h"
#include "placementnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("online/commchannel", cCommChannel_cCommChannel__FPv);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
/**
 * Constructs a comm channel: clears mChannelOpen and mError and installs cCommChannel_vtbl in its vptr.
 *
 * @return @p self
 */
void* cCommChannel_cCommChannel(void* vself)
{
    cCommChannel* self = (cCommChannel*)vself;
    int zero = 0;
    self->mChannelOpen = zero;
    VPTR_OF(cCommChannel, self) = cCommChannel_vtbl;
    self->mError = zero;
    return ((void*)self);
}
#else
/**
 * Constructs a comm channel: closed, with no error.
 */
cCommChannel::cCommChannel() : mChannelOpen(0), mError(0)
{
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C caller (cDSockChannel's constructor in seg_156860).
 *
 * @param vself  the memory to build the channel in
 * @return the channel (@p vself)
 */
void* cCommChannel_cCommChannel(void* vself)
{
    return new (vself) cCommChannel;
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("online/commchannel", cCommChannel__cCommChannel);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
/**
 * Destroys a comm channel: restores cCommChannel's vtable, then frees the object when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cCommChannel__cCommChannel(cCommChannel* self, int flags)
{
    VPTR_OF(cCommChannel, self) = cCommChannel_vtbl;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a comm channel; it owns nothing.
 */
cCommChannel::~cCommChannel()
{
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C caller (cDSockChannel's
 * destructor in seg_156860).
 *
 * @param flags  g++ destructor flags; bit 0 frees the object
 */
extern "C" void cCommChannel__cCommChannel(cCommChannel* self, int flags)
{
    self->cCommChannel::~cCommChannel();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("online/commchannel", channelOpen__12cCommChannel);
#ifdef SKIP_ASM
/**
 * Opens the channel: clears mError and sets mChannelOpen to 1.
 *
 * @return 1
 */
int cCommChannel::channelOpen()
{
    int one = 1;
    mError = 0;
    mChannelOpen = one;
    return one;
}
#endif

//100%
INCLUDE_ASM("online/commchannel", channelClose__12cCommChannel);
#ifdef SKIP_ASM
/**
 * Closes a comm channel: if it is open, clears mChannelOpen and mError.
 */
void cCommChannel::channelClose()
{
    if (mChannelOpen != 0) {
        mChannelOpen = 0;
        mError = 0;
    }
}
#endif
