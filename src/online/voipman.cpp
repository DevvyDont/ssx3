#include "common.h"
#include "online/privatemessage.h"
#include "util/bxps2memcard.h"
#include "be/beintoption.h"
#include "online/commchannel.h"
#include "online/onlineevent.h"
#include "online/voipman.h"
#include "online/connman.h"
#include "online/buddyman.h"
#include "online/lobbyman.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "placementnew.h"
#include "be/be.h"
#include "be/beintstat.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "dirtysock/tags.h"
#include "fe/debugfe.h"
#include "fe/fereal.h"
#include "fe/ovstate.h"
#include "seg/dirtynet.h"

#ifdef SKIP_ASM
// The inlined std::list constructor: a circular list of just its head node ("StlBlock"). The new node is written and
// read back through a reference to mpHead, as retail does (store and reload off LobbyMan's this, the links through
// the list's).
inline tLobbyEventList::tLobbyEventList()
{
    tEventListNode*& head = mpHead;
    head = (tEventListNode*)cMemMan_alloc(0xC, "StlBlock", 0x20000000, 0);
    mpHead->_M_next = head;
    mpHead->_M_prev = head;
}

extern "C" void vector_cPrivateMessage_M_insert_aux(vector<cPrivateMessage*>* self, cPrivateMessage** pos,
                                                    cPrivateMessage* const& x);
extern "C" void vector_cChallenger_M_insert_aux(vector<cChallenger*>* self, cChallenger** pos, cChallenger* const& x);
extern "C" void connect__8cVoipManUi(cVoipMan* self, unsigned int ip);
extern "C" void turnVoiceOn__8cVoipMan(cVoipMan* self);
extern int cBEOptionInterface_mOption[];
extern "C" void disconnect__8cVoipMan(cVoipMan* self);
extern "C" void turnVoiceOff__8cVoipMan(cVoipMan* self);
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif

//100%
INCLUDE_ASM("online/voipman", createInstance__8cVoipMan);
#ifdef SKIP_ASM
/**
 * Creates the voice-chat manager singleton VoipMan.
 *
 * Allocates 8 bytes tagged "cVoipMan" and runs the constructor cVoipMan::cVoipMan on them.
 * cFEStateMainMenu::onWidgetEvent and cDebugMenuScreen::cDebugMenuScreen call it.
 */
void cVoipMan::createInstance()
{
    VoipMan = new ("cVoipMan", 0x20000000, 0) cVoipMan;
}
#endif

//100%
INCLUDE_ASM("online/voipman", destroyInstance__8cVoipMan);
#ifdef SKIP_ASM
extern "C" void _$_8cVoipMan(cVoipMan* self, int flags);

/**
 * Destroys the voice-chat manager singleton VoipMan, if there is one, and clears the pointer.
 *
 * Calls the deleting destructor cVoipMan::~cVoipMan with flags 3.
 */
