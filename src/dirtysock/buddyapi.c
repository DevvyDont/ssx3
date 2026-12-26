#include "common.h"
#include "eevarargs.h"
#include "seg/buddyapi.h"
#include "dirtysock/sortlist.h"
#include "dirtysock/tags.h"
#include "ealib/lobbyapi.h"
#include "libc.h"
#include "seg/dirtynet.h"

//100%
INCLUDE_ASM("dirtysock/buddyapi", LobbyUtil_findCodeName);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sE { int key; short code; short pad; char* name; };
extern struct sE LobbyUtil_codeNameTable[];
/**
 * Finds the first table entry for a key whose code is in a list, and copies its name.
 *
 * Scans LobbyUtil_codeNameTable (12-byte entries: key, code, name; ended by key 0) for entries with @p key; for the first whose code
 * is among the @p n codes of @p list, copies its name into @p x with cDirtysock_tag_TagFieldDupl. BuddyApi_parsePresence calls
 * it; @p self is not used.
 *
 * @param key  the key to match
 * @param list  the accepted codes
 * @param n  how many codes
 * @param x  the name output
 * @param y  the output size
 * @return the matched code, or 0
 */
short LobbyUtil_findCodeName(void* self, int key, short* list, int n, char* x, int y) {
    int i, j;
    if (LobbyUtil_codeNameTable[0].key) {
        for (i = 0; LobbyUtil_codeNameTable[i].key; i++) {
            if (LobbyUtil_codeNameTable[i].key == key) {
                for (j = 0; j < n; j++) {
                    if (list[j] == LobbyUtil_codeNameTable[i].code) {
                        cDirtysock_tag_TagFieldDupl(x, y, LobbyUtil_codeNameTable[i].name);
                        return LobbyUtil_codeNameTable[i].code;
                    }
                }
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_debugPrintf);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Formats a debug line for a buddy-API object and passes it to its log callback.
 *
 * Formats into a 4 KB stack buffer (vsprintf, vsprintf) and, when the callback at +0x508 is set, calls it with the
 * user word at +0x504 and the text.
 *
 * @param buddyApi  the buddy-API object
 * @param fmt  the printf format, followed by its arguments
 */
void BuddyApi_debugPrintf(BuddyApiRefT* buddyApi, const char* fmt, ...) {
    char buf[0x1000];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    if (buddyApi->mpDebugProc) {
        buddyApi->mpDebugProc(buddyApi->mpDebugData, buf);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_logPacket);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern char str_null_data_b_FF40[] __asm__("str_null_data_b");
extern char str_binary_data_b_FF40[] __asm__("str_binary_data_b");
extern char str_long_data_b_FF40[] __asm__("str_long_data_b");
extern char D_004A4AD0_FF40[] __asm__("D_004A4AD0");
struct I_FF40 { int f0; int f4; int f8; char *fC; };

void BuddyApi_logPacket_impl(char *self, char *x, struct I_FF40 *info) __asm__("BuddyApi_logPacket");
/**
 * Logs a buddy packet: its tags and a summary of its text.
 *
 * Prints @p x and two four-letter tags ("%s%c%c%c%c/%c%c%c%c", via BuddyApi_debugPrintf): @p info's [1] and [2]; a [1] of -1
 * prints "****" with [2] shown as "conn" (-1), "disc" (0xFEFEFEFE) or "----", and a [2] of 0 prints "----". Then the
 * text at @p info [3]: " [null data]" when empty, " [binary data]" when it has a control character other than tab, line
 * feed or carriage return, " [long data]" at 513 characters or more, else the text itself.
 *
 * @param x  the line prefix (such as "send: ")
 * @param info  the packet: [1] command tag, [2] kind, [3] text
 */
void BuddyApi_logPacket_impl(char *self, char *x, struct I_FF40 *info) {
    int cmdTag, kindTag;
    int n, flag;
    int cr;
    char *scanPos;
    char *bodyText = info->fC;

    kindTag = info->f8;
    if (kindTag == 0) kindTag = 0x2D2D2D2D;
    cmdTag = info->f4;
    if (cmdTag == -1) {
        cmdTag = 0x2A2A2A2A;
        if (kindTag == -1) {
            kindTag = 0x636F6E6E;
        } else if (kindTag == (int)0xFEFEFEFE) {
            kindTag = 0x64697363;
        } else {
            kindTag = 0x2D2D2D2D;
        }
    }
    BuddyApi_debugPrintf(self, "%s%c%c%c%c/%c%c%c%c\n", x,
                         cmdTag >> 24, cmdTag >> 16, cmdTag >> 8, cmdTag,
                         kindTag >> 24, kindTag >> 16, kindTag >> 8, kindTag);
    n = 0;
    flag = 0;
    if (*bodyText != 0 && *bodyText < 0x7F) {
        cr = 13;
        scanPos = bodyText;        do {
            unsigned char curByte = *scanPos;
            char ch = *scanPos;
            if (ch < 0x20) {
                if ((unsigned)(curByte - 9) < 2) continue;
                if (ch != cr) {
                    flag = 1;
                    break;
                }
            }
        } while (scanPos++, n++, *scanPos != 0 && *scanPos < 0x7F);
    }
    if (n == 0) {
        BuddyApi_debugPrintf(self, str_null_data_b_FF40);
    } else if (flag == 1) {
        BuddyApi_debugPrintf(self, str_binary_data_b_FF40);
    } else if (n >= 513) {
        BuddyApi_debugPrintf(self, str_long_data_b_FF40);
    } else {
        BuddyApi_debugPrintf(self, D_004A4AD0_FF40, bodyText);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_sendCommand);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern char str_send[];
extern int NetSession_send_view(int, int, int, int, int) __asm__("NetSession_send");
extern void BuddyApi_logPacket(int*, char*, int*);
/**
 * Sends a buddy command packet and logs it.
 *
 * Calls NetSession_send on the connection at @p buddyApi [1] with the command tag and message, then, when a log callback
 * is set (+0x508), logs it with BuddyApi_logPacket and the prefix "send: ".
 *
 * @param buddyApi  the buddy-API object
 * @param cmdTag  the four-letter command tag
 * @param message  the message text
 */
void BuddyApi_sendCommand(int* buddyApi, int cmdTag, int message) {
    int logInfo[4];
    NetSession_send_view(buddyApi[1], cmdTag, 0, message, -1);
    if (buddyApi[1288 / 4]) {
        logInfo[1] = cmdTag;
        logInfo[3] = message;
        logInfo[2] = 0;
        logInfo[0] = 0;
        BuddyApi_logPacket(buddyApi, str_send, logInfo);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_stripNameSuffix);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Cuts a buddy name at the first '@' and then at the first '/', in place.
 *
 * BuddyApi_update calls it.
 *
 * @param name  the name to shorten
 */
void BuddyApi_stripNameSuffix(char* name) {
    char* sep = strchr(name, '@');
    if (sep) *sep = 0;
    sep = strchr(name, '/');
    if (sep) *sep = 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_deliverChatMessage);
#ifdef SKIP_ASM
/**
 * Splits the sender of a received buddy message into user, domain and resource fields and hands it to the message
 * callback as a 'chat' message.
 *
 * Copies the message's tag text (@p ev[3]) into a 0x800-byte local buffer, reads its USER field, and rewrites it:
 * "user@domain/resource" becomes USER=user, DOMN=domain and RSRC=resource (each part only when its separator is
 * present). Then points ev[3] at the rewritten buffer, sets the message kind ev[0] to 'chat' and calls the receive
 * callback at +0x4B0 with the user data at +0x4AC (both set by BuddyApi_setReceiveCallback). BuddyApi_update calls it for a 'RECV'
 * packet when that callback is set.
 *
 * @param ev  the message being dispatched: kind at [0], tag text at [3] (replaced by a pointer to a stack buffer)
 */
void BuddyApi_deliverChatMessage(char* self, int* ev) {
    char tag[0x800];
    char name[0x100];
    char* nm;
    char* domainSep;
    char* resourceSep;
    cDirtysock_tag_TagFieldDupl(tag, 0x800, (char*)ev[3]);
    cDirtysock_tag_TagFieldGetString(((char*)cDirtysock_tag_TagFieldFind(tag, "USER")), (char*)name, 0x100, "");
    nm = (char*)name;
    cDirtysock_tag_TagFieldDelete(tag, "USER");
    domainSep = strchr(nm, '@');
    if (domainSep) *domainSep = 0;
    cDirtysock_tag_TagFieldSetString(tag, 0x800, "USER", nm);
    if (domainSep) {
        nm = domainSep + 1;
        resourceSep = strchr(nm, '/');
        if (resourceSep) *resourceSep = 0;
        cDirtysock_tag_TagFieldSetString(tag, 0x800, "DOMN", nm);
        if (resourceSep) {
            cDirtysock_tag_TagFieldSetString(tag, 0x800, "RSRC", resourceSep + 1);
        }
    }
    ev[3] = (int)tag;
    ev[0] = 0x63686174;
    (*(void (**)(char*, int*, int))(self + 0x4B0))(self, ev, *(int*)(self + 0x4AC));
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_parsePresence);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Fills the output record from the event tag fields.
/**
 * Fills a roster entry's presence (show state, product, presence text, language) from a 'PGET' presence packet.
 *
 * Entry layout used here: +0x40 product name (20 bytes), +0x54 presence text (80), +0xA4 two-letter language code plus
 * NUL, +0xA7 show index, +0xA8 flags. The show index is the position of the packet's SHOW text in BuddyApi_showNameTable ("DISC",
 * "CHAT", "AWAY", "XA", "DND", "PASS"; 0 when none matches, via strcmp strcmp). A PROD field sets flag 0x2000
 * and its text is the presence text; then the product name comes from LobbyUtil_findCodeName (the product-key/language string
 * table, empty in retail) and the language is our own first language (+0x30C). Without PROD, it reads the STAT field,
 * takes its 'P' sub-field as the product key, and looks for a sub-field named by each of our languages (+0x308 codes at
 * +0x30C) in turn: the first found gives the presence text and the language. When none is found the language is
 * whatever LobbyUtil_findCodeName matches for all our languages (0 in retail).
 *
 * @param ev  the received packet (tag text at +0xC)
 * @param out  the roster entry to fill
 */
void BuddyApi_parsePresence(BuddyApiRefT* self, char* ev, char* out) {
    char key[3];
    char buf[0x100];
    short langCode;
    int w;
    int i = 0;
    int fourcc;
    char* foundField;
    char* langSlot;
    out[167] = 0;
    out[164] = 0;
    out[84] = 0;
    out[0x40] = 0;
    cDirtysock_tag_TagFieldGetString(((char*)cDirtysock_tag_TagFieldFind(*(char**)(ev + 0xC), "SHOW")), buf, 0x100, "");
    while (i < 6) {
        if (strcmp((const char*)BuddyApi_showNameTable[i], buf) == 0) {
            out[167] = i;
            break;
        }
        i++;
    }
    foundField = ((char*)cDirtysock_tag_TagFieldFind(*(char**)(ev + 0xC), "PROD"));
    if (foundField) {
        *(int*)(out + 0xA8) |= 0x2000;
    }
    cDirtysock_tag_TagFieldGetString(foundField, out + 0x54, 80, "");
    if (out[84] != 0) {
        LobbyUtil_findCodeName(((char*)self), self->mProductKey, (short*)(&self->mLangs[0]), 1, out + 0x40, 20);
        out[164] = *(unsigned short*)&self->mLangs[0] >> 8;
        w = self->mLangs[0];
        out[166] = 0;
        out[165] = w;
    } else {
        i = 0;
        cDirtysock_tag_TagFieldGetString(((char*)cDirtysock_tag_TagFieldFind(*(char**)(ev + 0xC), "STAT")), buf, 0x100,
            "");
        fourcc = cDirtysock_tag_TagFieldGetFourCC(((char*)cDirtysock_tag_TagFieldFind(buf, "P")), 0);
        if (self->mNumLangs > 0) {
            langSlot = (char*)&self->mLangs[0];
            for (; i < self->mNumLangs; i++, langSlot += 2) {
                short w = *(short*)langSlot;
                key[0] = w >> 8;
                key[1] = w;
                key[2] = 0;
                foundField = ((char*)cDirtysock_tag_TagFieldFind(buf, key));
                if (foundField) {
                    unsigned char langHigh, langLow;
                    cDirtysock_tag_TagFieldGetString(foundField, out + 0x54, 80, "");
                    langLow = key[1];
                    langHigh = key[0];
                    out[164] = langHigh;
                    out[165] = langLow;
                    out[166] = 0;
                    langCode = (short)((((int)(langLow << 24) >> 8) | (langHigh << 24)) >> 16);
                    LobbyUtil_findCodeName(((char*)self), fourcc, &langCode, 1, out + 0x40, 20);
                    break;
                }
            }
        }
        if (out[164] == 0) {
            int matchedCode = LobbyUtil_findCodeName(((char*)self), fourcc, (short*)(&self->mLangs[0]), self->mNumLangs, out + 0x40, 20);
            short matchedShort = matchedCode;
            out[166] = 0;
            langCode = matchedCode;
            out[164] = matchedShort >> 8;
            out[165] = matchedShort;
        }
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_sendPresence);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Sends the buddy client's presence to the server as a 'PSET' packet.
 *
 * When a product key is set (+0x1C) it is stored as the 'P' field of the status text at +0x140. The packet is the base
 * presence at +0x240 (RSRC and SHOW, built by BuddyApi_setPresence) plus STAT (+0x140) and PROD (+0x40) when those are
 * non-empty, sent with BuddyApi_sendCommand. Clears the pending-send time at +0x2C0.
 *
 * @param buddyRef  the BuddyApi state
 */
void BuddyApi_sendPresence(BuddyApiRefT* buddyRef) {
    char buf[0x200];
    if (buddyRef->mProductKey) {
        cDirtysock_tag_TagFieldSetFourCC(buddyRef->mStatText, 0x100, "P", buddyRef->mProductKey);
    }
    cDirtysock_tag_TagFieldDupl(buf, 0x200, buddyRef->mPresence);
    if (buddyRef->mStatText[0]) {
        cDirtysock_tag_TagFieldSetString(buf, 0x200, "STAT", buddyRef->mStatText);
    }
    if (buddyRef->mProdText[0]) {
        cDirtysock_tag_TagFieldSetString(buf, 0x200, "PROD", buddyRef->mProdText);
    }
    BuddyApi_sendCommand((int*)buddyRef, 0x50534554, (int)buf);
    buddyRef->mPresenceSendTime = 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setState);
#ifdef SKIP_ASM
/**
 * Sets the buddy client's connection state and reports it to the connect callback.
 *
 * Stores @p state at +0x8 and, when the connect callback at +0x4C4 is set, calls it with a {'conn', state, 0, 0}
 * message and the user data at +0x4C0. States used: 0 idle, 1 connecting, 2 host lookup failed, 3 connect timed out, 5
 * online, 6 connection lost.
 *
 * @param buddyApi  the BuddyApi state
 * @param state  the new state
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void BuddyApi_setState(int* buddyApi, int state) {
    int event[4];
    buddyApi[2] = state;
    if (buddyApi[1220 / 4]) {
        event[0] = 0x636F6E6E;
        event[1] = state;
        event[2] = 0;
        event[3] = 0;
        ((void (*)(int*, int*, int))buddyApi[1220 / 4])(buddyApi, event, buddyApi[1216 / 4]);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_armRequest);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct S0658E { int kind, seq, deadline, userData, callback; };
struct S0658 { int pad[5]; int mRequestSeq; int pad2[(0x4C8-0x18)/4]; struct S0658E e[1]; };
extern int NetSession_getTick_view(int) __asm__("NetSession_getTick");
/**
 * Arms one of the buddy client's three pending-request slots (0 add, 1 delete, 2 send).
 *
 * The slot is the 0x14-byte record at +0x4C8 + @p idx * 0x14: its kind becomes BuddyApi_requestKindTable[idx] ('addu', 'delu',
 * 'send'), its sequence number the next value of the request counter at +0x14 (which starts at 100), and it keeps the
 * callback, its user data and a deadline of now (NetSession_getTick) + @p ms * 1000 (0 when @p ms is not positive).
 * BuddyApi_update drops the connection when a deadline passes while the callback is still set. Callers pass 600, so
 * @p ms is in seconds.
 *
 * @param buddyRef  the BuddyApi state
 * @param idx  slot index (0 add, 1 delete, 2 send)
 * @param callback  callback for the request's reply
 * @param userData  user data passed to the callback
 * @param ms  timeout in seconds
 */
void BuddyApi_armRequest(struct S0658* buddyRef, int idx, int callback, int userData, int ms) {
    int deadline = 0;
    if (ms > 0) {
        deadline = NetSession_getTick_view(((int*)buddyRef)[1]) + ms * 1000;
    }
    buddyRef->e[idx].kind = BuddyApi_requestKindTable[idx];
    buddyRef->mRequestSeq++;
    buddyRef->e[idx].seq = buddyRef->mRequestSeq;
    buddyRef->e[idx].userData = userData;
    buddyRef->e[idx].callback = callback;
    buddyRef->e[idx].deadline = deadline;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_create);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void* lobbyman_alloc(int);
/**
 * Creates a buddy client (BuddyApi) state block.
 *
 * Allocates 0x50C bytes with lobbyman_alloc and zero-fills them, copies @p product to +0x314 and @p version to +0x354
 * (both sent in the 'AUTH' login), creates the packet session with NetSession_create(0x8000) at +0x4 and starts the request
 * counter (+0x14) at 100. BuddyMan's BuddyMan::createBuddyApi calls it with version "2003-10-20".
 *
 * @param product  product name sent as PROD
 * @param version  version text sent as VERS
 * @return the new state, or 0 when the allocation fails
 */
int* BuddyApi_create(const char* product, const char* version) {
    BuddyApiRefT* buddyApi = (BuddyApiRefT*)lobbyman_alloc(1292);
    if (buddyApi) {
        memset(buddyApi, 0, 1292);
        cDirtysock_tag_TagFieldDupl(buddyApi->mProduct, 0x40, product);
        cDirtysock_tag_TagFieldDupl(buddyApi->mVersion, 0x40, version);
        buddyApi->mpSession = (void*)NetSession_create(0x8000);
        buddyApi->mRequestSeq = 100;
    }
    return (int*)buddyApi;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_destroy);
#ifdef SKIP_ASM
extern void NetSession_destroy_view(int) __asm__("NetSession_destroy");
extern void lobbyman_free(void*);
/**
 * Destroys a buddy client.
 *
 * Destroys a pending host lookup (the object at +0x0, through its slot +0xC), disconnects (BuddyApi_disconnect), frees the
 * roster (BuddyApi_freeRoster), destroys the packet session at +0x4 (NetSession_destroy) and frees the state with lobbyman_free.
 *
 * @param buddyRef  the BuddyApi state
 */
void BuddyApi_destroy(struct BuddyApiRefT* buddyRef) {
    if (((struct HostentT*)buddyRef->mpHostLookup)) {
        ((void (*)(struct S07A0Obj*))((struct HostentT*)buddyRef->mpHostLookup)->Free)(((struct HostentT*)buddyRef->mpHostLookup));
        (*(struct HostentT**)&buddyRef->mpHostLookup) = 0;
    }
    BuddyApi_disconnect(buddyRef);
    BuddyApi_freeRoster(buddyRef);
    NetSession_destroy_view(((int)buddyRef->mpSession));
    lobbyman_free(buddyRef);
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_getState);
#ifdef SKIP_ASM
/**
 * Returns the buddy client's connection state (+0x8; see BuddyApi_setState).
 *
 * @param buddyApi  the BuddyApi state
 * @return the state
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int BuddyApi_getState(int* buddyApi) {
    return buddyApi[2];
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setDebugHook);
#ifdef SKIP_ASM
/**
 * Installs the buddy client's debug-print hook.
 *
 * Stores the context at +0x504 and the print function at +0x508; BuddyApi_debugPrintf and the "send: "/"recv: " traces call it
 * with the context and the formatted text when it is set. Nothing in retail calls this.
 *
 * @param buddyApi  the BuddyApi state
 * @param debugContext  first argument passed to the print function
 * @param debugFunc  the print function (0 disables tracing)
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void BuddyApi_setDebugHook(int* buddyApi, int debugContext, int debugFunc) {
    buddyApi[1284 / 4] = debugContext;
    buddyApi[1288 / 4] = debugFunc;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_configure);
#ifdef SKIP_ASM
/**
 * Sets the buddy client's presence text, product key, languages and name policy before connecting.
 *
 * Copies @p src to +0x2C8 (0x40 bytes, sent as PRES at login) and stores @p key at +0x1C (the product key; BuddyMan
 * passes 'ssx3'). Parses up to four two-letter language codes from @p langCodes into the 16-bit codes at +0x30C,
 * stopping at the first character below 'a', and stores their count at +0x308. Stores @p x at +0x18: when it is 0,
 * buddy names containing '.' are rejected (BuddyApi_addUser, BuddyApi_removeUser) or skipped (roster updates).
 *
 * @param buddyApi  the BuddyApi state
 * @param src  presence text
 * @param key  product key
 * @param langCodes  concatenated lower-case language codes ("en", ...)
 * @param x  nonzero to allow names that contain '.'
 * @return 0
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int BuddyApi_configure(BuddyApiRefT* buddyApi, const char* src, int key, char* langCodes, int x) {
    short* langSlot;
    int j;
    cDirtysock_tag_TagFieldDupl(buddyApi->mPresText, 0x40, src);
    buddyApi->mProductKey = key;
    j = 0;
    langSlot = (short*)(&buddyApi->mLangs[0]);
    do {
        if (langCodes[0] < 97 || langCodes[1] < 97) {
            break;
        }
        *langSlot = 0;
        j++;
        *langSlot = langCodes[0] << 8;
        *langSlot |= langCodes[1];
        langCodes += 2;
        langSlot++;
    } while (j < 4);
    buddyApi->mAllowDottedNames = x;
    buddyApi->mNumLangs = j;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_connect);
#ifdef SKIP_ASM
extern int SocketLookup_view(int, int) __asm__("SocketLookup");
/**
 * Starts connecting the buddy client to a buddy server and prepares the login packet.
 *
 * Disconnects first (BuddyApi_disconnect), stores the connect callback (+0x4C4), its user data (+0x4C0) and the port (+0x10),
 * and builds the 'AUTH' tag text at +0x394: PROD (+0x314), VERS (+0x354), PRES (+0x2C8), then the login. A login
 * without ':' is a login key: USER = @p nick, LKEY = login. Otherwise "user:secret" gives USER = user followed by
 * @p nick (when it fits in 0x100), and LKEY = secret without its leading '$' or PASS = secret. Copies @p nick into
 * +0x494 (0x10 bytes, the resource sent as LRSC), dropping a leading '/' (an overlapping strcpy) and cutting at the
 * next '/'. Then starts the host lookup (+0x0 = SocketLookup(@p serverName, @p ms * 1000)), reports state 1
 * (connecting), sets the connect deadline +0xC to now + @p ms * 1000 and the last show state +0x2C4 to -1.
 * BuddyApi_update finishes the connection.
 *
 * @param serverName  buddy server host name
 * @param port  buddy server port
 * @param ms  timeout in seconds (BuddyMan passes 30)
 * @param host  the login: "user:password", "user:$key" or a bare key
 * @param nick  the resource ("/cso/" + resource from BuddyMan)
 * @param cb  connect callback ('conn' state changes and the 'auth' reply)
 * @param ctx  user data for the callback
 * @return 0
 */
int BuddyApi_connect(BuddyApiRefT* self, int serverName, int port, int ms, char* host, char* nick, int cb, int ctx) {
    char tag[0x100];
    char loginCopy[0x100];
    char* sep;
    char* buf = self->mAuthText;
    char* nickBuf;
    BuddyApi_disconnect((struct BuddyApiRefT*)self);
    self->mpConnectData = (void*)ctx;
    self->mpConnectProc = (void (*)())cb;
    self->mPort = port;
    *buf = 0;
    cDirtysock_tag_TagFieldSetString(buf, 0x100, "PROD", self->mProduct);
    cDirtysock_tag_TagFieldSetString(buf, 0x100, "VERS", self->mVersion);
    cDirtysock_tag_TagFieldSetString(buf, 0x100, "PRES", self->mPresText);
    if (strchr(host, ':') == 0) {
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "USER", nick);
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "LKEY", host);
    } else {
        strncpy(loginCopy, host, 0xFF);
        loginCopy[0xFF] = 0;
        sep = strchr(loginCopy, ':');
        if (sep) {
            *sep = 0;
            cDirtysock_tag_TagFieldDupl(tag, 0x100, loginCopy);
            sep++;
            if ((unsigned int)(strlen(tag) + strlen(nick)) < 0x100) {
                strcat(tag, nick);
            }
            cDirtysock_tag_TagFieldSetString(buf, 0x100, "USER", tag);
            if (*sep == '$') {
                cDirtysock_tag_TagFieldSetString(buf, 0x100, "LKEY", sep + 1);
            } else {
                cDirtysock_tag_TagFieldSetString(buf, 0x100, "PASS", sep);
            }
        }
    }
    nickBuf = self->mResource;
    cDirtysock_tag_TagFieldDupl(nickBuf, 0x10, nick);
    if (*nickBuf == '/') {
        strcpy(nickBuf, (char*)&self->mResource[1]);
    }
    sep = strchr(nickBuf, '/');
    if (sep) *sep = 0;
    *(int*)self = SocketLookup_view(serverName, ms * 1000);
    BuddyApi_setState((int*)self, 1);
    self->mConnectDeadline = NetSession_getTick_view((int)self->mpSession) + ms * 1000;
    self->mLastShow = -1;
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_disconnect);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// (prototype from their definition at line 249)

// (prototype from their definition at line 70)

extern int NetSession_disconnect_view(int) __asm__("NetSession_disconnect");
/**
 * Disconnects the buddy client.
 *
 * Destroys a pending host lookup object (+0x0), sends 'DISC' with empty data (BuddyApi_sendCommand), closes the packet session
 * (NetSession_disconnect on +0x4), reports state 6 when the client was online (5) and then state 0, clears the connect callback
 * (+0x4C4) and frees the roster (BuddyApi_freeRoster).
 *
 * @param buddyRef  the BuddyApi state
 * @return 0
 */
int BuddyApi_disconnect(struct BuddyApiRefT* buddyRef) {
    if (((struct HostentT*)buddyRef->mpHostLookup)) {
        ((void (*)(struct S07A0Obj*))((struct HostentT*)buddyRef->mpHostLookup)->Free)(((struct HostentT*)buddyRef->mpHostLookup));
        (*(struct HostentT**)&buddyRef->mpHostLookup) = 0;
    }
    BuddyApi_sendCommand((int*)buddyRef, 0x44495343, (int)"");
    NetSession_disconnect_view(((int)buddyRef->mpSession));
    if (buddyRef->mState == 5) {
        BuddyApi_setState((int*)buddyRef, 6);
    }
    BuddyApi_setState((int*)buddyRef, 0);
    buddyRef->mpConnectProc = 0;
    BuddyApi_freeRoster(buddyRef);
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_freeRoster);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int HashTable_takeAny_view(int) __asm__("HashTable_takeAny");
extern void* SortList_remove(int, int);
extern void HashTable_destroy_view(int) __asm__("HashTable_destroy");
extern void SortList_destroy_view(int) __asm__("SortList_destroy");
/**
 * Frees the buddy client's roster.
 *
 * When a roster list exists (+0x4A8), frees every entry (taking ids out of the name table +0x4A4 with HashTable_takeAny and
 * removing the entries from the list with SortList_remove), calls the roster callback (+0x4B8, user data +0x4B4) with a
 * {'rost', 0, 0, roster} message, destroys the name table (HashTable_destroy) and the list (SortList_destroy), and clears both
 * pointers and the roster callback and its user data.
 *
 * @param sp  the BuddyApi state
 */
void BuddyApi_freeRoster(struct BuddyApiRefT* sp) {
    int* buddyApi = (int*)sp;
    int event[4];
    int x;
    if (buddyApi[1192 / 4]) {
        while ((x = HashTable_takeAny_view(buddyApi[1188 / 4]))) {
            lobbyman_free(SortList_remove(buddyApi[1192 / 4], x));
        }
        if (buddyApi[1208 / 4]) {
            event[0] = 0x726F7374;
            event[1] = 0;
            event[2] = 0;
            event[3] = buddyApi[1192 / 4];
            ((void (*)(int*, int*, int))buddyApi[1208 / 4])(buddyApi, event, buddyApi[1204 / 4]);
        }
        HashTable_destroy_view(buddyApi[1188 / 4]);
        buddyApi[1188 / 4] = 0;
        SortList_destroy_view(buddyApi[1192 / 4]);
        buddyApi[1192 / 4] = 0;
        buddyApi[1192 / 4] = 0;
        buddyApi[1204 / 4] = 0;
        buddyApi[1208 / 4] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_requestRoster);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int SortList_bumpChanged(int, int);
/**
 * Creates the buddy roster and requests the buddy and ignore lists, once.
 *
 * When no roster exists (+0x4A8): stores the roster callback at +0x4B8 and its user data at +0x4B4, creates the name
 * table +0x4A4 (HashTable_create(1000, 2000)) and the roster list (SortList_create(100, 100, 0)), and sends two 'RGET'
 * packets with LRSC = the resource (+0x494) and PRES = "Y": LIST "B" (buddies) as ID 1 and LIST "I" (ignored users) as
 * ID 2. Marks the roster changed (SortList_bumpChanged). BuddyMan's onconnect calls it after a successful 'auth'.
 *
 * @param rosterCallback  roster callback ('rost' changes, 'endr' when the lists are complete)
 * @param rosterUserData  user data for the callback
 * @return the roster list
 */
void* BuddyApi_requestRoster(BuddyApiRefT* self, int rosterCallback, int rosterUserData) {
    char buf[0x100];
    if ((int)self->mpRoster == 0) {
        char* resourceName = self->mResource;
        self->mpRosterProc = (void (*)())rosterCallback;
        self->mpRosterData = (void*)rosterUserData;
        self->mpNameTable = (void*)HashTable_create(1000, 2000);
        self->mpRoster = (void*)SortList_create(100, 100, 0);
        buf[0] = 0;
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "LRSC", resourceName);
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "LIST", "B");
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "PRES", "Y");
        cDirtysock_tag_TagFieldSetNumber(buf, 0x100, "ID", 1);
        BuddyApi_sendCommand((int*)self, 0x52474554, (int)buf);
        buf[0] = 0;
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "LRSC", resourceName);
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "LIST", "I");
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "PRES", "Y");
        cDirtysock_tag_TagFieldSetNumber(buf, 0x100, "ID", 2);
        BuddyApi_sendCommand((int*)self, 0x52474554, (int)buf);
        SortList_bumpChanged((int)self->mpRoster, 1);
    }
    return self->mpRoster;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_getRoster);
