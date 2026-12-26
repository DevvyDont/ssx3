#include "common.h"
#include "ealib/filesys.h"
#include "ealib/netgamelink.h"
#include "libc.h"

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilCreate);
#ifdef SKIP_ASM
extern void NetLib_callService_6E08(int *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
extern void NetLib_resolveService_6E08(int *, int, int) __asm__("NetLib_resolveService");

/**
 * Creates a DirtySock game-util (connection setup) object on the IOP.
 *
 * Sends 'gmut'/'crea' and waits for the IOP's reference. cDSockChannel_connect and cDSockChannel_listen store it as
 * mGameUtil; LobbyMan's LobbyMan::createConfig creates its mpConfig with it to advertise the persona.
 *
 * @return the IOP game-util reference
 */
int NetGameUtilCreate(void) {
    int msg[4];
    int result;

    NetLib_resolveService_6E08(msg, 'gmut', 'crea');
    NetLib_callService_6E08(msg, 1, 0, 0, 0, 0, 0, 0, 1, &result);
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilDestroy);
#ifdef SKIP_ASM
extern void NetLib_callService_6E70(int *, int, int, int, int, int, int, int, int, int) __asm__("NetLib_callService");
extern int NetLib_resolveService_6E70(int *, int, int) __asm__("NetLib_resolveService");

/**
 * Destroys a DirtySock game-util (connection setup) object (EE-side stub of the IOP call).
 *
 * Builds the 'gmut'/'dest' request with NetLib_resolveService and sends it with NetLib_callService with @p utilRef as the IOP
 * reference.
 *
 * @param utilRef  the game util ref
 */
void NetGameUtilDestroy(int utilRef) {
    int request[4];

    NetLib_resolveService_6E70(request, 'gmut', 'dest');
    NetLib_callService_6E70(request, 1, utilRef, 0, 0, 0, 0, 0, 1, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilReset);
#ifdef SKIP_ASM
extern void NetLib_callService_6ED8(int *, int, int, int, int, int, int, int, int, int) __asm__("NetLib_callService");
extern int NetLib_resolveService_6ED8(int *, int, int) __asm__("NetLib_resolveService");

/**
 * Resets a game-util object on the IOP ('gmut'/'rset', waited for). Nothing in the build calls it.
 *
 * @param handle  the IOP game-util reference
 */
void NetGameUtilReset(int handle) {
    int msg[4];

    NetLib_resolveService_6ED8(msg, 'gmut', 'rset');
    NetLib_callService_6ED8(msg, 1, handle, 0, 0, 0, 0, 0, 1, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilConnect);
#ifdef SKIP_ASM
extern int NetLib_callService_6F40(int *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
extern void NetLib_resolveService_6F40(int *, int, int) __asm__("NetLib_resolveService");

int NetGameUtilConnect_impl(int a, int b, int c) __asm__("NetGameUtilConnect");
/**
 * Starts a game-util connection (listen or connect) on the IOP.
 *
 * Sends 'gmut'/'conn' with @p handle, @p connectKind and the string @p address (length -1: up to its terminator) and waits for the
 * result. The connection is picked up later with NetGameUtilComplete.
 *
 * @param handle  the IOP game-util reference
 * @param connectKind  the connection kind (listen or connect, as the channel passes it)
 * @param address  the address string the channel formats
 * @return the IOP's result
 */
int NetGameUtilConnect_impl(int handle, int connectKind, int address) {
    int msg[4];
    int result;

    NetLib_resolveService_6F40(msg, 'gmut', 'conn');
    NetLib_callService_6F40(msg, 1, handle, connectKind, address, -1, 0, 0, 1, &result);
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilComplete);
#ifdef SKIP_ASM
extern int NetLib_callService_6FC8(void *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
extern void NetLib_resolveService_6FC8(void *, int, int) __asm__("NetLib_resolveService");
struct S_6FC8 { int a[4]; int out; };

/**
 * Asks the IOP whether a game-util connection has completed.
 *
 * Sends 'gmut'/'comp' and waits for the answer: the connection (comm reference) once it is up, which cDSockChannel::updateConnecting
 * passes to NetGameLinkCreate to create the game link.
 *
 * @param handle  the IOP game-util reference
 * @return the comm reference, or 0 while still connecting
 */
int NetGameUtilComplete(int handle) {
    struct S_6FC8 msg;

    NetLib_resolveService_6FC8(&msg, 'gmut', 'comp');
    NetLib_callService_6FC8(&msg, 1, handle, 0, 0, 0, 0, 0, 1, &msg.out);
    return msg.out;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtil_queryStatus);
#ifdef SKIP_ASM
extern int NetLib_callService_7038(int *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
extern void NetLib_resolveService_7038(int *, int, int) __asm__("NetLib_resolveService");

/**
 * Queries a game-util object's status on the IOP.
 *
 * Sends 'gmut'/'stat' with @p handle and @p selector and waits for the result. Nothing in the build calls it.
 *
 * @param handle  the IOP game-util reference
 * @param selector  the status selector
 * @return the IOP's answer
 */
int NetGameUtil_queryStatus(int handle, int selector) {
    int msg[4];
    int result;

    NetLib_resolveService_7038(msg, 'gmut', 'stat');
    NetLib_callService_7038(msg, 1, handle, selector, 0, 0, 0, 0, 1, &result);
    return result;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtil_postStatus);
#ifdef SKIP_ASM
extern void NetLib_callService_70B8(int *, int, int, int, int, int, int, int, int, int) __asm__("NetLib_callService");
extern int NetLib_resolveService_70B8(int *, int, int) __asm__("NetLib_resolveService");

/**
 * Sends a game-util status request to the IOP and ignores the answer.
 *
 * Sends 'gmut'/'stat' with @p handle and no selector, with no result pointer. Same command as NetGameUtil_queryStatus; nothing in
 * the build calls it.
 *
 * @param handle  the IOP game-util reference
 */
void NetGameUtil_postStatus(int handle) {
    int msg[4];

    NetLib_resolveService_70B8(msg, 'gmut', 'stat');
    NetLib_callService_70B8(msg, 1, handle, 0, 0, 0, 0, 0, 1, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtil_advertise);
#ifdef SKIP_ASM
extern void NetLib_callService_7120(int *, int, int, int, char *, int, int, int, int, int) __asm__("NetLib_callService");
extern int NetLib_resolveService_7120(int *, int, int) __asm__("NetLib_resolveService");

/**
 * Advertises a name of a given kind on the network through the IOP game util.
 *
 * Joins @p kind and @p name with a tab ("%s\t%s", str_pct_s_pct_s_d) and sends the text with 'gmut'/'advt'. LobbyMan's
 * LobbyMan::createConfig calls it with its config util, "SSX-PS2-2004" and the persona name.
 *
 * @param util  the IOP game-util reference
 * @param kind  the advert kind (game id string)
 * @param name  the advertised name
 */
void NetGameUtil_advertise(int util, int kind, int name) {
    char advertText[256];
    int request[4];

    sprintf(advertText, "%s\t%s", kind, name);
    NetLib_resolveService_7120(request, 'gmut', 'advt');
    NetLib_callService_7120(request, 1, util, 0, advertText, -1, 0, 0, 1, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilWithdraw);
#ifdef SKIP_ASM
extern void NetLib_callService_71B0(int *, int, int, int, int, int, int, int, int, int) __asm__("NetLib_callService");
extern int NetLib_resolveService_71B0(int *, int, int) __asm__("NetLib_resolveService");

/**
 * Withdraws the game util's network advert ('gmut'/'with', waited for). Nothing in the build calls it.
 *
 * @param handle  the IOP game-util reference
 */
void NetGameUtilWithdraw(int handle) {
    int msg[4];

    NetLib_resolveService_71B0(msg, 'gmut', 'with');
    NetLib_callService_71B0(msg, 1, handle, 0, 0, 0, 0, 0, 1, 0);
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtil_locate);
#ifdef SKIP_ASM
extern int NetLib_callService_7218(int *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
extern void NetLib_resolveService_7218(int *, int, int) __asm__("NetLib_resolveService");

/**
 * Looks up the address of an advertised name through the IOP game util.
 *
 * Sends 'gmut'/'loca' with @p util and the string @p name (an empty string when null) and waits for the address. @p kind is not
 * sent. LobbyMan's LobbyMan::getConfigValue uses it to find a persona's host.
 *
 * @param util  the IOP game-util reference
 * @param kind  the advert kind (unused)
 * @param name  the name to locate, or null for ""
 * @return the address found (0 when none)
 */
int NetGameUtil_locate(int util, int kind, char *name) {
    int request[4];
    int foundAddress;

    if (name == 0) {
        name = "";
    }
    NetLib_resolveService_7218(request, 'gmut', 'loca');
    NetLib_callService_7218(request, 1, util, 0, (int)name, -1, 0, 0, 1, &foundAddress);
    return foundAddress;
}
#endif

//100%
INCLUDE_ASM("dirtysock/netgameutil", NetGameUtilQuery);
#ifdef SKIP_ASM
extern int NetLib_callService_72A0(int *, int, int, int, int, int, int, int, int, int *) __asm__("NetLib_callService");
extern void NetLib_resolveService_72A0(int *, int, int) __asm__("NetLib_resolveService");

/**
 * Queries the network adverts of a kind through the IOP game util.
 *
 * Sends 'gmut'/'quer' (mode 5) with @p util, the kind string @p kind (empty when null) and the output buffer @p buffer / @p bufferSize, and
 * waits for the result. Nothing in the build calls it.
 *
 * @param util  the IOP game-util reference
 * @param kind  the advert kind, or null for ""
 * @param buffer  receives the adverts found
 * @param bufferSize  the size of @p buffer in bytes
 * @return the number of adverts found
 */
int NetGameUtilQuery(int util, char *kind, int buffer, int bufferSize) {
    int request[4];
    int count;

    if (kind == 0) {
        kind = "";
    }
    NetLib_resolveService_72A0(request, 'gmut', 'quer');
    NetLib_callService_72A0(request, 5, util, 0, (int)kind, -1, buffer, bufferSize, 1, &count);
    return count;
}
#endif
