# cSharedLoginMan (include/online/sharedloginman.h): where the names and the layout come from

Tags: [R] retail's constructors, destructors and allocation sizes; [U] how retail code uses the field; [P] the July 2003
preview's inline accessors; [O] SSX On Tour's PSP DWARF (names, types, order).

cSharedLoginMan: the shared-login manager. It keeps the online account (user name + password, the network-account
library's "shared login" record) on the memory card: read, save, create, delete and format, as a small state machine
driven every frame by cSharedLoginMan_update from the account-on-memory-card front-end state (cFEStateNetAccountMem).
The card object and the account buffers are statics (sharedlogin_memCard the cPS2MemCard, sharedlogin_cardOp the
current card operation, MemCardDevice the port, sharedlogin_cardCheckedFlag / sharedlogin_cardCheckRetryCount,
AccountData the 36-byte account record), not members. EA's source: d:/ssx/code/source/online/sharedloginman.cpp (the
July 2003 preview's assert strings, with "!SharedLoginMan" and the allocation tag "cSharedLoginMan"). Retail code:
online/sharedloginman 0x00265880..0x00265F00. One instance, SharedLoginMan: cSharedLoginMan::createInstance creates
it, cSharedLoginMan::destroyInstance destroys it. No On Tour counterpart.

Size 8: [R] cSharedLoginMan::createInstance: cMemMan_alloc(8, "cSharedLoginMan", 0x20000000) + the constructor
cSharedLoginMan::cSharedLoginMan, which runs the init cSharedLoginMan::init (state 1, result 0). No vtable, no base
class (the destructor cSharedLoginMan::~cSharedLoginMan is called directly).

A FLAT layout, like main/game.h. Evidence tags: [R] the init cSharedLoginMan::init / shutdown
cSharedLoginMan::shutdown; [U] how retail code uses the field (src/online/sharedloginman.cpp, src/fe/feasyncfile.cpp).
mState values (cSharedLoginMan_update): 0 shut down, 1 idle; requests 2 read, 6 save, 10 create, 14 library operation
3, 18 format (cSharedLoginMan::requestReadAccount .. cSharedLoginMan::requestFormat set them); each request starts in
the next state (3, 7, 11, 15 / 19), polls, then moves one state on when done (4, 8, 12, 16) or two on when it failed;
20 / 21 / 22 format results.

`enum { TIBMEM_ALIGN4 = 4, TIBMEM_ALIGN32 = 32 }`

TibExtMemAlloc's alignment argument (uAlign). [P] the preview's TibExtMemAlloc (sharedloginman.cpp; the function
retail's TibExtMemAlloc pairs with) asserts "(uAlign == TIBMEM_ALIGN4) || (uAlign == TIBMEM_ALIGN32)" against 4 and
32; [U] retail's callers pass 4, and 32 selects the other heap flags.

- `int mState`: 0x0 [R] init 1, shutdown 0; [U] the state machine above; the front end's cFEStateNetAccountMem tests
  it (*SharedLoginMan == state)
- `int mError`: 0x4 [R] init 0; [U] each request step clears it, cSharedLoginMan_update stores the library poll's
  error (slogin_update)

`struct tSharedLoginAccount`

AccountData: the account record the shared-login library reads from and writes to the memory card (type name ours).
Size 0x24: [R] cSharedLoginMan::startReadAccount clears 36 bytes before reading it. Members: [S] the July 2003
preview's asserts "strlen(name) < sizeof(AccountData.strAccountName)" / "... sizeof(AccountData.strAccountPassword)";
[R] 17 bytes each (sharedlogin_setAccountName / sharedlogin_setAccountPassword clear 17 bytes before the copy).

- `char strAccountName[0x11]`: 0x00 [S]; [U] sharedlogin_setAccountName
- `char strAccountPassword[0x11]`: 0x11 [S]; [U] sharedlogin_setAccountPassword
