<!-- Published copy of the working note subsystems/online-network.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Online / network code map

*M7 reconnaissance, 2026-10-02. Read-only survey of the retail split plus the July 2003 preview build's mangled names (`builds/x/preview_linkonce_t.txt`). Addresses are VRAM. "Verified" = read in matched C or disassembly; "inferred" = my reading. We have not looked at ssxor.org's work; see the cross-check list at the end.*

## Summary

SSX 3's online stack has four layers, bottom to top:

1. **IOP modules** loaded by `initOnline` (`main/ssxapp`, 0x228EE0): Sony's `INET`/`NETCNF`/`INETCTL`/`SMAP`/`PPPOE`/`SPDUART`/`LIBNET` stack, plus EA's **`DRTYSCKF.IRX`** (DirtySock on the IOP), `LGAUD.IRX` and `VOIPF.IRX` (voice chat), and `USBD`/`USBKB` (keyboard for chat). Verified from the string table at 0x47A988–0x47AB30 and the loader calls to `func_00319718`.
2. **EE-side DirtySock** (unnamed, in catch-all `asm/2B4578.s`, roughly 0x3DD000–0x3EB000): the TagField text-protocol library (`dirtysock/tags*` is split out and mostly matched), the lobby session/slot parser (`func_003E95C8`, uses tags `HOST`/`OPPO`/`P1`..`P4`/`SLOTS`/`SESS`/`PORT`/`DIRECT`/`ADDR`/`SEED`/`SKEY`), buddy/presence tags, and the bx file/thread primitives. No `sce*` or RPC symbols are named in the split; the IOP boundary is somewhere in unnamed code.
3. **Game networking managers** (`dirtysock/tagsunk`, 0x259288–0x2687C0, 292 functions, 199 matched): despite the unit name this is EA Canada's game-side online code, not library code: `LobbyMan`, `BuddyMan`, `cVoipMan`, `cChallenger`, `cPrivateMessage`, `cSetupMan`, `cSharedLoginMan`, `cPreGameLoadScreen`, the `online::Event` hierarchy (`PingEvent`, `NewsEvent`, `NetErrorEvent`, `AcctLockedEvent`, `AcctTooYoungEvent`, `BuddyErrorEvent`, `FindPlayerEvent`), the post-race results reporter, and a 32-slot packet queue.
4. **In-race comm** (catch-all `asm/156860.s`, 0x255860–0x259288): `cCommSystem` (opens a `cDSockChannel`), `cGameComm` (`tGameCommPacket`, `RpcAlloc`, `cGameComm_syncGame`), `DNASMAN` (DNAS auth, `func_002560B0`), `SSXPingServer` (`func_002570D8`), and the back-end `cBENetworkInterface` (`be/beintnetwork`) that the race code reads.

The **two-human limit** is structural: `cBENetworkInterface` has `getMyStats`/`getOpponentStats` and `getMyCharacterID`/`getOpponentCharacterID` (singular "opponent"), the results report has `…0`/`…1` tags only, `cAI::players[2]`, and host/guest swap logic is two-slot. The lobby library layer, by contrast, parses `P1`..`P4` slots, so the EA lobby protocol itself may describe up to four players per game (inferred from tag names only).

## Findings

### Boot and transport — verified

