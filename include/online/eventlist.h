#ifndef ONLINE_EVENTLIST_H
#define ONLINE_EVENTLIST_H

// The front end's online-event queues: g++ 2.95 std::list<online::Event*, BXAllocator>. Two owners keep one:
// LobbyMan::mEventList (online/lobbyman.h, tLobbyEventList) and cFEStateNet::mMsgList (fe/festatenet.h). [R] both
// are the same list: cFEStateNet's destructor empties its list with sEventList::clear, and both owners allocate
// the head node the same way (cMemMan_alloc(0xC, "StlBlock"), linked to itself).
//
// The list is the allocator (one word: BXAllocator is stateful) and the pointer to the list's head node (a 0xC-byte
// node: next, prev, value; the list is circular through it, so the head's next is the first event). The node is the
// library's _List_node<online::Event*> (below).
// The list node, from the library itself (views group D: sMsgListNode_00261970 / sMsgListNode_002618C0 in
// dirtysock/tagsunk). [L] gcc-2.95.3 libstdc++/stl/stl_list.h, verbatim:
//
//   Copyright (c) 1994 Hewlett-Packard Company
//   Copyright (c) 1996,1997 Silicon Graphics Computer Systems, Inc.
//   Permission to use, copy, modify, distribute and sell this software and its documentation for any purpose is
//   hereby granted without fee, provided that the above copyright notice appear in all copies and that both that
//   copyright notice and this permission notice appear in supporting documentation. Hewlett-Packard Company and
//   Silicon Graphics make no representations about the suitability of this software for any purpose. It is provided
//   "as is" without express or implied warranty.
//
// [R] the event-list code allocates each node as operator new(0xC, "StlBlock") and links it exactly as
// _List_base / list::insert do (next, prev, then the value at 0x8). The links are void* in the library, so a walk
// casts them back to the node type. A unit that also includes the real <list> must not include this definition.

#include "layout.h"
#include "bx/memnew.h"

namespace online {
struct Event;                       // online/onlineevent.h
}
typedef online::Event online_Event;

template <class _Tp>
struct _List_node {
    void* _M_next;                  // 0x0 [L]; [R] the next node (the head's next is the first event)
    void* _M_prev;                  // 0x4 [L]; [R] the previous node
    _Tp _M_data;                    // 0x8 [L]; [R] the online::Event*
};

// CHECK_SIZE / CHECK_OFFSET cannot paste a template-id, so the checks are spelled out.
#ifndef DECOMP_NO_LAYOUT_CHECKS
typedef char check_List_node_online_Event_size[(sizeof(_List_node<online_Event*>) == 0xC) ? 1 : -1];
typedef char check_List_node_online_Event_M_data[(DECOMP_OFFSETOF(_List_node<online_Event*>, _M_data) == 0x8) ? 1 : -1];
#endif

// The list's node and iterator as the inlined list code uses them ([L] stl_list.h's _List_iterator holds one node
// pointer; its copy constructor makes it a class, so the inlined code passes and returns it in stack temporaries, as
// retail does). The two names are ours.
typedef _List_node<online_Event*> tEventListNode;

struct tEventListIter {
    tEventListNode* node;
    tEventListIter(tEventListNode* x) : node(x) {}
    tEventListIter(const tEventListIter& x) : node(x.node) {}
};

// sEventList (name ours): the list's two words and the list members both owners inline. It has no constructor or
// destructor: each owner builds and frees the head node itself with its own unit's "StlBlock" tag (LobbyMan through
// tLobbyEventList's inline constructor / destructor, cFEStateNet in its own constructor / destructor).
struct sEventList {
    int mAllocator;                 // 0x0 [R] BXAllocator (the ctor stores it before allocating the head node)
    tEventListNode* mpHead;         // 0x4 [R] the head node ("StlBlock", 0xC bytes); [U] new events are linked in
                                    //     before it (push_back); head->_M_next == mpHead means empty

    void clear();

    // [L] The list members the two owners' code inlines: the allocator takes a node from cMemMan_alloc (tag
    // "StlBlock") and frees it with the global operator delete.
    tEventListIter begin() { return (tEventListNode*)mpHead->_M_next; }
    tEventListIter end() { return mpHead; }
    tEventListIter insert(tEventListIter pos, online_Event* const& x);  // this and push_back: online/eventlist.inl
    void push_back(online_Event* const& x);
    tEventListIter erase(tEventListIter pos)
    {
        tEventListNode* next = (tEventListNode*)pos.node->_M_next;
        tEventListNode* prev = (tEventListNode*)pos.node->_M_prev;
        prev->_M_next = next;
        next->_M_prev = prev;
        ::operator delete(pos.node);
        return next;
    }
    tEventListNode* first() { return (tEventListNode*)mpHead->_M_next; }
    online_Event* front() { return begin().node->_M_data; }
    void pop_front() { erase(begin()); }
};

CHECK_OFFSET(sEventList, mAllocator, 0x0);
CHECK_OFFSET(sEventList, mpHead, 0x4);
CHECK_SIZE(sEventList, 0x8);

#endif /* ONLINE_EVENTLIST_H */