#ifdef SKIP_ASM
/**
 * Returns the buddy client's roster list (+0x4A8; 0 before BuddyApi_requestRoster).
 *
 * @param buddyApi  the BuddyApi state
 * @return the roster list
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int BuddyApi_getRoster(int* buddyApi) {
    return buddyApi[1192 / 4];
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_addUser);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int HashTable_findString(int, int);
extern int SortList_getValue(int, int);
extern int SortList_add(int, int);
extern int HashTable_addString_view(int, int, int) __asm__("HashTable_addString");
typedef struct { char b[0xB8]; } Ent_0E38;
/**
 * Adds a user to the buddy list, the ignore list and/or the presence subscriptions.
 *
 * Returns -3 for a missing record, no flags (+0xA8), an empty name or a name containing '/' or '@' (or '.', unless
 * +0x18 allows it). Arms request slot 0 ('addu') with BuddyApi_armRequest. Without a roster it stops there (returns 0).
 * Otherwise finds the entry by name (HashTable_findString) or adds a 0xB8-byte copy of @p buddyRecord to the roster and name table, ORs
 * the flags in and clears +0xAC. Flag 4 sends 'RADD' with LIST "B", PRES "Y", USER and GROUP (+0x20); flag 0x200 sends
 * 'RADD' with LIST "I"; both carry LRSC and ID = the slot's sequence number (+0x4CC), mark the entry pending (flag
 * 0x10000) and store that number in +0xAC for the reply. Flag 0x800000 sends 'PADD' with USER.
 *
 * @param buddyRecord  the entry to add: name at +0x0, group at +0x20, flags at +0xA8
 * @param callback  callback for the 'addu' reply
 * @param userData  user data for the callback
 * @param timeoutSecs  timeout in seconds
 * @return 0, or -3 when the record is refused
 */
