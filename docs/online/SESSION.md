<!-- Published copy of the working note online/SESSION.md (privacy-scrubbed and regenerated): do not edit it here. -->

# The net session: transport, protocol, client and server (rounds N1B, N1C; §9: N1I, N1I2; §11: N3A; §12: N3C)

DESIGN.md §4.1 (the protocol), §4.2.4 (rollback only on a misprediction), §5 (the server), §7.2 (the wire input).
Round N1A (pc/net/race: the race descriptor, the barrier, the input timeline) and N0A3 (pc/net/rollback) are the two
seams this round plugs into. Base: fork 377440dc (N0A3 + N1A), workspace 77465ab.

Patches (scratch, `n1b/patches/`). Each applies to fork 377440dc on its own:
- `N1B_fork.patch`: the new files, host/plat/eekernel.{c,h} and pc/hooks.cpp's tick_end.
- `N1B_rollback.patch`: pc/net/rollback.{h,cpp}, which round N0A3 owns. It adds the online rollback request: about
  70 lines in 9 hunks.
- `N1B_ws.patch`: this file, tools/port/host_win32.py (`-lws2_32`) and tools/port/net_selftest.sh, against workspace
  77465ab.

No src/ change, so the PS2 build is untouched. Offline play doesn't change either: every piece is inert unless
`SSX3_SERVER` or `SSX3_CONNECT` is set. The classic gate is identical.

## 1. Files and layering

| File | What it is |
|---|---|
| host/plat/udp.{h,c} | The platform's UDP: non-blocking sockets (Winsock / BSD), resolve, a monotonic clock, a precise sleep |
| host/plat/eekernel.{c,h} | `HostSetVblankRate(rate)`: the vblank period divided by rate, clamped 0.8 .. 1.25 (time dilation) |
| pc/net/protocol.{h,cpp} | The message formats: encoders and decoders, every length checked; the quantisation of cInputSync |
| pc/net/transport.{h,cpp} | Peers over one socket: sequence numbers, acks, RTT, loss; the network conditioner (`SSX3_NET_SIM`) |
| pc/net/session.{h,cpp} | The server and client state machines (no game code: the self-test links them alone) |
| pc/net/nettest.cpp | `PcNetSelfTest`: unit tests, an in-process race on a fake simulation, a one-role-per-process mode |
| pc/net/netgame.cpp | The session in the game: SSX3_SERVER / SSX3_CONNECT, the race's frame hook, tick_end |
| pc/net/netglue.cpp | What the session reads from the game: input liveness, the device pad, the state hash |

pc/net/session.cpp and below include no game header. They take ticks, pads and hashes, so the self-test drives them
with a fake simulation, and a later round can drive them from a headless server. netgame.cpp is the only file that
knows both sides. It calls N1A's race API (PcRaceLoad, PcRaceAtBarrier, PcRaceStart, PcRaceTick, PcRaceAiTick,
PcRaceSetInput, PcRaceSetFrameHook, PcRaceManualStart) and the rollback API (below).

## 2. The protocol

Each datagram is a 12-byte transport header followed by one message. The header holds the magic `S3N1`, a sequence
number (u16), the newest sequence received (u16) and 32 ack bits. Each message is a type byte, a clock block and a
body, all little-endian. Datagrams stay at or below 1,200 bytes.

The clock block is `sendUs`, `echoUs` and `holdUs`: the sender's clock (µs, mod 2^32), the newest client time the
server has received, and how long the server held that time before this packet. The client derives the RTT and the
server clock offset from them, keeping the sample with the lowest RTT of the last 16.

| Message | Direction | Body |
|---|---|---|
| CONNECT | c→s | version, build id, data hash, nonce, wanted slot. Resent every 250 ms; also the keep-alive while loading |
| ACCEPT | s→c | nonce, race id, slot, human slots and their riders, the race descriptor (≤ 1,024 bytes) |
| REJECT | s→c | nonce, reason: version, build, data, full, started |
| READY | c→s | at the load barrier. Repeated every 100 ms; the server answers each with an ACCEPT (a keep-alive) |
| START | s→c | tick 0's due time in server µs and the tick period. Repeated every 50 ms until the client's first INPUT |
| INPUT | c→s | frame ack, current tick, first tick, count, then the client's inputs from the oldest unacknowledged one |
| FRAME | s→c | input ack, server tick, the lead report, then closed frames from the oldest the client hasn't acked |
| BYE | both | leaving, sent 3 times |

A FRAME also carries up to 2 hashes. A pad on the wire is cInputSync's compressed form: the count (24), a 24-bit
mask of the non-zero values, then those values (4-28 bytes). Each value is quantised exactly as
cInputSync::compressinput does it: `(unsigned char)(int)(v * 255.0f)`. The decode is `q * 0.003921568859368563f`
(R4). The client feeds its own rider the decoded value of what it sends, so its own rider and every other machine
use the same input.

Redundancy:
- An INPUT carries every input the server hasn't acked, up to 40 (the current tick is always included).
- A FRAME carries every closed frame the client hasn't acked, up to 40, oldest first.

A lost datagram therefore costs nothing while the next one arrives in time. There are no retransmission timers.

Each frame record has per-slot flags:
- `Late`: the input hadn't arrived, so the server repeated the newest earlier one.
- `Carried`: a press edge lost in a late input is carried into this tick.
- `Absent`: no packet for 500 ms; the server's bot drives the slot (N1C, §8.2), and its frames say `Auto`.

## 3. The server

The server owns the timeline. At each tick T's deadline (its frame's entry), `PcNetServerClose(T)` closes T's input
frame:
- Each slot gets its input for T if it arrived. Otherwise the slot repeats its newest input before T and is marked
  late.
- An input that arrives after its tick closed is not lost entirely. If it holds a press (buttons 0-15) that the
  applied pad lacked, the press is kept and applied at the next tick that lacks it (R5, `carried`).
- With `neutral` (a tick whose inputs the simulation doesn't take: the pre-race), every pad is released and no
  carry happens. The frame says so, so no client mispredicts those ticks.

The server simulates each tick once, never predicts and never rolls back.

Every 30 ticks it adds its state hash to the frames (since N3C, §12.3: chained over the 30 ticks since the last). Each
FRAME tells the client how early its inputs arrive (the lead report):
- The earliness of an input for tick t, received at time now, is `(t − lastClosed) − (now − lastCloseTime) / period`,
  in 1/256 tick.
- The report is the mean of the last 15 inputs and the spread: the mean of the last 120 minus their second lowest.

Server states:
1. Listen.
2. Each CONNECT with the right version and build gets the next free slot, or its own slot again (a repeat).
3. Wait for every slot's READY.
4. Announce START 500 ms ahead.
5. At the due time, leave the barrier.

Before the start, a client silent for 180 s is dropped: a load is not polled (§6.3). After the start, a client
silent for 500 ms is marked absent, and its slot repeats its last input. (N1C: the receive pump keeps loads alive, so
the limit is 30 s, and an absent slot is the bot's, §8.)

## 4. The client

States: connecting → accepted (loading) → ready (at the barrier) → started → ended or failed.

**Start.** The client sets its tick 0 at the server's start time (converted with the clock offset), minus a lead of
half the RTT plus 2 ticks. Its inputs then reach the server before their deadlines.

**Lead margin and time dilation.** Each FRAME's report gives the mean earliness E and the spread P, in ticks. The
target is E = 1 + P: one tick of margin beyond the observed jitter (DESIGN §4.1). The error is
`err = E − 1 − P`, and the rate comes from it:

| Condition | Rate |
|---|---|
| \|err\| < 0.25 | 1.0 |
| err < −2 (far behind: a hitch, or the start) | 1.20 (catch-up) |
| otherwise | 1 − clamp(0.01 · err, ±0.02): the design's ±2% |

**Prediction cap.** When the client runs more than 15 ticks past its newest confirmed frame, it slows down by 2% per
tick beyond 15, to at most −10%. `HostSetVblankRate` applies the rate (eekernel's vblank period), so the whole game
runs faster or slower: frames, audio ticks and timers.

**Ticks.** At each tick's start (`PcNetClientBeginTick`), the client compares each newly arrived frame with the
inputs it used for that tick. The first mismatch is the rollback tick. For each slot the client then feeds:
- its own slot: its own quantised input;
- each other slot: the confirmed frame, or failing that the newest confirmed input (the prediction).

At each tick's end (`PcNetClientEndTick`), it sends INPUT and sets the rate. Hashes are compared only for confirmed
ticks and only after any pending rollback (§5).

## 5. In the game (pc/net/netgame.cpp)

### 5.1 The server
Run it as `SSX3_SERVER=[host:]port SSX3_RACE=descfile SSX3_DEDICATED=1`.
1. The constructor sets `PcRaceManualStart`, so the race waits at its barrier for the session, and installs the frame
   hook.
2. The race loads from the descriptor (N1A).
3. The first frame hook opens the socket.
4. At the barrier, once every slot is ready, the server announces the start. At the due time it calls `PcRaceStart`.
5. At each frame's entry (race_hold, before the update) it closes tick `PcRaceTick() + 1`. It feeds every human slot
   with `PcRaceSetInput`.
6. At `tick_end`, every 30 race ticks, it adds `PcNetGlueHash` (since N3C, §12.3: every tick is hashed into
   chains, and the check sends the chains).

### 5.2 The client
Run it as `SSX3_CONNECT=host:port`. The frame hook runs on every debug-FE frame too, so the client connects from the
front end.
1. The ACCEPT's descriptor goes to `PcRaceParse`, then to `PcRaceLoad(desc, slot)`. `PcRollbackOnline(24)` turns the
   ring on. The presentation pool must be on from the arena's set-up, so the constructor sets `SSX3_PRES_POOL=1`.
2. At the barrier the client sends READY. At the due start it calls `PcRaceStart`.
3. At each first-run frame's entry:
   - `BeginTick`. On a mismatch at tick m, the corrected inputs of ticks m..T−1 go to the race's timeline
     (`PcRaceSetInput` overwrites), then `PcRollbackRequest(PcRaceAiTick(m))`. Rollback's `update_begin`, later in
     the same frame, restores the frame of AI tick m and re-simulates up to the present. N1A's `PcRaceTickInput`
     rebuilds each re-simulated tick's pads from the corrected timeline.
   - The local pad (the device, or `SSX3_NET_PAD`) is quantised, sent and fed decoded. The other slots get their
     prediction.
4. At `tick_end`, every 30 ticks, the hash is kept, re-simulated ticks included (since N3C, §12.3: every tick
   folds into the chains, and the check keeps them). After a first-run tick the client
   runs `EndTick`, `PcRollbackConfirm(PcRaceAiTick(confirmed))` (the results gate) and `HostSetVblankRate(rate)`.

### 5.3 Shared rules
- **Input liveness.** The human inputs are live exactly where the rollback ring runs (`PcNetGlueInputsLive` =
  rollback's Eligible): AI state ≥ countdown, game flow Gate .. Finishline, replay recording. Before that, every
  machine feeds released pads, and N1A forces neutral input past the finish (N1C: from the slot's rider's own
  finish, §8.4). Nothing outside the ring can be
  mispredicted.
- **The hash.** `PcNetGlueHash` is pc/net/statehash's groups without `rand.bx`, FNV-1a folded. `BXrandom` is the
  presentation's generator: machines that draw different numbers of frames part there while the simulation agrees
  (DETERMINISM.md §6).

### 5.4 The rollback API (N1B_rollback.patch, for N0A3's file)

```c
void PcRollbackOnline(int maxDepth);   /* online mode: the ring covers maxDepth ticks (no sync test) */
void PcRollbackRequest(int aiTick);    /* roll back to the frame of aiTick at the next update_begin (earliest wins) */
void PcRollbackOnlineStats(unsigned* rollbacks, unsigned* frames, unsigned* notInRing);
```

`OnlineRollback` walks back to the oldest recorded frame whose AI tick is the target. The ring's base frame is
allowed: the first live tick is the first one that can be mispredicted. It then rolls back with the sync test's
`Rollback`. If the sound thread is busy, it asks again at the next frame. In online mode `TickEnd` re-records the
re-simulated ticks' hashes instead of comparing them, since the inputs differ by design.

## 6. Tests

### 6.1 The self-test (no game)
`tools/port/net_selftest.sh linux|win32 [ticks] [sims...]` builds `pc/net/{protocol,transport,session,nettest}.cpp` +
host/plat/udp.c with `-DPC_NET_SELFTEST_MAIN` and runs it.
- Unit tests: quantisation against cInputSync's formula over every byte; codec round trips plus 20,000 fuzzed
  truncations and corruptions; the conditioner between two transports (lat 40, jit 10, loss 5).
- An in-process race: one server and 2 clients over loopback UDP, with skewed client clocks (+3.7 s, −1.23 s). The
  fake simulation folds every pad into a state, and each client keeps a ring of states to roll back. Scripted
  pads hold a button, wander the sticks and tap buttons 0/2/4.
- Checks:
  - every client's final state at every tick equals the server's;
  - hashes are checked (≥ ticks/30 − 2), with 0 bad;
  - no scripted press is lost within 64 ticks.

1,200 ticks per configuration; Linux and Windows both pass:

| SSX3_NET_SIM | Rollback depth mean | Prediction max | Lead (mean + spread) | Notes |
|---|---|---|---|---|
| none | 2.0 | 3 | 1.96 + 1.04 | |
| lat=50,jit=10,loss=2 | 6.0 | 7 | ≈ 1 + spread | |
| lat=100,jit=10,loss=2 | 9.0 | 10 | ≈ 1 + spread | |
| lat=150,jit=10,loss=2 | 12.0 | 13 | ≈ 1 + spread | |
| lat=50 … + a 300 ms client hitch | | | | 99 late ticks, 1-3 presses carried, 136 presses, 0 lost |

All configurations checked 40 hashes per client, 0 bad.

`--serve` / `--join` run one role per process. 3 processes on Linux and on Windows printed identical state lines.

### 6.2 Game races
The descriptor is N1A's 2-human Multi Play race: Snow Jam, 2 humans and 4 AI, seed 1. Each client's pad comes from
`SSX3_NET_PAD`, a file in N1A's race input format. The file is `ride2in.py OUT 0:0:gen 1:7:gen`: a forward ride
with a jump every 300 ticks, slot 1 seven ticks behind slot 0.

Each process runs hidden, with `SSX3_AUDIO=null` and `SSX3_DEBUGFE=1`. On Linux the server uses the software
renderer, except where noted. The conditioner sits on the server's transport (`SSX3_NET_SIM`): `lat` is the added
round trip, half each way, plus jitter in each direction and loss each way. Every race runs from the barrier through
the finish to N1A's race end ("race 1 over"), about 15,800 ticks (4.4 minutes).

Results, Linux, three processes (fork 377440dc + these patches; the earlier runs on N1A's tree, identical code):

| Conditioner | Hashes per client | Rollbacks (c1 / c2) | Depth mean / max | Prediction max | Late at the server | Update p99 (server / c1 / c2) |
|---|---|---|---|---|---|---|
| none | 528 checked, **0 bad** | 3 / 104 | 3.0 / 3 | 5 | 5 / 0 of 15,819 | 0.91 / 0.96 / 2.00 ms |
| lat=50,jit=10,loss=2 | 528, **0 bad** | 104 / 7 | 8.3 / 16 | 17 | 119 / 142 | 0.93 / 2.87 / 1.07 ms |
| lat=100,jit=10,loss=2 | 527, **0 bad** | 11 / 104 | 11.3 / 15 | 17 | 135 / 173 | 0.94 / 0.94 / 3.42 ms |
| lat=150,jit=10,loss=2 | 546, **0 bad** | 98 / 13 | 14.0 / 17 | 18 | 776 / 812 | 0.87 / 3.09 / 0.96 ms |
| none, server `SSX3_GFX=null`, 1,680 ticks | 56, **0 bad** | 0 / 9 | 4.6 / 9 | 12 | 590 / 545 | |
| Windows (3 exes), none | 528, **0 bad** | 4 / 104 | 3.0 / 3 | 3 | 0 / 0 | 1.02 / 1.04 / 1.50 ms |
| Windows (3 exes), lat=100,jit=10,loss=2, run alone | 527, **0 bad** | 10 / 104 | 11.1 / 12 | 14 | 1 / 6 | 1.00 / 1.00 / 1.75 ms |

How to read the table:
- **Hashes.** The state hash goes in every 30 ticks, and every client agreed with the server on each of them.
- **Per-tick files.** `SSX3_STATE_HASH_FILE` writes each process's per-tick group hashes on the first run.
  - The client that never had to roll back matches the server's file in every simulation group, at every tick.
  - The other client's file differs only on the mispredicted ticks it later corrected. Its re-simulated hashes
    match.
- **Rollbacks.** A client rolls back when the other rider's input changes, here a jump press or a stick move: about
  104 changes in the script. The 3-11 on the other client are the ticks where the other script's change came after
  its own. The race outcome is the same on every machine.
- **Lateness.** The lat 150 race ended 570 ticks later than the others. 776 and 812 of its inputs were late, so the
  server repeated those riders' previous inputs, and the race played out differently, the same on all three.
- **Update p99.** N1A's cost line: cGame::update's entry to the tick's end, so it includes a client's rollback and
  re-simulation.
  - The offline race with the same inputs (N1A's `SSX3_LOCAL_PAD` / `SSX3_REMOTE_PAD`, no session, no rollback)
    measures p99 0.98 ms (mean 0.47).
  - A client with no rollbacks measures the same: 0.96-1.04 ms.
  - A client that rolls back on every remote change measures 1.5-3.4 ms: a re-simulated tick costs about 0.25 ms,
    and depth grows with RTT. The latency runs ran three races at once (9 game processes on 32 threads).
- **Load.** Most late inputs fall at the start and under load: the Linux latency runs went three races at once.
  The Windows lat 100 race ran alone: 1 and 6 late, no capped ticks.
  - The catch-up (+20%) brings a client back. Its "catch-up ticks" ranged from 0 alone to 1,755 at lat 150.
  - At lat 150 the clients also hit the prediction cap: 702 and 139 capped ticks. Typical prediction there is about
    14 ticks: 9 for the RTT, 2.5 for the lead, and up to 1 frame of polling on each side. The cap and the catch-up
    then pull against each other (§7).
- **Windows.** The Windows run uses three Windows exes on Windows' own loopback (§6.3).
- **Classic gate.** It stays identical with the session compiled in and off.

### 6.3 Findings
- **WSL2 NAT mode does not forward UDP from Windows to a Linux process on localhost.** A Windows client cannot reach a
  WSL server at 127.0.0.1. The Windows tests therefore run every role as the Windows exe (the coordinator agreed).
  A Linux server reached from Windows needs WSL's mirrored networking or the VM's address.
  So no race mixed a Linux and a Windows client: that needs traffic beyond localhost, which this round's rules
  exclude. Round N0B found the two hosts simulate identically (DETERMINISM.md), so the hashes should agree as well.
- **`SSX3_GFX=null` on the server: fixed by N1A's final race.** On an earlier N1A tree, a null-renderer server parted
  from its clients in riders 2-3's `ground` group (the terrain contact) for the countdown and about 185 ticks after,
  then agreed again. The software renderer agreed throughout. On fork 377440dc a null server agrees in every
  simulation group at every tick (§6.2), so the dedicated target's null defaults are safe on this evidence. One whole
  race on the null server is still worth running before relying on it.
- **x87 precision changes the quantisation.** The self-test built without `-msse2 -mfpmath=sse` at -O1 gave 23,163
  quantisation mismatches against cInputSync's formula: `(int)(v * 255.0f)` computed at 80 bits. pc/ is compiled with
  SSE math (host_build), and tools/port/net_selftest.sh uses the same flags. Any other build of pc/net/protocol.cpp
  needs them too.
- **N1A's race tick must not mistake a rollback for the countdown's AI tick reset.** In the first runs every hash
  after the first rollback was wrong. With the intro skipped, the AI tick never drops at the countdown, so the first
  rollback's backward jump was taken as the reset and the race ticks shifted. N1A's TickOf now ignores the jumps a
  re-simulation makes (in 377440dc).
- **A load is not polled.** The race's loader has no cGame::update, so neither side's session runs during it, for
  about 30-100 s with three processes on one disc image. The server waits 180 s before dropping a silent client. The
  client discounts a poll gap over 1 s from the server's silence.
- **The first live tick is the first misprediction.** At the countdown's first tick, a remote stick already held is
  mispredicted (released, from the pre-race), so the ring's base frame must be a rollback target.
- **Re-running a rebuilt Windows exe at the same path can run the old image** while an earlier instance is still
  running. The test scripts copy each build to a new name.

## 7. Left for N1C (and later rounds)

N1C (§8) did §4.6 (the bot, reconnection, desync recovery), the server target's whole race, the cap
(§8.6), hitch recovery (§8.5) and the receive thread (§8.5). The rest stands.
- §4.5 smoothing: the client snaps after a correction; hooks to add are at the rollback request (the rider's
  pre-rollback pose) and at tick_end.
- §4.6: the absent slot's bot (`PcNetBotFn`, unused so far), reconnection (a CONNECT with `wantSlot` after the start
  is rejected `started`) and desync recovery (state transfer). A desync is only logged for now.
- The data hash: CONNECT carries a field, but it is 0. DESIGN §5's simulation data hash is N3.
- A real front end: the client connects from the debug front end (`SSX3_CONNECT` selects it, N1A). The lobby and
  accounts are later rounds.
- A dedicated server without rendering (§6.3) and with no game window; several races per server process (N1A's
  comma list works for one race per process here).
- High RTT: at 150 ms the prediction cap (15) binds. Typical prediction is about 14 ticks, so the cap's slowdown
  and the lead's catch-up pull against each other (702 capped and 1,755 catch-up ticks on one client, 4.7% of inputs
  late). Options: a larger cap (the user's call: DESIGN NR2 C accepted 15 ticks), sending at the tick's end on
  the server too, or a receive thread (each side's frame poll adds up to one tick).
- Catching up after a hitch: at most +20%, so a 300 ms hitch costs about 100 late ticks. Running several ticks per
  frame would recover faster.
- Earliness is measured at the server's poll, once per frame. A receive thread would give finer arrival times.
- Security: no authentication or encryption, and the nonce only pairs a reply with its connect.

## 8. Drops, rejoins, desyncs and spectators (round N1C)

DESIGN §4.6. Base: fork 24afec2e (N0A4), workspace 4b1efc3. Patches (scratch, `n1c/patches/`):
- `N1C_fork.patch`: pc/net/{session,transport,protocol}.{h,cpp}, netgame.cpp, netglue.cpp, nettest.cpp and
  host/plat/eekernel.{c,h} (the vblank rate's clamp, 0.8 .. 32).
- `N1C_race.patch`: pc/net/race.{h,cpp} (N1A's file): `PcRaceAbort`, and the neutral input past the line keyed to
  the rider's own finish (§8.4).
- `N1C_ws.patch`: this file and tools/port/play.sh (`ssx3_online.bat` passes `SSX3_NET_SLOT`).

No src/ change. Everything stays inert unless `SSX3_SERVER` or `SSX3_CONNECT` is set.

### 8.1 Protocol v2

| Change | What for |
|---|---|
| CONNECT: `flags` (spectate), `token` | a rejoin names its slot by the resume token; a spectator asks for no slot |
| ACCEPT: `started`, `token`, `serverTick` | the resume token; a late joiner learns the race is on and how far |
| FRAME: `ctrlFrom`, up to 4 hashes | who drives the recipient's slot (§8.2); the hashes of the ticks a frame covers |
| frame flag `Auto` | the slot's input came from the server's bot |
| CAUGHTUP (c→s) | the client has reached the log's end: its tick |
| DESYNC (both) | c→s: the bad tick and the client's 64 state-group hashes; s→c: the mask of the groups that differ |
| REJECT `token` | a token that matches no slot |

`ctrlFrom` is T_r (the first tick the player's input drives the slot again), −1 (the bot drives) or −2 (watch).

### 8.2 The bot and the handover (server)

A slot is taken by the bot:
- when it is silent for 500 ms after the start (absent);
- on a goodbye;
- on a desync report;
- on a rejoin (the slot is the bot's until the handover).

From the next open tick, `PcNetServerClose` fills the slot from `PcNetBotFn` and marks it `Auto`. The bot is
`PcNetGlueBot` (pc/net/netglue.cpp), the debug autopilot's model, run on the server's simulation:
- the left stick toward the AI path's look-ahead point (`cRider::IntersectPos`), quantised to halves, and stick up
  (tuck) on the ground;
- Cross for 20 ticks after 2 s slow (under 300) on the ground;
- the fall line (`mGroundNormal`) for 10 s when the rider has dropped less than 400 units in 10 s (stuck);
- nothing once the rider has finished.

*Since: a way out of a hollow (round BC1b) and, stuck on a rail, a jump each second (round DR1): MODES_ONLINE.md 29.7,
30.4. Once the players still there are home, the event no longer waits for a rider the bot drives (30).*

It drives about as well as N1A's scripted pad. In the A race it brought slot 1 from tick 3,028 to the line at
11,588.

The handover: once the client reports CAUGHTUP at its tick `s`, the server sets
`T_r = max(lastClosed, s) + RTT in ticks + 30`. From T_r the slot takes the client's inputs again, and every
FRAME carries T_r so the client knows when its own input counts. The server keeps the whole race's frame log, so
a client that is far behind gets it from any tick. Frames past a client's ack go out in a window of 1,600 frames,
6 packets a poll, and the window steps back after 300 ms without progress.

### 8.3 Catching up (client)

The client's control states:
- **Player**: its input drives its slot.
- **CatchUp**: the bot drives; the client fast-forwards the log.
- **Watch**: a spectator, or a client after its second desync.

A client enters CatchUp when a frame shows its slot `Auto` at a tick ≥ its control tick (a drop it didn't see),
after a desync, or when its ACCEPT says `started` (a rejoin).

While catching up it simulates confirmed frames only. `PcRollbackCatchUp` (N0A4) gets the server's estimated tick
less 30, so frames far before it take no ring point; it's cancelled at the catch-up's end. A frame whose tick
hasn't arrived holds (§8.5). The rate is 32
(the vblank 32 times as often; `HostSetVblankRate`'s clamp is now 0.8 .. 32). One picture in 16 is drawn; the rest
are built and dropped (`cNullGraphicsMan::setDiscard`). At the log's end it reports CAUGHTUP every 100 ms and
predicts its own slot like a remote one. At T_r it takes its input back.

- **Same process, network drop.** The conditioner can cut the link: `SSX3_NET_SIM=...,cut=MS,cutat=TICK`.
- **New process, crash.** `SSX3_NET_RESUME=file`: the client writes "slot token" after the ACCEPT, and a restarted
  process reads it and rejoins its slot with that token. It loads the race and fast-forwards from tick 0.

### 8.4 Desyncs

Every 30 ticks the hash comes with its 64 group hashes (since N3C, the chains over 30 ticks: §12.3) (pc/net/statehash's
groups, `rand.bx` as 0). The client keeps the groups of its last 16 hashed ticks. On a hash mismatch,
`PcNetClientLostSync`:
1. counts a desync and stops sending inputs (the server's bot drives);
2. sends DESYNC with the tick and its groups;
3. asks for a resynchronisation.

The server logs the groups that differ by name (for example `r1.pos`); it keeps every hashed tick's groups for the
whole race. The game then calls `PcRaceAbort`, the race leaves to the front end, and it is loaded once more. That
load fast-forwards as a rejoin does.

Until N1E the reload was done twice (a scrub race, started and left at race tick 1, then the real load). A second load
in one process wasn't a fresh load: AI riders 2 and 3's ground contact differed from the first tick. N1E found the
cause (RACE.md §3, the scripts' play counts), and `race_seed` now resets those counts at every descriptor load. One
load is enough.

After the second desync, the server answers `ctrlFrom = −2` and the client watches the rest of the race.

**A spectator's mismatch** (N1F) reloads it the same way: it counts the desync and asks for a resynchronisation,
then loads and fast-forwards to its place 180 ticks behind the server. After `kNetSpectatorResyncs` (3) it only logs
and watches on, so a spectator that can't follow the race doesn't reload forever. The fault `SSX3_NET_DESYNC` works
on a spectator too: it moves the rider of slot 0 in the spectator's own game.

The same path handles a rollback the ring can't reach: `PcRollbackRequest` answers `kPcRollbackOutOfRing` (N0A4),
and pc/net/rollback's "not in the ring" count stays as a backstop. A long stall's paused frames can fill the ring,
and the state may part from that tick on, so this is never passed over silently.

Tick 0 is no longer hashed. The countdown's 180 AI ticks all have race tick 0, so the hash depended on when it was
taken; a reloaded race hit that.

**Neutral input past the line** (N1A's rule, found by N1D): it was keyed to the game flow's Finishline. The results
gate moves that state per machine, and a re-simulated frame can enter it, so the hashes parted after the finish.
`PcRaceTickInput` now zeroes a slot's pad once its own rider has finished (`cRider::mFinishTime ≥ 0`), which is
simulation state: every machine agrees on it at every tick.

Test fault: `SSX3_NET_DESYNC=T[,T2]` moves the client's own rider 2 units along x on every run of the ticks from T
until the desync is seen, for at most 300 ticks. A single move can be undone by a state that re-derives the
position: one at tick 2,000 was.

### 8.5 Holding, keep-alives and hitches

**The hold.** The frame hook (race_hold) waits inside, polling and acknowledging, when the frame would begin a tick
that:
- as Player, is more than the hold depth past the newest confirmed frame. The hold depth is the ring's reach less 1
  (`PcRollbackRingTicks`, 31-32 ticks at full ring). While the ring fills, at the race's first live ticks, nothing
  older is live, so it is `ring − 2`. A reach that shrinks (paused frames) binds. Since 2026-12-24 it is also at most
  the reach *after* the tick, plus 1 (`PcRollbackRingTicksNext`): the tick's frame pushes the oldest point out, and up
  to three frames behind it may have none, so the reach can fall from 31 to 28 at once (before: a first correction one
  tick past the ring, a desync that was none); or
- catching up or watching, has no frame yet.

Since N1F the hold no longer blocks the frame. The frame waits at most 10 ms (`kHoldSliceUs`), polling and
acknowledging. If the hold goes on, the frame is skipped (`PcRaceSkipFrame`): no tick runs and no ring point is
taken, but the picture is drawn from the state as it is, and the window's events are pumped. The next frame waits
again. So a dropped player's window stays live, and the smoothing keeps easing.

After 300 ms of holding (`kNoticeAfterMs`) the perf overlay's row shows a notice, whether or not the overlay is on:
- `WAITING FOR THE SERVER`, while datagrams still arrive;
- `CONNECTION LOST - WAITING FOR THE SERVER`, once nothing has arrived for 500 ms (`kSilentMs`, the server's own
  absence limit).

The notice goes when the hold ends. A hold of 300 ms or more is logged: `held N ms (F frames drawn, not simulated)
at race tick T`. After 15 s (`kHoldMaxMs`) the client gives up holding and runs on, as before.

A paused frame (`stream_pause`) would use up a ring slot, so it can't serve as the hold.

**The receive pump.** A thread polls the socket every 2 ms under one recursive lock shared with the game's thread
(`SSX3_NET_PUMP=0` turns it off). It keeps the session alive during loads, when the game runs no frame. The
server's pre-start silence limit is now 30 s (it was 180 s). It sends nothing once the race runs, so a frozen
client loses its slot to the bot after 500 ms.

Measured over two whole races on the dedicated server target (`--target server`: null graphics, null audio) at
lat 100 + jit 10 + loss 2, both run together:

| | RTT at the server | Rollback depth, mean | Re-simulated ticks (c1 + c2) | Late at the server |
|---|---|---|---|---|
| pump on (default) | 124-125 ms | 9.1-9.4 | 1,025 | 64 of 31,640 (0.2%) |
| `SSX3_NET_PUMP=0` | 152-155 ms | 10.9-11.0 | 1,270 | 2 |

Without the pump, a datagram waits for the next frame's poll: up to a tick each way, so about 28 ms more round trip.
The client then leads by that much more. Its inputs are almost never late, but every rollback re-runs about 2 ticks
more (−19% re-simulation with the pump). The pump stays on: it turns the frame poll's delay into an exact
measurement, and the lead margin (1 tick + the spread) absorbs the rest. All four clients' hashes matched (526-527,
0 bad), and the server-target race ran from the barrier to the race end (tick 15,818).

**Hitches.** `SSX3_NET_HITCH=T:MS[,T:MS]` freezes the client for MS ms at tick T. At the next tick it is behind the
server by `behind` ticks. Above 6, the rate is `1 + behind/4`, at most 32, with the pictures dropped above 1.5. A 2 s
freeze crosses the 500 ms absence, so the bot drives and the client hands back as after a drop.

**Spectators.** `SSX3_NET_SPECTATE=1` connects with the spectate flag and takes a spectator entry (2 per server).
It loads, fast-forwards, and then runs 180 ticks (3 s) behind the server's estimated tick at ±5%. It never predicts
and never rolls back (no ring). It checks hashes, and a mismatch reloads it (§8.4).

**Slots.** `SSX3_NET_SLOT=N` asks for slot N, which play.sh's `ssx3_online.bat` uses: 0 for the player, 1 for the
scripted rider. Without it, the next free slot is taken.

### 8.6 The prediction cap

The measurement used Linux, three processes, a race to tick 3,600 (both clients exit there), and the conditioner
`lat=L,jit=10,loss=2` on the server (L is the added round trip). "Late" counts both slots' inputs that missed their
frame, as a share of 7,200. "Re-simulated" sums both clients' rollbacks and the ticks they re-ran; the cost is about
2.8 ms a tick with the render, 1.2 without (ROLLBACK.md). The frame intervals come from `SSX3_PERF_TIMES`, the race
part, both clients.

| lat, cap | Late | Rollbacks / re-simulated ticks | Prediction max | Capped ticks | Cap used | Holds | Frame p99 / max (ms) |
|---|---|---|---|---|---|---|---|
| 100, 15 | 0.6% (45) | 24 / 219 | 13 | 0 | 15 | 2 (113 ms) | 18.2 / 28.5 |
| 100, 20 | 0.6% (44) | 24 / 216 | 13 | 0 | 20 | 2 (116 ms) | 18.2 / 25.0 |
| 100, adaptive | 0.8% (58) | 24 / 219 | 14 | 0 | 13 | 2 (124 ms) | 18.4 / 28.1 |
| 150, 15 | 0.6% (43) | 24 / 290 | 16 | 29 | 15 | 2 (110 ms) | 18.7 / 30.2 |
| 150, 20 | 0.9% (65) | 24 / 291 | 17 | 0 | 20 | 2 (118 ms) | 18.3 / 57.8 |
| 150, adaptive | 0.6% (46) | 24 / 294 | 17 | 0 | 16-17 | 2 (105 ms) | 18.4 / 27.4 |
| 200, 15 | 0.7% (51) | 25 / 373 | 18 | **370** | 15 | 2 (124 ms) | 18.3 / 30.7 |
| 200, 20 | 0.9% (67) | 25 / 373 | 20 | 0 | 20 | 2 (127 ms) | 18.5 / 29.1 |
| 200, adaptive | 0.7% (49) | 24 / 365 | 20 | 0 | 19-20 | 2 (116 ms) | 18.9 / 34.8 |

Every client's hashes matched. The two holds (one per client, about 110 ms) came at the first live ticks, while the
ring was still filling and its reach was short. The hold now follows the reach only once it shrinks (fixed after
these runs).

Findings:
- **The round trip sets the rollback depth, not the cap.** A rollback re-runs about 9, 12 and 15 ticks at 100, 150
  and 200 ms whatever the cap. The cap only decides whether the client slows down, at 2% a tick past it.
- **Unloaded, the late rate is noise.** Every configuration lands at 0.6-0.9%, the scripted pads' input changes
  meeting the jitter. Even cap 15 at 200 ms (370 capped ticks, 10% of the race slowed) stays at 0.7%.
- **Loaded, a fixed 15 binds.** N1D's play-test (three processes on one PC, a rendered window, the player) saw 7-8%
  late at lat 100 with the cap holding for about 1,700 ticks. There, frames run long, prediction grows past 15, and
  the cap's slowdown pulls the lead under the deadline. These headless runs do not reproduce that load.

**Chosen: adaptive, now the default** (`kNetCapAdaptive`; `SSX3_NET_CAP=N` still fixes it). The cap is
`ceil(RTT / tick) + lead + 4`, at most 30: 13 at 100 ms, 16-17 at 150, 19-20 at 200.
- It costs nothing measurable at any round trip here.
- It never binds in the steady state. It only catches spikes more than 4 ticks past what the round trip explains:
  a server hitch, or a frame that ran long. A fixed 15 starts binding at 150 ms (29 ticks) and holds 10% of the
  race at 200; a fixed 20 would bind from about 250 ms.
- Its ceiling of 30 stays inside the ring's reach (`PcRollbackRingTicks`, 31-32 with N0A4's ring). The hold
  (`PcNetClientMustHold`, at the reach less 1) keeps any prediction rollback-able.

The ring stays at 24 (`SSX3_NET_RING`; N0A4's ring keeps depth + 10 points).

### 8.7 Tests

**Self-test** (`tools/port/net_selftest.sh`, in-process, 1,200 ticks). The default list adds:
- `drop=500:2500` (lat 100): the bot from tick 500, CAUGHTUP, the handover;
- `crash=400:1500,spect=700`: a rejoin with the token, and a spectator from tick 700;
- `desync=300:800`: two desyncs, so the client watches;
- `hitch=2000`.

All 9 pass on Linux and Windows. Every node's state equals the server's, and no rollback goes past the ring.

**Game races** (whole races, 15,819 ticks: Snow Jam, 2 humans + 4 AI, the N1B setup; the conditioner on the
server):

Linux runs all three processes on Linux. Windows runs three hidden exes (WSL can't carry UDP from Windows to Linux).
"Hashes" is per client: checked, bad.

| Scenario | Where, conditioner | What happened | Catch-up | Hashes |
|---|---|---|---|---|
| Bot: c1 exits at tick 3,000 (`SSX3_NET_EXIT_AT`) | Linux, lat 100 + jit 10 + loss 2 | the bot from 3,028; slot 1 crosses the line at 11,588 under the bot | | c2: 528, **0 bad** |
| the same | Windows, the same | the same, to the tick (11,588) | | c2: 527, **0 bad** |
| Drop: the link cut for 3 s at tick 3,000 | Linux, lat 50 + jit 10 + loss 2 | the bot 3,028 .. 3,240; c1 held 2.7 s (the ring's reach) | 452 ms, 186 ticks | 528 / 528, **0 bad** |
| the same | Windows, lat 100 + jit 10 + loss 2 | the bot 3,029 .. 3,246; held 2.8 s | 494 ms, 189 ticks | 524 / 524, **0 bad** |
| Crash: exit at 3,000, a new process 5 s later with the resume token | Linux, lat 50 + jit 10 + loss 2 | the bot 3,028 .. 4,826 | 19.6 s, 4,788 ticks from 0 | 528 / 528, **0 bad** |
| the same | Windows, the same | the bot 3,029 .. 4,819 | 19.2 s, 4,781 ticks | 525 / 525, **0 bad** |
| the same, on N0A4 (`PcRollbackCatchUp`) | Linux, the same | the bot 3,027 .. 4,588 | **15.5 s, 4,551 ticks** (3.4 ms a tick, was 4.1) | 532 / 532, **0 bad** |
| Desync twice (`SSX3_NET_DESYNC=2000,6000`) | Linux, lat 50 + jit 10 + loss 2 | DESYNC at 2,010 (`r1.pos`, and every rider's `rel`); reload twice; handover at 3,563. DESYNC at 6,000 (`r1.pos`); it watches to the end | 25.3 s from the reload, 3,526 ticks | c1: 788, 2 bad (the two forced); c2: 527, **0 bad** |
| the same | Windows, the same | the same groups; handover at 3,509; watch after 6,000 | 24.3 s, 3,471 ticks | c1: 788, 2 bad; c2: 527, **0 bad** |
| Spectator joins at server tick 5,365; c1 freezes 300 ms at 4,000 and 2 s at 8,000 | Linux, lat 100 + jit 10 + loss 2 | 300 ms: no bot, 40 late inputs. 2 s: the bot 8,029 .. 8,180. The spectator watches 180 ticks behind | 2 s freeze: 405 ms, 136 ticks | c1, c2: 490, **0 bad**; spectator: 484, **0 bad** |
| the same | Windows, the same | 2 s: the bot 8,029 .. 8,172 | 275 ms, 128 ticks | 527 / 527, **0 bad**; spectator: 521, **0 bad** |
| N1F: drop, the link cut 3 s at 3,000; a spectator from server tick 5,735 with faults at 7,000 and 10,000 (`SSX3_NET_DESYNC` on the spectator) | Linux, lat 50 + jit 10 + loss 2 | the bot 3,027 .. 3,235; c1 held 2,558 ms, drawing 138 frames with the notice. The spectator reloaded at 7,020 and 10,020 and watched to the end (15,300, N1F's descriptor) | c1: 367 ms, 173 ticks | 509 / 509, **0 bad**; spectator: 1,072, 2 bad (the faults) |

Every whole race ran to N1A's race end at tick 15,819. A desync's catch-up includes the two loads, so the bot drove
1,493-1,547 ticks there. Every race since the per-rider neutral input (§8.4) ended normally on both platforms, though
the scripted pads keep pressing Cross until each rider's own finish. No client's finish overlay took one as Restart.
For example, in the N0A4 rejoin race slot 1 finished 2,155 ticks before slot 0, whose pad pressed Cross 7 times in
between.

### 8.8 Left

- Catch-up speed: 3.4 ms a fast-forwarded tick with N0A4's catch-up (4.1 before), so about 5x real time from a
  rejoin at tick 0. What's left is the update and the discarded render.
- The presentation stream (`rand.bx`) still parts on a reload (RACE.md §8), but since N1F nothing in the simulation
  reads it in a descriptor race: the scripts' cast draws from the race's own stream (RACE.md §10).
- A dropped player's own rider stops once its prediction reaches the ring (2.6-2.8 s in the cut tests). The window
  stays live with a notice (§8.5), but the rider doesn't move. A wider ring, or predicting without recording, would
  keep it moving.
- After the hold, the client catches up by running up to 32 ticks a picture without drawing them (about 0.4 s for
  3 s held). Drawing a few of them would show the catch-up instead of a jump.
- The bot doesn't trick. It's enough to finish a race, not to score.

---

## 9. Over the internet: the two PCs (rounds N1I, N1I2, N3B)

DESIGN §10's N1i: the same session between the user's two PCs, over a real internet path. Round N1I (fork 29fa9127,
N1F's -O0 exe `ssx3_host-29fa9127-eee7fd.exe`) ran the server on the second PC; round N1I2 (workspace 0afcfc0)
added the -O2 exe tools/port/play.sh now builds (fork a12c75f4, `ssx3_host-a12c75f4-O2-4154fa.exe`), round N1J's
audio fix (fork fdcbad88) and the server on the main PC. No code change: the server's bind address was already an
option (`SSX3_SERVER=ADDR:PORT` goes through getaddrinfo, so `0.0.0.0` or a Tailscale IP both work).

### 9.1 The setup

| | Main PC | Second PC |
|---|---|---|
| Machine | Windows 11 Pro, Ryzen 9 9950X3D | a Proxmox VM: Ryzen 5 3600, GTX 1660, Windows 11 Home |
| Tailscale IP | <a tailnet address> | <a tailnet address> |
| Reached by | WSL interop (`cmd.exe`): WSL's NAT drops UDP from Windows to Linux, so every process is the Windows exe | Windows OpenSSH (an account of its own, a key), no desktop session: hidden null-renderer processes only |
| Folder | `%TEMP%\ssx3_xpc` (local disk: a write to the `\\wsl.localhost` share takes 40-120 ms, §8.5's note) | `C:\ssx3test\n1i` |

- **The path.** `tailscale ping` reports a direct path (the second PC's public endpoint, no DERP relay). The round
  trip is 65-70 ms by ICMP and by UDP, and the sessions measured 64-65 ms at their connect. The two PCs are in two
  homes, so this is a real internet path.
- **The exe** holds data from the user's disc. It went only to the test second PC, over SSH via Tailscale
  (CLAUDE.md (private notes) rule 1's private-testing exception): about 7 MB gzipped, 5-20 s.

### 9.2 The firewall

Read-only checks on both PCs (`netsh advfirewall`, `Get-NetConnectionProfile`), the same on each:
- Every profile is on, with `BlockInbound,AllowOutbound`.
- The Tailscale adapter is in the **Private** profile; the LAN adapter is Public.
- **Tailscale's own rule `Tailscale-In`** (Domain, Private) allows **any** inbound traffic to the PC's Tailscale
  address: any program, protocol and port. Tailscale installs it.
- There was no rule naming ssx3_host.exe and no block rule that covers it. A block rule would override the allow.

**Test.** A PowerShell UdpClient (`udpcheck.ps1`, an echo and a pinger) sent an unsolicited first datagram each way:
- the second PC listening on 0.0.0.0, main sending: 5 of 5 answered;
- main listening on its Tailscale IP, the second PC sending: 5 of 5 answered, 65-93 ms.

**Finding:** inbound UDP over Tailscale reaches any program on either PC, with no firewall change, no prompt
answered and no elevation. A server can listen on either PC, and the order (who sends first) doesn't matter.

**The server on main (B-a, B-c, round N1I2).** The server bound main's Tailscale IP (<a tailnet address>) and the second
PC's client reached it at once, with no rule for ssx3_host.exe and no prompt answered. Main's inbound rules: 702
after the runs, as before them (N1I's 701 plus `Microsoft Edge (mDNS-In)`, which Edge added between the rounds), and
no rule names ssx3_host.exe, allow or block. If a prompt showed on main's desktop, it was not answered by the end, and
the traffic passed anyway through `Tailscale-In`.

What is left:
- **A firewall prompt** may still show on a desktop the first time ssx3_host.exe binds a non-loopback address. The
  second PC's SSH session has no desktop, so nothing shows there.
- **The answer.** Traffic over Tailscale passes whatever the answer is. Only "Cancel" on a prompt that names the
  Private profile would add a block rule for the exe, and that rule would then win over `Tailscale-In`.
- **Exposure.** Binding the server to the Tailscale IP (cross_pc.sh's default) keeps it off the LAN and public
  adapters altogether.

### 9.3 The results

Whole races (N1A's 2-human Multi Play descriptor on Snow Jam, 2 humans + 4 AI; the helper's pads ride forward and jump
every 300 ticks, so slot 0 crosses the line at race tick 17,305 and every race ends at 17,715), real time, every process
hidden with null graphics and audio. Slot 0 (the "user", scripted) runs on main and slot 1 (the scripted "bot" rider) on
the second PC; the server runs on the PC the table names, bound to its Tailscale IP. The conditioner (`--sim`) is the
server's, on top of the real link. Per client, user / bot: the RTT the client measured at its start (the server's
average in brackets); rollbacks: count, mean depth, max depth; prediction max / cap; late (the client's `own late`: its
inputs that missed their tick at the server); hashes checked, bad; and `compare_runs --all` against the server's file:
the longest run of consecutive differing ticks (§9.4) and whether the race's last tick agrees.

| Run | Fork, build | Server; fault | What happened | RTT ms, user / bot | Rollbacks: count, mean, max depth (user / bot) | Prediction max, cap (user / bot) | Late (user / bot) | Hashes: checked, bad (user / bot) | vs the server: longest differing run (user / bot); the last tick |
|---|---|---|---|---|---|---|---|---|---|
| A-a | 29fa9127, -O0 | second PC; none | the bot client died at race tick 15,126 in EA's audio mixer (¹); the server's bot drove slot 1 from 15,334 and crossed the line at 16,526. **The session survived** | 65.4 (79.5) / 0.3 | 207, 6.0, 7 / 96, 2.0, 2 (to 14,400) | 8, 10 / 3, 7 | 1 / 2 | 590, **0** / 479, **0** (to 14,400) | 8, then 76 (²) / 2; identical |
| A-b | 29fa9127, -O0 | second PC; lat 100 + jit 10 + loss 2 | clean | 172.2 (191.5) / 105.9 (123.3) | 129, 13.2, 16 / 124, 9.2, 14 | 18, 18 (2 ticks capped) / 14, 14 | 4 / 7 | 590, **0** / 590, **0** | 14 / 14; identical |
| A-c | 29fa9127, -O0 | second PC; the user's link cut 3 s at race tick 3,000 | the user held 2,563 ms; the server's bot drove slot 0 for 205 ticks from 3,029; caught up in 345 ms (172 ticks); the handover at 3,234 | 64.8 (72.7) / 1.0 | 124, 6.1, 18 / 122, 2.0, 3 | 30, 10 (20 ticks capped) / 4, 7 | 69 / 0 | 590, **0** / 590, **0** | 8 / 2; identical |
| A-a2 | a12c75f4, -O2 | second PC; none | clean | 63.5 (79.2) / 0.1 | 122, 6.2, 7 / 118, 2.0, 2 | 9, 10 / 3, 7 | 6 / 1 | 590, **0** / 590, **0** | 7 / 2; identical |
| A-a3 | fdcbad88, -O2 | second PC; none | clean: A-a on the fixed exe | 68.1 (86.7) / 0.2 | 122, 6.2, 7 / 118, 2.0, 2 | 8, 10 / 3, 7 | 6 / 0 | 590, **0** / 590, **0** | 7 / 2; identical |
| B-a | fdcbad88, -O2 | **main**; none | clean (³) | 1.8 / 66.2 (78.1) | 118, 2.0, 2 / 122, 6.0, 7 | 3, 7 / 8, 10 | 0 / 7 | 590, **0** / 590, **0** | 2 / 6; identical |
| B-c | fdcbad88, -O2 | **main**; the bot's link cut 3 s at race tick 3,000 | the bot held 2,577 ms; the server's bot drove slot 1 for 196 ticks from 3,030; caught up in 184 ms (163 ticks); the handover at 3,226 | 2.0 / 65.8 (77.3) | 119, 2.0, 2 / 124, 6.2, 25 | 3, 7 / 30, 10 (20 ticks capped) | 0 / 68 | 590, **0** / 590, **0** | 2 / 7; identical |

(¹) A-a's crash: an access violation in EA's audio mixer (`MIX_audioslice` called a garbage filter pointer, from
`SNDDRV_thread`), with `SSX3_AUDIO=null`. Round N1J found and fixed it (fork fdcbad88, ROLLBACK.md §6.1): online
clients never installed the sound seam, so a replayed play call left an orphaned looped voice that later wrote over
EA's sound heap. The table counts it as "the session survived": the server's bot took the rider over and the other
client raced on to the end with 0 bad hashes. A-a3 is A-a again on the fixed exe; no client crashed on it (A-a3, B-a,
B-c).
(²) After the server's bot took slot 1 over, slot 1's input changed nearly every tick, so the user's prediction of it
was wrong on nearly every tick until the rollback corrected it: runs up to 76 ticks, all corrected (0 bad, the last
tick identical).
(³) B-a's first try: main's slot-0 process never started (its `cmd.exe`, through WSL interop, ended without a word
and without the bat's start line), so the server waited with slot 1 alone until it was stopped through the control
files. The second try is the row. The helper now retries such a launch once (§9.4).

What the runs show:
- **0 bad hashes** on every client in every race, both orientations, -O0 and -O2, with the conditioner on top of the
  real link, and across a 3 s cut. Each client's last tick equals the server's.
- **The real link costs what the loopback conditioner predicted.** The far client (65-68 ms) rolls back about 6
  ticks at a time (mean 6.0-6.2, max 7) with the adaptive cap at 10; the client on the server's PC rolls back 2
  (cap 7). With 100 ms + 10 jitter + 2% loss added (A-b, 170 ms in all), the depths are 13 and 9 with the cap at 18
  and 14, in line with §8.6's adaptive cap on loopback (13 at lat 100, 16-17 at lat 150).
- **Reconnection over the real link** works from either side: the cut client held 2.56-2.58 s (the ring's reach),
  the server's bot drove 196-205 ticks, the catch-up took 345 ms (main, A-c) and 184 ms (the second PC, B-c), and
  the player took the rider back about 40 ticks after that.
- **The orientation doesn't matter**: B-a mirrors A-a3 (the far client 6.0 / 7 vs 6.2 / 7; the near one 2.0 / 2).
  The server's average RTTs run 12-19 ms above the clients' own on both links (to the far client 77-87 ms vs
  63-68; to the near one 11.6-15.4 vs 0.1-2.0), so most of that is the server's own receive and send timing, not
  the network.
- **-O2:** the update's mean per process fell from 0.38-0.41 ms to 0.22 ms (main's client), 0.62-0.65 to 0.38 ms
  (the second PC's server) and 0.76-0.79 to 0.51-0.55 ms (the second PC's client); main's server takes 0.17-0.19 ms.

### 9.4 The helper: tools/online/cross_pc.sh

Run from WSL on the main PC. It only starts processes and copies files; it changes no setting on either PC.
- `stage`: copies the exe (default play/build_o2's, the -O2 build; `XPC_EXE` names another), SDL3.dll, the race
  files and `xpc_role.bat` to `%TEMP%\ssx3_xpc` here and to the second PC's folder. The exe goes over SSH only when
  its hash differs. Stage between runs only, never during one.
- `run NAME [--server there|here] [--bind ADDR] [--sim SIM] [--cut]`: one whole race.
  - Slot 0 ("user") always runs on main, and slot 1 ("bot") on the second PC. The server runs on either PC, bound to
    that PC's Tailscale IP by default.
  - `--sim` is the server's conditioner, on top of the real link. `--cut` cuts the far client (the one not on the
    server's PC) for 3 s at race tick 3,000.
  - Each process is hidden, with null graphics and audio, its own saves and settings, `SSX3_NET_LOG=1800`, and a
    state hash file. A watchdog writes `exit` to each one's `SSX3_CTL` file after 12 minutes.
  - Results go to `$XPC_OUT/NAME`: the logs, the hash files, a crash's minidump and report, and `summary.txt` (the
    closing report lines, the session's events, and `compare_runs.py --realtime --all` of each client against the
    server).
- `host`: the rendered test (§9.5). `clean`: removes what `stage` put on both PCs; `clean --keep-play` keeps what
  `ssx3_xpc_play.bat` needs on the second PC (round N3B).
- **Secure by default (rounds N3A, N3B; §9.7).** `run` and `host` make a fresh key, a race id and the tokens on main,
  send the second PC only what its processes need, and delete them all when the run ends or is interrupted, before
  the results are fetched; the run's summary ends with `keys and tokens left: here none; there none; in the results
  none`, and `cross_pc.sh keys` lists them at any time. `--plain` runs the LAN mode.
- `run --reject` (round N3B): before the riders join, three clients on the far PC that the server must refuse (a
  token that expired a minute ago, a token for the other PC's address, a client with no token); the race follows.
- `logwatch.ps1` (round N3B) times each client's connect: the game's log lines carry no time, so it reads the growing
  log and stamps each `[net] client` line (1 ms polls, then a spin from `connecting to`). The summary gives the
  handshake and the accept in ms from `connecting to`, the data hash's time, and each process's bytes sent per race
  second (`plain` = what the LAN mode would send for the same messages, `on the wire` = sealed).
- `compare_runs.py --all` (new) counts every differing tick in runs, instead of stopping at the first one.
  - A client's file holds each tick's first run, so its mispredicted ticks differ from the server's file until the
    rollback corrects them.
  - In a healthy session, a run is never longer than the prediction depth while the remote inputs change now and
    then, and the race's last tick agrees. A rider whose input changes every tick (the server's bot) makes every
    predicted tick wrong, so its runs grow (A-a).
- `xpc_role.bat ROLE ADDR PORT DIR SIM` is the one process.
  - cmd splits arguments at `=` and `,`, so SIM travels with `#` for `=` and `+` for `,`.
  - Over SSH, `cmd /c` runs it in the SSH session, and the session ends with the process.
  - On main, `cmd.exe` runs it through WSL interop, its own output in `here/ROLE.cmd.txt`. A launch that ends before
    the bat's start line is tried once more (B-a's first try, note ³).

### 9.5 A rendered game on the second PC (for the user)

SSH has no desktop, so a window can't be opened from here. These steps open one by hand. Everything except steps 1
and 2 happens at the second PC's own desktop: in person, or through a remote desktop tool already in use there.

1. **Stage** (main PC, WSL), once per new exe. It checks the exe by hash and sends it only when it changed:
   `XPC_PROMPTS='C:\ssx3test\testbundle-b9ba0e2b-dd567b\prompts' tools/online/cross_pc.sh stage`
   This leaves `C:\ssx3test\n1i\ssx3_xpc_play.bat` beside the exe, SDL3.dll and the button prompts.
2. **Host** (main PC, WSL): `tools/online/cross_pc.sh host`, or `host --sim lat=100,jit=10,loss=2` for a worse
   network on top of the real one.
   - It starts the server (bound to main's Tailscale IP, port 27800) and the scripted rider (slot 1), both hidden.
     Then it waits (20 minutes at most).
   - **Secure** (round N3B): it makes this race's key and tokens on main and sends the second PC slot 0's token as
     `C:\ssx3test\n1i\play.token`; when the server ends it deletes the token there and everything here.
     `host --plain` runs the LAN mode instead (no key, no token).
   - The first time, main's desktop may ask about ssx3_host.exe: answer **Allow**.
3. **Play** (the second PC's desktop): double-click `C:\ssx3test\n1i\ssx3_xpc_play.bat`. Another server is
   `ssx3_xpc_play.bat IP:PORT`.
   - It joins with `play.token` (secure: the console says `secure (this race's connect token)`). Without a
     `play.token` it says to start `host` first and stops. Against `host --plain`, run `ssx3_xpc_play.bat --plain`.
   - Refused (exit code 3: an old token, another build, the server gone) it says so; the log's `[net] client:`
     lines give the reason.
   - The game opens in a window and joins as slot 0. The race starts when both riders are ready, and the game exits
     at the race's end. Closing the window also ends it.
   - If that PC asks about ssx3_host.exe, answer **Allow**.
   - Ride as on main (a controller or the keyboard).
4. **Results.**
   - The second PC's log: `C:\ssx3test\n1i\play\client.log`. Its `[net] tick …` lines every 1,800 ticks give the
     RTT, rollbacks, hashes checked and bad, late inputs and the cap; the last `[net] client at tick` line has the
     totals.
   - Main's server and scripted rider: `$XPC_OUT/host-<date>/summary.txt`.

What to watch for: the same things as PLAYTEST.md (private notes) §2-3, with a real 65-70 ms round trip under everything:
- does the other rider move smoothly;
- does your own rider ever stall (a hold) or jump (a catch-up);
- do the hashes stay at 0 bad.

What stays on the second PC (round N3B's `cross_pc.sh clean --keep-play`), so `ssx3_xpc_play.bat` runs as it is: in
`C:\ssx3test\n1i`, `ssx3_host.exe` (fork 399b6286, -O2: secure mode), `SDL3.dll`, `ssx3_xpc_play.bat` (round N3B's:
the token, or `--plain`), `iso_path.txt` (the disc image's path, which the .bat reads) and `prompts\` (the button
prompts, copied there from the test bundle on that PC). No key or token: `host` sends `play.token` for its race and
deletes it at the end. A new exe needs step 1 first. `cross_pc.sh clean` removes all of it.

### 9.6 Left

- **A VPS server** (DESIGN §10's N1i names one) moves to N3, which builds the internet-ready server (tokens, AEAD,
  the fleet agent) and runs bots end to end on a VPS.
- A rendered client on the second PC against main's server: the user's run of §9.5 (the .bat's secure path ran
  hidden in N3B, §9.7).
- The desync at the results' first frame after a cut (§9.7 note ²), and the client that waits after the server's
  goodbye; the CONNECT's 250 ms wait after the handshake (§9.7 "The connect"): all fixed in N3C (§12).

### 9.7 Secure sessions between the two PCs (round N3B, 2026-12-05)

N3A's secure mode (§11, TOKENS.md: connect tokens, every packet sealed) over the real link of §9.1, with
`cross_pc.sh` (§9.4). The exe: the play -O2 build of fork 399b6286 (`play/build_o2/ssx3_host.exe`, sha256
`f9ace99e...`), staged to both PCs. No code change. The race and the pads are §9.3's; every run is secure (a fresh key,
race id and tokens) except P-a, the LAN-mode control on the same exe the same afternoon.

**Steps** (WSL on main; the second PC needs nothing started by hand):

    tools/online/cross_pc.sh stage                  # once per exe: both PCs
    tools/online/cross_pc.sh run S-a                # the server on the second PC
    tools/online/cross_pc.sh run S-b --server here  # the server on main, bound to its Tailscale IP
    tools/online/cross_pc.sh run S-c --cut          # the far client's link cut 3 s at race tick 3,000
    tools/online/cross_pc.sh run R-a --reject       # three refused clients first, then the race
    tools/online/cross_pc.sh run P-a --plain        # the LAN mode
    tools/online/cross_pc.sh keys                   # any key or token left on either PC

| Run | Server; fault | What happened | Connect, ms after `connecting to`: handshake done / accepted (user; bot) | RTT ms, user / bot (the server's) | Rollbacks: count, mean, max (user / bot) | Prediction max, cap (user / bot) | Late (user / bot) | Hashes: checked, bad (user / bot) | vs the server: longest differing run (user / bot); the last tick |
|---|---|---|---|---|---|---|---|---|---|
| S-a | second PC; none | clean | 137 / 315; 4 / 250 | 64.6 (84.2) / 0.4 (11.3) | 145, 6.8, 7 / 147, 2.0, 2 | 9, 11 / 3, 7 | 19 / 2 | 590, **0** / 590, **0** | 7 / 2; identical |
| S-b | **main**; none | clean; one handshake packet to the bot lost (¹) | 0 / 249; 377 / 559 | 2.0 (11.9) / 65.2 (75.5) | 147, 2.0, 2 / 146, 6.0, 7 | 3, 7 / 8, 10 | 0 / 3 | 590, **0** / 590, **0** | 2 / 7; identical |
| S-c | second PC; the user's link cut 3 s at race tick 3,000 | the user held 2,568 ms; the server's bot drove slot 0 for 208 ticks from 3,029; caught up in 373 ms (174 ticks), the handover at 3,237. **Both clients: a desync at tick 17,340**, the results' first frame (²) | 129 / 312; 0 / 242 | 67.3 (69.8) / 0.5 (13.7) | 149, 6.3, 18 / 151, 2.0, 2 | 30, 11 (19 ticks capped) / 3, 7 | 70 / 1 | 578, **1** / 578, **1** | 9 / 4; **different** at 17,340 |
| S-c2 | second PC; the same cut | held 2,580 ms; the bot drove 194 ticks from 3,028; caught up in 144 ms (160 ticks); the handover. The session saw nothing, but the per-tick files differ for 6 ticks at the results' first frame (²; fixed in N3C, §12) | 139 / 316; 10 / 254 | 65.4 (83.4) / 0.3 (11.9) | 154, 6.9, 17 / 155, 2.0, 2 | 30, 11 (20 ticks capped) / 3, 7 | 72 / 1 | 611, **0** / 611, **0** | 9 / 6 (²); identical |
| R-a | second PC; three refused clients from main first (below) | each refused; then the race, clean | 109 / 299; 0 / 229 | 65.2 (85.6) / 0.1 (12.0) | 147, 6.8, 7 / 147, 2.0, 2 | 8, 12 / 3, 7 | 13 / 3 | 590, **0** / 590, **0** | 7 / 2; identical |
| P-a | second PC; none; **plain** (the control) | clean | - / 70; - / 9 | 66.1 (84.1) / 0.4 (11.9) | 147, 6.9, 8 / 147, 2.0, 2 | 9, 11 / 3, 7 | 11 / 3 | 590, **0** / 590, **0** | 8 / 2; identical |
| H-a | **main** (`host`); none | the player's path: `ssx3_xpc_play.bat` on the second PC with the `play.token` that `host` sent, as slot 0 (³); clean | (not timed) | 66.5 (77.0) / - (11.8) | 148, 6.1, 8 / 147, 2.0, 2 | 11, 11 / 3, 7 | 1 / 0 | 590, **0** / 590, **0** | 7 / 2; identical |

Every process exited 0 (the refused clients 3), and every run ended with `keys and tokens left: here none; there
none; in the results none`.

(³) H-a ran the .bat over SSH (no desktop there), with `SSX3_HIDDEN=1`, null graphics and audio and slot 0's scripted
pad set before it; the .bat's own lines are as at a desktop: `SSX 3 online: joining <a tailnet address>:27800 as slot 0,
secure (this race's connect token).`, `The game has ended (exit code 0; ...)`. Without a `play.token` it prints how to
start `host` and stops (exit 1, no game).
(¹) S-b's server answered three REQUESTs for its two clients (`handshakes 2 (challenges 3)`): the first CHALLENGE to
the bot (or the bot's first RESPONSE) was lost, and the bot's REQUEST went again 250 ms later (377 ms in all). Its
loss out was 1.9% that run.
(²) **A desync at the results' first frame, after a cut.** S-c: both clients `DESYNC at tick 17340: server
5c65a86cee69e68b, here 55eb07ceb1f575f0`, the groups `r1.path r4.path r4.rel r5.path`. The two clients agree, and the
server differs. 17,340 is the frame where the results gate releases `kGFSM_Finishline` (ROLLBACK.md §13: finish asked
at AI tick 17,309, released at + 32). All three processes take the transition at the same AI tick: in each file the
race tick stops at 17,129 at AI tick 17,341. The session resynchronised both clients (the race reloaded) about 6 s
before the server ended. The reloaded clients then waited at the barrier after the server's goodbye until the watchdog's
control file, 6 minutes later (a second finding: a client that resynchronises at the race's end does not exit on the
goodbye). S-c2, the same cut, shows the same thing in its per-tick files: both clients differ from the server for 6
ticks (AI ticks 17,965-17,970, `r1.path r4.path r5.path`), then agree again. The session's checks every 30 ticks
missed it there; S-c's transition fell on a checked tick. Neither the uncut runs (S-a, S-b, R-a, P-a) nor N1I2's cut
run B-c (fork fdcbad88, before N3A's gate) show it. In both cut runs the server's bot drove slot 0 for about 200
ticks, and slot 0 finished 1,370-2,110 ticks before slot 1 (uncut: slot 1 first, 248 ticks before slot 0).
`tools/online/loopback_race.sh --runs 2 --user-env "SSX3_NET_SIM=cut=3000,cutat=3000"` on main replays S-c2's race
exactly (finishes at race ticks 16,561 and 17,930, the transition in frame 17,963; 611 checked, 0 bad; server latency
not applied (role.bat argument split, fixed in N3C: SESSION.md §12.7); re-run with latency: §12.1 and §12.6), so it can
be studied on one PC (keep the per-tick hash files; loopback_race.sh deletes them). The likely place to look: state
outside the hash that differs between the server, whose bot drove rider 0, and the clients, and that is read when the
results start (not confirmed).

**The connect.** The game's log lines carry no time, so `logwatch.ps1` timed them (1 ms polls, then a spin).
- The handshake (REQUEST, CHALLENGE, RESPONSE, the server's empty DATA) is two round trips: 109-139 ms for the far
  client at 65 ms, 0-10 ms for the client beside the server.
- **Accepted** 299-316 ms after `connecting to` for the far client (plain: 70 ms) and 229-254 ms for the near one
  (plain: 9 ms). The CONNECT waits for the session's connecting resend, 250 ms after the REQUEST
  (`pc/net/session.cpp`: the RESPONSE goes out from the transport and does not count as a send). A lost handshake
  packet costs another 250 ms (S-b's bot, 559 ms). Sending the CONNECT when the handshake completes would make a
  secure connect about 1 round trip longer than a plain one, instead of ~250 ms (not changed: no code change in N3B).

**Bytes sent per second of the race** (each process's closing report; `plain` is what the LAN mode sends for the same
messages, `on the wire` the sealed datagrams, without the UDP / IP / WireGuard headers):

| Run | The far client | The near client | The server (to both) |
|---|---|---|---|
| S-a | 3,897 -> 5,405 (+38.7%) | 2,598 -> 4,107 (+58.1%) | 13,804 -> 16,822 (+21.9%) |
| S-b | 3,831 -> 5,341 (+39.4%) | 2,603 -> 4,117 (+58.2%) | 13,832 -> 16,856 (+21.9%) |
| P-a (plain) | not counted in the LAN mode | not counted | 13,808 on the wire |

- The +25 bytes of a sealed datagram at about 60 datagrams a second each way per client: +1.5 kB/s per client and
  direction, +3.0 kB/s for the server's two. The far client's plain bytes are higher than the near one's (3.9 vs 2.6
  kB/s), probably because its inputs stay unacknowledged longer and are sent again.
- P-a's server sent 13,808 B/s; the secure runs' plain counters say 13,804-13,832: the counter is a fair stand-in for
  the LAN mode, and the seal costs the server +22% at 2 humans (§11: +10% at 6, where its datagrams are larger).
- The rollbacks, the prediction and the late inputs of the secure runs match P-a's (147 rollbacks, 6.9 / 8 for the far
  client); they are higher than §9.3's A-a3 (122, 6.2 / 7) on both modes, so that is the link that day (P-a's far
  client lost 3.5% out) and the newer exe, not the seal.
- **CPU:** a seal or an open took 1.8-2.3 us on main and 10-11.5 us on the second PC (the timing includes a
  `QueryPerformanceCounter` pair; its update runs 2-2.5 times slower than main's (§9.3), so the VM's clock read probably
  costs the rest; not measured apart). The second PC's server spent 0.74 s on 70,750 seals and opens in a 5-minute
  race.

**Rejections over the real link (R-a).** The server on the second PC; three clients on main, started at once before
the riders; the riders joined after them.

| Client | Its log | Refused after `connecting to` | The server's log | Exit |
|---|---|---|---|---|
| `stale`: a token that expired 60 s before it was issued | `the connect token expired 82 s ago: ask for a new one`, then `refused: the connect token expired` | 92 ms | `refused a token from <a tailnet address>:56353 (reason 1: expired)` | 3 |
| `other`: a token for main's address | `refused: the connect token is for another server` | 85 ms | `refused a token from ... (reason 2: another server)` | 3 |
| `plain`: no token | `the server is silent: giving up`, `the session failed: no answer from the server` | 120.0 s | no line per packet; `plain 463` dropped in its closing report, none answered | 3 |

Hidden processes skip the 8 s on-screen notice and log the same text; a rendered client shows it on screen (§11). The
server's closing line: `handshakes 2 (challenges 2); refused: ... expired 1, other server 1, ...; dropped: ... plain
463`. Then both riders joined and raced as in S-a (0 bad).

**Keys and tokens** (TOKENS.md §6). For each run, main's `%TEMP%\ssx3_xpc\runs\NAME` gets the test key, the race id and
the tokens from the exe's stand-ins for the backend. The second PC gets only what its processes need over the same
SSH: the key and the race id when it runs the server, and `bot.token` (with `stale.token` and `other.token` when the
refused clients run there). All of them are deleted when the run ends or is interrupted (a trap), before the results
are fetched. Never in play/ or git.

**Data hash** on the second PC: 1,216-1,267 ms (11 processes; main's in the same runs: 531-704 ms). TOKENS.md §5.

**Found and fixed in cross_pc.sh** (its remote token steps had not run before): the second PC's run folder was never
made when absent (`if exist X rmdir /s /q X & mkdir X`: in cmd an `if` takes the rest of its line), so the first copy
of a token failed. Now `(if ...) & mkdir`. And after `host` the second PC kept `play.token`: the one `del` that
removed the run's key and tokens there stopped at `runs\NAME`, a folder `host` never makes on that PC, before
`play.token`. Now one `del` per name (tested; H-a's token was deleted by hand).

### 9.8 The hub across the two PCs (round XH1, 2026-12-07)

Until this round only section 9.5's bare race ran between the PCs; every hub mode ran on one PC (HUB.md section 14,
section 16). Now the hub runs across them: main hosts the stub and its race servers, the second PC's game joins as a
second account. The user's steps: PLAYTEST.md (private notes) section 31. No firewall, network or system setting was changed on either
PC (section 9.2's `Tailscale-In` admits the traffic; main's Python already had allow rules).

**What changed in the tools:**
- **tools/online/hub_stub.py**
  - `--bind ADDR[,ADDR...]` (default 127.0.0.1): the service listens on each address (IPv4 literals; 0.0.0.0 is
    refused). The first is the race address: the race servers bind it, and race.ready and the connect tokens name
    it, so both PCs reach the same server. Host mode: `--bind TAILSCALE_IP,127.0.0.1`.
  - The device page's address (`verify_url`) is the address and port the game called (the request socket's local
    address), so the second PC's browser opens main's Tailscale address. Before, it was `127.0.0.1:S.port`, and
    S.port is also the race counter: after a race, a new sign-in in the same stub run got a wrong port.
  - The race servers no longer inherit a client's test variables (SSX3_NET_PAD, SSX3_PAD_SCRIPT, SSX3_HUB_TEST,
    SSX3_ONLINE*, ...). Found here: a stub started from a test client's environment gave its race servers the
    client's pad script, whose START paused them a second into the race; both clients then lost the server.
  - Loopback runs are unchanged: the self-test passes (with a new check of `verify_url`).
- **tools/port/play.sh**
  - `ssx3_hub.bat host [1-3,6]` and `ssx3_hub_host.bat` (a double-click): main's Tailscale address from
    `tailscale ip -4`, else online\tailscale_ip.ps1 (the adapter named Tailscale*, else any 100.64.0.0/10 address);
    the stub with `--bind TSIP,127.0.0.1`; a banner with what the second PC runs; a service that cannot bind shows
    its log and stops. The user's own game still calls 127.0.0.1:47800, so its stored sign-in (kept per service
    address, HUB.md section 16.3) stays valid.
  - `ssx3_hub_join.bat [MAIN[:PORT]]`, the second PC's launcher: main's Tailscale address (found when play.sh runs)
    as the default; checks that `/v1/status` answers (curl.exe) before it starts the game; SSX3_SAVE_DIR,
    SSX3_SETTINGS and SSX3_CRASH_DIR in its own folder (save\, logs\), never that PC's %APPDATA%; the disc from
    iso_path.txt; the Rejoin question as main's.
- **tools/online/cross_pc.sh stage-hub:** the play build's exe (the one ssx3_hub.bat names) as ssx3_host.exe,
  SDL3.dll, prompts\ and ssx3_hub_join.bat to `C:\ssx3test\hub` (XPC_HUBDIR), each only when its SHA-256 differs
  from the copy there; iso_path.txt from `C:\ssx3test\n1i`'s. (A Windows program run through WSL's interop reads the
  calling shell's stdin, so a `while read` loop over a file list lost its list to scp: it loops over an array.)

**The check (fork 5518fbe4, the play build's -O2 exe; 2026-12-07).** The launchers as play.sh writes them: main ran
a copy of `ssx3_hub.bat host` (a test port, 47870, and test folders; the user's hub and its port 47800 untouched)
and the second PC a copy of the staged `hub\` folder's `ssx3_hub_join.bat <a tailnet address>:47870`. Both clients were
hidden (null graphics and audio) and scripted through the hub's test steps; each signed in with the device flow, its
code approved on the stub's page from its own PC (the second PC's request to `http://<a tailnet address>:47870/device`;
its `verify_url` named that address). Then in one session per client:

Per race: the mode; the course; the result; hashes checked and bad (main / second PC); rollbacks: count, mean and
max depth (main / second PC).
1. Quick Match, Race, 2 humans + 4 AI; Snow Jam; finished, the standings to both; 486, **0** / 485, **0**;
   96, 2.0, 2 / 97, 8.0, 9.
2. Lobby K7M2QA (made on main, joined by its code from the second PC), Slopestyle, Jam; Style Mile; finished, a draw,
   both DNF (1); 346, **0** / 346, **0**; 68, 2.0, 2 / 69, 7.6, 9.
3. The same lobby, Slopestyle, Showoff; R&B; finished, main won 17,046 to 16,870; 362, **0** / 362, **0**;
   70, 2.0, 2 / 72, 7.1, 8.
4. The same lobby, Free Ride (Peak 1, a 300 s timer); Happiness; ended by the host's End match (the stub's ctl);
   253, **0** / 253, **0**; 52, 2.0, 2 / 52, 6.9, 8.

- RTT at the start: main 0.1-1.6 ms, the second PC 65.4-66.7 ms (the path of section 9.3). No RECONNECTING, no desync,
  no popup on either client; both came back to the hub or the lobby after each race and exited cleanly through their
  control files; the launchers then took their "N" and main's stopped the stub and its race servers.
- **Restart:** both games started again on the same save folders and the stub on its state file signed in silently
  (the second PC's stored sign-in names <a tailnet address>:47870; "the session renewed").
- **Loopback:** the stub's self-test passes; hub_check (the default profile) on the new stub: see the last line.
- (1) The scripted ride only rides forward and jumps: it lands no tricks, so a trick event scores 0 and DNF.

**Not covered:** heats (a lobby rule; the same path as a race), the rendered games and the browser at the second
PC's desktop (the user's run, PLAYTEST.md (private notes) section 31), more than two humans across the PCs.


## 10. Six humans (round N2A, 2026-12-05)

The session was already N-slot: `kNetMaxSlots` = 6, and the descriptor, the slots, the load barrier, the hashes, the
server's input bot, the reconnection and the spectators are all per slot. Round N2A made the game seat them (RACE.md
§11: `cAI::Players[6]` on the host, the inputs of slots 2-5, the AI count, and three more PS2-sized arrays). A race of
N humans is a descriptor with `humans N`, `ai 6 - N` and a human slot line for each of slots 0 .. N-1.

**The processes (Linux, this PC's loopback).** Each runs hidden: `SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null`,
`SSX3_MOVIES=0 SSX3_INTRO_MOVIES=0`, its own `SSX3_SAVE_DIR`, `SSX3_SETTINGS` and `SSX3_CTL`, `SSX3_STATE_HASH=1`.
- The server: `SSX3_SERVER=127.0.0.1:P SSX3_RACE=desc.txt SSX3_DEDICATED=1`.
- Client k (k = 0 .. N-1): `SSX3_CONNECT=127.0.0.1:P SSX3_NET_SLOT=k SSX3_NET_PAD=pads.txt SSX3_RACE_EXIT=1`.
- A spectator: `SSX3_CONNECT=127.0.0.1:P SSX3_NET_SPECTATE=1`.

On Windows, `tools/online/loopback_race.sh --humans N` does the same (PLAYTEST.md (private notes) §7). The scratch scripts of the
round: `gen.py` (descriptors h2-h6, and pads for 6 slots: forward, a jump every 300 ticks, random steering for the
first 2,400 ticks, so the start bunches and the riders collide), `grun.sh` (one process), `sess.sh` / `sess2.sh` (a
session; `sess2.sh` adds a spectator and cuts one client's link).

**Results** (fork 25af6b44 + N2A; real time; Snow Jam, seed 1):

| Session | Hashes (a client) | Rollbacks a client (mean / max depth) | Other |
|---|---|---|---|
| Linux -O0, 3 humans | 603 checked, 0 bad | 360-364 (2.0 / 2) | all 3 finish |
| Linux -O0, 4 humans | 591, 0 bad | 520-529 (2.0 / 2) | all 4 finish |
| Linux -O0, 6 humans | 579, 0 bad | 832-846 (2.0 / 3) | all 6 finish |
| Linux -O0, 3 humans, slot 1 cut 3 s at race tick 3000, a spectator | 603, 0 bad; the spectator 597, 0 bad | 365-374 (the cut client: max 29, the catch-up) | the server's bot drove slot 1 for 189 ticks, 1 handover; all finish |
| Linux -O0, 6 humans, slot 2 cut, a spectator | 610, 0 bad; the spectator 604, 0 bad | 857-895 (max 29 for the cut client) | the bot drove slot 2 for 194 ticks, 1 handover; all finish |
| Windows -O2 (loopback_race.sh), 6 humans, `lat=65` (¹) | 584, 0 bad | | every process exits 0; 6 finishes |
| Windows -O2 (loopback_race.sh), 3 humans, `lat=65` (¹) | 565, 0 bad | | every process exits 0; 3 finishes |
| Linux -O2, 6 humans | 579, 0 bad | 832-846 (2.0 / 3) | all 6 finish; 26.6-27.4 s CPU a client, the server 20.7 s |

(¹) server latency not applied (role.bat argument split, fixed in N3C: SESSION.md §12.7); re-run with latency: 6 humans
585 checked, 0 bad; 3 humans 566 checked, 0 bad; every process exits 0, all finish (§12.6).

The rollbacks grow with the humans, since each remote human's input can be mispredicted: about 140 a client per
remote human in a ~300 s race, while the depth stays at 2 ticks. Per client and race (6 humans, 280 s): 50-53 s of CPU
at -O0 and 27 s at -O2, and 228 MB at its peak. The server takes 48-53 s at -O0 and 21 s at -O2, and 72-73 MB.

**Left.** The crash-and-restart reconnection (`SSX3_NET_RESUME`) was not rerun with more than 2 humans. It is the
same slot path as the link cut above.

## 11. Secure sessions: connect tokens and sealed packets (round N3A, 2026-12-05)

The format, the handshake, the seal and the data hash: TOKENS.md. In the session:

- **Transport.** `PcNetTransportSecureServer` / `PcNetTransportSecureClient` put a transport in a secure mode. A
  server takes only token handshakes and sealed DATA; plain session packets, DATA from an address without a
  connection, a bad MAC and a replay are dropped and counted (the server's report line `secure: ...`). A secure
  client sends its handshake (REQUEST, then RESPONSE) in place of whatever the session sends until the server's first
  DATA, then seals everything. The session above it is unchanged: CONNECT / ACCEPT / INPUT / FRAME travel inside DATA.
- **Session.** The CONNECT's slot and spectator flag come from the token (a client cannot ask for another slot); a
  token that holds a slot takes it back (a rejoin from a new process or address). REJECT carries the server's build id
  and data hash; a token's DENIED and a REJECT make the client fail with `PcNetClientFailText`, shown 8 s on screen
  and in the log, exit code 3. A handshake that never became a client frees its peer after 5 s.
- **Sizes.** `kNetMaxPacket` 1,160 (was 1,200): a sealed datagram (+25 bytes) stays under 1,200 for the 1,280-byte
  path MTU of Tailscale. `kNetProtocolVersion` 3 (4 since N3C: §12.3).
- **Without a key** the server logs `*** NO KEY: plain UDP, anyone who knows this address can join (LAN / test mode;
  SSX3_NET_KEY_FILE turns tokens on) ***` and works as before; the self-test's plain races and the sync test use it.

| Run (all secure; every process exits 0) | Hashes (each client) | Notes |
|---|---|---|
| Linux -O0, 2 humans | 603, 0 bad | the first run; both finish |
| Linux -O2, 2 humans, `lat=50,jit=10,loss=2`, slot 1 cut 3 s at tick 3000, **tokens made by Python** (`token_check.py --issue`) | 614, 0 bad | the bot drove slot 1 through the cut, the handover; both finish |
| Linux -O2, 6 humans, `lat=50,jit=10,loss=2`, a spectator (its own token) from 30 s | 579, 0 bad; the spectator 573, 0 bad | 6 finishes; 942 handshakes of another session's clients (tokens sealed with another key, a port collision of the test script) refused as bad tokens, unanswered |
| Linux -O2, 2 humans, `lat=50,...`; slot 1 exits at race tick 2500 without a word, a new process rejoins with the same token (`SSX3_NET_RESUME`) | 603, 0 bad (the new process); the first 59, 0 bad up to its exit | a new handshake (new salts and keys), `rejoins slot 1`, caught up at tick 3637 in 10 s, the handover; both finish |
| Windows -O2 (loopback_race.sh), 6 humans, `lat=50,jit=10,loss=2` (²) | 584, 0 bad | 6 finishes |
| Windows -O2 (loopback_race.sh), 2 humans, `lat=100,jit=10,loss=2`, the bot's link cut 3 s at tick 3000 (²) | 590, 0 bad | the bot drove the cut slot, the handover; 2 finishes |
| Windows -O2, the scratch copy of `ssx3_online.bat` (choice 2) | your game 539, the bot 590, 0 bad | secure (`passed the token handshake` for both); 2 finishes; afterwards `%TEMP%\ssx3_online` holds no key or token |

(²) server latency not applied (role.bat argument split, fixed in N3C: SESSION.md §12.7); re-run with latency: 6 humans
585 checked, 0 bad, 6 finishes; 2 humans with the bot's cut 591 checked, 0 bad, 2 finishes (§12.6). The
`ssx3_online.bat` row is not affected: the .bat sets the server's `SSX3_NET_SIM` itself.

The results gate (ROLLBACK.md §13) released on time in every client: "0 first-run frames unconfirmed at the release
tick".

**Cost.** The seal adds 25 bytes to each datagram. In the Linux 6-human race the server sent and received 121,041 /
118,650 datagrams, 30.2 MB before sealing and 33.3 MB on the wire (+10%: its datagrams average 250 bytes); a client
sent 17,500 of 62 bytes on average, 1.09 MB plain and 1.53 MB sealed (+40%; with the 28 bytes of UDP / IPv4 headers,
+28%). CPU at -O2: a seal 0.8-1.5 us, an open 0.8-2.3 us (Windows server 0.79 / 0.76 us; Linux server 1.11 / 1.42 us;
clients 1.5 / 2.3 us, the clock reads included): under 0.3 s of the server's 25.6 s CPU in a 6-human race, about
65 ms of a client's 25 s. The handshake costs four packets and two key derivations per connection.

## 12. The results after a cut, checks on every tick, leaving an ended race, the connect (round N3C, 2026-12-05)

Base: fork 0aed306a, workspace 32c60bd. Patches: `N3C_fork.patch` (pc/net: rollback.{h,cpp}, netgame.cpp,
session.{h,cpp}, transport.{h,cpp}, protocol.h) and `N3C_ws.patch` (tools/online/loopback_race.sh and these notes).
No src/ change; offline play and the classic gate are untouched.

### 12.1 The cause of §9.7's desync at the results

**Reproduced on one PC.** `loopback_race.sh --runs 2 --keep-hashes --user-env "SSX3_NET_SIM=cut=3000,cutat=3000"`
with N3B's exe (fork 399b6286): in both sessions both clients differ from the server at AI ticks 17,965-17,970 in
`r1.path r4.path r5.path` and agree again after, as in S-c2. The session's own checks saw nothing (611 checked, 0 bad).

**The server entered the results 32 ticks before the clients.** The results gate (ROLLBACK.md §13) runs in
pc/net/rollback's frame hook, which returns at once unless the ring is on, and only a player's client turns it on
(`PcRollbackOnline`). A dedicated server and a spectator have no ring, so they took `kGFSM_Finishline` in the update
after the race asked for it (finish + 1), and the clients at finish + 32. It happened in every online race since N3A:
the server's race always ended 32 ticks first (N3B's uncut S-a: race over after race tick 17,713 on the server,
17,745 on the clients; S-c2: 18,338 and 18,370). A scratch build that logs the path group's fields and the game state
every tick (AI ticks 17,920-17,990 on all three processes; the server's gate off, as before the fix) shows it:

| Process | Game state 4 -> 5 (AI tick) | `PissedOffType` of riders 1, 4, 5 | Race over (race tick) |
|---|---|---|---|
| server (no gate: as before) | 17,933 | 3, 1, 3 -> 2, 0, 2 at 17,965 | 18,338 |
| both clients | 17,965 | 3, 1, 3 -> 2, 0, 2 at 17,971 | 18,370 |
| all three, the fix (below) | 17,965 | 3, 1, 3 -> 2, 0, 2 at 17,971 | 18,370 |

`PissedOffType` (in the `path` group) is the only field of the 27 logged per rider that differs, and only for those 6
ticks. The likely path (from the code, not traced): `cGFFinishlineState::update`'s first state waits while any human
is faster than 277.78, then builds the end-of-event NIS and, in race mode 0, calls
`cBEAggressionInterface_regressAggression`, which the riders' `PissedOffType` shows a few ticks later. The early
server's wait ended when the last finisher (slot 1, 2 ticks before the finish) slowed down, inside the 32-tick gap;
the clients, entering later, found everyone slow and moved on at once: 6 ticks apart. In the uncut runs the last
finisher was still too fast at finish + 32, so all three ended the wait on the same tick and nothing differed. After a
cut the server's bot drives slot 0 faster than the scripted pad (§9.7: it finishes 1,370-2,110 ticks early), which
leaves slot 1 last: its slowing falls inside the gap.

**Before N3A** (fork fdcbad88, the same cut, LAN mode): the clients released when the finish was confirmed (their
first run at AI tick 17,936, re-simulations at 17,934-17,935) and the server at 17,933 or so: the race over at 18,338
on the server and 18,339 on the clients, and the per-tick files identical over the finish's 408 common ticks. The
mismatch was there; N3A's fixed + 32 on the clients only made it 32 ticks wide.

### 12.2 The fix: the gate without a ring

`PcRollbackGateOnly()` (pc/net/rollback.h; ROLLBACK.md §13.1), called by the server once its session opens and by a
spectator in place of `PcRollbackOnline`: the same gate, every simulated tick confirmed, the release in the update
entered at finish + 32. The server's log: `[rollback] results gate (no ring): released at AI tick 17964 (race tick
17752; finish asked at AI tick 17932, 32 frames held)` and `game state 4 -> 5 (no ring; AI tick 17965, ...)`, the
clients' `game state 4 -> 5 in frame 17963 (AI tick 17965, ...)`; every process's race is over after race tick 18,370.

### 12.3 The checks cover every tick

S-c2's checks missed its 6 ticks because a check compared one tick in 30 (`kNetHashEvery`): the differing ticks were
session ticks 17,964-17,969 and the next check was 17,970. S-c's fell on one (17,340).

Now every simulated tick from race tick 1 is hashed (pc/net/netgame.cpp `TickHash`, re-simulated ticks included) and
each of its 58 group hashes is folded into a chain for that group (32-bit FNV-1a; an empty rider slot's groups stay 0).
A chain starts at the tick after a check (tick % 30 == 1); at the check the chains are the groups that go to the
session, and their 64-bit fold is the tick's hash. So a check covers the 30 ticks since the one before, and a
difference names its group as before (the server's answer, `the server's answer: tick 17970 differs in groups ...`).
The chains are kept by tick in a ring of 128 (deeper than any rollback, 60 + 30), so a re-simulated tick folds into
the chain of the tick before it, re-simulated or not; a client whose chain misses a tick sends nothing for that check
and counts it missing (none did). The messages are unchanged; the hash means something else, so
`kNetProtocolVersion` is 4 (an exe of another version is refused at connect; the build id refuses other builds too).
The scratch build with the server's gate off (the bug) and the chains: both clients `DESYNC at tick 17970` with the
groups `r1.path r4.path r5.path`, where S-c2 had seen nothing.

**Cost** (`[net] the checks' chains: ...` at exit, the mean per tick; -O2; Windows: §12.6's 10 sessions, 13
servers and 38 clients; Linux: LX1):

| Process, tick | Windows: a tick (the state hash + the folds) | Linux: a tick (the state hash + the folds) | Before N3C (one hash in 30 ticks) |
|---|---|---|---|
| server, every tick | 6.48-7.20 us (6.17-6.91 + 0.26-0.38) | 9.17 us (8.72 + 0.45) | 0.21-0.23 / 0.29 us |
| client, first run | 6.59-7.71 us (6.27-7.33 + 0.29-0.44) | 8.46-8.51 us (7.97-8.02 + 0.49) | 0.21-0.24 / 0.27 us |
| client, re-simulated | 5.45-6.52 us (5.26-6.26 + 0.16-0.32) | 6.96-6.99 us (6.69-6.71 + 0.27-0.28) | 0.18-0.21 / 0.23 us |

So about 7 us a tick more on Windows and 8-9 us on Linux, against the 50 us the round allowed: 0.05 % of a 16.7 ms
frame, and a depth-6 rollback (§12.6's mean) adds 6 re-simulated hashes, about 40 us. A process's slowest single tick
took 0.04-0.93 ms (an outlier: the mean of its 18,000 ticks stays at 7-9 us). The full 58 groups go into the
chains every tick; neither fallback (the cheap groups only, or confirmed ticks only) is needed.

### 12.4 A client that is not racing when the server ends

In S-c the clients resynchronised 6 s before the server ended, reloaded the race, then waited at the barrier after
the server's goodbye until the watchdog stopped them. A client's frame hook now leaves when the session has ended
(the server's goodbye, `kNetEnded`) and the client is not racing (a resynchronisation's reload, a rejoin still
loading): `[net] client: the server has ended the race (we were resynchronising): leaving`, the text on screen for
8 s as a refusal's (hidden processes: at once), then exit 0. A client that is racing when the goodbye comes runs on
to its race's end as before.

Tested on Linux -O2 (`lat=65`, client 0's link cut as LX1, so the race ends at race tick 18,039): client 1 with
`SSX3_NET_DESYNC=18000` saw `DESYNC at tick 18000`, began reloading, got the server's goodbye 39 ticks later and logged
`the server has ended the race (we were resynchronising): leaving`; it exited 0 with the server and client 0 (all
three 292-293 s). A resynchronisation earlier in the race (from race tick 17,690, LX4) reloads, fast-forwards 18,203
frames in 18.4 s and races on to the end, exit 0, as before.

### 12.5 The secure connect

A secure client's first sealed CONNECT now goes in the poll that completes the token handshake (the server's first
DATA), not at the session's next 250 ms resend (`PcNetSecureClientDone`, pc/net/transport.h). The accepted line now
says how long it took: `accepted as slot 0 of 2 ..., 196.3 ms after the first send`.

With the server's `lat=65` (§12.7) every client of §12.6's Windows sessions was accepted 204.9-215.6 ms after its
first send: three round trips (REQUEST / CHALLENGE, RESPONSE / DATA, CONNECT / ACCEPT, 195 ms) and up to a frame on
each side. Before, the CONNECT left at the 250 ms resend and the ACCEPT came a round trip later: §9.7's 299-316 ms
on the real link (65-68 ms). About 100 ms less on a 65 ms link; the plain (keyless) connect is unchanged.

### 12.6 Gates

Windows -O2 (`ssx3_host.exe`, hidden, `tools/online/loopback_race.sh --keep-hashes`, secure, the server's
`lat=65` applied; "cut" is `cut=3000,cutat=3000` on the client of that slot):

| Sessions | Hashes a client | Ends (race tick) | Finish window (each client vs the server, AI state 6 on) | Rollbacks a client (mean / max depth) |
|---|---|---|---|---|
| 2 humans, slot 0 cut, ×4 | 612 checked, 0 bad | together at 18,370 | identical (8 of 8) | 122-124 (6.0-6.1 / 6-18) |
| 2 humans, slot 1 cut, ×4 | 591 checked, 0 bad | together at 17,745 | identical (8 of 8) | 117-119 (6.0-6.1 / 6-25) |
| 6 humans, slot 0 cut | 563 checked, 0 bad | together at 16,902 | identical (6 of 6) | 553-564 (6.0 / 6-27) |
| 6 humans, slot 1 cut | 568 checked, 0 bad | together at 17,056 | identical (6 of 6) | 559-581 (6.0 / 6-27) |
| 2 humans, uncut, ×2 | 591 checked, 0 bad | together at 17,745 | identical (4 of 4) | 116 (6.0 / 6) |
| 6 humans, uncut | 585 checked, 0 bad | together at 17,569 | identical (6 of 6) | 576 (6.0 / 6-7) |

Every process exited 0 and every human finished. So: the cut scenario 10 times (2 and 6 humans, slot 0 and slot 1),
0 bad hashes, every client's race ending with the server's and its finish window identical; uncut, as before but
now ending together (the server 32 ticks early before). The mean depth is 6 with the latency applied (3.9 ticks of
round trip plus the lead); without it (the first, discarded batch of 2 slot 0 cut sessions) it was 2.0-2.2, as every
earlier loopback row.

Linux -O2 (`ssx3_host`, hidden, null back ends, secure; the scratch scripts of §10):

| Session | Hashes a client | Result |
|---|---|---|
| LX1: 2 humans, `lat=65`, slot 0 cut | 601 checked, 0 bad | the results' first state at AI tick 17,634 on all three; race over at 18,039 on all three |
| LX2: 2 humans, client 1 exits at race tick 2,500 and a new process rejoins with its token | 604 checked, 0 bad (client 0 and the rejoined client 1) | accepted at server tick 3,045, caught up at 3,650 in 10.1 s; all end at 18,140 |
| LX4: 2 humans, `lat=65`, client 1 desyncs from race tick 17,690 | client 0: 641 checked, 0 bad | client 1's resynchronisation: §12.4; every process exits 0; both clients were absent a moment at race tick 11,173 (this PC was building; the bot drove until the handover), so the race ended at 19,245 |
| LX5: as LX1, client 1 desyncs from race tick 18,000 | client 0: 601 checked, 0 bad | client 1 leaves on the goodbye: §12.4 |
| LX3: 6 humans, `lat=50,jit=10,loss=2`, a spectator from 30 s | 580 checked, 0 bad; the spectator (joined at server tick 1,104) 575, 0 bad | the server and the spectator gate without a ring: both release at AI tick 17,024 (finish 16,992 + 32) and enter the results at 17,025 as the clients; all end at 17,430; every process exits 0 |

Other checks: the Linux and Windows `net_selftest.sh` PASSED (0 failed checks); the sync test (Linux -O2, `K=8`,
`WRONG=2`) `0 failures over 11330 rollbacks`, 0 `BXrandom diverged`, the gate released in the first run; trap_check 0
(Linux -O0, -O2, Windows -O2), cc_check 0 fatal, override_check 0, odr_check 0 new, the determinism audit OK on both
OSes, classic_check identical at -O0 and -O2. No src/ change: the PS2 build is untouched. The sessions ran on fork
0aed306a; the patch applies unchanged on f2ab0c75 (rounds T5A, T5B, FE2, V2: no pc/net change), and its builds there
pass the same checks (trap_check, odr_check, override_check, cc_check, the determinism audit, classic_check at -O0 and
-O2, the Linux self-test, and the sync test: `0 failures over 11330 rollbacks`, 0 diverged) and a Windows -O2 session of
its exe (2 humans, slot 0 cut, `lat=65`: 612 checked, 0 bad; ends together at 18,370; the finish window identical). On
92fb7ee6 (round R4, a hook declaration only): the Linux -O2 build, trap_check 0 and the sync test (0 failures, 0
diverged).

Re-runs of the earlier loopback rows with the latency applied (the coordinator's request; footnoted where they are):

| Earlier row | Re-run (Windows -O2, this round's exe, the server's latency applied) | Result |
|---|---|---|
| N1J's audio-crash regression (ROLLBACK.md §6.1: 8 `loopback_race.sh` sessions, `lat=65`) | 16 sessions, 2 at a time (7 batches of `--runs 2`, §12.6's 2 uncut sessions, and R8, one more) | 0 crashes; every process exits 0; 591 checked, 0 bad on every client; every race ends together at 17,745; the bot's sound seam on, 116-117 rollbacks a client (mean depth 6.0, max 6-13) |
| N2A's `--humans 6` (RACE.md §11, §10 here) | §12.6's 6 humans uncut | 585 checked, 0 bad; 6 finishes; every process exits 0 |
| N2A's `--humans 3` (the same rows) | one session | 566 checked, 0 bad; 3 finishes; every process exits 0; ends together at 17,000 |
| N3A's 6 humans, `lat=50,jit=10,loss=2` (§11) | one session | 585 checked, 0 bad; 6 finishes; every process exits 0; ends together at 17,569; accepted 180-442 ms after the first send (the 2 % loss costs a resend) |
| N3A's 2 humans, `lat=100,jit=10,loss=2`, the bot's link cut (§11) | one session | 591 checked, 0 bad; slot 1 absent at tick 3,029 and back (the bot drove it until the handover); 2 finishes; every process exits 0; ends together at 17,745; accepted 347-484 ms after the first send (three 100 ms round trips and the loss) |
| N3A's `ssx3_online.bat` copy (§11) | not affected: the .bat sets the server's `SSX3_NET_SIM` itself, and its server logs the conditioner | - |

The R4 batch's first session never started its two clients (no client log or exit code; the server waited for them
until the watchdog): a launch through WSL's `cmd.exe` that did not happen, not a game fault. R8 replaced it.

### 12.7 loopback_race.sh

- **The server's conditioner was never on.** role.bat took the server's `SSX3_NET_SIM` as its 4th argument and cmd
  splits `lat=65` at the `=`: every loopback server logged `SSX3_NET_SIM: malformed ...; off`, so no earlier loopback
  run (N1J's lat=65 regression, N2A's and N3A's loopback rows, N3B's L-c) had the latency it names; the clients' cuts
  (through their env files) did apply. The SIM now goes through the server's env file (`conditioner: +65 ms round
  trip` in its log).
- `--keep-hashes`: each process's per-tick hashes (`run<i>/ROLE.hashes.txt`), and the summary compares each client
  with the server from the race's end (AI state 6) on: `finish window user identical bot identical`.
- The summary's `ends together at T` (the race tick each process left the results' first state; `apart` fails).
- `--server-env` and `--role-env ROLE` (one client: `--role-env bot "SSX3_NET_SIM=cut=3000,cutat=3000"` cuts slot 1
  only, also in a 6-human race).
- The stage folder in `%TEMP%` is per exe and port: two invocations of one exe on other ports no longer share (and
  delete) each other's run folders.

## 13. The session ends at the race's end; the results; memory in the gates (round N3D, 2026-12-05)

**What stays in lockstep.** Nothing after the race is over. Every process simulates the race to the flow's step from
the finish line to PostEvent (AI state 6, the race over; the results gate, ROLLBACK.md §13, holds the step to the same
tick everywhere), and the checks' chains cover every tick to there. What follows is the game's presentation of that
end state: the results overlays over a replay of the machine's own, driven by this machine's pad alone. No input or
state of another machine enters it, so it cannot desync anyone, and nothing in it needs a hash.

**The client (pc/net/netgame.cpp `ClientDone`).** When `PcRaceFinished` turns true on a started client, the session
ends there, as a race-exit client's exit did: the checks' and the session's statistics, the goodbye to the server
(`Finish`), `g.mode = kOff`, and rollback off (`PcRollbackOff`, ROLLBACK.md §14). The log says "[net] client: the
race is over: the session ends (the results and the menus are this machine's)". The game then shows the results and
goes back to the (debug) menus (RACE.md §12). A server or bot with `SSX3_DEDICATED` / `SSX3_RACE_EXIT` exits there
as before. The launcher (tools/port/play.sh): the player's client no longer sets `SSX3_RACE_EXIT` or the N1 stop-gap
`SSX3_NET_RING=18` / `SSX3_NET_CAP=15`; the server and the scripted rider stop at the race's end, and closing the
window stops anything left (the ctl files).

**Memory (pc/net/procmem.c).** Every online process logs its memory when its session ends and at exit: "[net] memory
at exit: peak working set X MB, peak private Y MB (now Z MB), address space in use A MB, its top T" (Windows:
`K32GetProcessMemoryInfo`, a `VirtualQuery` walk), or VmHWM / VmPeak / VmSize (Linux).

**loopback_race.sh.** `--rendered ROLE` runs that client with the D3D11 back end (hidden) instead of the null one;
`--results [S]` keeps the clients past the race's end (results for S seconds, default 30) and stops each 10 s after
its "back to the menus". The summary adds "standings agree" (each client's standings line equals the server's; else a
failure), each process's peak working set / private bytes, and with `--results` each client's overlays and way back
("the time-out", "the player's choice"; "NOT BACK" fails). The finish window compares a client's hashes only to the
first step back in AI tick after AI state 6: a client in the results goes on hashing its replay, whose AI ticks start
again.

**Gates (Windows -O2, large-address-aware, loopback, 2 humans + 4 AI on Snow Jam, secure; the user client rendered,
hidden D3D11; `--results`; play.sh's picks).** Peak working set / peak private bytes at exit, MB.

| Pick | Network | Hashes (user, bot) | Finish window | Standings | Results, then | Server | User (rendered) | Bot |
|---|---|---|---|---|---|---|---|---|
| 1 | none; the user presses Cross every 2 s from pad frame 17,000 | 587, 591; 0 bad | bot identical; user identical to its end | agree | user: the player's choice; bot: time-out | 47 / 89 | 284 / 382 | 196 / 252 |
| 2 | lat 50, jitter 10, loss 2 % | 591, 591; 0 bad | identical | agree | time-out, both | 47 / 91 | 283 / 382 | 196 / 252 |
| 3 | lat 100, jitter 10, loss 2 %; user under `SSX3_ADDR_SOAK=3072` | 591, 591; 0 bad | identical | agree | time-out, both | 47 / 91 | 284 / 425 | 196 / 252 |
| 4 | lat 150, jitter 10, loss 2 % | 591, 591; 0 bad | identical | agree | time-out, both | 47 / 91 | 289 / 385 | 196 / 252 |
| 5 | lat 100, jitter 10, loss 2 %; the user's link cut for 3 s at race tick 3,000 | 591, 591; 0 bad | identical | agree | time-out, both | 47 / 91 | 282 / 387 | 198 / 252 |

- Pick 1: the user's presses took it through the finish line early (race over after race tick 17,622, the others
  17,745); its 317 finish-window ticks equal the server's, its session ended there, and the bot and the server went on
  unaffected. Pressing through the finish line is local (as before N3D); the summary's "ends apart" is that.
- Pick 3: 2,372 MB reserved below 0xC0000000; the user's first point at 0xDB1E5020, 3,551 MB of address space in use.
- Full copies for comparison (pick 1's network, the user with `SSX3_ROLLBACK_LEAN_POINTS=0`): user 322 / 979 MB
  (34 full copies, 737.6 MB), 0 bad: the large-address-aware exe alone also fits them. Lean: the ring 142.8 MB at most.

Other gates: the sync test (Linux -O2, K = 8, `SSX3_SYNCTEST_WRONG=2`, retail Snow Jam): 0 failures over 11,330
rollbacks, no "BXrandom diverged", the ring 79.6 MB (full: 388.3 MB). classic_check identical at -O0 and -O2; the
classic route on Windows -O2 under `SSX3_ADDR_SOAK=3072` identical. Split screen's pan unchanged (RACE.md §12).
net_selftest Linux and Windows PASSED; trap_check 0 (both), cc_check 0 fatal, override_check 0 findings (48 hooks),
odr_check 0 new, the determinism audit OK (Linux, win32); elf_check: retail checksum, hybrid byte-identical.

## 14. The online pause, the resync's presentation, network telemetry (round N3E, 2026-12-05)

The user's test after N3D (PLAYTEST.md (private notes) §11): pausing online paused the race, a pause "caused a desync", sometimes the
whole race restarted and replayed at 10x+ speed, a drop was not obvious, and the overlay had no network rows.

### 14.1 Diagnosis

- **The play-test log** (play/online/client.prev.log, build 738e30a8, 100 ms): two separate things looked alike.
  - A desync at race tick 30 (group r2.ground: AI rider 2's ground state), with no pause before it. The client
    resynchronises the only way it can (§8.3): it reloads the race and fast-forwards from tick 0 (609 frames in
    8.8 s, one picture in 16 drawn: `kFastDrawEvery`). That was the reported restart and replay of the whole race. The cause of
    the r2.ground desync is a determinism bug of its own (N1E saw an AI ground desync on a second load); it does not
    reproduce in loopback (0 bad hashes in every N3E run). Open: a hunt of its own, with the user's settings (100 ms,
    the intro skipped). Found and fixed by N3F (§15.1): the client's own press cut its pre-race short.
  - The pauses (three, after the user's own finish): the game's pause stops the simulation (cPauseState_Flags
    0xFFFFFFDF), so the client sends no INPUT; after 500 ms of silence the server's bot takes the slot (§8.3); on
    Return the client is behind the server by the pause's length and catches up at rate 32 (CatchUp), drawn one in 16:
    a visible fast-forward of the race since the pause, then the handover.
- **Reproduced** with the fault `SSX3_NET_PAUSE=T:MS[,T:MS]` (pc/net/netgame.cpp: Start at race tick T through
  `PlatInputTestPress`, Cross = Return MS ms later), the retail build (fork 39cfcdc2), 5 s at tick 1500 and 30 s at
  tick 5000, Snow Jam, 2 humans:

  | link | bot from | caught up | 30 s pause: ticks re-run | hashes | out of the ring |
  |---|---|---|---|---|---|
  | lat 0 | 1530 / 5030 | 1846 / 7031 | 2029 in 3.4 s after Return | 0 bad | 0 |
  | lat 80, jit 10, loss 2 | 1529 / 5029 | 1837 / 7016 | 2014 in 3.1 s | 0 bad | 0 |
  | lat 150, jit 10, loss 2 | 1529 / 5030 | 1833 / 7015 | 2013 in 3.1 s | 0 bad | 0 |

  No desync and no reload: the theory that a long pause fills the rollback ring (a late correction from before it
  then lies outside the ring) is refuted (no rollback request fell outside the ring in any run). The pause's cost is
  the bot's takeover and the visible catch-up (about 11x real time).
- **The 2003 network game** (cOVStateManager_triggerPauseMenu with bIsNetworkGame) opened kOVSTATE_PAUSE_ONLINE
  (gOnlinePauseMenu {1, 3, 13}: Return, Options, Quit) and sent cGameComm_sendPauseCmd(1) to the other machine
  (mPauseTimeout 3600 ticks, mOverlayTimeout 1800): a shared pause with its pause state's offline flags. A dedicated
  server cannot stop a 6-human race for one player, so the PC's online pause stops nothing.

### 14.2 The online pause (pc/net/pause.cpp; hooks pause_open, pause_live, pause_menu, pause_quit)

- **The race runs on.** `pause_open` (cGame::update, the menu just pushed: pause state 2): the pause state keeps the
  flags of the state under it (the race's, 0), the pause sound plays, the sound is not paused, and the frame
  simulates (the site returns 1, as a frame without the menu). `pause_live` (cGame::update with the menu open): the
  frame simulates under the menu; in cOVTemplate_PauseMenu::onCreateScreen it skips the menu's `PauseAudio`, so
  music and sounds play on (the WAV of the lat-0 gate: no silent 5 s window over the 30 s pause).
- **The rider rides on with neutral input** (`PcNetPauseNeutral`, netgame.cpp ClientFrame): while the menu has the
  pad, and after it closes until the button that closed it is released (at most 60 ticks: the Cross of Return does
  not become a jump). The decision is taken on the first run and kept in the input timeline, so re-simulations agree.
- **The rows** (`pause_menu`, after FR1's `track_pause_menu`): the 2003 network game's Return, Options, Quit (no
  Restart: it would run a race no other machine runs). **Quit** (`pause_quit`): the session ends at once as a drop
  (`PcNetClientQuit`: the goodbye, the server's bot takes the slot) and the game goes back to the menus
  (`PcRaceLeave`, pc/net/race.cpp), with no Quit dialog.
- **Drawn over the live race** (`PcNetUiFade`, host/gfx/uigroups.cpp + gfxdraw.cpp `GfxUiFadeBegin` / `End`): the
  PDA template's full-screen MComm backdrop at 0.45, the menu's own screens at 0.9, the HUD as it is: a state's draws
  get their vertex alpha scaled, an opaque one blended (Cs - Cd) * As + Cd. Presentation only.
- **Offline nothing changes**: every hook answers from `PcNetClientRacing()` (a started client, not resynchronising),
  so the single events (FR1's free ride with Restart), split screen and the classic gate pause as on the PS2.

### 14.3 The resync's presentation (pc/net/netgame.cpp `Reconnect`, pc/net/notice.cpp)

- **When.** The notice is up while the session recovers: a desync's reload (from the moment the desync is seen),
  a catch-up while the server's bot has our rider (after a drop, a rejoin, or a reload's fast-forward), or a hold
  with the link lost (the hold notice's second stage). It stays through the reload's loading and clears at the
  handover (the player has the rider again), or for a watcher once caught up; "RECONNECTED" then pops out once
  (1.5 s, the element's 0.4 -> 1 scale, fading out).
- **What is seen.** The first 30 frames of the recovery are drawn as they are with the notice over them: the HUD's
  big text (the mission texts' pop-out, HUD element 0x3A, its font and place) in red, "RECONNECTING..." with a slow
  pulse, over a black quad at 0.55 alpha. Then every game picture is dropped (cNullGraphicsMan's discard, the same as
  a rollback's re-simulated frames): the window keeps the last picture, the notice on it, until the recovery ends. No
  fast-forward is drawn; the catch-up's one-picture-in-16 is off while the notice is up, and a rollback's
  re-simulation keeps the freeze (rollback.cpp restores the discard it found).
- **A desync** waits for those 30 pictures before the reload (PcRaceSkipFrame meanwhile), so the notice is on the
  last picture of the race; the reload's loading screens and the fast-forward from tick 0 are not drawn.
- **The text** is the game's text system's (cUILocaleInterface::getStringByHash): kT_PCNetReconnecting and
  kT_PCNetReconnected in the PC's table (pc/text.cpp), with the English text as the fallback when `pc_text` is off.
- Logged: `[net] client: RECONNECTING... (why) at race tick T` and `RECONNECTED at race tick T after N ms (why; F
  frames not shown)`.

### 14.4 Network telemetry (plat/perf `PlatPerfSetNet`, host/gfx/perfoverlay.cpp; OPTIONS.md)

A started client publishes a network view every 0.5 s (`PublishNet`); the session's end clears it, so the rows exist
only in an online race. The overlay draws them as a second row under the first (round N3G: on the same line after
the performance boxes, a second line only when the window is too narrow, §16.4):

| Row | Value |
|---|---|
| PING | the mean round trip of the last 16 clock samples (the server's hold taken out) |
| JITTER | the mean change between successive samples |
| LOSS IN/OUT | datagrams lost over the last 5 s: in, the server's sequence numbers that never came; out, ours never acknowledged |
| INPUT LEAD | how early our inputs reach the server (FRAME's mean earliness) |
| ROLLBACK | re-simulated ticks a second, and the deepest rollback in the window (ticks) |
| SERVER TICK | the server's tick now (estimated) and how far ahead of it this client runs |
| NET | PLAYER, CATCH-UP, WATCH or HOLD (all but PLAYER in the warning colour) |

Each row is an item of `perf_overlay_items` (ping, jitter, loss, lead, rollback, servertick, netstate) and a row of
Graphics Options' Interface tab; the default turns them on. Offline the overlay is as before.

### 14.5 The reload's cost, and a design for N4

A desync's resync reloads the race and re-runs it from tick 0 at the catch-up rate (§8.3), so its cost grows with
the race's age (loopback lat 25, GX):

  | desync at | reload + re-run | RECONNECTING... up | frames not shown |
  |---|---|---|---|
  | tick 6000 (1.7 min) | 7306 ticks from 0 | 21.8 s | 7751 |
  | tick 10800 (3.0 min; the client's second: it watches, §14.6) | to tick 12497 | 31.8 s | 12939 |

  About 330-390 ticks a second re-run (5.5-6.5x real time) after the load; a desync at 5 min (18000 ticks) would be
  about 50 s.
That is minutes of "RECONNECTING..." late in a race, and every tick re-run is CPU the machine needs for the race it
rejoins. Not small enough for this round; for N4:
- **State transfer from the server.** The server keeps the whole-state rollback ring too (ROLLBACK.md); on a desync it
  sends the client its newest confirmed point (the rollback set, about 22 MB raw, mostly unchanged pages: send the
  pages that differ from the client's own point at that tick, by the same page hashes the checks use, compressed),
  and the client restores it and re-simulates only the ticks after it (a rollback, not a reload). Cost: one transfer
  of the differing pages (a desync touches few) and at most the ring's depth in ticks.
- **Or a local snapshot chain.** The client keeps a confirmed snapshot every N seconds (the ring's lean points
  already copy the set); a desync whose first bad tick is after the newest snapshot restores it and re-runs from
  there. Cheaper to build, but a snapshot taken after the desync's real cause carries it: the server's state is the
  only one known good, so the transfer is the fix and the snapshots only an optimisation.
- Either way the notice stays as it is now: up for the recovery, the picture held, no fast-forward drawn.

### 14.6 Gates (fork 36c2cf94 + N3E, Windows -O2 loopback, Snow Jam, 2 humans)

- **The live pause** (`SSX3_NET_PAUSE`: 5 s at tick 1500, 30 s at 5000): lat 0, lat 80 / 150 with jit 10 and loss 2:
  every menu opened over the running race (flags 0), Return 300 / 1800 ticks later (the race ran on), no bot, no
  catch-up, no desync, 0 bad hashes (588 / 588 / 587 checked), standings agree, ends together. A third pause at tick
  16200 for 60 s (lat 150) was open across the finish: the race ended with it open, together, 0 bad. In the lat-0
  run one 0.79 s host stall (the WAV and frame dumps; "longest gap between event pumps") went past the server's
  500 ms: the bot took the slot, RECONNECTING... showed for 302 ms, 61 ticks were re-run: a hitch, not the pause.
- **Music and sounds** (lat 0, `SSX3_AUDIO=wav`): no silent 5 s window over the run, the 30 s pause included.
- **Frames** (review/n3e/): the menu before the fade (opaque PDA backdrop), the menu over the live race (lat
  80, the rider riding under it), the race with the network row, and the desync's RECONNECTING... on the held,
  dimmed picture (net CATCH-UP).
- **A cut and forced desyncs** (GX: the client's conditioner lat 25, jit 5, loss 1, `cut=3000,cutat=2400`;
  `SSX3_NET_DESYNC=6000,10800`): the cut showed RECONNECTING... (the link is lost) for 2655 ms, 267 frames not
  shown, then 173 ticks caught up in 368 ms and RECONNECTED at the handover; each desync showed it from the desync
  through the reload to the handover (table in §14.5), nothing of the reload or the fast-forward drawn (the frame
  dumps have no frame between the notice and the handover). The second desync makes the client a watcher (the
  server's rule: 2 desyncs, `CtrlFromOf`): the notice holds through the watcher's catch-up too. 2 bad hashes (the
  two forced), the bot's 0; standings agree. (The first run, GC, had the cut in the server's conditioner, which cut
  nothing, and showed RECONNECTED too early for the watcher, during the second reload's loading: fixed, the notice
  now clears only once the race runs, and a watcher's catch-up keeps it.)
- classic_check identical at -O0 and -O2 (Linux); the sync test (Linux -O2, K = 8, `SSX3_SYNCTEST_WRONG=2`):
  0 failures over 11,330 rollbacks; net_selftest PASSED (Linux, Windows);
  elf_check: retail checksum, hybrid byte-identical; trap_check 0 (both), cc_check 0 fatal, override_check 0
  findings (60 hooks), odr_check 0 outside the baseline, the determinism audit OK (Linux, win32).
- Not run: a split-screen pause (a descriptor race is one view; split screen needs the front end's Multi Play). Its
  path is the PS2's: every hook answers from `PcNetClientRacing()`, 0 without a session.

## 15. The tick-30 desync's cause; every rider at its maximum attributes (round N3F, 2026-12-05)

### 15.1 The cause: a machine's own pad reached its pre-race

- **The user's test** (PLAYTEST.md (private notes) §11, P2's first half): three native Windows processes on one PC (the server with
  null graphics and a 100 ms, 2 % loss conditioner; the bot; the user's client rendered, uncapped, with the user's
  settings and save). Every process logged "intro skipped" at race tick 0; the server logged slot 0's DESYNC 1 at tick
  30, the first hashed tick after tick 0, with only `r2.ground` differing; the reload and its fast-forward followed,
  then no desync to the end. The user had skipped the race intro.
- **Ruled out first.** The user's settings.ini on a loopback client (0 bad); the C runtime's math (DETERMINISM.md §2:
  the game's own runtime, and the audit's 0 findings in both binaries); a second load (RACE.md §1 (d), (d')); Windows
  against Linux (§15.4: the user's save and settings on Windows against a fresh default Linux run, identical).
- **The cause.** The pre-race (419 ticks of AI states 2-3 on Snow Jam, the event's opening) runs during each
  machine's load, before the load barrier, so before the networked ticks, and this machine's pad reached it. A press
  there (Cross, the PS2's skip of the opening: the play-test report of a skipped intro) cut the pre-race short on that machine
  alone: 5 to 10 ticks against the server's and the bot's 419 in the reproduction. The riders are dropped onto the
  course at the load and settle over those ticks; with fewer of them the client's riders reached the barrier with
  other ground contacts (`LastGroundNormal` and the rest of the ground group carry into the countdown, COVERAGE.md §5),
  the positions still equal to the hash's precision at tick 0, and the ground group differed by tick 30.
- **Why loopback missed it.** The harness's clients ride from `SSX3_NET_PAD`; no test pressed a button during the load.
- **Reproduced** (fork 2f57eb74): the user client's own pad pressing Cross on every second pad frame from boot
  (`SSX3_PAD_SCRIPT_FILE`, `SSX3_NET_PAD` cleared), lat 100, jitter 10, loss 2 %: DESYNC at tick 30, r0-r5.ground.
  With the client's ride kept on `SSX3_NET_PAD` and the same presses its pre-race still ended after 10 ticks (the
  press reaches the game's own pad reads, not the slots' samples); that run hashed equal by chance.

### 15.2 The fix (pc/net/race.cpp, host/plat/input.c)

- `PlatInputSetNeutral(on)` (host/plat/input.h): while on, every port's sample is neutral (buttons released, sticks
  centred; the ports stay connected, the pad script's frames still count, the keyboard's text pad gets nothing).
- race.cpp's `SetPadHold`: on at the descriptor's `race_fe` (with `intro 1`, every online race) through the load, the
  pre-race and the barrier; off at the first frame of the countdown (game flow `kGFSM_Gate` or later), and at the
  race's end (`UnpinProfiles`, `LeaveToMenus`). Logs "[race] pads held neutral (the load and the pre-race)" and
  "[race] pads live".
- `PcRaceTickInput`: until the countdown every human slot's sample is neutral too, so the frames between the release
  and the gate record no press as tick 0's.
- "[race] countdown: after N ticks of the pre-race": the same N on every machine (419 on Snow Jam); the harness's
  summary checks it (§15.5).
- `intro 0` races (tests) keep the PS2's pre-race, presses included. Offline nothing calls it: classic identical.

### 15.3 Every rider at its maximum attributes (HUB.md §13)

- **What the race reads.** cBEStatInterface's attribute getters (be/beintstat) return level / the character's
  maximum level. The level is the working table's byte / 5: `cBEStatInterface_currentStat[3 profiles][10
  characters]` (tBEStatDB: speed, accel, trick, edging, spin, toughness, stability; profile 2 the computers'), which
  `discard` fills from the profiles and `submit` writes back. The maximum is `cBELibrary_statDefault[c]`'s `cMax*`.
  A positive `cRider::mStatsIndex` forces a level instead (the 2003 ranked network game's 8, a custom rule's 1). The
  load's `cComputer::setAttributeLevels` sets the computers' rows to the peak's level (1, 4 or 7). Gear adds no
  attribute: a bolt's equip points are its polygon budget (`cBEBoltInterface::getUsedEquipPoints`).
- **The rule.** The descriptor's `stats_max` (default 1, `PcRaceDescribe`'s too; 0: the profiles' own, for the
  online career). At `race_fe`, with the profiles pinned, `LoadStats` sets every profile's every character's row to
  its maximum (11 of 11 on every attribute for Snow Jam's cast) and pins this process's own table, restored with the
  profiles at the race's end. At the barrier and again at the countdown `ApplyStats` rewrites each rider's row and
  clears `mStatsIndex`. Logs: "[race] stats: the profiles' own points (0, 1, computers) A, B, C; the race's: each
  character's maximum" (the user's save: 700, 350, 350; a fresh one 350 each) and "[race] stats max (the barrier |
  the countdown): ... rN cC iI level/max x 7".
- **The state hash.** A tenth group per rider, `rN.stats`: the profile and character, the row's seven bytes, the
  character's seven maxima, `mStatsIndex`, `isMissionMan` (64 groups; `kNetMaxGroups` 64; DETERMINISM.md §4).
- **A test fault.** `SSX3_RACE_STATS_TEST=N` fills the working table with N before the rule (another save's table,
  which the rule overwrites); `N,keep` keeps it through the load, until the barrier sets the riders' rows (the
  control: the hash must name `rN.stats`).

### 15.4 Gates (fork 2f57eb74 + N3F; Windows -O2 loopback, Snow Jam, 2 humans + 4 AI, unless said)

- **The regression recipe** (§15.5): with the fix reverted (PlatInputSetNeutral and the slots' neutral pre-race taken
  out), the server's DESYNC at tick 30 (r0-r5.ground), the user's 16 bad hashes, its pre-race 5 ticks against 419.
  With the fix: 486 and 486 hashes, 0 bad; pre-race together at 419; ends together at 14,591; finish windows
  identical; standings agree.
- **Cross-host, saves and settings** (RACE.md §1 (b)'s way: one descriptor, one ride file, lockstep): Linux -O2 with a
  fresh save and default settings against Windows -O2 (hidden D3D11) with the user's own save (profile 0: 700
  attribute points) and settings.ini: identical, 14,980 ticks from the load's first, 63 groups (rand.bx aside); both
  logs show every slot at 11 / 11.
- **Picks 1-5 as N3D** (the user rendered, `--results`; the user on the user's own save and settings, the bot's table
  faulted to 25). Every process logs every slot at 11 / 11; the play-test report of points 700, the bot's 350. Peak working
  set / private bytes, MB.

  | Pick | Network | Hashes (user, bot) | Pre-race | Ends | Finish window | Results, then | Server | User | Bot |
  |---|---|---|---|---|---|---|---|---|---|
  | 1 | none; the user presses Cross every 2 s from pad frame 17,000 | 486, 486; 0 bad | 419 | together, 14,591 | identical | user: the player's choice; bot: time-out | 45 / 85 | 314 / 416 | 194 / 249 |
  | 2 | lat 50, jitter 10, loss 2 % | 486, 486; 0 bad | 419 | together, 14,591 | identical | time-out, both | 45 / 88 | 306 / 413 | 194 / 249 |
  | 3 | lat 100, jitter 10, loss 2 %; the user under `SSX3_ADDR_SOAK=3072` | 486, 486; 0 bad | 419 | together, 14,591 | identical | time-out, both | 45 / 88 | 308 / 452 | 194 / 249 |
  | 4 | lat 150, jitter 10, loss 2 % | 485, 485; 0 bad | 419 | together, 14,591 | identical | time-out, both | 45 / 88 | 305 / 412 | 194 / 249 |
  | 5 | lat 100, jitter 10, loss 2 %; the user's link cut for 3 s at race tick 3,000 (the server's bot drove 198 ticks) | 485, 485; 0 bad | 419 | together, 14,573 | identical | time-out, both | 45 / 88 | 308 / 417 | 194 / 249 |

  Pick 5's first run (the bot drove 199 ticks; ends together at 15,144; 504, 504 hashes, 0 bad; standings agree)
  reported the bot's finish window DIFFERENT: one run of 4 ticks at the window's start (race tick 14,526, slot 0's
  groups), identical after it (`compare_runs.py --all --from-state 6`). A client's hash file holds each tick's first
  run, and the bot had mispredicted slot 0 across the finish until the rollback's correction; the confirmed states
  agreed. The window check trips on that (a harness false positive; open: compare a window from the corrected lines,
  or allow a run shorter than the rollback depth). The rerun above passed.

  The race ends at race tick 14,591 (N3D's 17,745): every rider at its maximum rides faster.
- **The fault and its control** (Linux -O2, the cross-host run's descriptor and ride, lockstep, 600 race ticks):
  `SSX3_RACE_STATS_TEST=60` identical to the fresh run over all 1,200 ticks both have; `60,keep` different from
  the load's first tick, the groups `r0.stats` and `r1.stats` (the humans' rows; the computers' were set by the
  load). Both logs show every slot at 11 / 11 from the barrier.
- **Split screen's pause** (Linux, FE Multi Play, 2 players, Snow Jam race; Start at pad frame 8,000, again at 8,900):
  the pause menu full screen, all four view cameras unchanged from frame 8,000 to 8,800, moving again at 8,900.
- The sync test (Linux -O2, K = 8, `SSX3_SYNCTEST_WRONG=2`, the descriptor race to its end): 0 failures over 14,177
  rollbacks. classic_check identical at -O0 and -O2; net_selftest PASSED (Linux, Windows); elf_check: retail
  checksum, hybrid byte-identical; trap_check 0 (both), cc_check 0 fatal, override_check 0 findings (26 overrides,
  60 hooks), odr_check 0 outside the baselines, the determinism audit OK (Linux -O0; Linux and win32 -O2). The
  audit is not extended: it checks instructions and C-runtime calls, and this cause was an input path; the harness's
  pre-race check is its guard.

### 15.5 Rerun

`tools/online/loopback_race.sh --exe EXE --out DIR --intro-presses`: the user client's own pad presses Cross on every
second pad frame from boot to pad frame 4,000 (its ride stays `SSX3_NET_PAD`'s). Pass: 0 bad hashes and "pre-race
together at 419"; a regression shows "pre-race apart" and, usually, the server's DESYNC at tick 30 in the ground
groups. The race must run to its end (the summary needs the standings).

## 16. From the intro to the countdown; the pause menu's d-pad; the overlay's one line (round N3G, 2026-12-06)

PLAYTEST.md (private notes) §13, the user's first, second and fourth points.

### 16.1 The black wait after the intro: why

- **Measured** (the play-test logs, play/online/*.log, build 5965386a): every process "countdown: after 419 ticks of
  the pre-race"; at the load barrier the user's client held 336 frames (5.6 s), the bot 30 (0.5 s), the server 681.
- **The pre-race runs during the load.** The event's opening (the riders' fly-by, "Press X to skip": 419 ticks of AI
  states 2-3 on Snow Jam) runs on each machine before the barrier (§15). At its end the view's transition manager
  (`cTransitionMan`, a scene node of bucket 3; its fade out closes the fly-by) takes the picture to black, and the game
  enters PreEvent, the barrier (RACE.md §3).
- **At the barrier every frame's update is skipped whole** (race_hold) until the server's start, so the transition
  manager never fades back in, and the PreEvent card and the countdown wait too; the render runs on and draws the
  frozen black picture. That is the "frozen / softlocked" screen.
- **Its length is the other machines' load.** The server starts the race 500 ms (kStartLeadMs) after the last client
  is ready; the bot's 30 frames are those 500 ms. play\ssx3_online.bat starts the bot client 10 s after the user's
  (`ping -n 11`), so the user's client reached the barrier first and waited out the rest of the bot's load: 5.6 s
  here, 3-7 s as the loads vary. With players on other PCs it is the slowest player's load.
- **"Press X to skip" did nothing**: the prompt is the game's own, and N3F's neutral hold keeps every press away from
  the pre-race (a press there cut one machine's pre-race short: the tick-30 desync, §15.1).
- **Who is still loading** is not known to a client: the protocol (v4) has no ready count (the server knows); not
  added in N3G.

### 16.2 The new way to the countdown (pc/net/prerace.cpp; hooks transition_alpha, game_render_top)

All presentation: nothing here reaches the simulation, and every machine still runs the whole pre-race.

- **At the barrier** (the first held frame): the views update on each held frame (`cGameViewMan::updateAll`; each
  machine's own view, never hashed), the picture fades in from black over 0.7 s (our own black quad, cFadeScreen's
  draw at any alpha), and "WAITING FOR PLAYERS" fades in in the HUD's big text (the font and place of notice.cpp's
  RECONNECTING, in white; kT_PCNetWaiting in the PC's table, English as the fallback), drawn from the HUD's state
  whether or not it is shown. The intro's own held fade (`cTransitionMan::render`'s alpha) is not drawn from the
  barrier until 4 s after the release (it has run out by then); its state and timing are untouched. At the release the
  text goes and the game's PreEvent card and countdown follow as before.
- **The skip**: the player's Cross while the opening plays (EventStart, at least one pre-race tick) is read beside
  N3F's neutral hold (`PlatInputNeutralPresses`: the presses the hold hides, player 1 only); the game still sees
  neutral pads. The picture fades to black over 0.35 s, then the rest of the pre-race runs unseen at up to 32 times
  real time (`HostSetVblankRate(32)` and cNullGraphicsMan's discard, the catch-up's way); at the barrier both go back
  (a recovery's discard kept) and the fade-in above follows. A press before the race's load skips nothing.
- **Logged**: `[race] intro skipped by the player at pre-race tick N: fading out`, `intro skipped: the rest of the
  pre-race ran unseen in M ms (at the barrier)`, `waiting for players: the start shown`, and the start line now ends
  `(F frames held, S s at the barrier)`. loopback_race.sh's summary prints `user waited S s at the barrier` (and
  `(intro skipped)`); `--bot-delay S` starts the bots S s after the user (the .bat's late bot).
- **The picture shown is the game's own at the barrier**: a low shot along the start gates with the local rider at
  the bottom of the frame (frames 07-08), the shot the fly-by ends on; the game's countdown then cuts to its gate
  camera (frame 09). Not yet the user's a camera behind the player: the rider camera is updated by the simulation's
  buckets, which stay held at the barrier by design. Round N3I (§16.6): the wait now shows the countdown's riding
  camera behind the local rider, which blends into the countdown's own over 0.4 s (no cut).
- Offline, and in a descriptor race without the intro, nothing changes (both hooks return at once).

### 16.3 The pause menu's d-pad (pc/net/race.cpp `PcRaceTickPadsBack`, pc/hooks.cpp tick_end)

- **Cause.** A human slot on ports 0-1 rides the game's own binding: Players[k]'s Input is `cSSXApp::Inputs[ctrl]`,
  whose pad (`cSSXApp::InputPads[ctrl]`, a `cInputPad`) is also the pad the menus read (cFEInput ->
  cInput_getState(Inputs[PauseOwner])). PcRaceTickInput rebuilds that pad from the slot's samples for each tick and
  left it so. The next frame's `cSSXApp::preUpdate` then took the device's sample against the slot's state, which is
  neutral under the online pause menu (PcNetPauseNeutral), in the pre-race and past the finish: a held button was a
  fresh press, and its repeat counter started over, on every frame. At uncapped frame rates that is hundreds of moves
  a second: the user's a flood of down inputs.
- **Fix.** PcRaceTickInput keeps the device pads as preUpdate left them, and the tick's end (`PcHook_tick_end`, first
  line) puts them back, on every tick (a rollback's re-simulated ticks too, several in one frame). The tick reads
  exactly what it read before.

### 16.4 The overlay's one line (host/gfx/perfoverlay.cpp)

Online, the network boxes (§14.4) now follow the performance boxes on the same line; a box that would cross the
window's right edge starts a second line under the first (the user's request for a second row only when one does not fit). A line only a little too long first gives up to a third of each box's inner margin. The boxes keep their
height (the window height x 9 / 400), so whether the line fits depends on the aspect and on the items shown. Logged
at each change: `[perf] overlay: N boxes on L lines, W of X px (one line: T px; margins M px)`. Measured (Windows,
D3D11, the default items; native shows 12 boxes, uncapped adds TICK):

| Window | Boxes | Lines | Widest line (one line at full margins) |
|---|---|---|---|
| 960 x 720 (4:3), native | 12 | 2 | 933 of 960 (1,257) |
| 1280 x 720 (16:9), uncapped | 13 | 2 | 1,154 of 1,280 |
| 1920 x 1080 (16:9), native | 12 | 1 | 1,896 |
| 3840 x 2160 (16:9), native | 12 | 1 | 3,838, margins 15 px instead of 16 (3,862) |
| 1680 x 720 (21:9), native | 12 | 1 | 1,257 |
| 5040 x 2160 (21:9), native | 12 | 1 | 3,862 |

Offline the line has no network boxes, as before.

### 16.5 Gates (fork 3e258d2f + N3G; Windows -O2 loopback, Snow Jam, 2 humans + 4 AI, lat 100 / jitter 10 / loss 2 %)

- **The skip and the barrier** (`--intro-presses --bot-delay 6`, native fps): the user skipped at pre-race tick 2
  (the rest ran unseen in 481 ms) and waited 11.4 s at the barrier with the start shown; the bot did not skip.
  Pre-race 419 on all three; 402 and 402 hashes, 0 bad; no DESYNC. Frames in review/n3g/ (01-03 the load and
  the fade out, 04-07 the fade in and the text, 08 waiting, 09-10 the countdown after the release).
- **The pause** (`SSX3_NET_PAUSE=1500:9000 SSX3_PAUSE_HOLD=40:150`: Down held 150 frames at menu frame 40, Up held
  150 frames 30 later): offline (a solo descriptor race, PS2 pause), uncapped and native: 12 Down, 12 Up at menu frames
  41, 65, 77 ... 185 and 221, 245 ... 365. Online with the fix: the same 12 and 12 at the same menu frames, uncapped
  and native; without it (the same build, the restore off): 150 and 150, every frame. 0 bad on every client.
  The scripted 12 + 12 leaves the cursor on Quit (the menu's own handling of the moves), so the test's Cross at 9 s
  quits that client: the server's bot takes its slot, as designed (§14).
- **The sync test** (`SSX3_SYNCTEST=8`, a solo descriptor race, uncapped; Cross every 4th pad frame through the
  load and the intro, then held d-pad and R1 in the race): the intro skipped at pre-race tick 3 (the rest unseen in
  443 ms), pre-race 419, "sync test passed: 0 failures over 6105 rollbacks".
- **The classic gate** (tools/port/classic_check.sh, Linux -O0 and -O2): identical, 3,000 race ticks each.
- `tools/elf_check.sh` on the tree: the asm-only build's checksum OK and the hybrid build byte-identical.

### 16.6 The wait's camera behind the local rider (round N3I, 2026-12-06; pc/net/prerace.cpp, hook game_render_views)

PLAYTEST.md (private notes) §13: "the start (camera behind the player at the gate)". All presentation: every machine's simulation,
camera objects and random streams are as before.

- **Measured** (a camera log per frame, Windows -O2 loopback): at the barrier the game is in PreEvent (AI state 3)
  and the view's current controller is the script controller with the fly-by's last shot (field of view 0.698). The
  chase controller holds the riding camera (DEFAULT_3, `cDEFAULT_3ChaseAlgorithm`, the PS2's only one: pc/fov.cpp),
  not updated. The countdown's first picture (Gate, AI tick 1) is that chase camera, 765 units from the shot, field
  of view 0.754; it is a new algorithm object (cChaseCameraController::switchCamera_Restart when the intro's script
  camera ends), snapped, then updated each tick (it settles about 3 units in its first 4 frames).
- **Why not a draw-time view only** (round N1D's `GfxSetDrawXform`): the sky box is drawn at the camera's position
  (`cSkyBox::render` reads `cObjectInterface_getCameraPosition`, the camera's Pose), and the culling, the frustum box
  and the render states read the camera too; 765 units away they would all be wrong.
- **The camera, on copies** (`WaitCamera`): the chase controller's DEFAULT_3 algorithm is copied (placement copy,
  never destroyed), snapped to its target (`snapCurrent`, as the countdown's switch does) and updated once
  (`updateAlgorithm`); then `cCamera::updateCamMat`, the game's own, runs on a copy of the camera whose controller is
  a copy holding only that algorithm (pose, ground test, shake, matrix, lens; `snapResultAlgorithm` first). The copies
  share the target (`cRiderCameraTarget`, getters only); BXrandom (the shake's draws) is put back after. Its only write
  outside the copies is `cRenderStateMan_update` for the view's camera position, as every real camera update does
  (presentation; the countdown's own update sets it again).
- **Drawn, not kept** (`Swap` / `Unswap`): hook `game_render_views` (cGame::render past its early returns, before the
  views are drawn; one PC_HOOK line in src/main/ssxapp.cpp) puts the wait's camera in the real camera's Controller,
  Pose, CamMat, Direction, View, Near and Far for that render, and `game_render_top` puts the camera's own back. A
  held frame's update and every simulated tick see the camera as the game left it. Shown from the first held frame
  (under the 0.7 s fade-in) until the countdown's camera is current: after the release the game stays one frame in
  PreEvent with the intro's shot still current, and that frame shows the wait's camera too.
- **No cut at the countdown.** The barrier cannot see the AI's restart at PreEvent's end (`cAI::restart`: every rider
  re-initialised; the rider's position, matrix and velocity (0) are the same at both, what else moves the camera was
  not found; a fresh algorithm object instead of the copy is 19 units off), so the countdown's first picture is
  7.1 units (about 2 % of the 390-unit camera distance) from the wait's. Over its first
  0.4 s (kBlendMs) the camera drawn goes from the wait's camera to the countdown's own as each frame's update left it
  (eased; position lerped, rotation and lens blended; the matrix by `cSimpleCamera::updateCamMat`), so the start
  reads as the countdown camera's own settle. Logged: `waiting for players: the camera behind the local rider (the
  countdown's first)` and `the countdown's camera takes over from the wait's after N frames (D units apart): blended
  over 400 ms`.
- `SSX3_WAIT_CAMERA=0` shows N3G's picture (the game's own shot) instead. The skip path is the same (the camera
  starts at the barrier's first held frame either way). Offline, without the intro and on the server nothing
  changes (`s.on` 0).

## 17. Spectating, slot colours and nametags in the session (round N3H, 2026-12-06)

The design is in RACE.md §13. What it means for the session:

- **Nothing on the wire.**
  - The watched rider, the nametags' names and the colours come from what every machine already holds: the
    descriptor's slot names, the slot index and the race's riders.
  - The HUD shows only what the watching machine simulates for that rider. That is everything the HUD reads, since
    every machine simulates every rider.
- **Rollback.**
  - The camera and the HUD sit in the rollback set, and a restore rewinds them with the rest.
  - `pc/net/spectate` keeps its choice by race tick and re-applies it on every run of a tick. A re-simulated tick
    therefore follows the same rider as its first run, and draws the same camera `BXrandom` numbers. `rand.bx` is not
    compared across machines (§10 of RACE.md), but the sync test compares it within one machine.
  - A spectating machine's hashes match the others', the finish window included: N3H's differing window was a
    misprediction in the client's first-run lines, not spectating (round N3I; RACE.md §13.5). The window now compares
    the client's corrected lines.
- **Pause and RECONNECTING.**
  - Unchanged: the pause overlay blocks the L1 / R1 read (the pause menu owns the pad).
  - During a reload or fast-forward (§13-§14), the choice is re-applied from the history like any re-simulated tick.
- **The server.** It renders nothing and has no local slot, so `pc/net/spectate` does nothing there
  (`PcRaceLocalSlot() < 0`).

### 17.1 Round N3J: the stroke, the button pictures, the names, the nametags from the intro (2026-12-06)

PLAYTEST.md (private notes) §20 (the user's test after N3I). All presentation, except the names, which travel in the descriptor.

- **The stroke** (pc/net/spectate.cpp `Text`, `kTagLayer`). The HUD font's "stroke" is its drop shadow:
  `cFont::text1` draws the text in black at `ShadowOffset`, one layer under, and that offset is in the layout's units,
  not scaled with the text. Two faults, measured:
  - *The nametags' layer.* N3H drew them in layer 9, so their stroke went to layer 8, and the native 2D layout takes a
    draw below layer 9 for the world's (stretched to the picture's width, host/gfx/overlay.cpp), while the text (9)
    keeps the 4:3 layout centred: at 16:9 the stroke stood (0.75 x - 240) pixels (x in the 640 layout) off its text,
    nothing in the picture's middle and about 200 px near its right edge (frames: a tag at x 1,605 had its stroke at
    1,823, the stretch's place exactly). That is the user's a camera-dependent tag: where the tag is on
    screen. The tags are in layer 10 now (the race time's, drawn before it), the stroke in 9 with them.
  - *The size.* The HUD leaves the offset at (2, 2); the race time (element 0x1A) is drawn at scale 1, the pop-out
    element (0x3A) at 1.1. The spectate label was 0.55 of the font and the nametags 0.46 to 0.25, so their stroke
    stood 2 to 4 times further off the letters than the time's. Each draw now scales the offset by its text's size over
    the time's (and puts it back), so every size has the time's proportion.
- **The button pictures** (`Buttons`). The prompt's second line is the game's text-and-picture line, "@l2 / @r1"
  (gTextPictDB's pictures: the button page's L1 and R1 tiles), drawn as the game draws its skip prompt
  (`renderNISSkipMessage`: element 77's scale, colour and layer, the FE font, ShadowOffset (2, 2)). "l2" because EA's
  page names its left tiles the other way round (bsl2 shows L1; the game's own "UBER TRICK = @l1 + @square" shows L2).
  The host's swap (host/gfx/prompts.cpp) shows the device in use: the pad family's icons, or the keys bound to L1 / R1.
- **The names.** They were already the descriptor's name fields (H2 / H5's hub races carry them); what showed P2 and
  PLAYER 1 / 2 was ssx3_online.bat's race, which had none.
  - The descriptor takes an optional `name <slot> <text>` line (RACE.md §2), over the slot's hex field.
    play\ssx3_online.bat adds two to a copy of race.txt in %TEMP% for its server: yours (the online_name setting:
    SSX3_ONLINE_NAME, else settings.ini's, else the Windows user name) and the scripted rider's, Partner. The server
    sends the descriptor's text, so every machine has them (nothing new on the wire).
  - The results (`cOVState_FINAL_STANDINGS`): the game names only the first two humans (getRiderName: the record's
    name, PLAYER n without one) and the rest by character. Hook `net_results_name` (one host-only line in
    src/fe/fepopupmisc.cpp) gives every human's row its player's name.
  - The course-progress widget draws no names (its icons and arrows carry the slot colours, N3H): nothing to change.
- **The nametags from the intro** (`PcNetHudUnder`). The HUD state is hidden during the wait at the barrier (N3H drew
  the tags from its draw, so none showed there), so the tags now draw once a frame before the first UI state drawn,
  with the HUD state's font (found by name), from `AIS_PreRace` on: the wait at the barrier (N3I's camera is swapped
  in for the whole render, the UI included), the countdown and the race; under the game's own fades (cTransitionMan
  draws in layer 8) they fade with the fade (`PcNetTransitionAlpha`, pc/net/prerace.cpp: the alpha its
  transition_alpha hook saw this frame); prerace's own black (game_render_top) is drawn over them. The projection
  takes the TV format's aspect adjustments (the cut scene's letterbox with cutscene_letterbox = 1).
  - **Not in the race-prep cut scene's shots.** Measured (a debug build tagging every rider, Snow Jam): through the
    scene (`cRider::mIsInNIS` 1, frames 359-775) each rider's `mPosition`, `mMatrix` row 3 and `RiderRoot` row 3 stay
    at its start place, unchanged, while the scene's animation (`DoInSeqAnimUpdate`) walks the figures through the
    start hut; tags from the rider's place floated off the figures (KAORI's over the roof, the others off screen). A
    rider in the scene gets no tag; the tags appear as the scene ends (the wait at the start line, everyone in place).
    Open (N3J-1): the scene's figure positions come from its animation's root (the actor frame `GetSSXActorFrame`
    hands `cRider_DoInSeqAnimUpdate`, still asm), a later round could tag them from it. Closed by round N3K (§17.3).

### 17.2 Gates (round N3J; Windows -O2 hidden loopback, Snow Jam, 2 humans + 4 AI, fork b711a8c9 + N3J)

| Run | Setup | Result |
|---|---|---|
| R2 | overlays on (tags, spectate from race tick 6000, R1 / R1 / L1), keyboard prompts, `--name-lines` (Alex, Botty), the server's conditioner lat 100 / jit 10 / loss 2, `--results` | 503 hashes each, 0 bad; ends together at 15115; finish windows identical; standings agree; results "rider 0 is P1, Alex", "rider 1 is P2, Botty" |
| R3 | as R2 with `SSX3_NET_NAMETAGS=0` | 486 hashes each, 0 bad; ends together at 14591; finish windows identical; standings agree |

- **Presentation only.** In each run the rendering client's corrected ticks equal the server's (which draws
  nothing): `compare_runs.py --corrected --realtime` user vs server, identical over all 15,116 (R2, overlays on) and
  14,592 (R3, off) common ticks. R2's and R3's servers differ from race tick 1291 on (r0: the human's rider, whose
  inputs meet the 2% loss at other ticks in another run): the conditioner's, not the overlays'.
- **Frames** (review/n3j/): the wait with Botty's tag (1), the race near, far, in a jump and at the start (2-5;
  5: a tag past the 4:3 area's edge is cut at it, the 2D scissor of the centred layout, as in N3H), the spectate line
  on the keyboard ("U / O": the keys bound to L1 / R1) and on an Xbox pad ("LB / RB") (6-8), the results with both
  names (9); a debug build's cut-scene tag off its rider (the reason none are drawn there); the stroke before
  (layer 9: the stroke stretched off to the right) and after.
- classic_check identical at -O0 and -O2 (Linux: 3000 race ticks, up to 6 riders each). elf_check: retail checksum,
  hybrid byte-identical. trap 0 (-O0, -O2); odr 4 (baseline 4) and 5 (baseline 9); override_check 26 overrides, 93
  hooks, 0 findings (and on fork 88ac9752 + N3J); cc 0 fatal; the determinism audit OK (Linux, win32); pun_check
  91 283 55 0 1 (the baseline's); layout_check 0 FAIL.
- Open: N3J-1 (tags in the cut scene, above); tags past the 4:3 area at wide aspects are cut at its edge (a
  host/gfx/overlay.cpp class for screen-space world labels would let them reach the picture's sides).

### 17.3 Round N3K: the nametags through the race-prep cut scene (2026-12-06)

PLAYTEST.md (private notes) §20 (nametags show at all times, the intro's race-prep cutscene included); N3J-1.
Presentation only: pc/net/spectate.cpp (`FigureAnchor`, `PcNetHudUnder`), nothing else.

- **Where the scene draws a figure.** `cRider::OnStartObjectUse` puts the rider in the scene (`mIsInNIS` 1; the actor
  header's `hidden` sets `mHiddenNIS`, and `cRider::renderClip` then never draws it). Each tick
  `cRider_DoInSeqAnimUpdate` (its C in src/ai/rider.cpp) moves `mPosition` by the change of the actor's position
  channel and turns `mRotation` by its angles' change (`mPosition` stays put through Snow Jam's scene: N3J's
  measurement and ours), then steps the animation (`updateAnimation`) and builds the skeleton
  (`cRider_updateSkeleton`): `cAnimModel::SkelMatrices`, one world matrix per bone (row 3 its position). The
  animation poses the figure there, away from `mPosition`. `cRider::renderBody` draws `mAnimModel` from that skeleton
  (`cAnimModel_render`: each palette matrix `SkelMatrices[i]` times `InvDefaultMatrices[i]`); the host renderer gets
  exactly that palette (`GenerateBlendedMatrices`, host/gfx/nullgraphicsman.cpp; online smoothing's body transform
  post-multiplied, none before the race). The game reads a head the same way: `cAngerFX_render` places its glow from
  `SkelMatrices[cRider::mBoneHead]` row 3.
- **The anchor** (`FigureAnchor`): for a rider in the scene, its head bone's world position (`SkelMatrices[mBoneHead]`
  row 3) plus 30 units up (`kFigureUp`; the race keeps `mPosition` + 150, `kHeadUp`), projected through the same camera
  and with the same fade, size and distance rules as in the race. A figure the scene hides (`mHiddenNIS`), off the
  picture or behind the camera gets none. Read only: nothing is written, and nothing in the simulation reads it.
- **Whose.** In the scene every human's figure, the local player's too (the scene shows the riders side by side:
  the intro is the moment to show who is who); from the wait at the barrier on, every other human's as before. The
  computers get none (the race shows none).
- **Measured** (a debug build, Snow Jam, 2 humans + 4 AI; graphics frames 360-765 of the user client, the scene's):
  each human's head bone stands about 145 units from its `mPosition` and 125 up (standing), moving by up to 30 units
  as the figure turns and gestures, while `mPosition` stays put; the camera comes as close as 130 units. After the
  scene (the wait) the head is 92 units up, 117 from `mPosition` (on the board). The anchor projected onto the
  figure's head in the frames (e.g. frame 600: the tag just above the local figure's hair); a tag from `mPosition`
  would stand some 145 units off its head: a sixth to two fifths of the 4:3 picture's width at those ranges, as N3J saw.

**Gates** (Windows -O2 hidden loopback, Snow Jam, 2 humans + 4 AI, `--name-lines` Alex / Partner, the server's
conditioner lat 100 / jit 10 / loss 2, frames 330-900 every 15th: the scene; R2 and R3 on fork 22a454fe + N3K, R4 and
the Linux gates on b54c3137 + N3K):

| Run | Setup | Result |
|---|---|---|
| R2 | overlays on | 486 hashes each, 0 bad; ends together at 14591; finish windows identical; standings agree |
| R3 | as R2 with `SSX3_NET_NAMETAGS=0` | 486 hashes each, 0 bad; ends together at 14591; finish windows identical; standings agree |
| R4 | as R2 with the user's profile (fps = uncapped, render_thread on, MSAA 4; settings.ini without its texture pack line) | 486 hashes each, 0 bad; ends together at 14591; finish windows identical; standings agree (the pacer: pictures interpolated between the ticks) |

- **Presentation only.** In each run the rendering client's corrected ticks equal the server's (`compare_runs.py
  --corrected --realtime`, identical over all 14,592 common ticks), and R2's server equals R3's (tags on and off):
  identical over all 14,592 ticks, as is R4's (the profile). A first R4 whose settings path lost a backslash ran on
  the defaults: the same result.
- **Frames** (review/n3k/): the scene's start (1: the local figure's tag as it turns into the picture), middle
  (2: close, just above the figure's hair; 3: Partner's close and Alex's far behind the glass), end (4: fading with
  the scene's fade out), Partner's tag cut at the 4:3 area's edge (5), a tag over a figure behind a post (6: as the
  race's tags show through the hill), and the user's profile (7, 8).
- The sync test (Linux -O2, K = 8, `SSX3_SYNCTEST_WRONG=2`, the solo descriptor race to its end; its autopilot skips
  the intro): 0 failures over 10,723 rollbacks (89,358 ticks re-simulated). classic_check identical at -O0 and -O2
  (3000 race ticks; no descriptor race: the tags never run). elf_check: retail checksum, hybrid byte-identical. trap
  0 (-O0, -O2); odr 4 (baseline 4) and 5 (baseline 9); override_check 26 overrides, 93 hooks, 0 findings; cc 0
  fatal; the determinism audit OK (Linux, win32); pun_check 91 283 55 0 1 (the baseline's); layout_check 0 FAIL
  (each on both bases).
- **Open (N3K-1, N3J's last open item).** A tag past the 4:3 area's edge is cut at it (the centred 2D layout's
  scissor), and the scene's close shots put figures there more often than the race: in the frames above the local
  figure's tag lies past the right edge (x 651 to 795 of the 640 layout) for the scene's first third while the figure
  stands at the picture's right side, and Partner's figure is off the picture for most of the scene. A fix belongs to
  host/gfx: the tags' draws marked for a class with the centred layout and the whole picture's scissor (the
  native layout's spread class at mix 0.5 is exactly that: `kGfxOverlaySpread`, d3d11backend.cpp's `mScissorWide`),
  in both back ends. Closed by round N3L (§17.4).

### 17.4 Round N3L: tags past the 4:3 area's edge (2026-12-06)

N3K-1. Presentation only: host/gfx (gfxdraw.h, uigroups.cpp, overlay.cpp, d3d11backend.cpp) and a comment in
pc/net/spectate.cpp; nothing the simulation reads.

- **Why a tag was cut.** The native 2D layout (round S10, host/gfx/overlay.cpp) draws a centred group in the 4:3
  layout at the picture's height, centred, and maps the game's scissor (the whole 640 x 448 layout) into that layout:
  the 4:3 area of the picture. The tags are projected into the same centred layout (with the Hor+ picture the world
  shows the layout's points at the same places), so a tag past the area's edge stood at the right place but was cut
  at the edge.
- **The world tag** (uigroups.cpp `WorldMarks`). `cUIStateStack::render2D` calls `PcNetHudUnder` under a UI tag of
  its own: no state, a key of its own, `sGfxUiTag::mWorld` 1 (the traversal's position put back after). Only the
  nametags draw there (the spectate label and its buttons are the HUD state's draws, as before).
- **The class** (`kGfxOverlayWorld`, 13). `classifyOverlay` gives a draw under the world tag this class before any
  grouping: it joins no group (before, a tag could join another untagged group it overlapped; those stay centred
  either way), takes no edge and no stretch spot. The D3D11 back end draws it in the centred layout itself
  (`mOverlay`: the tag keeps its size and place) with the whole picture's scissor (`mScissorWide`, as the spread and
  warp classes): a tag runs on to the window's edge. Stroke and letters are one text's draws (layers 9 and 10) in
  one space, so N3J's stroke stays on its letters.
- **Not the spread class at mix 0.5** (N3K's suggestion). Its space starts at mActiveSpace.mX + 0.5 x (the picture's
  width - the 4:3 width), the centred layout's start (the integer half) only when that difference is even; with an
  odd one (render_scale 2 at 16:9: 1707 - 1280) every tag would move half a pixel. The new class takes the centred
  layout as it is.
- **Every ui mode.** The class is drawn centred with ui = Stretched too (its branch comes before the stretch modes'):
  a tag marks a point of the world, and Stretched drew the tags in the stretched layout, stretched and off their
  riders by (x - 320) x (the stretch - 1) layout units (since N3H; the one other change to the tags). Anchored and
  4:3: centred, as before.
- **The software back end** draws the 640 x 448 frame, the 4:3 area alone: its picture's edges are the area's, and
  the class changes nothing there (it reads no class but the ui_images side bars').

**Gates** (Windows -O2 hidden loopback, Snow Jam, 2 humans + 4 AI, `--name-lines` Alex / Partner, the server's
conditioner lat 100 / jit 10 / loss 2; frames 330-900 every 15th, 950-1200 every 10th, 2200-2400 and 7900-8300 every
20th; fork ca1af99f + N3L, R0 on ca1af99f):

| Run | Setup | Result |
|---|---|---|
| R1 | 16:9 (1920 x 1080) | 512 hashes each, 0 bad; ends together at 15392; standings agree |
| R2 | 21:9 (2560 x 1080 asked; the hidden window got 2304 x 972, the display's 90%: aspect 2.37) | 490 hashes each, 0 bad; ends together at 14726; standings agree |
| R3 | the user's profile (settings.ini without its texture pack line: 1920 x 1080, fps uncapped, MSAA 4, ui_images extend, the performance overlay) | 486 hashes each, 0 bad; ends together at 14591; standings agree |
| R4 | 4:3 at the PS2's grid (render scale 1, no widescreen, MSAA, anisotropy or pack), the tee (D3D11 + the software back end, every 50th frame) | 471 hashes each, 0 bad; ends together at 14152; standings agree. D3D11 against the software back end: mean 0.58 over 298 frames (250 under 1, at most 3.5; the tags' frames 0.27 to 1.2), the load screen's frame 350 left out (8.7: the pc/ui layer, in the software dump but drawn on the D3D11 back buffer after its dump); a tag at the picture's edge is cut there on both alike |
| R5 | 16:9, ui = Stretched | 483 hashes each, 0 bad; ends together at 14521; standings agree |
| R0 | 16:9, ca1af99f (before) | 486 hashes each, 0 bad; ends together at 14591; standings agree |
| R0b | as R0 | 512 hashes each, 0 bad; ends together at 15392 (as R1); standings agree |

- **Frames** (review/n3l/). The scene's start at 16:9: Alex's tag past the 4:3 area's right edge, whole (1;
  before, cut there: 2; the crops side by side: 0a); the wait at the start line: Partner's tag across the area's left
  edge (3; before, NER: 4; 0b); 21:9: Alex's tag past the area's edge and Partner's cut at the window's (5); the race
  (6); the profile (7, 7b); Stretched: the tag at its own size over its rider (8); the software back end (9). The
  HUD, the song widget and the skip prompt stand as before in both pairs (the spectate label, the HUD state's own
  draw, is not under the world tag: unchanged by construction; not in these frames).
- **Nothing else moves.** Offline (the classic gate's debug-front-end race, lockstep, fixed clock, D3D11 hidden,
  frames 1000-3700 every 100th: the menus and the race's HUD to race tick 1500): ca1af99f and N3L byte-identical,
  29 of 29 frames at 16:9 and 29 of 29 at 21:9 (no descriptor race: no tags).
- **The race's end differs between runs** (14152 to 15392), on either build (R0 and R3 end at N3K's 14591, R0b and R1
  at 15392): the rendering client's inputs that reach the server late (237 to 354 a race with the default settings,
  most in the first 1,800 ticks; 7 with the profile) are missing there, so where they fall decides the race; within
  each run the server and both clients agree throughout (0 bad).
- classic_check identical at -O0 and -O2 (3000 race ticks). elf_check: retail checksum, hybrid byte-identical. trap 0
  (-O0, -O2); odr 4 (baseline 4) and 5 (none outside the baseline of 9); override_check 26 overrides, 93 hooks, 0
  findings; cc 0 fatal; the determinism audit OK (Linux, win32); pun_check 91 283 55 0 1 (the baseline's);
  layout_check 0 FAIL.

## 18. A desync's resynchronisation from a hash-confirmed snapshot (round N4, 2026-12-06)

§14.5's reload re-ran the race from tick 0, so a desync late in a race cost 20-50 s of RECONNECTING.... Of §14.5's
two ways, **the local snapshot chain** is taken (main's decision, 2026-12-06): a server cannot send its state to a
client of the other OS (DESIGN.md §4.6.4: byte images do not cross the Linux and Windows builds; a Windows-exe server
for a page-delta resync stays a later option, NR2 F), while every client already copies the rollback set at each
frame (ROLLBACK.md §14's lean points). §14.5's objection to it (a snapshot taken after a desync's real cause carries
it) is met by trusting a snapshot only once **the server's hash of its tick matched the client's**: the server's
state is the arbiter, as DESIGN.md §4.6.3 had it ("first from its keyframe, hash-verified, else the full
fast-forward").

### 18.1 How it works (pc/net/rollback.cpp, session.cpp, netgame.cpp; race.cpp's pads)

- **The confirmation.** `CliCheckHashes` (session.cpp) compares the server's hash of a confirmed, settled tick with
  the client's; a match now records the tick (`hashGood`). The protocol is unchanged (no "agreed tick" message: the
  client knows which of its hashes the server confirmed; protocol 4 stays).
- **The chain.** At each new `hashGood`, when the newest snapshot is 5 s older (`SSX3_NET_SNAP_EVERY`), the client
  keeps the state after that tick (ROLLBACK.md §15: a copy of the ring's lean point of the next frame, ~4 MB, and the
  tick's pads); 3 are kept (`SSX3_NET_SNAPS`; 0: none). The first is kept at the first matched hash with a point
  in the ring (race tick 120 in the gates), then every 300 ticks: 120, 420, 720, ... (2.0 MB at tick 120, 2.9 MB at
  720, 0.2-0.4 ms a copy).
- **A desync** (a hash that differs, or a correction the ring cannot reach) goes as before: the report, the server's
  bot takes the rider, RECONNECTING... over the last picture (§14.3). Then, instead of the reload,
  `SnapResync` (netgame.cpp) puts back the newest snapshot (`PcRollbackSnapRestore`), the session forgets the ticks
  since (`PcNetClientRestartAt`: the server's hashes from there are compared again) and the catch-up re-runs them from
  the confirmed frames at up to 32x (§8.3), then the handover. The frame of the restore is skipped (its inputs were
  fed for the old tick). Logged: `resynchronising from the snapshot of race tick T (the desync at D; N ticks to the
  server's tick S)`, rollback's `back to the snapshot of race tick T ... in X ms`, and `RECONNECTED ... (a desync; F
  frames not shown)` at the handover.
- **The reload stays the fallback:** no snapshot yet (a desync seen before the first, race tick 120 in the gates), the
  flow at Finishline (the ring has ended, §18.3), a spectator (no ring), the sound thread never idle, or a snapshot
  whose re-run desynchronised again before passing the desync it recovered from (it and newer are dropped; an older
  one is tried, else the reload): `no snapshot to resynchronise from: the race is reloaded`.
- **The server's rule stays:** a second desync makes the client a watcher for the rest of the race (§8.3,
  `CtrlFromOf`); a watcher's desync resynchronises from a snapshot too.
- `SSX3_NET_DESYNC=T[,T2,T3,T4]` (the test) takes up to four ticks now; round N4B: `f+N` is N ticks after the local
  rider's finish (its first run's).

### 18.2 Round N4B: what the gates found, and the fixes (2026-12-06)

N4's gates had not run. Round N4B ran them (fork 47fe02c8 + N4 + N4B, Windows -O2 loopback, Snow Jam, 2 humans +
4 AI, the user client rendered with the overlay, its conditioner lat 25 / jit 5 / loss 1, `--keep-hashes`). Since
round N3F (every rider at its maximum attributes) the race ends near tick 14,100-14,600, not 17,645: §14.5's desync at
16,800 is past it, so the third desync is now `f+1`, the tick after the local rider's finish (`SSX3_NET_DESYNC` takes
`f+N`: N ticks after it). N4's own runs X1 / D2 had no conditioner (`SSX3_NET_SIM` given as a role argument was
malformed and off; it goes in the role's environment).

Found and fixed:
- **A watcher kept no snapshot.** A watcher compares its hash of tick T as soon as it simulated T, before the frame
  after T (the snapshot's point) is in the ring: from the moment a client watched, every keep failed ("no point of
  AI tick + 1"), so a watcher's later desync would have gone back to its last snapshot as a player, or reloaded. The
  keep now waits for the next frame (ROLLBACK.md §15, N4B).
- **The abandoned timeline's sounds played on.** Every sound the frames after the snapshot started was still playing
  after the restore, and the re-run started it again: a looped one orphaned, the start of round N1J's mixer crash
  (ROLLBACK.md §6.1). The sound seam now logs the sounds it starts by frame and the restore stops those from the
  snapshot's frame on: 28, 9 and 3 sounds at X2b's three restores.
- **The hash file after a restore.** The client's file held the abandoned timeline's lines and then the re-run's,
  so a restore across the finish compared the abandoned ticks (FL2: "finish window user DIFFERENT", AI tick 14153
  r0.pos, while the session's own checks after the restore all matched). The re-run's ticks up to the newest
  already written are now "c" lines (pc/net/statehash `PcStateHashRestored`), as an online rollback's corrections
  are (RACE.md §13.5, round N3I), and `compare_runs.py --corrected` takes them.
- **RECONNECTED for one frame** between a watcher's restore and its catch-up (the rate is set at the first tick after
  it): the watcher's notice now stays up while it catches up (§18.5).

### 18.3 The finish line

Two cases, by where the game flow is when the desync is seen:
- **Between the local rider's finish and the finish line's flow** (the results gate holds `kGFSM_Finishline` 32 ticks,
  ROLLBACK.md §13): the ring runs, and the newest snapshot is from before the finish. FL2 (player,
  `SSX3_NET_DESYNC=f+1`, `--results 10`): finish at tick 14151, the desync seen at 14160, back to the snapshot of
  13920 (rider riding, flow Riding; 1 sound stopped), 249 ticks re-run, the handover at 14215, RECONNECTED after 353
  ms; the re-run crossed the line again at the same tick (the flow entered Finishline at AI tick 14186 as the server's
  did), the session's checks after it all matched (1 bad: the forced one), standings agree, ends together at 14591,
  the results and the way back to the menus as without the desync. Its finish window first differed (the hash file's
  abandoned lines, §18.2); FL3, the same on the final build: back to 13920 again, RECONNECTED after 368 ms, finish
  window identical for both clients. X2c's third desync is the same as a watcher (§18.4). The restore is correct
  there: nothing outside the set holds the finish (race.cpp's `atFinish` and the results gate's finish tick go with
  the snapshot; spectate.cpp keeps its finish tick by first run, and the re-run reaches it at the same tick).
- **Once the flow is at Finishline** the ring ends at the next frame (`Eligible`: the replay leaves recording, state
  13), so no point and no snapshot can be put back; the restore is refused ("no snapshot restore: the ring is off")
  and the race reloads, as before N4. FL1 (`f+40`): finish 14151, Finishline at 14184, the ring ended at 14185, the
  desync seen at 14220: the reload, and the server ended the race during it ("the server has ended the race (we were
  resynchronising): leaving"): that client saw no results. Not new (a reload at the end of a race always ran past
  it), but now the only slow case left. A later round could skip the reload there (the client's race is over; the
  standings are the server's) instead of leaving; main's call. *Round N5 does (§20.1): no reload past the line.*

### 18.4 The gate (X2c: fork 47fe02c8 + N4 + N4B, `SSX3_NET_DESYNC=6000,10800,f+1`, frame dumps every 60 frames)

  | desync at | recovery (N4B) | RECONNECTING... up | frames not shown | §14.5's reload |
  |---|---|---|---|---|
  | tick 6000 | back to the snapshot of 5820 (0.39 ms), 19 sounds stopped | 360 ms | 205 | 21.8 s |
  | tick 10800 (the second: it watches) | back to 10620 (0.47 ms), 9 sounds stopped | 208 ms | 2 | 31.8 s |
  | f+1 = 13053 (a watcher, past its finish at 13052) | back to 13020, before the finish | 708 ms | 103 | - |

- 3 bad hashes, the three forced; none after a recovery (the session's checks cover every tick since the one before,
  §12.3); the bot 0 of 487. The finish window identical for both clients (the user's file: 768 "c" lines, the
  re-runs'), ends together at 14636, standings agree, secure. Peak working set: server 45.0 MB, user 319.3 MB
  (§14.6's GX: 304.8; three snapshots of 2-3.5 MB and the seam's log of 128 KB), bot 214.9 MB.
- One notice per desync: no "catching up to watch" line at all (X2a, N4's build: 26), and none blinks between a
  watcher's restore and its catch-up.
- **A desync before the first snapshot** (D0, `SSX3_NET_DESYNC=10,4000`, fork 47fe02c8 + N4 + N4B before the hash
  file's "c" lines): seen at tick 127, no snapshot yet, so the reload (8.8 s); the snapshots start again after it
  (the reload's fast-forward keeps none: "no point of AI tick + 1", its frames take no points); the second at 4000:
  back to 3900, RECONNECTED after 136 ms as a watcher. 2 bad (the forced), the bot 0.

### 18.5 The watcher's flicker

N4's X1 showed "RECONNECTING... (catching up to watch)" for about 7 ms every 60 or 120 ticks once the client
watched (52 times); X2a (N4's build, conditioner on) did it 26 times. No landed round caused it:
- **The rule** (session.cpp `CliRate`): a watcher aims `kNetSpectateLag` (180) ticks behind the server; within 30
  ticks of that aim it corrects by at most 5% (rate 1.05), beyond 30 it fast-forwards (rate 1 + d / 8, at least
  4.75), and Reconnect showed the notice whenever a watcher fast-forwarded (rate > 1.5).
- **The trigger** is the gates' frame dumps (`SSX3_FRAME_EVERY=60`: a window read-back and a PNG every 60 frames):
  each costs the client a few ticks, more than 1.05 wins back in a second, so a watcher that reached its aim at 30
  ticks behind stays there and every dump pushes it past 30 for a frame or two. The notices are phase-locked to the
  dumps (X2a: every one at tick 38-40 mod 60). N4's D1 / D2 (no dumps) had none; §14.6's GX took fewer dumps. The
  same run on N3E's own exe (F0: fork 36c2cf94 + N3E, `FE=60`, a watcher from tick 1723) shows it 65 times, at
  ticks 0-4 mod 60, rate 1.050 throughout. A player PC slower than real time, or hitching, would show it the same way.
- **The fix** (netgame.cpp `Reconnect`): "catching up to watch" is the catch-up to the aim after the client began
  watching or resynchronised (until the session's `caughtUp`), and a notice already up stays through it (no
  RECONNECTED for the frame between a restore and the catch-up's first tick, seen in X2b). Later fast stretches are a
  hitch's catch-up as a player's are: no notice, one picture in 16 drawn while they last.

### 18.6 The other gates (the final tree: fork 47fe02c8 + N4 + N4B; delivered on 8c2bbe8d, whose R2G is pc/tracks only)

- The sync test (Linux -O2, K = 8, `SSX3_SYNCTEST_WRONG=2`, retail Snow Jam to the race's end): 0 failures over
  10,723 rollbacks (89,358 ticks re-simulated); the results gate released in 1 first-run frame.
- classic_check identical at -O0 and -O2 (Linux: 3000 race ticks, up to 6 riders each).
- The Linux build (-O0, -O2) and the Windows -O2 build link; trap_check 0 (all three), odr_check 0 outside the
  baseline (4 of 4; 5 of 9), cc_check 0 fatal, override_check 0 findings (86 hooks), pun_check 91 283 55 0 1 (the
  fork's), the determinism audit OK (Linux, win32); elf_check: retail checksum, hybrid byte-identical.
- Buffers: the seam's start log (128 KB) is allocated at the first start; the snapshots' copies are on the heap
  (N4); the snapshots' pads stay in the rollback's state (8 x 4 KB).

## 19. Load progress, the load deadline and late joins (protocol 5; round H3, 2026-12-06)

The hub's loading screen (pc/hub/hubload.cpp, UX4's cards) shows every rider's load and the AUTO countdown
(HUB.md §2.2). Round H3 carries them through the race server. `kNetProtocolVersion` is 5 (N4's recovery, §18,
needed no message; the next new message is id 13).

| Message | Way | Body | When |
|---|---|---|---|
| `kNetMsgLoading` (11) | client -> server | 1 byte: the load's percent, 0 .. 100 | every 250 ms from ACCEPT until the client races (the percent the loading screen draws: `SSXApp->LoadTimer.loadpercent`, given by `PcNetLoadProgress` each drawn frame; nothing is sent before the first) |
| `kNetMsgLoadState` (12) | server -> client | numSlots, a byte per slot (0 .. 100; 101 ready; 0xFE AUTO: the bot took the slot at the deadline; 0xFF no player), u16 the ms left before the deadline (0xFFFF none) | every 250 ms to each client that is not racing yet |
| `kNetMsgStart` | server -> client | + 1 byte `late` | 1: the race started without this client (below) |

`PcNetReadHead` takes the types up to `kNetMsgLoadState`: a new message type raises that bound (before H3 it stopped
at `kNetMsgDesync`, and the first build's load messages were dropped as junk). nettest's codec checks cover the three
(`start's late byte`, `loading round trip`, `load state round trip`); sectest's fuzz seeds include both new messages.
`PcNetLoadState` (pc/net/nethub.h) hands the last LoadState, its deadline less the time since it came, and the ping to
the loading screen; `PcHubLoadSetSlot` / `PcHubLoadSetDeadline` take them.

**The deadline.** `SSX3_NET_LOAD_WAIT=MS` on the server (the stub passes `--load-wait`, 20000 by default; 0 or unset:
none, the .bat flows as before). The first human slot that is ready arms it. The server starts at its barrier when
every slot is ready, or at the deadline (`[net] server: the load deadline (the late slots start on the bot)`). Each
slot not ready then is marked late and goes to the bot from tick 0 (`BotTakes`: "not loaded at the deadline", "no
player at the deadline"); its LoadState byte is AUTO. A late client still loading gets START with `late` 1 once it
reaches its barrier and catches up as a rejoin does (`kNetCtrlCatchUp` from tick 0: N3's fast-forward), then takes
the slot back from the bot. A connect to a slot that had no player at the deadline is let in (a secure connect whose
token names that slot) as a late join. Open: the deadline arms only at the first ready player, so a race that no one
connects to waits (the service is to end it). *Round N5: the load cap (§20.2).*

## 20. A desync after the finish line, a race nobody readies, pc/net's buffers on the heap (round N5, 2026-12-06)

### 20.1 A desync after the finish line's flow: no reload

§18.3's last case: once the game flow is at Finishline the rollback ring has ended, no snapshot can be put back, and
the race was reloaded; the server ended the race during the reload and the client left with no results (FL1). The
local rider has finished there and only watches, so nothing needs the server's state back:
- **The mark.** pc/net/race.cpp `PcRaceAtFinishLine` (the flow at Finishline, until the next load); at the first
  frame it holds, netgame.cpp tells the session (`PcNetClientFinished`; log: "the game flow is at the finish line at
  race tick T: a desync from here is not recovered").
- **The desync** is reported as before (the server's answer, its log; its bot takes the slot, which has finished),
  then `PcNetClientWatchOn`: no reload and no snapshot; the client watches on (no input sent, the server's frames for
  every slot, `kNetCtrlWatch` without the catch-up to the watcher's lag), its hashes no longer compared (the state is
  known to differ from there), no RECONNECTING... notice. It shows the race as it has it to its own race's end, then
  ends the session as every client does there (§13: `ClientDone`), shows its results and goes back to the menus or
  the hub. The standings that count are the server's (the hub's results come from them); the client's own may differ
  only where the desync moved something.
- **Between the local finish and that frame** (the results gate's 32 ticks) the restore from a snapshot before the
  finish stays (§18.3, FL2 / FL3); if it is refused there (no snapshot), the client watches on as well (its rider has
  finished: netgame.cpp's reload branch) instead of the reload.
- **A hub race** cannot be reloaded at all (found in this round): the real front end starts a race only through the
  hub's hand-off (pc/hub/hubrace.cpp `PcRaceFrontEndSubmit`, `StartGameModule`), so the reload's `PcRaceLoad` was
  never started, the hub's return (`hub_return`) took the screen and reset the hub session, the race session sat
  silent, and the race's end then closed the game (`exit(0)`); the next race.ready was refused ("a session runs").
  Now a hub race with no snapshot to go back to (a desync before the first snapshot, `SSX3_NET_SNAPS=0`, or a re-run
  that desynchronised again) ends its session as the pause menu's Quit does (the goodbye: the server's bot rides on)
  and leaves for the hub, whose **Rejoin Race** (round H3) is the reload's way: the same slot, a catch-up from tick 0.
  The .bat races (the debug front end) reload as before.
- `SSX3_NET_DESYNC` in a hub process: an entry that fired is its first race's (the next race runs clean), and `f+N`
  counts from each race's own finish.

### 20.2 The load cap: a race nobody readies

§19's deadline arms at the first ready player. The server now also has a **load cap** (`SSX3_NET_LOAD_CAP=MS`; unset:
3 times `SSX3_NET_LOAD_WAIT`, so 60 s for the stub's 20 s; none without a load wait, as the .bat races and the tests
run), counted from the server's open. When it falls with no slot ready:
- **some player is connected** (loading, or stuck in its load): the race starts on the bot, every slot late (§19's
  AUTO), and each client joins when it reaches its barrier (START `late`, the catch-up from tick 0, the handover).
  Log: "the load cap (MS ms): no player is ready (N connected): the race starts on the bot, each player joins when
  loaded".
- **no player is in the race** (none connected, or all gone: a goodbye, silence, the 30 s time-out before the start):
  the race is called off: "the load cap (MS ms): no player is in the race: it is called off", and the server exits
  with code 5 (`kExitCalledOff`) and no standings. The stub sees its server's exit without standings: the race is over
  with no results (race.results with no riders; a lobby opens again, no Race Again vote); Rejoin Race answers "That
  race is over"; a client that tries to connect late gets H3's "no reply from the race server" popup.
- The loading screen's countdown stays the first-ready deadline's (§19): the cap is a backstop, not shown.
- A test: `SSX3_NET_READY_HOLD=MS` holds a client's READY until MS after its load began (a client stuck loading).

### 20.3 pc/net's static buffers over 64 KB on the heap

B2's rule (docs/port/BOOT.md "Memory layout": host buffers over 64 KB on the heap, allocated at first use, unless the
game stores their address or the rollback set must hold them). pc/net's, each checked:

| Buffer | Size | Now | Why it may move |
|---|---|---|---|
| race.cpp `sBootProfiles`, `sOwnProfiles`, `sRaceProfiles`, `sTickOwnProfiles` | 4 x 116 KB | `Table()`: malloc'd at each one's first copy | bytes copied into and out of `cBELibrary_profileLib`; the game never holds their address |
| race.cpp `State::in`, `State::pads` (the inputs' timeline, the rebuilt pads) | 404 KB | `Rings`, malloc'd at the first `PcRaceLoad` (zeroed at each) | entries are copied out (`*pad = ...`); no address leaves race.cpp |
| rollback.cpp `sRollback::rec` (the frame records) | 216 KB | calloc'd by `Init` when rollback turns on | the ring's own bookkeeping |
| nettest.cpp (round N5's new unit checks: a server and a client) | over 64 KB | calloc'd in the test | test only |

None is in the rollback set: pc/ objects link between the data marks' B and C (host_build.py `with_marks`: the set
is the game's own .data / .bss in [A, B) and [C, D)); checked on the -O0 image (the tables at 0x9b4480 .. 0xa29e7c,
between GameMarkB_bss 0x8acbd0 and GameMarkC_bss 0xb4f59c). Left static: netgame.cpp `sChain` (33 KB), rollback.cpp's
`s` (43 KB with the snapshots' 8 x 4 KB pads), all under 64 KB.

layout_check (d8f90b85, then with N5): pc/ static data 2,404 KB -> 1,318 KB on every build (pc/net/race.cpp 899 ->
29 KB, rollback.cpp 259 -> 43 KB); the room below the arena: Linux -O0 8,368 -> 9,452 KB, Linux -O2 10,268 -> 11,352
KB, Windows -O2 10,148 -> 11,232 KB.

### 20.4 Gates (Windows -O2, hidden, loopback, Snow Jam; fork d8f90b85 + N5)

| Gate | Set-up | Result |
|---|---|---|
| FL4 | loopback, 2 humans + 4 AI, the user's conditioner lat 25 / jit 5 / loss 1, `SSX3_NET_DESYNC=f+40`, `--results 10` (§18.3's FL1) | finish 14151, the finish line's flow 14186, the rider moved at 14191, the desync seen at 14220: not recovered, no RECONNECTING...; the server's answer, its bot on the finished slot from 14225; ends together at 14591, standings agree, the results (the time-out) and back to the menus. 1 bad hash (the forced); the user's finish window differs (the state it kept), the bot's identical |
| HD | hub lobby, 2 humans, 2 races, djill `SSX3_NET_DESYNC=f+40` | race 1: finish 15036, the line's flow 15071, the desync seen at 15090: not recovered; djill's results, back to the lobby, race.results (6 riders); its standings line equal to the server's. Race 2: no desync (a fired entry is the first race's), 487 hashes, 0 bad on both; exit 0 |
| NC | hub lobby, 2 humans, `SSX3_NET_LOAD_CAP=20000` (stub `--server-env`), both `SSX3_HUB_TEST_HOLD=45000` (no connect) | at 20 s: "no player is in the race: it is called off", exit 5; the stub: "the race is over; standings: none"; both hubs get race.results with 0 riders; their late connects (45 s): "Could not reach the race server" |
| NR | as NC, both `SSX3_NET_READY_HOLD=40000` (connected, READY held) | at 20 s: "no player is ready (2 connected): the race starts on the bot"; both join late (1,223 ticks caught up in 0.72 s, the handover at 1253 / 1254), 496 hashes, 0 bad each; both AUTO in the standings; back to the lobby |
| HR | hub lobby, the guest `SSX3_NET_SNAPS=0 SSX3_NET_DESYNC=3000`, the build before the hub's leave | the defect of §20.1: "the race is reloaded", the race aborted, the hub's return ("back from race 1: the lobby"), no reload started, the session left open |
| HR2 | as HR, the final build | "no snapshot to resynchronise from in a hub race: we leave it for the hub", the goodbye (the server's bot rides the slot, AUTO in the standings), the race aborted, back to the lobby; the host's race ran to its end (432 hashes, 0 bad), back to the lobby; exit 0 both. The test's `rejoin` step never came: the hub asks for /v1/me only while it is unknown (pc/hub hubplay.cpp, hubpages.cpp), so its `active_race` stays stale after an in-process leave and Rejoin Race is not offered until the hub fetches it again (open, pc/hub) |
| G2 | loopback, 2 humans + 4 AI, the server's conditioner lat 50 / jit 10 / loss 2, `--results 10` | 486 hashes each, 0 bad; ends together at 14591; finish windows identical; standings agree; the results and back to the menus on both. Peak working set: server 44.9, user 298.8, bot 213.9 MB |
| G6 | loopback, 6 humans, as G2 | 524 hashes each, 0 bad on all six; ends together at 15741; finish windows identical; standings agree. Peak working set: user 303.9, bots 218 MB |

Other gates (the final tree): the sync test (Linux -O2, K = 8, `SSX3_SYNCTEST_WRONG=2`, retail Snow Jam to the race's
end) 0 failures over 10,723 rollbacks (89,358 ticks re-simulated), the results gate released in 1 frame;
classic_check identical at -O0 and -O2 (3000 race ticks); net_selftest Linux and Windows PASSED (with the new unit
checks: the cap's due test, the present slots, a watch-on ignoring a later loss of sync); trap_check 0 (three builds),
odr_check 0 outside the baseline, cc_check 0 fatal, override_check 0 findings (89 hooks), pun_check 91 283 55 0 1 (the
fork's), the determinism audit OK (Linux, win32); elf_check: retail checksum, hybrid byte-identical. No protocol
change: protocol 5 stays (the watch-on needs no message; the cap's AUTO start is H3's START `late`).

### 20.5 Open

- **Rejoin after a leave in the same process** (pc/hub): the hub asks for /v1/me only while it is unknown, so after
  §20.1's leave (or the pause menu's Quit) its `active_race` is stale and Rejoin Race is not offered until it is
  fetched again (HR2's `rejoin` step never came). A hub round: refresh /v1/me at the hub's return (or offer Rejoin from
  the lobby page), or rejoin by itself after a desync's leave. *Round H6: every return from a race asks for /v1/me;
  Rejoin Race on Play and in the lobby (HUB.md §18.1).*
- **A called-off race's popup**: a client whose connect comes after the call-off sees "Could not reach the race
  server ... the race goes on without this client (AUTO)"; the race.results with no riders that came first could
  cancel the hand-off and say the race was called off (pc/hub). *Round H6: done; race.results carries `outcome`
  (HUB.md §18.2).*
- The .bat races (the debug front end) still reload; when their server ends the race during a reload, that client
  leaves with no results (§18.3), as before: only the debug flow.
- The client's own results after a watch-on show its state, which the desync moved (the user's finish window
  differs from the server's); the standings were equal in FL4 and HD, and the hub's results are the server's.

## 21. A save's career in the online races: the desync at race tick 240 (protocol 6; round N6, 2026-12-06)

### 21.1 The report

The user's hub Quick Match (PLAYTEST.md (private notes) §26; `play\ssx3_hub.bat 2`, the scripted partner) dropped to the hub a couple of
seconds into every race: "DESYNC at tick 240", groups `077d004010040100` (bits: riders 0-4's `rel`, rider 5's `pos`,
`mat`, `vel`, `slew`, `motion`, `ground`, `path`, `rel`; `rand.*` equal: AI rider 5 rode elsewhere), the resync from
the snapshot of tick 120 re-ran into the same desync, and with no older snapshot the hub race left for the hub
(§20.1). Their Rejoin (a late join at server tick 2392) desynced at 270 and left again. The partner (a fresh save,
the scratch settings) never desynced; hub_check's pc profile (their settings, no save) had passed.

### 21.2 The cause: the boot's autoload comes before the profiles' copy

With a memory card that holds a save, the front end's boot autoload reads SET0001 and GAM0001
(`cBESaveInterface::loadSaveGame`, `loadSaveProfile`) **before** the first `cSSXApp::startFELoad`. Round H2 (HUB.md
§14.3 item 7) copied "the boot's profiles" there (hook `race_boot`), assuming no save could be loaded yet: so the
copy held the player's career profile 0, and every descriptor race put it in `cBELibrary_profileLib` (RACE.md §3, the
boot's profiles). Stats are forced to the maximum in online races, but the records' other fields (the relations and
aggression `cBEAggressionInterface` reads) were the career's on that machine only, and AI rider 5 chose another line.
The tells: the pin's log line (fnv 55043dd4 against the partner's a01b1569) and "the profiles' own points" 700 against
350. Reproduced on Linux with a scratch copy of the save (server, client with it, bot): DESYNC at 240, the same
groups. The settings were not involved (the fixed build races clean with the user's settings.ini and save).

### 21.3 The fix: the copy before any save's load, and a guard

- **Hook `race_save_load`** (src/be/beintsavefile.cpp: `cBESaveInterface::loadSaveGame` and `loadSaveProfile`, a
  host-only `PC_HOOK` line each, `#include "pc_hook.h"` as in 43 other src files; pc/hooks.tsv): `PinBootProfiles`
  runs before the first save's load, so every machine holds the game's own profiles and rules, with or without a save.
  The pin's order is now: the first save's load, else the first front end's start (`race_boot`), else the debug front
  end's first frame. Log: `the boot's profiles and rules copied at the first save's load (fnv ..., rules ...; the
  race tables H, profile 0's points 350)`.
- **The race tables' hash** (`PcRaceTablesHash`, pc/net/race.cpp): FNV-1a over the copied profiles, each record less
  its `mpBoltsMap` pointer (a host address: the old fnv differs between the server and the clients), then My Rules.
  Every process logs it at the pin: the servers, the hub clients and the .bat clients agree (6cc49802 in every gate
  here, Linux and Windows).
- **Protocol 6:** CONNECT carries the client's `tablesHash`; a server whose own differs refuses the connect with
  `kNetRejectTables` (7), and REJECT carries the server's. The client's message: "refused: this game's race tables
  (the character profiles and rules every online race starts from) differ from the server's (server X, this one Y)".
  A future leak of local state into the tables now refuses the race with that message instead of desyncing.
  Test knob: `SSX3_NET_TEST_TABLES=HEX` (the hash a client sends).
- **The test fixture:** `SSX3_NET_TABLES_DUMP=FILE` writes profile 0's ten records at the pin;
  tools/online/save_fixture.py makes a career save from them (GAM0001 in `generateSaveProfile`'s layout, every
  attribute raised: profile 0's points 350 -> 700; MEM_crc16: CRC-16 polynomial 0xA001, seed 0xFBEA, checked against
  saves the game wrote). The folder also needs an `icon.sys` (any contents, even empty) and an `ssx1.ico` of the
  game's 73,144 bytes (zeros will do): without either the autoload skips the save (`SSX3_MC_LOG=1` runs).
  hub_check.sh `--save fixture` boots once for the dump and starts the client "you" from that save; `--save DIR` from
  a copy of a save folder (mc0/ and pc/, without a stale race's resume token). Every hub_check run now also fails on
  a desync, a refused connect, or race tables that differ between its logs.

### 21.4 Late joins (Rejoin): no snapshot during the catch-up

A late joiner (Rejoin, a restarted process) re-simulates the race from tick 0 to the server's (§19; about 380 ticks a
second). Those frames take no rollback point (`CatchingUp`, pc/net/rollback.cpp: a rollback could not reach them),
so `PcRollbackSnapKeep` finds no point of the tick after a matched hash ("no point of AI tick + 1 in the ring") until
the catch-up has ended and the next snapshot is due (`SSX3_NET_SNAP_EVERY`, 5 s). A desync during the catch-up or in
the 5 s after it has nothing to go back to: a hub race leaves for the hub (§20.1), a .bat race reloads. The user's
Rejoin desynced at 270 for §21.2's cause, which is gone: with the fix the catch-up runs clean (§21.5, J1 and the
Windows Rejoin).

Not done: points at the snapshot cadence inside the catch-up. A lean point (round N3D) is a self-contained copy of
about 4 MB, so the copies would be cheap, but the catch-up's frames are written off as rollback targets
(`Rec(f).valid` cleared, the worker's copy skipped at the main wait), and valid points between them, the restore of
one (`PcRollbackSnapRestore`, then `PcNetClientRestartAt` inside a catch-up) and the rollbacks around them would need
their own coverage: a desync injected during the catch-up (`SSX3_NET_DESYNC`) and the sync test over a catch-up. The
server's own state cannot be sent instead (NR2 F: the state is not portable between the Linux server and a Windows
client). A later round, if Rejoin desyncs show up again.

### 21.5 Gates (fork 777764ca + N6 for R1 to PF, then bc891295 + N6; -O2, hidden, loopback, Snow Jam)

| Gate | Set-up | Result |
|---|---|---|
| R1 | Linux, the build before the fix: server, a client with a scratch copy of the user's save, a bot | DESYNC at 240, groups `077d004010040100` (the user's), profile 0's points 700 against 350 |
| R2 | Linux, the fix, the same with the user's settings.ini too, to the finish | 0 desyncs; 457 hashes each, 0 bad; standings agree; "copied at the first save's load", the race tables 6cc49802 in all three |
| J1 | Linux, R2's set-up, the client exits at race tick 2400 without a goodbye (`SSX3_NET_EXIT_AT`) and a new process rejoins its slot (`SSX3_NET_RESUME`) | caught up to tick 3992 in 10.5 s; 505 hashes, 0 bad, 0 desyncs; standings agree in all three |
| RF | Linux, a client with `SSX3_NET_TEST_TABLES=deadbeef` | server: "refused ... (reason 7: other race tables)"; client: "refused: this game's race tables ... (server 6cc49802, this one deadbeef)", exit 3 |
| PF | Linux, the build before the fix, save_fixture.py's save | the fixture loads: profile 0's points 700 in the client's race, fnv d4168269 against the bot's a01b1569 (no desync in 150 s: only the attributes differ, and online races force them to the maximum) |
| HU | Windows, hub_check with the user's settings.ini and a copy of their save (`--profile FILE --save DIR`) | every milestone (sign-in, Quick Match, race 1 to its end at tick 15725, the vote, race 2 under way); 524 hashes, 0 bad, 0 desyncs; "copied at the first save's load"; the race tables 6cc49802 in all 5 logs; pc/ui drawn |
| HF | Windows, hub_check `--save fixture` (default settings) | the fixture made (350 -> 700) and loaded at boot; every milestone; 542 hashes, 0 bad, 0 desyncs; tables equal in 5 logs |
| HD | Windows, hub_check default and pc profiles (fresh saves) | every milestone in both; 523 / 499 hashes, 0 bad, 0 desyncs; tables equal; pc/ui drawn |
| G2 | Windows, loopback_race.sh, 2 humans + 4 AI, `--results 10` | 486 hashes each, 0 bad; ends together at 14591; standings agree; secure |

HU, HF and HD ended "hub_check: FAIL" only from this round's new refusal check, which matched the session's counters
line ("refused: bad token 0"); the check now skips it, and on the saved logs it passes them and still catches RF's
refusal. Other gates: the sync test (Linux -O2, K = 8, `SSX3_SYNCTEST_WRONG=2`, retail Snow Jam to the race's end) 0
failures over 15,030 rollbacks, the results gate released in 1 frame; classic_check identical at -O0 and -O2 (3000
race ticks; -O2 again on bc891295 and 23addb03); net_selftest Linux and Windows PASSED; trap_check 0 (Linux, win32),
odr_check 0 outside the baseline, override_check 0 findings (95 hooks), cc_check 0 fatal, pun_check 91 283 55 0 1,
the determinism audit OK (Linux, win32), layout_check (the image 11.7 MB below the arena) on 23addb03 + N6 too;
elf_check: retail checksum, hybrid byte-identical. Not run: the 6-human loopback and the hub_check reruns on
23addb03 (H4C): the Windows disk filled up during them (C: at 100%; the user run's client log stopped mid-race
while its server ran race 1 to the end).

### 21.6 Open

- **The user's retry** (PLAYTEST.md (private notes) §26): Quick Match and Rejoin with their own save and settings on their PC.
- **Points during a late joiner's catch-up** (§21.4): not done; a desync in a Rejoin's catch-up still leaves for the
  hub.
- **Other local state in the simulation:** this round's evidence is the user's save and settings.ini (a clean race to
  the finish with both, Linux and Windows); no audit of every save field or setting was made. The tables' hash covers
  the profiles and My Rules only: a leak elsewhere would still show as a desync, not a refusal.
- **The fixture's reach:** save_fixture.py raises the attributes only, which online races force to the maximum, so a
  build before the fix shows the leak in its tables (the hash, profile 0's points) but rode PF's 150 s without a
  desync; the refusal (or hub_check's tables check) is what catches a regression with it.

## 22. Six humans: the start's points and boost, the results' replay, the results' marks (round N7, 2026-12-06)

### 22.1 The report

The user's 6-human hub race (PLAYTEST.md (private notes) §27; `play\ssx3_hub.bat 6`, five scripted lobby partners, Gravitude; the
user in slot 5): at the countdown the HUD read 84,215,045 points and a full boost meter; after the finish, spectating
showed other riders with such scores too; the results' replay followed the human's rider with no inputs, not the run
they rode; the results highlighted two other players' rows (slots 0 and 1) and showed no medals. The race itself was in
sync (536 hashes checked, 0 bad, in the play-test log; the standings agreed).

### 22.2 The cause: the bragging rights' two records

`cAI::InitPlayers` applies the custom rules to each human, `cAI::applyPlayerRulesCustom(player, i)`, which reads the
human's record of `cBERules::mRules.Bragging` (the 2-player split screen's handicaps: a flags word, StartingPoints,
HeadStartSecs; include/be/beintoption.h). There are two records, the PS2's two humans; humans 2-5 of a descriptor race
(online N2) read past the table: record 2 is My Rules' two words and the first bytes of the next global,
`cBELibrary::statDefault` (each character's 15-byte record: its id, seven start levels, seven maxima), records 3-5 are
statDefault's bytes 4-39. Measured on Linux (gate B6 below: the build before the fix with this round's log, 6 humans):

| Slot | Record bytes | Flags | Start points (`setInitialPointsTotal`) | Start handicap |
|---|---|---|---|---|
| 2 | My Rules, statDefault 0-3 | My Rules' (0) | My Rules' AI head start (0) | -84,215,040 (0x05050500: character 0's id, three start levels of 5) |
| 3 | statDefault 4-15 | 0x05050505: fast recovery, half points | 185,273,099 (0x0B0B0B0B: four maxima of 11) | -17,500,939 |
| 4 | statDefault 16-27 | 0x05050505: the same | 184,878,341 (0x0B050505) | -185,273,099 |
| 5 | statDefault 28-39 | 0x05020B0B: fast recovery, Level1Character, **StartFullBoost** | **84,215,045** (0x05050505) | -185,271,557 |

Slot 5's are the user's HUD at the countdown: 84,215,045 points and a full meter (`mBoostMeterStart` 1). The
handicaps are negative, so no rider was held at the start. statDefault is the disc's, the same on every machine, and
the stats pin of online races (§15) writes the working table, not it: every client and the server computed the same
values, the race stayed in sync and every machine showed them (spectating: the play-test report on riders 2 and 3 are Partner2
and Partner3, slots 3 and 4 of their race; the user was slot 5). Humans 0 and 1 read their real records, zeros in every online race (the race tables are
the boot's, §21).

### 22.3 The fix: no handicap past the two records

Hook `race_player_rules` (src/ai/ai.cpp, `cAI::applyPlayerRulesCustom`'s entry, a host-only `PC_HOOK_HANDLED` line;
pc/net/race.cpp): for a human past the two records the rules are applied with a record of zeros (no handicap, as
records 0 and 1 of every online race), the global rules (My Rules: unlimited boost, no Ubers, the boost source) as the
game applies them; humans 0 and 1 keep the game's code. Logged once per race with 3 humans or more:
"rules: human 2 and on, past the 2 bragging-rights records, get none (records 0 and 1: flags 0 0, points 0 0, head
starts 0 0; My Rules 0)". Every process
now logs each rider's points, boost meter and start handicap at the countdown and the race's end ("points / boost /
start handicap (the countdown): r0 0 / 0.00 / 0; ..."), simulation state the machines' logs compare (hub_check does).
Not a raised limit: the records stay two (their layout is the save's and My Rules'); a human past them has none.

### 22.4 The results' replay: every human's commands

The post-race replay re-simulates the race from its frames with each human's recorded commands (RACE.md §12, round G2):
`cPlayer::getControlCmd` records the command into the player's `cReplayCache` while recording and replaces it with the
recorded one during playback (`cReplayCache::updateControlCmd`). A player gets its cache in its constructor
(`cReplay::addCache`), and the replay has two (`cReplay::InputCache[2]`): humans 2-5 had none, so in the replay they
rode from their live pads: the remote humans' released (the session over), the local one's the menu presses. The
human's rider (slot 5) no inputs; slots 0 and 1 replayed theirs.

- **Caches for every human** (`race_players`, pc/net/race.cpp `AddReplayCaches`): a human without one gets a cache made
  as addCache makes it (the game's heap, tag "ReplayCache", its 0x8000-byte command buffer: about 4,096 command runs,
  as the PS2's two), the same on every machine; it records and plays back through `cPlayer::ReplayCache` as the game's
  two do. Its cursors and buffer are in the arena, so rollbacks restore them with the game.
- **Seeks** (`replay_caches_move`: `cReplay::rewind`, `lastFrame`, `stepFrame`, `rewindFrame`, after the game moves its
  two caches to `PlaybackTick`): the others move with them.
- **Freed** with the player (`replay_cache_remove`, `cPlayer::~cPlayer`, before the game's `removeCache`, which knows
  its two only).
- Not done: a replay saved to the memory card keeps the game's two caches (`cReplay_writeInput`); online results offer
  no save.
- **Checked** with the replay's pads left alone (§22.6 B3 and T3: a scratch test switch; the scripted pads of the
  other runs replay their script, so they cannot tell): before the fix human 2 stays at the gate in the replay and the
  others leave the race on meeting it; with the fix every human rides its race again.

### 22.5 The results: the local human's row, every human's medal

`cOVState_FINAL_STANDINGS` (src/fe/fepopupmisc.cpp) is the split screen's: `onGainFocus` pulses the rows of humans 1
and 2 (`cBENewPlayerInterface::getHumanRider` 0 and 1, both at the screen; `@TextPulseWhiteOrange`), and
`onGainTransition` shows the medal of each of those two placed in the first three (one gold, one silver and one bronze
icon, by rows 1-3) in a final heat (`iHeatNum` 3, a Multi Play race's) or a challenge; in Multi Play's trick events
the better human's alone. A descriptor race's humans 1 and 2 are slots 0 and 1, whoever plays here: the user's rows 4
and 5, and no medal since neither was in the first three.
- **The highlight** (`net_results_highlight`, onGainFocus before its fades): in a descriptor race's results the local
  human's row pulses, its alone (the one human at this screen); where the game marks none (Multi Play's trick events)
  none. Log: "results: the local human's row marked: P6, row 1".
- **The medals** (`net_results_medals`, after the game's medals, before `freestyle_results_medal`): the game's rule
  for every human: each human placed in the first three gets its icon (an AI rider's place none); in trick events the
  best human's alone, none on a tie; outside the game's cases (another heat) as the game left them. Log: "results:
  medals (every human's): P1 gold, P3 silver, P6 bronze".
- 1 and 2 humans: the same rule; the solo and split-screen results are unchanged (the hooks act only in a descriptor
  race's results).

### 22.6 Gates (fork 9a3c997b + N7; -O2 unless marked, hidden, loopback)

Linux runs: tools of this round's scratch (a server and N clients on the loopback, plain UDP, Snow Jam, N humans +
6 - N AI, every human the scripted ride of loopback_race.sh, `SSX3_TICK_LOG=60`, the results for 120 s or 60 s). The
replay check compares each client's tick lines after "race 1 over" (the results' replay) with the server's race,
line by line where both logged the same race and AI tick (the replay's positions, every rider). A scripted pad
(`SSX3_NET_PAD`) restarts its script when the race tick goes back (pc/net/netgame.cpp `ScriptedPad`), so in the
replay a client's own pad plays its race again: L6 and L3 alone cannot tell a human's recorded commands from its pad.
T3 and B3 take the pad away: a scratch-only test switch (`SSX3_N7_TEST_HANDS_OFF`, not in the patch) gives neutral
input from the replay's start, as the user's hands-off pad, so only the recorded commands can ride the race again.

| Gate | Set-up | Result |
|---|---|---|
| B6 | Linux, the build before the fix with this round's points log only, 6 humans | slots 2-5 as §22.2's table (slot 5: 84,215,045 points, meter 1.00); 524 hashes each, 0 bad (in sync, as the user's); the replay: riders 2-5 apart from race tick 60 (445 units), riders 0 and 1 from 180 and 1,080 (the others' paths) |
| L6 | Linux, the fix, 6 humans | every rider 0 / 0.00 / 0 at the countdown and the race's end in all 7 logs; 524 hashes each, 0 bad; standings agree (7 logs); the replay equals the server's race for every rider on all six clients (116 lines, race ticks 60-6,960: max 0.000 units); medals P1 gold, P6 silver, P4 bronze (places 1-3); "the local human's row marked: P6, row 2"; exits 0 |
| H6 | Windows, tools/online/hub_check.sh `--humans 6` (new: you creates a lobby, Partner1-5 join it by its code, `start:6`), the fix, frames every 120 | PASS: sign-in, hub, the lobby's six riders, race 1, back from it; countdown 0 / 0.00 / 0 for every rider, the same in 7 logs; the race's end the same in every log; 545 hashes each, 0 bad, desyncs 0; "the local human's row marked: P1, row 6", medals P5 gold, P4 silver, P6 bronze; the race tables 6cc49802 on all 8; all exits 0. Frames: review/n7/ (the local row in white, the medals by rows 1-3) |
| Sync | the classic route (debug FE, Snow Jam, S0c pad script, lockstep), `SSX3_SYNCTEST=8`, a wrong input every 2nd rollback | 50,062 rollbacks through the finish (race tick 14,826), 0 failures |
| Classic | tools/port/classic_check.sh at -O2 and -O0 (Linux) | identical: 3,000 race ticks each, 0 logged by one run only |
| ELF | tools/elf_check.sh (scratch copy of the fork) | plain build checksum OK (77114dfd...); hybrid (14,735 matched functions from C) byte-identical |
| Static | override / trap / odr / cc / pun_check, layout_check, tools/port/determinism_audit.py | override 0 findings (26 overrides, 101 hooks); trap 0 on both builds; odr 0 outside the baseline; cc 0 fatal; pun 91 283 55 0 1 (the baseline's); layout ok; determinism OK, 0 findings on linux and win32 |
| L3 | Linux, the fix, 3 humans + 3 AI, results 120 s | countdown and the race's end 0 / 0.00 / 0 for every rider (4 logs alike); 490 hashes each, 0 bad; each client marks its own row (P1 row 5, P2 row 3, P3 row 6); medals P2 bronze (AI riders 1st and 2nd); the replay: the three humans and AI rider 3 equal to the server's race on all three clients (116 lines, race ticks 60-6,960), AI riders 4 and 5 apart from race tick 1,800 (8.8 and 64.1 units: §22.7) |
| W2 | Windows, tools/online/loopback_race.sh `--humans 2 --results 20` (secure, 65 ms) | exits 0; 486 hashes each, 0 bad; ends together at 14,591; standings agree; countdown and end 0 / 0.00 / 0; the user marks P1 (row 6), the bot P2 (row 4), each its own; no medals (humans 4th and 6th) |
| W6 | Windows, loopback_race.sh `--humans 6 --results 20` (secure, 65 ms) | all 7 exits 0; 524 hashes each, 0 bad; finishes 6; ends together at 15,741; standings agree; countdown and end 0 / 0.00 / 0 in all 7 logs; the rules and replay-cache lines on all 7; each client marks its own row (P1 row 1 .. P6 row 2); medals on all six: P1 gold, P6 silver, P4 bronze |
| B3 | Linux, the build before the fix (fork 9a3c997b + the points log + the test switch), 3 humans + 3 AI, hands-off replay pads | the replay leaves the race: human 2 (no cache) at race tick 60 (445 units: it stays at the gate), the others after meeting it (rider 1 at 180, AI 5 at 600, AI 4 at 780, rider 0 at 2,280, AI 3 at 2,700), on all three clients; human 2's start handicap -84,215,040 (the garbage of §22.2, no hold); 490 hashes each, 0 bad |
| T3 | Linux, the fix + the test switch, 3 humans + 3 AI, hands-off replay pads | every human equal to the server's race on all three clients (56 lines, race ticks 60-3,360, max 0.000), AI rider 3 too; AI riders 4 and 5 apart from 1,800 as in L3 (8.8 and 64.1 units: not the pads); 490 hashes each, 0 bad |

### 22.7 Open

- **The replay's buffer:** each human's cache holds 4,096 command runs (a run: one command for up to 4,095 ticks), the
  PS2's size for its two humans; a race with a real pad's dense analog input may fill it, and that rider's replay
  then leaves the race from there, as on the PS2. The buffer's fill was not measured: the scripted rides' replays
  matched for the whole time the results showed them; real pads are the user's next race (PLAYTEST.md (private notes) §27 step 3).
- **A saved replay** keeps the game's two caches (`cReplay_writeInput`); the online results offer no save.
- **Bragging rights online:** every human has none (no screen sets them for an online race); a later lobby option
  would need records for six (the save's two stay as they are).
- **The other humans' rows** are not marked in the results (the local one alone, as the 2003 network game marked
  its player); their slot colours (§17) could tint them later.
- **AI riders in a mixed race's replay (L3):** with 3 humans and 3 AI, every human and AI rider 3 replay their race
  exactly, but AI riders 4 and 5 leave it at race tick 1,800 (8.8 and 64.1 units, the same on all three clients),
  where the two meet on Snow Jam's course after race tick 1,740 (90 units apart). Round G2 measured equal replays with
  1 human + 5 AI in a local descriptor race (RACE.md §12); here the replay is a rollback client's against the server's
  race. N7 does not touch AI riders (its hooks act on humans past slot 1 and on the replay's caches), and the user's
  races have no AI; the cause (state the frames or the streams of G2 do not carry, touched when riders interact) is
  not looked for yet.
## 23. Nametags every picture; the lobby's looks in the race (protocol 7; round N8, 2026-12-06)

PLAYTEST.md (private notes) §28 (a 6-human race from the hub at fps = uncapped): the tags moved in steps: they update once a game tick (60 Hz) instead of following their riders every frame, and the race dropped the lobby's cosmetics

### 23.1 Nametags: why they stepped

The pacer (host/gfx/framepace.cpp; docs/port/FRAMERATE.md) draws pictures between two game ticks A and B at alpha:
view clip matrices, model matrices and skinned vertices are interpolated, immediate 3D draws re-projected (FX1); the 2D
is tick B's (FRAMERATE.md's table). The tags (`PcNetHudUnder`, pc/net/spectate.cpp; N3J-N3L) are 2D text, placed once
per tick from tick B's rider and camera. At uncapped fps a picture shows the rider at its in-between place and its tag
at B's: the tag stood still for the tick's pictures, then jumped (the user's ~1,100 fps: some 18 pictures per tick).

### 23.2 The world mark

- **Marking** (host/gfx/gfxdraw.h / .cpp): `GfxWorldMarkBegin(key, anchor, toLayout)` ... `GfxWorldMarkEnd()` around
  a tag's draws. Each 2D draw made in between carries an fx of the new kind `kGfxFxWorldMark` (`sGfxWorldMark`: the
  anchor, a world point; the matrix from world to the 640 x 480 2D layout; the layout's size). The key is the rider
  (`cRider*`). Only when the pacer keeps ticks (`GfxPaceKeep`): at fps = native and in classic nothing is added.
- **The tag's matrix** (spectate.cpp): the camera matrix the tag's own projection uses, with the same x / y scales
  (`kx`, `ky`) and the 480 / 448 step to the layout, so projecting the anchor through it gives the tag's place.
- **Pairing** (`matchImmediate`): a mark of tick B pairs with tick A's first mark of the same key when both are
  whole, the anchor moved at most `kMaxStep` (600 units) and the camera's eye neither jumped that far nor turned past
  `kMinCosTurn` (`MarkPairs`, the views' own cut test). Unpaired (a cut, a new tag): tick B's place, as before.
- **Moving** (`moveImmediate`): each vertex of a paired mark's draws moves by the anchor's place at alpha (the anchors
  and the matrices lerped, as the riders' matrices and the views' are) less its place at B, in clip units
  (`MarkShift`). Size, fade and text stay tick B's; at alpha 1 nothing moves. The tag is projected from the same
  anchor the tag code used (the rider's place + 150 up; in the race-prep scene its head bone + 30: N3K), so it moves
  with what the picture draws there.
- **Debug:** `SSX3_PACE_TRACE` lists each mark's first vertex per picture (`mKEY x y`, GS pixels).

### 23.3 Looks: why riders wore the default gear

The lobby shows each member's look (HUB.md §17.2: the stub's `looks`, the `look_profile` hook). The race descriptor
carried only each slot's character; at the load every machine copies the boot's profiles in (§21: the game's own
defaults), and a rider's gear is its record's shown bolts (`cBELibrary_profileLib[profile][character]`, profile = the
human id, 0 or 1; 2 for the computers): the starting gear, on every machine.

- **The descriptor** (pc/net/race.h / .cpp): `look <slot> <id> ...` lines (the bolt ids, at most `kPcRaceLookItems`
  = 64 per slot; `PcRaceDesc::look`, id + 1, 0-terminated). The stub writes one per human from its account's look of
  the assigned rider (HUB.md §20). Six looks take a descriptor of about 750 bytes to some 1,300, so
  `kPcRaceTextMax` and `kNetMaxDesc` are now 4,096.
- **Protocol 7** (pc/net/protocol.h / .cpp, session.cpp): the ACCEPT carries the descriptor in parts of
  `kNetDescPart` (1,000) bytes (`partOffset`, `partLen`; a part must start at a multiple of it and end within
  `descLen`, else the message is refused). The server sends every part for each CONNECT (the client repeats it every
  250 ms until accepted) and only the first as the keep-alive answer to READY. The client keeps the parts in a mask
  (`CliTakeAcceptPart`; another `descLen` starts again) and is accepted once it holds them all ("descriptor N bytes
  in K parts"). An exe of another protocol is refused at connect, as before (§12.3).
- **At the load** (`ApplyLooks`, race.cpp; **only with `SSX3_NET_LOOKS=1` for now**, on every machine: §23.5's crash):
  right after the boot's profiles are copied in, each slot with a look gets
  it built on its rider's record by the lobby's rule (`PcHubLookBuild`, pc/hub/hubscene.cpp: `buildBoltList`, the
  starting bolts, then `ShowBolt` per id: the equip rule and `MissingTextureBolt`). Two slots on one record (one
  profile, one character) keep the first slot's look (logged). The records come back after the race
  (`UnpinProfiles`). Logged per slot: `look: slot S (RIDER, profile P): N bolts (look L), R refused (first B); shown H
  of N` (L the ids' hash, as the lobby's scene logs it; H the hash of the outfit built, `PcHubLookShown`, which the
  scene logs now too).
- **The simulation:** gear carries no attributes (the stats are `LoadStats`', forced to the maximum online), only the
  parts and textures drawn; the records lie in the rollback's game data. Measured: a lockstep 6-human race with and
  without the six looks (Linux, the same seed and pads), state hashes identical for 3,600 ticks (all 64 groups); the
  sync test with the looks passes. So no look field reaches the simulation, and the tables' hash (§21, the boot's
  profiles) stays as it is: the looks come from the one descriptor every machine parses.

### 23.4 Gates
Windows -O2 hidden (D3D11, audio null) unless said; Snow Jam; "base" is the fork before N8 (9a3c997b), "N8" the
same plus this round (the last gates on 29889d72 + N8; rebased on N7, 69d813ec: classic -O2, the self-test and a
looks-on lockstep race again).

| Gate | Setup | Result |
|---|---|---|
| Tags in a race | offline 6-human race, lockstep, `SSX3_PACE_STRIP=1862:8` (8 pictures per tick, alpha 1/8 .. 1), window dumps of ticks 1862-1864 | base: each tag holds through a tick's 8 pictures, then jumps (RIDER6: 66.6, 66.6, ... then 48.9 px); N8: it moves 2.2 px a picture (83.0, 79.6, ... 66.6 at alpha 1, then 64.8 ...): tick B's place unchanged at alpha 1 |
| Tags in the race-prep scene (N3K's figures) | loopback, 2 humans, the user client rendered at fps uncapped, `SSX3_PACE_STRIP=600:8`, ticks 600-602 | the ALEX tag's x less its figure's hair's x over the 24 pictures: base a saw-tooth (-42 .. -32 each tick), N8 -34 to -36 throughout |
| fps = 60 | offline lockstep, 6 humans, frames 1500-2400 every 100th (tags shown) | native mode (one picture per tick: no ticks kept, so no marks): the 22 dumps (window and frame) byte-identical, base and N8 |
| Cost | offline 6-human race (5 tags), real time, fps uncapped, vsync off, 3,000 race ticks, twice each | pictures/s (the last 4 of `SSX3_PACE_LOG=600`): base 1,383 and 1,394, N8 1,390 and 1,367: within the runs' spread |
| Looks outside the simulation | Linux lockstep, 6 humans, seed 1, the same pads; without and with six looks (15-24 items) | state hashes identical: 3,600 ticks, 64 groups; every look built, 0 refused |
| Sync test | Linux -O2, the descriptor with six looks, K = 8, `SSX3_SYNCTEST_WRONG=2`, race ticks 0-2999 | 0 failures over 3,171 rollbacks |
| Self-test | tools/port/net_selftest.sh: a 2,400-byte descriptor (3 parts) in the races; new cases: an accept in two parts, a part past the end refused | PASSED on Linux and Windows |
| Loopback, 2 humans | the user client rendered at fps uncapped (frame dumps), conditioner lat 65 | 483 hashes each, 0 bad; ends together at 14,517; finish windows identical; standings agree |
| Loopback, 6 humans | the user client rendered at fps uncapped (vsync off), conditioner lat 65 | 524 hashes each, 0 bad; ends together at 15,741; finish windows identical; standings agree |
| The lobby to the race | hub_check.sh `--humans 6 --looks` (HUB.md §20.1; the round's earlier form of it), looks on | the race's server crashed at the load (§23.5); its look lines: the five members' `look` and `shown` equal to the lobby's, yours not (§23.5) |
| The lobby to the race, looks off | `--humans 6` (no `--looks`) (the default) | every milestone; the race under way with 6 humans; 7 exits 0; the race tables equal in 8 logs; each machine logs "looks: ... not applied" (a crash report of 0 bytes from your client's exit, no minidump) |

Other gates: classic_check identical at -O2 and -O0 (3,000 race ticks; -O2 again on 29889d72 + N8);
trap_check 0 (Linux -O0 / -O2, win32); odr_check 0 outside the baselines; override_check 26 overrides, 96 hooks,
0 findings; cc_check 0 fatal; pun_check 91 283 55 0 1; the determinism audit OK (Linux, win32); layout_check 0
FAIL; elf_check: retail checksum, hybrid byte-identical. Review frames: review/n8/.

### 23.5 Open
- **Looks are off by default: rider 1 crashes the load with a large outfit.** (Round N9: the cause found and
  fixed, looks on by default: §24.) hub_check `--humans 6 --looks` (six random
  outfits, 32-42 items each) crashed the race's server at the load (Windows: an access violation in the game heap's
  `malloc_consolidate`, from a later file load: the heap was overrun). Reproduced offline (Linux, lockstep, the run's
  descriptor `look` lines): only slot 1's look matters. That look (Psymon, 42 ids, 43 items shown) crashes on slot 1
  and loads on slot 2; Moby's 42-item look loads on slot 4 and crashes on slot 1; the controller (`ctrl`) does not
  matter, nor the profile (slots 3 and 5, profile 1, load theirs). Prefixes of the Psymon look: 40 items shown load,
  43 crash. Not the bolt map (a fresh one crashes too) nor the texture check (off: still crashes). The rider's
  load list (`tRiderLoadList`, 40 entries, models then textures, no bound check: `cRider_addPartTexturesToLoadList`)
  is the first suspect, but its count is the same on every slot for one look, so something of rider 1's own (Multi
  Play's second player) must differ. Next: count the load list's entries per rider at `cRider_loadRider` and find
  rider 1's extra; then cap a look by that budget in `ShowBolt` (the lobby and the race alike).
- **Your own rider's lobby look** (round N9: one rule now, §24.2) is your career record as is (HUB.md §17.2),
  while the race builds it from the ids: the run's lobby showed 40 items (`shown e5c3e59f`), the race built 39
  (`f69d6d54`); the five members matched exactly. The lobby should build yours by the same rule (or the race take
  the record's shown set).
- **The tag's size and fade** stay tick B's (they change little in a tick); only its place moves.
- **The real service** must write the `look` lines (HUB.md §20); a race without them rides the default gear, as
  before.
- **Only the nametags are marked:** the rest of the 2D (the HUD) stays tick B's (FRAMERATE.md).

## 24. The lobby's looks in the race, on by default: the load's crash, your own look (round N9, 2026-12-06)

§23.5 left the looks off: a large outfit on the race's second rider crashed the load (the game heap overrun), and
your own lobby look was your career record as is while the race rebuilt it from the ids (40 items against 39).

### 24.1 The cause: starting items shown again by the load, worn past 52 parts
Not rider 1's (it only looked so). Two things, found offline (Linux, lockstep, N8's descriptors):
- **Stale flag 4.** The equip screen keeps each item's shown flag (0x10) in flag 4 too
  (`cBEBoltInterface::storeVisibleFlags`, on entry and after each change), and a race's load
  (`cBEBoltDB::refreshVisibleBolts`, from the game loader) shows every flag-4 item again, then the second bolt of
  each of the character's pairs whose first has flag 4, and bolt 4. `PcHubLookBuild` set 0x10 only: the starting
  items a look replaced kept flag 4 and came back at the load. Psymon's look of 43 shown items became 56 worn parts;
  `cRider::parsePartsFromBuf` collects them (`collectWornParts`, no bound) into a list of 52 on its stack, so the
  extra entries overwrote its local `cMdfArchive` and the archive's teardown corrupted the heap (the later
  `malloc_consolidate` crash).
- **The load's cut of the bolt database** (`func_0014C7A0`, from the same refresh) keeps the items of players 0 and
  1's characters (`cBENewPlayerInterface::getPlayerCharID` 0, 1) and the computers' shown ones (profile 2) and drops
  the rest. A human on another character (humans 3-6, on profile 0 or 1) kept only what the computers' record
  showed: it wore a fragment of its look (19-27 parts). So only a human on player 0 or 1's record could wear enough
  to crash: in N8's runs that was slot 1 (player 1); the same look on slots 2-5 loaded as a fragment, which is why
  the crash looked like rider 1's own.

### 24.2 The fix (pc/hub/hubscene.cpp, pc/net/race.cpp, host/drafts/func_0014C7A0.cpp; protocol 7 unchanged)
- **As loaded** (`AsLoaded`): `PcHubLookBuild` ends by doing what the equip screen and the load do: flag 4 = flag
  0x10, then the refresh's pairs and bolt 4. The load's refresh then changes nothing (the barrier's `shown` equals the
  load's), and the lobby's scene, built by the same function, shows the parts the race wears.
- **A budget** (`WithinBudget`, in `ShowBolt`): an item stays only when the outfit as loaded fits a rider: the equip
  points of its flag-4 items (`getUsedEquipPoints`' sum) within the equip screen's limit
  (`cFEStateCharEquip_polyLimit`, 3,392), at most 52 worn parts (`parsePartsFromBuf`'s list) and at most 40 distinct
  model and texture files (`tRiderLoadList::LoadList`, no bound check either: `addPartModelsToLoadList` /
  `addPartTexturesToLoadList`). The points alone are not enough: a look built by the rule within the points limit
  reaches 72-101 parts (the sweep's "points alone"; without any budget 77-107). The lobby and the race refuse alike
  (one function).
- **Every human's items kept:** the PC hook `bolt_db_keep` (include/pc_hook.h; pc/hooks.tsv) in the draft of
  `func_0014C7A0` lists more records whose shown items the cut keeps, as the players' are (an entry already kept is
  not counted twice); while an online race loads, `PcHook_bolt_db_keep` (race.cpp) lists each human's (profile 0 or
  1, its character). Offline it lists none (classic unchanged).
- **Your own look** (`Arm`, FE rider 0): your career's ids (`PcHubLookOf`, what the service is sent) built on look
  profile 8 by `BuildLook`, as for a member, instead of your career record as is: the lobby and the race build it by
  one rule from the same ids.
- **On by default:** `ApplyLooks` builds the descriptor's looks unless `SSX3_NET_LOOKS=0` (every machine alike).
- **Logs:** at the barrier each machine logs `worn: rider R (RIDER, profile P): N parts (W); shown H of M: whole` (the
  parts `collectWornParts` returns against the record's shown bolts). hub_check.sh `--looks` checks them (§24.3).
- **A test:** `SSX3_NET_LOOK_SWEEP=1|2` gives every human its character's largest look (`PcHubLookLargest`: the
  character's bolts in the database's order, or the reverse, shown by the rule with the budget) and logs what the rule
  would reach without the budget and with the points limit only (`look sweep: slot S (RIDER): N items, P parts worn
  (the rule alone: R parts; the points alone: Q)`).

### 24.3 Gates

Fork 06255e25 + N9; Windows -O2 hidden (D3D11, audio null) unless said; Snow Jam.

| Gate | Setup | Result |
|---|---|---|
| The lobby to the race, looks on (the default) | hub_check.sh `--humans 6 --looks` (six random outfits), seed 0 with `--frames 120` | PASS: every milestone, 7 exits 0, 515 hashes on each of the 6 clients, 0 bad; the race tables equal in 8 logs; the six looks agree on the 7 machines and equal your lobby's (yours too), each worn whole at the barrier (33-43 parts); crop `n9_lobby_vs_start_line_you.png` (your Zoe in the lobby, frame 3720, and at the start line, 4920) |
| The same, other outfits | `--looks-seed 1`, `--looks-seed 2` (no frames) | PASS both: 513 and 521 hashes on each client, 0 bad; looks agree on the 7 machines, each the lobby's, worn whole (30-47 and 34-50 parts); each race's descriptor replayed offline (Linux -O0, lockstep, to race tick 300): the same parts, whole |
| Every character's largest look on every slot | Linux -O0, offline lockstep, ten 6-human descriptors (character (s + k) % 10 on slot s: 60 pairs), `SSX3_NET_LOOK_SWEEP=1` and `=2`, to race tick 120 | 20 of 20 load and ride; every rider worn whole (45-52 parts); the budget's looks 48-52 parts; without the parts and files guards the same rule reaches 72-101 parts (points alone) and 77-107 (no budget): the guards bind |
| Looks outside the simulation | Linux -O0 lockstep, 3,600 race ticks, looks off (`SSX3_NET_LOOKS=0`) against the largest looks | 6 humans: identical, 4,200 ticks, 64 groups; 2 humans + 4 AI: the 63 groups other than `rand.bx` identical every tick (`rand.bx`, the BX library's generator, is no simulation group: DETERMINISM.md; every machine builds the same looks) |
| Sync test | Linux -O2, six largest looks (`SSX3_NET_LOOK_SWEEP=1`), K = 8, `SSX3_SYNCTEST_WRONG=2`, race ticks 0-2999 | 0 failures over 3,171 rollbacks; 6 riders whole |
| Loopback, 2 humans | loopback_race.sh, every human in its character's largest look (`SSX3_NET_LOOK_SWEEP=1` on the server and the clients: 51-52 parts), the user client rendered, conditioner lat 65 | 486 hashes each, 0 bad; ends together at 14,591; finish windows identical; every rider whole on the 3 machines |
| Loopback, 6 humans | the same with 6 humans (50-52 parts each) | 524 hashes on each of the 6 clients, 0 bad; ends together at 15,741; finish windows identical; standings agree; every rider whole on the 7 machines (42 `worn` lines); peak working set: the user client 306 MB, each bot 221 MB, the server 45 MB |

Other gates: classic_check identical at -O0 and -O2 (3,000 race ticks); trap_check 0 (Linux -O0 / -O2, win32);
odr_check 0 outside the baselines; override_check 26 overrides, 102 hooks, 0 findings; cc_check 0 fatal; pun_check
91 283 55 0 1; the determinism audit OK (Linux, win32); layout_check 0 FAIL; elf_check: retail checksum, hybrid
byte-identical. Self-test (tools/port/net_selftest.sh, Linux): PASSED. Review crop:
`n9_lobby_vs_start_line_you.png` (in the round's scratch review/, for review/n9/).

### 24.4 Open
- **A look past the budget is cut, not refused whole:** the lobby and the race keep the look's items in their order
  until one would pass the budget, then skip that one and try the rest (logged as refused, as before). The random
  test outfits reached 30-50 parts; the sweep's largest looks bind at 52. Whether the equip screen itself (points
  only) can make a look past 52 parts on the PS2 is untested.
- **The real service** must write the `look` lines as the stub does (HUB.md §20); a race without them rides the
  default gear.
- **Not raised:** the PS2's 52-part list and 40-file load list stay as they are (the budget keeps a look within the
  game's own room). Raising them on the host (memory pc-raise-hardware-limits) is possible if a feature needs
  bigger outfits; the budget's numbers would then follow, the lobby and the race alike.

## 25. The 6-human race server's crash: replay key frames past their blocks; a lost server back to the hub (round N10, 2026-12-06)

The play-test report (PLAYTEST.md (private notes) §29): a 6-human hub race (`play\ssx3_hub.bat 6`: five partners on the bot ride, the
user on slot 5) lost its server mid-race; the user's client reconnected, gave up and closed. The server's log: an
access violation in `cBucketMan::updateBucket`, which called `update` on an object node whose vtable pointer was 0,
at about race tick 5,971; its minidump (game memory: kept out of the repos and the notes) has the rest.

### 25.1 The cause: the replay's key frames overran their blocks
- **The dead node** was bucket 2's `cFlagManager` (5,912 bytes; allocated in `gameload.cpp`'s load right after
  `cReplay::init`'s frame blocks): its vtable pointer and its `Next` zeroed. In the server's arena it sits right after
  the last replay frame block (0x2936C90..0x294AC90 in the dump; the node at 0x294ACA0).
- **The replay:** `cReplay::init` gives the race's replay `MaxFrames` = 0xC9800 / 0x14000 = 10 "Frame Block"s of
  `FrameBlockSize` 0x14000 (80 KB). `cReplay::update` saves a key frame every 60 ticks (`cReplay::saveFrame`: the BE,
  the game, the AI riders, the avalanche, the world scripts, the crowds, the particles, bucket 1, the dead bucket, the
  focus) through `cReplayFramePtr::write`, a `MEM_copy` with no bound. Two humans (the PS2's most) fit. Six humans'
  frames measured 44-89 KB (bucket 1 alone 10-38 KB, growing with the riders' effects); past 0x14000 the copy runs
  into the next heap block.
- **Reproduced offline** (Linux -O0, lockstep, `SSX3_DEDICATED=1` on the user's own race descriptor: the server's
  exact arena layout, pool off): with inputs like the user's race (slots 0-1 the bot ride, 2-4 idle, 5 random), frames
  passed 0x14000 at race ticks 6,240-6,960 and 3 of 4 runs crashed (SIGSEGV; the fourth's largest frame stayed under
  0x14000: 69 KB); the unchanged build, without the debug logging, crashed too. Whether a
  frame overflows, and what it hits, depends on the riders' state: the all-forward ride of hub_check overran nothing
  fatal.
- **Clients** run the same replay but with the presentation pool on (a different heap layout): their overruns hit
  other memory, silently; the fix covers them too (the hooks run in every process of a descriptor race).

### 25.2 The fix (src/replay/frameptr.cpp: two PC_HOOK lines; pc/net/race.cpp; protocol 7 unchanged)
- `replay_frame_blocks` (`cReplay::init`, before the blocks are allocated): a descriptor race with more than two
  humans gets blocks of 0x28000 (160 KB; ten of them: 1.6 MB of the game heap instead of 800 KB). Races of two humans
  or fewer, and every race outside pc/net (classic, career), keep the PS2's sizes. Test option
  `SSX3_REPLAY_FRAME_BLOCK=N` (N >= 0x1000) sets any descriptor race's block size.
- `replay_frame_room` (`cReplayFramePtr::write`, before the copy): a replay frame whose write would pass its block
  grows the block (the game's own `cMemMan_internalResizeBlock`, doubled until it fits; the read / write pointers
  moved) instead of overrunning; logged `replay: frame F's block grown from A to B bytes (N needed; race tick T)`.
  With 0x28000 blocks no run grew a block; with `SSX3_REPLAY_FRAME_BLOCK=49152` they grow and the race runs on.
- **Not changed:** the memory card's replay save (`SaveFrameData`, 0x14000) is not used by online races (25.6).

### 25.3 A lost server: back to the hub, not out of the game (pc/net/netgame.cpp, race.cpp; pc/hub)
- **Before:** a client session that failed after its race loaded showed the notice for 8 s (hidden: none), then
  `exit(3)`: that was the play-test report of the game closing; the rule was made for the `.bat` test clients. A hub session only
  survived a failure before the load (round H2).
- **Now:** a hub client's session that fails in the load or the race (the server silent past the reconnects: crashed,
  killed, gone; or it ended the race while this client was away) ends its session (`Finish`, rollback off), tells the
  hub (`PcHubRaceLost`) and leaves the race: `PcRaceAbort` now also takes a race still loading (it is left at its
  barrier, `race_hold`) besides a running one. The front end comes back through `hub_return`, whose page shows
  "Lost the race server" (`kPcHubFailLost`), or "Race server crashed" (`kPcHubFailCrashed`) once the service's
  `race.results` says `crashed` (read as the hub returns). A client that had already finished stays in its results;
  the popup follows in the hub. `.bat` clients (no hub) still exit as before.
- **The log's order:** the "RECONNECTED" line printed after "giving up" came from `Reconnect`'s notice cleanup running
  once more after the failure; a failed session now ends the notice without it.

### 25.4 The hub tells every lobby member (tools/online/hub_stub.py; pc/hub; HUB.md §21)
- The stub's race outcome `crashed`: its server exited by itself with no standings and an exit code other than 0 and
  the load cap's 5 (not one the stub stopped). Its log: `race N: the server crashed (exit 0xC0000005): exception
  0xC0000005 at 0x...; crash report: <race folder>\ssx3_host.crash-*.txt, ...dmp` (Linux: the server's log).
  `race.results` goes to every human of the race and every lobby member, as for any end.
- The client reads `crashed` (`kPcHubRaceCrashed`); members back in the hub, or never in the race, get the popup
  "Race server crashed: The race server crashed, so the race ended for everyone. No result counts."
- **Test fault:** `SSX3_NET_SERVER_CRASH=load|end|T` (with `SSX3_DEDICATED`): the server crashes (a write to address
  8: the platform's crash report and minidump) at its barrier with a player loading, at the race's end (the players in
  their results; before the standings) or at race tick T. hub_check.sh `--server-crash load|end|T`.

### 25.5 Gates
Fork 2d075ace + N10; Windows -O2 hidden (D3D11, audio null) unless said; the user's descriptor (Snow Jam, 6 humans).

| Gate | Setup | Result |
|---|---|---|
| The crash, reproduced and fixed | Linux -O0, offline lockstep, `SSX3_DEDICATED=1` on the user's descriptor, inputs like the user's race (3 seeds), to race tick 8,000 | before: 3 of 4 seeds crash (SIGSEGV after a frame past 0x14000; with a debug log of the frames' sizes), the unchanged build too (one seed); after: 3 of 3 run on, `10 frame blocks of 163840 bytes`, no block grown |
| To the finish (Linux) | the same, every slot on hub_check's forward ride; and one seed to race tick 40,000 | the race over at tick 16,499, exit 0; 40,000 ticks, exit 0 |
| The same on Windows | Windows -O2, the same server set-up, one seed, to race tick 8,000 | exit 0, no crash report |
| The growth path | `SSX3_REPLAY_FRAME_BLOCK=49152` (Linux -O0 and Windows -O2), to race tick 8,000 | 9 blocks grown (49,164 to 98,328 bytes) on each; exit 0 |
| The lobby to the race, looks on | hub_check.sh `--humans 6 --looks`, profiles default and pc | PASS both: every milestone, 7 exits 0, no desync, race tables and looks agree on the 7 machines (33-43 parts), race 1 over at tick 16,008; the server and every client logged `10 frame blocks of 163840 bytes` |
| The server crashes in the load | hub_check.sh `--humans 6 --server-crash load` | PASS: the 6 clients back in the hub with "Race server crashed", 6 exits 0; the stub: `race 1: the server crashed (exit 0xC0000005): exception 0xC0000005 at ... (write 0x00000008); crash report: ...crash-*.txt, ...dmp` |
| The server crashes mid-race | `--server-crash 3000` | PASS: the user's own sequence (RECONNECTING, "giving up", "the session failed") then `the hub race is left`, `race 1 aborted after race tick 3029`, the popup; no RECONNECTED line; 6 exits 0; the stub's crash line |
| The server crashes in the results | `--server-crash end` (the race over at tick 15,931, the clients' medals shown) | PASS: each client's results, then the hub with "Race server crashed"; 6 exits 0; the stub's crash line |
| Loopback, 2 humans | loopback_race.sh, the user client rendered | 486 hashes each, 0 bad; ends together at 14,591 (as in N9: two humans keep the PS2's blocks); finish windows identical; standings agree |
| Loopback, 6 humans | the same with 6 humans | 524 hashes on each of the 6 clients, 0 bad; ends together at 15,741 (as in N9: the larger blocks change no simulation); standings agree |
| Sync test | Linux -O2, the user's descriptor, K = 8, `SSX3_SYNCTEST_WRONG=2`, race ticks 0-2999 | 0 failures over 3,171 rollbacks |

Other gates (the rebased tree): trap_check 0 (Linux -O0 / -O2, win32); odr_check 0 outside the baselines;
override_check 26 overrides, 104 hooks, 0 findings; cc_check 0 fatal; pun_check 91 283 55 0 1; the determinism audit
OK (Linux, win32); layout_check 0 FAIL; elf_check: retail checksum, hybrid byte-identical. classic_check identical at -O0 and -O2 (3,000 race
ticks). Self-test (tools/port/net_selftest.sh, Linux): PASSED.

### 25.6 Open
- **The memory card's replay save** (`SaveFrameData`, 0x14000 a frame) would overflow the same way for a 6-human
  race's frames; online races do not save replays today. If they ever do, it needs the same room.
- **The real service** must send `outcome` `crashed` as the stub does (HUB.md §21); without it a client still comes
  back with "Lost the race server".
- **A crashed race's riders get no result** (the race ended for everyone). Resuming a race on a new server is not
  attempted.

## 26. Two-player sizing against six riders: the audit, a heap guard, the soak (round N11, 2026-12-07)

The question (PLAYTEST.md (private notes) §30): are 2-6 human races solid enough to start online Free Ride and Slopestyle / Big Air /
Super Pipe? This round looked for every place the game's two-player sizing (the PS2's split screen: two humans,
`cAI::Players[2]`, per-view arrays of 2) is reached by humans 2-5 or by six riders' worth of data, added a debug guard
for heap overruns, and ran a soak of races to the finish with it on.

### 26.1 The audit
Method: the headers' `[2]` arrays and two-player loops (grep of `include/` and `src/` for `[2]`, `< 2`, `Players[`,
`Riders[0]`, `getPlayer`, `mViewIndex`), each user read; a dynamic pass (a Linux build with clang's
`-fsanitize=array-bounds`, a logging handler, no abort) over 6-human, 3+3 and 1-human races; and the guard (26.3).
Online: humans are slots 0..H-1 (the rider index is the slot), one view (the local human's `mViewIndex` 0, remote
humans -2, AI -1).

| Address | Name | Size | Who indexes it | Reached online? | Handled (N7-N10)? | Verdict |
|---|---|---|---|---|---|---|
| `cAI` +0x40 | `Players[]` | 2 (PS2), 6 (host) | `cAI::InitPlayers`, `getPlayer`, the BE's player loops | yes | yes (host `kMaxPlayers` 6, DESIGN §6 change 10) | OK |
| `cReplay` +0x14 | key-frame blocks (`FrameBlockSize`) | 10 x 0x14000 | `cReplay::saveFrame` (`cReplayFramePtr::write`, no bound) | yes: 6 humans' frames 44-89 KB | yes (N10: 0x28000 blocks, growth) | OK; also the cause of 22.7 (26.4) |
| `cReplay` +0x48C | `InputCache[2]` | 2 caches | `cReplay_addCache` / `removeCache`, `writeInput` | yes | yes (N7: `replay_caches_move`, `replay_cache_remove`) | OK (no replay save online) |
| `cReplayCache` +0xC | `CmdFrame` | 0x1000 runs (0x8000 B) a human | `addCmdFrame` / `addControlCmd` | yes: dense input fills it at race tick ~7,100; the first full cache of any human ends the whole replay's recording | no | **fixed** (26.2: 0x4000 runs online) |
| `cSSXAudio::UpdateBoostBar` | riders 0 and 1 (the views) | 2 | its loop `i < 2` | yes: a local human in slots 2-5 | no | **fixed** (26.2: `boost_bar_rider`) |
| `cSSXAudio` +0x6080 | `mLastWipeoutRecoverPercent[2]` | 2 | `ResetWipeoutRecoverHit(view)` | yes: view -1 (AI, the PS2 too), -2 (remote humans) write 0x6078 (`mCurTrickPower[1]`) | no | not changed: a sound level, presentation; the 2003 network game wrote the same |
| `cGameViewMan` +0x4 | `PlayerCamera[2]` | 2 | per view | no: one view online | - | OK |
| `cWorldView` +0x240 | `m_StreamFocus[2]` | 2 | per local rider | no: one local rider | - | OK |
| TransitionMan, SplashManager, script cameras, lens halos, the sound per-view arrays | per-view | 2 | `(unsigned)view < 2`, `mIsLocal`, `view >= 0` | guarded | - | OK |
| `cOVStateHUD` +0x48 | `mRiderInfo[2]` | 2 | local players | no | - | OK |
| the BE's player tables | per player | 6 | BE | yes | sized 6 | OK |
| `findPlayerId` | player id from a rider | - | the results, the BE | yes | yes (a HOST guard) | OK |
| `Riders[0]` as "the player" | speech, the arcade result, wipeout ends, the avalanche, the map | - | presentation | yes | - | not changed: the 2003 network game did the same |
| `beintscore` high scores | per profile | 2 | profile 0 / 1 | no: online sets no records | - | OK (22.7: bragging rights) |
| `cGameComm`, `cInputSync::syncedpads[2]` | the 2003 netcode | 2 | its session | no: pc/net does not use them | - | OK |
| `cGMRaceHandler` | `mLineup[3][6]`, `uiTime[3][10]` | 6, 10 | rider index | yes | - | OK (sized for six) |
| `cGameModeMan` +0x18 | `iCharacters[10]` | 10 | rider index | yes | - | OK |
| `tRiderLoadList` | `LoadList[40]` | 40 entries | `cRider_addPart*ToLoadList` | yes: lobby looks | yes (N9: parts past 52) | OK; the guard checks `MdlLoadNum + TexLoadNum <= 40` |
| `cGameModeMan::sortScores(2)` in `raceFinish` | the ranking | 2 | riders 0 and 1 | trick events only | no | **found by O1, not yet fixed** (L1; round M1) |
| `cGMMPSlopeHandler` +0x4 | `short LastCheckpointHit[2]` | 2 (an 8-byte handler) | the rider | trick events only: riders 2-5 write past it (3 humans hang, 6 crash) | no | **found by O1, not yet fixed** (L2; round M1) |
| `nash_Octant[2]` (world sphere tree), `ealib/seg_2B4578` float[324] | - | - | - | every race, 1 or 6 humans | - | not rider sizing: the dynamic pass's baseline, the PS2's own reads |
| `cDynamicParticleModifier` | its block | 624 B asked, 640 B the host's `sizeof` | `cMoveNode::addDynamicParticle`, the replay's ctor (`cMemMan_alloc(624)`) | every race | - | not rider sizing: the host layout's 16 bytes more; the ctor writes `ParticleData` 4 bytes past the request, inside dlmalloc's slack (no other block); found by the guard (26.3), left for a layout round |

### 26.2 The fixes (host only; protocol 7 unchanged)
- **The replay's input caches** (`src/replay/playbackman.cpp`: two `PC_HOOK_HANDLED` lines; pc/net/race.cpp):
  `replay_cache_new` gives each human's cache in a descriptor race 0x4000 command runs (128 KB; the PS2: 0x1000,
  32 KB) and `replay_cache_add` appends up to that room (by the buffer's heap size; then the game's own full-cache
  error). A run is one command for up to 4,095 ticks; a pad's analog input changes it every few ticks. Measured with
  dense input (6 humans, location 4, the race 25,539 ticks): before, P5's cache was full at race tick ~7,100 and the
  whole replay stopped recording there (`replay error 1, recorded to tick 7140`); after, the six caches end at
  9,784-11,786 runs and the replay records to the end (`replay error 0, recorded to tick 25132`). The race's end logs
  `replay caches (command runs of 4096): P1 .. P6; replay error E, recorded to tick T`.
- **The boost meter's sounds** (`src/sound/soundsys.cpp`: two `PC_HOOK` lines): `cSSXAudio::UpdateBoostBar` played
  the charge sound and the uber countdown's beeps for riders 0 and 1 (the split screen's views) when local; a local
  human in slots 2-5 had neither. `boost_bar_rider` gives view 0 the local human's rider and view 1 never it.
- **A replay's grab** (`src/ai/ai.cpp`: one `PC_HOOK` line): `cSpinControl::update` indexes `kGrabDB` (15 grabs)
  with the command's signed byte `GrabID`. A replay whose human rider has left the race's path (26.5) reads its
  recorded commands in another state; their other bits gave grabs past the table, then a fault in
  `cRiderAnimBase::play` (SIGSEGV at -O2, SIGFPE at -O0: the process died in the results, 4 of 4 dense runs).
  `grab_id` makes a grab outside -1..14 none (logged once). A race's own commands always hold a valid one.
- **Linux crash lines** (host/plat/hwmap.c): a fault the MMIO traps do not take logs `[crash] signal S: address A,
  instruction I; backtrace:` before the default action (the Windows build writes its crash report).

### 26.3 The heap guard (`SSX3_HEAP_GUARD=1`; a test switch, off by default)
pc/heapguard.cpp, host/plat/memwatch.c; four `PC_HOOK` lines in src/bx/memman.cpp and memblockman.cpp.
- Every `cMemMan_alloc` block (the pools and dlmalloc) gets 32 bytes more: a 0xFD canary from the size asked for, and
  a trailer (size, tag, check) in the last 12 bytes. `cMemMan_internalBlockSize` answers the size asked for (so N10's
  frame growth and the cache room see the real size). Each block is checked when freed; each simulated tick's end
  (not a rollback's re-simulation) walks the dlmalloc heap (chunk headers, each guarded block's canary) and checks the
  rider load lists (`MdlLoadNum + TexLoadNum <= 40`).
- A report: `heap guard: OVERRUN of block B (TAG, N bytes) by K bytes at race tick T (where); first bytes past its
  end: ...` and a backtrace; `BROKEN CHUNK` for a chunk header out of range. An overrun that stays inside the slack
  the block has without the guard (no other block written) says so, once per tag, and is counted apart. Every 3,600
  ticks: `heap guard: T ticks walked, B blocks guarded, O overruns, S within a slack`.
- `SSX3_HEAP_GUARD_WATCH=TAG` (Linux): a hardware write watch (perf_event) on the first word past each new TAG block;
  the writer's backtrace (16 hits at most). `SSX3_HEAP_GUARD_FATAL=1`: the first overrun past a slack ends the run.
- The fixed buffers: the replay's frame blocks and input caches and the load lists are heap blocks, so the walk covers
  them; the input caches' 0x1000 is a cap the game checks (26.2).
- **Its one finding:** `cDynamicParticleModifier` (the host's `sizeof` 640, `cMemMan_alloc(624)` in
  `cMoveNode::addDynamicParticle` and the replay's constructor): the constructor writes `ParticleData` (+0x270) 4
  bytes past the request, inside dlmalloc's slack (636 usable bytes): no other block is touched, so it is harmless
  without the guard. A host layout matter (the PS2's object is 0x270), not rider sizing: left for a layout round.

### 26.4 22.7's AI riders (3 humans + 3 AI): not reproduced; what is left of it
- **The race changed under it.** 22.7's riders 4 and 5 met on Snow Jam at race tick 1,740 (90 units apart) and their
  replays left the race from 1,800. On today's fork (Linux loopback, 3 humans + 3 AI on Snow Jam, hub_check's forward
  ride, 120 s of results) and on the fork before N10 (2d075ace, the same run) the two are 8,052 units apart at 1,740
  and never meet; both runs' replays match the race for all six riders on the three clients (0.00 apart). The run
  before N10 matching too rules N10's frame blocks out as what changed it: 22.7's race (its descriptor and rides) is
  simply not the one ridden here, and no round fixed a cause.
- **The same thing, seen again (26.5):** a human's replay leaving the race with no rider near. Both are the replay's own
  fidelity (it re-simulates the race from its recorded commands and key frames; something the race used is not
  restored), not a desync: the race, the hashes and the standings are untouched, and every machine shows the same
  replay (22.7: the three clients alike).
- **Round RP1 (26.5):** the replay lost the riders' aggression, which a bump raises; the likely cause of 22.7 as well
  (riders 4 and 5 met just before their replays left the race).

### 26.5 A replay that leaves the race: the crash it led to, and the cause (round RP1: fixed)
- **Seen with dense input** (6 humans, location 4, every slot a random analog ride; offline lockstep, Linux -O0 and
  -O2): rider 2's replay matches the race exactly to race tick 11,186, then at 11,187 its speed in the air drops
  differently (the race: 1,806 to 1,644; the replay: to 1,523); no rider is within 1,800 units. The other five match to
  the end (415 lines). With the PS2's caches the replay had stopped recording at 7,140 (26.2), before it. The same
  input online (the loopback row of 26.6, a different race: it ends at 25,571) replays exactly on every client.
- **The crash:** the diverged rider then reads its recorded commands in another state, and a command's other bits gave
  `GrabID` 96: `cSpinControl::isGrabPlaying` played `kGrabDB[96]`'s garbage animation and `cRiderAnimBase::play`
  faulted (4 of 4 runs died in the results, `[crash] signal 11 ... cRiderAnimBase_play <- cSpinControl_isGrabPlaying
  <- cSpinControl_update <- cRiderHandler_updateControl <- cRider_updateSplit2 <- cAI_update`). `grab_id` (26.2)
  ends it: the same run now plays the whole replay and exits 0 (`rider 2's command gave grab 96 ...: no grab`).
- **Not the cause (N11):** the larger caches (the run's 4,096th command run for rider 2 is near race tick 8,000, and
  the cache's reads have no cap); another rider (none near); stats.
- **Found (round RP1): the state, group by group.** The state hash file (`SSX3_STATE_HASH`) has a line for every tick
  of the race and of each replay loop, and a replay tick has the race tick's AI tick, so the race's lines and the
  replay's compare group by group. Rider 2's first group apart is not its position but `r2.rel` at race tick 6,115,
  5,000 ticks earlier; then `r2.timers` at 11,126; then `r2.pos`, `vel`, `path` at 11,187. A per-tick dump of those
  fields (a scratch build) named them: `mRelations[4].mAggressive` (is rider 4 aggressive toward rider 2) is 1 in the
  race from race tick 6,115 and 0 in the replay; at 11,124 the race plays the glance at an aggressive rival
  (`cRider::checkForProximityAction`: `LastTauntTick`, an upper-body animation, `ProximityActionDelay` back to 0) and
  the replay does not. That glance returns before the function's second `AIrand` draw, so from there rider 2's own
  random stream (the descriptor race's per-rider streams, DESIGN §4.4) and its animation differ, and 61 ticks later its
  speed in the air.
- **The cause: the results' tables (round G2) were a copy of the race's end, put back before every replay tick.** The
  aggression is not rider state but back-end state: `cBELibrary_profileLib[profile][character].mRelations[10]`
  ({state, level, ticks} per other character). A bump or a punch raises it (`cRider::flagEventBump` and the three like
  it: `cBEAggressionInterface::applyAggression`), `cAI::UpdateGroupAI` reads it every 6 ticks (`mAggressive`, the
  computers' chase: `cAI::UpdateAggression`), and each replay frame keeps and restores the riders' records
  (`cBEAggressionInterface::writeToReplayFrame` / `readFromReplayFrame`, in `cBE`'s part of the frame). Round G2 runs
  every tick from the race's end to the leave on the race's profiles and attributes (`KeepRaceTables`, `RaceTablesIn` at
  tick_input, `RaceTablesOut` at tick_end, the player's own in place between the ticks). But `RaceTablesIn` copied the
  race's end into the profiles before every tick, and `RaceTablesOut` dropped what the tick left in them, so every bump
  of the replay was undone at the next tick (a scratch log of the six riders' records: a bump at AI tick 226 raises
  rider 1's, the replay's tick 227 has it back). And the replay frame's restore (`cReplay::update`, before tick_input)
  wrote its records into the player's own profiles. So the replay rode on the records `KeepRaceTables` took at the
  race's end (here the start's: rider 4's toward rider 2 at level 0) and never changed them, while the race's grew
  from the bumps (that record: level 1 at race tick 6,074, 2 at 6,109, 4 at 6,308).
- **Not the PS2's:** the PS2 has one set of profiles. Its replay restores the riders' aggression records from the
  frame and its ticks change them as the race's did (the same bumps), so the retail replay follows the race here. The
  port made it worse (G2's copy); the fix is host side, and no classic-gate option is needed.
- **The fix (pc/net/race.cpp, pc/hooks.cpp, pc/net/rollback.cpp; host only, nothing in src):** the race's set is live
  from tick to tick. `RaceTablesOut` first copies the tick's profiles, attributes and rules back into the race's set,
  then puts the player's own back. `replay_frame_restore` calls `RaceTablesIn`, so a frame's records land in the race's
  set, not in the player's profiles (which a save could have written to the card). The swap back moved from
  `PcRaceTickPadsBack` (tick_end's first call) to `PcRaceTickTablesOut`, after the state hash and the rollback's
  check, so a results tick's hash reads the tables the tick ran on (before, its `rN.stats` groups read the player's
  own: every results line differed from the race's there); `update_end` calls it too (a frame restored with no tick
  after it: the player's own are back before the frame ends). Inert in the race (the tables are kept from its end).
- **Likely 22.7's too (26.4):** AI riders 4 and 5 left their replay from race tick 1,800 after meeting at 1,740: a
  bump raises their aggression in the race, which the replay undid; a computer's chase (`PissedOff`) reads it. Not
  reproduced (that race is not ridden today).
- **Checks** (fork b0e1ea5d + RP1; seeds 2-6 and Windows on 2ecf5846 + RP1, the same change): offline lockstep, 6
  humans, every slot `dense.py`'s ride, `SSX3_TICK_LOG=60`, `SSX3_STATE_HASH=1`; the race's hash lines against each
  replay loop's, every group but `rand.bx` (the presentation's stream, drawn by frame timing: it differs between two
  runs of the same race too):
  - N11's run (seed 1, location 4; Linux -O2 and -O0, Windows -O2): the race ends at 25,539, the replay records to
    25,132; each replay loop equals the race at every tick (25,131), all six riders' positions equal (415 lines);
    before the fix `r2.rel` was apart from 6,115 and `r2.pos` from 11,187. Windows' race and replay equal Linux's
    tick for tick; -O0's race equals -O2's. The race is identical per tick to the fork's before the fix.
  - Five more seeds: 2 and 4 on location 4 (races to 28,351 and 25,026), 5 on location 0 (21,589), 3 and 6 on
    location 2 (22,391 and 22,925): every replay loop equal to its race, all six riders. Seed 3 on location 0 never
    ended (the riders stuck by race tick 30,000: the scripted ride, as 26.6's Snowdream row), so it rode location 2.
  - Online (lb.sh, Linux loopback, a dedicated server, `lat=65`, fork b0e1ea5d + RP1): 2 humans + 4 AI on location 1,
    the forward ride (26.6's row): 523 hashes on each client, 0 bad; ends together at 15,725; both clients' replays
    equal the race for all six riders over the 150 s of results shown (146 lines). With the dense ride on location 4
    the online race (1,201 hashes each, 0 bad) had rider 0 still riding at race tick 35,000: no results to compare.
  - classic_check -O0 / -O2 identical; elf_check: retail checksum, hybrid byte-identical (14,735 functions from C);
    trap_check 0 (-O0, -O2); odr_check 0 outside the baselines; override_check 26 overrides, 139 hooks, 0 findings;
    cc_check 0 fatal; pun_check 91 283 55 0 1 (the baseline); fmt_check 0 short; the determinism audit OK (Linux,
    win32); layout_check 0 FAIL.

### 26.6 The soak
N11 on fork a58a5e4f (the Windows races, the 2 and 3+3 loopbacks, dense offline) and on b6aad437 (the rejoin, dense
online); every process `SSX3_HEAP_GUARD=1`. Windows: -O2, hidden (D3D11, audio null), hub_check.sh
`--humans 6 --looks` (the hub to the race to the results; slot 5 the rendered "you"; five hidden partners on the
forward ride), one settings profile and looks seed each. Linux: -O2 (the dense rows: -O0 too), lockstep loopback
(scratch `lb.sh`: a dedicated server, one client per human, plain UDP, `lat=65`), `SSX3_TICK_LOG=60` for the replays.

| Run | Setup | Result |
|---|---|---|
| Snow Jam (location 0) | Windows, profile default, looks seed 1 | PASS: race 1 over at 15,577; 7 exits 0; 0 bad hashes; guard 0 (7 slack notes) |
| location 1 (BRA2) | pc, seed 2 | PASS: over at 17,555; the same |
| location 2 (CRA3) | default, seed 3 | PASS: over at 16,952; the same |
| location 3 (DRA4) | pc, seed 4 | PASS: over at 19,122; the same |
| location 4 (ERA5) | default, seed 5 | PASS: over at 17,498; the same |
| Tricky: Mega Plex | pc, seed 6 (`--dev-track MEGAPLE`) | PASS: over at 26,286; the same |
| Tricky: Elysium | default, seed 7 | hub_check FAIL (its 600 s wait for the race's end): riders 0 and 1 never finish on the forward ride; 4 finished (30,293-33,692); 1,128 hashes on each client, 0 bad; guard 0; 7 exits 0 |
| Tricky: Snowdream | pc, seed 8 | hub_check FAIL, the same: 3 of 6 finished (13,034-14,372); 1,116 hashes, 0 bad; guard 0; 7 exits 0 (two empty crash reports at the exit hub_check asked for: its "exception at exit?" note) |
| Snowdream, offline | Linux, 6 humans, the same forward ride, positions every 600 ticks | riders 4 and 5 finish; 0-3 ride on near the end, moving (300-700) but never reaching it, to race tick 40,000: the scripted ride (no steering) cannot finish there; not the game |
| 2 humans | Linux loopback, location 1, 4 AI, guard | PASS: 523 hashes each, 0 bad; ends together at 15,725; replays equal (all six riders); guard 0 |
| 3 humans + 3 AI | Linux loopback, location 2, guard | PASS: 554 hashes each, 0 bad; ends at 16,639; replays equal on the three clients, AI included |
| 3 humans + 3 AI, before N10 | Linux loopback, Snow Jam, fork 2d075ace | replays equal; riders 4 and 5 never meet (26.4) |
| Dense input | Linux offline lockstep, 6 humans, location 4, every slot random analog, guard; -O0 and -O2 | before 26.2: the replay stopped at 7,140; with the caches: 4 of 4 runs crashed in the replay (26.5); with `grab_id`: exit 0, replay to the end, guard 0 overruns (77 slack notes), r2's replay apart from 11,220 |
| A rejoin | Linux loopback, 6 humans, location 4, guard; client 3 leaves without a goodbye at race tick 4,000 (`SSX3_NET_EXIT_AT`) and starts again with its resume file | PASS: rejoined slot 3 (the bot drove it 1,138 ticks); 550 hashes on each client, 0 bad; 0 desyncs; ends together at 16,531; replays equal (clients 0, 3, 5); guard 0; exits 0 (the leaver's first process 9, the fault's own code) |
| Dense input, online | Linux loopback, 6 humans, location 4, every slot the dense ride, guard | PASS: 852 hashes on each client, 0 bad; ends together at 25,571; caches 9,813-11,786 runs, replay error 0, recorded to 25,164; replays equal (clients 0, 3, 5); guard 0; exits 0 |

### 26.7 Gates
Fork b6aad437 + N11; the build, elf_check and the static checks again on 9998c51d + N11 (the delivered tree, after
OF1). Windows -O2 hidden (D3D11, audio null).

| Gate | Setup | Result |
|---|---|---|
| Loopback, 2 humans | loopback_race.sh, the user client rendered | 486 hashes each, 0 bad; ends together at 14,591 (as in N10); standings agree |
| Loopback, 6 humans | the same with 6 humans | 524 hashes on each of the 6 clients, 0 bad; ends together at 15,741 (as in N10); standings agree |
| Sync test | Linux -O2, the user's descriptor, K = 8, `SSX3_SYNCTEST_WRONG=2`, race ticks 0-2999 | 0 failures over 3,171 rollbacks |
| Classic | classic_check.sh, Linux -O0 and -O2, 3,000 race ticks | identical at both |

Other gates: elf_check: retail checksum, hybrid byte-identical (14,735 functions from C); trap_check 0 (Linux -O0 / -O2);
odr_check 0 outside the baselines; override_check 26 overrides, 112 hooks, 0 findings; cc_check 0 fatal; pun_check
91 283 55 0 1; the determinism audit OK (Linux, win32); layout_check 0 FAIL. Self-test (net_selftest.sh, Linux):
PASSED. DETERMINISM.md: unchanged (the new hooks act the same on every machine of a race; the guard is a test switch,
to be set on every process of a race or none, as it moves the heap's blocks).

### 26.8 Open
- **A replay leaving the race** (26.5): found and fixed in round RP1 (the results' aggression); 22.7's AI riders
  likely the same, not reproduced (their race is not ridden today).
- **The guard's one finding** (26.3): `cDynamicParticleModifier`'s host size against the 624 bytes its callers ask for.
- **O1's two trick-event limits** (26.1, L1 and L2): round M1.
- **A saved replay** keeps 0x8000 bytes of each of the game's two caches (`cReplay_writeInput`); online races offer no
  save; if they ever do, the larger caches and N10's frames need room there too.

## 27. Free Ride for 2-6 riders: the descriptor's lines, the commit fence, the client's hold (protocol 8; round OF1, 2026-12-07)

MODES_ONLINE.md §8 has the design, the memory and the tests; this section lists what pc/net gained.

- **The descriptor (pc/net/race.cpp, pc/net/freeride.cpp):** `freeride 1`, `start`, `session`, `finish`, `end`
  (PcNetFreeRideParseKey / PcNetFreeRideFormat; only written when on, so other descriptors are unchanged). A free
  ride needs `mode 4`, `ai 0` and `mission 0`. Protocol 8: an older client would refuse the new keys.
- **The load (PcRaceLoad):** PcNetFreeRideLoad takes the settings and raises the section pool to 120 blocks for a
  free ride; any other race leaves it untouched (it is put back after a free ride). A first version wrote a saved
  count that was never saved (0) into every other descriptor race's pool; the base-against-patched race comparison
  (MODES_ONLINE.md 8.3) is the check.
- **The rollback (pc/net/rollback.cpp):** `PcRollbackFence(why)`: the ring ends at the next frame's start, and no
  point is taken while `PcNetFreeRideSettling()` (section commits loading, the stream pause); the free ride's page is
  a range of the set; the ring is eligible in the free ride's AI state as well. `PcRollbackConfirmedTick()` gives the
  online layer's confirmed tick.
- **The commit (race_hold, pc/net/race.cpp):** `PcNetFreeRideHold` makes a pending commit at `cGame::update`'s entry
  after tick D + 32 (between two ticks, the same point on every machine). A client holding there until D + 32 is
  confirmed deadlocked (a held frame runs no net client: no input sent, no confirmation received), so it commits at
  once as the server does; the hold needs the net layer to poll in held frames (MODES_ONLINE.md 8.4).
- **The end (pc/net/freeride.cpp End):** the timer, the descriptor's `end` or every rider finished: on every machine
  at the same tick, `PcNetClientQuit` (a client's goodbye, as the pause menu's Quit; without it the online pause's UI
  fade read the destroyed overlay manager on the menus' load screen: a crash on both clients) and `PcRaceLeave`.
- **Tests:** the loopback (a dedicated server, `lat=65`, real time, Linux): 2 riders: all to the 75 s timer's end,
  0 bad hashes, back to the menus; 6 riders: the same, but one client's correction reached past the commit's fence
  (a rollback past the ring) and it recovered (the server's bot rode for it 18 s): the hold's case. MODES_ONLINE.md
  8.3 has the offline runs and the sync test.

## 28. Showoff: the AUTO flag as simulation input (protocol 9; round OM1a, 2026-12-07)

MODES_ONLINE.md section 9 has the format (the 1v1 trick events). What changed in the session layer:

- **Protocol 9:** the descriptor may carry `format showoff` (RACE.md section 2); an older build refuses the key, so the
  version moves with it.
- **The frames' `kNetSlotAuto` is simulation input in a Showoff** (a dropped rider's score is frozen and the rider
  ghosted while the bot rides it). The server sets it at each frame's close (8.2, unchanged) and feeds it with the
  frame's pads (`PcNetFormatSetAuto`). A client feeds the flag it used: the confirmed frame's, else the newest
  confirmed frame's (the pads' prediction; its own slot under its own control: not AUTO), recorded per tick
  (`PcNetClient::usedAuto`). A frame whose flag differs from the one used re-simulates from its tick
  (`pendingRollback`), as a differing pad does. Outside a Showoff (`autoMatters` 0) the flag is not compared: races
  roll back exactly as before.
- **The format's state is rolled back:** one page (each slot's AUTO spell, frozen score, finish and the result) joins
  the rollback set while a Showoff is loaded (`PcNetFormatRollRange`; none otherwise).

## 29. A match's heats and the host's end on the wire (protocol 10; round OL1a, 2026-12-07)

MODES_ONLINE §10 has the rules; this is the session's part (pc/net/session.cpp, netgame.cpp, protocol.cpp).

- **Ticks run on across heats.** Heat h + 1's first race tick is the previous heat's end E + 2 (E: the first
  Finishline tick; E + 1 its last tick). The server closes nothing between heats (`ServerHeat`); its frames, acks and
  the input rings never see a tick twice, so nothing in the session is reset.
- **The heat's last tick in lockstep.** A client begins E + 1 only when it is confirmed (`lockFrom`,
  `PcNetClientMustHold`); that frame applies every pending rollback, so the state each machine restarts from is the
  server's. Then it begins no tick until the next START (`ClientHeat`: it polls and keeps the slot present).
- **The barrier per heat.** Each machine restarts the event after the card and loads to its barrier (PreEvent).
  A client then sends READY with the heat (kNetMsgReady's new byte; 0 while it loads: a keep-alive). The server
  announces the heat once its own race is at the barrier and every present human (not absent, not AUTO) has said
  READY for it, or after 20 s (the late ones: the bot, as at the first start): START with the heat and its first tick
  (`firstTick`), due kStartLeadMs ahead, resent every 50 ms until that client's first input of the heat arrives. The
  client's start time is computed as the first start's (its RTT lead taken off), and its server-tick estimate starts
  again from `firstTick - 1`; the server's earliness base becomes the start time less a period (a gap of seconds is
  not a late input).
- **The host's end.** The server takes SSX3_CTL's `end` (host/plat/eekernel.c's control thread: the hub's command)
  or kNetMsgEndReq from the descriptor's `host` slot (any other slot: refused, logged). In a heat: `PcNetServerEnd(
  lastClosed + 32)`; every FRAME carries `endTick` (new field) ahead of the tick, each machine leaves at it with the
  results so far. Between heats (or when the end falls after a heat's end): a goodbye with reason kNetByeHostEnd
  (new: 1), then the results and the leave; a client that hears either ends there.
- **Wire changes:** START + heat (u8) + firstTick (i32); READY + heat (u8; an empty body reads as 1); FRAME + endTick
  (i32, -1 none) after endFlag; kNetMsgEndReq = 13 (client -> server, no body); Bye's reason byte now means something
  (0 leave, 1 the host's end). sectest / nettest cover the new layouts.

## 30. Jam on the wire: nothing new (protocol 10; round OM1b, 2026-12-07)

MODES_ONLINE.md section 11 has the format (2-6 humans, ghosts, each rider's own clock, checkpoints, score and
pickups). The session layer is unchanged:
- **No protocol change.** `format jam` is a value of OM1a's key; a build before OM1b refuses it at the accept with
  its reason ("format jam is not available yet"), so a mixed session fails cleanly and the version stays 10.
- **The AUTO flag is simulation input in a Jam too** (D6: a dropped rider's score frozen, the bot already a ghost):
  section 28's path for any of the six slots (`PcNetFormatAutoMatters` is on in a Showoff or a Jam).
- **The rollback set:** the format's page (each slot's AUTO spell, frozen score and finish; a Jam's own clocks,
  checkpoint counts and places; each rider's taken pickups on an imported course) joins it in a Showoff, a Jam, or a
  3-6 rider trick event without a format (its checkpoint counts); nothing in races.

## 31. Free Ride's section commits on a client: the hold, unloads (protocol 10; round OF2, 2026-12-07)

MODES_ONLINE.md section 12 has the mode. The session layer is unchanged (no protocol change); the client's clock is:
- **A commit's tick is begun confirmed.** A section commit decided at D is committed at C = D + 32 at the top of the
  frame that begins tick C. A client with a pending commit sets `lockFrom` (section 29's mechanism, `PcNetClient`'s
  hold of a tick past the confirmed one) to the race tick that will be C (`PcNetFreeRideLockFrom`: the race tick now
  plus the AI ticks to C), so it begins C only once every rider's input for C is confirmed. The hold is the net
  layer's own: it polls, acknowledges and sends inputs while it waits (OF1's hold inside the game's frame ran no net
  client and deadlocked the loopback). Its effect: the frame that begins C has taken every correction, so the commit
  follows a final state, and the fence ends a ring no correction can need (OF1 had a rollback past the ring after a
  load on client 5; the 2-human loopback: 0 out of the ring).
- **While sections settle, ticks are begun confirmed only** (`lockFrom` = the next tick): no ring point is taken then
  (DETERMINISM.md 7), so a prediction could not be corrected.
  Round FS1: "settling" is the section map's own changes at any time, and the world view's states and the game's
  stream pause only while a commit's sections are on their way. A client's own stream pause (its camera waiting for
  streamed data: per machine, presentation) ended the ring with no commit and no hold before (the 6-human loopback's
  client 4 at AI ticks 46 and 3,539; once a correction reached past it: out of the ring, the bot, the reconnect); it
  is now an ordinary paused frame of the ring, re-simulated as its update decided (MODES_ONLINE.md 12.7).
- **The cost** (2 humans, 65 ms loopback, six commits): 21 holds, 843 ms in all; the client's own inputs for held
  ticks reach the server late (135 of 4,500 ticks took the server's guess, corrected as usual).
- **The end:** each machine ends the session at one race tick (the timer, every rider's finish or the host's `end T`)
  and logs `race N free ride: WHY at race tick T; riders H; finished F...`. The race server then exits as at a race's
  end (`PcRaceSessionOver`; its goodbye at exit), the clients say goodbye and go back to the front end.

## 32. Everyone loads, then the intros start together: the go (protocol 11; round OL3, 2026-12-07)

The user (after the first two-PC test, the second PC below 60 fps): the fast PC left its loading screen at once, played
its intro alone and sat at WAITING FOR PLAYERS at the gates while the other PC still loaded. The loading screen is there
to show who is behind; the intro should start when everyone has loaded (or the slow one goes AUTO), so the race starts
with little or no wait at the gates. `kNetProtocolVersion` is 11.

| Message | Way | Body | When |
|---|---|---|---|
| `kNetMsgLoading` (11) | client -> server | 1 byte: 0 .. 99 while loading; **101: loaded** (new) | as before, every 250 ms until the client races; 101 from the first frame the game load screen would leave (the module is loaded), sent at once |
| `kNetMsgGo` (14, new) | server -> client | u32 `goUs` (the server's clock, as START's `startUs`), u8 `why` (`kNetGoAll` 0, `kNetGoDeadline` 1, `kNetGoCap` 2) | at the go, then every 50 ms for a second and every 250 ms after, to each client not at its barrier (a late loader's too) |
| `kNetMsgLoadState` (12) | server -> client | unchanged format | a slot's byte is READY (101) once **loaded** (the waiting is on the loading screen now); the deadline is the go's (below), none after the go |

**The server** (pc/net/session.cpp `SrvGoCheck`, from `PcNetServerPoll`: the pump's 2 ms, not the game's frame):
- **The go** comes when every human slot is loaded (`loaded`: LOADING 101, or already at its barrier), or at the go's
  deadline (`SSX3_NET_LOAD_WAIT`, the stub's `--load-wait`, 20 s, from the **first loaded** slot; before OL3 it ran from
  the first rider at the start line), or at the load cap (section 20.2: nobody loaded in time). Log: `the go (every
  player is loaded | the load deadline | the load cap): the loading screens are left in L ms`.
- **Its time:** now + 200 ms + the slowest client's round trip (at most 1 s), the server's clock. Every client leaves
  its loading screen at that one instant: no lead taken off (START's lead exists for the inputs; the intro sends none).
- **Late:** each slot not loaded at the go (no player yet, or still loading) is marked late: AUTO on the cards, the
  bot's from tick 0. Its client leaves its loading screen as soon as it is loaded (the go is past), plays its intro and
  joins late at its barrier (section 19's START `late`, the catch-up from tick 0). A connect after the go is late too. A
  late slot that is at its barrier by the start after all rides from tick 0 (`late at the go, at its barrier by the
  start`).
- **The start** (pc/net/netgame.cpp `ServerFrame`): as before when every slot is READY; or now when every slot loaded at
  the go is READY (`PcNetServerGoReady`: "every player loaded at the go is ready (the late slots start on the bot)"); or
  at section 19's deadline, which still runs from the first READY: the start deadline for a rider still in its intro; or
  at the cap. The start's 500 ms lead is unchanged.
- **The load cap** counts from the server's open until the go, then again from the go (a go by the cap excepted): the
  riders loaded at the go are in their intros then. Counted from the open only, a 5 s wait's 15 s cap fell during the
  intros of a race whose first load took 10 s, and every slot started AUTO (this round's first deadline run).

**The client** (pc/net/session.cpp, netgame.cpp `PcNetLoadHold`; the hook game_load_hold, pc/hub/hubload.cpp):
- cAppMan's main loop asks the game load screen `loseFocus` every frame once the game module has loaded
  (`kLoadFinished`); the hook answers "not yet" until the go is due, so the loading screen stays up (pc/ui's cards, or
  the game's own screen in a .bat race) and the module swap, its 0.2 s fade, then the intro follow the go. The first
  such frame reports the client loaded (`PcNetClientLoaded`: LOADING 101 from then).
- The go's local time: `goUs` less the clock offset, the session's own clock samples (`PcNetClientGoDue`); a go that
  came late (a lost packet; a client loaded after it) is due at once. Log: `the go: the loading screen is left H ms
  after the load was done, D ms after the go's time`; race.cpp logs the pre-race's first tick on the same clock (`intro:
  the pre-race's first tick (net clock T s)`).
- **Never held:** classic; offline; the server; a spectator; a rejoin (the accept says started) or a resync's reload; a
  heat after the first (no new load); a failed or ended session (its own way out follows: N10's back to the hub); the
  game closing (`kLoadEnd`). The reported percent stays at 99 at most until the load is done.
- A test: `SSX3_NET_LOAD_DELAY=MS` on a client counts its load as done MS after it began (a slow loader: its screen
  holds, its LOADING stays below 100); `SSX3_NET_READY_HOLD` (section 20.2) still holds READY at the barrier.

**Free Ride** has no intro (MODES_ONLINE.md L10): its riders hold on the loading screen until the go the same way, and
the barrier (READY) follows the module swap at once. Late joiners, Rejoin (H6), heats (section 29), Jam and Showoff need
nothing new.

### 32.1 Gates (fork 1af74c67 + OL3; WSL's Windows interop was down all round: Linux runs only)

Linux host -O2, hidden, null graphics and audio, plain UDP on loopback (a script of the round: loopback_race.sh's
role.bat set-up for Linux processes; the server, 2 clients: the 3-process cap), Snow Jam, the server's conditioner lat
100 / jit 10 / loss 2. "Left" is after the go's time; "intros" is the spread of the clients' first pre-race ticks.

| Run | Set-up | Result |
|---|---|---|
| bd (today, 1af74c67) | the bot client starts 10 s late | the user client plays its intro alone, then **11.1 s at the gates** (barrier to start); 148 hashes, 0 bad |
| bd (OL3) | the same | the user holds 10.3 s on its loading screen; the go (every player is loaded) 355 ms ahead; user left +1.7 ms, bot +4.4 ms; **intros within 7 ms**; **0.5 s at the gates** each (the start's lead); 148 hashes, 0 bad |
| delay (OL3, first build) | the bot `SSX3_NET_LOAD_DELAY=8000`, no conditioner | user held 7.5 s; intros within 2 ms; 0.5 s at the gates each; 154 hashes, 0 bad |
| bd (OL3, final) | the bot starts 10 s late | user held 10.8 s; user left +13.5 ms, bot +1.7 ms (the hook is asked once a frame); intros within 9 ms; 0.5 s at the gates each; 147 hashes, 0 bad |
| dl (OL3, final) | `SSX3_NET_LOAD_WAIT=5000`, the bot `SSX3_NET_LOAD_DELAY=15000`, to the race's end | the go at the deadline; slot 1 AUTO; the human's intro, 0.5 s at the gates, "every player loaded at the go is ready"; the bot loads 8.8 s after the go, plays its intro, joins late (the player from tick 560); 533 hashes, 0 bad, both; all three end at race tick 16014 |
| dl (OL3, first build) | the same | the cap (3 x 5 s from the server's open) fell during the human's intro: every slot AUTO (both joined late, 0 bad): the cap now counts again from the go |
| h6 (OL3, final) | humans 6, 2 clients connected, `SSX3_NET_LOAD_WAIT=6000` | the go at the deadline; slots 2-5 `no player at the go: AUTO`; both players' intros on the same frame; 0.5 s at the gates; 175 hashes, 0 bad |
| nr (OL3, final) | wait 4 s, cap 12 s, both `SSX3_NET_READY_HOLD=40000` | the go (every player is loaded); 12 s after it the cap: "no player is ready (2 connected): the race starts on the bot"; both join late (1,636 ticks caught up in 0.94 s); 158 hashes, 0 bad |

Other gates (the final tree): net_selftest (Linux) PASSED with the GO's round trip and LOADING's 101 among the codec
checks, the parser fuzz 20 s OK (the GO's seed added); hub_stub.py --self-test OK; classic -O0 / -O2 identical (3000
race ticks); elf_check: retail checksum, hybrid byte-identical (the src change: one PC_HOOK_HANDLED line); trap_check 0
(Linux, win32); override_check 0 findings (145 hooks); odr 0 outside the baseline; pun_check 91 283 55 0 1; cc_check 0
fatal; fmt_check 0 SHORT; layout_check win32 -O2 11,416 KB below the arena. **Not run** (WSL's Windows interop was
down): the Windows loopback (loopback_race.sh, whose summary now prints the go and the intros' spread), hub_check (Quick
Match, a lobby, Race Again, the formats), net_selftest --win32, the two-PC run; 3 clients at once (the server and 3
clients exceed the 3-process cap: the 6-slot run above stands in for the rule with more slots).

### 32.2 A server stopped mid-race: no poll after the teardown (round OL3b, 2026-12-07)

HL2 saw it once: a Linux race server stopped mid-Free-Ride by the hub stub's exit logged signal 11 in
`PcNetServerPoll` after its exit lines (address 0x000221ec). The stub's stop writes `exit` to every race server's
SSX3_CTL file; the control thread calls `exit()`, whose `AtExit` runs `Finish` (the statistics, the goodbye, the
server freed, `g.srv` NULL) while the game's thread goes on. Every other `Finish` caller turns the mode off; `AtExit`
did not, and `Frame` read the mode before it waited for the lock. The next frame ran `ServerFrame` on NULL
(`s->sendNs`: the address is the field's offset). A client stopped the same way reached `ClientFrame` with `g.cli`
NULL (address 0x00004a94). Not OL3's: fork 1af74c67 does the same.

The fix: `AtExit` turns the mode off after `Finish`, and `Frame` looks at the mode again under the lock. The test
switch SSX3_NET_EXIT_HOLD=MS keeps the process alive that long after the teardown, so the game's thread runs frames
past it (unheld, the window is about a millisecond: HL2's stop hit it, this round's one unheld stop did not).

**Gate** (tools/online/stop_check.sh: server + 1 client, Linux -O2, loopback, the server told `exit` at race tick
600, the client 5 s after the server has exited, both with a 500 ms hold):

| Build | Race (Snow Jam, 1 human + 5 AI) | Free Ride (Peak 3's backcountry, 1 human) |
|---|---|---|
| 1af74c67 (before OL3) | server and client signal 11 (server at tick 615) | server and client signal 11 (tick 618) |
| 98b21cd9 (OL3) | server and client signal 11 (server at tick 649) | server and client signal 11 (tick 627) |
| OL3b (ssx3_server + ssx3_host) | PASS: both exit 0 (server at tick 647) | PASS: both exit 0 (tick 627) |

net_selftest PASSED (Linux, win32); the fix compiles for win32 with no new warning.

## 33. The load limit: 60 s, sooner on a stall; the pause in a race (protocol 12; round OL4, 2026-12-07)

The user, after the second two-PC test: the slower PC (~23 s behind) was replaced by AUTO at OL3's 20 s, and the pause
did not open in races. Their decision on the limit: 60 s, sooner when a client stops making progress. `kNetProtocolVersion` is 12. The loading screen's side is in HUB.md section 32.

### 33.1 The go

| Message | Change |
|---|---|
| `kNetMsgGo` (14) | `why` may be `kNetGoStall` (3): every slot not loaded had stalled before the deadline |
| `kNetMsgLoadState` (12) | `deadlineMs` is the time to the go's next time (below), not always the deadline's |

- **The deadline** (unchanged rule, new value): 60 s from the first loaded rider. The service's races get it from the
  stub's `--load-wait` (default 60000; was 20000); a race server reads `SSX3_NET_LOAD_WAIT` (ms; unset: no hold).
- **The stall** (new, pc/net/session.cpp): a slot not loaded whose percent has not changed for `kNetLoadStallMs`
  (30 s; `SSX3_NET_LOAD_STALL` overrides, 0 turns it off; unset and no wait: off) has stalled. Its clock starts at its
  last new percent, or at the first loaded rider if later; a slot with no player counts from then too. A stalled slot
  that moves again (`loads again`) is waited for again until the go.
- **The go** comes when every slot has loaded (`kNetGoAll`), when every slot not loaded has stalled (`kNetGoStall`),
  at the deadline (`kNetGoDeadline`), or at the load cap (`kNetGoCap`: N5's, 3 x the wait from the open; it counts
  again from the go). The slots not loaded at the go go AUTO and join when loaded, as in OL3.
- **The countdown** the clients show (`deadlineMs`): the deadline's while any unloaded slot moved in the last
  `kNetLoadQuietMs` (15 s); after that, the stall's (when the last of them stalls), if sooner.
- **Why 30 s:** the percent is the game's own load bar (`cLoadTimer`): it eases toward each of four step targets
  (43.5, 55, 93, 99) with time, so its whole percent moves often early in a step and then holds at the step's floor
  until the step ends (from ~17 s into the first step, ~12 s into the third). The test second PC loaded 23, 41, 16,
  16 and 14 s after the first PC in their five races (their logs: the first PC's hold, the second's `the go` lines); a
  load spending ~25 s in one step holds its percent still that long while working. 30 s covers that; a load that
  stops (a hang, a lost PC: no LOADING at all counts the same) goes AUTO 30 s after its last progress, before the
  60 s limit.
- **Log lines** (the race server): `slot 1 is loaded: 25.0 s after its connect, 24.0 s after the first loaded`; every
  5 s while waiting, `the go waits for slot 1: 50%, moved 15.6 s ago (stalled in 15.0 s); the deadline in 45.0 s`;
  `slot 1: no load progress for 30.0 s: stalled`; `the go (every load not done has stalled)`; `slot 1: its load
  stalled at the go: AUTO from tick 0 (it joins when loaded)`.
- **Test knobs** (a client; pc/net/netgame.cpp): `SSX3_NET_LOAD_DELAY=MS` holds the load's end until MS after its
  start, the percent sent rising steadily to 99 (a slower PC); with `SSX3_NET_LOAD_FREEZE=P` the percent stays at P
  instead (a stalled load) until the delay ends.
- **Loopback (win32 -O2, Race, 2 humans, the wait 60 s):** a 25 s slower loader: loaded 24.0 s after the first, the go
  `every player is loaded`, no AUTO; 40 s: 38.9 s, the same; frozen at 50 % (delay 90 s): stalled 30.0 s after the
  first loaded, the go `every load not done has stalled`, AUTO from tick 0, joined late (the bot's ticks handed over).
  0 bad hashes in every run.

### 33.2 The pause in a race

- **The cause:** `cGame::activatePauseMenu` reads START from `SSXApp->Inputs[getRiderCtrlID(...)]`: the descriptor's
  controller id, 1 for human slot 1 (the PS2's second pad). The race rebuilds that port's pad from the slot's samples
  each tick (PcRaceTickInput reads this machine's pad on port 0), but the pause check runs before the tick, on the
  device pads, and a PC has no pad on port 1. A client in slot 1 never opened the menu: the user was slot 1 in both
  Races and slot 0 in the Slopestyle events, where it worked. A base-build loopback (START by pad and keyboard every
  5 s): slot 0 opened 12 menus, slot 1 none.
- **The fix:** hook `pause_ctrl` (a host-only PC_HOOK line in cGame::activatePauseMenu, twice): online, the id is 0,
  this machine's pad, for the START read and the menu's owner.
- **A second fault, found by the test:** START in the countdown opened the menu over it; the race started under the
  open menu, the start dropped the menu but left its pause state on the stack, and every later menu took that state's
  flags (0xFFFFFFDF: the simulation stops) and stopped the race under it (both clients, a few ticks later all hashes
  stopped). Slot 0 had this before OL4. Hook `pause_hold` (one host-only line, first in activatePauseMenu): online,
  no menu before the race's start (race tick 0: the gates, the countdown; logged once).
- **Loopback (win32 -O2, Race, START by keyboard and pad every 5 s from the intro on):** both slots open and close
  the menu over the running race, 13 menus each, 278 hashes, 0 bad (before the fix: slot 0 12, slot 1 none; with
  pause_ctrl alone, START in the countdown stopped both races after ~20 hashes). With slot 1 stalled and on AUTO,
  slot 0 opened 12 menus; slot 1, after its late join, 3. The presses before the start log `no menu before the
  race's start`. Frames: the menu over the race at 16:9 and 4:3.

## 34. The sync before the go; each slot's round trip in LOADSTATE (protocol 13; round LS, 2026-12-08)

The user asked for a SYNCING moment once every rider has loaded (HUB.md section 35). `kNetProtocolVersion` is 13.

| Message | Change |
|---|---|
| `kNetMsgLoadState` (12) | after each slot's state, its round trip to the race server, ms (u16; 0xFFFF unknown) |
| `kNetMsgGo` (14) | unchanged; its time is `kNetGoSyncMs` later (below) |

- **The go's time:** `SrvGoCheck` sets `goNs` = now + OL3's lead (200 ms + the slowest round trip, at most 1000 ms) +
  `kNetGoSyncMs` (2500; the race server's `SSX3_NET_GO_SYNC`, ms, overrides; 0: none). The load cap's go has no sync
  (nobody is loaded). The load cap is counted again from `goNs` (OL4's rule), so the intros keep their window.
- **The GO's resends:** every 50 ms for a second from the decision (then as before), so a lost GO costs little of the
  window.
- **The client:** `PcNetLoadSyncing` (nethub.h) is 1 from the GO until the go's local time while this client is
  loaded and not started: the loading screen's SYNCING. While the go is ahead, each newer clock offset (the fastest
  round trip of the last 16 samples, which LOADSTATE's echoes keep bringing every 250 ms) works the go's local time
  out again. `PcNetLoadPings` gives LOADSTATE's round trips (the loading screen's cards).
- **Nothing else moves:** the go is the only time that changes; the barrier, the start, the AUTO deadline (60 s from
  the first ready, at the barrier) and the race's ticks follow it as before. nettest checks LOADSTATE's round trip
  with the new field (31, `kNetNoPing`, 1234).

## 35. The server's own pause (no AUTO from it), a lost link's hold that draws, the results' AUTO (round VF, 2026-12-08)

**What happened (0.2.3, the user's 3-player Jam on R&B, race 4):** the alpha VPS is a shared plan (2 vCPU) and its
hypervisor stopped the whole machine near the end of the race. The kernel logged two of the stops (its clocksource
watchdog's "Long readout interval": 1.5 s, then 8.9 s, 7 s apart; the watchdog sees only a pause that falls inside one
of its reads). The main PC's client log has eleven link-lost holds (0.04 to 7.5 s) between race ticks 10895 and 12148
that the server's log does not show (it saw no silence): most likely stops of the machine whose datagrams were still
delivered when it ran again. At the last one they were not: a paused machine receives nothing, so the race server's
first poll found all three slots silent for longer than `kNetAbsentMs` (500 ms); each went absent, the bot drove all
three from tick 12149 (AUTO, the Jam's scores frozen), and the results came out with every rider AUTO (the hub's tag:
bot ticks above 0; 50-54 ticks each). During the 7.5 s hold the client's window showed one still picture ("longest gap
between event pumps so far: 7.02 s").

**The fix, the server (pc/net/session.cpp `SrvPaused`, `kNetPauseMs` = 250):** `PcNetServerPoll` keeps the newest
poll's time. The receive pump polls every 2 ms and the game's frame once a tick, so a gap of 250 ms or more is the
server's own stop (its host's pause, or a stop of the process), not its players' silence:
- it logs `[net] server: the server was paused N ms (no poll meanwhile; tick T): its players' silence then is not
  counted`, and the report at the end says `the server's pauses N (the longest M ms)` (ssx3-ops counts the lines:
  OPS.md (private notes) section 13);
- each client's last arrival (`lastInNs`) and load move (`loadMoveNs`) move by the gap: no absent, no bot, no AUTO
  and no load stall from the pause. A player silent before it, or after it, counts as before: the gap is all that is
  taken out;
- the earliness' base (`lastCloseNs`, the newest close) moves by the gap too (below).

**The time base: the race resumes where it stopped (the shift).** The server's ticks follow the kernel's vblank
pacer (host/plat/eekernel.c), which delivers at most `VBLANK_CATCH_UP` (8) missed fields at once and drops the rest:
after a 9 s pause the server's race goes on 8 ticks from where it stopped, not 540. So the shift is what the server
already did; VF makes the session's clocks follow it. Catching up the 540 ticks instead (the pacer at 32x) would run
9 s of race in a burst with no player's inputs (the last ones repeated, or the bot) while every client fast-forwards
after it: far more disruption, and not built. The earliness' base matters: the inputs that come right after a pause
were measured against the close before it (-540 ticks, clamped), which sent the client's rate control into its +20%
catch-up for two seconds (the lead report's window) and into holds at the ring's reach.

**The fix, the client (pc/net/netgame.cpp `Reconnect`):** a hold with the link lost simulates nothing, so nothing
runs fast to hide: its pictures are no longer dropped after `kReconShowFrames`. The held frames are drawn (the race as
it stands under RECONNECTING...), as the hold meant (section 14), and the window presents and pumps its events every
frame. The other recoveries (a catch-up after the bot, a rejoin, a desync, a watcher's catch-up) still freeze the
picture after 30 frames. Before VF the window's events were still read during the frozen hold (the kernel's input
pump before each vblank: the play-test log has a focus change handled mid-hold), but the picture stood still and the
frame's own pump (the "longest gap" line) did not run.

**The test (tools/online/pause_check.sh; a server and one client, 2 game processes, a relay in the script):** a Super
Pipe Jam at The Junction, slot 1 on the bot from tick 0, the client riding slot 0 through the relay (+20 ms, 5 ms
jitter). Each pause stops the server's PID with SIGSTOP 10 s and 20 s after the start's announcement for 1.5 s and
9 s. On loopback a stopped process finds the datagrams queued in its socket, which hides the absent rule, so the
default mode (vm) also drops the client's datagrams in the relay while the server is stopped, as a paused machine
receives none; `--mode stop` leaves them queued, `--mode cut` cuts the player's own link (both ways, nothing stopped).

| Run (Linux -O2) | Server | Slot 0 | Client |
|---|---|---|---|
| 0.2.3, vm | absent at ticks 630, 1153 | the bot 271 ticks, 2 AUTO spells | holds 1.0 / 8.5 s; 10 + 416 dropped |
| VF, vm | paused 1643 ms, 9011 ms | the bot 0 ticks; finish at 3258 | holds 1.2 / 8.6 s; 0 dropped |
| 0.2.3, stop | (nothing) | no AUTO; finish at 3258 | 108 holds (10.4 s), 239 catch-up ticks; 7 + 418 dropped |
| VF, stop | paused 1543 ms, 9010 ms | no AUTO; finish at 3258 | 2 holds (9.6 s), 0 catch-up ticks; 0 dropped |
| VF, cut 1.5 s | absent at 586, back at 685 | the bot 99 ticks; its own result | 69 dropped (the catch-up) |

("Dropped": pictures not shown.) Every run: 0 bad hashes; the client's corrected timeline identical to the server's
from the countdown (compare_runs.py --corrected --realtime). Slot 0 finishes at tick 3258 in both VF pause runs and in
0.2.3's stop run: the race resumed where it stopped, the same race as without the pauses' AUTO. 0.2.3's stop run shows
the earliness' stale base (no AUTO there: the datagrams waited in the socket): after each pause the client ran its
+20% catch-up and held at the ring's reach 108 times. A pause costs the player a few corrections of their own rider:
the 8 caught-up ticks close before the client's re-sent inputs arrive (11 inputs missing over the two pauses, a
press carried as before).

**On Windows** (the win32 client, D3D11, its window hidden; the Linux server in vm mode through the same relay,
WSL's address): 0.2.3 put slot 0 on AUTO twice (the bot 197 ticks, 2 spells) and its window's longest gap between
event pumps was 6.87 s (the 9 s pause's hold, 369 pictures dropped). VF: "paused 1503 ms", "paused 9181 ms", the
bot 0 ticks, 0 pictures dropped, and the longest gap 2.69 s, the load before the race (0.2.3's load: 2.34 s); the
client's corrected timeline identical to the server's (3714 ticks).

**The results' AUTO (fork issue #8, added to VF; the same path):** a friend dropped, came back with Rejoin Race and
finished the race riding, yet the results said AUTO. Three places tagged a slot AUTO when the bot had ridden it at
all: the format's result (pc/net/format.cpp `PcNetFormatSlotResult`: `botTicks > 0`, though its header said
"finished or timed out under the bot"), the return screen's rows (pc/net/race.cpp `KeepResults`, which also ORed in
this machine's live AUTO mark at the end) and the hub's standings (tools/online/hub_stub.py: the finish line's bot
ticks above 0, a Showoff's or a Jam's `bot_ticks` above 0). Since VF, AUTO is presence at the event's end:
- a format (Showoff, Jam): `AwayAtEnd` = finished or timed out under the bot (`endedAuto`, the frozen score), or still
  on the bot when the event ended unfinished (a left race). The Jam / Showoff line's `auto` is the same value
  (simulation state, the same on every machine) and the return screen's rows take it as they are;
- a race: the hub takes the finish line's "the bot driving" (the bot at the rider's finish); the return screen keeps
  this machine's AUTO mark at the end (as before);
- `bot_ticks` and `spells` stay in the line and in the hub's rows (the bot's share, for a rating later); `frozen` is
  the line's `auto`.

Each machine logs the return screen's tags at the end: `[race] race N results: AUTO for 1` (rider indices) or `AUTO
for nobody (each rider its own result)`. pause_check.sh checks the tags in every mode: the Jam line, both processes'
results line and the hub's own parser (ssx3hub/races.py's `Race.standings` over the server's log: `0:own 1:AUTO`), and
gains `--mode rejoin` (a Slopestyle Jam at location 6: the client exits at race tick 600 without a goodbye,
`SSX3_NET_EXIT_AT`; a second process rejoins with `SSX3_NET_RESUME`, straight to the server, and finishes). On 0.2.3's
pause log the hub's parser gives `0:AUTO 1:AUTO` (slot 0 rode 271 bot ticks and finished itself); on VF's, `0:own
1:AUTO`. The rejoin run (VF, Linux -O2): slot 0 absent at 628, the second process rejoins at server tick 994 (about
6 s after the crash), catches up and takes the rider back at 1117 (the bot 489 ticks); it finishes at 12190 riding
(score 17974, the Jam line's `auto 0, bot_ticks 489, spells 1`), `results: AUTO for 1` on both processes, the hub's
`0:own 1:AUTO`, 420 hashes with 0 bad and the rejoin's corrected timeline identical to the server's (12631 ticks). The
cut run (above) is the same for a reconnect: its own result, the hub's `0:own`.

The test found one more thing, not changed: the server takes a connect from an address it knows for that
connection's repeat (`SrvConnect`: a lost accept, a loading client's keep-alive), so a rejoin from the old address
and port is not a rejoin. The test met it through its relay's single socket, so its rejoin goes straight to the
server. A real rejoin is a new process on a new port: only a NAT that maps it to the old public port would meet it.

**Limits:** a client gives up after 10 s of the server's silence (`PcNetClientPoll`), so a pause of more than about
10 s still ends the session; the heats' barrier wait (`kHeatWaitMs`, 20 s) and the load deadlines count wall time, a
pause included (unchanged: rare, and the riders' own clocks ran meanwhile).

## 36. A late join catches up behind the loading screen; the sound effects muted (round RJ, 2026-12-08)

**What was seen (fork issue #17):** Rejoin Race (and the .bat's `SSX3_NET_RESUME`) left the online loading screen at
once into a race thousands of ticks behind the server's: the dissolve started over the race's start with
RECONNECTING... ("the server's bot has our rider") on top, 30 pictures of the catch-up were shown, then the last one
stood still until the catch-up was done (the Jam test below: 2,343 frames not shown, the picture frozen about 1.6 s;
a late rejoin in a long race: 20 s and more). Meanwhile every sound of the race played at up to 32 times its pace: the
landings, the board, the crowd and the commentary of the minutes missed, in a burst. The loading screen's panel still
said what the race's go said long before ("READY  Starting  -  Player 2 on AUTO (60 s load limit)").

**Which catch-ups get the loading screen.** A *late join*: the race was under way when this client loaded (pc/net
`LateJoin`): a rejoin (ACCEPT's `started`: Rejoin Race after a restart or a crash, in a race or in any heat of a
match), a start that said late (the slot left to the bot at the start, START's late byte), or a load done after the go
(a slow loader on AUTO). Those come out of a loading screen anyway, and their catch-up runs from tick 0. Everything
else stays in place, as before (sections 14, 35): a reconnect within the race (the lost link's hold, which draws, and
the catch-up after the bot gives the rider back), a desync's recovery from a snapshot (N4), the .bat's desync reload,
and a spectator's catch-up. Those happen in the race the player is watching: a short loss (a second or less) recovers
in a few frames, a long one shows RECONNECTING... over the race as it stood. A cover would put a loading screen in
the middle of the race and take more than it hides.

**The cover (pc/net/netgame.cpp `CoverFrame`, pc/hub/hubload.cpp).** At the load's end (hook game_load_hold, where
round LS's crossfade starts) the screen asks pc/net (`PcNetCoverCatchUp`); for a late join the catch-up runs behind
it until the race runs at the server's present:
- the panel says SYNCING (LS's sweep along the cards and the segments) with "Joining the race..." until the race's
  ticks begin, then "Catching up  -  N%" (the race's tick over the server's as the client estimates it; never back);
  a late join's plate names no heat (it was "Heat 1 of N" whatever heat the match was in);
- one picture every 33 ms (30 a second) is drawn, and it is pc/ui's alone: the frame's game picture is dropped as a
  discarded frame's and the back end draws an empty list (the clear colour) under pc/ui's list and presents
  (`cNullGraphicsMan::setUiOnly`, `PcNetGlueDiscard(2)`). The race under the screen is never drawn, so the pictures
  cost the catch-up next to nothing. The other frames are dropped, as the catch-up's always were;
- the pre-race (the intro) is skipped at its first tick and runs fast (pc/net/prerace.cpp, as a free ride's);
- RECONNECTING... for the catch-up ("the server's bot has our rider", "catching up to watch") is not raised from the
  load until the handover, a few ticks after the cover's end; a desync or a lost link still raise theirs (a desync
  under the cover ends it: its own recovery follows, as before);
- it ends when the race runs at the server's present: caught up (CAUGHTUP sent; the handover gives the rider back about
  30 ticks plus the round trip later) with the tick rate back at 1.5 or below (a start that came late without a
  catch-up ends it at once); or when the session ends, the race finishes, or a desync reloads. Then the screen dissolves
  as at a race's start: whole over the first picture at the present for 250 ms (READY, "Caught up  -  in the race"),
  then gone over 700 ms (LS's timing).
`SSX3_NET_CATCHUP_COVER=0` leaves it out (the catch-up as before: RECONNECTING... and the frozen picture; the sound
effects are muted under the notice all the same); `SSX3_NET_COVER_PIC_MS=N` sets the pictures' spacing (a test's
software back end, whose every picture is a PNG).

**The sound effects (host/plat/audio.c `PlatAudioMuteEffects`).** Muted at EA's sound seam on the host, the game's
sound thread untouched (it runs, ticks and answers as always; pc/net/sndseam's recording is not involved):
- the SPU2 and IOP-CPU voices (the board, landings, collisions, the crowd's and the mountain's patches) are mixed into
  a bus of their own, whose gain goes to 0 in a quarter a buffer (43 ms at 512 frames) and back the same way;
- the EE mixer's voices (the streams: commentary, cheers, ambience; the music) are left out one by one at
  MIX_audioslice (hook mix_voice_out, src/ealib/seg_2B4578.c, `PC_HOOK_HANDLED`): the voice's frames are pulled as
  always, only their add to the outputs and the effect send is skipped (or scaled during the ramp). The music's voices
  play on: the song's two Pathfinder streams (0x11000001 and the overlay 0x11000002, as cSongInstance finds them) and
  the loading screen's loop (cSSXAudio's `mLoadingLoopHandle`, fading out as the screen leaves), looked up each frame
  on the main thread (pc/net/netglue.cpp `PcNetGlueMusicChannels`): the race's song starts under the cover and is heard;
- every voice keeps running (keys, envelopes, a stream's place, the driver's replies), so the restore is exact: the
  gain comes back when the screen starts to dissolve (250 ms after the cover's end). The mute is also on while
  RECONNECTING... is up (an in-place recovery's catch-up: its sounds at 32x), and comes off with RECONNECTED.
The log has both ends (`[net] client: the sound effects muted (why) / restored`, `[audio] ... muted / restored`) and
the levels: `[audio] the sound effects back after S s below full gain: meanwhile the SPU2 and IOP-CPU voices D dBFS
(left out), the output D dBFS (the music played on); the EE mixer's voices that played: K kept, M muted`.
Presentation only: no simulation word moves (the state hashes below), and the PS2 build is unchanged (the hook's line
is the host's: `PC_HOOK_HANDLED` is 0 there; elf_check byte-identical).

**Tests** (Linux -O2 loopback; the race server and one client process, then a second process that rejoins the
slot with its resume token, as Rejoin Race; a Slopestyle Jam at location 6 unless said):

| Run | Result |
|---|---|
| Before (fork add04b13), the Jam, the first client gone at race tick 1,800, the rejoin on the software back end with every picture dumped | The loading screen's last frame half dissolved over the race's start under RECONNECTING...; 30 pictures, then one frozen picture; caught up at 2,370 in 2,862 ms; RECONNECTED 1,647 ms after the notice (2,343 frames not shown); the catch-up's sounds in a burst |
| RJ, the same | SYNCING ("Joining the race...", then "Catching up  -  N%") until race tick 2,389; caught up in 3,236 ms (the cover 2,446 ms: 73 of its 2,409 frames drawn, pc/ui alone); READY, the dissolve at the present (962 ms), the handover at 2,423; no RECONNECTING...; 446 hashes checked, 0 bad. Sound: muted at the load's end (the loading loop kept), the race's song kept from the start (its channel looked up again), restored 14 ticks (250 ms) after the cover's end; meanwhile the SPU2 and IOP-CPU voices -13.2 dBFS left out, the output -24.6 dBFS (the music), 3 EE mixer voices kept, 15 muted |
| RJ's first try (the cover's pictures drawn with the race under them, 30 a second) | The catch-up took 5,961 ms on the software back end (its pictures cost 40 ms each): hence the pc/ui-only pictures |
| `tools/online/heat_start_check.sh --rejoin 3400` (a 2-heat Super Pipe Jam at location 11; null graphics) | PASS: the cover from the load through heat 1, the between-heats card and heat 2's barrier: caught up at 4,000 in 3,726 ms (cover 3,160 ms), the handover at 4,050; 165 hashes, 0 bad; the effects muted 3.47 s (-11.6 dBFS left out) |
| `heat_start_check.sh` (plain) | PASS |
| `tools/online/pause_check.sh --mode rejoin` (VF's; null graphics) | PASS: the cover 785 ms (caught up at 1,071 in 1,402 ms), the handover at 1,104; 422 hashes, 0 bad; the Jam line the server's |
| `pause_check.sh --mode cut` (the player's link down 1.5 s: an in-place recovery) | PASS: RECONNECTING... over the race as before (no loading screen); the sound effects muted from the notice (race tick 619) to RECONNECTED (688) |
| `pause_check.sh` (vm: the server's own pauses) | PASS |
| `SSX3_NET_CATCHUP_COVER=0` (the Jam rejoin) | As before RJ: RECONNECTING... and the frozen picture (the effects muted under it) |
| The determinism gates | sync test 0 failures over 8,927 rollbacks; classic identical at -O0 and -O2 (3,000 race ticks); net self-test PASSED on Linux and win32 |
| Builds (on fork b80a7d8d) | Linux -O2 / -O0, win32, server link; elf_check byte-identical (the hook's line is host-only); `pause_check.sh --mode rejoin` on the rebased build: PASS |

**Not covered, or open:**
- Windows: the pc/ui-only pictures go through the D3D11 back end's frame without draws (Draw returns at once; the
  resolve and the present as for a frame with no 2D) and the frame pacer; tested here on Linux's software back end
  and null graphics only. The user's first rejoin on Windows is the check (PLAYTEST.md (private notes) section 51).
- Seen in a test, not RJ's: a rejoin into a match's last heat whose catch-up is still short of that heat when the
  server ends the match (the goodbye) stays at the between-heats card: `ClientFrame` takes the goodbye as an end only
  before the start (`ended = kNetEnded && !g.started`) and `ClientHeat` waits on for a heat start that never comes.
  It took a slow catch-up (the software back end writing every picture as a PNG) to show it; a fix belongs with the
  heats (ClientHeat: a goodbye between heats is the match's end). Fixed by round HE: 36.1.
- A long race's rejoin still costs its catch-up's time (about 14 times real time on the test PC: a rejoin 5 minutes
  in waits about 20 s under SYNCING); a snapshot from the server would cut it (not built).

### 36.1 A goodbye between heats ends the match (round HE, fork issue #22, 2026-12-08)

**What was seen (36's open item):** a client between heats when the server says a plain goodbye (it exits: its match
over while a rejoin still catches up, the hub told it to exit, a shutdown) never left the between-heats card.
`ClientFrame` takes a goodbye as the race's end only before the start (`!g.started`, N3C), and `ClientHeat` handled
only the host's goodbye (`kNetByeHostEnd`, OL1a): it kept waiting for a heat's START that no server would send. Worse
when the START had come just before the goodbye: at its time the client rode the next heat alone, every other rider
predicted, and held at its finish for good (the results gate: "the finish tick 4212 is not confirmed (confirmed
3293)").

**The fix (pc/net/netgame.cpp `ClientHeat`, host only):** after its poll, any goodbye between heats (the session
`kNetEnded`) ends the match as the host's end does (`PcNetMatchEndAt(-1)`, match.cpp `EndByHost`): the match's results
so far in the log ("ended by the host", the heats played), the session over, the race left: at the next heat's barrier
by the abort (back to the front end: a hub client's lobby, with the results the service has), at the heat's end by the
leave. A goodbye inside a heat is as before (the client rides on to the heat's end with the frames it has, then this).
The same for a player who never left, a rejoin, and a spectator.

**Tests** (`tools/online/heat_start_check.sh --end-gap`, new: the 2-heat Super Pipe Jam at location 11, Linux -O2, null
graphics; the server told to exit by SSX3_CTL while the process under test is between heats; heat 1 ends at race tick
3292):

| Case | Before (fork d7255329) | HE |
|---|---|---|
| The player (never left); the server's exit 2 s into heat 1's card (held 60 s) | FAIL: on the card 20 s after the goodbye (heat 2's START came first: at its time, 57 s on, heat 2 alone and its finish held; 7 min in the first try) | PASS: the match ended at the goodbye ("1 heat complete"), back to the front end; 109 hashes, 0 bad |
| `--spectate 2400` (the player gone at 2400, a spectator in its place) | FAIL: on the card | PASS: the same; 99 hashes, 0 bad |
| `--rejoin 3400` (the rejoin in heat 2; the server's exit as its catch-up from tick 0 begins) | FAIL: through heat 1 on the frames it had, then into heat 2 alone (it had heat 2's START), still there 120 s later | PASS: the loading screen dissolved at the goodbye (race tick 1211), the rest of heat 1 at the catch-up's rate (32x), the match ended at its end (race tick 3293), back to the menus; 40 hashes, 0 bad |
| Gates (HE) | | `heat_start_check.sh` plain and `--rejoin 3400`: PASS; `pause_check.sh` rejoin, cut, vm: PASS; sync test 0 failures over 8,927 rollbacks; classic identical at -O0 and -O2 (3,000 race ticks); net self-test PASSED on Linux and win32; builds Linux -O2 / -O0, win32, server; elf_check byte-identical |

**Seen, not this round's (open):** a rejoin or a spectator that connects while the server is between heats gets no
frames until the next heat starts (between heats no tick closes); the start it is given is heat 2's ("the start in
53774 ms"). A gap longer than 10 s (the test's held card; a heat's barrier waiting for a slow player) makes it
give up ("the server is silent"). With the usual 5 s card the heat starts first.

### 36.2 The catch-up's crackle; the music holds its prepare phase (round AU, fork issue #41, 2026-12-09)

- **The crackle:** the mixer's gain ramp (`SNDMIXI_volramp`) mixed the first 16 frames of every voice whose volume
  had moved past RJ's mute, so a 94 Hz buzz of fragments leaked out. New hook `mix_voice_ramp`; the catch-up is now
  silent but for the music and the loading screen's loop.
- **The music:** while the sound effects are muted (the catch-up, RECONNECTING...), the song keeps the phase it had.
  A rejoin's song starts in the prepare phase, state 36, as before the gate. The game's own hold
  (`cMusicSys::SetHoldEvents`) keeps the race's state changes from the song. Hook `audio_world_painter` leaves out
  the world's music, mix and ambience triggers.
- **At the restore** the song gets the race's present state. `SSX3_NET_MUSIC_HOLD=0` turns this off.
- The details and the measurements: docs/port/AUDIO.md, "The rejoin's catch-up".

## 37. A career's uber choice rode online on one machine only: the ubers pinned and carried (round DS, 2026-12-11)

**What was seen (0.6.2, a live race):** a 2-player Super Pipe Jam at The Junction (2 heats, no AI). At race tick
2490 of heat 1 the server's state hash for the human's rider differed in one group, `r0.mat` (the root pose and world
matrix). Every recovery from the client's snapshots (ticks 2220, 1920, 1620) reached the same wrong hash at 2490;
the client left for the hub; Rejoin Race re-ran the race from the server's inputs and hit it again. The play-test report gave the lead: it happened each time they did their R1 + R2 uber at its second tier, an uber they had changed
in their career's uber-trick store.

**The cause, in plain words.** Which animation an uber trick plays is the player's choice: the career's uber-trick
store sets, per character, the second-tier variant of each of the six grabs that have ubers (L2, L1, R1, R2, L2 + L1,
R1 + R2). The game reads that choice at the trick (`cBEBAGTInterface_getUberAnim` -> `chooseUberVar`, from uber level
5) not from the character records the online race pins (`cBELibrary_profileLib`, round N6) but from the BAGT
interface's staged copy of them, `cBEBAGTInterface_stagedTricks` ([3 profiles][10 characters], filled by a save's
load). The online race never pinned that copy. So the test machine played their chosen R1 + R2 animation (variant
2) and the server, with no save, Kaori's default (variant 9): a different root pose from the trick's first frames.
It was not a Windows / Linux difference: the Windows build gives the server's hashes for these inputs (below).

**Confirmed from the race's input log (kept privately, not in the repos):**
- slot 0 held R2 then R1 + R2 with Square (the uber) from tick 2440 to 2493; its L2 + L1 uber at ticks 1188-1235,
  where the hashes agreed, is the character's default on the user's save;
- the release's Linux server and its Linux client twin re-run the log: MATCH, 0 of 302 hashes differ;
- the release's Windows exe re-runs it with no save: MATCH, 0 of 302;
- the fixed server, slot 0's R1 + R2 second tier set to each offered variant in turn: variant 2 gives exactly the
  client's hash at 2490 (60bf7987...), the others other hashes;
- the release (Linux client twin) with a synthetic career save whose only change is Kaori's R1 + R2 = 2
  (`save_fixture.py --raise 0 --ubers 1:5=2`): the client's hash at 2490 again; the release's Windows exe with that
  save: the same hash at 2490 (60bf7987...), the user's case on Windows.

**The fix (fork: pc/net/race.cpp `ApplyUbers`, the descriptor's `ubers` lines, the hub).**
- **Pinned:** at a descriptor race's load every profile's staged trick records are the boot profiles' (`discard`'s
  copy), the player's own are kept and put back after the race (and for the results' ticks, as the attributes:
  round G2's tables). With no `ubers` line every machine rides the characters' defaults.
- **Carried (the player keeps their choice online):** the client sends each ranked rider's career uber choices with
  its Riders list (`"ubers"`: six second-tier variants per rank, `PcRaceOwnUbers`, beside round H4's looks); the hub
  writes `ubers <slot> v v v v v v` for each human's assigned rider; every machine applies it to the record that
  slot's rider reads (`ubers 0 2 2 3 3 2 2` for the user's Kaori). The parser takes only variants the store offers
  (2 .. the grab's variants - 1). The hub writes the lines only when the race server takes them (its exe's text) and
  every human's client sent its ubers: a client before this round refuses the key, and then everyone rides the
  defaults. Two humans on one profile with one character share a record: the first one's choice stays (as looks).
- **The state hash's `stats` group** also covers each rider's twelve uber variants as `chooseUberVar` returns them,
  so a machine that rides another choice differs from the race's first tick, not at the trick. All hashes change
  with it (a 0.6.2 input log is checked with its own release, as before).

**The class swept: what a save puts in this process that a race reads.** A save's load
(`cBESaveInterface::loadSaveGame` / `loadSaveProfile`) writes the character records, the player records, the options
and the top-5 tables, then refreshes five working copies (`discard`). Each against the race:

| Written by a save | Read in a race | Online since |
|---|---|---|
| `cBELibrary_profileLib` (stats, gear, relations, missions, trick records) | yes | pinned to the boot's (N6) |
| `cBEStatInterface_currentStat` (the attributes' working copy) | yes | pinned, stats_max (N3F) |
| `cBEBAGTInterface_stagedTricks` (the ubers' working copy) | yes: the uber getters | **pinned + `ubers` lines (DS)** |
| `cBELibrary_playerDB` / `tempPlayers` (name, control map, dual shock, the 0x11 byte) | yes | the descriptor's slot lines (RS) |
| `cBERules_mRules` (My Rules, bragging rights incl. NoUberTricks) | yes | pinned to the boot's (H3) |
| `cBELibrary_highScores` (top-5 tables) | the event's end | kept and put back (RS) |
| `cBELibrary_optionDB` / `cBEOptionInterface_mOption` (sound, language, screen, HUD, replays) | presentation only | not needed |

Stance, weight and scale come from the character table (`cBELibrary_characterDB`, disc data: the data hash); the
grab and tweak animations and points from `kGrabDB` and the points table (disc data). Controller set-up: the
descriptor's control map; a PC binding acts before the pad sample is sent, so every machine gets the same inputs.

**Tests** (the input log is private: run locally, never stored; the fixture saves are synthetic, from the game's
own boot records):

| Run (the race's 9,067 ticks, both heats) | Release 0.6.2 (a70a1d1c) | DS |
|---|---|---|
| Linux server, no save | MATCH (0 of 302 hashes differ) | the reference |
| Linux client twin, no save | MATCH | identical to the server's, tick for tick |
| Windows exe, no save | MATCH | identical |
| Linux client twin, the user's case (save: Kaori R1 + R2 = 2) | the client's hash at 2490 | identical |
| Windows exe, the user's case | the client's hash at 2490 | identical |
| Linux client twin, every uber rotated (`--ubers rotate`) | | identical |
| Windows exe, every uber rotated | | identical |
| Linux -O0, every uber rotated | | identical |
| The descriptor's own choice (`ubers 0 2 2 3 3 2 2`) | | differs at the first tick, group `r0.stats` (the rider rides the choice: before the hash change it gave the client's hash at 2490, above) |

"Identical": `compare_runs.py --realtime` (from the countdown, the presentation stream aside) over 9,069 ticks. The
DS builds' hashes all differ from the 0.6.2 log's (the stats group's new fields); they are compared with each other.

- **End to end (Linux loopback, the hub stub, the DS server and two headless clients):** a 2-human Super Pipe Jam at
  The Junction, the first client on a career save with every uber rotated: its riders call carried them, the hub
  wrote `ubers 0 4 3 3 3 2 4` (its Zoe) and `ubers 1 ...` (the other client's defaults), the second client rode the
  first's choice ("its own record differs in 6"), 295 hashes checked on each client, 0 bad, 0 desyncs.
  `hub_check.sh --save fixture` now makes that save (every uber rotated): the gate's case for this class.
- **Gates:** classic identical at -O0 and -O2 (3,000 race ticks); net self-test PASSED on Linux and
  win32; builds Linux -O2 / -O0, win32, server; elf_check byte-identical; fmt 0 SHORT, override 0, trap 0, ODR 4
  (-O0) / 5 (win32), within their baselines; pun_check 91 283 55 0 1; the hub self-test OK (its new ubers checks).

**The design follow-up (proposed, not built): what a player should see after a desync that cannot be recovered.**
Today the client leaves for the hub, and Rejoin Race re-runs the race into the same divergence, so the player bounces.
- *Spectate in place, the bot riding* (DESIGN.md 4.6.3's plan for a second desync): the client keeps the race's
  frames and the results, hashes no longer checked, a banner says the race is being watched. The view of the
  player's own rider may drift where the divergence is (here a pose), the race itself is the server's. Cost: small
  to medium (the spectator path exists; about one round with its tests).
- *Hide Rejoin for that race:* the client tells the hub why it left; the hub offers Back to lobby instead. Cost:
  small (a reason in the leave call and a flag; a fraction of a round). Stops the bounce, loses the race.
- *Refuse at the load instead of mid-race:* LOADSTATE carries the race tables' hash after the descriptor is applied
  (profiles, attributes, ubers); a mismatch is reported before the go with the group that differs. Cost: small. With
  this round's hash change a pick mismatch already shows at the first tick.
- *A portable state transfer* (the named simulation state, not byte images: DESIGN.md 4.6.4): recovers anything,
  but every simulation structure and its pointers would need a portable form. Cost: large (several rounds); not for
  the alpha.
- Recommended: hide Rejoin and spectate in place now; the load check next; state transfer later if ever.

## 38. Online races on imported tracks: the track line, its content hash, pc/tracks rolled back (round TN, 2026-12-12)

Release 0.7.0 ("Track Packs", a forced update with round DS's uber picks) races the Track Packs courses online
(alpha A7). This round is the netcode's side; the hub's lobby, its track list and its popups are round TO's, the
converter's manifest round TP's.

**The descriptor's track line.** `track <pack> <ENGINE> <world> <hash>`, with `location 22`, `path 2`, `bam 1`:
- `pack`: `tricky` (SSX Tricky), `ssx` (SSX (2000)) or `custom`; `ENGINE`: the converted course's base name, 1-11 of
  `A-Z 0-9 _` (`TRK_GARI`, `OG_SNOW`; the world loaded is `<ENGINE>_R`, `_S` or `_F`);
- `world`: `race` (mode 0, event 0: Race, AI allowed), `freestyle` (mode 1, event 1: Slopestyle as Jam or Showoff),
  `freeride` (mode 4, event 12, with `freeride 1`: Free Ride); `PcNetTrackCheck` refuses any other pairing;
- `hash`: the course's content hash, 64 hex digits (below). No protocol change: the descriptor is text, and a 0.6
  client cannot join a 0.7 race anyway (forced update).
Every machine loads the course as the Track Packs menu does (`PcTracksRaceLoad`, `PcTracksSkyLoad`,
`PcTracksEnter` at location 22: pc/net/track.cpp `PcNetTrackEnter`), after dropping any Track Packs pick, so the
single-player rules (standalone Slopestyle and Free Ride) never apply online.

**The content hash** (pc/net/track.cpp `PcNetTrackHash`; round TP's manifest.json writes the same, tools/tracks
`content_hash` over `track_files`): BLAKE2b-256 (Monocypher) over the course's files in the mounts' `/DATA/WORLDS/`:
`<ENGINE>.JSON`, `<ENGINE>.SSH` (its picture), `<ENGINE>_F.BIG`, `<ENGINE>_R.BIG` and `<ENGINE>_S.BIG`, those there;
in the byte order of their file names; each fed as its file name in UTF-8, a 0 byte, its size as 8 bytes
little-endian, then its bytes. Garibaldi's (today's converter) is `4d4d0dcf...`; 49.6 MB hash in 130-200 ms. It is
computed at each check (no cache: a pack converted again while the game runs counts at once).

**The connect's data hash is unchanged:** the retail simulation files, plus the dev selector's track (`SSX3_DEV_TRACK`)
as before. Installed packs never join it (the brief's claim that every mounted imported world joins it was not so: only
the dev selector's track did), so a machine's packs never matter to a retail race, and an imported race's course is
checked by its own content hash instead.

**Refused before loading, with the reason** (pc/net/track.cpp `PcNetTrackReady`):
- a server started with the race (`SSX3_RACE`) stops at its boot: `FATAL: SSX3_RACE: <file>: <reason>`; a hub
  server's next race (`Open`): `FATAL: server: <reason>`;
- a client checks after the server's accept and before any load: the session fails with `refused: <reason>` (the
  hub's popup text; a client without the hub exits 3), and says goodbye.
- The reasons (under 160 characters, for the hub's popup): `the race's imported track (<ENGINE>, <pack name>) is not
  installed: add the <pack name> track pack`; `... (<title>, <pack name>) has no <world> world here: convert its pack
  again`; `... is another conversion here (<8 hex>, the race's <8 hex>): convert its pack again`; `... cannot be
  read here`. Pack names: "SSX Tricky", "SSX (2000)", "Custom".
- The hub stub's capability marker for this round's servers: the exe string `the race's imported track`.

**Determinism: what pc/tracks kept outside the rollback set (the bugs, in plain words).**
- *Per-tick rings that a restore could not reach.* Each imported-track behaviour (the delayed toggle groups, the lap
  counter's state, the Cracked panes' hits, the catch-up's updates, the reset path's leads) kept its per-tick state
  in a ring of 64-256 ticks outside the rollback set, keyed by tick. A rollback restores at most 32 ticks back, but a
  desync's recovery restores a snapshot 5-15 s old (300-900 ticks): the ring then held another tick's entry and the
  behaviour started from its start state, and the state hash never looked at it, so the drift showed later as an
  unrelated group. Now that state lives in one page-aligned 4 KB page (pc/tracks/sim.cpp) in the rollback set (its
  13th range, "track", only while an imported track is entered) and is hashed into the clock group (retail hashes
  unchanged); each ring is down to the tick's own entry, since the set restores it.
- *Reset leads keyed by a pointer:* the reset path's per-rider leads were keyed by the rider object's address; now by
  its AI index (the same on every machine and after a restore).
- *A node freed under a bucket walk (a crash, also offline):* on Merqury City's Slopestyle with 2 or more riders, a
  debounce node's expire script (MakeDead) deletes the object node after it in bucket 1 at race tick about 1,270. The
  PS2 then calls the dead node's update through the base vtable (empty) and goes on; the host keeps its vptr in the
  block's first word, which the free overwrites, and crashed (the baseline build too). pc/objwalk.cpp watches the
  walk's next node (src hooks `bucket_update`, `objnode_life`) and leaves a destroyed one's update out, as the PS2.
- Round TF's additions (rider rule `ground_motion`, hook `anim_ground_still`, `track_path_init`) read the race's
  loaded rules and the riders' own state: nothing to add.

**The formats on location 22.** Race: SSX 3's AI and contact rules; the catch-up of the imported course's own (Tricky's
round R4C) does not run online (path 2): SSX 3's rubber band. Slopestyle as Jam (pickups per rider: the format page)
and Showoff on a course with a freestyle world, the clock the course's own Showoff clock (`PcTracksShowoffClock`;
untimed where it is 0, as Untracked's: the lobby should offer Slopestyle only where a clock exists). Free Ride:
location 22 is one course (pc/net/freeride.cpp `Course`): riders start on its gate, with finish zones a rider rides it
again from the gate; at the session's end a client goes back to the menus (the lobby with the hub). Heats: as on SSX
3's courses.

**Tests without the hub: `tools/online/track_check.sh`** (a server and one client from a descriptor with the track
line; race, jam, freeride; another client exe or the Windows exe; client mounts none or another conversion; retail
races with packs on either side; a forced desync; expected refusals). Results:

| Gate | Result |
|---|---|
| Sync test (offline, 2-frame wrong guesses every 2nd tick, K8), -O2, the rebased build: Race (2 humans + 4 AI, 8,000 race ticks) and a 6-human Slopestyle Jam (7,600) on Garibaldi, Merqury City, Aloha Ice Jam (Tricky), Snow Dream and Mesa (SSX (2000), converted after TF2) | 10 of 10: 0 failures over 79,710 rollbacks (Merqury City's Jam crashed before the bucket-walk fix) |
| The same at -O0 (4,000 ticks): Garibaldi and Snow Dream, Race and Jam | 4 of 4: 0 failures over 16,684 rollbacks |
| Linux server + Linux client (-O2), whole Race 2 humans + 4 AI: Garibaldi / Snow Dream | 607 / 414 hashes, 0 bad, 0 desyncs; both humans finish |
| Linux server + Linux client (-O2), Slopestyle Jam, 2 heats: Garibaldi / Snow Dream | 1,166 / 591 hashes, 0 bad; the match lines agree, "ended complete" |
| Forced desync (Garibaldi Race, the client's rider moved at race tick 1500) | the server's 1 DESYNC; the client resynchronised from race tick 1320's snapshot in 155 ms, no reload; the race finished |
| A retail race (Snow Jam) with the packs on the client only / on the server only | both connect: 535 / 535 hashes, 0 bad |
| A client without the pack / with another conversion | refused before any load, exit 3: "... is not installed: add the SSX Tricky track pack" / "... is another conversion here (9786d3e4, the race's 4d4d0dcf) ..." |
| A server without the pack | stops at its boot: "FATAL: SSX3_RACE: ...: the race's imported track (TRK_GARI, SSX Tricky) is not installed ..." |
| The dedicated server (`ssx3_server`) + a Linux -O0 client: whole Garibaldi Race / Snow Dream Jam (2 heats) | 607 / 609 hashes, 0 bad; the Jam's match lines agree, "ended complete" |
| Forced desync on Mesa Blanca (SSX (2000), 183 toggle triggers: the delayed groups' state), the client's rider moved at 1880 | resynchronised from race tick 1620's snapshot, 274 ticks back (past the old 256-tick rings) in 472 ms; 844 hashes, the forced one bad, 1 DESYNC, no reload |
| Free Ride, 2 humans, a 120 s session on Garibaldi (the dedicated server + an -O0 client) | ended by the timer at race tick 7200 on both machines; 239 hashes, 0 bad |
| A Windows client (win32 -O2, from %TEMP%) against the Linux dedicated server at WSL's own address: whole Garibaldi Race | 616 hashes, 0 bad, 0 desyncs |
| The same, Snow Dream Jam (2 heats) | heat 1 in step (306 hashes, 0 bad); during heat 1's standings the client heard nothing for 10 s ("the server is silent: giving up") and left. Linux clients pass the same race (591, 609 hashes): most likely WSL's NAT dropping the server's packets while the client sends none between heats, not the track; a retail 2-heat Jam with a Windows client against a WSL server would tell (TODO.md (private notes)) |
| classic_check (retail, 3,000 race ticks) | identical at -O0 and -O2 |
| Builds; static gates | Linux -O2 / -O0, server, win32 link; elf_check: retail checksum, hybrid byte-identical; override 0 findings (191 hooks); fmt 0 SHORT; trap 0 (all four); ODR 4 (-O0) / 5 (-O2, win32), within baselines; pun_check 91 283 55 0 1; net self-test PASSED on Linux and win32 |

## 39. A leave asked inside a game frame is made between frames: the results' leave crash (round CF, 2026-12-12)

**The crash** (0.7.0, the play-test). After a 2-player online Slopestyle Jam on SSX Tricky's Tokyo Megaplex:
the results, "back to the menus (the player's choice)", then `exception 0xC0000005 at 0x002B83A5 (read 0x00000018)`.
Symbolised against the release's objects (`releases/0.7.0-alpha+8cc92240/build_win`, llvm-symbolizer, image base
0x00100000): `cGame::activatePauseMenu` (its inline `IsReady_1840`), from `cGame::update` (`updateState_2306B8`).
The controller id was -1 (ecx): `SSXApp->Inputs[-1]` is `InputPads[1]`, and its first word (0x18) was read as a
pointer.

**Why.**
- The results' choice 8 runs in `cOVStateManager_update`. That is inside `cGame::update`, after `canUpdate_2306B8`,
  the only place where the frame looks for the next module.
- Hook `net_results_leave` called `LeaveToMenus` right there: the player's own records back (`RestorePlayers`), the
  race's hooks off (phase idle), then `cGame_exit`.
- The frame went on into `updateState_2306B8` and `activatePauseMenu`. That reads each local rider's controller id
  from `tempPlayers[raceDB.playerID[i]]`: now the player's own record. Its id is -1 (no pad) on a machine whose menus
  never gave player 1 a pad, and `pause_ctrl` (port 0 online) was off with the race.
- The 2003 network game's leave (choice 8 there: `cGame_exit`) ran the rest of its frame with its records intact.
- The time-out's leave never crashed: `race_hold` makes it at the frame's top, and `cGame_exit`'s next module stops
  that frame's update.
- `PcRaceLeave` (the online pause menu's Quit, the host's end of a match, a free ride's end) also left from inside the
  frame.

A fresh test client's records are zeros (controller 0), so the leave read port 0 and nothing showed: the loopback
gates never crashed. On the test machine the record had -1 (the crash's register); which menu leaves it is open
(TODO.md (private notes)).

**The fix** (pc/net/race.cpp, pause.cpp, rollback.cpp).
- `LeaveAsk` notes a leave asked inside a frame: the results' choice, and `PcRaceLeave` (the race is over at once: no
  abort, no results).
- `LeaveAsked` makes it between frames: the profiles unpinned, then `LeaveToMenus` (the race's tables dropped, the
  player's own records back, `cGame_exit`). It runs at the frame's end (hook `update_end` in rollback.cpp, first runs:
  `PcRaceFrameEnd`), or at the next `race_hold` (a frame held before its end).
- `pause_ctrl` now reads port 0 for any controller id outside the two pads, in any game (logged once). The PS2 game
  reads past the array there too (`Inputs[-1]`).

**Test switch.** `SSX3_RESULTS_PRESS=S[,S...]` presses Cross S seconds into a descriptor race's results (each once,
at most 8). The overlays go on as a player's presses take them, to the final standings' choice.

**Proof** (round CF; Linux -O0 builds; a loopback of the race server and one client, slot 1 the server's bot,
unless named). The precondition, the player's own record 0 with controller -1, came from a scratch switch of the
test builds only (`SSX3_CF_OWN_NOPAD`, not in the fork).

| Run | Result |
|---|---|
| Base code (fork 265d69c4 + the test switch), Megaplex Slopestyle Jam (`TRK_MEGAPLE_S`), 2 humans, the results' leave at 1.5 s | the play-test crash: `signal 11: address 0x00000018` in `IsReady_1840` < `cGame_activatePauseMenu` < `updateState_2306B8` < `cGame_update` < `cAppMan_mainLoop`, right after "back to the menus (the player's choice)" |
| The fix, the same run | the menus (pc/ui's results screen, the front end); both exit 0; 784 hashes, 0 bad; no `pause_ctrl` fallback line (the leave between frames alone) |
| The fix: a retail Slopestyle Jam (location 6), 2 humans | the menus; both exit 0; 466 hashes, 0 bad |
| The fix: an imported Race (SSX (2000) Snow Dream, `OG_SNOW_R`), 2 humans + 4 AI, ridden to the results | the menus; both exit 0; 434 hashes, 0 bad |
| The fix: the host's end (descriptor `end 2400`, Garibaldi Race): `PcRaceLeave` | "race 1 left after race tick 2400", the menus; both exit 0; 79 hashes, 0 bad |
| The fix, offline (lockstep descriptor race, Garibaldi Race, 2 humans + 4 AI), the results' leave | the menus, exit 0 |
| The base code offline (the lockstep race above, the same precondition) | the same crash after the leave |
| A Windows client (win32 -O2, from %TEMP%) against the Linux server (-O2) at WSL's address, Megaplex Jam, slot 1 the server's bot, the results' leave | the menus; both exit 0; 790 hashes, 0 bad |
| Two clients, rebased on fork 430898b5: the Windows exe (win32 -O2) in slot 0, a Linux one (-O2) in slot 1, Megaplex Jam, both leave from the results | the menus on both; the server and both clients exit 0; 828 / 829 hashes, 0 bad |
| The simulation's gates on the fix | classic race identical at -O0 and -O2 (3,000 race ticks); the sync test (Garibaldi Race, K8, 2-frame wrong guesses): -O0 4,000 ticks 0 failures over 4,171 rollbacks, -O2 8,000 ticks 0 over 8,171; `track_check.sh` (-O2) Garibaldi Race PASS (607 hashes, 0 bad) and Free Ride (its end: `PcRaceLeave`) PASS (239, 0 bad); `net_selftest.sh` PASSED |
| Builds; static gates | Linux -O0 / -O2, win32 -O2 link; elf_check: retail checksum, hybrid byte-identical; fmt 0 SHORT; override 0 findings (191 hooks); trap 0 (-O0, -O2, win32); ODR 4 (-O0) / 5 (-O2), within the baselines; pun_check 91 283 55 0 1 |

## 40. Rollback load: neutral input past the line, coalesced rollbacks, a load test (round NC, 2026-12-13)

**The user's race** (0.7.1, three clients, Garibaldi then Megaplex; the logs read, not kept). Corrections on 60-75 %
of ticks on every client (`[net] client at tick` lines); 0 bad hashes. The fast PC: 13,583 rollbacks, mean depth
4.1, no catch-up. The tester at 95 ms: mean depth 8.4, 8,646 catch-up ticks. The slow PC (50 ms): mean depth 9.0,
1.34-1.42 ms a re-simulated tick, 13 ms a rollback, 9.3-9.9 ms of rollback work a frame on average, 40-70 ms at most,
12,314 catch-up ticks: behind, the client runs up to 32 ticks a frame, deeper rollbacks follow, and the frames
stretch to 20-80 ms.

### 40.1 A finished rider's pad is never read: neutral input past the line

**Why it mattered.** Past its finish a player still holds the stick or mashes buttons (spectating, the results).
Its client kept sending those pads, and every other client predicts each slot's input from its newest confirmed one:
each change was a correction there, and a rollback, for a rider that no longer moves by its pad.

**The proof that no pad of a finished rider is read.**
- Code: `pc/net/race.cpp` `PcRaceTickInput` is the only way a slot's samples reach its `cInputPad`, and it gives a
  slot whose rider has finished (`cRider::mFinishTime >= 0`, simulation state, the same on every machine at a tick)
  a neutral pad at each tick (the 2003 game's `stopSyncInput`). The spectate controls (`pc/net/spectate.cpp`) read
  the device (`SSXApp->InputPads[0]` outside the tick), the online pause menu reads the device
  (`PcNetPauseNeutral`), and the results are the server's gate.
- Test: `tools/online/finish_input_check.py` re-runs a race server's input log (SSX3_NET_REPLAY) in variants that
  differ only in one finished slot's pad (mashed: every button and stick random, a new pad each tick, from its finish
  crossing + 1 to its heat's end). Every such re-run keeps every state hash of the log (MATCH); a control that mashes
  the 60 ticks before the crossing changes them (MISMATCH), so the test sees a pad the simulation reads. Results:
  section 40.5.
- Free Ride is the exception by design: its finish zones are no game finish (`PcHook_freeroam_finish` clears it;
  `mFinishTime` stays -1), the rider rides on to its next lap, and its pad is read: mashing between a free ride's
  finish line and the next lap changes the hashes (MISMATCH, as expected), and the neutral input never engages there.

**The fix** (`pc/net/netgame.cpp` `FinishNeutral`, client side). The input sent for tick T is neutral once the finish
is final: the local rider past the line at the end of the newest tick no correction can change (the confirmed tick,
before the rollback done this frame and any rollback put off), and at the end of tick T - 1 in this frame's run (the
state tick T reads its pad against). Each tick end, first run or re-simulated, records the rider's finish in a ring
(`finTick` / `finYes`). So the neutral input starts a rollback's depth after the line (4-8 ticks in the load test)
and never touches a tick whose rider might still race. A heat's restart (lockstep) or a free ride's next lap (at a
tick the final finish sets) makes the rider race again on every machine at the same tick, and the pad goes out
again from there. The spectate controls stay local (the device). `SSX3_NET_FINISH_NEUTRAL=0`: the pad as before.
The client logs "our rider is past the line (final at race tick N's end): the input sent is neutral from race tick
M" and, at the race's end, the ticks it sent neutral that were not.

### 40.2 Coalesced rollbacks

**Why.** With corrections on 60-75 % of ticks, a client rolled back on most frames, each time re-simulating the whole
depth. On a slow machine (1.3-1.5 ms a re-simulated tick, 8-10 ticks deep) that is 12-14 ms of a 16.7 ms frame:
the frame overruns, the client falls behind the server, its catch-up runs several ticks a frame, and the rollbacks
get deeper (the user's slow PC: 12,314 catch-up ticks, frames of 40-70 ms).

**The change** (`pc/net/netgame.cpp` `CoTop` / `CoDefer` / `CoLevel` / `CoCost`; `pc/net/session.cpp`
`PcNetClientPeekTick` / `PcNetClientTakeRollback`, `PcNetClientBeginTick` split in two). A correction's rollback is
done at most every k ticks; meanwhile newer corrections join it (the earliest tick wins) and the corrected inputs
enter the race's timeline at once, as when a rollback is done. One rollback then covers several corrections.
- k is adaptive: the lowest k (1-4) whose expected rollback work per tick is within 3 ms (`CoCost`: the measured
  re-simulated tick and fixed cost, the depth and the corrections' rate, EWMAs; a lower level only within 80 % of
  the budget). A fast machine stays at 1 (every correction at once, as before).
- At most one rollback per drawn picture: while a catch-up drops pictures, rollbacks wait for the next drawn one.
- A rollback is done at once, whatever k, wherever the confirmed state is needed: a lockstep's ticks (a heat's end,
  a free ride's commit: `lockFrom` and the tick before), the finish watch (`watchFrom`), a finish asked for (the
  results gate), a session not the player's (catching up, watching, a resynchronisation, a reconnection, the cover),
  the ring's reach (the tick would leave it, or the hold's depth, at the next top), the prediction cap, and the
  frame budget (it would cost more than 7.5 ms a tick later and does not now).
- While one is put off: no state hash at or after its tick is compared (`CliCheckHashes` already waited for
  `pendingRollback`), the results gate's confirmed tick stays before it, and the snapshots keep only hash-confirmed
  states. Confirmed inputs enter the timeline as before.
- `SSX3_NET_COALESCE=0`: every correction at once (as before); `1`-`4`: a fixed k; `SSX3_NET_COALESCE_BUDGET=AVG,MAX`
  (us; default 3000,7500). The overlay's ROLLBACK box shows the level ("T x4"); a log line every 600 ticks and one
  for the race: `[net] client: rollbacks, ...` (the level's ticks, the rollbacks done and put off and why, the work a
  frame, the model's numbers, the depth's parts, the corrections and those of finished riders).

### 40.3 The depth's parts

A client's depth (ticks from a tick's top to the frame that confirms it) is the time from its tick's top until
the server's closed frame for it is in hand: depth x 16.68 ms = rtt + send + lead + wait.
- **send**: from the pad's sample (the tick's top) to its send. Before NC the input went out at the tick's end, after
  the frame's rollback and update: 1.5-2 ms on a fast PC, 11-16 ms on the slow one.
- **lead**: the input's earliness at the server (the time dilation's target: 1 tick + the arrival spread's 1st
  percentile, REVIEW_v2 R5).
- **wait**: from a frame's receipt to the tick top that takes it (`PcNetClientPeekTick`; half a frame on average:
  the quantisation of the rest).
Measured over the race while the local rider races (the finish watch runs behind on purpose), `[net] client:
rollbacks, the race` lines (ms):

| Client (load test) | rtt | send | lead | wait | = depth (ticks) | measured depth |
|---|---|---|---|---|---|---|
| fast (`lat=30`), sent at the end | 31.8 | 1.6 | 22.1 | 9.3 | 3.9 | 4.0 |
| fast, sent at the top | 31.9 | 0.0 | 21.2 | 11.6 | 3.9 | 4.0 |
| far (`lat=100`), sent at the end | 105.4 | 2.1 | 23.5 | 10.0 | 8.5 | 8.9 |
| far, sent at the top | 105.6 | 0.0 | 22.8 | 5.1 | 8.0 | 8.3 |
| slow (`lat=100`, `SSX3_NET_SLOW`), sent at the end | 108.5 | 11.3 | 30.6 | 6.6 | 9.4 | 10.0 |
| slow, sent at the top | 111.1 | 0.0 | 24.7 | 7.0 | 8.6 | 9.0 |

(Both with coalescing; the slow client's own late inputs and catch-up in the old behaviour kept its lead at 6 ms
and its depth at 8.5: it ran behind, its inputs nearly late.)

**What could shrink the depth without more late own inputs:**
- **The input sent at the tick's top** (built, now the default; `SSX3_NET_SEND_EARLY=0`: at the end). The send part
  goes, and with it its variation in the lead's spread: the slow client a tick less deep (10.0 to 9.0), the far one
0.6 (8.9 to 8.3), the fast one unchanged (its send was 1.6 ms).
- **The server closes a frame as soon as every slot's input for it is in** (not built): only closed frames go out,
  so a player sees no input of the tick before sending its own (REVIEW_v2 4.5 allows "forward only closed ticks";
  NR2 B dropped forwarding single inputs early). The depth would lose the smallest lead among the race's players at
  the server: 22-25 ms here, about 1.3 ticks for every client. To weigh: slots on the server's bot (their input is
  made at the server's tick), and the server's pacing of its own simulation.
- Not without late inputs: a smaller lead target (each 0.5 tick less is 0.5 tick less depth, and more own inputs
  late: each one is a correction of the own rider on every machine).

**Input delay** (the user's decision; not built). D ticks of delay take D ticks off every client's depth and add
D x 16.7 ms between a press and its rider on the player's own screen (today 0: the press moves the rider in the same
frame). On the slow client (9 ticks at 1.35 ms a tick): 1 tick, a rollback 10.9 ms instead of 12.4; 2 ticks, 9.5
ms; 3 ticks, 8.1 ms.

### 40.4 The load test (`tools/online/load_test.sh`)

A reusable loopback race under rollback load (Linux host build, plain UDP, headless): a race server and three
clients (4 processes), 3 humans + 3 AI on Snow Jam (or `--mount` / `--pack` / `--engine`: an imported course's race).
- The clients by default: 0 "fast" (`lat=30`); 1 "far" (`lat=100,jit=6`); 2 "slow" (`lat=100,jit=6` and
  `SSX3_NET_SLOW=1000,6000`). `--client N SIM ENV` replaces one, `--all ENV` adds variables to every client.
- `SSX3_NET_SLOW=US[,FRAME_US]` (a test switch, `PcNetTickEnd`): US of CPU burned per simulated tick (first runs and
  re-simulations), FRAME_US more per first run. 1000,6000 gives 1.3-1.5 ms a re-simulated tick here (rollback.cpp's
  own figure), the user's slow PC's 1.34-1.42 ms, and its spiral: 8,497 catch-up ticks with the old behaviour.
- The pads (seeded per slot): the stick held forward, a jump every 3-5 s; `--pads human` (default) moves the left
  stick on about 45 % of ticks (a random walk of small steps: INPUT_STATS.md's measured rate) with a trick button now
  and then; `--pads every` changes it every tick. The pads go on after a rider's finish (a player mashing).
- The server writes the race's input log (`server/race.ssx3il`: finish_input_check.py's input).
- The report (`DIR/report.txt`): per client rollbacks/s, re-simulated ticks/s, the rollback work a frame (rollback.cpp's
  "per frame in all" over its 600-frame windows: mean and max), catch-up ticks, holds, hashes checked / bad,
  desyncs, the coalescing level's ticks, the depth's parts and the corrections from finished riders. Exit 0 when
  every process exits 0 with 0 bad hashes and no desync. A run takes 5-6 minutes.

### 40.5 Proof

**Before / after** (load test, human-like pads; "before": the fork at d228f9dc's behaviour, `SSX3_NET_COALESCE=0
SSX3_NET_FINISH_NEUTRAL=0 SSX3_NET_SEND_EARLY=0`; "after": the defaults). Rollback work a frame: rollback.cpp's "per
frame in all" (the mean over the race's 600-frame windows; the largest frame).

| Client | Run | Rollbacks/s | Re-simulated ticks/s | Rollback work a frame, mean / max (ms) | Catch-up ticks | Depth | Bad hashes |
|---|---|---|---|---|---|---|---|
| fast (`lat=30`) | before | 40.4 | 164.5 | 1.31 / 5.99 | 0 | 4.0 | 0 |
| | after | 35.0 | 142.3 | 1.20 / 5.62 | 0 | 4.0 | 0 |
| far (`lat=100`) | before | 34.9 | 312.2 | 1.77 / 9.96 | 0 | 8.8 | 0 |
| | after | 29.6 | 250.2 | 1.57 / 8.40 | 0 | 8.3 | 0 |
| slow (`lat=100`, 1.3-1.5 ms a tick) | before | 38.6 | 329.6 | 8.37 / 22.16 | 8,497 | 8.5 | 0 |
| | after, input sent at the end | 12.5 | 160.6 | 4.66 / 29.25 | 9 | 10.0 | 0 |
| | after | 12.5 | 147.4 | 4.00 / 20.66 | 0 | 9.0 | 0 |
| The user's race (0.7.1) | slow PC (50 ms) | | | 9.3-9.9 / 40-70 | 12,314 | 9.0 | 0 |
| | the tester at 95 ms | | | | 8,646 | 8.4 | 0 |
| | the fast PC (32 ms) | | | | 0 | 4.1 | 0 |

The same with `--pads every` (the stick changes on every tick: corrections on about 94 % of ticks):

| Client | Run | Rollbacks/s | Re-simulated ticks/s | Rollback work a frame, mean / max (ms) | Catch-up ticks | Depth | Bad hashes |
|---|---|---|---|---|---|---|---|
| fast | before | 56.8 | 227.1 | 1.64 / 5.46 | 0 | 4.0 | 0 |
| | after | 55.6 | 237.3 | 1.59 / 6.82 | 121 (at the start) | 4.3 | 0 |
| far | before | 45.5 | 403.7 | 2.17 / 7.38 | 0 | 8.9 | 0 |
| | after | 44.6 | 372.1 | 2.01 / 7.12 | 0 | 8.3 | 0 |
| slow | before | 52.8 | 367.9 | 9.05 / 13.92 | 13,772 | 7.0 (behind) | 0 |
| | after | 14.0 | 179.0 | 4.47 / 20.09 | 0 | 9.0 | 0 |

(The fast client's 121 catch-up ticks came before race tick 1,800, at the start, at level 1: not rollback load.)

- The slow client (after): level 4 on 13,499 of its 16,278 ticks (level 1 before a rollback's cost is measured and
  in the finish watch); 3,388 rollbacks done (3,385 when due, 3 for the ring's reach), 8,751 tick tops put one off.
  The fast and far clients stayed at level 1 throughout (every correction at once, as before).
- Corrections from finished riders (a correction of a slot whose rider was past the line): before 300 / 637 / 66 on
  the three clients over 2,545 slot-ticks past a finish; after 7 / 0 / 17 over 6,349. The neutral input started 4-8
  ticks after each line ("final at race tick N's end").

**A finished rider's pad** (`tools/online/finish_input_check.py` on race servers' input logs; loopback runs of the
server and one client, slot 1 the server's bot, unless named; Linux -O2):

| Race (log) | Mashed past the finish (slot: ticks) | Control (60 ticks before a finish) |
|---|---|---|
| Race, Snow Jam, 3 humans + 3 AI (the load test's "before": the pads went on past the line) | 2: 13,911-15,306; 0: 14,582-15,306; 1: 14,866-15,306: MATCH | MISMATCH at 13,860 |
| Race, the same with NC's neutral input (load test "after") | 1: 13,141-16,282; 0: 13,508-16,282; 2: 15,842-16,282: MATCH | MISMATCH at 13,080 |
| Slopestyle Jam, location 5, 2 heats | heat 1: 9,652-11,755 and 11,721-11,755; heat 2: 22,107-23,398 and 22,958-23,398: MATCH | MISMATCH at 9,600 |
| Big Air Showoff, location 8 | 1,856-2,632 and 2,192-2,632: MATCH | MISMATCH at 1,800 |
| Super Pipe Jam, location 11, 2 heats | heat 1: 1,237-3,814 and 3,780-3,814; heat 2: 5,050-6,943 and 6,503-6,943: MATCH | MISMATCH at 1,200 |
| Free Ride, the Slopestyle course at location 5 with laps (`finish 1`) | slot 0 between its finish line and its next lap (10,722-10,898): MISMATCH, as expected (no game finish: the pad is read) | |

Every log re-ran unchanged with MATCH first. The client sent neutral input once per heat in the trick events (its
"past the line" line, each heat, then the pad again from the next heat's start) and never in the free ride.

**Gates** (fork c7cf51f6 + cb1e7aad on d228f9dc):

| Gate | Result |
|---|---|
| heat_start_check (Super Pipe 2-heat Jam, `lat=130,jit=30`, the lockstep's forced rollbacks) | PASS; heat 2 starts at race tick 4,817, as on the base build (4,817); 283 hashes, 0 bad |
| stop_check (race and free ride) | PASS (server exits 0 at race ticks 648 / 627, the clients 0) |
| track_check, SSX Tricky's Garibaldi (TRK_GARI, the user's disc converted) | PASS; 607 hashes, 0 bad |
| net_selftest | PASSED, 0 failed checks |
| The load tests (5 runs, 3 clients each) and the 26 finish-input re-runs | 0 bad hashes, 0 desyncs; every re-run as expected |
| Classic race, -O2 / -O0 (3,000 race ticks) | identical at both (3,000 race ticks, every rider) |
| elf_check | retail checksum OK; the hybrid build byte-identical |
| Builds; static gates | Linux -O2 / -O0, win32 -O2 link; fmt 0 SHORT; override 0 findings (194 hooks); trap 0 (-O2, -O0, win32); ODR 5 / 4 / 5, all in the baselines; pun 91 283 55 0 1 (the baseline) |

`pc/net/rollback.cpp` (round RX's file) is unchanged.

### 40.6 With round RX (the landed fork, ef54e51f)

The load test on the landed fork (human-like pads, Linux -O2, this PC), NC and RX together. `SSX3_NET_SLOW`'s burn
is a fixed 1 ms a simulated tick, which RX's cut (ROLLBACK.md section 16: a re-simulated tick 38% cheaper) can't
reach; the second run scales the burn by RX's factor (620 us), a model of the tester's PC with RX.

| Slow client | Rollbacks/s | Re-simulated ticks/s | Rollback work a frame, mean / max (ms) | A rolling-back frame (ms) | Catch-up ticks | Bad hashes |
|---|---|---|---|---|---|---|
| NC only (40.5, burn 1000) | 12.5 | 147.4 | 4.00 / 20.66 | - | 0 | 0 |
| NC + RX, burn 1000 | 12.5 | 165.9 | 4.41 / 22.91 | 17.9 (a re-simulated tick 1.49) | 0 | 0 |
| NC + RX, burn 620 (the tester with RX) | 14.9 | 181.7 | 3.34 / 20.64 | 11.5 (a re-simulated tick 0.86) | 64 | 0 |

The fast and far clients: 1.05 / 1.27 ms a frame (max 5.4 / 6.2), level 1 throughout. The slow client sits at
level 4 on 75-83% of its ticks: the mean is near the target, but a rolling-back frame costs (depth + k - 1)
re-simulated ticks, so coalescing lowers the mean and raises the peak: 11.5 ms on one frame in 4 at 0.86 ms a tick,
where level 1 would spend about 8 ms on every frame. Whether level 1 fits the frame (the rest of the frame
included) decides which is smoother; the controller's budget is per tick today, not per frame (TODO.md (private notes)).

## 41. A drop-in start: the barrier in the helicopter's drop (rounds HB, HB2 and HB3, 2026-12-15; fork issue #82)

An experiment behind the descriptor's `dropin 1` (off by default; `SSX3_NET_DROPIN=1` on the race server adds it to
the descriptor every client gets): a backcountry Race's countdown runs over the helicopter's last 3 s and the riders
drop in at the gate's opening (MODES_ONLINE.md 16.6, pc/net/dropin.cpp). For the session nothing new travels: the
barrier is where every machine waits (LOADING 101, the go, START, as in section 32); only its place moves, from
PreEvent into the track start (the helicopter's last script, 175 updates left), so the go's intros meet there and
START releases the rest of the drop. From the release every machine runs the same ticks: the drop's last 175, the
event start's 4, the gate's 1 (the counter held to the release + 180 by tick, re-simulated ticks too), the drop at
180. The rollback's window still starts at the gate (`Eligible`: kGFSM_Gate); the ticks before it have neutral pads,
so no prediction can miss there.

Round HB2: from the helicopter's end (tick 174) the riders are held in the air above their spots, at each tick's end
and at each restart's reset (hook rider_reset), all in ticks before the gate, which no rollback re-simulates; at the
gate's opening the hold ends and the drop is the riders' own fall from the held state. HB's parting (the sync test
failing at the drop's tick, Linux loopbacks parting at tick 210 and recovering by the resync) was the `evTakeoff`
float declaration fixed at HB's landing. Measured on HB2's code: the sync test (K 8) 0 failures over 1,492
rollbacks; Linux loopbacks at 2 and 6 humans and over 2 heats 0 bad hashes; a Windows server and client 0 bad
(MODES_ONLINE.md 16.6).

Round HB3 (0.8.2): in the hold's last tick (179's end) every rider gets the gate's plain launch along its front and
its air predictor starts from there (MODES_ONLINE.md 16.6), still a tick before the rollback's window, a pure
function of the tick and the course; each rider is held at its own spot (hook freeroam_spawn's, as the gate's; HB2
held riders 1-5 on one). The hub writes `dropin 1` for a backcountry Race when the race server's exe has HB3's
drop-in and every human's client is the race server's build (a race never mixes builds anyway: the race server
refuses another build's CONNECT). A rejoin and a late join into a drop-in race need nothing new: the catch-up
re-runs the drop like any ticks from 0 (Linux loopbacks: a rejoin from race tick 100, inside the drop, and from 600,
504 and 527 hashes 0 bad; a late join at the load cap, caught up to 1,185 behind the loading screen, 489 hashes
0 bad).

## 42. A race's end survives a lost goodbye (round DC2, 2026-12-15; for 0.8.2)

**What happened** (round DC1's hypothesis H1, confirmed by the player's client log). A race server ends a race in one
instant: at the frame after its game flow leaves the finish line it sends its last frames and three goodbyes back to
back, and exits. A finished client runs on confirmed frames only (round SR), a round trip and a few ticks behind it:
in 0.8.1's race 5 (location 3, 3 humans + 3 AI) the player's client (slot 2, rtt about 105 ms) was confirmed to race
tick 16810 when the server ended at 16812. That one instant was lost, so the client held under "CONNECTION LOST",
gave up after 10 s ("the server is silent: giving up", "the session failed"), skipped the podium and the results and
was back in the hub with "Lost the race server ... No result counts", although the hub had recorded its run (a NEW
BEST on its board). Its other races that session ended with `the server said goodbye` and the podium.

**The server** (pc/net/session.cpp `PcNetServerEndRepeat`, from netgame.cpp `Finish` before the input log and
`PcNetServerShutdown`): the end is said four times, at 0, 100, 250 and 450 ms: each client is sent the frames it has
not acknowledged (to the last closed tick) and a goodbye (the host's end's reason after one, as between heats), the
socket polled between (the acknowledgements shrink the frames sent again; a client's own goodbye is logged). The log:
`[net] server: the end said 4 times over 450 ms (...)`. The exit comes about 0.45 s later. Nothing waits for it: the
hub takes the results from the standings line, logged before (tools/online/ssx3hub/races.py `Race.run`), and a race's port
stays taken while its process lives (`live_races`), so no new race binds it early. No client (a refused descriptor):
no wait.

**Between heats** (netgame.cpp `ServerFrame`): the same loss at a heat's end. No tick closes from a heat's end to the
next heat's start, and nothing sent a heat's last frames again: a client that lost them held under RECONNECTING until
the next heat's frames (9.5 s in the test below; the hold gives up at 15 s, and the wait for late players is longer).
The server now calls `PcNetServerResend` there (the frames a client has not acknowledged, once a tick period at most;
nothing when every client has them).

**The client** (pc/net/netgame.cpp `EndSettled`, `Hold`): once the race's end is settled, a hold that hears nothing
from the server for 1.5 s (`kEndSilentMs`) takes it as the server's goodbye: `[net] client: the server is silent N ms
past the race's settled end (confirmed to race tick C, the race at T): taken as its goodbye`. The session ends as at a
goodbye (`kNetEnded`): the ticks left run on the newest confirmed inputs, the race leaves the finish line at its own
end tick, then the podium and the results (`ClientDone`), never the popup. No hold notice shows during that wait (its
end is the podium, not a lost connection). Settled means:
- the game flow at the finish line (`PcRaceAtFinishLine`, the session's `finished`): in a Race every human has crossed
  and the results gate released a confirmed finish tick; in a Jam or a Showoff the event is over;
- the match's last heat (a heat with a next one ends in the lockstep at the gate's release and waits between heats:
  `ClientHeat`, unchanged);
- not a free ride (its finish zones bring the finish line back on every lap; its end is the host's commit tick,
  which no client holds past: `PcNetClientMustHold`).

Why the predicted ticks are the server's: from the finish line on no rider's pad reaches the simulation (pc/net/race.cpp
`PcRaceTickInput` gives a finished rider a neutral pad; round NC), and the places and the podium's cast are fixed (the
podium is queued at the finish line's sub-state 0, about 400 ticks before the end). The tests below compare the client's
predicted ticks with the server's hashes: equal on every tick in a Race and a Jam; in the Showoff only the riders' `rel`
group (the rider-vs-rider table: distances, angles, taunt ticks) differs from 46 ticks after the cut, positions, stats
and clocks equal, the standings and the podium the server's. Everything else keeps the 10 s rule: a server silent
mid-race, before the last human's finish (a finished rider watching the others), between heats, in a free ride. The
host's End match: its end tick travels in the frames well ahead of it and no client holds past it; its goodbyes repeat
now too. The Marathon ends as a Race (the finish course's line).

A server alive but unheard for 1.5 s inside the finish line's sequence (a long blip there): the client ends its race
on its own (the same ticks: nothing it predicts changes the outcome), the server sees the slot silent (the bot takes a
finished rider, as in any blip) and ends the race as before: its standings are fixed at the finish line, so the hub's
record is the same.

**Tests** (Linux -O2, plain UDP loopback, null graphics, every client through the podium and the results; the cut
client's link at lat 110 / jitter 10 with SSX3_NET_SIM's `cut=MS,cutat=T`, the others lat 40; "0 bad": the session's
hash checks; "standings": every client's line equal to the server's):

| Run | Before (fork 024c4a80) | DC2 |
|---|---|---|
| Race 5 replayed from its input log (DC1's log2pad.py / replay_race.sh), slot 2 cut 300 ms at its race tick 16800 (DC1's run5: the server's last burst lost) | slot 2: `RECONNECTING... (the link is lost) at race tick 16810` (as in the player's log), "the server is silent: giving up", "the session failed", no podium, exit 3 | slot 2: `the server said goodbye` (a repeat after the cut), the podium (697 frames), the results, exit 0; 560 hashes 0 bad, standings; the server `the end said 4 times over 450 ms` |
| The same, cut 15 s at 16790 (DC1's run4: every repeat lost) | (DC1: held 9.9 s, gave up, no podium) | slot 2: `silent 1500 ms past the race's settled end (confirmed to race tick 16800 ...): taken as its goodbye`, held 1.4 s, the race over at 16812 as the server's, the podium, the results, exit 0; 559 hashes 0 bad, standings |
| The same, cut 15 s at 16600 (about 200 ticks predicted) | | taken as its goodbye at 16610; the podium, the results; its state hashes (rand.bx aside) equal to the server's on every AI tick 16590-16814 (225 of 225) |
| Loopbacks without a cut: a Race of 2 humans + 4 AI (location 0), of 6 humans, a 2-heat Jam, a Jam of 3, a Showoff (Super Pipe, location 11) | | all PASS: 541 / 501 (x6) / 258 / 156 / 140 hashes 0 bad on every client, standings, every client `the server said goodbye`, the podium (after heat 2 only in the Jam of heats), the results, exits 0 |
| A Jam of 3, client 2 cut 15 s at 4497 (finish line 4295, the end 4700) | | taken as its goodbye; the podium, the results; 150 hashes 0 bad, standings; predicted state equal on AI ticks 4487-4702 (216 of 216) |
| The Showoff, client 1 cut 15 s at 4016 (finish line 3814, the end 4219) | | taken as its goodbye; the podium, the results; 134 hashes 0 bad, standings; predicted state: 56 of 216 ticks equal, then only r0.rel / r1.rel differ (above) |
| The 2-heat Jam, client 1 cut 15 s at 7567, inside heat 2's finish line (7364; the end 7769) | | taken as its goodbye; the podium, the results; 252 hashes 0 bad, standings; heat 2's predicted state equal on AI ticks 3744-3956 (213 of 213) |
| The Showoff, client 1 drawn (the PC renderer), cut 15 s at 4016 | CONNECTION LOST - WAITING FOR THE SERVER and RECONNECTING... over the frozen pipe, "giving up" after 9.7 s, exit 3, no podium, no results | taken as its goodbye after 1.5 s (no notice), the podium, the results (the server's scores); PASS |
| The 2-heat Jam, client 1 cut 3 s at 3803, before heat 1's end (3813) | (without the resend) no `taken as its goodbye` (heat 1 of 2): RECONNECTING, held 9,524 ms at 3814 until heat 2's frames; heat 2, the podium, the results; 255 hashes 0 bad | RECONNECTING, held 2,901 ms at 3814 (the cut's 3 s) and on to heat 1's card; heat 2, the podium, the results; 258 hashes 0 bad, standings |

The sync test (K 8, every second rollback on a wrong input, race 5's descriptor and pads offline to race tick 3000):
0 failures over 3,171 rollbacks.

Other gates (fork 024c4a80 + DC2; the static ones again on 08343e32 + DC2): elf_check (retail checksum, hybrid
byte-identical); fmt_check 0 short; override_check 26 overrides, 209 hooks, 0 findings; pun_check 91 283 55 0 1;
trap_check 0 and odr_check 0 outside the baselines at -O2 and -O0; the determinism audit OK (Linux and win32, -O2 and
-O0); builds Linux -O2 / -O0, win32 -O2 / -O0, the server target; net_selftest PASSED. No classic_check: nothing the
simulation reads changed.

## 43. Spectators: four places, near-live, freed and reclaimed; WATCH and WATCHERS (round SV1, 2026-12-18; 0.9.6)

The session's half of lobby spectators (SPECTATORS.md, the design and the user's decisions in its section 8; the
game's half in its section 10 and RACE.md 18). Protocol 14.

- **Places:** `kNetMaxSpectators` 4 (was 2) after the 6 slots (`kNetMaxClients` 10); `kNetMaxPeers` 12 (6 riders, 4
  spectators, 2 spares for a rejoin's new address or a refused connect's repeats; was 8). A fifth is refused with
  `kNetRejectFull`.
- **A place freed:** on the spectator's goodbye (`[net] server: spectator N left (its goodbye): its place is free`;
  before, a goodbye only marked it absent and its place stayed held to the race's end), or after
  `kNetSpectatorGoneMs` (10 s) of silence once the race has started ("silent"). The absent rule (the bot takes a
  slot) never applies to a spectator.
- **A place reclaimed** (session.cpp `SrvConnect`): a secure spectator's connect whose token id, or player id, matches
  a spectator entry still held (a crash and a new process, no goodbye) takes that entry again (`watches again
  (spectator N: its place kept, server tick T)`; its `rejoins` counted), so one person never holds two places.
- **Near-live** (`CliRate`, control Watch): a round trip plus `kNetFinishLag` ticks behind the server's estimated
  tick, a finished rider's rule since round SR (was `kNetSpectateLag`, 180 ticks: 3 s; the constant stays for
  reference). `PcNetClient.spectLag` > 0 holds a fixed lag (the test knob `SSX3_NET_SPECTATE_LAG`). The log says the
  lag in use: `watching 4 ticks behind the server from tick 0` on loopback.
- **WATCH** (`kNetMsgWatch` 15, spectator to server): the rider it shows, one byte (0xFF none). The client sends it
  at once on a change and every `kNetWatchResendMs` (500) from the accept to the race's end (`PcNetClientSetWatching`;
  netgame.cpp `PcNetWatchReport` from pc/net/spectate.cpp). A player's WATCH is ignored.
- **WATCHERS** (`kNetMsgWatchers` 16, server to every client): the count of spectators watching each rider (6
  bytes). Sent at once when a count changes (a WATCH, a spectator in or out) and every `kNetWatchersResendMs` (1000);
  the client keeps the last (`PcNetClientWatchers`, netgame.cpp `PcNetWatchers`: this machine's rider's).
- Both are presentation only, resent rather than acknowledged: never in a state hash, the input log, the frames or
  the results. `PcNetReadHead` now reads types up to WATCHERS; a 0.9.5 client never meets them (another build or
  protocol is refused at the connect) and would read them as type 0 (dropped).
- **Between heats** (36.1's open item, unchanged; round SV4's): a spectator connecting while the server is between
  heats gets no frames until the next heat's start; a gap past 10 s makes it give up.
- **net_selftest** (pc/net/nettest.cpp): `spect=T[xN]` (N spectators from server tick T, 40 ticks apart; one past
  the cap expects the refusal), `spectcrash=T:MS` (spectator 1 dies at its tick T, a new process MS ms later with its
  token), `spectbye=T` (spectator 2 leaves with its goodbye). Each race's end checks every rider client's counts
  against the spectators still there, the places in use and the reclaim. Two new default scenarios:
  `lat=50,jit=10,loss=2,secure,spect=600x4,spectcrash=800:1200,spectbye=950` (3 places at the end, one reclaimed,
  counts 1 / 2) and `lat=50,jit=10,loss=2,spect=600x5` (the fifth refused, counts 2 / 2). The codecs' round trips
  and refusals in `TestCodecs`; the fuzz decoder reads both (sectest.cpp).

## 44. JOIN: a co-op rider's snapshot join, relayed by the server (round K12b, 2026-12-21; protocol 17; K12c: 18)

A co-op career world rider whose process died rejoins from its partner's snapshot instead of both reloading
(CTM3_TECH.md 5.6; the flow and its numbers: HUB.md section 85). The session's part:

- **`kNetConnJoin`** (2, CONNECT's flags): a client that has not loaded or started a race (a fresh process) may join
  by a snapshot. A secure connect keeps the flag through the handshake.
- **ACCEPT's `started` = `kNetAcceptJoin`** (2): the server takes the snapshot join (a rejoin of a drop-parked co-op
  rider whose partner rides: the `joinWanted` callback, pc/net/snapjoin.cpp). Until the join ends the server sends
  that client no frames (`SrvSendFrom`), and reports the slot absent to the game. Otherwise the rejoin is today's.
- **JOIN** (`kNetMsgJoin` 19, both ways): kind, slot, stream, flags (the attempt), a, b, a 64-bit bitmap and up to
  `kNetJoinPart` (1,024) bytes. Kinds: REQ and COMMITS (the server's section commit list, 85 a message), DATA (a
  stream's part: a = its length, b = the offset), ACK (a = the parts held in order, the bitmap the 64 after), FAIL
  (a = why), DONE (a = the restored race tick, the bitmap the joiner's state hash there: protocol 18; the server
  echoes it), RETRY (the partner has more commits: fetch the
  rest). The slot field names the destination going in and the source coming out; `kNetJoinServer` (0xFF) is the
  server's own. The server relays DATA, ACK, RETRY and FAIL only between the joiner and its partner slot, at most
  64 MB a join; every length is bounded on read (`PcNetReadJoin`: the part's length, the room) and each stream has a
  cap (4 MB, 4 MB, 8 MB, 24 MB).
- **The join's end** (`PcNetServerJoinEnd`): DONE(T) inside the server's log window makes the slot restored: its
  frame acknowledgement and sent mark at T (frames from T + 1 go out in bulk), the hash hold cleared. The client
  (`PcNetClientJoinAt`): its log starts at T with a neutral stand-in frame (the prediction's base), confirmed T, the
  catch-up from T + 1 (`PcNetClientRestartAt`). A failure (FAIL from either side, the 90 s time-out, the partner
  absent) ends the segment for K12's regroup.
- **Round K12c (protocol 18): the server's word.** DONE's 64-bit bitmap carries the joiner's state hash of the
  restored tick (PcNetGlueHash). The server keeps its own of every check tick (taken at the entry of the frame after
  it, where a snapshot of that tick is taken; the last 2,048) and ends the join only when they are equal, else FAIL
  (the regroup). The joiner runs no tick between DONE and the server's echo.
- **Round LODGE1 (protocol 19): a rider back from its lodge.** The same messages with the server alone: REQ and
  COMMITS, no partner exchange, DONE with the state hash of the client's own snapshot. Stream 5 is the server's own,
  to one client, acknowledged and resent as DATA is: a rider's career (`kGiveCareer`: its visit's number, the file)
  or a scheduled command (`kGiveCmd`: those the server had scheduled past the restored tick). The server echoes DONE
  once the joiner has them all, and schedules the unpark once both games have the career; 20 s without: the regroup.
  From the park on the server keeps its frames back to the visit's start (`PcNetServerLogKeep`), at most the longest
  visit; a client trims its frames behind the tick it has reached, not behind the newest that came.
- **net_selftest:** JOIN's round trip, its short and over-long refusals (TestCodecs), and the fuzz decoder's seed
  (sectest.cpp). `PcNetReadHead` reads types up to JOIN.

## 45. The achievements' counters in the server's log (round ACLOG, 2027-01-01)

The race server writes what each human slot's player did, for the hub to count (pc/net/feats.cpp, called from
netgame.cpp at the end of each tick it simulates). Counting only: it reads the riders and writes its own memory and the
log. A client and the replay viewer never run it; a re-run of an input log (SSX3_NET_REPLAY) does, with the same lines.

```
[feat] heat H slot S: hands_ms N, air_ms N, rail_cm N, ubers N, supers N, monsters HEX, falls N, resets N, snow N, top_cms N, score N, ms N
[feat] slot S at location L, tick T, by ride|transport|start
[feat] career slot S file PATH
```

- **When:** the first once a minute and at the heat's end, with the heat's numbers so far: the last line of a heat and slot
  counts. Since round ACLIVE also, for that slot alone and at most once a second, after the first uber, a monster trick, Touch
  Snow, a new top speed from 100 km/h on, another 10,000 points, or a new location in Free Ride: the hub tells it in the ride
  (HUB.md 98). A Free Ride and a career segment are heat 1 from start to end, a co-op event's heats included. The second in Free
  Ride only, at each change of a rider's location.
- **Never twice:** the server simulates each tick once (it never rolls back). The game's own totals (`tRiderStats`) go back
  to zero at a heat's start, a Free Ride's reset and a career's next part (`SumTick` falls then); the counters add what each
  tick added, and a total that restarted counts from zero.
- **Never the bot:** a tick the bot drove adds nothing. What began under the bot is not the player's either: after it,
  tricks, falls and resets count from the first tick the rider is on the ground. Nothing counts past the heat's line.
- **hands_ms** (`PcNetHandsTick`): the pad is in use from a change (a button, or a stick or trigger by 16 of 255) until 10 s
  without one, and that quiet run is taken back. A quiet run still short of 10 s at the end counts.
- **air_ms, rail_cm:** ticks in which the trick's air time changed, and the growth of the trick's rail distance. The game
  has a total for each that it never writes.
- **ubers, supers, falls, resets:** the totals' growth: landed ubers, ridden-out uber grinds among them; those from uber
  level 6 on; wipeouts and deaths, knockdowns by others among them. `NumResets` also rises at the finish, a Transport and a
  mission's start, so a reset counts only in the reset state.
- **monsters:** bit n is row n of the game's table (`gMonsterComboTable`). The name is gone once the trick is paid, so the
  hook at the game's announcement (`LandedMonsterCombo`) builds it again on a copy; a trick named in the air waits for its
  landing.
- **snow:** a wipeout without the board, under 1 km/h, its recovery not finished, then the automatic reset.
- **top_cms:** the speed on the snow after 60 ticks there in a row. In the air, on rails and in a fall every rider is held to
  the same 3,333 cm/s (120 km/h), which each long drop reaches.
- **score** (round ACLIVE): the most points the player had in the heat, up to the bot's first tick in it. **ms:** the slot's ticks in
  the heat so far, the bot's too (hands_ms is a part of it). A hub of 0.10.7 skips both.
- **career** (round ACLIVE): the career's world only: a copy of the slot's career as it is now, when something an achievement
  reads has changed. Not a commit (CTM3_TECH.md): nothing stores it.
- **by ride:** the rider rode through the location's gate; by transport: a Transport, or the bot drove at the gate or for more than
  a tenth of the way; by start: the ride's start or a reset to it.

**Checked:** ten recorded online events (a six-rider race, co-op Races, pipes, Big Airs, a peak run, a Jam), each played by
the server before the round once and by the new one twice: every per-tick state hash group equal, but for the
presentation's random numbers (`rand.bx`, which differ between two runs of one build too); the lines the same both times. A live
three-heat race with a drop and a rejoin: its lines equal its re-run's. A Free Ride twice, the same. A live co-op
Race of the career, three heats. A hand count of the six-rider race from every tick's position and state: slot 0 20 ubers, 9 supers, 1 fall,
1 reset, 58.4 s of air and 301.6 m of rail (the line: 297.1; the hand count adds the step onto each of 9 rails); slots 1 and 2 agree too.
`net_selftest` holds the pad rule (`TestHands`). A race of two Windows clients: 486 hashes each, 0 bad. The server's cost per tick,
six re-runs of the six-rider race each way on a busy PC: median 0.71 ms before, 0.70 after; the best run 0.52 both.