void cVoipMan::destroyInstance()
{
    if (VoipMan != 0) {
        delete (cVoipMan*)VoipMan;
        VoipMan = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/voipman", __8cVoipMan);
#ifdef SKIP_ASM
/**
 * Constructs the voice-chat manager: clears its connected word (+0x0) and its voice-on word (+0x4).
 */
cVoipMan::cVoipMan()
{
    mConnected = 0;
    mVoiceOn = 0;
}
#endif

//100%
INCLUDE_ASM("online/voipman", _$_8cVoipMan);
#ifdef SKIP_ASM
/**
 * Destroys the voice-chat manager: disconnects it (cVoipMan::disconnect), then frees the object when bit 0 of g++'s delete flag is set.
 */
cVoipMan::~cVoipMan()
{
    disconnect();
}
#endif

//100%
INCLUDE_ASM("online/voipman", connect__8cVoipManUi);
#ifdef SKIP_ASM
/**
 * Connects voice chat to a peer and turns the voice on or off from the settings.
 *
 * Only when not yet connected: connects the voice module to @p peerAddr on ports 6000/6000 (voipRpc_connect), sets the
 * connected word (+0x0) and applies the voice level cVoipMan::voiceLevel (voipRpc_setVoiceLevel with 85). A level
 * below 10 turns the voice off (cVoipMan::turnVoiceOff); otherwise it is turned on (cVoipMan::turnVoiceOn) when bit 18
 * of the option word cBEOptionInterface_mOption is set. cGameConnMan::connect and the debug front end call it.
 *
 * @param peerAddr  the peer's address
 */
void cVoipMan::connect(unsigned int peerAddr)
{
    if (mConnected == 0) {
        voipRpc_connect(peerAddr, 6000, 6000);
        int n = cVoipMan::voiceLevel;
        mConnected = 1;
        voipRpc_setVoiceLevel(n, 85);
        if (cVoipMan::voiceLevel < 10) {
            turnVoiceOff();
        } else {
            cBE::getBE()->getInterface(4);
            if ((cBEOptionInterface_mOption[0] >> 18) & 1) {
                turnVoiceOn();
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("online/voipman", disconnect__8cVoipMan);
#ifdef SKIP_ASM
extern "C" void voipRpc_disconnect(void* self);

/**
 * Disconnects voice chat: when connected (+0x0), stops the voice module (voipRpc_disconnect) and clears the connected word.
 */
void cVoipMan::disconnect()
{
    if (*(void**)this != 0) {
        voipRpc_disconnect(this);
        *(void**)this = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/voipman", turnVoiceOn__8cVoipMan);
#ifdef SKIP_ASM
/**
 * Turns the voice on (voipRpc_turnVoiceOn) when connected, not already on and the voice level cVoipMan::voiceLevel is
 * at least 10.
 *
 * Sets the voice-on word (+0x4).
 */
void cVoipMan::turnVoiceOn()
{
    if (*(int*)this != 0 && mVoiceOn == 0 && cVoipMan::voiceLevel >= 10) {
        voipRpc_turnVoiceOn();
        mVoiceOn = 1;
    }
}
#endif

//100%
INCLUDE_ASM("online/voipman", turnVoiceOff__8cVoipMan);
#ifdef SKIP_ASM
extern "C" void voipRpc_turnVoiceOff(void* self);

/**
 * Turns the voice off (voipRpc_turnVoiceOff) when connected and on, and clears the voice-on word (+0x4).
 */
void cVoipMan::turnVoiceOff()
{
    if (*(int*)this != 0 && mVoiceOn != 0) {
        voipRpc_turnVoiceOff(this);
        mVoiceOn = 0;
    }
}
#endif

void* voipRpc_getStatusWord_view(void* self) __asm__("voipRpc_getStatusWord");

//100%
INCLUDE_ASM("online/voipman", toggleVoice__8cVoipMan);
#ifdef SKIP_ASM
/**
 * Toggles the voice: turns it off when the voice-on word (+0x4) is set (cVoipMan::turnVoiceOff), else on (cVoipMan::turnVoiceOn).
 */
void cVoipMan::toggleVoice()
{
    if (mVoiceOn != 0) {
        turnVoiceOff();
    } else {
        turnVoiceOn();
    }
}
#endif
//100%
INCLUDE_ASM("online/voipman", func_00266F08);
#ifdef SKIP_ASM
extern "C" int voipRpc_getStatusBit0(void*);

/**
 * Returns bit 0 of the voice module's status word (voipRpc_getStatusBit0) when connected (+0x0).
 *
 * @return that bit, or 0 when not connected
 */
extern "C" int func_00266F08(int* self)
{
    return *self != 0 ? voipRpc_getStatusBit0(self) : 0;
}
#endif

//100%
INCLUDE_ASM("online/voipman", getVoiceStatus__8cVoipMan);
#ifdef SKIP_ASM
/**
 * Returns the voice module's status word (voipRpc_getStatusWord), whether or not voice is connected.
 *
 * LobbyMan::authenticate adds 0x100 to the account's "HWFLAG" when bit 4 of it is set.
 *
 * @return the status word
 */
void* cVoipMan::getVoiceStatus()
{
    return voipRpc_getStatusWord_view(this);
}
#endif

//100%
INCLUDE_ASM("online/voipman", setVoiceLevel__8cVoipManii);
#ifdef SKIP_ASM
/**
 * Sets the voice level: sends @p level and @p maxLevel to the voice module (voipRpc_setVoiceLevel) when connected, and always
 * stores @p a1 in cVoipMan::voiceLevel.
 *
 * cOVState_PAUSE_OPTIONS::onWidgetEvent passes the voice slider value times 10 and the maximum cVoipMan::getVoiceLevel read.
 *
 * @param level  the voice level (below 10 counts as off)
 * @param maxLevel  the second value for the module (the maximum level)
 */
void cVoipMan::setVoiceLevel(int level, int maxLevel)
{
    if (*(int*)this != 0) {
        voipRpc_setVoiceLevel(level, maxLevel);
    }
    cVoipMan::voiceLevel = level;
}
#endif

//100%
INCLUDE_ASM("online/voipman", getVoiceLevel__8cVoipManPvT1);
#ifdef SKIP_ASM
extern "C" void voipRpc_getVoiceLevel(void* a, void* b);

/**
 * Reads two words from the voice module (voipRpc_getVoiceLevel) when connected; otherwise leaves them unchanged.
 *
 * The pause options screen reads them as the current voice level and its maximum.
 *
 * @param outLevel  receives the first word (the level)
 * @param outMax  receives the second word (the maximum)
 */
void cVoipMan::getVoiceLevel(void* outLevel, void* outMax)
{
    if (*(int*)this != 0) {
        voipRpc_getVoiceLevel(outLevel, outMax);
    }
}
#endif

//100%
INCLUDE_ASM("online/voipman", func_00266FC0);
#ifdef SKIP_ASM
/**
 * Returns its first argument unchanged; the variadic arguments are not read.
 *
 * @return @p self
 */
extern "C" void* func_00266FC0(void* self, ...)
{
    return self;
}
#endif
//100%
INCLUDE_ASM("online/voipman", lexicographical_compare);
#ifdef SKIP_ASM
/**
 * Compares two signed char ranges lexicographically.
 *
 * @param first1  start of the first range
 * @param last1   end of the first range
 * @param first2  start of the second range
 * @param last2   end of the second range
 * @return true when the first range sorts before the second (including when it is a proper prefix of it)
 */
extern "C" bool lexicographical_compare(signed char* first1, signed char* last1, signed char* first2, signed char* last2)
{
    while (first1 != last1 && first2 != last2) {
        if (*first1 < *first2)
            return true;
        if (*first2 < *first1)
            return false;
        ++first1;
        ++first2;
    }
    return first1 == last1 && first2 != last2;
}
#endif
//100%
INCLUDE_ASM("online/voipman", __lexicographical_compare_3way);
#ifdef SKIP_ASM
/**
 * Compares two signed char ranges lexicographically, three ways.
 *
 * @param first1  start of the first range
 * @param last1   end of the first range
 * @param first2  start of the second range
 * @param last2   end of the second range
 * @return -1 when the first range sorts first, 1 when the second does, 0 when they are equal
 */
extern "C" int __lexicographical_compare_3way(signed char* first1, signed char* last1, signed char* first2, signed char* last2)
{
    while (first1 != last1 && first2 != last2) {
        if (*first1 < *first2)
            return -1;
        if (*first2 < *first1)
            return 1;
        ++first1;
        ++first2;
    }
    if (first2 == last2)
        return !(first1 == last1);
    else
        return -1;
}
#endif
//100%
INCLUDE_ASM("online/voipman", _List_base_clear);
#ifdef SKIP_ASM
/**
 * Empties a linked list: frees every node after the head node (pointer at +0x4) and links the head node to itself.
 *
 * The layout (allocator word at +0x0, head node at +0x4) is that of LobbyMan's mEventList; the nodes' data is not
 * freed.
 */
extern "C" void _List_base_clear(tLobbyEventList* self)
{
    tEventListNode* head = self->mpHead;
    tEventListNode* cur = (tEventListNode*)head->_M_next;
    while (cur != self->mpHead) {
        tEventListNode* node = cur;
        cur = (tEventListNode*)cur->_M_next;
        operator_delete((int*)node);
    }
    self->mpHead->_M_next = self->mpHead;
    self->mpHead->_M_prev = self->mpHead;
}
#endif

//100%
INCLUDE_ASM("online/voipman", vector_cPrivateMessage_M_insert_aux);
#ifdef SKIP_ASM
static inline cPrivateMessage** sPtrVec7128_allocate(unsigned int n)
{
    if (n == 1)
        return (cPrivateMessage**)cMemMan_alloc(4, "StlBlock", 0x20000000, 0);
    return (cPrivateMessage**)operator_new(n * 4, "StlBlock", 0x20000000, 0);
}

static inline void sPtrVec7128_deallocate(cPrivateMessage** p, unsigned int n)
{
    if (p != 0) {
        if (n == 1)
            operator_delete((int*)p);
        else
            cMemMan_free(p);
    }
}

static inline cPrivateMessage** sPtrVec7128_copy(cPrivateMessage** first, cPrivateMessage** last,
                                                 cPrivateMessage** result)
{
    func_0041610C(result, first, (last - first) * sizeof(void*));
    return result + (last - first);
}

static inline cPrivateMessage** sPtrVec7128_ucopy(cPrivateMessage** first, cPrivateMessage** last,
                                                  cPrivateMessage** result)
{
    return sPtrVec7128_copy(first, last, result);
}

static inline void sPtrVec7128_construct(cPrivateMessage** p, cPrivateMessage* const& v)
{
    if (p != 0)
        *p = v;
}

static inline cPrivateMessage** sPtrVec7128_copy_backward(cPrivateMessage** first, cPrivateMessage** last,
                                                          cPrivateMessage** result)
{
    int n = last - first;
    func_0041610C(result - n, first, n * sizeof(void*));
    return result - n;
}

/**
 * Inserts a pointer into a pointer vector at a position, growing the storage when it is full.
 *
 * Vector words: allocator, start, finish, end of storage. With spare room the tail moves up one slot (func_0041610C);
 * otherwise a block of twice the size (1 when empty; tag "StlBlock") receives the front, the new pointer and the tail,
 * and the old block is freed. BuddyMan::storeMessage uses it for BuddyMan's received-message vector (mMessagesStart).
 *
 * @param pos  where the pointer goes
 * @param x    the pointer to insert
 */
extern "C" void vector_cPrivateMessage_M_insert_aux(vector<cPrivateMessage*>* self, cPrivateMessage** pos,
                                                   cPrivateMessage* const& x)
{
    if (self->_M_finish != self->_M_end_of_storage) {
        if (self->_M_finish != 0)
            *self->_M_finish = self->_M_finish[-1];
        ++self->_M_finish;
        cPrivateMessage* x_copy = x;
        sPtrVec7128_copy_backward(pos, self->_M_finish - 2, self->_M_finish - 1);
        *pos = x_copy;
    } else {
        unsigned int old_size = self->_M_finish - self->_M_start;
        unsigned int len = old_size != 0 ? 2 * old_size : 1;
        cPrivateMessage** new_start = sPtrVec7128_allocate(len);
        cPrivateMessage** new_finish = new_start;
        new_finish = sPtrVec7128_ucopy(self->_M_start, pos, new_start);
        sPtrVec7128_construct(new_finish, x);
        ++new_finish;
        new_finish = sPtrVec7128_ucopy(pos, self->_M_finish, new_finish);
        sPtrVec7128_deallocate(self->_M_start, self->_M_end_of_storage - self->_M_start);
        self->_M_start = new_start;
        self->_M_finish = new_finish;
        self->_M_end_of_storage = new_start + len;
    }
}
#endif

//100%
INCLUDE_ASM("online/voipman", vector_cChallenger_M_insert_aux);
#ifdef SKIP_ASM
static inline cChallenger** sPtrVec72C8_allocate(unsigned int n)
{
    if (n == 1)
        return (cChallenger**)cMemMan_alloc(4, "StlBlock", 0x20000000, 0);
    return (cChallenger**)operator_new(n * 4, "StlBlock", 0x20000000, 0);
}

static inline void sPtrVec72C8_deallocate(cChallenger** p, unsigned int n)
{
    if (p != 0) {
        if (n == 1)
            operator_delete((int*)p);
        else
            cMemMan_free(p);
    }
}

static inline cChallenger** sPtrVec72C8_copy(cChallenger** first, cChallenger** last, cChallenger** result)
{
    func_0041610C(result, first, (last - first) * sizeof(void*));
    return result + (last - first);
}

static inline cChallenger** sPtrVec72C8_ucopy(cChallenger** first, cChallenger** last, cChallenger** result)
{
    return sPtrVec72C8_copy(first, last, result);
}

static inline void sPtrVec72C8_construct(cChallenger** p, cChallenger* const& v)
{
    if (p != 0)
        *p = v;
}

static inline cChallenger** sPtrVec72C8_copy_backward(cChallenger** first, cChallenger** last, cChallenger** result)
{
    int n = last - first;
    func_0041610C(result - n, first, n * sizeof(void*));
    return result - n;
}

/**
 * Inserts a pointer into a pointer vector at a position, growing the storage when it is full.
 *
 * Same code as vector_cPrivateMessage_M_insert_aux. BuddyMan::addChallenge uses it for BuddyMan's challenger vector (mChallengersStart).
 *
 * @param pos  where the pointer goes
 * @param x    the pointer to insert
 */
extern "C" void vector_cChallenger_M_insert_aux(vector<cChallenger*>* self, cChallenger** pos, cChallenger* const& x)
{
    if (self->_M_finish != self->_M_end_of_storage) {
        if (self->_M_finish != 0)
            *self->_M_finish = self->_M_finish[-1];
        ++self->_M_finish;
        cChallenger* x_copy = x;
        sPtrVec72C8_copy_backward(pos, self->_M_finish - 2, self->_M_finish - 1);
        *pos = x_copy;
    } else {
        unsigned int old_size = self->_M_finish - self->_M_start;
        unsigned int len = old_size != 0 ? 2 * old_size : 1;
        cChallenger** new_start = sPtrVec72C8_allocate(len);
        cChallenger** new_finish = new_start;
        new_finish = sPtrVec72C8_ucopy(self->_M_start, pos, new_start);
        sPtrVec72C8_construct(new_finish, x);
        ++new_finish;
        new_finish = sPtrVec72C8_ucopy(pos, self->_M_finish, new_finish);
        sPtrVec72C8_deallocate(self->_M_start, self->_M_end_of_storage - self->_M_start);
        self->_M_start = new_start;
        self->_M_finish = new_finish;
        self->_M_end_of_storage = new_start + len;
    }
}
#endif