int BuddyApi_addUser(BuddyApiRefT* self, char* buddyRecord, int callback, int userData, int timeoutSecs) {
    char buf[0x100];
    char* ent;
    int x;
    if (buddyRecord == 0 || *(int*)(buddyRecord + 0xA8) == 0 || buddyRecord[0] == 0 || strchr(buddyRecord, '/') != 0)
        return -3;
    if (strchr(buddyRecord, '@') != 0)
        return -3;
    if (self->mAllowDottedNames == 0) {
        if (strchr(buddyRecord, '.') != 0)
            return -3;
    }
    BuddyApi_armRequest((struct S0658*)self, 0, callback, userData, timeoutSecs);
    if ((int)self->mpRoster == 0)
        return 0;
    x = HashTable_findString((int)self->mpNameTable, (int)buddyRecord);
    if (x == 0) {
        ent = (char*)lobbyman_alloc(184);
        *(Ent_0E38*)ent = *(Ent_0E38*)buddyRecord;
        HashTable_addString_view((int)self->mpNameTable, (int)ent, SortList_add((int)self->mpRoster, (int)ent));
    } else {
        ent = (char*)SortList_getValue((int)self->mpRoster, x);
        *(int*)(ent + 0xA8) |= *(int*)(buddyRecord + 0xA8);
    }
    *(int*)(ent + 0xAC) = 0;
    if (*(int*)(buddyRecord + 0xA8) & 4) {
        buf[0] = 0;
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "LRSC", self->mResource);
        cDirtysock_tag_TagFieldSetNumber(buf, 0x100, "ID", self->mRequests[0][1]);
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "LIST", "B");
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "PRES", "Y");
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "USER", buddyRecord);
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "GROUP", buddyRecord + 0x20);
        BuddyApi_sendCommand((int*)self, 0x52414444, (int)buf);
        *(int*)(ent + 0xA8) |= 0x10000;
        *(int*)(ent + 0xAC) = self->mRequestSeq;
    }
    if (*(int*)(buddyRecord + 0xA8) & 0x200) {
        buf[0] = 0;
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "LRSC", self->mResource);
        cDirtysock_tag_TagFieldSetNumber(buf, 0x100, "ID", self->mRequests[0][1]);
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "LIST", "I");
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "USER", buddyRecord);
        BuddyApi_sendCommand((int*)self, 0x52414444, (int)buf);
        *(int*)(ent + 0xA8) |= 0x10000;
        *(int*)(ent + 0xAC) = self->mRequestSeq;
    }
    if (*(int*)(buddyRecord + 0xA8) & 0x800000) {
        buf[0] = 0;
        cDirtysock_tag_TagFieldSetString(buf, 0x100, "USER", buddyRecord);
        BuddyApi_sendCommand((int*)self, 0x50414444, (int)buf);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_removeUser);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void HashTable_removeString_view(int, char*) __asm__("HashTable_removeString");
