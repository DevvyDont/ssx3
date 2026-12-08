<!-- Published copy of the working note online/TOKENS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Connect tokens, sealed packets, build and data hashes (online round N3A)

The game side of DESIGN.md §10's N3 "internet-ready" (§7.2, §8): what a dedicated server accepts, and how every
packet after the handshake is encrypted and authenticated. The backend that issues tokens (the API, the allocator,
the fleet agent) and the VPS wait for the user's hosting decisions (DESIGN.md §12 "Deferred"); this round stands in
for them with a token tool. Code: `pc/net/secure.{h,cpp}` (tokens, the handshake, the seal), `pc/net/transport.cpp`
(the secure modes), `pc/net/session.cpp` (the refusals, the report), `pc/net/datahash.cpp`, `pc/net/netgame.cpp`
(the envs, the tools), `pc/net/sectest.cpp` (the self-test, the fuzz). Format version 1.

## 1. The library: Monocypher 4.0.3

| Checked (rule 5) | Result |
|---|---|
| What it is | [Monocypher](https://monocypher.org) 4.0.3, one C file (`src/monocypher.c`, 3,000 lines) and its header |
| Licence | BSD-2-Clause **or** CC0-1.0 at the user's choice (`LICENCE.md`, kept in the unpacked tree) |
| Pin | `tools/port/fetch_deps.sh`: the GitHub release tarball, sha256 `8cc9bc34...ee66` (the same digest as GitHub's asset listing); unpacked to `refs/toolchains/monocypher` (gitignored, like libmpeg2) |
| Builds | i386 Linux (the pinned clang, `-m32`) and i686 mingw (llvm-mingw): its own test suite (`tests/test.c`, the vectors) passes on both; the Windows test under Windows |
| What we use | `crypto_aead_lock` / `crypto_aead_unlock` (XChaCha20-Poly1305: RFC 8439's AEAD with XChaCha20, as libsodium's `crypto_aead_xchacha20poly1305_ietf`), `crypto_blake2b_keyed` and `crypto_blake2b_init / update / final` (BLAKE2b), `crypto_wipe`. Not its `crypto_aead_write / read` (they ratchet the key per message: a lost UDP packet would break the stream) |
| Speed (i386, -O2) | BLAKE2b 377 MB/s; seal 0.73 us for 200 B, 2.48 us for 1,200 B (one core of the main PC) |
| Randomness | Not in Monocypher: `/dev/urandom` (Linux), `BCryptGenRandom` with the system RNG (Windows, `-lbcrypt`) |

libsodium was the other candidate: it does the same job with a larger build (autotools, assembly) and no gain for
this one; netcode.io itself (C) carries libsodium and its own server loop, which our session already has.
host_build.py compiles `src/monocypher.c` once per target at -O2 (`OUT/crypto/TARGET`, a platform object; the
determinism audit's "crypto" origin). A tree without it builds with no secure mode: a key file or a token is
refused with a message, and the LAN mode works as before.

## 2. The token (version 1)

308 bytes; saved as a text file `ssx3-token 1 <616 hex digits>`. Little-endian; an address is its IPv4 as a 32-bit
number (the first octet in the top byte) then the port, 6 bytes.

| Offset | Size | Field |
|---|---|---|
| 0 | 8 | `SSX3TOK1` |
| 8 | 8 | protocol id `0x0000000133585353` (the game and the format version) |
| 16 | 8 | created (Unix seconds) |
| 24 | 8 | expiry (Unix seconds) |
| 32 | 24 | the nonce of the private part |
| 56 | 128 + 16 | **the private part**, sealed with the shared key (XChaCha20-Poly1305; associated data: `SSX3TOK1`, the protocol id and the expiry, 24 bytes, so neither can be changed) |
| 200 | 1 | the number of server addresses (1-4) |
| 201 | 1 | the slot (0-5; 255 for a spectator) |
| 202 | 1 | flags (1: a spectator) |
| 203 | 1 | the token version (1) |
| 204 | 24 | the server addresses (4 x 6) |
| 228 | 64 | the session keys: client-to-server, then server-to-client |
| 292 | 8 | race id |
| 300 | 8 | player id |

The private part, 128 bytes before sealing: token id (8, random), player id (8), race id (8), slot (1), flags (1),
the address count (1), 0 (1), the addresses (24), the two session keys (64), zeros (12). The public part (200-308)
repeats what the client needs; the server reads only the private part.

**The shared key:** 32 random bytes, a file of 64 hex digits (`SSX3_NET_GENKEY` writes one). The backend and the
servers have it; it is never in git: test keys are made per session in scratch or `%TEMP%` (§6).

## 3. The handshake

The netcode.io pattern. The server keeps no state for a request; a spoofed source can neither get a slot (it never
reads the challenge) nor use the server as an amplifier (every reply is smaller than its request).

| Packet | Bytes | Layout |
|---|---|---|
| REQUEST c -> s | 256 | `0xA1`, the protocol id, the expiry, the nonce, the private part (144), a client salt (16); zero padding to 256 |
| CHALLENGE s -> c | 233 | `0xA2`, a nonce (24), sealed with the token's s2c key (associated data: the kind and the protocol id): a server salt (16) and the challenge token (176), the MAC |
| RESPONSE c -> s | 177 | `0xA3`, the challenge token as received |
| DENIED s -> c | 49 | `0xA4`, a nonce, sealed with the s2c key: the reason (1 expired, 2 another server, 3 another race, 4 a slot the race lacks, 5 full), padding |

The server checks a REQUEST in this order: the length and the protocol id; the expiry against its clock; the
private part opens with the shared key (else: counted as a bad token, no reply: a forger learns nothing, and only a
token's holder can read a DENIED); one of the token's addresses is the server's (`SSX3_NET_PUBLIC`, else the bind
address; the port only when bound to 0.0.0.0); the race id is the server's (`SSX3_NET_RACE_ID`, else the
descriptor's seed); the slot exists. Refusals are sealed DENIED replies; the client shows the reason.

The **challenge token** is sealed with a key only this server process holds (random at start): the token id, player,
race, slot and flags, the client's address and port, the time (ms), both salts and the two session keys. A RESPONSE is
accepted from the same address within 10 s; the server then makes the connection's keys and sends an empty DATA,
which completes the client's side. A repeated RESPONSE (that DATA lost) is answered again; a new handshake from the
same address replaces the connection. The session's own CONNECT / ACCEPT follow inside DATA as before, so the build
id, the data hash, slots, rejoins and spectators work unchanged; a token that held a slot takes it back on a rejoin.

## 4. DATA

`0xA5`, the sequence (8), the session datagram sealed (its length + 16): 25 bytes more than a plain datagram. The
sequence is per direction and the nonce is the sequence, the direction (0 c2s, 1 s2c) and zeros. The keys are fresh
for each handshake: `BLAKE2b-256(key = the token's c2s or s2c key, "SSX3c2s1" or "SSX3s2c1" || client salt || server
salt)`, so a rejoin with the same token (a crash, a new process) never seals under a nonce used before, and each
sender's sequence starts at its monotonic clock in ns. The receiver keeps the newest sequence and a 256-entry window
(netcode.io's): a sequence 256 or more behind the newest, or seen already, is dropped as a replay; a packet is recorded
only after its MAC checks. Datagrams from an address with no connection, plain session packets and anything that
does not open are dropped and counted. `kNetMaxPacket` is 1,160 so a sealed datagram stays under 1,200 bytes (the
Tailscale path's MTU is 1,280).

## 5. Build id and data hash

The CONNECT carries the client's build id (`SSX3_BUILD_REV` hashed: the fork revision the exe was built from) and its
**simulation-data hash**; the server refuses either mismatch with a REJECT that now carries the server's values, and
the client shows `refused: the server runs another build of the game (server X, this one Y)` or `... game data differs
from this disc's ...` on its screen for 8 s (`PlatPerfSetNotice`; hidden runs: the log) and exits with code 3. Tests:
`SSX3_NET_TEST_BUILD=HEX`, `SSX3_NET_TEST_DATA=HEX` on a client.

The data hash: BLAKE2b-256 (its first 4 bytes) over a version word, then for each file its game path, its size and
every byte, read as the game would (a file the overlay mounts, `SSX3_MOUNTS`, in place of the disc's; the ISO 9660
directory otherwise). The files are what a race's simulation reads from the disc (a race's file log, less audio,
movies, textures, the UI and fonts):

`/DATA/WORLDS/BAM.BIG`, `/DATA/WORLDS/IRR.DAT`, `/DATA/BE/BEHILOC.DBL`, `CHARDB.DBL`, `GLOBAL.DBL`, `MODECHAL.DBL`,
`STATDB.DBL`, `RWRDPS2.DAT`, `/DATA/CHAR/ANM.BIG`, `BOLTPS2.DAT`, `MDLPS2.BIG`, `RWRDPS2.BIG`,
`/DATA/CONFIG/INPUT.MAP`, `INPUT2.MAP`, `SLUSOVF.BIG`, `WATRIG.ADL`, `/DATA/SCRIPTS/SCDAT.BIG`: 188.9 MB.

The user's disc: `2cec1430` on both OSes, -O0 and -O2. It is computed once per run, on a thread started by the first
frame hook, before the client connects or the server listens:

| | One process | Seven at once (a 6-human session on one PC) |
|---|---|---|
| Windows (the disc image on the local SSD, warm cache) | 526 ms | 750-800 ms |
| Linux (WSL; the image on C: through 9p) | 2.1 s | 5.7-5.9 s |
| The second PC (round N3B: a Proxmox VM, Ryzen 5 3600, Windows 11; the image on its own disk) | 1.22-1.27 s (11 processes, a server or a client; main's in the same runs: 0.53-0.70 s) | (not run) |

**An imported track.** Its compiled world is a file of its own on a mount (`/DATA/WORLDS/<name>.BIG`, `<name>_F`,
`_R`, `_S.BIG`), which pc/tracks serves through location 22 for `SSX3_DEV_TRACK=<name>` (pc/tracks/devtrack.cpp). That
engine name is pc/tracks' id of the track today (its results records carry sim id 0), so the hash takes it from the
same env, without a change to pc/tracks: after the retail files it adds the name and each of those four files that is
mounted (path, size, every byte: the world's sim pages and the rest of the big, so its sim id too). A server racing
an imported world thus refuses a client without it, or with another compile of it. When race descriptors name
imported tracks (after decision D6), the descriptor's track replaces the env here.

## 6. The tools and the envs

| Env / mode | What |
|---|---|
| `SSX3_NET_KEY_FILE=file` (server) | Secure mode: tokens only, every packet sealed. Without it: `*** NO KEY: plain UDP ... ***` in the log (the LAN / test mode, as before N3A) |
| `SSX3_NET_RACE_ID=N` (server) | The race id tokens must name (default: the descriptor's seed) |
| `SSX3_NET_PUBLIC=ip:port` (server) | The address tokens must name (default: the bind address; the port only when bound to 0.0.0.0) |
| `SSX3_NET_TOKEN=file` (client) | Connect with this token (to `SSX3_CONNECT`, else the token's first server); spectators: a spectator token |
| `SSX3_NET_GENKEY=file` | Writes a new shared key and exits (the backend's stand-in) |
| `SSX3_NET_ISSUE="key=F,race=N,server=IP:PORT[,server=..],slot=N\|spectate,player=N,expire=S,out=F"` | Issues a token and exits |
| `net_selftest --gen-key F`, `--issue-token SPEC` | The same, from the self-test binary (tools/port/net_selftest.sh) |
| `tools/online/token_check.py --key K TOKEN` / `--issue SPEC` | Reads or makes a token with Python's `cryptography` (below) |

Test keys, per session and never in play/ or git: `play\ssx3_online.bat` makes a fresh key, a race id and a token per
player in `%TEMP%\ssx3_online` and deletes them when the race ends; `tools/online/loopback_race.sh` in its `%TEMP%`
stage (`--plain`: the LAN mode); `tools/online/cross_pc.sh run / host` on this PC's `%TEMP%`, sending the second PC
what its processes need over the same SSH, deleted before the results are fetched, or by a trap when a run is
interrupted (`--plain` too). Round N3B ran those remote steps for the first time (SESSION.md §9.7): every run ended
with no key or token on either PC or in its results (`cross_pc.sh keys` lists any), and the player's rendered game on
the second PC (`ssx3_xpc_play.bat`) joins with the `play.token` that `cross_pc.sh host` sends it.

**The cross-check with standard libraries.** The Python `cryptography` package (41.0.7, already installed system-wide
on the WSL distro; nothing was installed) has the IETF ChaCha20-Poly1305; `token_check.py` adds HChaCha20 (the
XChaCha draft's §2.2, 20 lines) and opens the tokens the game makes: public and private parts agree, the keys match.
Tokens it makes (`--issue`) were used by a whole 2-human session (§7): a backend can issue tokens with standard
libraries.

## 7. Results

| Gate | Result |
|---|---|
| Unit tests (`net_selftest`, Linux and Windows, and ASan + UBSan on Linux) | tokens, the handshake, DATA both ways, every byte of a DATA modified (refused, the original still opens), the replay window, a response from another address / late / forged, expired / another server / another race / a missing slot / another key / a changed token / changed expiry / a short request, a denial read by its client: all pass |
| Rejection tests over loopback (the real session as a secure server; clients behind a relay) | a replayed DATA, a modified byte, DATA from a source with no connection, a RESPONSE from another address, a plain packet, a forged token: each dropped and counted; an expired token, a token for another race, for another server: DENIED, the client fails with its reason; another build id, another data hash: REJECT with both values; a plain client never gets in; afterwards a second good client joins and the first is still served |
| Fuzz (`net_selftest --fuzz SECONDS`; ASan + UBSan, Linux) | seeds: a real handshake, a sealed DATA and every session message; mutations (bit flips, byte sets, splices, lengths) and random bytes. 300 s: 237 million packets into the decoders and the secure functions in memory, 54 million over UDP into a secure and a plain server; no crash, no sanitizer report; then a good client joins each server |
| Sessions (SESSION.md §11) | Linux -O0 / -O2 and Windows -O2, 2 and 6 humans, the conditioner (50-100 ms, jitter, 2% loss), link cuts, a crash and a rejoin with the same token, a spectator with its own token, tokens made by Python: 0 bad hashes, everyone finishes. The imported Garibaldi on the server (`SSX3_DEV_TRACK`): data hash `bc3fbeb6` (209.0 MB), a retail client refused with both values. The results gate: ROLLBACK.md §13 |
| Cost per packet | +25 bytes a datagram (+10% for the server's 250-byte average in a 6-human race, +40% for a client's 62-byte inputs, +28% with UDP / IPv4 headers); a seal 0.8-1.5 us, an open 0.8-2.3 us at -O2 (under 0.3 s of the server's 25.6 s CPU in a race): SESSION.md §11 |
| Determinism | Monocypher is linked as the audit's "crypto" origin: its instructions are checked as ours and no game function may call it; the audit: 0 findings on both binaries. Nothing of this round runs inside the simulation (the transport, the handshake, the hash thread before the race). classic_check identical at -O0 and -O2 (3,000 race ticks); trap_check 0 / 0, cc_check 0 fatal, override_check 0 findings, odr_check 0 new; no src/ change |
