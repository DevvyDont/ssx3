#ifndef ONLINE_EVENT_H
#define ONLINE_EVENT_H
#pragma interface

// online::Event alone: the root of the online event classes (online/onlineevent.h declares the subclasses), for code
// that only reads an event's type. The `_vt$` equates (RETAIL_VTABLE_ALIAS, one per event class) stay in
// online/onlineevent.h: each one puts an undefined vtable symbol into every object that includes it, used or not.
// `#pragma interface` as there: no unit emits the vtable or an inline copy. g++ 2.95 still names `_vt$Q26online5Event`
// as an undefined symbol in an including object (one name, no relocation; nm --defined-only lists don't change).

#include "layout.h"

// online::Event: size 8 ([R] online_Event_clone allocates 8; LobbyMan_cancelChallenge / LobbyMan_sendLockChallenge /
// cSetupMan_update post plain 8-byte events of types 218, 238, 246, 256, 272 ...). Vtable online_Event_vtbl
// (0x004812B0). The root of the event classes: one data member and the two virtuals, so g++ 2.95 puts the vptr after
// mType, at 0x4.
namespace online {

struct Event {
    int mType;                      // 0x0 [R] every poster stores it first (222 chat, 226 news, 227 find player,
                                    //     229 ping, 251/252 setup updates, 258 error, 259 buddy error, 269 user record,
                                    //     278 net error, ...); [U] the front end switches on it
    //   vptr 0x4 [R] online_Event_vtbl (clone, destructors)

    // Inline ([R] every posting site and clone builds the event in place: the type, then the vptr).
    Event(int type) : mType(type) {}
    // 1 Inline: every derived destructor in online/all_in_one_network ends with its vptr store. Its out-of-line copy
    // _$_Q26online5Event (the preview's name) stays a C function there; bx/bxstringctor's two setup events call it.
    virtual ~Event() {}
    virtual Event* clone() const __asm__("online_Event_clone");    // 2 a heap copy (online/all_in_one_network)
};

} // namespace online

typedef online::Event online_Event;

CHECK_OFFSET(online_Event, mType, 0x0);
CHECK_SIZE(online_Event, 0x8);

#endif /* ONLINE_EVENT_H */
