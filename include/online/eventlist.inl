// Queueing an event (LobbyMan::postEvent, sEventList::push_back). Not in the headers: a header's string literals would
// land in every unit that includes it.

inline tEventListIter sEventList::insert(tEventListIter pos, online_Event* const& x)
{
    tEventListNode* node = (tEventListNode*)operator new(sizeof(tEventListNode), "StlBlock", 0x20000000, 0);
    online_Event** data = &node->_M_data;
    if (data != 0) {
        *data = x;
    }
    node->_M_next = pos.node;
    node->_M_prev = pos.node->_M_prev;
    ((tEventListNode*)pos.node->_M_prev)->_M_next = node;
    pos.node->_M_prev = node;
    return node;
}

inline void sEventList::push_back(online_Event* const& x)
{
    insert(end(), x);
}

inline void LobbyMan::postEvent(int type)
{
    mEventList.push_back(new ("NetEvent", 0x20000000, 0) online_Event(type));
}

inline void LobbyMan::postEvent(online_Event* event)
{
    mEventList.push_back(event);
}
