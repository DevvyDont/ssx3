#ifndef ONLINE_PRIVATEMESSAGE_H
#define ONLINE_PRIVATEMESSAGE_H
#pragma interface

// cPrivateMessage: one online private (buddy) message: sender, text and a timestamp string. BuddyMan keeps the received
// ones in an EA STL vector<cPrivateMessage*> (online/buddyman.h mMessagesStart..End); cFEStateReadMessagePopup keeps
// a conversation in another (fe/festatereadmessagepopup.h mMessages). EA's source path is not known (no assert names
// it); the header sits with BuddyMan, its owner.
//
// Size 0x10: [R] every allocation is cMemMan_alloc(0x10, "cPrivateMessage", 0x20000000, 0) / operator new(0x10,
// "cPrivateMessage") (BuddyMan::storeMessage in online/lobbyman, cFEStateReadMessagePopup::addOwnReply /
// cFEStateReadMessagePopup::collectSenderMessages in fe/festatereadmessagepopup), each
// followed by the inline ctor (vptr, then three cBXString ctors). [P] the preview's linkonce _vt$15cPrivateMessage,
// _$_15cPrivateMessage (its out-of-line dtor) and vector<const cPrivateMessage*, BXAllocator<..>>. Not in On Tour's
// DWARF. No base class: the class's only virtual is its destructor, so g++ 2.95 puts the vptr after the data (0xC).
// Vtable cPrivateMessage_vtbl (0x0046D8C0, 1 slot: the deleting dtor _$_15cPrivateMessage; `_vt$15cPrivateMessage`
// is bound to it). Methods: _$_15cPrivateMessage (fe/all_in_one_festate, 0x1DCAF0) and its out-of-line twin
// cPrivateMessage__cPrivateMessage1 (online/all_in_one_network, C): vptr, then cBXString dtors on +8, +4, +0, delete
// when
// flags & 1. The constructors are inline (retail inlines them at every allocation).
//
// A real C++ class (`#pragma interface`). Evidence tags: [R] retail allocation, inline constructor and destructor; [P]
// preview symbols; [U] how retail code uses the field. The member names are ours, from what the constructors are given.

#include "layout.h"
#include "vtable.h"
#include "bx/bxstring.h"
#include "bx/memman.h"              // __builtin_delete (the destructor's delete)

struct cPrivateMessage {
    cBXString mSender;              // 0x0 [R] ctor cBXString(name) first; dtor destroys it last; [U] BuddyMan::onReceiveMessage
                                    //     passes the TagField "USER" (BuddyMan::storeMessage name); cFEStateReadMessagePopup::addOwnReply the own persona;
                                    //     cFEStateReadMessagePopup::collectSenderMessages compares it with cFEStateReadMessagePopup::mszSender (strcasecmp)
    cBXString mText;                // 0x4 [R] ctor second; [U] BuddyMan::onReceiveMessage: "SUBJ" + "BODY"; cFEStateReadMessagePopup::addOwnReply:
                                    //     the reply text
    cBXString mDate;                // 0x8 [R] ctor third; [U] BuddyMan::onReceiveMessage: the "TIME" field printed as
                                    //     "%02d/%02d/%02d %02d:%02d"; cFEStateReadMessagePopup::addOwnReply: str_empty_d (""); the popup shows
                                    //     it in its "TextFromX" line
    //   the vptr 0xC [R] the ctors and both dtors store cPrivateMessage_vtbl here; [P] _vt$15cPrivateMessage

    // [R] the inline ctors: the vptr, then cBXString(const char*) on each string (BuddyMan::storeMessage,
    // cFEStateReadMessagePopup::addOwnReply) or the implicit copy (cFEStateReadMessagePopup::collectSenderMessages).
    cPrivateMessage(const char* sender, const char* text, const char* date)
        : mSender(sender), mText(text), mDate(date) {}
    virtual ~cPrivateMessage() {}     // 1 (_$_15cPrivateMessage)
};

CHECK_OFFSET(cPrivateMessage, mSender, 0x0);
CHECK_OFFSET(cPrivateMessage, mText, 0x4);
CHECK_OFFSET(cPrivateMessage, mDate, 0x8);
CHECK_SIZE(cPrivateMessage, 0x10);
RETAIL_VTABLE_ALIAS("_vt$15cPrivateMessage", "cPrivateMessage_vtbl")

extern char cPrivateMessage_vtbl[];

#endif /* ONLINE_PRIVATEMESSAGE_H */