/**
 * Removes a user from the buddy list, the ignore list and/or the presence subscriptions.
 *
 * Returns -2 without a record or a roster, -3 for a name containing '/' or '@' (or '.', unless +0x18 allows it). Arms
 * request slot 1 ('delu') with BuddyApi_armRequest. When the name is in the roster, clears from its entry the flags that
 * @p name's +0xA8 also has: flag 4 sends 'RDEL' with ID = the slot's sequence number (+0x4E0), LRSC, LIST "B", PRES
 * "Y", USER and GROUP; flag 0x200 sends 'RDEL' with LIST "I"; flag 0x800000 sends 'PDEL'. An entry left without any of
 * the flags 0x100204 is taken out of the name table and freed.
 *
 * @param name  the record: name at +0x0, group at +0x20, flags to remove at +0xA8
 * @param callback  callback for the 'delu' reply
 * @param userData  user data for the callback
 * @param ms  timeout in seconds
 * @return 0 when the entry was found, else -2 or -3
 */
int BuddyApi_removeUser(BuddyApiRefT* self, char* name, int callback, int userData, int ms) {
    char buf[0x100];
    int ret = -2;
    int id;
    char* ent;
    int removedFlags;
    if (name) {
        if ((int)self->mpRoster != 0) {
            if (strchr(name, '/')) return -3;
            if (strchr(name, '@')) return -3;
            if (self->mAllowDottedNames == 0) {
                if (strchr(name, '.')) return -3;
            }
            BuddyApi_armRequest((struct S0658*)self, 1, callback, userData, ms);
            id = HashTable_findString((int)self->mpNameTable, (int)name);
            if (id != 0) {
                ent = (char*)SortList_getValue((int)self->mpRoster, id);
                removedFlags = *(int*)(ent + 0xA8) & *(int*)(name + 0xA8);
                *(int*)(ent + 0xA8) ^= removedFlags;
                if (removedFlags & 4) {
                    buf[0] = 0;
                    cDirtysock_tag_TagFieldSetNumber(buf, 0x100, "ID", self->mRequests[1][1]);
                    cDirtysock_tag_TagFieldSetString(buf, 0x100, "LRSC", self->mResource);
                    cDirtysock_tag_TagFieldSetString(buf, 0x100, "LIST", "B");
                    cDirtysock_tag_TagFieldSetString(buf, 0x100, "PRES", "Y");
                    cDirtysock_tag_TagFieldSetString(buf, 0x100, "USER", name);
                    cDirtysock_tag_TagFieldSetString(buf, 0x100, "GROUP", name + 0x20);
                    BuddyApi_sendCommand((int*)self, 0x5244454C, (int)buf);
                }
                if (removedFlags & 0x200) {
                    buf[0] = 0;
                    cDirtysock_tag_TagFieldSetNumber(buf, 0x100, "ID", self->mRequests[1][1]);
                    cDirtysock_tag_TagFieldSetString(buf, 0x100, "LRSC", self->mResource);
                    cDirtysock_tag_TagFieldSetString(buf, 0x100, "LIST", "I");
                    cDirtysock_tag_TagFieldSetString(buf, 0x100, "USER", name);
                    BuddyApi_sendCommand((int*)self, 0x5244454C, (int)buf);
                }
                if (removedFlags & 0x800000) {
                    buf[0] = 0;
                    cDirtysock_tag_TagFieldSetString(buf, 0x100, "LRSC", self->mResource);
                    cDirtysock_tag_TagFieldSetString(buf, 0x100, "USER", name);
                    BuddyApi_sendCommand((int*)self, 0x5044454C, (int)buf);
                }
                if ((*(int*)(ent + 0xA8) & 0x100204) == 0) {
                    HashTable_removeString_view((int)self->mpNameTable, name);
                    lobbyman_free(SortList_remove((int)self->mpRoster, id));
                }
                ret = 0;
            }
        }
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_findRosterEntry);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Finds a roster entry by user name.
 *
 * @param buddyApi  the BuddyApi state
 * @param buddyName  the user name
 * @return the entry (0xB8 bytes), or 0 when there is no roster or no such name
 */
int BuddyApi_findRosterEntry(int* buddyApi, int buddyName) {
    int rosterEntry = 0;
    if (buddyApi[1188 / 4] && buddyName) {
        int x = HashTable_findString(buddyApi[1188 / 4], buddyName);
        if (x) {
            rosterEntry = SortList_getValue(buddyApi[1192 / 4], x);
        }
    }
    return rosterEntry;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_clearPresenceTexts);
#ifdef SKIP_ASM
/**
 * Clears the buddy client's presence product text (+0x40) and status text (+0x140).
 *
 * @param buddyApi  the BuddyApi state
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void BuddyApi_clearPresenceTexts(char* buddyApi) {
    buddyApi[0x40] = 0;
    buddyApi[320] = 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setProductText);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Sets the product text sent as PROD in the presence (+0x40, 0x100 bytes), when a presence text was set (+0x2C8).
 *
 * @param buddyApi  the BuddyApi state
 * @param src  the product text
 */
void BuddyApi_setProductText(char* buddyApi, const char* src) {
    if (buddyApi[712]) {
        cDirtysock_tag_TagFieldDupl(buddyApi + 0x40, 0x100, src);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setStatusText);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Sets one language's status text in the presence status (STAT, +0x140).
 *
 * Only when @p key is exactly two characters and @p val is not empty. BuddyMan passes ("is playing SSX 3", "en").
 *
 * @param buddyApi  the BuddyApi state
 * @param val  the status text
 * @param key  two-letter language code
 */
void BuddyApi_setStatusText(char* buddyApi, const char* val, const char* key) {
    if (key[0] && key[1] && !key[2] && val[0]) {
        cDirtysock_tag_TagFieldSetString(buddyApi + 0x140, 0x100, key, val);
    }
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setPresence);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Sets the buddy client's resource and show state and sends the presence now or after a delay.
 *
 * Rebuilds the base presence at +0x240 (0x80 bytes): RSRC = @p resourceText and SHOW = BuddyApi_showNameTable[@p st] ("CHAT", "AWAY", "XA",
 * "DND", "PASS" for 1..5, else "DISC"). With no send pending (+0x2C0 == 0) schedules one at now + @p sendDelay; a show state
 * different from the last one (+0x2C4) is recorded and sent at once. Sends with BuddyApi_sendPresence when the time has come;
 * otherwise BuddyApi_update sends it later.
 *
 * @param buddyRef  the BuddyApi state
 * @param resourceText  resource text
 * @param st  show state index
 * @param sendDelay  delay in ticks of NetSession_getTick (BuddyMan passes 2000)
 * @return 0
 */
int BuddyApi_setPresence(BuddyApiRefT* buddyRef, char* resourceText, int st, int sendDelay) {
    unsigned int now = NetSession_getTick_view((int)buddyRef->mpSession);
    int showName;
    char* buf;
    if ((unsigned int)(st - 1) < 5) {
        showName = BuddyApi_showNameTable[st];
    } else {
        showName = BuddyApi_showNameTable[0];
    }
    buf = buddyRef->mPresence;
    *buf = 0;
    cDirtysock_tag_TagFieldSetString(buf, 0x80, "RSRC", resourceText);
    cDirtysock_tag_TagFieldSetString(buf, 0x80, "SHOW", (char*)showName);
    if ((unsigned int)buddyRef->mPresenceSendTime == 0) {
        buddyRef->mPresenceSendTime = now + sendDelay;
    }
    if (buddyRef->mLastShow != st) {
        buddyRef->mLastShow = st;
        buddyRef->mPresenceSendTime = now;
    }
    if (now >= (unsigned int)buddyRef->mPresenceSendTime) {
        BuddyApi_sendPresence(buddyRef);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_sendMessage);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Sends a private message to the buddy server ('SEND').
 *
 * Refused (-3) when the BODY field is 0x40 characters or longer or a SUBJ field has text. Otherwise arms request slot 2
 * ('send') with BuddyApi_armRequest and sends @p tag as a 'SEND' packet.
 *
 * @param buddyRef  the BuddyApi state
 * @param tag  the message tag text (BODY, USER, ...)
 * @param callback  callback for the 'send' reply
 * @param userData  user data for the callback
 * @param timeoutSecs  timeout in seconds
 * @return 0, or -3 when refused
 */
int BuddyApi_sendMessage(int* buddyRef, char* tag, int callback, int userData, int timeoutSecs) {
    if (cDirtysock_tag_TagFieldGetString(((char*)cDirtysock_tag_TagFieldFind(tag, "BODY")), 0, 0, "") < 0x40) {
        if (cDirtysock_tag_TagFieldGetString(((char*)cDirtysock_tag_TagFieldFind(tag, "SUBJ")), 0, 0, "") <= 0) {
            BuddyApi_armRequest(buddyRef, 2, callback, userData, timeoutSecs);
            BuddyApi_sendCommand(buddyRef, 0x53454E44, (int)tag);
            return 0;
        }
    }
    return -3;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_setReceiveCallback);
#ifdef SKIP_ASM
/**
 * Installs the buddy client's receive callback (+0x4B0) and its user data (+0x4AC).
 *
 * The callback gets 'chat' messages (BuddyApi_deliverChatMessage) and 'admn' messages from BuddyApi_update.
 *
 * @param buddyApi  the BuddyApi state
 * @param callback  the callback
 * @param userData  its user data
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void BuddyApi_setReceiveCallback(int* buddyApi, int callback, int userData) {
    buddyApi[1200 / 4] = callback;
    buddyApi[1196 / 4] = userData;
}
#endif

//100%
INCLUDE_ASM("dirtysock/buddyapi", BuddyApi_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern char str_connecting_to_pct_08x_pct_d_b[];
extern char str_PRES_buddy_pct_s_show_pct_d_prod_pct_s_p[];
extern char str_recv[];
extern void f17_5908(int) __asm__("NetSession_update");
extern int NetSession_connect_view(int, int, int) __asm__("NetSession_connect");
extern int NetSession_peek_view(int, int*, int*, char**) __asm__("NetSession_peek");
extern int NetSession_recv_view(int, int, int, int, int) __asm__("NetSession_recv");
extern int SortList_getAt(int, int);
extern int SortList_update_view(int) __asm__("SortList_update");
extern int f17_EED08(int, char*) __asm__("HashTable_removeString");
struct Ev_17D8 {
    int kind;
    int type;
    int arg;
    char* data;
};
struct Obj_17D8 {
    int f0;
    int addr;
    int (*poll)(struct Obj_17D8*);
    void (*destroy)(struct Obj_17D8*);
};
struct Conn_17D8;
typedef void (*Cb_17D8)(struct Conn_17D8*, struct Ev_17D8*, int);
struct Req_17D8 {
    int kind;
    int seq;
    unsigned int timeout;
    int ctx;
    Cb_17D8 cb;
};
struct Conn_17D8 {
    struct Obj_17D8* obj;
    int sess;
    int state;
    unsigned int timeout;
    int port;
    int mRequestSeq;
    int mAllowDottedNames;
    char pad1C[0x2C0 - 0x1C];
    unsigned int mPresenceSendTime;
    char pad2C4[0x394 - 0x2C4];
    char auth[0x4A4 - 0x394];
    int names;
    int roster;
    int admnCtx;
    Cb_17D8 admnCb;
    int rostCtx;
    Cb_17D8 rostCb;
    int rostCount;
    int stateCtx;
    Cb_17D8 stateCb;
    struct Req_17D8 req[3];
    int f504;
    int mpDebugProc;
};
typedef struct { char b[0xB8]; } Ent_17D8;
/**
 * Runs the buddy client: finishes connecting, enforces timeouts, and dispatches every received packet.
 *
 * While connecting, polls the host lookup object (+0x0): on success connects the session (NetSession_connect with its
 * address and the port), traces "connecting to %08x:%d" and sends the 'AUTH' login (+0x394); on failure reports state
 * 2; either way destroys the object. A passed connect deadline (+0xC) reports state 3. Online (state 5) it sends a
 * delayed presence when due (+0x2C0, BuddyApi_sendPresence) and drops the connection (NetSession_disconnect, state 6) when a pending
 * request's deadline passes. In states 3 and 6 every pending request's callback gets its kind with result -4.
 *
 * Then reads packets with NetSession_peek until none is left (each released with NetSession_recv): type -1 reports state 5
 * (result -1) or 6 (0xFEFEFEFE); 'PING' is echoed; 'AUTH' goes to the connect callback as 'auth' (clearing the
 * deadline; an error disconnects with BuddyApi_disconnect); 'RECV' goes to BuddyApi_deliverChatMessage and 'ADMN' to the receive callback
 * as 'admn'; 'SEND' completes request slot 2. 'RGET' with ID 2 gives the expected ignore-list size; 'ROST' adds or
 * updates a roster entry (ID 1 flag 4, ID 2 flag 0x200, clears 0x100000, copies GROUP), counting down the ignore list
 * to send 'endr' to the roster callback. 'PGET' refreshes an entry's presence (BuddyApi_parsePresence) and traces "PRES: ..."
 * when it changed. 'RADD' completes the pending add whose ID matches the entry's +0xAC: an error frees the entry, else
 * the name is replaced by FUSR when given; the slot 0 callback gets 'addu' either way. 'RDEL' with slot 1's ID
 * completes it as 'delu'. Finally, when the roster changed (SortList_update), the roster callback gets 'rost'.
 */
void BuddyApi_update(struct Conn_17D8* self) {
    char name[0x20];
    struct Ev_17D8 ev;
    Ent_17D8 old;
    char* data;
    int done;
    unsigned int now;
    int i;
    int flags;
    int id;
    char* ent;

    now = NetSession_getTick_view(self->sess);
    f17_5908(self->sess);
    memset(&ev, 0, sizeof(ev));
    if (self->stateCb != 0 && self->obj != 0) {
        i = self->obj->poll(self->obj);
        if (i != 0) {
            if (i > 0) {
                NetSession_connect_view(self->sess, self->obj->addr, self->port);
                BuddyApi_debugPrintf((char*)self, str_connecting_to_pct_08x_pct_d_b, self->obj->addr, self->port);
                BuddyApi_sendCommand((int*)self, 0x41555448, (int)self->auth);
            }
            if (i < 0) {
                BuddyApi_setState((int*)self, 2);
                self->stateCb = 0;
            }
            self->obj->destroy(self->obj);
            self->obj = 0;
        }
    }
    if (self->timeout != 0 && self->timeout < now) {
        BuddyApi_setState((int*)self, 3);
        self->stateCb = 0;
    }
    if (self->state == 5) {
        if (self->mPresenceSendTime != 0 && now >= self->mPresenceSendTime) {
            BuddyApi_sendPresence((BuddyApiRefT*)((char*)self));
        }
    }
    if (self->state == 5) {
        for (i = 0; i < 3; i++) {
            if (self->req[i].cb != 0 && self->req[i].timeout != 0 && self->req[i].timeout < now) {
                NetSession_disconnect_view(self->sess);
                BuddyApi_setState((int*)self, 6);
                break;
            }
        }
    }
    if (self->state == 6 || self->state == 3) {
        for (i = 0; i < 3; i++) {
            if (self->req[i].cb != 0) {
                ev.kind = self->req[i].kind;
                ev.arg = -4;
                self->req[i].cb(self, &ev, self->req[i].ctx);
                self->req[i].cb = 0;
            }
        }
    }
    while (NetSession_peek_view(self->sess, &ev.type, &ev.arg, &data) >= 0) {
        done = 0;
        ev.data = data;
        if (self->mpDebugProc != 0) {
            BuddyApi_logPacket((int*)self, str_recv, (int*)&ev);
        }
        if (ev.type == -1) {
            if (ev.arg == -1) {
                BuddyApi_setState((int*)self, 5);
            }
            if (ev.type == -1 && ev.arg == (int)0xFEFEFEFE) {
                BuddyApi_setState((int*)self, 6);
            }
        }
        if (ev.type == 0x50494E47) {
            NetSession_send_view(self->sess, 0x50494E47, ev.arg, (int)ev.data, -1);
        }
        if (ev.type == 0x41555448) {
            ev.kind = 0x61757468;
            self->stateCb(self, &ev, self->stateCtx);
            self->timeout = 0;
            if (ev.arg != 0) {
                BuddyApi_disconnect((struct BuddyApiRefT*)self);
            }
        }
        if (ev.type == 0x52454356 && self->admnCb != 0) {
            BuddyApi_deliverChatMessage((char*)self, (int*)&ev);
        }
        if (ev.type == 0x53454E44 && self->req[2].cb != 0) {
            ev.kind = 0x73656E64;
            self->req[2].cb(self, &ev, self->req[2].ctx);
            self->req[2].cb = 0;
        }
        if (ev.type == 0x41444D4E && self->admnCb != 0) {
            ev.kind = 0x61646D6E;
            self->admnCb(self, &ev, self->admnCtx);
        }
        if (ev.type == 0x52474554) {
            if (cDirtysock_tag_TagFieldGetNumber(((char*)cDirtysock_tag_TagFieldFind(ev.data, "ID")), 0) == 2) {
                self->rostCount = cDirtysock_tag_TagFieldGetNumber(((char*)cDirtysock_tag_TagFieldFind(ev.data,
                    "SIZE")),
                        0);
                done = self->rostCount == 0;
            }
        }
        if (ev.type == 0x524F5354 && self->roster != 0) {
            flags = 4;
            id = cDirtysock_tag_TagFieldGetNumber(((char*)cDirtysock_tag_TagFieldFind(ev.data, "ID")), 0);
            if (id != 1) flags = 0;
            if (id == 2) flags = 0x200;
            if (flags == 0x200) {
                if (--self->rostCount == 0) done = 1;
            }
            cDirtysock_tag_TagFieldGetString(((char*)cDirtysock_tag_TagFieldFind(ev.data, "USER")), name, 0x20, "");
            BuddyApi_stripNameSuffix(name);
            if (self->mAllowDottedNames != 0 || strchr(name, '.') == 0) {
                id = HashTable_findString(self->names, (int)name);
                if (id == 0) {
                    if ((unsigned int)strlen(name) < 0x20) {
                        ent = (char*)lobbyman_alloc(184);
                        memset(ent, 0, 184);
                        strcpy(ent, name);
                        id = SortList_add(self->roster, (int)ent);
                        HashTable_addString_view(self->names, (int)ent, id);
                    }
                }
                if (id != 0) {
                    ent = (char*)SortList_getValue(self->roster, id);
                    if (ent != 0) {
                        cDirtysock_tag_TagFieldGetString(((char*)cDirtysock_tag_TagFieldFind(ev.data, "GROUP")),
                            ent + 0x20,
                                                         0x20, "");
                        if (flags != 0) {
                            *(int*)(ent + 0xA8) = (*(int*)(ent + 0xA8) | flags) & ~0x100000;
                        }
                    }
                }
            }
        }
        if (ev.type == 0x50474554 && self->roster != 0) {
            cDirtysock_tag_TagFieldGetString(((char*)cDirtysock_tag_TagFieldFind(ev.data, "USER")), name, 0x20, "");
            BuddyApi_stripNameSuffix(name);
            id = HashTable_findString(self->names, (int)name);
            if (id != 0) {
                ent = (char*)SortList_getValue(self->roster, id);
                old = *(Ent_17D8*)ent;
                BuddyApi_parsePresence((BuddyApiRefT*)((char*)self), (char*)&ev, ent);
                if (memcmp(&old, ent, 184) != 0) {
                    SortList_bumpChanged(self->roster, 1);
                    BuddyApi_debugPrintf((char*)self, str_PRES_buddy_pct_s_show_pct_d_prod_pct_s_p, ent, ent[167], ent + 0x40, ent + 0x54, ent + 0xA4);
                }
            }
        }
        if (ev.type == 0x52414444 && self->roster != 0) {
            ev.kind = 0x61646475;
            id = cDirtysock_tag_TagFieldGetNumber(((char*)cDirtysock_tag_TagFieldFind(ev.data, "ID")), 0);
            for (i = 0; (ent = (char*)SortList_getAt(self->roster, i)) != 0; i++) {
                if ((*(int*)(ent + 0xA8) & 0x10000) && *(int*)(ent + 0xAC) == id) {
                    if (ev.arg != 0) {
                        if (self->req[0].cb != 0) {
                            ev.arg = -2;
                            ev.data = ent;
                            self->req[0].cb(self, &ev, self->req[0].ctx);
                        }
                        SortList_remove(self->roster, f17_EED08(self->names, ent));
                        lobbyman_free(ent);
                    } else {
                        cDirtysock_tag_TagFieldGetString(((char*)cDirtysock_tag_TagFieldFind(ev.data, "FUSR")), name,
                            0x20,
                                "");
                        BuddyApi_stripNameSuffix(name);
                        if (name[0] != 0 && (unsigned int)strlen(name) < 0x20) {
                            int k = f17_EED08(self->names, ent);
                            cDirtysock_tag_TagFieldDupl(ent, 0x20, name);
                            HashTable_addString_view(self->names, (int)ent, k);
                        }
                        if (self->req[0].cb != 0) {
                            ev.arg = 0;
                            ev.data = ent;
                            self->req[0].cb(self, &ev, self->req[0].ctx);
                        }
                        *(int*)(ent + 0xAC) = 0;
                        *(int*)(ent + 0xA8) ^= 0x10000;
                    }
                    break;
                }
            }
            SortList_bumpChanged(self->roster, 1);
        }
        if (ev.type == 0x5244454C && self->req[1].cb != 0) {
            if (cDirtysock_tag_TagFieldGetNumber(((char*)cDirtysock_tag_TagFieldFind(ev.data, "ID")),
                0) == self->req[1].seq) {
                ev.kind = 0x64656C75;
                self->req[1].cb(self, &ev, self->req[1].ctx);
                self->req[1].cb = 0;
            }
        }
        if (done != 0) {
            if (self->rostCb != 0) {
                ev.kind = 0x656E6472;
                ev.type = 0;
                ev.arg = 0;
                ev.data = 0;
                self->rostCb(self, &ev, self->rostCtx);
            }
        }
        NetSession_recv_view(self->sess, 0, 0, 0, 0);
    }
    if (self->rostCb != 0 && SortList_update_view(self->roster) > 0) {
        ev.kind = 0x726F7374;
        ev.type = 0;
        ev.arg = 0;
        ev.data = (char*)self->roster;
        self->rostCb(self, &ev, self->rostCtx);
    }
}
#endif
