#ifndef ONLINE_EVENT_H
#define ONLINE_EVENT_H
#pragma interface

// online::Event: the root of the online event classes (online/onlineevent.h), on its own for code that only reads an
// event's type.

#include "layout.h"

namespace online {

struct Event {
    int mType;                      // 0x0 tNetEventType
    //   vptr 0x4

    Event(int type) : mType(type) {}
    virtual ~Event() {}
    virtual Event* clone() const;   // a copy on the heap: every state that queues an event has its own
};

} // namespace online

typedef online::Event online_Event;

CHECK_OFFSET(online_Event, mType, 0x0);
CHECK_SIZE(online_Event, 0x8);

#endif /* ONLINE_EVENT_H */