- `initOnline` (0x228EE0, `main/ssxapp`, unmatched, 0x2A0 bytes) loads, in order: `USBD.IRX`, `USBKB.IRX` (`keybd=2`), `DEV9.IRX`, `INET.IRX`, `NETCNF.IRX` (with an `icon=…SYS_NET.ICO` argument), `INETCTL.IRX`, `SMAP.IRX`, then a dial-up path (`SPDUART.IRX`, `PPPOE.IRX`, `dial=…DIAL_SPD.CNF`), then `LIBNET.IRX`, `DRTYSCKF.IRX`, `LGAUD.IRX`, `VOIPF.IRX`. Each goes through `func_00319718` (catch-all `asm/21A1C0.s`; inferred: a "load IRX with args" wrapper), with `func_00319930`/`func_003197D0`/`func_0040B130` between stages and a `THREAD_yieldticks(10)`.
- There is also a `cdrom0:\NETGUI\NTGUI.ELF;1` string next to `cCommSystem` (Sony's network-config GUI ELF, launched for ISP setup; inferred).
- Lobby host: `ps2ssx04.ea.com` (used by `func_002594D0` in tagsunk, which builds a `cBXString` of it and passes it to `func_00260F10`). Product/version strings nearby: `SSX-PS2-2004`, `Beta 1.04`, `SLUS_20772`, `NA_R_F004` (inferred: the lobby "product" id; `cCommSystem_getSignature` references it), build dates `Sep 17 2003` (LobbyMan) and `2003-10-20` (BuddyMan).
- LobbyApi config string: `ROOMS=1 USERS=1 RANKS=0 MESGS=1 GAMES=1` (`func_0025B848`), i.e. the client subscribes to room, user, message and game lists but not rank lists.
- Error fourCCs (reversed on the wire): `miss`/`auth`/`user`/`pass`/`hack`/`rsrc`/`netw`/`bsod` with messages "Required field missing", "Authorization error", "User is invalid", "Password is invalid", "Attempted password hacking", "Resource is invalid", "Network problem", "Internal error".

### DirtySock tag protocol — verified

- `dirtysock/tags.cpp`, `tags2.cpp`: `TagField{Find,Get{Number,String,Address,FourCC,Binary,Crypt,Time,Structure,Flags},Set{…},Delete,Dupl,SetupAppend,SetupTerm}` (0x3EB198–0x3EDB08) plus the game's own `cDirtysock_tag_TagFieldSetUnk`/`GetUnk` (0x259288/0x259310), which escape a leading quote with a backtick. Messages are flat `KEY=value` text records; a message buffer is 0x800 bytes in the results reporter and 0x100 for most lobby fields.
- Lobby/session vocabulary (rodata 0x4A48xx–0x4A4Bxx, all referenced from `func_003E95C8` in `asm/2B4578.s`): `ORIG NAME ADDR PING VERS PASS MASK CHAN TIME DIRECT PORT SESS DOWN SKEY MORE SLOTS PERS SELF HOST OPPO P1 P2 P3 P4 AUTH FROM SEED WHEN`, room-list fields `LIDENT LCOUNT IDENT COUNT FLAGS`, presence `DND XA AWAY CHAT DISC USER DOMN RSRC SHOW PROD STAT PRES LKEY LRSC LIST GROUP BODY SUBJ SIZE FUSR`, and `slogin`, `PS2D`.
- Game-session vocabulary (0x4A2Exx–0x4A32xx, used from `tagsunk`): `Lobby`, `NAME SELF HOST OPPO AUTH WHEN P1 P2 FROM ADDR SEED PROD PS2 VERS LANG SLUS`, account fields `TEXT PASS SPAM MAIL PMAIL GEND BORN DEFPER ALTS MINAGE OPTS AGE CHNG TOS MID PID HWFLAG HWMASK CPAT DATE`, room fields `INTRO PERS CDEV STAT PING INDEX CHAN START RANGE SEQN RANK ROOM KIND QMFP MODE PRIV ATTR` with room modes `chal`/`idle`/`play`, challenge verbs `decline`/`ignore`/`abortChal`/`lockChal`/`timedout`/`badversion`, and the results tags listed in riders-cap.md.

### Game-side session flow — verified names, inferred flow

- `func_0025A1D0` (tagsunk, 0x480 bytes): parses an incoming game/challenge record: `NAME`, `SELF`, `HOST`, `OPPO`, `AUTH`, `WHEN` (time), `P1`, `P2` (numbers), `FROM`, `ADDR` (address), `SEED`, then compares against 2 (`slti …, 2`) and reaches `cBE_getInterface`. Inferred: this is where a two-player session is accepted and pushed into `cBENetworkInterface`.
- `func_00259B10` (0x6C0 bytes): the challenge handler. Reads `N`/`T` fields, formats the 14-field settings string `"%s %d %d %d %d %d %d %d %d %s %d %d %d %d"` (event, track, options…; exact order unknown), calls `cCommSystem_getSignature`, and dispatches on `badversion`, `lockChal`, `abortChal`, `timedout`, allocating `online::Event`s (0x8-byte base) with ids 0x16/0x17/0x18/0xED/0xC9/0x102 (inferred: event type codes).
- `func_0025FD50`: the results reporter (riders-cap.md section 5); fields `REPT`, `COMMERR`, `SCOMERR`, `FINISH0/1`, `DNF0/1`, `DESYNC`, per-player stats.
- `func_0025F4C0` uses the same settings format string for sending; `func_0025EE20` references `DeathRace` (inferred: a game-kind name).
- Buddy config tags `BUDDYSERVERNAME`, `BUDDYPORT`, `BUDDYRESOURCE`, `BUDDYMSGTIMEOUT` are read in `func_0025E138`; `PERSONAS` in `LobbyMan` init (`func_0025B650`).
- `LobbyMan` functor callbacks (from preview names): `onlobbyconnect, onauthentication, onaccountcreated, onaccountedited, onpersonacreated/deleted/selected, onroomlistupdate, onuserlistupdate, onranklistupdate, onroomselected, onRoomCreated, onchatmsg, onplaymsg, onincomingmsg, onconnectionmsg, onchallengeresponse, onQuickMatchResponse, onPlayerFound, onPingReceived, onNewsRetrieved, onRanklistRetrieved, onAbuseReportReceived, onresultsreportresponse, onlostaccountrequestsent, onlostpasswordrequestsent`. `BuddyMan`: `onconnect, onBuddyAdd, onBuddySend, onBuddyDelete, onrosterupdate, onReceiveMessage`. These are `LobbyApiMsgT`/`BuddyApiMsgT` callbacks, so the EA LobbyApi/BuddyApi message types will be the ssxor cross-reference.
- Session objects in tagsunk (decomp struct names): `sDsSessK2` (three channels created via `func_003E85B0(mgr, 0..2, cb, self)` with 29-entry slot arrays), `sDsSlotSessK2` (58 limits, 29 handles), `sDsPeerK2` (name 0xC bytes at +0x28, address at +0x34), `sDsPacketK2` (`u16 kind, u16 size` header + payload), `sDsPacketQueueK2` (32 slots, head/tail). `func_002649B0` pops the oldest packet.

### In-race comm (`asm/156860.s`) — verified names

- `cCommSystem_construct` (0x255860), `cCommSystem_cCommSystem` (0x2558C0), `cCommSystem_openDSockChannel` (0x255BF8, allocs a `cDSockChannel`), `cCommSystem_getSignature` (0x255A10). Preview names add `cCommChannel::readPacket(void*, int)`/`writePacket(const void*, int)` and `cDSockChannel::isConnected/getChannelType`.
- `cGameComm_construct` (0x256BF8); `func_00258188` allocates a 0xF0-byte `tGameCommPacket`. `cGameComm_syncGame` (0x258448): pushes the race setup to the peer: calls `func_0014E9F8` (slot swap), `func_0014E2C8`/`func_0014E5C8` (beintnetwork, unmatched; inferred serialise/deserialise of the 0xC44-byte setup, since `func_0014E2C0` returns 0xC44), `func_0014F898`, the player interface, then `func_002570D8` (ping server) and `AIrand`, with `THREAD_yieldticks` waits.
- `func_002560B0` allocates the 0xA50-byte `DNASMAN` and runs `SYNCTASK_run` loops (DNAS authentication on a sync task). `DNAS271.IMG` is the DNAS image file.
- `func_002570D8`: `SSXPingServer`, event ids 0xD/0xE, calls into `cBE_getInterface(…, 7)`.
- `cBENetworkInterface` (`be/beintnetwork`, singleton `D_004A1204`, vtable `D_0045AD98`): preview inlines `set/getClientID, setPort/getPort, set/getIsHost, set/getIsNetworkGame, set/getIsRankedGame, set/getLatency(float), set/getMyCharacterID, set/getOpponentCharacterID, setMyStats/setOpponentStats(tRiderStats const&), set/getGameName, set/getHostName, set/getPassword, setNetworkActive, purgeInterface`. Retail: `func_0014EBB8`/`func_0014EBD8` copy 16-byte strings into `D_00534FC8`/`D_00534FB8` (inferred: game name / host name); `func_0014EE28`/`func_0014EE58`/`func_0014EEC8` return per-character 0x88-byte stat blocks in `D_00530970`/`D_00530990` (or `D_0043FA38` for indices 10–29); `func_0014EDD8` is a second singleton (`D_004A1208`, vtable `D_0045AD38`).
- Net state `D_00534B30` (0x4B0 bytes) is read by ~20 units (`main/gameload`, `fe/ovtemplatedialog`, `fe/ovstatepause`, `fe/ovstatehud`, `ai/ai`, `visualfx/*`, `scripter/ssxscriptengine`, …) to branch on "network game" and "is host".

### Front end — verified names

Classes (preview `.gnu.linkonce.t` names; retail has only hashed screen names): `cFEStateNet` (base; `fePathIsOnline`, `isProcessingEvents`, `getFEPath`), `cFEStateAuthDNAS` (+`Create`, `Error`), `cFEStateNetConfig`, `cFEStateOnlineAgreement`, `cFEStateOnlineMainMenu`, `cFEStateNetAccountMem`, `cFEStateSelectPersona`, `cFEStateLobbyMenu`, `cFEStateNetCreateRoomPopup` (`getRoomName/getPassword/getChannelName`), `cFEStateNetQuickPlayPopup`, `cFEStateChatRoom`, `cFEStateNetMessenger`, `cFEStateNetNews`, `cFEStateChallengePopup`, `cFEStateChallengeReceivedPopup`, `cFEStateOnlineCharacterSelect`, `cFEStateNetHelpPopup` (retail, matched), `cOVState_PAUSE_ONLINE_ERROR` (retail, matched: `displayPingReceived`/`displayPingTimedOut`/`setContinueOptionVisible`), `cOVState_ONLINE_RACE_RESULTS`, `cOVState_ONLINE_BASSSP_RESULTS`, `cGFSessionTeleportState`, and a `cDebugLobbyScreen` with templated debug menus (`AccountMenu`, `PersonaMenu`, `RoomMenu`, `ChatMenu`, `ChallengeResponseMenu`, `AbortMenu`, `LobbyMenu`; retail 0x1DA988–0x1DBBE8, mapped in `builds/x/name_map.tsv`). Screen-name strings: `205AuthenticatingDNAS`, `207DNASerror`, `220select_persona`, `231lobby_menu`, `240challenge_popup`, `241challenge_received_popup`, `248lobby_reconnect`; text keys `kT_HELP233QuickMatchup`, `kT_POPUP233QuickMatchTimeout`, `kT_POPUPCMNNotRanked`, `kT_POPUPCMNUserUnranked`, `TextRankedGame`, `ListBoxRankedGame`, `PairRankedGame`, `LBRanked`, `StaticRanked`. The `autolobby` command-line switch (`cSSXApp_parseCommandLine`) jumps straight to the lobby.

Session model as far as the UI goes: login (account + persona) -> lobby rooms -> challenge a user or quick match -> a two-player ranked or unranked game -> results report. Voice chat via `cVoipMan` (`VoipOnOff`).

From the stub `online.md` (breadcrumbs found while matching; merged here 2026-12-07):
- **The pause screen's online errors (fe/ovstatepause):** `cOVState_PAUSE_ONLINE_ERROR_displayPingReceived` and
  `cOVState_PAUSE_ONLINE_ERROR_displayPingTimedOut`, matched in batch 10, show the ping status in the pause menu
  during online play. The virtual call runs even when the text object is NULL (the original has no guard).
- **dirtysock/:** many small `cDirtysock_tag_*` functions were matched early; RESOURCES.md (private notes) has the EA DirtySDK lead.

## What to cross-check against ssxor.org's revival server

1. Lobby wire format: confirm it is DirtySock LobbyApi text records (`KEY=value`, 0x800-byte max) and which commands/fourCCs the client sends on login (`slogin`), room list, challenge, quick match, and results (`REPT`).
2. The `P1`..`P4` / `SLOTS` fields in the game record: does the server ever populate more than two slots, and what do `HOST`/`OPPO`/`SELF`/`AUTH`/`SEED`/`SKEY` carry (peer address, port, session key, RNG seed)?
3. The 14-field settings string: field order (event kind, track, AI count, laps/time, options…).
4. Peer-to-peer in-race transport: `cCommSystem`/`cGameComm` packets (`tGameCommPacket` 0xF0 bytes; `sDsPacketK2` header `kind,size`) — is the race P2P UDP via DirtySock `CommUDP`, or relayed? ssxor runs PCSX2 so may only have replaced the lobby/auth servers.
5. Results schema (`FINISH0/1`, `SCORE0/1`, per-player stats) and the ranking (`RANK`, `RANKS=0`).
6. DNAS: how they bypass `DNAS271.IMG` authentication (`DNASMAN`, `cFEStateAuthDNAS`).
7. Buddy server (`BUDDYSERVERNAME`/`BUDDYPORT`) and presence (`PRES: buddy=%s, show=%d, prod=%s, pres=%s, lang=%s`).

## Open questions

- Where is the EE<->IOP RPC boundary for DirtySock (`RpcAlloc`, "dosb" errors suggest RPC)? No `sceSif*` names are in the split; the calls are in unnamed catch-all code.
- `func_004165A8`/`func_00416B18`/`func_004178B0`/`func_0041AA88` (catch-all `asm/2EEF50.s`, which also holds libc) are called throughout tagsunk — likely STL/EASTL containers or string helpers, not network code. Unconfirmed.
- Is the in-race rider state actually exchanged every frame (deterministic lockstep with `SEED`, or state sync)? `cGameComm_syncGame` plus `AIrand` and the `DESYNC` result tag suggest **lockstep with a shared seed** (inferred). This matters a lot for 6-player online design.
- How `cAI` marks the remote rider (`+0x870 = -2`) feeds input: `cRider` reads pad input via `func_00230698(world, ctrlID)` only when `+0x870 >= 0`; the remote path was not traced.

## Network-configuration list (found 2026-11-15, config sizing)
- `D_00536790` (0xA00 bytes) is the reply buffer of a `'netw'/'list'` IOP request: `func_003F3BC8(arg, buf, 10)` sends `10 << 8` bytes; `func_00255F20` issues it and stores the entry count in `D_004A2EBC`.
- Entries are 0x100 bytes. String fields at +0x4 (compared with `D_004A1B7C` and added to a list box), +0x42 (shown as the display name) and +0x80 (passed to `'netw'/'star'` by `func_00255A20`, cCommSystem's state machine, which polls `'onln'`, `'host'`, `'type'`, `'bbnd'`).
- The front end lists up to 4 entries (`func_001B4CD8`, fe/feasyncfile). Likely the PS2 network-configuration (netcnf) combination list: what a PC port replaces with its own connection setup.
