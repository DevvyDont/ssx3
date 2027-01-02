<!-- Published copy of the working note online/HUB.md (privacy-scrubbed and regenerated): do not edit it here. -->

# The online hub: flows, screens, backend calls, the rider scene (round HUB1, 2026-12-05)

The user asked whether the backend is far enough along to start on the front end and the online hub. Yes, for a
design and for a prototype against a stand-in backend. This note covers:
- the flows from the main menu to a race and back (§2);
- one screen per step, each mocked with the game's own widgets (§3), plus the user's **rider scene** for lobbies and
  parties (§4);
- the backend calls each screen needs, and the API and data model that follow from them (§5);
- the stand-in backend for the prototype (§6);
- what the deferred decisions (login, hosting, backend stack) mean for the screens (§7);
- phases H1-H7 with gates (§8), and questions for the user (§9).

**Nothing here is decided.** The user decides; §9 lists the questions.

**Status (2026-12-05):** H1 is done: the hub runs on the in-process Fake, with the Riders menu and the priority rule
(§12). H2 (the loopback stub) is next.

Tags: [V] verified (code read, or seen in a frame of this round), [I] inferred, [A] from memory of public docs, to
verify before use. Fork 738e30a8, workspace a2c3cf5 (the user's hub direction is online/PLAYTEST.md (private notes) §10).

**Frames:** `review/hub1/` (gitignored: the user's folder), 1920 x 1080. They come from hidden Windows runs of a
scratch build at 738e30a8. Its mock code (§10) stays in scratch: nothing goes into the fork.

## 1. Where online sits in SSX 3's front end

**Today** [V, src/fe/ovstates.cpp]:
- The main menu's fifth row, **"Online"** (`5online`, misc data 49), is greyed while `EnableOnline` is 0. It is always
  0 in the port.
- On the PS2, Cross on it sets the game path to Multi Play, then constructs `cCommSystem`, `LobbyMan`, `BuddyMan` and
  `cVoipMan`, and pushes `getNextState(49)`.

**The original chain** [V names, subsystems/online-network.md; I order]:
1. network configuration (`cFEStateNetConfig`, the netcnf list);
2. DNAS (`205AuthenticatingDNAS`, `207DNASerror`);
3. the agreement (`cFEStateOnlineAgreement`);
4. the account on the memory card (`cFEStateNetAccountMem`), then a persona (`220select_persona`);
5. the online main menu (`cFEStateOnlineMainMenu`) and the lobby rooms (`231lobby_menu`), with chat, a messenger and
   news;
6. a challenge (`240challenge_popup`, `241challenge_received_popup`) or quick match (`cFEStateNetQuickPlayPopup`);
7. the online character select, then the map at the online path's style;
8. `cPreGameLoadScreen`, the race, and `cOVState_ONLINE_RACE_RESULTS`;
9. back to the lobby (`248lobby_reconnect`).

**Proposal:**
- Keep the **Online** row. It is where an SSX 3 player looks, and it is already in every main-menu frame. The host
  build makes it live when online is configured (a `main_menu` hook, as Track Packs' rows). Frame
  `01_main_menu_online.png`.
- Behind it, replace the whole chain with PC pages and the rider scene (§3, §4), built as Track Packs is (FE.md):
  `cPCStateTabbedMenu` pages on the game's screens, the game's fonts, sounds and button prompts.

| Original piece | Fate | Why |
|---|---|---|
| Network configuration, DNAS, the agreement | dropped | a PC has a network; the terms live on the web (sign-in page, §3 S1) |
| Account on the memory card, personas | replaced by Sign In + Rider Name (S1-S3) | one web account per person, one rider name |
| Online main menu, lobby rooms | replaced by the Online hub (S4) and the party scene (§4) | rooms become Quick Match and private lobbies |
| Quick play popup | replaced by Quick Match (S5-S7) | fill to 6, AI after a timeout |
| Create room popup, challenge popups | replaced by Create / Join Lobby (S8-S12) and invites | a lobby holds up to 6 |
| Chat room, messenger | dropped for the first release | Discord carries chat; later behind moderation (§5.4) |
| News | the hub's info line | `GET /v1/status` |
| Online character select | the retail **Select Character** (`cFEStateCharSelect`) | the same screen offline; returns to the page that opened it |
| The map at the online style | not used: the lobby's track picker is the Track Packs browser with an SSX 3 tab (S10) | FE.md: the Track Packs row stays hidden on the online path |
| `cFEStateNetHelpPopup` (matched) | reusable for help popups | it already carries the L1 / R1 icons |
| `cOVState_PAUSE_ONLINE_ERROR` (matched) | reusable for in-race connection notices | it shows ping and a continue option |
| `cOVState_ONLINE_RACE_RESULTS`, final standings | the game's results screen online (round N3D, running); AUTO tags on it are H3's if N3D leaves them out | in the race module |
| `248lobby_reconnect` | the idea is kept: the **Rejoin Race** row (S13) | |
| `cKeyboardPopup` | names and lobby codes (round K4 types into it) | |
| `cFEPopupOptionReset` (yes / no) | confirmations and errors (S16, S17), as Options does | |
| `cPreGameLoadScreen` | kept: the loading screen, with a "Connecting to Frankfurt" line | |

Open: whether FE.LUI still holds the original online screens' layouts (`231lobby_menu` and others) was not checked.
The design does not need them.

## 2. Flows

```
Main Menu -- Online --> [first time] Sign In --> browser / code --> Rider Name --+
                     +--> Online hub (party scene) <-------------------------------+
                           |- Quick Match --> Searching --> Match Found (scene) --> Loading --> Race
                           |      --> results (in game, N3D) --> Race Over: Race Again / New Match / Online
                           |- Create Lobby --> Lobby (scene; Riders | Race Settings --> track --> mode --> rules)
                           |      --> all ready --> Start --> Loading --> Race --> results --> Lobby
                           |- Join Lobby --> code --> Lobby
                           |- Friends: join a friend's lobby, invite to the party (later)
                           |- Rejoin Race (after a crash or a quit mid-race) --> catch-up --> Race
                           +- Records, Profile
```

### 2.1 First run: sign-in and the rider name
1. Online, with no stored session: **Sign In** (S1). Sign-in runs in the web browser (§7.1). The game shows a code and
   waits (S2).
2. A new account picks a **rider name** (S3), checked live for availability. Then the hub.
3. Later visits: the stored refresh token signs in silently and the hub opens. An expired or revoked token goes back
   to S1.

### 2.2 Quick match (fill to 6, AI after a timeout)
1. Hub, **Quick Match** (S5): mode tab (Race first), the track pool (any track, SSX 3 only, Track Packs), your rider,
   the region (Auto). Then Find Match.
2. **Searching** (S6): the riders found so far, by name and rider; the time; "AI riders fill the rest in 0:36".
   Triangle cancels.
3. **Match Found** (S7, or the scene §4.3): the track, the server, the line-up, then loading in 5 s.
   - There is no accept / decline step: the client connects.
   - A human who has not connected within 20 s is ridden by the server's input bot, shown as AUTO, as for a drop
     (DESIGN §4.6.1).
   - The allocation fixes the race descriptor's human count (RACE.md §2), so a no-show cannot become an AI rider
     after the fact.
4. **Loading, race, results:** the game's own screens. Round N3D (running) brings the results screen online; the 6
   riders' AUTO tags on it are H3's if N3D leaves them out.
5. **Race Over** (S14): the standings, then Race Again (a vote; the same riders, a new track), New Match or the
   Online menu.

### 2.3 Private lobby
1. **Create Lobby** makes the lobby, with you as host, and gives it a code (6 characters, no ambiguous letters).
   - Visibility: invite only, friends, or public.
   - Region: the host's (several regions only, §7.2).
2. Others join with the code (S12), an invite, or the Friends list.
3. **Riders tab** (S8 page, or the scene §4.1): each rider's name, rider and status (Host, Ready, Not ready). Then the
   open slots: Invite, or "AI rider" (an empty slot fills with an AI rider at the start).
4. **Race Settings tab** (S9, host only; others see it read-only):
   - Track: the picker S10, the Track Packs browser with an SSX 3 tab;
   - Mode: the modes that track offers online, Race first;
   - Rules: the race rules of My Rules;
   - Empty slots: AI riders, or leave them empty;
   - Visibility, and region.
5. Each rider sets Ready (Square). The host's **Start Race** waits for all.
6. After the race, the lobby again, with the last results on the card. The host picks the next track, or Race Again.
7. If the host leaves, the longest-present rider becomes host. The lobby closes when empty.

### 2.4 Party
A party is a group that follows its leader (later, H6):
- the leader queues for Quick Match and the party queues with them;
- the leader joins a lobby and the party joins too, when there is room.

The hub's scene shows the party (§4.2). Until parties exist, friends race together through a private lobby code
(shared on Discord).

### 2.5 Reconnect
- **A network drop in a race:** the game reconnects by itself (pc/net, SESSION.md §8). The hub is not involved. The
  race shows "Reconnecting...", then "Get ready 3-2-1" at the handover tick. Meanwhile the server's bot rides the
  rider (AUTO).
- **The game closed or crashed in a race:** on the next Online visit, `GET /v1/me` names the running race. The hub
  shows **Rejoin Race** (S13). Rejoin gets a new connect token for the same slot, loads, catches up (2-3 s,
  DESIGN §4.6.2) and hands over.
  - Not rejoining: AUTO rides to the finish.
  - Whether a bot-ridden finish counts, and when it becomes a DNF, are §12's deferred items.
- **In the pause menu:** "Leave race" asks first: "Your rider rides on AUTO to the finish."

### 2.6 Results
1. **In the race module** (round N3D): the game's results for the 6 riders (AUTO tags: H3). Then back to the front
   end, by the player's confirm or a timeout.
2. **In the hub:** the standings as the API has them (S14).
   - Source: the server's signed results (DESIGN §7.1). The client's own screen is not used.
   - Each rider is selectable: profile, add friend, report.
   - Quick Match offers Race Again (a vote), New Match and the Online menu.
   - A private lobby returns to the lobby, with the results on its card.

### 2.7 Errors

| Condition | Where it is found | What the player sees |
|---|---|---|
| No network, or the service unreachable | the first call (`GET /v1/status`) | a popup: "Can't reach SSX 3 Online. Check your connection." Retry or Back |
| Maintenance | `GET /v1/status` | the service's message on the hub's info line; Quick Match and lobbies greyed |
| Signed out (refresh expired or revoked) | any call: 401 | Sign In (S1) |
| Banned | `GET /v1/me` | a popup with the reason and the appeal page |
| Older build than the service accepts | `GET /v1/status` (`min_build`), and 426 on every call | **Update needed** (S16): the hub's rows greyed, a popup with the download page |
| Game data differs (the disc, or a Track Pack's files) | the data hash sent with queue and lobby calls (TOKENS.md §5) | a popup (S17); Quick Match and lobbies refused until fixed |
| A lobby track someone lacks | the lobby's per-member track list | "1 missing" on the track (S11); the host cannot start on it |
| Lobby full, closed, wrong code; kicked | `POST /v1/lobbies/{code}/join` (409, 404); event `lobby.kicked` | a popup naming it |
| No server free in the region | the allocator | Searching stays up: "Waiting for a server"; after 60 s, another region is offered |
| The race server unreachable (UDP blocked) | the client's connect, 10 s | "Could not reach the race server"; back to the lobby with Rejoin; AUTO rides meanwhile |
| The race called off: nobody joined in time (round H6) | `race.results` with `outcome` `called_off` during the hand-off | "Race called off: The race was called off: nobody joined in time." (§18.2) |
| The race's server never started (round H6) | `race.results` with `outcome` `failed` before race.ready | "Race did not start" (§18.2; round SJ: with `reason`, why) |
| The race server crashed (round N10) | `race.results` with `outcome` `crashed`; a racing client also by the server's silence | "Race server crashed": every client of the race and every lobby member, back in the hub (§21) |
| The race server went silent mid-race or in the load (round N10) | the client's session (reconnects, then gives up) | back to the hub, no exit: "Lost the race server" (§21; "Race server crashed" once the service says so) |
| A second desync in one race | the netcode (DESIGN §4.6.3) | "Out of sync: watching the rest of the race"; a report is sent |

The UDP connect still refuses a build or data mismatch on its own (N3A, TOKENS.md §5). The hub's checks come first,
so a player meets the error in the menus, not at a race.

## 3. Screens

Every page is a `cPCStateTabbedMenu` on the game's "11my_rules" screen, as Graphics Options and Track Packs are. It
has the title banner, L1 / R1 tabs, a row list with a value column, the help line, the button legend, and Track
Packs' info panel (picture, heading, lines). The rider scene (§4) is the other layout: lobbies, the party and Match
Found. Rider pick always uses the retail Select Character screen (fe03 in review/fe/).

Backend calls are written `GET /v1/...` (REST) and `event.name {fields}` (pushed over the WebSocket). §5 lists the
surface.

| # | Frame | Page | Shows | Inputs | Backend |
|---|---|---|---|---|---|
| S0 | 01_main_menu_online.png | Main Menu | the Online row live | Cross | `GET /v1/status` (reachability, min build, maintenance), then `GET /v1/me` with the stored token |
| S1 | 02_sign_in.png | Sign In | Discord, email, play offline; what an account keeps | Cross | `POST /v1/auth/device {provider}` |
| S2 | 03_sign_in_code.png | Sign In: waiting | the browser opened; a code and a short link for another device; the time left | Cancel; Open browser again | poll `POST /v1/auth/device/token {device_code}` every 5 s (or `auth.completed` on a pre-auth socket) -> `{access, refresh, account}` |
| S3 | 04_rider_name.png | Rider Name | the name (game keyboard), the rules, availability | Cross types; Continue | `GET /v1/names/{name}` (availability), `PUT /v1/me/name` |
| S4 | 05_hub.png | Online (Play tab) | Quick Match (riders searching), Create Lobby, Join Lobby, Rejoin Race (greyed); info: you, region, ping, online counts, party, news | L1 / R1 tabs; Cross | `GET /v1/me`, `GET /v1/status`, the WebSocket (`presence.*`, `invite.received`); UDP pings to each region (§7.2) |
| S5 | 06_quick_match.png | Quick Match | tabs Race / Freestyle (later); track pool, rider, region, Find Match; info: the rules (6 riders, AI fill, default stats) | left / right on values; Cross | `POST /v1/queue {mode, pool, rider, cosmetics, region, pings, tracks, build, data}` |
| S6 | 07_searching.png | Searching | the riders found (name, rider), the open spots; time; AI fill countdown | Triangle cancels | `queue.status {found, needed, elapsed, ai_fill_in}`; `DELETE /v1/queue/{ticket}` |
| S7 | 08_match_found.png | Match Found | the line-up (AI slots say "AI rider": the game picks them at load, RACE.md §2), the track card, the server and ping, the countdown | none (5 s) | `match.found {match, track, mode, riders[], server_region, starts_at}`, then `race.ready {race_id, slot, servers[], token, expires}` |
| S8 | 09_lobby_riders.png | Lobby, Riders | 6 slots: name, status (Host, Ready, Not ready), open slots (Invite, AI rider), Start Race (greyed until all ready); card: track, mode, visibility and code, region | Cross on a rider: profile / add friend / make host / kick; Square: ready | `POST /v1/lobbies`, `GET /v1/lobbies/{code}`, `POST .../ready`, `POST .../kick`, `POST .../start`; `lobby.updated {lobby}` |
| S9 | 10_lobby_settings.png | Lobby, Race Settings | Track, Mode, Rules, Empty slots, Lobby (visibility), Region | Cross opens a picker; left / right | `PATCH /v1/lobbies/{id}/settings` (host); `lobby.updated` |
| S10 | 11_track_picker.png | Lobby Track | the Track Packs browser plus an SSX 3 tab; per track its online modes and whether every member has it | L1 / R1 packs; Cross | the members' track lists in `lobby.updated` (each member's `tracks[]` with hashes); no call of its own |
| S11 | 12_track_missing.png | Lobby Track, missing | a track one rider lacks: "1 missing", named in the help line | Cross: error sound | as S10 |
| S12 | 13_join_code.png | Join Lobby | the code (game keyboard or paste), Join | Cross | `POST /v1/lobbies/{code}/join {rider, cosmetics, tracks, build, data}` |
| S13 | 15_rejoin.png | Online, a race running | Rejoin Race first, the rest greyed; info: the race, when you dropped, AUTO, the catch-up | Cross | `GET /v1/me` (`active_race`), `POST /v1/races/{id}/rejoin` -> `{servers, token}` |
| S14 | 14_results.png | Results (Race Over) | 6 standings with times, AUTO, DNF and AI; Race Again (votes), New Match, Online Menu; card: your place and best | Cross on a rider: profile / friend / report | `GET /v1/races/{id}/results`; `POST /v1/races/{id}/vote {again}`; `vote.updated` |
| S15 | 16_friends.png, 17_records.png | Online, Friends / Records tabs (later) | friends with presence (In lobby, Racing, Online, Offline), Add Friend, Requests; info: the party. Records: your best online times and ranks; info: the top times (**Records built: round LB3, section 41**) | Cross | `GET /v1/friends`, `presence.updated`, `POST /v1/party/invite`; `GET /v1/records/{board}?around=me` |
| S16 | 18_update_popup.png | Update needed | the builds; the game's yes / no popup | Yes opens the download page | `GET /v1/status` (`min_build`) |
| S17 | 19_data_popup.png | Data differs | the lobby, with the game's yes / no popup | Yes opens a file check | the data hash refused (409 `data_mismatch`) |

Notes on the pages:
- **Values are short.** The value column shows about 11 characters. Rider names longer than that are cut. So §5.1
  caps names at 12 characters, which is also the race descriptor's name field (24 hex digits, 12 bytes; RACE.md §2).
- **No settings-style lists for choices** (the user's FE_PROPOSAL §7): the track is a two-step picker (S10, then the
  mode). Left / right only flips small values (region, empty slots, visibility).
- **Rider pick** is a row (Quick Match) or your own slot (lobby). Both open Select Character and come back. The
  default is the last rider used.
- **Setup Character** (gear) is skipped online today: a descriptor race rides the boot's default profiles (RACE.md §3).
  §4.5 covers what carrying cosmetics needs.

## 4. The rider scene (the user's direction, 2026-12-05)

The user wants each player's rider and cosmetics on show throughout the online menus. A lobby or party's riders stand
together, posed with character select's idle animation, each with a floating name tag. The menus overlay the scene:
the lobby list on one side, the upcoming track and mode card, and the hub's sections as tabs. Their reference is a
recent shooter's lobby. It is used only as a reference: the base is SSX 3's own look, its widgets and colours.

### 4.1 How the front end draws its riders [V]
- **Two riders.** `cFERiderManager` (fe/feridermanager.h, 0x19C0 bytes inside the front end at `cFE + 0xB0`) holds two
  `cFERider`s (0xCE0 bytes each), one per local player. SSX On Tour's has four.
  - `setHumanCharacter(i, char, loadAll)` arms a load.
  - `update` loads the model and the equipped items' textures and models.
  - `render` draws each visible rider.
- **One fixed camera, one rider.** `cRealFE::render` draws the front end's 3D pass with one camera (`cFE::mCamera`),
  then the riders (`cFERiderManager_render`), then the 2D UI (fereal.cpp).
  - Character select sets the camera at (0, 200, 0) looking at the origin, 25 degrees.
  - It places its rider at (136, -250, -82), turned about the up axis.
  - It plays animation **434**, the idle, and hides the board at (0, 10000, 0)
    (`cFEStateCharSelect::updateCharacter3DPos`).
- **The look comes from the player's profile.** A rider's look is its character plus the equipped bolt-ons of profile
  `mProfileIndex` (0 or 1, the two local players): `cBEBoltInterface_getCharProfile(profile, char)` ->
  `cBECharProfileDB::mBolts[525]` (owned / equipped flags per item); BOLTPS2.DAT holds the item definitions.
- **The cache is per character, under a budget.** Files load through the front end's bolt file cache
  (`cFEBoltFileManager`, cFE + 0x1A70): 10 character banks x 256 file slots, least recently used, under a
  **9,999,999-byte budget** (feboltfilemanager.h).
- **The environment is the front end's own.** The character-select rider stands on the FE backdrop: the mountain art,
  drawn by the UI's 3D pass.
  - There is no world location in the front end.
  - The game module (a world, streaming) is not loaded until a race starts.

### 4.2 The prototype (scratch, frame 20)
The mock page draws the scene with:
- six `cFERider`s of its own, built with the game's constructor; the rider manager's update and render also call
  them (a scratch patch of two lines). The front end's own two riders stay as they are;
- character select's camera, idle animation and hidden board;
- the riders in a shallow arc: you in front, the others behind on either side;
- name tags made from the page's own text objects, placed by projecting each rider's head (name; then rider and status);
- the lobby list on the right (from the page's rows: header, riders, open slot, Start Race; the focus bar on the
  selected one);
- the track card bottom left (picture, track, mode, status);
- the tab strip moved up to the title's line;
- the help line and the button legend as on every page.

**What the runs showed** (runs s1-s6, hidden, 20-40 s each):

| | Result |
|---|---|
| The overlay | works (frame `20_scene_lobby_overlay.png`): the page's rows hidden, the list on the right with its heading and focus, the card bottom left, the tabs, help line and legend as on every page |
| The riders' models | load: the bolt file cache holds 481,096 bytes with 2 riders and 962,796 with 5 (default gear), loaded within 10 frames |
| The riders' textures | **never finish in the mock**, so no rider is shown. `isDoneLoadingTextures` waits on part texture files (`cBoltFileIndexManager` per profile -> the bolt cache) that never load. It is the same with profile 0 or 1, the page's user 0 or 1, and 2 or 5 riders. In one earlier run (s1), two riders did finish and pose (on profile 1, one of them the front end's own rider 1), then the run crashed (below). Open: what requests those files for a rider the rider manager does not own (char select goes through `cFERiderManager::setHumanCharacter`) |
| Crash 1 | `cBoltOnFXInterface_rebuild` reads the current UI state's `mUserNum` as the FE rider's profile. A new page has -1, so the read crashed. Any page that shows FE riders sets `mUserNum`, as character select does |
| Crash 2 | `GenerateBlendedMatrices` (from `cAnimModel_render`) read a null: a rider was made visible the frame it was posed, before `update` had run `updateAnimModelParts`. Show a rider only once `mDoneUpdatingModelParts` is set |

**Costs, measured and from the headers:**
- **Objects:** a `cFERider` is 0xCE0 bytes (3,296); six are about 20 KB. Each one also allocates an animation model
  (352 bytes) and a rider animation.
- **Bolt file cache:** about 190-240 KB of models per rider with default gear. In s1 the two riders that finished
  added about 45-125 KB of textures. So six riders in default gear take roughly 1.5-2 MB of the 9,999,999-byte budget
  [I: estimate from those runs]. Full custom outfits need more: to be measured in H4.
- **Textures:** up to 256 texture references per rider (`mTextureRefs[256]`), from the graphics manager's texture
  pool. On the PC they become D3D11 textures; the user's rule on PS2-era limits allows raising the pool on the host.
- **Loading:** models were in the cache within 10 frames of the page opening (host file reads). Texture load time is
  not measured (see above).
- **No world:** none of this loads a world; the front end's backdrop stays (§4.4).

Next step for the scene (H4): make the textures load for riders outside the rider manager (or give the manager six
riders, §4.5 step 1, so they take the manager's path), then measure 6 riders with full outfits.

### 4.3 Where the scene is used
| Screen | Scene | Page parts over it |
|---|---|---|
| Online hub (party) | you and your party (1-6) | tabs Play / Friends / Records / Profile; the list: Play rows, then Party rows; the card: Quick Match's state |
| Lobby | the lobby's riders (up to 6) | tabs Riders / Race Settings; the list: riders with status, the open slots, Start Race; the card: track, mode, status |
| Match Found | the matched humans; AI slots stay empty (the game picks AI riders at load) | the list: the line-up; the card: track, server, countdown |
| Pickers, settings, sign-in, records | no scene: pages | |

Changing your rider or gear (the retail screens) and coming back reloads your rider in the scene. Every other
member's change arrives as `lobby.updated` or `party.updated` and reloads that rider only.

### 4.4 The environment behind the riders: options
The user pictured riders at a location in the world. The front end has no world. There are three ways to
get one:

| | What | Cost | Risk |
|---|---|---|---|
| E0 (the prototype) | the front end's own backdrop: the mountain art and the snow | none | none |
| E1 | a picture of a world location (a lodge deck, a peak's summit), made on the player's PC from their disc by the port's renderer (a one-time capture, never shipped). It is drawn full screen in the front end's 3D pass, before the riders: a hook beside `cFERiderManager_render` | S-M: the capture, a 2048 x 1152 texture (about 9 MB), the hook | low; a still picture, so no snow falling or light changing unless layered |
| E2 | a live world location in the front end: a world loaded and streamed while the menus run | L: the front end and the game module are separate loads (`startFELoad` / `startGameLoad`), and their memory budgets are separate | high |
| E3 | the lobby inside the race module: the riders idle at the next track's start gate, the menus as overlays (OV), and the race starts from there with no load screen | L: the descriptor and the load barrier move before the lobby; every lobby change reloads a world | high; a long-term idea |

Recommended: E0 now, E1 as the scene's polish, E3 noted only.

### 4.5 Riders and cosmetics as identity: what has to change
1. **Six FE riders.** `cFERiderManager`'s `[2]` becomes `[6]` on the host. That is a host-only layout change inside
   `cFE`: the bolt file cache follows it at + 0x1A70. The user's rule on PS2-era limits (2026-12-05) allows it. The
   prototype's separate array avoids touching `cFE`.
2. **Profiles for remote players.** The look comes from profile `mProfileIndex`, and the PS2 has two (the two local
   players).
   - Remote members need profile slots 2-5, filled from their `cosmetics` (§5.2).
   - `cBELibrary_profileLib` gains slots on the host, or a small "look" table the FE riders read instead.
   - Until then the prototype's riders all use one local profile (`SSX3_HUB1_PROFILE`), so they wear that player's
     gear for their characters.
3. **The cache budget.** Six riders in default gear take an estimated 1.5-2 MB of the 10 MB LRU budget (§4.2). With
   full outfits they may pass it; then riders evict each other's files and reload. If H4 measures that, raise
   `kMaxMemUsed` on the host.
4. **In the race.** Cosmetics online need two pieces:
   - **descriptor fields:** each slot's equipped bolt ids, next to `char`;
   - **profile writes per slot at the load**, where today the race rides the boot's default profiles (RACE.md §3).
   - [I, open] Whether any bolt changes the simulation (stats, a board's length) is not known. If one does, it enters
     the data hash and the server's checks. If none does, cosmetics stay outside the simulation, and a mismatch can
     only change a picture.
   - Round N8 (§20) made both pieces (the `look` lines, `ApplyLooks`) and found no reach into the simulation.
5. **What the server must check.** A fresh account owns only the default items. Unlocks are earned offline, in a save
   file the server cannot verify. The options for the user (§9):
   - (a) everything unlocked online: cosmetics only, no economy;
   - (b) trust the save: cheatable, but harmless while cosmetic;
   - (c) online-earned unlocks kept by the server.

   Under (b) and (c) the server checks each equipped id against the account's owned set. Under every option it checks
   that the id exists and belongs to the character, and the cosmetic limits (one board, one outfit per slot type).

## 5. The API and the data model

**Principles:**
- REST + JSON over HTTPS for requests, under `/v1`. One WebSocket per signed-in client for pushed events
  (`{type, seq, data}`).
- The client sends `X-SSX3-Build` (the build id) and `X-SSX3-Data` (the simulation-data hash) on every call.
- Bearer access tokens (15 min) and refresh tokens (DESIGN §7.1, §8).
- After a socket reconnect, the client fetches its state again (`GET /v1/me`, the current lobby or party) rather
  than replaying events.

**M** marks what a first playable release needs (H1-H5); **L** marks later items.

### 5.1 Calls
| Area | Call | M / L |
|---|---|---|
| Status | `GET /v1/status` -> `{min_build, builds[], data_hashes[], maintenance, message, online: {riders, races}}` (no auth) | M |
| Status | `GET /v1/regions` -> `[{id, name, ping: "ip:port"}]` (the client pings each over UDP) | M (one region: one entry) |
| Auth | `POST /v1/auth/device {provider}` -> `{device_code, user_code, verify_url, interval, expires_in}` | M |
| Auth | `POST /v1/auth/device/token {device_code}` -> 428 pending, or `{access, refresh, account}` | M |
| Auth | `POST /v1/auth/refresh {refresh}`; `POST /v1/auth/logout` | M |
| Me | `GET /v1/me` -> `{id, name, name_set, flags, rider, cosmetics, active_race?, lobby?, party?}` | M |
| Me | `GET /v1/names/{name}` (available?); `PUT /v1/me/name {name}` (3-12 characters: letters, digits, - and _; unique; filtered) | M |
| Me | `PUT /v1/me/look {rider, cosmetics}` (the last rider and gear, shown in presence and the party) | M |
| Queue | `POST /v1/queue {mode, pool, rider, cosmetics, region, pings, tracks[]}` -> `{ticket}`; `DELETE /v1/queue/{ticket}` | M |
| Queue | events `queue.status {found, needed, elapsed, ai_fill_in}`, `match.found {...}` | M |
| Lobby | `POST /v1/lobbies {visibility, region, settings}`; `GET /v1/lobbies/{code}`; `POST /v1/lobbies/{code}/join {...}`; `POST /v1/lobbies/{id}/leave` | M |
| Lobby | `PATCH /v1/lobbies/{id}/settings {track, mode, rules, empty_slots, visibility, region}` (host) | M |
| Lobby | `POST /v1/lobbies/{id}/ready {ready}`; `PUT /v1/lobbies/{id}/look {rider, cosmetics}`; `POST .../kick {member}`; `POST .../start` (host) | M |
| Lobby | events `lobby.updated {lobby}`, `lobby.closed {reason}`, `lobby.kicked` | M |
| Lobby | `POST .../host {member}`; `GET /v1/lobbies?public=1&region=` (a public list) | L |
| Race | event `race.ready {race_id, slot, servers[], token, expires}`: the hand-off to pc/net (the 308-byte connect token, TOKENS.md §2) | M |
| Race | `GET /v1/races/{id}`; `POST /v1/races/{id}/rejoin` -> `{servers, token}`; `GET /v1/races/{id}/results` | M |
| Race | `POST /v1/races/{id}/vote {again}`; event `vote.updated` | L (M if Race Again ships first) |
| Friends | `GET /v1/friends`; `POST /v1/friends/requests {name}`; `POST .../{id}/accept`; `DELETE /v1/friends/{id}`; events `presence.updated`, `friend.request` | L |
| Party | `POST /v1/party`; `POST /v1/party/invite {account}`; `POST /v1/party/join {party}`; `POST /v1/party/leave`; events `party.updated`, `invite.received` | L |
| Records | `GET /v1/records/{board}?around=me`; `GET /v1/me/records` (built: round LB1, section 39; LEADERBOARDS.md section 9) | L |
| Reports | `POST /v1/reports {race_id, account, reason}` | M before a public release |
| Fleet (internal) | allocate a server; the server posts signed results; heartbeats (DESIGN §7.1) | M (the API side) |

### 5.2 Data model (minimal first)

**Accounts:**
- `account {id, created, status, name, name_changed_at, flags}`
- `identity {account_id, provider (discord | email), subject, verified}`
- `refresh_token {id, account_id, hash, created, expires, revoked, device}`
- `device_code {code, user_code, provider, account_id?, status, expires}`

**The look** (the rider and cosmetics, the user's identity piece):
- `look {account_id, rider (0-9), cosmetics: {bolt ids by slot type}}` is stored per account.
- It travels in presence, party members, lobby members, match line-ups, results and records, so every screen and
  name tag can show it.
- `owned {account_id, bolt_id}` exists only under unlock options (b) and (c) (§4.5).

**Lobbies, parties, the queue** (in memory; a restart loses them, by design):
- `lobby {id, code, host, visibility, region, settings {track_id, mode, rules{}, empty_slots}, members[{account, look,
  ready, tracks[], joined_at}], state (open | starting | racing), race_id?}`
- `party {id, leader, members[{account, look}]}`
- `queue_ticket {id, accounts[], party?, mode, pool, region, pings, tracks, created}`

**Races:**
- `race {id, lobby_id?, server {agent, address}, descriptor (text, below 4,096 bytes: N8), seed, slots[{slot, account?,
  look, kind (human | ai)}], state (allocating | loading | racing | results | done), created, started, ended}`
- `result {race_id, slot, account?, place, finish_ticks, score, dnf, auto_ticks, desyncs}`, plus the race's
  `{input_log_hash, build, data_hash}`

**Catalogue and moderation:**
- `record {account_id, track_id, mode, best_ticks, race_id}` (derived)
- `track {id (slug), pack, title, modes[], hashes per build}`: the tracks online accepts, and their data hashes
  (imported tracks' sim ids)
- `build {id, accepted, min}`
- `report`, `ban`

**From a lobby or match to the race descriptor** (RACE.md §2):
- **filled from the lobby or match:** track -> `location` (22 + the track's slug for an imported track, after D6's
  descriptor field); mode -> `mode` / `event`; humans first (slots 0..N-1); `ai` = 6 - N, or fewer with empty slots;
  `char` per slot = the look's rider; `name` = the rider name (12 bytes); `seed` from the server;
- **new descriptor fields:** the rules (My Rules: [I] today's descriptor has no rules key) and the cosmetics (§4.5).

### 5.3 Must-have for a first playable release (H1-H5)
Status, device sign-in, names, the look, Quick Match with AI fill, private lobbies with codes, the race hand-off,
rejoin, results, reports.

### 5.4 Later
Friends, parties, invites, records, public lobbies, ranked (OpenSkill: the Records tab gains a rating; Quick Match
gains a Ranked tab), chat, and Conquer the Mountain online.

## 6. The stand-in backend for the prototype

1. **The client side first:** a `PcHub` interface in pc/net.
   - Calls run on a worker thread. Their results and pushed events arrive in a queue that the pages poll once a frame,
     so no page blocks.
   - Two back ends:
     - **Fake**, in process: scripted answers and timers. "Searching" finds a rider every few seconds, then
       `match.found`. It drives every page with no network and makes the frames and CI runs deterministic.
     - **Http:** REST, plus the WebSocket or server-sent events.
   - The HTTP client: WinHTTP on Windows (built in, TLS and WebSockets) and plain sockets on Linux for loopback. To be
     checked in H1 (rule 5).
2. **A local service:** `tools/online/hub_stub.py`, Python's standard library plus the already installed
   `cryptography`. Loopback only; no accounts or services anywhere.
   - It implements §5.1's M calls in memory, with server-sent events (`text/event-stream`) for the pushes. Python's
     standard library has no WebSocket server, and nothing gets installed.
   - It **issues real connect tokens** with token_check.py's issuer.
   - It **starts real race servers** as loopback_race.sh does, with a session key.
   - So two or three hidden clients on one PC can go hub -> Quick Match -> race -> results -> hub over the real pc/net
     path. That is H2's gate.
3. **The real backend (N4)** replaces the stub behind the same `/v1` surface. With Nakama (§7.3) the client's Http
   back end speaks Nakama's API instead, and the `PcHub` interface stays.

## 7. The deferred decisions and the screens

### 7.1 Login (Discord OAuth, email)
- **Sign-in in the browser with a code** (S1, S2) works for both providers:
  - The game asks the API for a device code and opens the system browser at the API's page.
  - The page does the Discord OAuth or the email sign-in. The game polls until done.
  - The game never handles a password or runs a local web server. A second device works too (a phone), which suits a
    controller on a couch.
- **The provider changes only web pages:**
  - **Discord:** consent on Discord, then back to our page. The rider name can be prefilled from the Discord name.
  - **Email:** sign-up, verification and password reset are web pages; nothing in the game.
- **Typing an email and a password with the game's keyboard** is the alternative. It is slow on a pad and puts
  passwords in the game's text input, so it is not recommended.
- **Guest play** (a device-bound account, no sign-up) would let Quick Match start at once. It weakens bans and
  records. A question for the user.

### 7.2 Hosting and region
- **One region (one VPS):** no Region rows; the info line shows the server's city and ping.
- **Several regions:**
  - "Auto" picks by UDP ping to each region's agent (S4, S5, S9), with a manual override.
  - Quick Match queues per region and widens after a minute.
  - The lobby's host picks the region.
- **Who pays and operates** changes no screen, apart from the status and maintenance texts. Capacity limits appear as
  "Waiting for a server" in Searching.

### 7.3 The backend stack
- **Our own service:** §5 as written; the events are ours.
- **Nakama** [A]: its built-ins cover most of §5's later items:
  - accounts (device, email and custom ids, so Discord through custom auth), usernames and display names;
  - friends and blocks, groups, parties with a leader, presence;
  - a matchmaker (properties, queries, minimum and maximum counts), notifications, leaderboards, storage and chat.
  - Ours, as server modules: the allocator call, the token issue, the results intake, OpenSkill.
  - Fill-to-6 with AI after a timeout is ours: a ticket re-queued with a lower minimum after the timeout.
- **The screens are the same either way.** Only ids differ (a lobby code maps to a Nakama match or party id), and the
  client's Http back end speaks the other API.
- **Before choosing:** Nakama's license, a client from the 32-bit exe, and the matchmaker calling our allocator
  (DESIGN §7.3's spike).

## 8. Phases

| # | Slice | Gate | Effort |
|---|---|---|---|
| H1 **done (§12)** | The `PcHub` interface and the Fake back end; the Online row live behind an `online` setting (host only, classic gate off); the hub, Quick Match, Searching, Match Found and Lobby pages on the Fake | scripted pad runs reach every page; frames; classic gate identical; elf_check byte-identical | M |
| H2 | `hub_stub.py` (loopback): the M calls, the events, real tokens, real servers | 2 hidden clients: hub -> Quick Match -> race -> results -> hub; 3 clients in a private lobby; 0 bad hashes | M-L |
| H3 | The hand-off and back: `race.ready` -> pc/net from the front end (no .bat), the loading line, N3D's results -> Race Over / Lobby; Rejoin; the error popups | kill a client mid-race, relaunch, Rejoin, finish; an old build sees Update; a changed data file sees S17 | M |
| H4 **done (§17; H4B)** | The rider scene: 6 FE riders (host), profiles 2-5 from looks, the cache budget raised, the list / card / tag overlay | 6 riders with different looks in a lobby on both PCs; memory and load times in §4.2's table; no regression in character select or Multi Play | M-L |
| H5 **done (§16)** | Sign-in and names against the stub (device flow); stored refresh (%APPDATA%\SSX3, protected per user) | fresh profile -> sign in -> name -> hub; a revoked token -> S1 | M |
| H6 | Track Packs online: the picker's SSX 3 tab, per-member availability, imported tracks in the descriptor (D6) | a lobby race on Garibaldi with 3 clients; a client without it sees "missing" | M |
| H7 | Friends, party, invites, records (after the stack decision); cosmetics in races (§4.5 step 4) | per feature; a race with 6 looks, identical hashes | L |

The real backend (N4) and ranked (N5) follow DESIGN §10. N6 ("client UI") is H1-H7.

## 9. Questions for the user

1. **The entry:** the main menu's existing Online row (recommended), or a new row?
2. **The scene:** riders on the front end's backdrop (E0, what the prototype shows), or a world location behind them
   (E1 a picture captured from your disc on your PC, E2 a live world, E3 the lobby at the start gate; §4.4)? Which
   screens: the hub's party, the lobby and Match Found (proposed)?
3. **Cosmetics online:** (a) everything unlocked, (b) trust the player's save, or (c) unlocks earned online? And in
   races too (descriptor fields), or only in the menus at first?
4. **Rider pick:** per match, from a row or your own slot (proposed), or once on entering Online? Duplicate
   characters in one race (§12 of DESIGN, deferred): allowed?
5. **Quick Match:** AI fill after 60 s? No accept / decline step (proposed)? Track pool default: every track all six
   riders have, Track Packs included, or SSX 3 only?
6. **Lobbies:** empty slots default to AI riders? Public lobbies in the first release, or codes and friends only?
7. **Sign-in:** in the browser with a code for both Discord and email (recommended)? Guest play for Quick Match?
8. **Names:** 3-12 characters (the race's name field holds 12), unique, changeable once a month?
9. **After a race:** Quick Match's Race Again vote, or straight back to searching?
10. **First release:** status, sign-in, names, looks, Quick Match, private lobbies, rejoin, results, reports (H1-H6),
    with friends, party and records later. Agreed?

## 10. Prototype record (scratch only)

Scratch `$S/hub1/` at fork 738e30a8:
- `src/pc/fe/hub1mock.cpp`: a data-driven `cPCStateTabbedMenu` page (a text table of screens: title, tabs, rows,
  panel, popup, scene riders), the game's yes / no popup, the scene;
- `patches/hub1_mainmenu.patch`: the Online row live; with `SSX3_HUB1=<screen>`, Cross on it opens that screen;
- `patches/hub1_riders.patch`: the rider manager's update and render also run the scene's extra riders.

Runs: hidden Windows, lockstep, audio null, fresh saves. The pad script goes title -> Start -> Up -> Cross. The
pictures come from FE2's converted Tricky loading pictures (the JSON mount only). `SSX3_HUB1_C<i>` picks the riders'
characters, `SSX3_HUB1_R<i>` their places.
`SSX3_HUB1_TABLE_FILE` reads the screen table from a file (text edits without a rebuild); `SSX3_HUB1_PROFILE` and
`SSX3_HUB1_USER` set the riders' profile and the page's user (§4.2's runs); `SSX3_HUB1_BOARD` shows the board beside
its rider (not tried). The page reapplies the table's focus row 20 frames after opening (the screen's intro selects
row 0 after `onEnter`).

## 11. The user's decisions (2026-12-05)

- **Cosmetics online: everything unlocked for now.** The user: online progression comes later and separately, with the online Conquer the Mountain; the UI keeps room for a rider level number, a progress icon or both. So
  name tags, the lobby list, results and the profile keep a slot for a level number and / or a progress icon (shown
  empty or as a default now), and the data model keeps room for account progression (option c later).
- **Rider picks: a "Riders" option on the hub's main menu.** The user: a menu where a player ranks riders 1-6 (the order decides which rider they get online) and customises them. So: each account keeps a ranked list
  of 6 riders (each with its outfit / board); a race assigns each human one rider from their list by priority (one
  character per race; the assignment rule for conflicts is to be designed: e.g. the order players joined or
  readied, then each takes their highest-ranked free rider); AI fill takes the remaining characters. This replaces
  the per-match pick of §4 / Q4; the Riders menu is also where customisation lives (the scene shows the rider).
- **The scene: the front end's backdrop for now.** The user: a real 3D environment here later, as PC-only changes once the PC build may diverge further from the PS2 build. Noted as a later goal (E2 / E3 in §4.4). The PS2 build
  itself can stay byte-identical: host-only changes already let the PC build diverge (memory pc-features-layering).
- **Sign-in: Discord + email, no guests** (the browser with a code, §6).
- **The other questions (1, 5, 6, 8, 9, 10): the recommended defaults** (memory decisions-best-judgment), open to
  the user's change: the main menu's existing Online row; Quick Match fills with AI after 60 s, no accept step, the
  pool is every track all riders have (Track Packs included); empty lobby slots default to AI riders, no public
  lobbies in the first release (codes and friends); names 3-12 characters, unique, changeable once a month; after a
  race, Quick Match's Race Again vote; the first release is H1-H6 plus the Riders menu, with friends, party and
  records later.
- **Open, for a later round:** rider stats online (SSX 3's riders carry attribute points earned in the career: equal
  stats online, or each player's own?), and the priority-assignment rule's details.

## 12. H1: the hub's first slice (round H1, 2026-12-05)

H1 is done (§8): the hub runs on an in-process Fake back end, behind the setting `online`. It is host only (the PS2
build stays byte-identical), and the classic gate keeps the Online row greyed.

### 12.1 What landed (the fork patch, on fa69a8fc)

- **pc/hub/**:
  - `hub.h` / `hub.cpp`: the client. Requests return ids; replies and events land in a 32-event ring that the pages
    poll. `PcHubAssign` holds the priority rule (§12.2). The clock is the pad frame count (`PlatInputFrame`, 59.94
    per second), so lockstep runs and the Fake's timers agree.
  - `hubfake.cpp`: the Fake (§12.3).
  - `hubpage.h` / `.cpp`: `cPCHubPage`, the page base. It is a `cPCStateTabbedMenu` on 11my_rules with a right panel
    and an "Lv -" badge with an empty progress slot (§11). It also provides the game's yes / no popup with wrapped
    text, the on-screen keyboard, and back handling.
  - `hubpages.cpp`: the pages, plus the hook definitions.
  - `hubriders.cpp`: the Riders menu.
- **Hooks** (pc/hooks.tsv, all three gated by `online`):
  - `main_menu_online` (`cFEStateMainMenu::onPreRender2D`): the Online row is live.
  - `main_menu_select` (`onWidgetEvent`'s kONNEXT): Cross on the row opens the hub.
  - `char_setup_event` (`cFEStateCharSetup::onWidgetEvent`): back and Continue return to the Riders menu.
- **Settings** (SETTINGS.md):
  - `online`: 0 by default; classic = 1 keeps the row greyed.
  - `online_hub`: `fake`, the only back end until H2.
  - `online_fake`: the Fake's script.
- **Save:** `<save>/pc/hub.txt` holds the Riders list (rank -> character, plus 8 look slots, empty for now) and the
  last Quick Match and lobby choices. It is written atomically on every change.
- **H2 hook point:** H2's stub client replaces the Fake behind the same `PcHubBackend` (`send`, `pump`) /
  `PcHubSink`. The pages do not change.

**The pages.** Triangle goes back one step on every page; the hub's back returns to the main menu.
- **Hub:** tabs Play, Friends and Records; Friends and Records show "Coming later". Play's rows:
  - Quick Match, Create Lobby, Join Lobby (a 6-character code typed on the game's keyboard);
  - Riders;
  - Rejoin Race (greyed until H3).

  The panel shows the service status, plus your ranked list while Riders is focused.
- **Quick Match:** Tracks (any track, SSX 3 only, or Track Packs; saved), Riders, Region and Find Match.
- **Searching:** six slots, plus Cancel; back also cancels.
- **Match Found:** the line-up with each rider's assigned character, "Loading in N", then "Race ready" with the slot
  and server. It ends there; H3 hands off to pc/net.
- **Lobby:**
  - Riders tab: six slots (open slots are AI riders), Ready, Start Race (host only, once everyone is ready), and
    Leave Lobby. The host can kick, with a confirmation.
  - Race Settings tab (host only): Track (opens the picker), Mode, Empty Slots, Lobby visibility and Region.
  - Leaving asks first. A closed lobby or a kick shows a popup, then returns to the hub.
- **Track picker:** tabs SSX 3, SSX 2000, Tricky and Custom, built from pc/tracks/packs.h. You pick a track, then
  its mode; only Race is active. The SSX 3 tab lists only Snow Jam for now (H6).
- **Errors:** the game's yes / no popup with the service's text. If the service is unreachable, the service rows are
  greyed and Riders stays usable.

### 12.2 The priority rule

The user: a ranked list of riders 1-6 sets the assignment priority online.

1. **Order the humans.** In a lobby, the order is when they pressed Ready (first ready, first pick). In Quick Match,
   it is when they entered the queue. Ties go by account id.
2. **Assign.** In that order, each human takes the highest-ranked character on their list that no one before them
   took.
3. **AI slots** take the remaining characters; the game picks them at load.

Each list has six distinct characters, and at most five riders come before anyone, so everyone always gets one of
their six.

Where it runs: the service. `assign` in tools/online/hub_stub.py gives a race its line-up (match.found's `assigned`).
Match Found and the panels show the result ("jmac rides Mac: rank 1 in their list"). `PcHubAssign` in
pc/hub/hub.cpp is the Fake's copy of the rule; the client draws the service's values and computes none (a service
before round PT sent -1 for every lobby member: the lobby page applies `PcHubAssign` itself then).

**In a lobby, before the start (round PT, fork issue #54).** The lobby's members carry `assigned` too (the field was
always -1 there; no field added). The service fills it with the race's own code: `lobby_order` (the ready members by
ready order, ties by account id; the Start verb takes its humans from it) and `assign`, in `lobby_picks`. The Riders
panel and the rider scene show:
- **A ready member:** the character the race will give them. It changes only if someone who readied before them
  un-readies: they then move up, and may get a higher pick.
- **A member not ready yet:** "Zoe if ready now", the character they would get by readying now: the highest-ranked
  one on their list that no ready member took. Two members not ready may show the same character. Whoever readies
  first takes it, and the other's row moves on to their next pick.
- **At the start:** Start needs everyone ready, so every row is then the race's line-up.

Before round PT, the client computed the panel itself, with the members not ready after the ready ones in account id
order. When they readied in another order, the panel named the wrong rider. Round LB1's Windows test saw it: three
players with the same list, and the race's riders rotated by one from the panel's. Checks:
- the presence self-test's case: three riders with one list, readied out of id order, then one un-readies and
  readies again, each step's `assigned` as above, and the race's line-up equal to the lobby's;
- hub_check.sh's `check_panel`: each client logs the riders as its panel shows them (`lobby CODE: riders: NAME
  CHARACTER, ready N; ...`), and the last line before a lobby's match.found must equal that match's line-up;
- round PT's Windows hub_check (`--profile pc --humans 3 --bots 2`, the host readying 30 s after the two partners,
  all three with the default list): while waiting, the host's row read "Psymon if ready now" (Zoe and Moby taken by
  the partners, ready 1 and 2); match.found gave Zoe, Moby and Psymon as shown (`check_panel` ok). Back in the lobby
  after the race, nobody ready, all three rows read "Zoe if ready now" and the scene showed three Zoes, drawn whole.
  (Its one FAIL, `records ui`, is `--after`'s Records check: these runs used `--after` only to stay in the lobby.)

### 12.3 The Fake

- **Account:** Rider1001.
- **Quick Match:** a rider is found every 2 s (`every:S`); at six riders, match.found; race.ready 5 s later.
  `fill_ai[:S]` fills the rest with AI riders.
- **Create Lobby:** two riders join at 2 s and 4 s, and get ready at 6 s and 9 s.
- **Join Lobby** (any code): host snowcat is ready, and kaori_s gets ready at 5 s. The host starts 3 s after everyone
  is ready.
- **Start:** match.found, then race.ready. The lobby then reopens with the readies cleared.
- **Other scripts:** `leaver`, and `error:KIND` for each failure point in §2.7.

### 12.4 Customize: what it reuses, and what online gear needs

**What it reuses.** Customize opens the game's own Setup Character (09set_char: Equip Gear, Rider Details, Music) for
the chosen character, as player 1:
- The Riders menu saves player 1's character and controller mask, sets the character
  (`cBENewPlayerInterface_setPlayerCharID`, `cFERiderManager_setHumanCharacter`), and pushes `cFEStateCharSetup`.
- `char_setup_event` restores both and reopens the Riders menu on that rank.
- The controller mask matters: Setup Character only takes the pads in player 1's mask. Character select normally
  sets it.

**What online gear still needs:**
- **Reading the gear:** the equipped bolts must be read into `PcHubLook` (8 slots). `tBEProfileBolt`'s equipped flag
  is not identified yet; 0x10 is "owned".
- **Unlocks:** "Everything unlocked" (§11) needs its own profile, or a copy that is restored afterwards. Today
  Customize shows, and writes to, the career profile's unlocks.
- **Other riders' looks:** profiles 2-5 (H4).
- **Gear affects stats:** bolts carry `equipPoints` (`cBEBoltInterface_getUsedEquipPoints` sums them), and these
  feed rider stats. So if gear changes stats, looks are simulation inputs: they belong in the data hash, and they
  bear on §11's open question about stats online.

### 12.5 Gates

All runs: hidden Windows, lockstep, audio null, on the fa69a8fc build unless marked; err2 ran on 39cfcdc2.

- **Pages:** the scripted pad runs reach every page and come back to the main menu:
  - qm4: hub -> Quick Match -> Searching -> Match Found -> race.ready -> hub -> main menu;
  - lobby4: Create Lobby -> Ready -> Start -> Match Found -> Lobby -> Race Settings -> picker (Tricky, Garibaldi,
    Race) -> leave (yes) -> hub -> main menu;
  - join4: the keyboard (K7M2QA) -> Lobby -> Ready -> the host starts -> race.ready -> leave -> hub;
  - riders4: rank changes, Customize -> Setup Character -> back -> Riders -> hub -> main menu;
  - err2 (unreachable) and kick4 (kicked): the popups. Long questions now wrap inside the frame.
- **Rule results:**
  - Quick Match line-up: kaori_s (order 1) takes Zoe; Rider1001 (order 2) gets Moby, their second choice.
  - Joined lobby: snowcat -> Psymon, kaori_s -> Zoe, Rider1001 -> Moby.
- **Persistence:** riders3 (39cfcdc2) saved "Moby Psymon Zoe Griff Viggo Elise". persist1 (a restart on the
  same save folder) loaded the same list.
- **Classic gate** (online off): identical at -O0 and -O2 (3000 race ticks).
- **elf_check:** the asm-only build passes its checksum, and the hybrid build is byte-identical.
- **Other checks:** override_check, 0 findings (26 overrides, 56 hooks); trap_check, 0; cc_check, 0 fatal;
  odr_check, 0 outside the baselines; determinism audit OK (linux, win32).
- **Windows boot:** online=0 boots to a main menu with the Online row greyed; online=1 reaches the hub.

Frames are in review/h1/ (20 PNGs, 01-20: from the main menu through every page and back). Most come from
the 39cfcdc2 runs, which have the same UI; the popup wrap, the keyboard and Setup Character come from fa69a8fc.

### 12.6 UX3: what changed in the hub's behaviour (round UX3, 2026-12-06; UX1.md section 10)

With `online_ui = new` (the default) the Riders and Profile tabs are pc/ui screens; H1's Riders menu stays for
`online_ui = h1`.
- **The order:** the Riders tab's cards are the priority list. Pick up, move, drop: `PcHubSetRiders` saves
  pc/hub.txt and sends it, as H1's menu did; the order survives a restart.
- **Change rider:** the game's Select Character (`cFEStateCharSelect`), not H1's text list. Choosing a rider who is
  already in the list swaps the two picks (`PcHubRidersPut`); the hub reopens on Riders, the card focused, a toast
  saying what happened. Player 1's character, controller and cheat ids are saved first and restored (with
  `submit`) after, so the career's selection is unchanged.
- **Customize:** as §12.4, but it returns to the Riders tab on that card (`PcHubCustomize(..., kPcHubFromRidersTab)`).
  **Still open:** it writes the career profile's gear (Setup Character edits player 1's career bolts); online
  looks need their own store (§12.4).
- **Back on Play** asks first (Leave Online?, Stay by default; "This cancels your search." while one runs).
- **Service errors** (create, join, queue) show as a dialog with OK instead of H1's popup; cancelling a search
  shows a toast.
- **Join lobby** opens the code sheet (no 0 O 1 I L; the PC keyboard types into it), not the game's keyboard.
- Change rider and Customize are refused (a toast) while a Quick Match search runs: the search would hand over to
  the race with the game's front end on another screen.

### 12.7 UX4: what changed in the hub's behaviour (round UX4, 2026-12-06; UX1.md section 11)

With `online_ui = new` the lobby and Match found are pc/ui screens (`PcHubNewLobby` / `PcHubNewMatchFound` pick
them); H1's pages stay for `online_ui = h1`.
- **Ready is one button** whose role changes (Ready, Unready, Start race, Race again) under one focus id, so the
  focus never drops when the role changes. The host can start only when every rider is ready; the button says
  whom it waits for.
- **The assignment is live in the roster:** each row shows the rider that member would ride now (`PcHubAssign`:
  first ready, first pick), "for now" until they ready.
- **Change track** is a sheet (host only): tabs SSX 3 and each Track Pack, then the mode (Race only). It sends
  `PcHubLobbySetSettings` and the choices; a member sees the card change.
- **Remove a member** (host): Cross on their row, then "Remove X?" (Stay first).
- **Leave** asks first ("Leave the lobby?"); LobbyClosed and Kicked show a dialog, then the hub.
- **Match found** has no accept step: the line-up, the server, "Loading in N", then Race ready. Back cancels a quick
  match's queue.
- **The loading screen** of an online race is pc/ui's (UX1C), not the game's Multi Play load screen; classic and
  `online_ui = h1` keep the game's.
- **After a race** (with H2's results API): the lobby shows the last race's standings and the Race Again vote in the
  button (yes / take back), the count and the time left.

## 13. Rider stats online (the user's decision, 2026-12-05)

The user: maxed stats for every rider in online races for now; stat progression later, in the online career variant only. So in every online race (Quick Match, lobbies, the descriptor races today) every rider's attributes are
the maximum, whatever the player's career save or gear (gear's equipPoints included): looks stay cosmetic, and no save
can change the simulation. Stat progression comes later with online Conquer the Mountain. This answers §11's open
"rider stats online" question and H1's equipPoints finding. Implemented in pc/net (round N3E's add-on, or the next N
round): the descriptor carries the rule, every machine applies it at the load, the state hash covers it.

**Status (round N3F, 2026-12-05): implemented** (SESSION.md §15.3, RACE.md §3 "The attributes"): the descriptor's
`stats_max` (default 1), every rider's row at its character's maximum (11 / 11 on Snow Jam's cast) from the load,
`mStatsIndex` cleared, the hash's `rN.stats` group. Gear turned out to add no attribute in SSX 3: a bolt's equip
points are its polygon budget (`cBEBoltInterface::getUsedEquipPoints`), so the save's career levels were the only
difference the rule removes.

## 14. H2: the loopback stub, the Http back end, the race hand-off (round H2, 2026-12-06)

H2 runs the hub against a service over HTTP and starts real online races from it. Everything is loopback; the real
service is N4.

### 14.1 The stub: tools/online/hub_stub.py

- **What it is:** §5.1's first-release calls in memory, Python's standard library only. It runs under Windows' Python
  (the race servers are Windows exes; a Windows client cannot reach a WSL listener, so every H2 run is Windows-only
  loopback) and under WSL's.
- **Sign-in stand-in:** `POST /v1/auth/dev {name}` -> `{access, me, status}`. The same name is the same account while
  the stub runs; no name: `RiderNNNN`. H5's device flow replaces it.
- **Calls:** status, me, `PUT /v1/me/riders`, queue / cancel, lobbies (create with a code, join by code, leave with
  host hand-over, ready in order, settings, kick, start), `POST /v1/races/{id}/vote`, `GET /v1/races/{id}/results`.
  Errors are `{error, message}` with §2.7's words (`full`, `not_found`, `not_allowed`, ...).
- **Events:** `GET /v1/events`, server-sent events (`event:` / `data:` lines, a keep-alive comment every 10 s):
  `queue.status`, `match.found`, `race.ready`, `lobby.updated`, `lobby.kicked`, `race.results`, `vote.updated`,
  `vote.closed`. Each event's data is `{queue | match | race | lobby | results | vote: {...}}`, the same objects a
  reply carries.
- **Quick Match:** a full six makes a match at once; otherwise the oldest search's `--ai-fill` seconds (default 60)
  make one with AI riders for the rest. Queue order is the priority order (§12.2).
- **A race:** the stub assigns the characters (PcHubAssign's rule), writes the descriptor (humans first, `stats_max 1`,
  the riders' names, a random seed), makes a session key (`os.urandom`, a file in the race's run folder, deleted when
  the race ends), and starts the exe as a dedicated server (the env of loopback_race.sh's server role). match.found
  goes out at once; race.ready (a real connect token per human, token_check.py's layout) once the server listens and
  5 s have passed.
- **Tokens:** XChaCha20-Poly1305 as token_check.py; with the `cryptography` package where it is installed (WSL), else
  in Python (RFC 8439). `--self-test` checks the Python AEAD against RFC 8439's vector and, under WSL, against
  `cryptography` on 200 random cases; a Python-issued token opens with token_check.py.
- **After the race:** the server logs the standings at the race's end and exits; the stub reads the standings line
  (places, scores, DNF) and AUTO (the bot drove a slot) and sends `race.results` to the race's humans at once, so they
  usually arrive while the clients still show the game's results screen. A lobby goes back to `open` with the readies
  cleared; a Quick Match opens the Race Again vote (`--vote` s, default 20): a majority makes a new match from the yes
  voters on the pool's next track (the pool is Snow Jam alone until H6), else `vote.closed`.
- **Options:** `--exe`, `--port` (47800), `--runs` (default %TEMP%\ssx3_hub), `--ai-fill`, `--vote`, `--race-ports`,
  `--code` (the first lobby's code, for tests), `--ctl FILE` (stops on "exit", and stops its race servers).
  Round XH1 (SESSION.md section 9.8): `--bind ADDR[,ADDR...]` (default 127.0.0.1), the addresses the service listens on;
  the first is the race address (the race servers bind it, race.ready and the tokens name it). The race servers no
  longer inherit a client's test variables (SSX3_NET_PAD, SSX3_PAD_SCRIPT, SSX3_HUB_TEST, SSX3_ONLINE*, ...).

### 14.2 The Http back end: pc/hub/hubhttp.cpp

- `online_hub = http`, `online_service` (127.0.0.1:47800), `online_name` (SETTINGS.md).
- **Threads:** a worker runs the requests in order (sign-in first); an events thread holds `/v1/events` open,
  reconnects after a drop and then asks for the status and `me` again. `pump()` hands both threads' results to the
  client's sink on the main thread, in order (a 64-entry ring).
- **Model updates:** any reply's or event's `status`, `me`, `queue`, `lobby`, `match`, `results`, `vote`, `race`
  objects update the model, so a reply and the event it causes agree.
- **Transport:** WinHTTP on Windows, loaded from winhttp.dll at the first call (no link change; prototypes and
  constants as llvm-mingw's winhttp.h declares them). A synchronous `WinHttpReadData` waits to fill its buffer, so a
  short event would sit in it: each read asks `WinHttpQueryDataAvailable` first. BSD sockets on Linux (loopback).
- **Every call** sends `X-SSX3-Build` (the build id). The data hash header is H3's.
- **No standard-library containers:** the host's C++ is gnu++98 without them. A small JSON reader and byte buffers.

### 14.3 The hand-off: pc/hub/hubrace.cpp, pc/net/nethub.h

1. **Boot:** a process with `online` 1 and `online_hub = http` boots *armed* (pc/net/netgame.cpp): the session's frame
   hook is in place and the presentation pool is on from the arena's set-up, as for every online peer. No session runs.
2. **race.ready** with a token: `PcHubUpdate` (any hub page's frame) starts a client session (`PcNetHubConnect`: the
   server, the token in memory, the slot) and pumps it each frame (`PcNetHubPoll`: the data hash, the connect, the token
   handshake, the accept).
3. **The accept's descriptor** asks for the race (`PcRaceLoad`). The hub writes it into the back end
   (`PcRaceFrontEndSubmit`: race_fe's submit, factored out) and starts the game module the front end's own way
   (`cFECustom::getNextState`'s case 23: a cPreGameLoadScreen).
4. **The race runs as a .bat client's:** N3G's wait at the barrier, maxed stats, N3H's spectating, N3D's results.
5. **Back:** at the module's end, hook `hub_return` (cRealFE::loadStartState) opens, in place of the title, the lobby
   screen: the lobby's post-race state when this client is in one, or (pc/ui's screens) a quick match's standings and
   its Race Again vote when that race's results are in; else the hub's first page (results that come later stay in
   `PcHubGetLastRace`).
6. **A failure before the load** (the server unreachable, a refusal) ends the session with no exit: a log line, and
   the hub stays up. The popups and Rejoin are H3's.
7. **The boot's profiles** are now copied at the first front end's start (hook `race_boot`, cSSXApp::startFELoad), not
   at the debug front end's first frame, so a hub client (the real front end: a title, then maybe a save loaded) pins
   them before any save can change them. The log line's fnv is f7c428e9 in every process with the presentation pool
   (hub and .bat clients alike) and 902bdf54 in the server (no pool): the copy holds heap pointers, not simulation
   state; 0 bad hashes in every gate.
8. **The sound seam:** an armed process installs pc/net/sndseam.cpp's seam at boot as a .bat client does
   (`PcNetHubWanted`, read by both units, so static initialisation's order does not matter). Without it the first
   rollback stopped the client ("online rollback without the sound seam").

### 14.4 Results and the vote in the client (UX4's request)

- `PcHubGetLastRace()` (`PcHubStanding`: place, id, name, character, you, AUTO, finished, time, slot) and event
  `kPcHubResultsChanged`.
- `PcHubGetVote()` (open, yes, needed, voters, time left, mine), `PcHubRaceAgain(yes)`, event `kPcHubVoteChanged`,
  and `PcHubMember::again`.
- The Fake's `race[:S]` script makes up results S s after race.ready, then a Quick Match vote with the fake riders
  voting yes at 2 s and 4 s.
- A time is the server's final score in race ticks (59.94 per second), as ms.
- UX4's post-race lobby (pc/hub/hublobby.cpp) is compiled against them (its `PC_HUB_HAS_RESULTS` guards removed).
  After a quick match its roster lists the match's riders with their votes (the sink's vote carries the yes voters,
  so `PcHubGetMatch().riders[i].again` follows the vote). Match Found's Back after a quick match whose results are in
  (the Fake's `race:S`, where no race runs) opens the same post-race view.
- `hub_return` pumps the client before it picks the screen: no hub page runs during the race, so the results and any
  lobby update that came in meanwhile are still in the back end's queue (64 entries, the oldest dropped).

### 14.5 Gates

All Windows hidden loopback runs (tools: the stub under Windows' Python; runner `h2run.sh` in the round's scratch):
- **Quick Match, 2 clients** (fork 810a8412, UX3's screens): hub -> Quick Match (2 humans + 4 AI after the fill) ->
  Match Found -> the race -> N3D's results -> the hub; 498 hashes checked, 0 bad on each client.
- **Private lobby, 3 clients + their server** (810a8412): create (code K7M2QA), join by code, ready, start -> the
  race -> back to the lobby (readies cleared); 536 hashes, 0 bad on each.
- **On UX4's screens** (fe2b73bf): the quick match returns to the post-race view (standings, the riders' votes, Race
  Again: 1 of 2 yes, closed after 15 s), 545 hashes, 0 bad; the lobby returns to the lobby with the last race's
  standings, 456 hashes, 0 bad on each of 3.
- **The Fake:** the hub, a quick match and Match Found frame for frame identical to the fork without H2 (835 frames,
  Linux, lockstep); with `online_fake = race:12` the post-race view after Match Found's Back.
- Classic identical -O0 / -O2 (online off); elf_check (retail checksum, hybrid byte-identical); trap, odr, cc,
  override checks clean; pun_check unchanged (91 283 55 0 1); the determinism audit OK (Linux, Windows).

Found on the way:
- WinHTTP's synchronous `WinHttpReadData` returned an event only once its buffer filled (14.2).
- An armed process rolled back without the sound seam and stopped at its first rollback (14.3, item 8).
- The results came in during the race, but no hub page pumped them before the return (14.4).

### 14.6 How to run

- **The user:** `play\ssx3_hub.bat [1-3]` (tools/port/play.sh; PLAYTEST.md (private notes) section 16): the stub, the game with the
  hub on http, and optionally a hidden partner.
- **By hand (Windows):** `py -3 tools\online\hub_stub.py --exe C:\...\ssx3_host.exe` (add `--ai-fill 15`, `--code
  K7M2QA`, `--ctl FILE`), then each client with `[online] online = 1`, `online_hub = http`, `online_name = NAME`
  (or SSX3_ONLINE=1, SSX3_ONLINE_HUB=http, SSX3_ONLINE_NAME). `python3 tools/online/hub_stub.py --self-test` checks
  the token code.
- **Scripted clients:** SSX3_HUB_TEST (pc/hub/hub.cpp), steps run in order once the hub is up: `quick`, `create`,
  `join:CODE` (retried for 2 s), `ready`, `start:N` (the host, once N members are all ready), `again` (votes Race
  Again once the vote opens). With a pad script to the hub and SSX3_NET_PAD for the ride, as the gates.

### 14.7 Open

- A save's My Rules (`cBERules_mRules`) are not pinned for a descriptor race the way the profiles are. A hub client
  with changed rules may differ from the server's boot rules (AI head start, ...). The gates use fresh saves.
- The Race Again pool is Snow Jam alone until H6, so "a new track" is the same track.
- A failure after the load still exits the process, as it does for a .bat client (H3).

## 15. H3: Race Again's crash, the load cards, Rejoin, the error popups (round H3, 2026-12-06)

### 15.1 The crash at the second race

H2's qm5 lost a hub client at the second race's load (0xC0000374, heap corruption; some runs 0xC0000005 in
pthread_create). The cause was a test input, not the hub: pc/net/netgame.cpp `ReadPadScript` reads `SSX3_NET_PAD`
(the scripted rider every gate client uses) at each session `Open`, and it never reset its count. A hub process opens
one session per race, so the second race appended its events after the first's while the capacity it sized the buffer
from restarted at 0: about 19 KB written past the end. The minidump showed the pad records ({tick, slot, 10, 1.0f})
inside a pthread structure. `ReadPadScript` now frees and resets the buffer, its counts and the held pads first. A
player never sets `SSX3_NET_PAD`, so retail-like play could not hit it; every multi-race gate could.

How it was found, for the next one: a heap corruption is a fail-fast that the unhandled-exception filter never sees, so
there was no report. host/plat/wincrash.c now adds a vectored handler for 0xC0000374 that writes the crash report and
the minidump first. llvm-mingw's lldb reads the dump (`lldb ssx3_host.exe --core crash.dmp`, then `memory read`), and
llvm-symbolizer turns the report's addresses into lines.

### 15.2 The loading screen's cards (protocol 5)

Each client sends its load percent through the race server, and the server sends every slot's state and the AUTO
deadline back every 250 ms (SESSION.md §19: `kNetMsgLoading` 11, `kNetMsgLoadState` 12, START's late byte).
pc/hub/hubload.cpp `NetFeed` (each drawn frame of the loading screen) gives `PcNetLoadProgress` the game's own percent
and feeds `PcNetLoadState` to `PcHubLoadSetSlot` (the other riders' cards: 0 .. 100, READY, AUTO; no word yet: the
unknown state), the local ping, and `PcHubLoadSetDeadline` (the countdown). The server's deadline is the stub's
`--load-wait` (20 s; `SSX3_NET_LOAD_WAIT` on the server): from the first ready rider, the rest have that long; a slot
not ready then starts on the bot (AUTO) and its client catches up when it gets there. Ready means at the start line:
a rider whose load is done (100 % on the cards) watches its intro first (N3G), and READY comes after it. No simulation effect: the cards
are drawn from messages, and the start rule only moves the start of slots that would otherwise hold everyone.

### 15.3 Rejoin

The service names the race an account is still in (`GET /v1/me` `active_race`, while the race runs), and
`POST /v1/races/{id}/rejoin` sends that account's `race.ready` again, with the same connect token (the stub keeps the
tokens per race). The client: `PcHubMe.activeRace`, `PcHubRejoin` (`kPcHubReqRejoin`; the Fake answers not allowed),
and a **Rejoin race** tile at the top of the hub's Play tab while it is set and no race is on. The hand-off is H2's;
the race server finds the slot by the token (N3A's rejoin), the bot hands it back, and the client fast-forwards (N3's
catch-up) and rides on. `play\ssx3_hub.bat` now asks, when the game is closed, whether to start it again (the service
and the partner stay up), so a player can close the game mid-race and come back to Rejoin.

### 15.4 The error popups and the version checks

| Popup (pc/ui dialog) | Cause | Where | Test |
|---|---|---|---|
| Can't reach SSX 3 Online | the status call unreachable | the hub page, on the status change (`statusPopup`, once per change) | no service on the port |
| Update needed | 426 `old_build` on any call | the same; the status row turns to Update needed | stub `--builds X` |
| Game data differs (S17) | 409 `data_mismatch` on a queue or lobby call | the same | stub `--data 00000000` |
| Can't join | 409 `full`, 404 | the hub page (its own join, or SSX3_HUB_TEST's) | stub `--lobby-max 2`, a third member |
| Removed (Lobby closed) | `lobby.kicked` (`lobby.closed`) | the lobby screen (UX4), or the hub page if it shows | the host's `kick` step |
| Could not reach the race server | no reply in 10 s after race.ready | Match Found (or the hub page, after a Rejoin) | stub `--bad-race-addr` |

The data hash (pc/net/datahash.cpp, what the UDP connect checks) now starts at the hub's first pump in an armed
process (`PcNetHubDataHash`) and goes on every call as `X-SSX3-Data: %08x`; queue and lobby calls wait for it (up to
30 s). The build goes as before (`X-SSX3-Build`). The stub checks them only when given `--builds` / `--data`. The
10 s is counted in pc/hub/hubrace.cpp from the connect (from the data hash's end if later); the session gives up after
120 s of silence on its own, which the .bat flows keep. After the failure the race goes on with AUTO and the hub shows
Rejoin race.

### 15.5 H2's smaller open items

- **My Rules pinned:** pc/net/race.cpp copies the boot's `cBERules_mRules` with the profiles (`sBootRules`) and puts
  them in place for a descriptor race, the player's own back after it (`PinBootProfiles`, `UnpinProfiles`, the race
  tables' save and restore). The log line: `the boot's profiles and rules copied at ... (fnv ..., rules ...)`.
- **AI characters in the results:** the server's standings add `race N characters (rider: character): ...` (each
  rider's `mAIIndex` through `cBELibrary_getCharacterID`); the stub fills the AI rows' `character` from it.
- **The track pool:** the stub's pool is the five SSX 3 race locations the lobby picker lists (0 .. 4); Race Again
  takes the next. The client names an SSX 3 track by the game's own name (`PcHubLocationName`), whatever the service
  calls it.
- **Test steps:** `SSX3_HUB_TEST` adds `raced:N`, `rejoin`, `kick`, `sleep:S`; `SSX3_HUB_TEST_HOLD=MS` holds the race
  connect after race.ready (a slow rider: the deadline). The stub adds `--load-wait`, `--builds`, `--data`,
  `--lobby-max`, `--bad-race-addr`.

### 15.6 Gates (Windows -O2, hidden, loopback; fork 47fe02c8 .. d087aa34 + H3)

| Gate | Result |
|---|---|
| Race Again, 1 human x 2 (qm3f) | 3 races each in one process, no crash, 477 .. 505 hashes, 0 bad |
| Race Again, 2 humans (qm2h) | 3 races (Snow Jam, location 1, location 2), 476 / 541 / 534 hashes, 0 bad, both; exit 0 |
| Lobby, 3 humans, 3 races (lb3) | the host starts 3 races in a row, back to the lobby each time; 536 / 487 / 513 hashes, 0 bad, all three; exit 0 |
| The deadline (ld: `--load-wait 6000`, kim holds its connect 15 s) | `slot 2: no player at the deadline`; kim joins late at tick 32 and catches up at tick 531 in 8.3 s; 484 / 483 / 483 hashes, 0 bad; all back to the lobby |
| Kill / relaunch / Rejoin / finish (rj) | rbravo exits at tick 1500 with no goodbye; the relaunched game (the same account) gets Rejoin, rejoins slot 1 at server tick 3171, catches up at tick 3768 in 10 s, finishes driving; 522 hashes, 0 bad, both |
| Quitting during a load (ql) | the ctl's exit 1 s into the race's loading screen: exit 0, no crash report |
| The popups (one hidden client each; the dialog's log line) | Can't reach SSX 3 Online (no service); Update needed (`--builds zzz`); Game data differs (`--data 00000000`); Can't join: That lobby is full (`--lobby-max 2`); Removed (the host's `kick`); Could not reach the race server: no reply from the race server in 10 s (`--bad-race-addr`, on Match Found) |
| The loading cards (frames, review/h3/; d3d11 window dumps) | each view fills every card: the host READY with jill's and kim's bars loading (`h3_load_host_view`); jill at 3 % with the host at 100 % (`h3_load_jill_view`), then READY (`h3_load_jill_ready`); kim behind at 1 % (`h3_load_kim_slow_view`) and, after the start, at 2 % with both others READY (`h3_load_kim_late_view`); kim 12 s behind with a 30 s deadline: `3% Loading... - AUTO in 0:23` (`h3_load_auto_countdown`) |
| net_selftest (Linux, Windows) | PASSED (the new codec checks and fuzz seeds included) |
| classic -O0 / -O2 (Linux) | identical, 3000 ticks, both |
| elf_check | the retail checksum; the hybrid build byte-identical |
| trap / odr / cc / override / pun / determinism audit | 0 / 0 outside the baseline / 0 fatal / 0 / 91 283 55 0 1 (the base's) / OK both binaries |
| layout_check (d087aa34 + H3) | -O0 8.4 MB, -O2 10.2 MB below the arena; H3 adds no static buffer over 1 KB |

### 15.7 Open

- The deadline arms at the first ready player only: a race no one connects to waits (the service should end it).
  *Round N5 (SESSION.md section 20): the load cap (`SSX3_NET_LOAD_CAP`, by default 3 times the load wait: 60 s with
  the stub's 20 s) starts a race nobody is ready in on AUTO (the connected riders join late), or calls it off when no
  rider is in it (the server exits 5 with no standings: the stub's race is over with no results).*
- A late join's server log counts the bot's ticks from the join, not from tick 0 (`the bot drove N ticks from 33`);
  the results' AUTO mark is right.
- The stub's 2-letter names are refused (3 .. 12): a test name like `ob` fails its sign-in. Since H3 the hub shows the
  sign-in's own refusal (426, 400) instead of "Can't reach".
- The loading screen shows only while this client loads: a rider done early goes on to its intro (N3G) within a
  second, so its "Waiting for N riders - AUTO in m:ss" line is barely seen. Since H3 a rider still loading sees
  "Loading... - AUTO in m:ss" once the deadline runs, which needs another rider at the start line, after its intro.
  A rider 4 s behind with a 6 s deadline (lc) was still in its intro at the deadline and started on AUTO for a
  moment; the default 20 s leaves room for that.

## 16. H5: sign-in and rider names against the stub (round H5, 2026-12-06)

H5 replaces H2's stand-in sign-in with §7.1's device flow, against the loopback stub. There is still no external
identity provider: the stub's own page stands in for Discord and email.

### 16.1 The stub: the device flow, tokens, names (tools/online/hub_stub.py)

- **Device flow** (RFC 8628's shape):
  - `POST /v1/auth/device {provider}` -> `{device_code, user_code, verify_url, verify_url_complete, interval,
    expires_in}`. The device code is the game's secret for polling. The user code is shown in the game: 8 consonants,
    `XXXX-XXXX` (no words, no look-alikes).
  - `POST /v1/auth/device/token {device_code}` -> 428 `authorization_pending`, 410 `expired_token`, 403
    `access_denied`, or 200 `{access, refresh, expires_in, refresh_expires_in, me, status}`. A code signs in once.
- **Confirming a code**, three ways:
  - the page `http://127.0.0.1:PORT/device` (`?code=` prefills it; round XH1: `verify_url` names the address and port
    the game called, so a game on the other PC gets main's Tailscale address):
    the code, an "identity" (any text: the stand-in for a Discord or email account; the same identity is the same
    account), Approve or Decline;
  - the `--ctl` file's `approve CODE [IDENTITY]`, `approve all`, `deny CODE`;
  - `--auto-approve S` (tests): every code after S seconds, each as a new account.
- **Tokens** are opaque random strings:
  - the access token (Bearer, `--access-ttl`, default 900 s) lives in memory;
  - the refresh token (`--refresh-ttl`, default 30 days) is kept only as its SHA-256, in a *family* (one sign-in on
    one device).
- **Rotation:** `POST /v1/auth/refresh {refresh}` spends the old refresh token and returns a new pair.
  - A spent token coming back revokes its family (a copied token), with one exception: the newest spent token within
    60 s gets a new pair again (its reply was lost on the way).
  - Refusals are 401 `signed_out` with the reason: "Your sign-in expired." / "You were signed out." / "...used
    somewhere else."
- **Revocation:**
  - `POST /v1/auth/logout {refresh}` revokes the family.
  - The `--ctl` file's `revoke NAME|ID|all` revokes every family of the account: the account leaves its queue and
    lobby, its stream gets `auth.revoked {reason}`, then the stream closes.
  - `expire NAME|ID|all` ends the families as if their time had run out.
  - An event stream closes when its access token stops being valid (checked every 10 s). The game then reconnects,
    gets 401 and renews, or finds it is signed out.
- **Names:**
  - `GET /v1/names/{name}` -> 200 `{available}`, 400 `name_invalid` / `name_reserved`, or 409 `name_taken` with three
    free `suggestions`.
  - `PUT /v1/me/name {name}`: the same checks; 429 `name_cooldown` (`--name-cooldown`, 30 days, after the first
    choice).
  - The rules: 3-12 characters of letters, digits, `-` and `_`; a letter or digit first; unique in any case.
  - Reserved: the 10 riders' names, `AI`, `Host`, `Server`, `Rider` and `RiderNNNN`, ...; names containing `admin`,
    `moderator`, `official` or `staff` are refused (a placeholder for the real filter).
  - A new account has no name (`me.name_set` false): queue and lobby calls answer 403 `name_required` until it picks
    one.
- **`--state FILE`** keeps the accounts, names, Riders lists, the identities' hashes and the live families' hashes
  across restarts (0600, written atomically). No token is ever written there or logged.
- **H2's `POST /v1/auth/dev {name}`** stays for tests and the scripted partner. It cannot take a name a device-flow
  account owns (409).
- **The self-test** runs the flow end to end on a loopback port in-process: the page; pending; the name rules
  (invalid, reserved, taken with suggestions, cooldown); rotation, grace and reuse; logout; expire and revoke;
  decline; the code's expiry. It also checks the stub's log: 21 tokens issued, none of them logged.

### 16.2 The client: pc/hub/hubhttp.cpp, hubstore.cpp, hub.cpp

- **The model:** `PcHubAuth` (`PcHubGetAuth`, event `kPcHubAuthChanged`) has these states:
  - Checking: a stored sign-in renews;
  - SignedOut, with why: none, ended (expired or revoked), player, cancelled, code expired, declined, failed;
  - Starting, then Waiting: the code, its page, its expiry, the poll interval;
  - NeedName, then SignedIn.

  The tokens never enter the model: they stay in the back end, are wiped from the stack after use, and never reach a
  log.
- **At start** (the constructor, main thread), the back end reads the stored sign-in (§16.3):
  - one for this service: Checking;
  - none: SignedOut at once, so the main menu's Online opens the sign-in screen directly (`PcHubNewHub`).
- **The silent sign-in:** the first call that needs the account renews the session (`POST /v1/auth/refresh`) and
  stores the rotated token again. Each renewal rotates.
  - A 401 on any call clears the access token, renews and retries once.
  - The events thread's 401 sends a `me` request, so the worker renews at once.
  - A refused renewal (400 / 401 / 403) forgets the stored token and signs out ("ended", with the service's words).
  - Unreachable: Checking stays, and the hub's "Can't reach" popup shows as before.
- **The device flow:**
  - `PcHubSignIn(provider)` gets the code.
  - The client's timer (`PcHubUpdate`) polls every interval until the code is confirmed, declined, or expires. At its
    expiry the client drops it (SignedOut, code expired).
  - `PcHubSignInCancel` drops it too. A poll answered after a cancel is ignored: the device code must still match.
- **Names:** `PcHubCheckName` / `PcHubSetName`, the client-side rules in `PcHubNameValid`, and the service's
  suggestions in `PcHubAuth::suggest`.
- **`PcHubSignOut`:**
  - `POST /v1/auth/logout {refresh}`;
  - the tokens, the waiting code and the stored file are dropped whatever the service says;
  - the session counter bumps, so the old event stream's events are dropped.
- **`auth.revoked`** on the stream signs out the same way ("ended").
- **`online_name`** (SETTINGS.md) stays the test override: `POST /v1/auth/dev`, signed in at the first call. It has
  no refresh token, no sign-out, and Profile says "Test name".
- **A bug found:** `send()` signalled the condition variable that both threads wait on, and the events thread
  (waiting signed out, no access token) took the wakeup, so the worker never ran the polls. It broadcasts now.

### 16.3 The stored refresh token (pc/hub/hubstore.cpp)

**Since round AV3 a release keeps none (16.9):** the launcher holds this credential and does every renewal; what
follows is the development builds' store (and the launcher's format).

- **What:** the text `ssx3-session 1`, `service ADDRESS`, `refresh TOKEN`.
- **Windows, since round LT (2026-12-20; port/ANTIVIRUS.md 4, option B, the user's decision):** Windows Credential
  Manager, a generic credential (CredWriteW / CredReadW / CredDeleteW, advapi32), `CRED_PERSIST_LOCAL_MACHINE` (this
  PC only, not roamed), user name `SSX3+`, target `SSX3+ online sign-in <16 hex>`: the hex is FNV-1a 64 of the save
  folder's path (UTF-8, ASCII lower-cased, `/` as `\`, no trailing separator), so each save folder (`%APPDATA%\SSX3`,
  `SSX3_SAVE_DIR`, a test's scratch APPDATA) keeps its own sign-in as the file did, and a test never meets the
  player's. Neither name carries a secret. Windows encrypts the blob for the current user (DPAPI underneath); the
  player sees it, and can delete it, in Control Panel > Credential Manager > Windows Credentials. Sign-out deletes
  it.
  - **The move:** none. The earlier versions' file (`<save folder>\pc\online_session.bin`, DPAPI `CryptProtectData`
    with a fixed entropy string) is deleted unread at the first load, with a log line; the player signs in once
    more (reading it would keep crypt32's CryptUnprotectData in the game; its refresh token expires on the hub).
  - The game imports no crypt32 any more [M LT: the release-style exe's imports: crypt32 gone (CryptProtectData,
    CryptUnprotectData), advapi32 CredDeleteW / CredFree / CredReadW / CredWriteW new, 26 DLLs as before]. WinHTTP
    still loads crypt32.dll itself for an https request's certificate check (winhttp.dll delay-loads it), as every
    Windows HTTPS client does.
  - The check: `tools/pc/hubstore_check/hubstore_check.sh windows|linux` (nothing stored, the old file removed
    unread, stored and read back, another service refused, another save folder apart, kept across processes,
    forgotten, the token never logged; on Windows it touches only its own scratch folder's target and deletes it).
  - To round LT (history): DPAPI `CryptProtectData` in `online_session.bin`, the current user's scope,
    `CRYPTPROTECT_UI_FORBIDDEN`, a fixed entropy string; crypt32 linked since round DF.
- **Linux (and the server builds):** `<save folder>/pc/online_session.bin`, a 0600 file, written as a 0600 temporary
  (`O_EXCL | O_NOFOLLOW`), then fsync and rename. A file that other users can read is not used (it is forgotten).
- **Other rules:**
  - A token stored for another service address reads as none: it is never sent elsewhere.
  - Never in settings.ini or a log: the log says only that a sign-in is stored, renewed or forgotten.
  - The copies in memory are wiped after each use.
- **The browser** (`PcHubOpenSignInPage`, `PcHubStoreOpenUrl`): ShellExecuteW on a thread of its own, with COM
  initialised there. Only `http://` and `https://`; never in a hidden run (`SSX3_HIDDEN`); not on Linux.

### 16.4 The screens (pc/hub/hubsignin.cpp; the hub's Profile)

- **The sign-in screen** (UX1.md 2.2: one panel, three steps; the step follows `PcHubAuth`):
  1. **Account:** Sign in with Discord, Sign in with email, Play offline (the main menu). An ended sign-in shows a
     toast and its words; "Signing in..." while a stored sign-in renews.
  2. **Confirm:** the code in eight cells and the page's address for another device. Then "Waiting for you to
     confirm. The code expires in m:ss", or "Can't reach SSX 3 Online. Still trying". Open the page again; Cancel or
     Back goes to step 1. The browser opens the page once per code.
  3. **Rider name:**
     - typed on a 4 x 10 key grid (letters with a case key, `-`, `_`, digits, Del) or on the PC keyboard
       (plat/textinput); since round UX2 on the game's on-screen keyboard instead (section 28.2);
     - the rules line, and the availability asked 0.5 s after the typing stops (Checking... / Available / the
       service's refusal, in red);
     - "Try:" with three suggestions: the service's for a taken name, else the #1 rider's name with a number;
     - Continue. Square deletes, Circle switches the case. Back asks first: "Leave without a rider name?" (you stay
       signed in).
- **Signed in with a name:** the hub opens with a toast ("Welcome to SSX 3 Online, NAME", or "Signed in as NAME").
- **The hub and the lobby screens** go to the sign-in screen whenever `PcHubNeedsSignIn()` (not during a race). An
  ended sign-in's toast is red: "You were signed out by SSX 3 Online. Sign in again.", or "Your sign-in expired.
  Sign in again."
- **Profile:**
  - Account shows Discord / Email / Test name.
  - **Sign out** is live for a device-flow account: a dialog "Sign out?" (Stay first; while searching it says the
    search is cancelled), then the sign-in screen with an info toast.
  - Changing the name stays for later (the stub enforces the month).
- **SSX3_HUB_TEST's new steps:**
  - `signin` / `signin:email`;
  - `name:NAME`: a refusal is logged and the next step goes on;
  - `signout`;
  - `signedin`: waits.

  Every other step now waits until the client is signed in.

### 16.5 The gates (Windows, hidden runs on loopback; scratch save folders)

- **The stub's self-test:** OK (the whole flow; 21 tokens issued, none in its log).
- **g1, the life cycle** (4 clients over time, `--access-ttl 25`):
  - a fresh profile: Online -> the sign-in screen -> the code -> approved -> `Zoe` refused (reserved) -> `h5ann` ->
    the hub;
  - a second account: `H5ANN` refused (taken, any case) -> `h5bob`;
  - the access token expired and renewed with no visible step;
  - the stored file: 350 bytes of DPAPI blob, no plaintext;
  - the game closed and started again on the same save folder: the hub opened at once (a silent sign-in, renewed);
  - h5bob's sign-out: the sign-in screen;
  - the stub's `revoke h5ann`: the restarted game at the sign-in screen with "You were signed out by SSX 3
    Online. Sign in again.", and the stored file removed;
  - a third account's `expire`: the sign-in screen.

  No token in any client log, the stub's log, or the stub's state file (only hashes).
- **g2:** two fresh profiles sign in, name themselves, Quick Match, a real race and back (`--access-ttl 30`, so they
  renew during the race). Both rode the race out (Snow Jam, 2 humans + 4 AI): 547 hashes checked each, 0 bad; 7
  renewals each, during the race and after it; both back on the hub.
- **f1, frames** (d3d11, the pad and the PC keyboard, no test steps):
  - Online -> the sign-in screen;
  - Sign in with Discord -> the code (the stub approves it after 10 s);
  - `Zoe` typed on the keyboard: refused (reserved), with three suggestions;
  - `h5frm` typed, Enter -> the hub with the welcome toast; Profile (Account: Discord; Sign out);
  - the stub's `revoke` -> the sign-in screen with the red toast and the reason.

  The frames are in review/h5/. A long refusal first overlapped the suggestions; it now takes a row of its own.
- **Classic:** -O0 (Linux) and -O2 (win32) identical, 3,000 race ticks.
- **elf_check** (the fork patch on a scratch copy): the plain build's checksum OK, the hybrid build byte-identical.
- **The static checks:**
  - trap 0;
  - odr: 0 outside the baseline;
  - cc 0;
  - override 0 findings;
  - pun 91 283 55 0 1, the same as the base;
  - the determinism audit OK on both targets;
  - layout OK.
- **The patches' secret scan:** no tokens, keys, e-mail addresses or user paths.

### 16.6 Open items

- **The H1 pages** (`online_ui=h1`) are not routed to the sign-in screen. They work with `online_name` (the dev
  sign-in) only. *Round H6: routed (§18.3).*
- **The Fake back end** is always signed in ("Test name").
- **Name changes from Profile:** not yet. The stub has the 30-day cooldown ready.
- **The real providers** (Discord OAuth, email links) and the real service's keys and token signing: N4's backend.
  The game's side stays the same: a code, a page, polling.
- **Linux** stores the token in a 0600 file. A desktop keyring (libsecret) could come later.
- **The partner script** keeps `SSX3_ONLINE_NAME`, the dev sign-in.

### 16.7 Round H5B: the hub opened on the bare backdrop (the user's `fps = uncapped`; 2026-12-06)

- **The report** (play\ssx3_hub.bat, build 2d587247): the Online row did nothing when selected. The play-test video:
  the main menu goes, then only the front end's backdrop (the ice mountain, the snowflakes) and the perf overlay
  stay up; no sign-in screen. The log: the hub opened, the sign-in screen opened (step 1), and every pc/ui cost line
  said "over 0 presents".
- **Reproduced** with a scratch copy of the user's settings.ini (hidden, D3D11): the same backdrop. With
  `SSX3_FPS=native` added, the screen draws. So the one setting is `fps = uncapped`; the window size, MSAA, the render
  thread, the texture pack, `ui_images` and the overlay play no part.
- **The cause** (host/gfx/uipass.cpp, since UX2): GfxUiFrame took the submitted list only from a picture with
  mSubFrame 0, the tick's own. With fps above the game's 59.94 Hz the frame pacer draws every picture itself
  (cGfxPaceBackend::draw numbers them 1, 2, ...), so no picture was 0 and pc/ui was never drawn. The sign-in screen
  still ran (in the reproduction the pad's Cross started a sign-in), but it could not be seen. Every hidden gate before
  this one ran the default settings (`fps = native`). The game's own screens are not pc/ui, so they were never
  affected.
- **The fix:** the tick's first picture takes the list, whatever its number (by mFrame alone). The hand-over is under
  a mutex: GfxUiSubmit runs on main, and GfxUiFrame runs on the thread that draws (the render thread with
  `render_thread = 1`).
- **The launcher** (tools/port/play.sh, ssx3_hub.bat): at the second start, stub.log was not rotated.
  - Why: the first start's window was still at its Y/N question, so its stub still ran and held stub.log. The move
    failed, and so did the new stub's `> stub.log`, so the new stub never started. The second game used the first
    stub. That stub (started 07:17:39) was still running at 08:30.
  - Now a start that finds stub.log held asks the earlier service and partner to stop (through their ctl files),
    waits 5 s, then rotates. If the log is still held, it says so and stops.
  - hub_stub.py: on Windows, http.server's SO_REUSEADDR let a second stub bind 47800 beside a running one (tested
    here: both bound, and the calls then go to either). There the port is now taken exclusively (SO_EXCLUSIVEADDRUSE).
    A second start says "cannot serve on 127.0.0.1:47800 (another hub_stub still running?)" and exits 2. The stub
    also binds before it clears its runs folder, so a running stub's races stay.
- **The test:** tools/online/hub_check.sh runs the player's path through the hub once per settings profile.
  - The path: Online by the pad, the sign-in screen's button, the name typed on the PC keyboard, Quick Match with a
    hidden partner, a race, the results, Race Again, and the second race under way. The run stops there: the scripted
    ride does not finish every track (in one run, Metro-City's).
  - The profiles: `default`; `pc`, a tester's PC (the user's values: 1920 x 1080 grown to 2560 x 1369 at start,
    `fps = uncapped`, MSAA 4, the render thread, the overlay, the texture pack, `ui_images = extend`, PS5 prompts);
    or a settings.ini file. Without `--profile` it runs default, then pc.
  - A run fails when a milestone is missed, a process crashes or exits non-zero, or a pc/ui screen built for 10
    frames or more was presented 0 times. That last check catches this bug without anyone looking at the frames.
- **Gates** (Windows -O2, fork 6abf5d7b + the patch):
  - hub_check.sh with a scratch copy of the user's settings.ini: PASS.
    - The path: Online by the pad, the sign-in screen's button, `hcyou` typed, the hub, Quick Match with the
      partner, race 1 (Snow Jam; 495 hashes, 0 bad), the results' vote, Race Again, race 2 (Metro-City; 542 hashes,
      0 bad), and back. Both clients exited 0.
    - pc/ui was drawn on every screen: 18,710 presents over 9 screens.
    - Frames in review/h5b/: the sign-in screen before the fix (the bare backdrop) and after it, the rider name,
      the hub, Match found, race 1, and Race Again's Match found.
  - hub_check.sh on the build without the fix, the profile `pc`, `--no-race`: FAIL, as it should be ("pc/ui built
    but never drawn": 1,423 frames of the sign-in screen, 0 presents).
  - hub_check.sh with the default profiles: PASS.
    - default: race 1 511 hashes, 0 bad; race 2 under way.
    - pc (with the window grown to 2560 x 1369): race 1 526 hashes, 0 bad; race 2 under way.
    - pc/ui drawn: 4,323 presents over 8 screens (default, one picture a tick) and 17,315 (pc, uncapped).
  - An earlier version ran on to race 2's end. Its pc run passed, with 2 races (456 and 514 hashes, 0 bad). Its
    default run's own rider never finished Metro-City: the partner finished at race tick 16,045, and 7,500 ticks
    later "you" still had not. That run also left an empty crash report (no minidump) as both clients exited 0 on
    the ctl's exit mid-race. It did not come back in the final runs, which also exit mid-race. Open (16.8).
  - The reproduction on build 2d587247 with the user's settings: 0 presents. On the fix: 5,939 presents over the
    sign-in screen's 1,723 frames.
  - Classic: -O0 (Linux) and -O2 identical, 3,000 race ticks.
  - elf_check: the plain build's checksum OK, the hybrid build byte-identical.
  - The launcher, a scratch copy of ssx3_hub.bat (its logs and port moved): a second start with the first start's
    stub still up said so, stopped that stub, rotated its log (stub.prev.log ends "stopped") and started its own. A
    second hub_stub.py on a held port: "cannot serve", exit 2, the first one's runs untouched.
  - The static checks:
    - trap 0, odr 0, cc 0, override 0;
    - pun 91 283 55 0 1, the same as the base;
    - the determinism audit OK on both targets;
    - layout OK.

### 16.8 Open after H5B

- **An empty crash report at exit** (seen once, above): a client's unhandled-exception filter opened its report
  but wrote nothing, and both clients exited 0. This happened on the ctl's exit during a network race. Look at
  thread teardown at exit if it comes back. hub_check.sh names each crash report by its client and prints it as a
  note when no minidump came with it.
- **The scripted ride** (`SSX3_NET_PAD`'s forward-and-jump) does not finish every track: Snow Jam always, Metro-City
  not always.

### 16.9 Round AV3: a Windows release signs in through the launcher (2026-12-21)

The user's decision (port/ANTIVIRUS.md 8; the launcher's side: launcher/DESIGN.md 7.3). **No hub change.**

- **pc/hub/hubstore.h `PC_HUB_OWN_SIGNIN`:** 0 in a Windows release (`SSX3_RELEASE_BUILD` and `_WIN32`), 1 otherwise (a
  release's Linux build too: tools/online/vps/release_race.sh signs its clients in through the fake Discord). At 0,
  hubstore.cpp's store (wincred, the old file's removal, the Linux file) compiles to stubs (nothing loaded, saved or
  forgotten), and hubhttp.cpp has no device flow (SignIn's code, Poll), no refresh or logout call of its own;
  hubsignin.cpp has no Discord / email step. The browser opener (`PcHubStoreOpenUrl`, for /get) stays.
- **pc/launcher.cpp's channel:** `SSX3_LAUNCHER_PIPE=READ,WRITE` (Windows handles, Linux descriptors), checked to be
  pipes, then the variable is cleared. `PcLauncherSignIn` (at the backend's start: `hello 1`, 5 s) and
  `PcLauncherAsk` (a line, its `reply STATUS BODY`, the buffer wiped; -1 only when the channel is gone), one request at
  a time under a mutex; 64 KB lines at most.
- **hubhttp.cpp:** with a channel whose service equals the backend's (`viaLauncher`), the start state is Checking
  when the launcher is signed in; `renew()` asks `renew boot` / `renew` (30 s) and takes the answer as the hub's (the
  access token, `me`; no refresh token in it, none stored); a refusal signs out with the hub's message; the channel
  gone signs out with `kPcHubWhyNoLauncher` ("The SSX3+ launcher closed. Start SSX 3 from it to play online.").
  Sign out asks `logout`; `auth.revoked` sends `forget`. Sign in (Try again) asks the launcher again. A Windows
  release with no channel starts signed out with `kPcHubWhyNoLauncher` and never calls the hub's auth endpoints.
- **hubsignin.cpp `launcherAccount()`:** "SSX 3 Online", one line ("Start SSX 3 from the SSX3+ launcher to play
  online.", or "Sign in on the SSX3+ launcher to play online." when a launcher started it, or the reason a sign-in
  ended), "Signing in..." while it asks, Try again (with a launcher) and Play offline. The name step is unchanged.
- **Development builds** are unchanged without a channel (the device flow, the store, `online_name`'s dev sign-in);
  with one (not with `online_name`) they use it like a release.
- **The check:** `tools/online/launcher_check.py --exe EXE --out DIR` (Linux): a Python launcher signs in with the
  stub's device flow (`--auto-approve`), holds the token in memory, starts the game with the channel; the game's
  steps: the name, signed in, a lobby, a call after the access token expired (`--access-ttl 12`: the 401 renews
  through the launcher), Sign out; then a game without the channel signs in by itself. Checked: hello first, `renew
  boot` next, each renewal rotated, the hub's logout, no refresh token in the game's log, no stored sign-in in its
  save folder. Passed 12/12 [M AV3]. On Windows: the launcher's own sign-in and Play (port/ANTIVIRUS.md 8).

## 17. H4: the rider scene (rounds H4 and H4B, 2026-12-06)

The hub's Play page, the lobby and Match found show their riders in 3D on the front end's backdrop (§4.4's E0), as
character select draws its two: the front end's own rider manager, the idle animation, the hidden board. Round H4
built it; its reload crash (H4's 17.6) had two causes, both found and fixed by round H4B (§17.5).

### 17.1 Six front-end riders (host only)
- `cFERiderManager::mHumans` is `[kMaxHumans]`: 6 on the host, 2 on the PS2 (`HOST_OWN_LAYOUT`; its loops use the
  constant). `cFE` grows by 4 riders (13,184 bytes); the members after it move on the host only. Raw offsets into
  `cFE` were checked (offset_check: the same counts as the base); all_in_one_main's three getters read the members
  by name on the host.
- **Which rider is whose:** FE rider 0 is you, on profile 0 (your career record: the gear you set in character
  select). The others take riders 2-5, then 1; rider 1 goes back to player 2 (purged, profile 1) when the scene
  closes, so character select and Multi Play find it as before.
- **Textures load:** the scene's riders are the manager's own, so they take its path (`cFERider::update` ->
  `isDoneLoadingTextures`); §4.2's "never finish" was the prototype's riders outside the manager.
- **Crash 1** (`cBoltOnFXInterface::rebuild` read the UI state's `mUserNum` as the rider's profile; -1 on a new page)
  is fixed at its cause on the host: the rider's own profile when `mUserNum` is -1 or the rider is not player 1 / 2.
- **Crash 2** (a rider shown before its first update): the scene shows a rider only once `mDoneUpdatingModelParts`,
  `mCompiledModel` and the deferred init are done.
- **Look changes** take the equip screen's path: the riders load every item of their character, as character
  select's do (`setCharID(c, 1)`), and a look change of the same character changes the record's shown items and
  reloads the textures only (`loadTextures`, as `cFEStateCharEquip::updateCharacterModel`); another character purges
  that rider and inits it again. Either way only that rider reloads.
- **At most two riders load at once** (`kMaxLoading`, as Multi Play's character select): a rider whose character or
  look changed while two others load waits for a later frame (§17.5, the second cause). You arm first.

### 17.2 Looks
- **The wire:** each rank of a Riders list carries its look: the bolt ids its career record shows (flag 0x10), at
  most `kPcHubLookItems` (64). `PUT /v1/me/riders` sends `"looks"` beside `"riders"`; the stub keeps them per account
  (state file too), sends them in `me`, in lobby members and line-ups, and has `PUT /v1/me/look` and the lobby's
  `look` verb ({rider, cosmetics}) for one rider's look. A change is broadcast to the lobby (`lobby.updated`).
- **Your look** is read from your career record when the list is sent (`PcHubLooksFill`), so the gear you set in
  character select goes with you.
- **A member's look** (riders 2-5, 1) lives in a record of its own: profile `8 + FE rider`, answered by the PC hook
  `look_profile` in `cBEBoltInterface::getCharProfile` (no growth of `cBELibrary_profileLib`). It is built from your
  profile 0's record of that character (`buildBoltList`: the starting bolts), then each id of the look shown by the
  equip screen's rule (`setBoltVisible`, `showDefaultBolts`, `reapplyBoltRules` on that record): an id the rule
  refuses, or another character's, is skipped, so a look from the wire can never leave a model group empty or show
  two items in one slot. Online cosmetics are all unlocked (§11), so ownership is not checked.
- **Every texture file must exist** (round H4B): an item is kept only if, with the look's other items, every texture
  file the rider will load is on the disc (`MissingTextureBolt`: the name `buildBoltModelFileName` makes for each
  shown item and each loadAll item (model group 6), checked with `BXFILE_sizez`; a name left with a `$` fails too).
  The equip screen only offers such outfits; the wire and the test's random outfits need not. Refused items are
  logged ("N of the look's bolts refused ... the first: bolt B"). Your own rider used profile 0 as is, unless your
  career record itself named a missing file (seen with saves written by H4's unchecked test outfits). **Round N9:**
  your rider is always built on look profile 8 like a member's, from your career's ids (`PcHubLookOf`, what the
  service is sent), so the lobby and the race build it by one rule (§20).
- **Round N9: a look fits a rider, as loaded** (SESSION.md §24): an item is kept only if the outfit, as a race's load
  leaves it, stays within the equip screen's points limit (`cFEStateCharEquip_polyLimit`, 3,392), 52 worn parts
  (`cRider::parsePartsFromBuf`'s list) and 40 model and texture files (`tRiderLoadList`); the record is left as the
  load leaves it (the equip screen's flag 4 = shown, then the load's refresh: each pair's second bolt, bolt 4), so the
  lobby shows exactly the parts the race wears.
- **Only that rider reloads:** the scene keeps a hash of each rider's character and look; a change re-arms that FE
  rider only.

### 17.3 The scene on the screens
| Screen | Riders | Where |
|---|---|---|
| Hub, Play tab | you (the party's riders when H7 brings parties) | right of the rows, under the status card |
| Lobby | the members, you in front | the arc under the race card (both tag rows below it), left of the roster |
| Match found | the matched humans | either side of the line-up card |
Round H4C (§19) gave the lobby and the Play tab the hero shot (your rider large in the middle, a camera that follows
the roster's focus); Match found keeps this staging, as the user asked.
The arc: column 0 front middle, then right / left alternating behind, each rank 8% smaller and raised 22 px;
neighbours closer than a tag's width get their tags on alternating rows. The tag: the slot's colour bar, an empty
hexagon for the level (§11), the name, then the character and the ready state. Leaving a screen hides the scene
(onLoseFocus); a screen on its way out neither draws nor hides it, so the next one takes over without a flicker.

### 17.4 Memory and load times (§4.2's table, measured)
Windows -O2, hidden, d3d11 (the host of run g6; fork 6abf5d7b + H4). "Default gear" is the first build (each rider
loads only its shown items); "loadAll" is the delivered one (every item of the character, as character select).

| | Default gear (setCharID c, 0) | loadAll (setCharID c, 1) |
|---|---|---|
| 1 rider (you, Zoe), first load | 14 frames, 234 ms; cache 300,904 bytes; 6 textures | 51 frames, 851 ms; 1,396,416 bytes; 19 textures |
| Your look changed (outfit:11) | re-armed: 13 frames, 200 ms; 526,104 bytes | 3 frames, 50 ms (textures only); 1,508,496 bytes |
| + Moby (look profile 10) | 20 frames, 333 ms; 900,840 bytes | 54 frames, 901 ms; 3,004,452 bytes |
| + Psymon (11) | 18 frames, 300 ms; 1,286,232 bytes | 55 frames, 917 ms; 4,359,364 bytes |
| + Griff (12) | 16 frames, 267 ms; 1,587,544 bytes | 53 frames, 885 ms; 5,553,732 bytes |
| + Viggo (13), + Elise (9) (H4B, fork b711a8c9 + H4B) | not measured | 53 / 40 frames, 884 / 668 ms; 6,878,192 / 8,093,192 bytes |
| 5 riders armed together (a partner joining the full lobby; H4B, 2 at a time) | not measured | the last shown after 93-95 frames, about 1.6 s; 8,026,424 bytes |
| A look changed with 6 shown (outfit:12, Griff; then yours) | | 4 frames, 66 ms; 3 frames, 33 ms; 8,337,464 bytes |

The budget (9,999,999 bytes) holds six riders either way (8.1-8.3 MB measured), so `kMaxMemUsed` stays as it is.
The bolt-file index (400 nodes) holds about 9 nodes per shown rider (345 free with six shown; H4 measured 9 nodes for
4 riders), but a rider *loading* every item holds about 125 until its files are in: five loading at once asked for
610 (§17.5). With two at a time the low point was 231 free (a partner joining the full lobby). Each character's
bank (256 slots) held 16-31 files per rider.
The texture references per rider: 6-12 (default gear), 19-25 (loadAll), of 256.

### 17.5 The reload crash: two causes (round H4B)
H4's crash (`cFERider::addTextureFile` -> `SetNewTextureData` / `AddTexture` on a package that is not a shape
package, "texture N charshp: format 0 not decoded") reproduced with two clients and a random test outfit. A second
crash showed once six riders could load: `cFERider::initBoneMap` -> `cAnimModel::getBoneSkelIndex` in
`compileModel`, on the partners that join a full lobby. Both are limits of retail's front end that its own screens
never reach, so the fixes keep the scene inside them; src is unchanged.
1. **A look that names a missing texture file.** A rider's texture names come from
   `cBEBoltInterface::buildBoltModelFileName`: the `$` wildcards of an item's name are filled from the shown items of
   the same model group. The equip screen offers only outfits whose every name exists. A random outfit (H4's test
   step `outfit:SEED`) or a look from the wire can show a combination whose name has no file on the disc (e.g.
   `moby_Hats_A01_ssh.ssh`) or keeps a `$`. `cFEBoltFileManager::requestFile` then loads a file of 0 bytes
   (`BXFILE_sizez` 0) and marks its slot done, and `addTextureFile` reads what lies after that empty block as a shape
   package. It looked like a reload crash because H4's first loads used the default gear and the random outfit came
   with the look change. **Fix:** a look keeps an item only if every texture name exists (§17.2,
   `MissingTextureBolt`); the test step `outfit:SEED` follows the same rule, and `rawoutfit:SEED` (new) does not, so a
   test can send a broken look to the others, whose checks must refuse it. Your career record falls back to look
   profile 8 when it names a missing file.
2. **The bolt file index runs out.** `cBoltFileIndexManager` has 400 nodes, one per profile and item id whose files
   are requested; most are freed when the loads finish (about 9 stay per shown rider). That holds Multi Play's two
   riders. A rider that loads every item of its character (loadAll, as character select's) asks for about 120 entries
   (model parts and textures). A partner that joins a full lobby arms five riders in one frame: 610 entries (467
   model, 143 texture; traced) against 400 nodes. Once the free list is empty, `findNode(..., create)` returns 0, the
   later entries are never recorded, a rider whose model files were lost compiles an empty model, and `initBoneMap`
   reads garbage. No file was evicted or freed during that burst (traced). **Fix:** the scene loads at most two
   riders at once (`kMaxLoading`, Multi Play's envelope); the others wait for later frames, you first. The low point
   is then 231 free nodes (the fifth partner of g6). The scene's log lines print the free nodes. Not taken: more
   nodes on the host (a host-only layout change of the index in src): the scene does not need them.

### 17.6 Gates (round H4B)
Windows -O2, hidden, d3d11, fork b711a8c9 + H4B (the code delivered; the patch is rebased on b54c3137) unless noted.
- **Six riders (g6: the host and five partners, `ssx3_hub.bat 6`'s set-up):** every client shows six riders, each
  in its own look (review/h4b/h4b_lobby_6riders.png). The host's and p3's look changes reload only that rider
  (3-4 frames; the others stay). p5 sends a broken look (`rawoutfit:28`) and the others refuse its items (logged).
  0 crashes; before the second fix p4 and p5 crashed in every run.
- **A lobby race and back (g2 lobby, 2 clients):** looks changed in the lobby on both (p1's `outfit:99` reaches the
  host, whose FE rider 2 changes its look in 3 frames), the race from the lobby, then the lobby again with both
  riders (h4b_lobby_after_race.png: the Last race card, the tags below it).
- **Quick Match (g2 quick):** Match found with the two riders on either side of the line-up (h4b_match_found.png),
  the race, then the lobby with both riders (the run's sheet: h4b_quick_sheet.png).
- **The tag rows:** the stage starts under the race card (146 px below it with two rows of tags, 78 with one), so
  the upper row is clear of the card in every frame (6 riders, 2 riders, the Last race card).
- **Character select / Multi Play:** Multi Play's character select (two players, player 2 picks Moby; lockstep, fixed
  clock): its 68 dumps (the frame and the window, frames 1400-4600 every 100) are byte-identical between fork b711a8c9
  and b711a8c9 + H4B.
- **The user's profile:** (H5B's copy of the user's settings.ini without its texture pack folder: fps uncapped,
  1920x1080, 4x MSAA, the render thread on, the performance overlay; fork b54c3137 + H4B): the lobby run as above
  passes, the looks changed on both and both riders shown again after the race, at 240 fps in the lobby
  (h4b_user_profile_lobby_after_race.png); g6 too: six riders on all six clients, 0 crashes
  (h4b_user_profile_lobby_6riders.png). One g6 attempt never started its stub (Windows interop dropped for a minute).
- **Classic:** identical at -O2 (fork b54c3137 + H4B, Linux) and at -O0 (the same, Linux -O0): 3,000 race ticks
  each.
- **elf_check** (the fork patch on a scratch copy of b54c3137): the plain build's checksum OK; the hybrid build
  byte-identical.
- **The static checks:** (fork b54c3137 + H4B, Windows and Linux -O2): trap 0; odr 0 outside the baseline;
  override 0 findings (26 overrides, 94 hooks); cc 0; pun 91 283 55 0 1, as the base; the determinism audit OK on both
  targets (0 findings); layout_check 0.

### 17.7 Open
- **Load order:** with two loading at a time, the last rider of a full lobby shows about 1.6 s after the lobby opens
  (a lone rider takes about 0.9 s). More index nodes on the host would let all five load at once; not needed now.
- **Look size:** a full outfit shows more than 24 bolts (the first limit); 64 are sent. Ids the receiver's equip rule
  or the texture-file check refuses are logged and skipped.
- **The party view** (H7's parties) was built but not seen in a run.

## 18. H6: Rejoin after a leave, the called-off race, the H1 pages' sign-in (round H6, 2026-12-06)

Three open items from §15.7, §16.6 and SESSION.md §20.5. All in pc/hub and the stub; no protocol change on the race
side.

### 18.1 Rejoin Race after a leave in the same process
- **The defect** (N5's HR2): the hub asked for `GET /v1/me` only while it was unknown. After a race left before its
  end in the same process (§20.1's desync leave, or the pause menu's Quit), `active_race` stayed as it was before the
  race (none), so Rejoin Race was not offered.
- **Every return from a race asks again:** hook hub_return (pc/hub/hubrace.cpp) sends `GET /v1/me` as the front end
  comes back. A race this client left is still on for the service (its bot rides the slot), so the answer names it and
  the Play tab shows **Rejoin race** at its top (round H3's tile). The log: `back from race N: the hub (no results
  yet); the account asked again (request R)`, then `ui: Rejoin Race shown (race N is still on)`.
- **A lobby race:** the front end comes back to the lobby screen, which had no Rejoin. Its button (Ready / Start /
  Starting...) now reads **Rejoin race** while the service names a race and the lobby is not open again; it sends the
  same request. A refusal is a toast with the service's words; a failed hand-off is a popup on the lobby (it stays).
- **No stale tile:** a race's `race.results` clears `active_race` when it names that race (the tile goes at the
  race's end), and a `me` answer that crossed the results on the way (the service answered before the race ended) is
  read as over. A Rejoin the service refuses (409 `not_allowed`: "That race is over.", 404) clears it too and asks
  for `me` again.
- **No stale search:** the Quick Match tile read "Searching 0:00, 0 of 6 found. Starting..." next to Rejoin race
  after every quick match race: the service sends no `queue.status` after `match.found`, so the queue stayed
  `found`. hub_return now sets a `found` queue back to idle (`PcHubSearchOver`).
- **Rejoin itself** is H3's: `POST /v1/races/{id}/rejoin` sends `race.ready` again with the same connect token, the
  server finds the slot by the token (N3A), its bot hands the rider back after the catch-up. After a goodbye
  (a leave) the server takes the same token back as after a crash.

### 18.2 A called-off race: its own popup
- **The service says how a race ended:** `race.results` gains `outcome`: `finished` (standings), `called_off` (the
  race server's load cap found no rider in the race: exit 5, no standings; SESSION.md §20.2) or `failed` (the server
  did not start, or ended with no standings). The stub sets it from its server's exit; a missing `outcome` reads as
  `finished` (older services).
- **The client:** `PcHubLastRace::outcome`. A `race.results` for the race this client is still handing off (race.ready
  noted, or connecting: a slow or held connect) ends the hand-off at once with the outcome's popup, instead of the late
  connect's "no reply from the race server" 10 s after the server is gone. A results with no race.ready yet (the
  server never started) ends Match found the same way. A race already loading or running is not touched.
- **The popups** (pc/hub `PcHubRaceFailureText`, one place for the titles and bodies):

| Kind | Title | Body |
|---|---|---|
| called off | Race called off | The race was called off: nobody joined in time. No result counts. |
| not run | Race did not start | The race server did not start. No result counts. Try again. (Round SJ: race.results' `reason` and "No result counts." when the service gives one: 43.4.) |
| over (a late rejoin) | Race over | That race ended before you got back in. |
| connect (H3, unchanged) | Could not reach the race server | AUTO rides for you meanwhile. ... (below) |

- The connect popup's body: "AUTO rides for you meanwhile. Choose Rejoin Race on the hub when your connection is
  back." (on the hub's own Rejoin: "Try Rejoin Race again ..."), then the reason in brackets.

- OK goes back as before: the lobby (now open again) or the hub. A called-off race's empty results are not shown as
  "the last race" (the lobby keeps its race card; a quick match goes to the hub, no vote).

### 18.3 The H1 pages sign in
- `online_ui = h1` keeps round H1's pages for developers' comparisons (UX1.md §4.4). They now go through the same
  pc/ui sign-in screen: the Online row (and any H1 page when the sign-in ends: signed out, expired, revoked) opens the
  sign-in screen while the player must sign in or pick a name, and the sign-in screen goes on to the hub `online_ui`
  picks. Why route rather than mark them dev-only: the sign-in screen is its own pc/ui state with no dependence on
  the hub's pages, so the change is three lines, and `online_name` (the dev sign-in) still works as before (its
  sign-in passes through the screen for a moment, as with the new pages). The main menu warms pc/ui's atlas for both.
  The setting's description says they are kept for comparisons.

### 18.4 Gates (round H6)
Windows -O2, hidden, fork 82f41495 + H6 (the patch applies to d6649f6d unchanged: T5F6a, T5F6b and N3L touch
neither pc/hub nor settings.c), against hub_stub.py, unless noted. Frames: review/h6/.
- **A leave in a quick match and Rejoin (rj1):** the ctl's desync (`SSX3_NET_DESYNC=3000`, `SSX3_NET_SNAPS=0`, as
  N5's gates) leaves race 1 at tick 3006 -> `back from race 1: the hub (no results yet); the account asked again`
  -> `Rejoin Race shown (race 1 is still on)` -> the test's `rejoin`. The server: `rejoins slot 0 (server tick 3589)`
  from a new address; caught up at tick 4276 (11.4 s), the bot hands the rider back at 4306 (it drove 1,304 ticks).
  The race finishes; the standings line is the same on both clients and the server; hashes 504 checked, 0 bad after
  the rejoin (the first session's 1 bad is the forced desync). The stub: finished, `6. rjyou AUTO`; then the quick
  match's results and vote. Both exit 0.
- **A lobby race (rj2, the final exe):** the same leave -> `back from race 1: the lobby; the account asked again` ->
  `lobby: Rejoin Race shown (race 1 is still on)` -> rejoin: `rejoins slot 0 (server tick 3561)`, caught up at 4169
  (10.1 s), the player from tick 4200 (the bot drove 1,198 ticks; rejoins 1, handovers 1). The standings are the
  same on the server and both clients (the rejoined client logs them as its process's race 2); hashes 0 bad. The
  stub: finished, `6. rjyou AUTO`; both clients back in the lobby; exit 0.
- **Frames:** the Play tab's Rejoin race tile with Quick Match idle (1_hub_rejoin_tile.png; before PcHubSearchOver
  the tile read "Searching 0:00 ... Starting..."), the lobby's Rejoin race button (2_lobby_rejoin_button.png).
- **Called off (nc2: a lobby of 2, the server's load cap 20 s, both clients hold their connect 45 s):** the stub's
  `race is over (called_off)`; both clients: `race 1 was called off (nobody joined in time) before this client
  joined` and the popup "Race called off" (3_called_off_popup.png on Match found); no late connect's popup; exit 0.
- **The race server never starts (nf1, a bad key file):** `race is over (failed)`; Match found: "Race did not
  start: The race server did not start. No result counts. Try again."
- **Every other popup against the stub's answers (sweep, final exe):** no service: "Can't reach SSX 3 Online"; 426:
  "Update needed"; 409 data: "Game data differs"; a full lobby: "Can't join: That lobby is full."; removed: "The
  host removed you from the lobby."; a race server at a wrong address: "Could not reach the race server: AUTO rides
  for you meanwhile. Choose Rejoin Race on the hub ..." (unchanged).
- **The H1 pages (h1a, `online_ui = h1`):** the Online row opens the sign-in screen (4_h1_sign_in_screen.png),
  signed in as a new name -> H1's Play page (5_h1_play_page_after_sign_in.png); the test's sign-out -> `not signed
  in: the sign-in screen`; the second sign-in asks for a rider name (the stub's new account), as it should.
- **hub_check.sh** (final exe): the pc profile passes every milestone (sign-in, the hub, Quick Match race 1, the
  results' Race Again vote, race 2 under way; pc/ui drawn: 17,272 presents over 8 screens). The default profile's
  first run never opened Online (its pad's up and cross after the title did not reach the Online row; no line from
  pc/hub at all; the machine was busy with two other rounds' builds); run again alone, it passes every milestone.
- **Classic:** identical over 3000 race ticks at -O0 and -O2 (Linux), and the two runs identical to each other.
  elf_check: the asm-only build's checksum OK, the hybrid byte-identical (no src change).
- **Static:** trap 0, odr 0, cc 0, override 0, pun_check 91 283 55 0 1 (unchanged), the determinism audit OK (linux,
  win32), layout_check OK. hub_stub.py --self-test OK.

### 18.5 Open
- The race server logs a leaving client's goodbye three times with "is back" between them (the goodbye resent until
  acknowledged, N5's); harmless, but the log reads oddly.
- The pause menu's Quit in a hub race was not run by script (the desync leave was); it takes the same hub_return.
- `race.ready` reaches a rejoining client twice (the event and the request's reply); the second is ignored, as in H3.
- A late Rejoin of a race that ended meanwhile: the service's 409 clears the tile ("Race over" from the hand-off
  when results arrive first); not run by script.
- The H1 pages stay a developers' comparison: no new features there.

## 19. H4C: the lobby's hero shot, the camera that follows the roster (round H4C, 2026-12-06)

The review of H4B's lobby (2026-12-06): it works, but the characters are too small in their own unobstructed space.
The proposal, after a recent shooter's lobby: your own character at the centre of the screen in full view, the other
players elsewhere on the screen (behind UI elements is fine); hovering a player in the list on the right moves the
camera (the riders do not move) to put that player in focus.

On Match found (a screenshot of it, the same day): Match found approved as it is. Match
found keeps H4's staging and camera exactly (§17.3), pixel for pixel (§19.5).

### 19.1 The staging: one formation in the world (pc/hub/hubscene.cpp, PcHubSceneHero)
- **Where:** the lobby (and the lobby's view after a quick match's race) and the hub's Play tab. Match found keeps
  `PcHubScene` (§17.3) unchanged.
- **The formation** (world units; the front end's world: z up, character select's camera at (0, 200, 0) looking
  along -y): you stand at the front in the middle; the others by rank, alternating left and right in the order the
  screen lists them (the roster's), rank r at r x 110 to the side and r x 90 behind you (`kSpreadX`, `kSpreadY`).
  Two riders a rank apart are 110 apart across the view, more than a rider's width with its arms (about 90), so no
  rider ever hides the one the camera frames, whichever it is; the ranks behind stand smaller, as in the reference.
  Everyone stands on one floor, turned 60% of the way toward your camera (`kTurn`). They never move: the FE riders'
  poses are the formation's, the same every frame; only the camera does.
- **The framing:** the screen gives a canvas rect (`PcHubSceneHeroFrame`): between the race card and the roster in
  the lobby (between the Play column and the Online now card on the Play tab), y 200 to 920. The camera frames the
  focused rider full body in it: centred across it, the head (178 units, `kTall`) at its top, the feet at its bottom.
  That fixes the camera's distance (about 382 units at 25 degrees: the front end's own lens, `cFE::mCamera.View`) and
  its eye height (about 94 above the floor, a little below the shoulders: the camera looks level, slightly up at the
  rider, as in the reference). Your camera is character select's own position, shifted across so you stand in the
  free space's middle (60 px right of the screen's centre at 16:9, as the roster is wider than the card).
- **Hor+:** the canvas is 1080 high at every aspect; the frame's height, and so the rider's size, is the same at
  4:3, 16:9 and 21:9; wider pictures show more of the formation at the sides (nothing stretches; memory
  native-ui-no-stretch). At 16:9 the others stand behind the card and the roster (their legs below them, their
  bodies through the panels' glass, as the reference's); at 21:9 the first rank stands clear on both sides; at 4:3
  the free space between the card and the roster is 64 px, so the panels cover your rider's sides (§19.6).

### 19.2 The camera: it follows the roster's focus
- **The focus:** the lobby's roster rows are pc/ui items (`m0` .. `m5`); the one in focus, by the pad, the keys or
  the mouse's hover (pc/ui's hover focuses), names the member the camera frames. The roster builds after the scene,
  so the scene takes the row the roster had in focus the frame before (`mFocusRow`; one frame, 16 ms, unseen). No
  row in focus (the Ready / Start button, Change track, a sheet or a dialog over the lobby), an open slot, an AI
  slot, or a member with no rider: the camera frames you. The row's member leaving: the row is gone or another member
  takes it, and the camera goes back to you or to that member. Nothing else of the menus changes: the focus moves as
  before and Confirm on a row does what it did (the host's Remove).
- **The move:** the camera is a level camera at the focused rider's framing position (that rider's spot, `dist`
  units in front of it, `shift` across); a new focus starts a move from where the camera is (a move half-way is
  taken over from there) to the new spot's, over 500 ms (`kEaseMs`), eased in and out (cubic). It trucks across and
  dollies in or out: the riders keep their places, so the move shows the formation's depth (the nearer riders pass
  faster than the farther). It never passes through a rider: the camera stays in front of the front rank.
- **A rider still loading:** its spot is in the formation from the start, so the camera goes there and frames the
  empty spot; the rider appears in place when loaded (no camera pop, no rider pop elsewhere).
- **When the scene starts** (the screen opens, or the hero shot follows Match found's staging), the camera starts
  on the focused rider with no move. When the scene ends it puts character select's camera back, as H4 left it.
- The log: "scene: on, the hero shot (N riders)", "scene: the camera moves to spot S (FE rider F), frame N".

### 19.3 The tags
- **Small, MW3-style:** a plate 46 px high: the slot's colour bar, the level hexagon (empty, §11), the name (21 px,
  bold) and the character and ready state under it (15 px; the lobby's "Psymon  -  Ready"). H4's tag was 62 px with
  a 28 px name. Names are at most 12 characters, so a tag stays under about 200 px; the line stays on the tag.
- **At the head, projected:** each tag's bottom is 14 px above its rider's head as the camera sees it (the head point
  projected through the same camera, every frame, so a tag follows its rider through a camera move). The ranks stand
  at different depths, so their heads, and their tags, are at different heights and spread across: no rows.
- **Behind the panels:** the scene draws before the panels, so a card or the roster in front of a tag covers it (its
  glass shows it faintly, as the reference's tags behind its panels); a tag is never drawn over a panel. The lobby
  draws its scene before the title plate and the code chip too: with Partner2 in focus, Partner1's tag stood on the
  "Lobby" plate at 16:9 (the user's profile's run, §19.5) until the scene moved ahead of them. The tags draw
  farthest first, so a nearer rider's tag is on top.
- **The focused rider's tag stays,** the same size, above its head: when you hover a member in the roster it names
  the rider the camera moved to, which is the point of the hover. Your own has the orange outline as before. A rider
  nearer than a quarter of the framing distance (the camera beside it after a move) gets no tag: its head is off the
  top of the screen anyway.

### 19.4 The screens
| Screen | Staging | Focus |
|---|---|---|
| Hub, Play tab | the hero shot, between the Play column and the Online now card | you (H7's party: later) |
| Lobby (also after a quick match's race) | the hero shot, between the race card and the roster | the row in focus |
| Match found | H4's (§17.3), character select's camera | none (unchanged) |
| Character select, Multi Play | the game's own (no scene) | unchanged |
- The test step `focus:ID` (SSX3_HUB_TEST, round H4C) moves pc/ui's focus to item ID as the pad or the mouse would:
  the gates walk the roster with it. `SSX3_HUB_SCENE_EASE_MS` (tests) lengthens the camera's move to see it mid-way
  in frame dumps.

### 19.5 Gates
Windows -O2, hidden, d3d11, loopback; fork 17839ad0 + H4C unless noted (the patch is rebased on H6's 777764ca: the
runs marked "H6" are on it; "final": the last code, with the lobby's scene drawn before its title plate, §19.3).
- **Six riders, the focus walk (`ssx3_hub.bat 6`'s set-up: the host and Partner1-5 on the stub):** the host's test
  steps move the focus to each roster row (`focus:m1` .. `focus:m5`, 8 s each), to the Ready button (back to you),
  to m2 and to m0 (you): 8 camera moves, each to the row's rider, 0 crashes on all six clients, every client shows
  six riders.
  - 16:9 with the move slowed to 4 s (`SSX3_HUB_SCENE_EASE_MS=4000`, frames every 90): each move mid-way and settled
    (review/h4c/h4c_lobby_focus_16x9_slow_v1.png); the move from Partner4 (right) to Partner5 (left) passed
    close in front of you and filled the screen with your rider mid-way: the camera now backs off on moves across
    (§19.2).
  - 21:9 (2520 x 1080), the real 500 ms move, frames every 240: each focus settled (h4c_lobby_focus_21x9.png).
  - H6 (final), the user's settings profile (their settings.ini without its texture pack line: 1920 x 1080, `aspect =
    auto`, `aspect_scaling = stretch`, the performance overlay), frames every 150: 8 moves, 0 crashes, six riders on
    every client; each focus settled (review/h4c/h4c_lobby_focus_user_profile.png). Its first run (H6, every 1500)
    caught Partner1's tag on the "Lobby" plate with Partner2 in focus: fixed (§19.3), gone in the second.
  - H6, 16:9 with the 4 s move again (frames every 90): the 8 moves mid-way and settled
    (h4c_lobby_focus_16x9_slow.png; before the plate fix, so one frame shows the tag on the plate).
- **Match found stays as it was, pixel for pixel:** a lockstep run (SSX3_LOCKSTEP, a fixed clock, the Fake back
  end: the hub's Play tab, Quick Match, the Fake's five riders, Match found with six riders) on fork 17839ad0 and on
  17839ad0 + H4C: the 48 Match found frames (frames 3150-4150 every 25, 4500-7000 every 500; the window and the frame
  dumps) are byte-identical; the 4 Play tab frames differ (the hero shot; h4c_play_tab_before_after.png). Two runs
  of the base are identical (the comparison means something). Again on 777764ca and 777764ca + H4C (H6, final): the
  94 Match found dumps (3150 on) byte-identical, the 8 Play tab dumps (1500-3000) differ.
- **A race from the lobby, and Quick Match (H6, 2 clients, 1920 x 1080):** the lobby (the hero shot, a focus move
  to Partner1 and back), Ready, the race, the results, back to the lobby (H6's last race card): the riders shown
  again and the focus moves to Partner1 and back to you after it. Quick Match: the Play tab's hero shot, Match found
  (H4's staging), the race, back to the Quick Match lobby with the hero shot (2 riders shown). 0 crashes, every
  client exit 0 (h4c_race_round_trip.png: the lobby before and after the race, the Play tab, Match found). After the
  race your rider wears the look the race load gave the profile (the test's `outfit:11` does not survive it): H4's
  behaviour, not this round's.
- **Character select / Multi Play (H6, and H6 final):** Multi Play's character select (2 players, the second picks Moby;
  lockstep, a fixed clock, frames 1400-4600 every 100): the 68 frames byte-identical on 777764ca and on 777764ca +
  H4C, both times.
- **Classic:** identical at -O2 and at -O0 (Linux, fork 17839ad0 + H4C), and at -O2 on H6 + H4C: 3,000 race ticks
  each (the classic game never opens the hub, so the final draw-order change is outside it).
- **elf_check** (the final fork patch on a scratch copy of bc891295): the plain build's checksum OK; the hybrid build
  byte-identical.
- **The static checks** (H6 final, Windows and Linux -O2): trap 0; odr 0; cc 0; override 0; pun 91 283 55 0 1, as
  the base; the determinism audit OK on both targets (0 findings); layout_check 0.

### 19.6 Open
- **4:3:** the free space between the race card and the roster is 64 px, so the panels cover both sides of the framed
  rider (its middle shows). Narrower panels at 4:3, or the rider framed smaller there, are the user's call.
- **16:9 hides the others:** at 16:9 the others stand behind the card and the roster (legs below, bodies through the
  glass); their tags too. A narrower formation (`kSpreadX` under about 100) would show the first rank beside you, but
  a rider a rank in front could then cover part of the one the camera frames; the user may prefer it.
- **A rider's height:** the framing takes 178 units for every rider; Zoe's afro or Moby's hat stand taller (their
  heads closer to the top, the tag 6 units above 178).
- **Members leaving:** the formation is by roster order, so when a member leaves the riders after it change spots
  (and, as in H4, FE riders: those reload). Spots kept by member would need the FE riders kept by member too.

## 20. N8: the lobby's looks in the race (round N8, 2026-12-06)

PLAYTEST.md (private notes) §28: the lobby showed each player's random cosmetics, the race did not. The lobby
showed each member's look (§17.2), but the race descriptor named only each human's rider, so the race loaded the
boot's profiles (SESSION.md §21: the game's own defaults on every machine) and every rider wore its starting gear. H4C
saw the same for your own rider (§19.5). Details and gates: SESSION.md §23.

- **The descriptor's `look` lines** (pc/net/race.cpp, `PcRaceFormat` / `PcRaceParse`): `look <slot> <id> <id> ...`,
  the bolt ids the lobby showed for that human (at most `kPcRaceLookItems`, 64; the same ids as the wire's `looks`).
  A slot without one (the AI fill, or a human whose service sent none) keeps the boot profile's gear. The stub writes
  one per human from the member's look of its assigned rider (`acc.looks[rank]`, tools/online/hub_stub.py); **the
  real service must do the same** (§5.2, "From a lobby or match to the race descriptor": the cosmetics field). Six
  looks take the descriptor past 1,024 bytes, so it may now be 4,095 (protocol 7: the ACCEPT carries it in parts).
- **On the race's machines** (the server and every client parse the one descriptor), **on by default since round N9**
  (`SSX3_NET_LOOKS=0` turns them off; N8's crash at the load and its fix: SESSION.md §24): right after the boot's
  profiles are copied in at the load (`ApplyLooks`), each look is built on the record its rider reads,
  `cBELibrary_profileLib[profile][character]` (a human's profile is its human id, 0 or 1), by the lobby's own rule
  (`PcHubLookBuild`, pc/hub/hubscene.cpp: the starting bolts, then each id the equip rule and the texture check
  accept). So a race rider wears exactly the lobby's outfit, items the lobby refused are refused again, and no
  machine depends on its save. Your career profiles come back after the race (`UnpinProfiles`). Round N9: the load's
  cut of the bolt database (`func_0014C7A0`) kept only players 0 and 1's characters' items; the PC hook
  `bolt_db_keep` keeps every human's shown items (SESSION.md §24.2), and each machine logs at the barrier the parts
  each rider wears (`worn: rider R (RIDER, profile P): N parts (W); shown H of M: whole`).
- **The real service** writes the same `look` lines as the stub (§5.2's cosmetics field: the ids of the member's look
  of the rider assigned, at most 64); a race without them rides the default gear.
- **The logs agree:** the lobby's scene logs each rider's `look` (the ids' hash) and now `shown` (the hash of the
  outfit it built, `PcHubLookShown`); the race logs `look: slot S (RIDER, profile P): N bolts (look L), R refused
  (first B); shown H of N` on every machine. hub_check.sh `--humans 6 --looks` checks that all of them agree (§20.1).
- **Not in the simulation:** gear has no attributes (the stats come from `LoadStats`, forced to the maximum online:
  §13); the outfit picks the parts and textures drawn. A lockstep race with and without the six looks gave identical
  state hashes for 3,600 ticks (64 field groups), and the rollback sync test passes with them; the records are in the
  rollback's game data and the same on every machine, so the tables' hash (SESSION.md §21) need not cover them.

### 20.1 Gates
The table is in SESSION.md §23.4. The hub's own: hub_check.sh `--humans 6 --looks` (round N8 on N7's lobby run): you
create the lobby with random gear (`outfit:11`), five hidden partners (random gear each, `outfit:7i`) join it by its
code and ready, you start it; `SSX3_NET_LOOKS=1` on every machine. The round ran it in an earlier form of its own (the
same lobby, the race stopped 45 s in) on fork 29889d72 + N8: the race's server crashed at the load (SESSION.md §23.5);
before that, its `look` lines for the five members equalled the lobby's (`look` and `shown`); yours did not (the
lobby shows your career record as is, 40 items; the race built 39 from the ids). Without the looks (the default)
every milestone passed: the race under way with six humans, every exit 0, the race tables equal on the 8 machines.

Round N9 (SESSION.md §24.3): with the looks on by default, `--humans 6 --looks` passes on three outfit seeds
(`--looks-seed`): every look agrees on the 7 machines and equals your lobby's (yours too), each is worn whole at the
barrier (the `worn` lines: no part dropped by the load's cut, at most 52), 0 bad hashes. Each race's descriptor is
kept in the results (`raceN_PORT.race.txt`) for an offline replay.

## 21. N10: a race server's crash (round N10, 2026-12-06)

The user's 6-human race from the hub lost its server mid-race (the server crashed: SESSION.md §25, the replay's key
frames overran their blocks); their client reconnected, gave up and closed the game. Two hub-side changes:

- **The service says the server crashed.** The stub's race ends with `outcome` `crashed` when its server exits by
  itself with no standings and an exit code other than 0 and the load cap's 5 (`failed` stays for a server that did
  not start, or that the stub stopped: `--race-minutes`). *(Since round DR2 only when nobody had come home: else the
  riders home keep their results, `outcome` `finished` with `cut`: MODES_ONLINE.md 31.4.)* Its log names the crash and
  where the report is:
  `race N: the server crashed (exit 0xC0000005): exception ...; crash report: <the race's folder>\ssx3_host.crash-*.txt,
  ...dmp` (Windows: the host's crash handler writes them into `SSX3_CRASH_DIR`, the race's folder; Linux: the
  server's log). The report and the minidump are game memory: they stay on the server's machine. `race.results` goes
  to every human of the race and every lobby member, as for any end.
- **The client says so.** `PcHubLastRace::outcome` reads `crashed` (`kPcHubRaceCrashed`). A client whose session lost
  the server (silent past its reconnects) leaves the race (during the load: at its barrier) and comes back to the hub
  instead of exiting (`PcHubRaceLost`, pc/net); the hub page's popup is "Lost the race server", or "Race server
  crashed" once the service's results say so (read as the front end returns). A client already back (it finished,
  watched from the hub, or left) and a lobby member not in the race get the "Race server crashed" popup when the
  results come. A client still handing off ends its hand-off with it, as for `called_off`. No result counts.
- **Test fault:** `SSX3_NET_SERVER_CRASH=load|end|T` on a race server (`--server-env`): it crashes at its barrier with a
  player loading, at the race's end (the players in their results) or at race tick T. hub_check.sh `--server-crash`.

### 21.1 Gates
Windows -O2, hidden; hub_check.sh `--humans 6` (SESSION.md §25.5): `--looks` PASS on both profiles (race 1 to its
end, as before); `--server-crash load`, `--server-crash 3000` and `--server-crash end` PASS: all six clients back in
the lobby with "Race server crashed", every exit 0, and the stub's line names the crash (exit 0xC0000005, the
exception and its address) and the report's files in the race's folder.

## 22. H7: the hub's screens consistent with the game's front end (round H7, 2026-12-07)

The user's review (2026-12-07): one consistent design for the hub's front end. Eight items,
each with the user's line, then the sweep. Checked in hidden Windows runs (-O2, D3D11, the Fake back end, frame dumps
cropped; `button_prompts = ps5` as the user's settings); the gates are in 22.10.

### 22.1 The lobby's riders (the regression after round N9)
the lobby's rider models had lost detail and their face and hand animations, held the MCOMM device, and one Psymon had two sets of hands
- **Cause.** Round N9 left each look record as a race's load leaves it (`AsLoaded`: the load's refresh shows each
  character pair's second bolt and bolt 4), so the lobby showed the race's parts: bolt 4 is the MComm in hand, and the
  pairs' second bolts are the race's hands and head (no finger or face bones). Psymon's FE hands and his race hands
  were both shown: two sets, one animated. The game's own front end never shows them: its load sequence runs
  `cBEBoltInterface_restoreVisibleFlags` (shown = flag 4, the items the equip screen chose).
- **Fix** (pc/hub/hubscene.cpp, `BuildLook`): the record is built as before (the race's rule, `PcHubLookBuild` with
  `AsLoaded`), its `shown` hash taken for the log (the race's line still equals it: N9's check), then
  `cBECharProfileDB::restoreVisibleFlags` gives the front end's view. The race is unchanged (its load re-derives the
  race parts from flag 4).
- Checked (on RF1's rider sampling, fork 2b3efdb3): your first pick through all 10 characters on the Play tab, each in
  character select's pose with no MComm (Kaori's peace signs, fingers and face animated; Psymon one set of hands);
  the lobby with 3 riders, Match found with 6.

### 22.2 The Online row's confirm sound
the confirm sound played about twice as loud as a normal confirm.
It was played twice: the hook `main_menu_select` played `kMenuSelect` itself, then the main menu's `cUIMenu` played
the row's select sound after the event, as for every row. The hook's own sound is gone. Checked with
`SSX3_AUDIO_LOG=1`: before, the select sample (SPU2 0x014d50 / 0x01b8e0, a stereo pair) keyed on twice at 20.96 s;
after, once, like every other row.

### 22.3 pc/ui's text
pc/ui's text looked jagged next to the game's; text must render one consistent way.
pc/ui's field was the glyph sheet thresholded at one half, drawn with a one-pixel edge: large text showed the sheet's
pixel stairs sharp. The game draws the same sheet bilinear, so its edge ramps over one source pixel. Now
(pc/ui/uiassets.cpp, host/gfx/uipass): within a source pixel of the edge the field is the coverage itself, and the
pass ramps a glyph's edge over at least one source texel (`kGfxUiGlyphSpread`; both the D3D11 shader and the software
`GfxUiShade`). Bold, outlines and shadows still come from the field. Side by side at 1080p and 1440p (the main menu's
"Conquer The Mountain" vs the hub's titles): the same soft edge.

### 22.4 The prompts
the bottom-right prompts used a different button set from the rest of the game. `PcUiGlyph` drew the atlas only for Xbox and Switch and the PS2 page for every other family, so PS4 / PS5
showed the PS2 pictures; the keyboard drew pc/ui's own key caps. Now it draws exactly what
`cPCGraphicsMan::promptStrip` draws: the family's atlas cell for Xbox, PS4, PS5 and Switch (its drawn part, as the
swap fits it), the bound key's cell of the keyboard atlas (`GfxPromptKeyCell`, the swap's rule; the blank key with the
key's name when the key has no cell), the game's page for `ps2` and classic. The Linux host (no atlas) keeps the PS2
page and the key caps. `PcUiGlyphWidth` measures for the prompt bar.

### 22.5 The code entry: the game's keyboard, with paste
the code entry uses the game's own keyboard, with paste from the clipboard if needed.
- Join lobby opens the game's `cKeyboardPopup` (`PcHubCodeKeyboard`, pc/hub/hubpage.cpp; H1's pages too): titled
  "Lobby code", its keys only the code's characters (`kPcHubCodeChars`: no 0, 1, I, L, O) and the dash, capitals only
  (L1 / R1 held back, Caps kept on), 6 characters or 7 with the dash, Accept from 6. A look-alike typed or pasted plays
  the error sound and the title reads "Codes have no 0, 1, I, L or O" for two seconds (`PcTextEntryRules`,
  pc/textentry.cpp). Accepted text that is not a code (a dash in the wrong place) gets the error sound and the toast "A
  lobby code has six letters and digits."; the text is kept for the next try and Join lobby keeps the focus. pc/ui's
  own key grid is gone; while the keyboard is up the hub's frame stays away (pc/ui draws over the picture) except a
  prompt bar with Paste.
- **Paste** (host/plat/textinput, any game keyboard while the PC keyboard types into it): Ctrl+V and Shift+Insert type
  the clipboard's first line (trimmed, cut to the room left) through the box's own filter; a pad's Square on the
  keyboard (free outside the PS2's online path, where it opened the keyboard's help) does the same, through the new
  hook `keyboard_input` (cKeyboardPopup::onInputBegin); the bar's Paste can be clicked. Small letters type capitals in
  a box of capitals. Tests: `SSX3_CLIPBOARD=TEXT` stands in for the clipboard (never the player's); the text script
  takes `ctrl+V` / `shift+Insert`.
- Checked: "hrb-t1e" typed -> "HRB-TE" and the reason in the title, Accept -> the toast; Ctrl+V of "hrb-t7e " ->
  "HRB-T7E" -> joined HRBT7E; the pad's Square with "HRBT7E" -> joined.
- No lobby links exist yet, so a pasted link is not parsed (a later round, with the service's share links).

### 22.6 Copy and Show / Hide for the lobby code
a Copy button and a Show / Hide button (a streamer-safe mode that persists across restarts). Two buttons right of the CODE chip, each with its shortcut's glyph: Copy (L1; the toast "Code copied";
works while hidden) and Show / Hide (R1). Hidden, the chip shows six dots and the dash at the code's width; the state
is `code_hidden` in pc/hub.txt, read at every start (checked: a second run on the saved folder opened the lobby
hidden). H1's pages hide it too. The client shows the code nowhere else (no share line, window title or toast).
At 4:3 the buttons reached the focused rider's name tag above its head: the lobby's tags now stay below the header
row (`PcHubSceneHero`'s `tagTop`, 140; the Play tab unchanged).

### 22.7 The pick-priority text
no pick-priority text in online lobbies. The
lobby roster's line is the rider's name alone (was "Ready - Zoe, pick 2" / "Not ready - Zoe for now"), Match found's
line-up the name (AI riders "AI" until the load names them; "picked at load" and an explanation of a missed first pick are
gone), the loading cards the name (no " - pick N"; an AI's once the race names it), the Ready button's help no longer
explains the order, and the loading tip about it is gone. The Riders tab keeps its rule (that is where the order is
set).

### 22.8 Loading in N
the loading widget on Match found looked broken: its shrinking circle collided with the number. The ring is gone: "Loading in 3" in one line of the bold font, right-aligned to the panel's corner, with a thin
orange bar under it that drains with the time left (the same at every aspect: it grows left from the corner).

### 22.9 The sweep (the same kind of mismatch on the other hub screens)
Fixed above: the prompts on every pc/ui screen (one glyph source), the text everywhere, the keyboard, the sounds of
join (the keyboard's Accept sound only; join no longer plays a second select). Listed for the user, not changed:
- **Sign-in's rider name** (hubsignin.cpp) still types on pc/ui's own key grid: the same mismatch as 22.5; the game's
  keyboard with the name's rules (`PcTextEntryRules`) is the next step. *Done in round UX2 (section 28.2).*
- The game keyboard shows its own "L1 Shift / R1 Caps" prompts, which do nothing on the code's keyboard. *Done in
  round UX2 (section 28.3).*
- The hidden code's dots: the menu font has no dot glyph, so they are pc/ui circles.
- At 4:3 the lobby's roster panel covers part of the focused rider and its tag (the panels cover what is behind them,
  as designed in H4C; the narrow layout may want its own arrangement). *Done in round UX2 (section 28.4).*

### 22.10 Gates
On the fork at b6aad437, then rebased onto 2b3efdb3 (RF1, T7A; no conflicts) and checked again where marked (*):
- elf_check (*): the plain build's checksum OK, the hybrid build byte-identical (the new src line is host-only).
- classic -O0 / -O2 (Linux): identical, 3000 race ticks; layout_check OK (-O0 9,840 KB, -O2 11,752 KB below the
  arena); trap_check 0 (both); odr 4 (the baseline's); override_check 0 findings (26 overrides, 105 hooks); pun_check
  91 283 55 0 1 (the baseline's); cc_check 0 fatal.
- hub_stub.py --self-test OK; net_selftest PASSED (Linux).
- hub_check (Windows): 2 humans, profiles default and pc: PASS; 6 humans with looks: PASS ("the six riders' looks agree
  on the 7 machines, each the lobby's, each worn whole (33-43 parts)": N9's worn lines unchanged by 22.1); 1 human
  (`--no-race`, profile pc): PASS.
- On 2b3efdb3 (*): the Windows -O2 build, the Linux -O2 build with classic, trap, odr, override, pun and layout again.
  The rebase brought host/gfx/d3d11backend.cpp (RF1) and tools/tracks (T7A) only: the Linux sources differ from the
  first pass by this round's tag line only.
- On 9998c51d (OF1; its include/pc_hook.h and pc/hooks.tsv rows merge with this round's cleanly): override_check
  (26 overrides, 113 hooks, 0 findings), elf_check and the Linux -O2 build. On a75a853d (N11, the same two files):
  override_check (121 hooks, 0 findings).

## 23. OM1a: a Showoff's results (round OM1a, 2026-12-07; the results' data path only)

MODES_ONLINE.md section 9 has the format. What reaches the hub:

- **The stub** (tools/online/hub_stub.py): `--showoff LOC` (5-13; a test switch until OL1's format picker): every
  race is a Showoff there (the track's `format` `showoff`, title "Event - Showoff", no AI); Quick Match pairs two with
  no AI fill and a lobby starts with exactly two ("Showoff is a 1v1: exactly 2 riders.", 409 `not_allowed`). The
  descriptor carries `mode` / `event` and `format showoff`.
- **`race.results` for a Showoff** gains `format` ("showoff"), `event` (slopestyle / bigair / superpipe) and `match`
  (`result` win / draw, `winner_slot`, `winner_id`; -1 for a draw), read from the server's
  `race N format showoff: ...` line. Each rider's row gains `score` (points; `time_ms` -1), `dnf`, `frozen` (the
  bot rode it in: the score frozen at the drop, MODES_ONLINE.md 9.1) and `bot_ticks`; `auto` is true when the bot
  rode the slot at all (since round VF: when the rider was away at the event's end, the bot at its finish; a rider
  who came back and finished is not AUTO, `bot_ticks` still counts the bot's share: fork issue #8, SESSION.md
  35). These are the fields an Elo-style rating reads (D5); no rating maths yet.
- **The client** (pc/hub/hub.h, hubhttp.cpp): `PcHubLastRace::format` (`kPcHubFormatShowoff`), `matchResult`
  (`kPcHubMatchWin` / `kPcHubMatchDraw`) and `winnerSlot`; `PcHubStanding::score` and `scoreFrozen`. The results'
  log line names the winner or the draw and a frozen score. H7's pages do not show them yet (OL1's).

## 24. A match's results: heats and the host's end (round OL1a, 2026-12-07)

The game side of the private lobby's rules (MODES_ONLINE §10); the lobby's sheet that writes them is round OL1b's.

- **The server's log** gains one line at a match's end (heats >= 2, or ended by the host), after the standings:
  `race N match: heats H, played P, scoring points|time|best|total, contact C, ended complete|by the host; R: place X,
  total T, finished F, heats p/s/d ...` (R the rider index as in the standings line; per heat its place, score or
  time in 1/60 s, DNF). Over heats the standings line already carries the match's places and totals (points, total
  time, best or total score).
- **hub_stub.py** reads it (`match_result`): each row gets `match_total` and `heats` (`time_ms` -1 unless scoring is
  time), the results a `match` object (heats, played, scoring, contact, ended_by_host). A match the host ended has no
  standings line: its rows come from the match line (the results so far).
- **The host's command:** SSX3_CTL `end` in the race server's control file (the hub writes it; hub_stub has no route
  for it yet: the lobby's button is OL1b's or later). The host's in-race End match needs no hub: the server checks
  the descriptor's `host S`.

## 25. OL1b: the private lobby's rules, the host's End match, Quick Match's defaults (round OL1b, 2026-12-07)

The user (2026-12-07; MODES_ONLINE.md 6.1-6.2): heats heats adjustable in private lobbies, Quick Match "1 heat for
slopestyle and 2-3 heats for superpipe and big air" (D2); Free Ride private only, a host-set timer and a switch for the finish zones, and a host command that ends the game and returns everyone to the lobby (D3); contact contact a private-lobby setting for races and trick events; in Quick Match, races contact on, Jam off, Showoff on (D7); the host picks the start point
(D9). Round OL1a builds the race's side (heats, contact, the end; protocol 10); this round is the lobby's side.

### 25.1 The rules (pc/hub/hub.h `PcHubRules`, pc/hub/hubrules.cpp)

The event is the course's (`PcHubTrackEvent`: SSX 3 locations 0-4 a race, 5-7 Slopestyle, 8-10 Big Air, 11-13 Super
Pipe, 14-21 Free Ride; a Track Packs track by its mode). Only the rules of that event exist for it (`PcHubRulesFit`):

| Event | Rules (the sheet's rows) | Defaults (Quick Match's and a new lobby's: `PcHubRulesDefault`) |
|---|---|---|
| Race | Heats 1-3; Scoring (points per place, total time: shown with 2-3 heats); Contact | 1 heat, points, contact on |
| Slopestyle, Big Air, Super Pipe | Format (Jam, Showoff); Heats 1-3; Scoring (best heat, total: with 2-3 heats); Contact | Slopestyle 1 heat; Big Air and Super Pipe 2 heats, best heat; Jam contact off, Showoff on |
| Free Ride | Location; Start point; Timer (5, 10, 15, 30 min, no limit); Finish zones on / off | the location's first point, 10 min, finish zones on |

- Rows that do not apply are hidden, not greyed (main's rule): Scoring (named Heats count before round UX2) with 1
  heat, the timer outside Free Ride.
- Free Ride offers round OF1's measured location only (14, Peak 1's backcountry; its start points 0-9 named "The
  top, 1-3", "Down the peak, 1-6", "By the lodge": OF1's 0-2 at the top, 3-8 down the peak, 9 near HUB_A). Other
  locations join the table (`kFreeRide`) once measured (OF2). "No limit" is the brief's "off / unlimited" (one
  choice: `session 0`).
- Switching the format to Showoff flips contact to Showoff's default (on), Jam's to off; the host can change it after.
- The host's last rules are kept in pc/hub.txt (`lobby_rules`, `quick_format`) and start the next lobby.

### 25.2 The sheets (pc/hub/hublobby.cpp, on pc/ui)

- **The race card** (everyone): "NEXT RACE" or "NEXT EVENT", the track, the event with its format and pack ("Big Air
  -  Jam  -  SSX 3"), the rules in two lines (`PcHubRulesText`: "2 heats  -  Best heat", "2-6 riders  -  contact off";
  Free Ride "Start: The top, 1", "Timer: 10 min  -  finish zones on"), the slots line ("AI riders fill open
  slots", "Riders only, no AI", "A 1v1: two riders"). Members read the rules here; only the host edits them. Two
  buttons along the card's foot: Change track and Rules (disabled for members, with the reason in the help line);
  while the match runs (lobby starting / racing) the host's second button is End match.
- **The track sheet** (the host's Change track or Circle): the SSX 3 tab has a row of event chips (Race, Slopestyle,
  Big Air, Super Pipe, Free Ride; the focused chip's tracks show) above the tiles (200 units for SSX 3: five in a row
  at 4:3); a tile applies the track at once (the event is the course's: no mode step); a new event takes its
  defaults, keeping Showoff only when the lobby has two riders or fewer. Track Packs tabs are unchanged (races).
  (Round TB replaced it with the track browser: section 37.)
- **The rules sheet** (the host's Rules): a layer from the right like the hub's Match options (the same option rows:
  the name left, the value between < and >; left / right, Cross or a click change it; Done, Back or Circle close it).
  The race card stays visible on the left and follows each change. Each change is sent at once
  (`PcHubLobbySetSettings`: every member's card updates by lobby.updated). The sounds: the game's horizontal
  navigation for a change, error for a refusal, select / cancel to open and close.
- **Showoff locks the lobby to two:** the Format row refuses Showoff while the lobby has three or more riders (the
  error sound and the toast "Showoff is a 1v1: the lobby has N riders."); the roster reads "N of 2" and its third row
  "Showoff is a 1v1"; Start needs exactly two ("Start  (Showoff needs 2 riders)"); the service refuses a third join.
- **End match** (the host, the lobby starting or racing: a host who left the race, or one back early): the dialog "End
  the match?" (Keep racing / End match) then `PcHubLobbyEnd`. A client back from an ended match gets the toast "The
  host ended the match." (no error popup: `kPcHubFailEnded`); Match found says it in an info-toned popup. The last
  race panel marks "Ended by the host", and shows trick scores ("1234 pts") and a Showoff's result line (HUB.md 23's
  data, now shown).
- **Quick Match** (hubplay.cpp's Match options): Mode cycles Race, Slopestyle, Big Air, Super Pipe (Free Ride is
  private only); a Format row (Jam, Showoff) shows for trick events; the Play tab's tile names the format ("Big Air
  -  Jam  -  2-6 riders", "Slopestyle  -  Showoff  -  1v1"). Quick Match plays the defaults above.
- Pad, keys and mouse: every row and chip is a pc/ui item (spatial focus, hover, click, wheel on a row flips it).
  Every aspect: the sheets anchor to the safe area (the rules sheet to its right edge, the track sheet centred), no
  stretch (memory native-ui-no-stretch).

### 25.3 The API (the stub; the real service keeps these names)

- **Lobby settings** (POST /v1/lobbies `{settings}`, PATCH /v1/lobbies/{id}/settings, lobby.updated's
  `lobby.settings`): `rules` = `{"format": "jam" | "showoff" | "", "heats": 1-3, "heat_score": "best" | "total",
  "race_score": "points" | "time", "contact": 0 | 1, "start": N, "session": S, "finish": 0 | 1}`. The service fits
  them to the track's event (`rules_fit`: a missing key the default's, heats clamped, the event's keys only) and sends
  them back fitted. PATCH by a member, or Showoff with three or more members: 409 `not_allowed` with the reason; a
  third join of a Showoff lobby: 409 `full` ("That lobby plays Showoff, a 1v1: it has its two riders.").
- **The end:** POST /v1/lobbies/{id}/end (the host; 409 `not_allowed` with no match under way). The stub writes the
  race server's end command (`--end-command`, default `end`, a line of the server's SSX3_CTL file: round OL1a's
  command), and the server ends the match on every machine (mid-heat at its newest closed tick + 32, between heats at
  once; HUB.md 24): every rider is back in the lobby. A server still up after `--end-grace` seconds (default 60: one
  before OL1a ignores the line) is told to exit. race.results then has `outcome` `"ended"` with the standings so far
  and, for every race, `event` and `rules`; "ended by the host" in a server's log (OL1a's match line, also the host's
  in-race End match) is the same end.
- **Quick Match:** POST /v1/queue `{mode, format, pool, region, riders}`: `mode` 0 race, 1 Slopestyle, 2 Big Air, 3
  Super Pipe (`PcHubEventKind`); `format` "jam" / "showoff" for trick events. The stub matches per mode and format: a
  race fills six (AI after the fill time), a Showoff pairs two, a Jam starts with 2-6 humans (no AI) after the fill
  time; the course is the event's first location; the rules the defaults.
- **The descriptor** (RACE.md 2; written by the stub for every member's race): `path 0` and `mode 4` / `event 12` for
  Free Ride, else `path 2` with the event's mode / event; `ai 0` for trick events and Free Ride; then `format jam |
  showoff`, `heats N`, `heat_score best | total` (trick events) or `race_score points | time` (races), `contact 0 | 1`;
  Free Ride `freeride 1`, `start N`, `session S`, `finish 0 | 1`.
- **Round OL1a's keys** (`heats`, `heat_score`, `race_score`, `contact`, and `host S`: the host's slot in a private
  lobby's race, whose in-race End match the server takes) go into every descriptor. Against an older race server
  (its parser refuses a key it does not know: "unknown key" in its log, then it exits) the stub holds them back
  (logged: "held back from the descriptor") and starts that race's server again; such a race runs with the event's
  own rules. Jam is refused by the server until round OM1b (its exe says "format jam is not available yet"), so the
  stub refuses a Jam start or a Jam search with "Jam is not available on this race server yet: pick Showoff."
  (Round OM1b: its servers run Jam, so the stub lets them start; MODES_ONLINE.md section 11.)

### 25.4 Test steps (SSX3_HUB_TEST) and hub_check

- `rules:K=V/K=V...` (the host's sheet call; keys loc, format, heats, score, contact, start, session, finish), `end`
  (End match), `open:rules` / `open:tracks` (the lobby opens that sheet, for frame dumps), `quickmode:E.F`.
- Each client logs "race hand-off: race N: the descriptor's rules: ..." (its race's descriptor as parsed: location,
  path, mode, event, humans and the rules' keys the build knows).
- hub_check.sh: `--lobby` (two humans in a private lobby), `--rules SPEC`, `--third` (a third client tries to join),
  `--end S` (the stub's ctl `end` S seconds into race 1); every lobby run checks each member's race took the lobby's
  rules (check_rules) and, with `--end`, that every client came back with "the host ended the match" (check_end).

### 25.5 Found: every online trick event crashed on Windows (src/fe/ovstatepause.cpp)

The first Windows hub_check of a trick event (a Showoff at Big Air) crashed the server and both clients at the
Multi Play pre-event screen (`cOVState_MULTI_PREEVENT_onCreateScreen`; USTR_vsprintf reading 0x0F). The matched C
calls `sprintf2(line, "%s %s", title)` with one argument: retail's asm moves the switch's caps string (BIG AIR,
SLOPESTYLE, ...) into `$a3` before the branch (`daddu $7, $2, $0`), so the PS2 prints "LOCATION BIG AIR"; on the host
the second `%s` reads whatever is on the stack. The fix is a pure `#ifdef HOST` insertion (the PS2 C is untouched,
elf_check byte-identical): the host passes `str` (an empty string when the switch set none), like the other
host-only retail-leftover fixes (`return 0; // retail returns no value here`). Round OM1a's trick-event loopbacks
(lbs8, lbs11) did not crash; why is not known (another stack's leftovers, or the build they ran).

**Landing (main, 2026-12-07):** OL1b's `#ifdef HOST` insertion was not landed: round QK1 fixes every
register-leftover site (this one first) in one convention, the PC_HOOK_HANDLED guarded override (docs/port/QUIRKS.md).
Until QK1 lands, online trick events still crash at this screen on Windows.

### 25.6 Checks (round OL1b)

- hub_check (Windows, -O2): a Big Air Showoff lobby (2 heats, total, contact on) with a third client refused ("That
  lobby plays Showoff, a 1v1"); a race lobby (3 heats, total time, contact off); a Super Pipe Showoff lobby (3 heats,
  best, contact off) with the host's end 40 s in (PASS). In each, both members' races took the lobby's rules (each
  client's "the descriptor's rules" line against the stub's lobby and race.txt), with round OL1a's keys held back.
  Quick Match: a Big Air Showoff got its defaults (`heats 2`, `heat_score best`, `contact 1`), a race `heats 1`,
  `race_score points`, `contact 1`.
- On round OL1a's build (fork 752c4294 + this round): a race lobby (3 heats, total time, contact off) took the rules
  unchanged (`host 0` too: nothing held back) and the host's end 45 s in ended the match on both machines within a
  second; both back in the lobby with the toast. The earlier runs above predate OL1a (its keys held back; mid-race the
  riders rode on after the server's exit).
- Six humans: the stub's self-test builds a six-human race lobby's descriptor (`humans 6`, `ai 0`, the rules' lines);
  a six-client Windows run was not made (the round's limit of five game processes).
- Not run: Jam (refused until OM1b; its hub_check: section 26), Free Ride lobbies through the hub (OF1's Free
  Ride with the rules' `start`, `session`, `finish` is in the descriptor and the self-test, not raced here).
- Frames (the Fake back end, `open:rules`): the rules sheet at 16:9 (a Big Air Jam), 4:3, 21:9 (a race: no Format
  row); the sheet covers the roster (its translucent rows showed the names through).
- classic -O0 / -O2 identical; elf_check (the asm build's checksum, the hybrid byte-identical, with 25.5's fix);
  trap 0; odr 0 outside the baseline; override_check 0 findings; pun_check and cc_check as before; layout_check; the
  stub's self-test (30 tokens).

## 26. OM1b: Jam lobbies run (round OM1b, 2026-12-07; MODES_ONLINE.md section 11)

- **The stub:** a race server of round OM1b runs `format jam` (its exe no longer holds "format jam is not available
  yet"), so the stub starts Jam lobbies (OL1b's sheet offered Jam already); its results parser reads a Jam's
  `race N format jam: ...` line as Showoff's (event, outcome, winner, each slot's score / dnf / auto / bot_ticks), and
  the race's results carry `"format": "jam"`. No other lobby or protocol change.
- **hub_check** (Windows, `--humans 6 --rules loc=6/format=jam`, profile default, 7 processes and nothing else; the
  build: OM1b on d17deb7f with QK1's pre-event fix applied in scratch, before both landed):
  PASS. The six members' races took the lobby's rules (format jam, heats 1, best, contact 0, location 6, path 2), the
  race tables equal on all 8 logs, no desync; the results: P5 gold, P2 silver, P3 bronze, "Partner4 wins"; the note
  "no local row marked" (a trick event's results: the game marks none) as for Showoff. hub_check itself unchanged:
  its countdown-points check passed for a Jam (main's report of Showoff's two FAILs on the base is left to the round
  that owns hub_check's Showoff expectations).

## 27. OF2: Free Ride lobbies run (round OF2, 2026-12-07; MODES_ONLINE.md section 12)

- **Locations:** the sheet's Location row offers 14, 15 and 16 (Peak 1's, Peak 2's and Peak 3's backcountry), the
  three measured in OF1 and OF2; the hubs (17-21) are not offered (no start point of their own). The Start point row
  names the points top down (`PcHubStartStep` walks a per-location order: Peak 2's points 0, 2 and 8 are its top, 1
  and 3-7 down the peak): 14 as OL1b (10 points), 15 "The top, 1-3" and "Down the peak, 1-6", 16 "The top, 1-3" and
  "Down the peak, 1-4". The stub's `FREERIDE_STARTS` has the same counts.
- **The race:** 2-6 humans, no AI; the sheet's timer and finish zones; the HUD shows the session's clock when a timer
  is set, and nothing of the game's free-ride HUD that the mode does not use (no money, no collectibles, no points
  comparison). No intro skip: a free ride has no pre-event overlay (the race layer's skip asked the overlay manager
  for the next overlay of a null state: both clients crashed at the start of the first lobby run).
- **The end and the return:** the timer's end, every rider's finish (finish zones on; round FZ removed this end: a
  finish zone now offers a reset, MODES_ONLINE.md 26) or the host's End match (OL1a's path) ends it for everyone at
  one race tick; the race server exits, the clients go back to the lobby. No results
  card (no objective). The last race panel says "Session over" (the timer or the finishes) or "Ended by the host",
  the location and "Free Ride", and the riders who rode, with a dash for the place and no time or score. The stub's
  results: outcome "finished" (or "ended"), a row per rider with `free_ride` set and no place, time or score.
- **hub_check:** a race with `freeride 1` also runs `check_freeride`: the same end tick on every member (the free
  ride's line or the host's end), every member back from the race, no "Race server crashed" or "Connection lost"
  popup, the server's log has the end and the stub "race is over (finished|ended)". The descriptor's text no longer
  writes OF1's scripted `end 0` (the rules check found it on the clients and not in the hub's descriptor).

## 28. UX2: the online leftovers (round UX2, 2026-12-07; MODES_ONLINE.md L5)

### 28.1 Live standings on a trick event's HUD (L5)
- **Before:** with two or more riders `cOVStateHUD1P::onUpdate` clears the standings panel (flag 0x10) and shows the
  course place ("3RD/3", RaceRanking); the panel itself reads `uiFinalScores`, so an opponent read 0 until finished.
- **Now** (online Showoff, Jam, and any 3-6 rider trick event with a format): the hook `net_hud_standings`
  (pc/net/format.cpp, at host/drafts/cOVStateHUD1P_onUpdate.cpp) gives the HUD the solo trick event's panel in place
  of the course place: the top three by live score (each rider's `Totals.TotalPoints` while riding, 0 after a DNF;
  ties keep OM1b's rule: a finisher before a DNF, then the slot), the shown rider's row named and highlighted when it
  is in the three, the others "1ST" / "2ND" / "3RD" with their scores; a place no rider holds is not drawn (a 2-rider
  Showoff shows two rows). Over 2-3 heats the score is the match's so far (`PcNetMatchLiveScore`: the heats before
  this one plus this one, best or total as the rules say).
- **Presentation only:** it reads; no game state changes (section 28.7's per-tick runs). The panel and the course
  place share the top-left corner, so the place goes (a first try with both overlapped). A rider in 4th-6th sees the
  podium only (the game's solo panel; the results card has every rider).

### 28.2 Sign-in's rider name on the game keyboard
- Step 3 (hubsignin.cpp) has no key grid of its own: `PcHubNameKeyboard` (hubpage.cpp) opens the game's on-screen
  keyboard (as H7's lobby code, 22.5), titled "Rider name", holding the name so far: the name's characters only
  (letters in both cases, digits, `-` and `_`; Space, Tab and the symbols greyed), 3 to 12 characters (Done greyed
  under 3). It opens by itself 20 frames after the step shows with no name, and again from the name's field
  (Select) or the prompt bar's Keyboard (Square). Accept takes the name and submits it (the availability as before);
  Cancel keeps the step.
- The PC keyboard types into it and Ctrl+V or the bar's Paste pastes (pc/textentry, round K4 / H7). Its rules:
  `PcTextEntryRules(kb, 0, "*", "Rider name", ...)`: `"*"` names every character the box refuses (the error sound and
  "Letters, digits, - and _ only" in the title for 2 s). A keyboard with rules types whatever `keyboard_typing` says
  (the hub's; classic greys Online anyway), and `PcTextEntryRulesEnd` ends them when it closes (the lobby code's
  keyboards in hubplay / hubpage too), so a later keyboard at the same address does not inherit them.
- While a keyboard is up the page under it does not update (the game's popup: `mbCallParentsUpdate` 0), so the hub
  is not pumped meanwhile, as under H7's code keyboard; the sign-in therefore opens no keyboard by itself while an
  `SSX3_HUB_TEST` `name:` step is still to run (`PcHubTestNaming`: hub_check's partners name themselves that way; the
  first gate run, without it, left every partner unnamed under its keyboard).

### 28.3 The keyboard's L1 / R1 prompts
- The "L1 Shift" and "R1 Caps" prompts are four widgets of the "Fullkeyboard" screen (their names are not in the
  executable): the pictures 0x06F47762 (L1) and 0x07537762 (R1), the words 0x07577FF4 (Shift) and 0x0978E014 (Caps),
  found with `SSX3_UI_TREE` and `SSX3_UI_LOG_DRAWS=1` (each draw's innermost widget). On a keyboard of capitals only
  (the lobby code's, where L1 / R1 do nothing) `keyboard_update` hides them every step; on the rider name's they stay
  and work (the game's own Shift and Caps; checked in frames: Shift shows the symbols and capitals, Caps the
  capitals).
- `SSX3_HUB_TEST` step `open:code`: the Play tab opens Join lobby's keyboard (frame dumps).

### 28.4 The lobby at 4:3, and the name tags
- **4:3** (canvas under 1600 wide): the card (640) and the roster (560) left a 64-px gap for the hero shot, so the
  roster and the card each covered half of the focused rider. The narrow layout frames the hero shot under the card
  instead (the card's width, from 56 px under the card to the frame's foot at 905: a smaller rider, about a quarter of
  the height), its tags kept below the card; the roster stays on the right. 16:9 and 21:9 are unchanged.
- **Tags** (all aspects): a tag that would meet another tag is not drawn (the lobby and the hub's Play tab), nor, in
  the lobby, one that would meet a panel in front (the card, the roster with its button, the rules sheet while open),
  rather than drawn cut, over the sheet (OL1b's crop: a tag over the sheet's corner) or under a nearer tag. The
  focused rider's tag is kept first, then the nearest riders'; the roster names everyone.

### 28.5 The rules sheet's wording
- "Heats count" is "Scoring" (the values unchanged: Best heat / Total of the heats for a trick event, Points per
  place / Total time for a race), and its help line says what the value does ("Each rider's best heat counts: the
  best score wins", ...). The other rows' help lines are plain sentences (Format's Showoff and Jam, Heats, Timer,
  Finish zones). Checked at 4:3, 16:9 and 21:9 (a Jam sheet): nothing clipped or overlapping; the help line takes two
  rows at 4:3 and 16:9.

### 28.6 hub_check's trick formats
- **Per race** (`check_races`): each client's riders' lines (the countdown's and the end's points / boost / start
  handicap) belong to the race its "race hand-off: race N accepted" names, each server's to its race. A race's lines
  must agree across the logs, with the descriptor's rider count (Showoff 2, a Jam its humans, a race 6), points 0 and
  boost <= 1 at the countdown; the results: a race marks the local human's row, a trick event marks none (it was the
  "no local row" FAIL), a Showoff or a Jam has its outcome line and at most 2 or 3 medals. Before, Showoff's Race
  Again (a 6-rider race: the stub's next pool track) was compared with race 1's 2 riders: the other FAIL.
- **The stub's Race Again** keeps a trick event's event, format and rules (`again_track`; with `--showoff` every race
  is a Showoff); a race moves to the pool's next track as before.
- `--humans 2-6` (3-5: --humans 6's lobby with N - 1 partners; a Jam needs 3 or more), `--rules` with `--lobby` or
  `--humans 3-6`, `--you-env K=V` (the client "you" only: frames, test steps). A free ride's race is
  `check_freeride`'s (round OF2), not `check_races`'.

### 28.7 Gates
- **hub_check** (Windows, profiles default and pc, the build on fork b0e1ea5d; the patch then rebased on 19b92ed1,
  which compiles): `--showoff 8` PASS (race 1 and its Race
  Again both Big Air Showoffs of 2 riders; medals P1 gold, P2 silver; the outcome line; no local row, as a trick event
  should); `--humans 3 --rules loc=6/format=jam/heats=2` PASS (each member's race took the rules; a Slopestyle Jam of 3,
  medals and the outcome line, the live panel in frames); a race (Quick Match) PASS (6 riders, the local row marked,
  its Race Again a 6-rider race). The first gate run
  failed every partner (unnamed under its own keyboard: 28.2), fixed by `PcHubTestNaming`.
- **Per tick** (Linux lockstep, base b0e1ea5d vs UX2, 7,000 ticks; Slopestyle Jam of 3, Big Air Jam of 3, a Showoff,
  a race of 6): only `rand.bx` (and the hash that holds it) differs, as between any two builds: the HUD writes no game
  state. classic -O0 and -O2: identical (3,000 race ticks). elf_check: the asm-only build's checksum OK, the hybrid
  byte-identical. trap_check 0; odr_check 0 outside the baseline; override_check 0 findings (140 hooks); cc_check 0
  fatal; pun_check 55 / 0 (the base's); fmt_check 0 SHORT; the determinism audit OK (Linux, Windows); layout_check
  OK; hub_stub `--self-test` OK.
- **Frames** (D3D11, by eye): the Jam's HUD with the live panel ("1ST 9740 / 2ND 8062 / ZOE 3664" in heat 1; the
  software back end's frame the same); the sign-in keyboard at 4:3, 16:9 and 21:9 (its Shift and Caps checked); the
  code keyboard at the three aspects with no L1 / R1 prompts; the lobby and its rules sheet at the three aspects (a
  Jam's sheet; the fake back end's lobby). Under the code keyboard the hub's page shows dark shapes at the keyboard's
  sides (the keyboard's own backing over the Play tab); UX2 does not change them and did not compare them with the
  base.

## 29. H8: every pc/ui text drawn by the game's own text path (round H8, 2026-12-07)

The user (2026-12-07) asked again for the hub's text to be drawn the way the rest of the game draws text: H7
(22.3) had only tuned pc/ui's own distance-field text. This round removes pc/ui's font: every string the hub, its
dialogs, toasts and prompt bar show is drawn by the front end's font and code.

### 29.1 Before (fork 5518fbe4)
- Reproduced at 2000 x 1068 (the user's window), 1080p, 1440p and 4K: the Quick Match card, the Play page's six
  regions the user boxed (the "Online" title, the Play / Riders / Profile tabs, "Quick Match", "Create lobby", "Join
  lobby", the prompt bar's labels) and the front end's main menu ("Single Event") at frame 1200 of the same run.
- H7's change (the field's ramp over at least a source texel) shows only as slightly softer edges: the stairs stay.
  They are the glyph sheet's own pixel steps (FEFONT.SFN's 4-bit coverage), which the field followed and magnified
  2-4 times; the front end draws the same sheet with bilinear filtering, so its curves blend across texels. Bold
  (the field grown) and the soft shadow made the outlined labels look heavier and crunchier.

### 29.2 The game's text path
- **The font:** `SSXApp->Fonts` entry 0, FEFONT.SFN as `cSSXApp::initload` loads it (143 glyphs, line 29, offset 0,
  base scale 1, texture 1501 in this run); entry 1 is HUDFONT.SFN. The glyph sheet is PAL4 (grey 0x80, alpha
  `(i << 7) / 15`), converted at `AddTexture` like any texture.
- **A widget's line:** `cUIText::render2D` sets the font's Scale (BaseScale x the widget's), Color, and with a shadow
  ShadowColor (the widget's colour, the text's alpha) and ShadowOffset `kDefaultShadowOffset` (2, 2), then
  `cFont::text`: the shadow first at the offset, then the text, both through `DrawString3D`.
- **The renderer:** `cPCGraphicsMan::drawString` makes one sprite per glyph (`FindGlyph`: the linear range, a binary
  search, else MissingGlyph; the glyph's UVs; R, G, B x 204 and A x 128; the 2D viewport's screen matrix, which puts
  the 640 x 480 layout on the 448 lines) in the frame's draw list.
- **The back ends:** D3D11 draws them with `drawRun` in the front end's 2D space (`mOverlay`: 640 x 448 units over the
  picture's 4:3 width and its height), the draw shader, the font's texture, its sampler (TEX1 MMAG: bilinear) and
  the state's blend; the software back end with `drawTriangle` into its 640 x 448 frame.

### 29.3 pc/ui's text on it (pc/ui/uitext.cpp)
- `PcUiText` sets the font up as `cUIText::render2D` does (Scale = size x 480 / 1080 / 28: a pc/ui size is its
  line's height in canvas units; Color; the shadow) and calls `cFont::text` at the canvas position in layout units
  (x x 640 / 1440, y x 480 / 1080). The font's state is put back after each call.
- The new draws leave the frame's list (`GfxUiTextMark` / `GfxUiTextTake`, host/gfx/pcgraphicsman.cpp) for pc/ui's
  (`sGfxUiText`), as a `kGfxUiText` quad in pc/ui's list: pc/ui's order (shapes, pictures, text) is kept, and the
  game's draw sort never sees them.
- `PcUiTextWidth` is `cFont::textExtent` (the shadow's offset left out), as cUIText measures a line; `PcUiTextWrap` /
  `PcUiTextHeight` wrap by those widths.
- **D3D11 (host/gfx/uipass.cpp, d3d11backend.cpp):** the pass draws pc/ui's shapes in runs, one draw call a run (the
  run's first quad in the constants: SV_VertexID starts at 0 in each draw), and each text run with `drawUiText`:
  the glyphs' vertices into a buffer of their own, `drawRun` in the front end's 2D space at the picture's height
  with its left edge at the canvas's, on the back buffer (where pc/ui draws), its full-width scissor widened.
  `uvAtPixel` is on, as for round RF1's characters: the attribute shift (S8, the GS pixel's top-left sample point,
  (N - 1) / 2 device pixels of UV) is a fraction of a texel for the front end's own text (a texel a GS pixel), but
  pc/ui's small text has up to three texels a GS pixel, and the shift moved each glyph's cell by a texel or more
  (the neighbour's edge in, a stem cut off: seen at 4K before the change).
- **Software (host/gfx/swbackend.cpp):** each text run with `drawTriangle`, x scaled from the 4:3 layout to the
  canvas's width in its frame.
- **Colours:** `GfxUiFrame` applies the display multiplier (`mPresent`) to the text's vertex colours, as the final pass
  does to the front end's. pc/ui's colours are shown as given: Color = c / 204, so the packed colour is c (the front
  end's 1.0 shows as 204: its widgets' palette); A = a / 255 (the GS's 0 .. 128).
- **Removed:** the distance field (uiassets.cpp's 8SSEDT, `GlyphField`, `LoadFont`, `PcUiFontGlyph`; ui.h's
  `PcUiGlyphInfo`, `kPcUiFontLine` / `kPcUiFontSpread`), uipass's glyph kind and `kGfxUiGlyphSpread`, the shader's
  glyph branch. The atlas's top 512 rows are unused.

### 29.4 Call sites (all through the four functions; none changed)
| File | PcUiText | PcUiTextWidth | PcUiTextWrap | PcUiTextHeight |
|---|---|---|---|---|
| pc/hub/hublobby.cpp (lobby, rules, track sheet, Match found, results) | 51 | 11 | 7 | 0 |
| pc/hub/hubplay.cpp (Play page, tabs, tiles, sheets) | 27 | 6 | 4 | 2 |
| pc/hub/hubsignin.cpp (sign-in, name) | 14 | 5 | 4 | 0 |
| pc/hub/hubload.cpp (the loading screen, game_load_2d) | 12 | 1 | 3 | 1 |
| pc/ui/ui.cpp (toasts, dialogs, key caps, the prompt bar) | 7 | 6 | 2 | 2 |
| pc/hub/hubriders.cpp (Riders, Profile) | 5 | 4 | 0 | 0 |
| pc/hub/hubscene.cpp (the riders' name plates) | 4 | 4 | 0 | 0 |

pc/fe has no pc/ui text (pc/fe/trackpacks.cpp is a page on the game's widgets).

### 29.5 Styles
- `kPcUiShadow` (8 sites: the page titles, the tabs, the load screen's lines, the riders' name card, the help
  line): the front end's drop shadow, cFont's at `kDefaultShadowOffset` (2, 2 layout units). Its colour, widget data
  for cUIText, is pc/ui's former shadow colour (#000e1e at 55% of the text's alpha).
- `kPcUiBold` (81 sites): dropped, the regular weight (the font has one weight, the game no bold).
- Outline and soft text styles: pc/ui had none of its own beyond the shadow's blur, which is gone.
- Characters the font lacks are left out and logged once (`[ui] text: the game's font has no character`); none on
  the pages run (the hub's strings are ASCII).

### 29.6 Other text outside the hub
- The performance overlay (host/gfx/perfoverlay.cpp): Windows GDI's font into a mask, else the dev console's 8 x 8
  font scaled; the dev console (host/gfx/console.cpp): its 8 x 8 font. Neither used pc/ui's text: not moved.
- pc/'s option pages (pc/optionsmenu.cpp, pc/options.cpp), pc/fe/trackpacks.cpp, pc/net (race, format, pause,
  match), pc/tracks (freeride, freestyle), pc/title.cpp and pc/hub/hubpage.cpp: the game's cUIText widgets already.

### 29.7 Left as the front end's differs
- The final pass's gamma is not applied to pc/ui's text (nor to its shapes): at the default gamma nothing differs.
- pc/ui draws at the window's pixels; the front end's text at `render_resolution` (100% by default: the same).
- Weights: the hub's former bold labels are lighter now (the prompt bar, the tabs, card titles).

### 29.8 Checks (fork a39fded7 + this round)
- **Crops (scratch only):** the six regions the user boxed and the front end's main menu, base above new, at 2000 x
  1068, 1920 x 1080, 2560 x 1440 and 3840 x 2160; the front end's "Online" row beside the hub's "Online" title at
  each size. The hub's text has the front end's edges (the glyph sheet magnified with bilinear filtering): no pixel
  stairs on the curves, no crunchy outline. The layout is unchanged (the same widths within a few units: the glyphs
  keep the sheet's square pixels, as the front end's 640 x 480 layout does). The first try (the attribute shift on)
  cut stems and pulled neighbours' edges into the small text at 4K: fixed by `uvAtPixel` (29.3).
- **Pages at 16:9 (1920 x 1080) and 4:3 (1440 x 1080):** sign-in, Play, Quick Match searching, Match found, the
  private lobby (`hub_check --lobby`), the game's own records screen after the race (its text and the hub's now
  alike). No clipping, overlap or wrap worse than the base: the 4:3 Play page's riders' name plate under "Profile" /
  R1 is the base's. The software back end (Linux -O2, 640 x 448): the Play page's text drawn.
- **hub_check** (Windows -O2, a scratch copy using its own temp folder): 2 humans, the default profile and a 4:3
  settings file, with frames: PASS (the race tables equal on every machine; pc/ui drawn). `--lobby --no-race` at both,
  for the lobby's frames: the lobby opens and draws; its "two riders, started" step fails for want of a partner
  (`--no-race` runs none), the base's run the same. The race card's lines wrap as the base's. The full 2-human
  `--lobby` run was not repeated this round.
- **Gates:** elf_check (plain checksum OK, hybrid byte-identical; no src change); classic -O0 / -O2 identical (3000
  race ticks); trap_check 0 (both); odr 4 at -O0, 5 at -O2 (0 outside the baselines); override_check 0 findings (26
  overrides, 143 hooks); pun_check 91 283 55 0 1 (the base's); cc_check 0 fatal; fmt_check 0 SHORT; layout_check
  -O0 9,564 KB, -O2 11,512 KB below the arena; net_selftest PASSED; hub_stub.py --self-test OK.

## 30. OL3: the loading screen waits for everyone; the intros start together (round OL3, 2026-12-07)

The user, after the first two-PC test: the loading screen shows every player's progress, so a slow loader is visible; the race-prep cutscene starts only once all have loaded, which cuts the wait at the race gates. The wire and the server's rules are in SESSION.md section 32 (protocol 11).

- **The screen stays** (pc/hub/hubload.cpp, hook game_load_hold on cGameLoadScreen::loseFocus): a client whose race has
  loaded keeps its loading screen until the race server's go, which comes when every rider has loaded, or 20 s (the
  stub's `--load-wait`) after the first rider loaded; a rider not loaded then goes AUTO and joins late. Every client
  leaves at the go's one server time and starts its intro; the riders reach the start line together and the race starts
  0.5 s later (the start's own lead), not after the slowest rider's whole load and intro.
- **What it shows:** READY on a card now means loaded. The panel: `Waiting for kim` (one rider), `Waiting for 2 riders -
  kim at 34%` (several: the slowest named, with its percent once heard), with `- AUTO in m:ss` while the deadline runs;
  the slow rider sees `Loading... - AUTO in m:ss`, and after the go `Loading... - AUTO rides until you join`. `All
  riders ready - starting` shows for the go's lead (200 ms plus the slowest round trip) before the screen fades.
- **Unchanged:** a rider who loads after the go leaves at once and joins late as before (section 15.2's late start);
  Rejoin, a resync's reload, heats after the first and spectators never wait here; offline, classic and the .bat races'
  debug front end as before, except that a .bat race's client also waits on its loading screen for the other.
- **Free Ride** has no intro: its riders wait here the same way and start riding at the go's start.
- section 15.7's open item (an early rider went on to its intro and its waiting line was barely visible)
  is closed by this.
- Gates: SESSION.md section 32.1. Not run this round (WSL's Windows interop was down): hub_check (Quick Match, a lobby,
  Race Again, Jam / Showoff / Free Ride formats), the Windows loopback and the two-PC run; queued.

## 31. HL2: the lobby after a match, only an event's own courses, lobby presets (round HL2, 2026-12-07)

After the first two-PC test (2026-12-07): the results screen needs a way to be dismissed, back to the lobby's own UI,
so a custom lobby's rules can be changed (a toggle between the normal UI and the last match); a race event started
on Much2Much, a Big Air course, and played as a race / trick hybrid; and custom game settings were hard to adjust,
which made testing hard.

### 31.1 What the "race on Much-2-Much" was (the user's main-PC logs, copied to scratch)
- The stub's log: `lobby K7M2QA: Big Air at 10; rules: format jam; heats 1; heat_score best; contact 0`, then race 3 on
  Much-2-Much. Its descriptor: `location 10`, `path 2`, `mode 2`, `event 3`, `format jam`, `heats 1`, `contact 0`,
  `host 0`; both clients logged the same rules; the server's pre-event title "Much-2-Much - Big Air"; the result line
  `race 1 format jam: event bigair, location 10, outcome win` (115,800 to 0). So no Race ran: it was a **Big Air Jam**
  end to end. The handler was the game's own for path 2, `cGMMPSlopeHandler`, with round OM1b's Jam hooks: each rider's
  own 60 s clock (`getTimeLimit` for location 10), the finish line, the places by score. A Big Air course in SSX 3 is a
  short downhill with a clock and a finish: hence "a race/trick hybrid".
- Why it looked like a Race: (1) the lobby was created right after a Quick Match race, and its card was the Quick
  Match's "Last race ... Snow Jam - Race" with only "Next, the host's pick: Much-2-Much": no event, no rules, no Rules
  button (the user's first complaint); (2) in Change track the event chips took the focus on hover and swapped the tiles
  at once: the client loaded Big Air's, Slopestyle's, the races', Big Air's and Super Pipe's pictures in turn before the
  pick (`COURSPIC.BIG: ...` lines), so a pointer crossing the chips toward a tile could land on Much-2-Much (Big Air's
  third tile) where a race tile had been.
- Nothing in the client could build a Race at a Big Air course (the event is the course's, `PcHubTrackEvent`), but
  nothing refused one either: the stub took any track from the client, and a path-2 descriptor with no format line
  passed `PcRaceParse` whatever its location (round OM1a's check covers the formats only). A Track Packs track in a
  lobby raced SSX 3's location 0 under its own name (no imported-track key in the descriptor).

### 31.2 The lobby's two views (pc/hub/hublobby.cpp; pc/ui's new action)
- A private lobby with a last match has two views: **the lobby** (the race card: the next match's track, event,
  format and rules, Change track and Rules for the host) and **the last match** (the results card). A new match's
  results open the last match's view once (per race id, across the screen's re-creations); a lobby made after a Quick
  Match opens on the lobby (its last match is the Quick Match's, one press away). Quick Match's own results and vote are
  unchanged (one view).
- The switch: pc/ui's new action `kPcUiView`, the pad's **Select** (`cUIInput::isSelect`, the FE's input state 113:
  Xbox View, PlayStation Share / Create, Switch -; the keys' Tab), one action a press. Its prompt: the family's Select
  cell (prompt_atlas.py cell 4), the PS2 page's Select picture (gfx/prompts' `btsl` rect), the bound key's cap. Select
  was the one input free on the lobby: Cross select, Triangle leave, Square ready, Circle change track, L1 / R1 the
  code's Copy and Hide (round H7). The prompt bar reads "Last match" or "Lobby" (clickable); the results card's foot has
  **Back to the lobby** (every member) and "Next: TRACK  -  EVENT  -  FORMAT". Ready, Change track and Rules go to the
  lobby view first ("once a member acts"). Logged: `ui: lobby: view: the last match | the lobby (WHY)`.
- The host changes every rule between matches (the sheets were there; only the view hid them). Every member logs each
  change as it arrives: `lobby CODE: the next match: TRACK, EVENT; rules: ...` (pc/hub/hub.cpp).
- The track sheet: an event chip shows its tracks only when chosen (a click or Cross) or reached by the pad or the keys
  (`PcUiFocusMoved`), never on the pointer passing over it; each SSX 3 tile names its event ("Big Air", "Big Air  -
  Now"); the toast says "Much-2-Much  -  Big Air". Track Packs tiles are greyed: "Track Packs tracks can't be raced
  online yet."
- The results card's title is "Last match" (was "Last race").

### 31.3 Only an event's own courses, end to end (MODES_ONLINE.md section 1.1's table)
- **The client** sends the event it picked: lobby settings' `event` (`PcHubEventKey`: race, slopestyle, bigair,
  superpipe, freeride).
- **The service** (ssx3hub/courses.py `track_problem`): PATCH settings with a course of another event, a Track Packs track or a
  location online does not offer is refused, 409 `not_allowed`, the lobby unchanged, with the reason the lobby shows as
  a toast ("Race doesn't run on Much-2-Much: it is a Big Air course."; "Track Packs tracks can't be raced online yet.";
  "Location 17 is not an online course."). A new lobby whose stored pick is no longer offered starts on Snow Jam
  (logged). Start re-checks the track, and `descriptor_problem` checks the descriptor as the race server will before
  any server starts ("That event can't run on that course."). Lobby JSON carries `settings.event` (the course's).
- **The race server and every client** (pc/net/format.cpp `PcNetCourseCheck`, called by `PcRaceParse`): on path 2 or a
  free ride, `mode` / `event` must be one online event's (the game's `getDefaultGameMode`) and `location` that event's
  course (`getLocationDefaultGameEvent`), or 22, or 0 under SSX3_DEV_TRACK. A server refuses the race (SSX3_RACE's
  fatal line: "location 10 is Big Air's course: Race (event 0) does not run there"; the stub logs `race N: the race
  server refused the descriptor: ...` and the race fails: every member back in the lobby with the not-run popup); a
  client never loads one (`[net] client: the server's descriptor: ...`, the connect failure's popup). Paths 0 and 1
  without `freeride 1` (the career's and Single Event's, set by the game's own front end) are not checked.
- **Tests only:** hub_stub.py `--test-force-event EVENT` writes that event's codes into every descriptor whatever the
  course, past the stub's own checks, so the race server's refusal can be seen.

### 31.4 Presets for tests (PLAYTEST.md (private notes) section 33)
- hub_stub.py `--preset SPEC`: every new lobby starts with SPEC: a name (race, race-3heats, slopestyle,
  slopestyle-showoff, bigair, bigair-showoff, superpipe, superpipe-showoff, freeride), keys as SSX3_HUB_TEST's `rules:`
  plus `event` (`event=bigair/format=showoff/heats=2/score=total`), or `@FILE` (one key a line, # comments). A preset
  that breaks the table or names an unknown key stops the stub at once (`error: --preset ...`). Logged: `lobby CODE:
  preset ...`.
- play.sh's ssx3_hub.bat / ssx3_hub_host.bat take a preset name after the partner count (`ssx3_hub_host.bat 3
  bigair-showoff`), else use `play\online\lobby.txt` when it exists; play.sh writes `online\lobby.example.txt`. The
  launcher stops with the stub's reason on a bad preset. Never a player-facing setting: the lobby's own sheets set the
  rules.
- SSX3_HUB_TEST gains `open:lobby` / `open:last` (the two views, for frames); hub_check.sh gains `--next
  SPEC[;SPEC...]` (match 2: the host's lobby view after match 1, each SPEC as the rules sheet's call, match 2 checked)
  and checks every race's rules (check_rules per race).

### 31.5 Checks (fork 98b21cd9 + HL2)
- hub_check.sh `--lobby --rules loc=10/format=jam --next
  "loc=0;loc=5/format=jam;loc=8/format=showoff;loc=14/session=300" --end 30 --frames 60` on Windows (-O2), the default
  profile at 16:9 (1920 x 1080) and again at 4:3 (`--you-env SSX3_WINDOW=1024x768`): PASS both. Match 1 Big Air Jam on
  Much-2-Much (results: P1 gold, P2 silver), the Last match view, the lobby view (open:lobby), the four rules sets,
  match 2 a Free Ride on both members (location 14, path 0, mode 4, event 12, session 300), ended by the host at tick
  714 / 716, both back in the lobby; the race tables the same in 5 logs; no crash line in any log. The frames: the Last
  match card ("Next: Much-2-Much  -  Big Air  -  Jam", Back to the lobby) and the lobby card, the prompt bar's "Tab
  Lobby" / "Tab Last match" (the keyboard's caps: the last device), at both shapes.
- Before interop came back, the same flow on the Linux host (fork e2491452 + HL2): the stub, two hidden clients and the
  race servers with hub_check.sh's `--lobby --next` steps by hand: match 1, Much-2-Much Big Air Jam (both clients'
  descriptor: location 10, path 2, mode 2, event 3, format jam); the results opened the Last match view on both; the
  host's `open:lobby`, then the rules sheet's Race (Snow Jam) -> Slopestyle Jam (R&B) -> Big Air Showoff (Crow's Nest)
  -> Free Ride (Happiness, session 300); the partner logged each change as it came (`lobby K7M2QA: the next match:
  ...`); match 2 on both: location 14, path 0, mode 4, event 12, `freeride 1`, session 300. No crash in either client;
  race 1's server exited 0.
- Frames (the software back end, 640 x 448, 4:3): the Last match view (the results card, "Next: ...", Back to the
  lobby, the prompt bar's Select "Lobby"), the lobby view (the race card, Change track, Rules, Select "Last match"),
  and each rules change on the card. At 640 x 448 some small hyphens drop out of the text (the race card's own lines
  too; the D3D11 frames have them).
- The forced descriptor: the stub with `--test-force-event race`, a lobby on Much-2-Much: the race server refused it
  (`race 1: the race server refused the descriptor: location 10 is Big Air's course: Race (event 0) does not run
  there`), the race failed, both clients `race 1 was not run (no server)`, no hand-off. Offline (SSX3_RACE): Race at
  10, Big Air at 0, mode 0 with event 3, and location 99 refused with their reasons; Big Air at 10 loads.
- hub_stub.py --self-test OK (the refusals, the presets); net_selftest PASSED; classic -O0 / -O2 identical (3,000 race
  ticks; -O2 again on 98b21cd9); elf_check OK (asm-only and hybrid byte-identical); trap 0 / 0; odr 4 / 5 (in the
  baselines); override_check 0 findings (144 hooks); pun_check = the baseline; cc_check 0 fatal; fmt_check 0 SHORT;
  layout_check 0 FAIL (Linux -O0 / -O2, win32 -O2).
- Seen once, not HL2's: race 2's Linux server, stopped mid-Free-Ride by the stub's exit, logged a signal 11 after its
  exit lines (`memory at exit`), in `PcNetServerPoll` (pc/net/session.cpp:608, address 0x000221ec): a poll after the
  server's teardown. Fixed in round OL3b (SESSION.md 32.2; before OL3 too).

## 32. OL4: pc/ui text in every state; each rider's load on the loading screen (round OL4, 2026-12-07)

After the second two-PC test (build 5d4d33f8): most of the loading screen's front end no longer rendered; "waiting
for players" did not show although the slower PC was not ready, and no AUTO showed in that rider's name. A play-test
screenshot: OL3's loading screen with cards, bars, portraits and the course card, and no text.
The wire, the server's rules and the pause are in SESSION.md section 33 (protocol 12).

- **The cause** (a base-build loopback, the loading screen rendered at 1920 x 1080: the same picture). Round H8 draws
  every pc/ui string through `cFont::text` (section 29). The hub's pages draw inside a UI engine's `onRender2D`, after
  `cUIEngine::render2D` has set the front end's 2D: the default draw state, the 640 x 480 orthographic viewport, an
  identity view, blend 5, alpha ref 20, no Z test or write, clamped texture. The loading screen's hook `game_load_2d`
  replaces `cUIEngine_render2D`, so its strings went through whatever view and viewport the race module's load had
  left: every glyph off the screen. The FE font and its texture were fine.
- **The fix** (pc/ui/uitext.cpp): each string sets that 2D itself (`Scope2D`: pushes the draw state, the view and the
  viewport, sets render2D's state, pops them after the draw), so pc/ui text draws in any state with H8's look (the
  FEFONT glyphs, the drop shadow). `SSX3_UI_TEXT_SCOPE=0` turns it off (only to test the check below).
- **The check:** after each string, its draws (`GfxUiTextTake`) are checked: none made, not the font's texture, a draw
  the back ends skip (a pass, record or target), one that writes no colour, or the first glyph away from the place
  asked for. Each fault is logged once per kind as `[ui] text: NOT DRAWN (why): "text" at x, y ...` and counted
  (`PcUiTextFaults()`). tools/online/hub_check.sh fails on any such line (its "you" client renders with D3D11; the
  null back end makes no draws, so hidden null runs are not checked). With the scope off, a rendered client logs it.
- **The panel's line** (pc/hub/hubload.cpp), now with each rider's load:
  - `Waiting for Kaori (79%)  -  AUTO in 0:41`: one rider still loading; the countdown is the 60 s load limit's.
  - `No progress from Kaori (50%)  -  AUTO in 0:15`: that rider's percent has not moved for 15 s; the countdown is
    then the stall's (30 s without progress).
  - `Waiting for 2 riders  -  Kaori at 40%`: several.
  - After the go with riders on AUTO, in amber: `Starting  -  Kaori on AUTO (load stalled)`, or `(60 s load limit)`,
    `(load cap)`, `(not loaded)`; `Starting  -  2 riders on AUTO (...)`. It shows until the screen is left (~0.3 s);
    the in-race name tags then say ` AUTO` (pc/net/spectate.cpp: also when this client sees the server's bot drive
    the slot, `PcNetSlotOnAuto`), and the results as before.
  - On a narrow panel (4:3) the line gets smaller (27 down to 19) and starts higher instead of running into the bar.
- **The reported "waiting for players"** was this line on the loading screen (since OL3 the wait is there); the gates'
  WAITING FOR PLAYERS is the HUD's big text and was not affected.
- **The load's timeline** in each client's log (wall clock): `[hub] loading: the load bar's step to 43.5% at 0.01 s`
  (each of cLoadTimer's steps), `loading: the race's load took 0.31 s (from the loading screen's first frame)`. The
  race server's log has each slot's `slot 1 is loaded: 25.0 s after its connect, 24.0 s after the first loaded`.
- **Load times (for round FP3):** the play-test logs give differences only: the second PC finished its load 23, 41, 16,
  16 and 14 s after the main PC (races 1-5), and the main PC held 20.3, 20.3, 15.9, 16.6 and 14.7 s. A two-PC run of
  this build (fork ef7be3dc + OL4: the server and slot 1 on the second PC, hidden, null graphics and audio): slot 0
  (this PC) loaded 0.6 s after its connect, slot 1 (the second PC) 0.8 s; a rendered loopback client here (D3D11,
  1920 x 1080) 0.6 s. So the race's load itself is under a second on both PCs; the user's 14-41 s came from
  drawing on the second PC below 60 fps, where the loading threads ran only between pictures (round FP3, fork
  ef7be3dc, PLAYTEST.md (private notes) 35). The new log lines give the absolute times in the next two-PC test.

### 32.1 Checks (fork ef7be3dc + OL4, win32 -O2 unless named)
- Loopback Race, 2 humans, the wait 60 s: a client 25 s slower and one 40 s slower: the go `every player is loaded`,
  no AUTO; one frozen at 50 %: AUTO at the stall (30 s), late join; 0 bad hashes (SESSION.md 33.1). Pause: 33.2.
- Frames (crops in scratch, not kept): `Waiting for Kaori (79%)  -  AUTO in 0:41` at 16:9 and `(78%) ... 0:30` at
  4:3 (above the bar), `No progress from Kaori (50%)  -  AUTO in 0:01` at 16:9, the in-race tag `KAORI AUTO` at 16:9,
  the online pause menu over the race at 16:9 (slot 0) and 4:3 (slot 1). Not taken: the AUTO tag at 4:3.
- The check: with `SSX3_UI_TEXT_SCOPE=0` a rendered client logs `[ui] text: NOT DRAWN (drawn away from its place):
  "Online  -  Race" at -56, 77 (first corner -43.063, -78.587), texture 1501`; with the scope, no such line in any run.
- hub_check.sh (the default profile): Quick Match with Race Again, `--lobby`, and `--lobby --rules loc=10/format=jam
  --next "loc=0;loc=5/format=jam" --end 30`: PASS, each with `ok: pc/ui text drawn (no NOT DRAWN line in any log)`.
  stop_check.sh (Linux -O2): PASS (race, Free Ride). net_selftest PASSED; `hub_stub.py --self-test` OK.
- classic -O0 / -O2: identical (3000 race ticks); elf_check: the plain build's checksum OK, the hybrid byte-identical;
  trap 0, odr in the baseline, override_check 0 findings (149 hooks), pun = the baseline, cc 0 fatal, fmt_check 0
  SHORT, layout_check 0 FAIL (Linux -O0 / -O2, win32 -O2). Built and run on fork ef7be3dc; the patch applies at
  5e91ac86 (T7T: tracks only).

## 33. HT1: a match's heats start clean; the between-heats card (round HT1, 2026-12-07)

The user's 2-heat Jam (a private lobby, Super Pipe at Perpendiculous, total): between the heats both games froze, the
host's screen showed text over text, a loading sign stayed bottom right, and in heat 2 each PC showed the post-finish
SPECTATE prompt and switched to the other rider on L1 / R1 while its own rider still rode. MODES_ONLINE.md section 10.5
has the causes (the spectating kept per race, not per heat; the finish line's load-indicator reason never hidden; a
card counted in frames with its lines on one row; a client's dropped pictures through the gap) and the fixes.

What the player sees now between heats (every format with 2-3 heats: Race, Slopestyle / Big Air / Super Pipe as Jam or
Showoff):
- FINISH! as before. Once the heat's end is confirmed, the picture fades to a dark card in 0.6 s: "HEAT 1 OF 2",
  STANDINGS, a row per rider (place, name, the heat's result, the match's total or best; you in yellow), "NEXT: THE
  FINAL HEAT" (or "NEXT: HEAT 2 OF 3") and its state (LOADING..., GET READY, WAITING FOR PLAYERS). No Loading sign.
- About 5 s after it began (longer only while a slower PC still loads), the card fades out on the next heat's
  countdown, with no spectate prompt and a fresh clock; the last heat ends in the match's results as before.
- The hub side is unchanged: the race server's match line and the stub's `match` object (section 24).

**Landing note (main, 2026-12-07):** the full check's determinism audit found x87 arithmetic in the card's fade
(CardAlpha, inlined into PcNetMatchRenderTop at -O2). A 64-bit nanosecond count converted straight to float or double
goes through the x87 unit on i386. Now match.cpp's MsSince converts to whole milliseconds in integer arithmetic first.

## 34. AH: the alpha hub (round AH, 2026-12-07; ALPHA.md (private notes) sections 3-6, milestone A2)

The stub grows into the alpha hub, as ALPHA.md (private notes) section 4 planned: `hub_stub.py --alpha` is still one Python process
(the standard library, `cryptography` when installed) with one JSON state file. Without `--alpha` every local flow
(ssx3_hub.bat, ssx3_hub_host.bat, the two-PC Tailscale test, hub_check) runs as before.

### 34.1 Sign-in: Discord and invites (D1, D2)
- **The game's side is unchanged:** the device flow (section 16): POST /v1/auth/device, the code on the screen, the
  poll of /v1/auth/device/token. In alpha mode only `discord` is offered; `email` is 400.
- **The page:** /device (the game opens `verify_url_complete`: DISCORD_REDIRECT_URI's origin + /device?code=...) shows
  the code and "Continue with Discord", with the warning to continue only if the code is the one your own game shows
  (a device code sent by someone else would sign in their game as you).
- **The button** makes a one-time `state` (10 min, bound to that game code) and answers 303 to Discord's authorize
  URL (`https://discord.com/oauth2/authorize`: response_type code, client_id, scope identify, state, redirect_uri).
- **/auth/discord/callback** takes the state (once), exchanges the code at `https://discord.com/api/v10/oauth2/token`
  (a form: grant_type authorization_code, code, the same redirect_uri; the client id and secret as HTTP Basic) and
  reads `GET /api/v10/users/@me` (the id and username). Discord's token is used for that call and forgotten. The
  exchange runs outside the hub's lock (Discord may take seconds).
- **Then:**
  - a Discord id bound to an account approves the game's code ("Signed in as NAME. Go back to the game.");
  - a banned id (or one of a banned account) declines it: the game hears "This account can't sign in to the alpha.";
  - an unknown id gets the invite page. A valid unused invite creates the account, binds the Discord id
    (`digest("discord:" + id)`, the identities' hash as before; the id and username also kept for the admin, ALPHA.md (private notes)
    6.9) and spends the invite. Wrong or used codes: "That invite code isn't valid" / "was already used", plus "This
    alpha is invite-only"; after 5 wrong tries for one game code it is declined with that text (the game shows the
    service's message).
  - Discord's Cancel (error=access_denied) declines the code: "Sign-in was cancelled on Discord."
- **Discord's desktop app (round DA, 2026-12-13, fork ae5886e0; WEB.md 3.6):** a sign-in the app authorized comes back
  to the application's first registered redirect (the website's `/signin-discord`), not the request's `redirect_uri`.
  The website passes a game sign-in on here with `relay=web` (the hub's log line says the game sign-in came back by
  the website's callback); the code works here, the token exchange naming this redirect_uri. The reverse: a state
  not of the hub's form (32 characters, `token_urlsafe(24)`) with no `relay` goes on, 303, to
  `/signin-discord?QUERY&relay=hub` (a query of plain ASCII up to 4 KB); a used or expired hub state, or a
  passed-on return, stays (400). A return is passed on once, never back. The website's half went live with
  web-20261213-ae5886e0; the hub's half comes with the next game release (until then it isn't needed: the
  website's address is the first redirect).
- **Then the game** picks its rider name (PUT /v1/me/name), as every new account did.
- **The website (round WR, 2026-12-17; WEB.md 6.14):** a tester can make the account on the website instead: Discord's
  sign-in there, then the invite and the rider name (`POST /i/v1/accounts/redeem`, 40.5). The same invite lookup and
  account creation as the invite page (`invite_find`, `invite_refusal`, `account_invited`, shared) and the same name
  rules as the game's first PUT /v1/me/name (`name_verdict`, `name_take`: its cooldown starts). Wrong or used codes:
  5 per Discord id (in place of per game code), then 10 minutes locked (`REDEEM_LOCK`); the per-address invite
  bucket is the invite page's (`("invite", address)`, `--device-rate`, alpha mode). The game's sign-in later finds
  the Discord id bound and the name set: it signs in. The game's invite page stays.
- **Invites** are made by the admin (`invite NOTE`): `XXXXX-XXXXX` from the lobby codes' alphabet (about 50 bits).
  The code is shown once to the admin; the state keeps its SHA-256 only, with the note, who used it and when. Typed
  in any case, with or without the dash.
- **The pages** carry no script and no outside resource: `Cache-Control: no-store`, `Referrer-Policy: no-referrer`,
  `X-Frame-Options: DENY`, and a CSP whose form-action allows only the hub and Discord's origin.
- **Off in alpha mode:** POST /v1/auth/dev (404), `--auto-approve`, `--test-force-event`, `--bad-race-addr` (refused
  at the start) and the ctl's `approve`.

### 34.2 The service's settings
- **Discord's,** from the environment only: DISCORD_CLIENT_ID (digits), DISCORD_CLIENT_SECRET, DISCORD_REDIRECT_URI
  (`https://DOMAIN/auth/discord/callback`, exactly as in Discord's portal: no trailing slash). On the alpha VPS
  /etc/ssx3/discord.env (root 0600) reaches the container through DP's `docker run --env-file` (OPS.md (private notes) 2; Docker
  keeps quotes, so the hub strips one pair of matching quotes). The hub reads them once and removes every DISCORD_*
  from its environment, and drops any DISCORD_* from a race server's. DISCORD_PUBLIC_KEY (in the same file) is not
  used: it verifies interactions, which the hub has none of.
- **The rest,** from the command line (tools/online/vps/start-hub, 34.6; the box's values in /etc/ssx3/hub.env, the
  release's in its release.env):
  `--http 127.0.0.1:47800` (loopback only: Caddy is the front), `--race-addr` (the public IPv4 the tokens name),
  `--race-bind 0.0.0.0` (the servers bind any; SSX3_NET_PUBLIC names the public address), `--race-ports
  37400-37403` (each race the first port no live race holds), `--max-races 4`, `--state`, `--runs`, `--crash-dir`,
  `--admin-sock`, `--builds ID --data 2cec1430` (required; `*` = any, tests only), `--message`, `--download`.
- **Runs are kept** in alpha mode (a race's folder is `raceN_PORT_YYYYmmdd-HHMMSS`, so tools that look for
  runs/race*/ still find it; DP's clean-up deletes them after 14 days), where the local stub empties its run folder at
  each start.

### 34.3 Limits (ALPHA.md (private notes) section 4's "Input" and "Rate limits")
| What | Limit | Answer |
|---|---|---|
| a body | 64 KB (/v1/crash 256 KB), a Content-Length required (no chunked) | 413 / 411 / 400 |
| a body's JSON | an object; each known field's type (FIELD_TYPES), strings 512 characters | 400 bad_request |
| a lobby's settings | the known keys only; a track's keys typed, its strings 48 characters | 400 |
| calls, per address (Caddy's X-Forwarded-For, last entry) and per account | 10 a second, bursts of 20 (`--rate`) | 429 rate_limited, Retry-After |
| device sign-ins per address | 5 a minute (`--device-rate`) | 429 |
| sign-in pages per address / invite tries per address | 1 a second (bursts of 20) / 5 a minute (`--device-rate`) | a 429 page |
| a request's reads | 15 s (a slow sender is dropped) | closed |
| connections at once | 256 (`--max-conns`) | closed |
| waiting device codes, OAuth states, invite tickets | 2000 each | 503 busy |
| event streams | one per account: a new one closes the old | - |
| crash reports | 3 a day per account | 429 |
- Rates apply in alpha mode only; the size, type and stream rules in every mode.
- **Any exception** in a request is caught: a 500 and one log line (`hub: TYPE in METHOD PATH`), never a thread's
  traceback; the fuzz (34.7) found none left.

### 34.4 Maintenance, the race cap, crash reports
- **Maintenance** (the kill switch's first level, ALPHA.md (private notes) 3.12): `maintenance MESSAGE`. /v1/status says
  `maintenance: true` and the message; POST /v1/queue, lobby create, join and start, and the Race Again vote answer
  503 `maintenance` with it; running races finish; sign-in still works. It survives a restart (the state file), so
  a release's cut-over (ALPHA.md (private notes) 5) can restart under it. `maintenance off` ends it.
- **The race cap** (`--max-races`; with a port range, at most its size; `max-races N` until a restart): a race past
  it is not started. Quick Match keeps searching with `waiting_server: true` (the client's "Waiting for a server",
  section 7.2); a lobby's start answers 503 `no_server` ("Every race server is busy. Try again in a minute."); a Race
  Again vote that carries sends its riders back to the hub (vote.closed).
- **POST /v1/crash** {text, kind} (signed in; ALPHA.md (private notes) 6.7, D4: text only, opt-in): control characters dropped, saved
  as crash/`YYYYmmdd-HHMMSS_accID_N.txt` (0600) with a header (account, name, kind, build, data hash, time); answers
  {crash: {id}}. The client's upload is round A4's (the crash dialog); this is the intake.

### 34.5 The admin (tools/online/hub_admin.py; `sudo ssx3-ops admin` on the box)
- **The channel:** `--admin-sock PATH`, a Unix socket (0600, the hub's user; root can always connect): one command a
  connection, the answer back. On Windows (no Unix sockets) the `--ctl` file takes the same commands, and each answer
  is also appended to `CTL.out` (0600); an invite's code is never in the log ("invite: made (its code is in the .out
  file)").
- **The commands:** status; invite [NOTE]; invites; uninvite NOTE; accounts; kick WHO (signed out: revoke_account);
  ban WHO [REASON] / unban WHO (also `discord:ID` before an account exists); delete WHO (deletion on request: the
  account, its sign-ins and identity; its invite stays spent); maintenance MESSAGE | off; max-races N; races; end
  CODE|all (`all`: every lobby's match and every Quick Match race). WHO: an account id, a rider name or discord:ID.
  `exit` and `approve` are refused over the socket.
- **The state file** is version 2: accounts gain discord_id, discord_name, created, banned, invite; plus invites
  (hashes), bans and the maintenance message. Version 1 files load.

### 34.6 On the alpha VPS: DP's runtime, AH's start-hub (tools/online/vps/)
Round DP's image, unit, Caddy modes, timers and ssx3-ops (OPS.md (private notes)) run this hub; AH's own first draft of an image and
units (tools/online/alpha/) was dropped for them. AH adds:
- **start-hub,** the release's entry point (DP's start-hub.standin was the stand-in): `hub_stub.py --alpha` with
  hub.env's SSX3_HUB_HTTP, SSX3_RACE_ADDR, SSX3_RACE_PORTS, SSX3_MAX_RACES (SSX3_ISO goes on to the race servers),
  `--race-bind 0.0.0.0`, the container's /state (hub_state.json, hub.ctl, admin.sock), /runs, /crash, and the
  release's own **release.env** (sourced): SSX3_BUILDS and SSX3_DATA (required: the clean exe's build id, the id
  `aN-<fork8>-<ws8>` tools/port/release.sh builds both exes with, and the game data's hash, 2cec1430), SSX3_MESSAGE,
  SSX3_DOWNLOAD. A release folder: start-hub, ssx3_server, hub/hub_stub.py,
  hub/hub_admin.py, release.env; then `ssx3-ops release-add DIR ID`, `release-use ID`, `ssx3-ops site hub`.
- **`ssx3-ops admin COMMAND`:** the box's python3 runs the release's hub_admin.py on /srv/ssx3/state/admin.sock and
  prints the answer (an invite's code only there). `ssx3-ops ctl LINE` (the control file) still works for the rest:
  with `--admin-sock` set its replies go to the log (the first line), no reply file is written, and `invite` there is
  refused. `ssx3-ops maintenance MSG | off` is the kill switch's first level through the control file. The backup
  skips the socket.
- **tools/online/hub_vps_test.py** (Linux, loopback): start-hub's flags with the fake provider and a dummy race
  server: quoted env-file values, an invite through the socket, the control file's maintenance and invite, a race's
  environment (no DISCORD_*; SSX3_SERVER 0.0.0.0:PORT, SSX3_NET_PUBLIC, SSX3_ISO), SIGTERM. OK.
- **Round DP2:** Discord's values reach the hub on its standard input, not the environment: the unit's
  `StandardInput=file:/etc/ssx3/discord.env` and `docker run -i`, start-hub's `--discord-env -` (FILE or `-`:
  NAME=value lines, DISCORD_* only, one pair of quotes stripped; the standard input read to its end within 10 s, then
  /dev/null). In alpha mode on Linux the hub makes its process not dumpable (prctl PR_SET_DUMPABLE 0), so its memory
  and /proc/PID/environ refuse the race servers (the same uid, no CAP_SYS_PTRACE); an exec makes a race server
  dumpable again. hub_vps_test.py checks both (and `--env`, the environment's path). Still open then: the race servers
  could read the hub's state/ and crash/ files (ALPHA.md (private notes) P12).
- **Round P12 (2026-12-10; OPS.md (private notes) 15):** `--sandbox PATH` starts every race server through the Landlock launcher
  tools/online/race_sandbox.py (read the release and the disc's folder, write only its runs/ folder and /tmp; no
  state/, crash/ or web/sock/; `--sandbox-ro PATH` adds a readable path; `--sandbox-optional`, dev machines without
  Landlock only, runs them unsandboxed); the hub logs "race servers: sandboxed by PATH (Landlock ABI N)" at its start
  and each race's server.log starts with its ruleset. `--admin-uid UID` (repeatable): the admin socket answers only
  these uids (SO_PEERCRED), since Landlock cannot stop a connect() to it on the box's kernel. start-hub passes
  `--sandbox /opt/ssx3/race_sandbox.py --admin-uid 0`; hub_vps_test.py checks both, with probes from inside the
  sandbox.

### 34.7 The client: HTTPS (pc/hub/hubhttp.cpp)
- `online_service = https://host[:port]`: WinHTTP with WINHTTP_FLAG_SECURE (the certificate checked against Windows'
  roots; a bad one is a failed call: "Can't reach"), port 443 by default. `http://host:port` and `host:port` stay
  plain HTTP. A trailing path is ignored. The stored sign-in's service key is `https://host:port` for TLS
  (`host:port` as before otherwise), so a plain-HTTP test token is never sent to the alpha.
- Linux has no TLS here: an https address logs once and is unreachable (its hub runs are loopback tests).
- `PcHubAuth::verifyUrl` grew to 160 characters (a domain's sign-in page).

### 34.8 The gates (round AH)
- `hub_stub.py --self-test`: the AEAD and H5's sign-in self-tests, plus the alpha's (alpha_self_test: through
  tools/online/fake_discord.py on loopback): no test sign-in; an uninvited Discord id refused (the game hears
  "invite-only" after 5 tries); an invite binds an id; **the same invite used again by another id is refused** (that
  game keeps waiting); the bound id signs in again with no invite; Discord's Cancel declines; a state works once;
  413 / 400 for size, non-JSON, a list, deep nesting, a wrong type; a lobby's track cleaned; the race cap's 503
  no_server; maintenance refuses the queue and shows in the status; crash reports (0600, control characters dropped,
  signed in only, 256 KB, 3 a day); the 6th sign-in a minute from one address 429; an account's burst past 20 429;
  one event stream per account; a ban signs out and refuses the next sign-in; the admin's lists; delete; the state
  file holds invite hashes only, 0600; no invite code, client secret or token in the log. 3 runs in a row OK.
- **tools/online/hub_vps_test.py:** 34.6. OK.
- **tools/online/hub_fuzz.py** (Linux; an alpha hub on loopback with the fake provider and a dummy race server):
  6000 requests a seed (random methods and paths, random and well-typed JSON, broken JSON, bad UTF-8, wrong or huge
  Content-Lengths, chunked bodies, bad tokens and headers), then a burst from one address (40 of 60 refused, another
  address served), 100 idle connections past `--max-conns`, 20 slow senders (all dropped at 15 s): no 500, no hang,
  no traceback, the hub answers at the end. Seeds 1-6 OK.
- **hub_check.sh --alpha** (and `--bots N`): see 34.9.

### 34.9 hub_check against the alpha hub
- `--alpha`: the stub runs with `--alpha` (rates raised to 50/100 and 60 sign-ins a minute: every rider calls from
  127.0.0.1), an invite per rider from its ctl, and fake_discord.py `--watch` as Discord and as each rider's browser:
  each "http: sign-in code" a client logs goes through /device, the consent, the callback and the invite page.
  Checked: every rider signed in through Discord ("approved for ... (Discord)" per rider).
- `--bots N` (N below `--humans`, any flow): the last N partners are tools/online/hub_bots.py riders: HTTP only
  (sign in through the fake or /v1/auth/dev, name, then join and ready, or in Quick Match enter the queue once a game
  client searches and vote Race Again on the results; they hold the event stream). They never connect to the race:
  the server's load limit (60 s, sooner on a stall; OL4) puts their slots on AUTO. So a race of six humans runs with
  two game processes (you and the race's server), this PC's limit; each bot must get race 1's results.
- **Found by it:** the client sends a queue's and a lobby's `region` and `visibility` as numbers (pc/hub/hubhttp.cpp),
  which the first field check refused (400 "Bad field region"); they take a number or a short string now, and the
  self-test sends the client's own body shapes. Under cmd.exe the Discord variables are set as `set NAME=VALUE&&`
  (WSL passes quotes to cmd.exe as `\"`).
- **Results (round AH, the win32 -O2 build, you + HTTP-only bots: two game processes at most on this PC):**
  `--alpha --bots 1` (Quick Match: a race, Race Again, race 2), `--alpha --lobby --bots 1 --rules
  loc=8/format=showoff/heats=1` (Showoff), `--alpha --humans 3 --bots 2 --rules loc=6/format=jam` (Jam),
  `--alpha --lobby --bots 1 --rules loc=14/session=300` (Free Ride), `--alpha --humans 6 --bots 5` (a lobby of six
  humans: 6 Discord sign-ins, the race, 5 bots' results) and the local stub's `--bots 1` (no --alpha): all PASS.
  Fixed on the way: hub_check found no race descriptor while the alpha's run folders began with their time (now they
  end with it), and the sixth invite from one address in a minute was refused (the invite page's rate follows
  `--device-rate` now: 5 a minute by default, 60 in hub_check).
  The six-human flow ran here with five bots, not on the alpha VPS: six headless clients there would have disturbed
  DP's capacity measurements, and the deployed hub signs in only through the real Discord. A run of six real clients
  through the deployed hub waits for six invited testers (A5).

## 35. LS: the online loading sequence: labels, SYNCING, a crossfade, the results on the way back (round LS, 2026-12-08)

The user, from a 3-rider Super Pipe Jam at The Junction (release 0.2.0): the loading screen flashes by; once everyone
has loaded, hold 2-3 s on a SYNCING state; fade the loading screen out over the live 3D scene instead of fading to
black and back; the plate read "Online - Race" in a Super Pipe Jam (the mode line "Race - stats maxed", a race's tip,
SERVER "Local (stub) - 1 ms" on the alpha server while the card said 30 ms); and the screen after the event, back to
the menus, was the game's default (Multi Play) loading screen. The wire is in SESSION.md section 34 (protocol 13).
Offline, classic and Multi Play are unchanged: every change below is online (descriptor races with pc/ui's screens,
`online_ui` new) and render-side, except the go's time.

### 35.1 The labels (pc/hub/hubload.cpp, hublobby.cpp)
- **The plate:** "Online  -  <event>[ <format>]" with the lobby's own names (pc/hub/hubrules.cpp `PcHubEventName`:
  the track type, "Race", "Slopestyle", "Big Air", "Super Pipe", "Free Ride"; `PcHubFormatName`: "Jam" / "Showoff"),
  so the user's match reads "Online  -  Super Pipe Jam" ("Slopestyle" is Quick Match's blanket term for the trick
  events, not this label's); a match adds its first heat ("Race  -  Heat 1 of 3"; later heats have HT1's card,
  section 33).
  What would run under the panel goes: the heat first (to the panel's mode line, which wraps: "Super Pipe Jam  -
  Heat 1 of 2  -  stats maxed"; Big Air and Super Pipe default to 2 heats), then "Online". The plate ends at least
  24 short of the panel.
- **The panel:** the mode line is the event's ("Super Pipe Jam  -  stats maxed"); the tips are per event (a race's, a
  trick event's, a Jam's, a Showoff's, Free Ride's: three each, one a race).
- **SERVER:** the region the hub's status names ("Alpha" on the alpha hub; the match's server name before a status,
  "Dedicated" without a hub) and this client's measured round trip to the race server (the race connection's), not
  the match's placeholder `ping_ms`. The stub's `server` is its `--region` with `--alpha` (else "Local (stub)").
- **Match found:** "Alpha server" (no placeholder ping: the ping is measured once the race connects); "Ready  -  slot
  N" and the region instead of "Race ready" and the race server's address.
- **Other "Race" strings** on the online screens: Quick Match's tile says "Race" only for a race; the Track Packs mode
  button is a race's; "Race again" is the vote's name. Left as they are.

### 35.2 SYNCING (the race server's go, pc/net/session.cpp)
- **The rule:** when the go's condition is met (every player loaded, every load not done stalled, or the deadline),
  the go is scheduled `kNetGoSyncMs` (2500 ms; `SSX3_NET_GO_SYNC` overrides, 0: none) after OL3's lead (200 ms + the
  slowest round trip, at most 1 s). None at the load cap (no rider is loaded there). Only the go's time moves: the
  intros, the barrier, the start and every deadline count from the go as before (the load cap is counted again from
  the go, OL4's rule), so the race's timeline, its determinism and the AUTO deadlines are unchanged.
- **The window's free work:** LOADSTATE keeps coming every 250 ms with its clock echoes, so more clock samples land;
  the client works the go's local time out again from each newer offset (the fastest round trip of the last 16) while
  the go is ahead (`[net] client: the go moved ... by a newer clock estimate` when it moves 1 ms or more). The GO
  message is resent every 50 ms for its first second. LOADSTATE carries each slot's round trip (protocol 13).
- **What the player sees:** every card READY (a late rider's AUTO), with its ping; a light sweeps along each card in
  start order and along the panel's segments, once a beat (1.2 s; on the panel, slices clipped to each segment's
  rectangle and slant, as PcUiSlantBox shades top to bottom and one box cannot fade along the bar); the panel says
  SYNCING with "All riders ready..." (or "<rider> on AUTO (load stalled)"). Then every screen leaves at the same
  instant.
- **A late rider** (AUTO at the go, then loaded) gets no sync phase: the go's time has passed when it loads.
- **The screen's shortest showing:** the load itself takes 0.3-0.5 s on this PC; with the sync, the screen is up about
  3 s at least, then dissolves (35.3).

### 35.3 The crossfade into the race (pc/hub/hubload.cpp, pc/net/prerace.cpp, race.cpp)
- At the go `game_load_hold` lets the loading screen leave with no fade to black (its FadeTimer set to the fade's
  end), and the race's fade from black (cGame's FadeTimer) and the intro's opening fade (cTransitionMan's alpha, hook
  `transition_alpha`) are not drawn.
- The loading screen is drawn on top of the race's first frames (`game_render_top`, `PcHubLoadRenderTop`): whole for
  250 ms once the world is drawn (no pop-in under it), then 1 -> 0 over 700 ms, on the wall clock. Logged: "the screen
  left with no fade to black", "the race's first frame drawn under the loading screen", "the crossfade done (950 ms
  after the race's first frame)".
- Render side only: the intro's ticks, the barrier and the race are unchanged (the solo loopback's 466 state hashes,
  0 bad, as before).

### 35.4 Between FINISH and the lobby: today, and the results screen (pc/hub/hubreturn.cpp)
**Today (0.2.1, measured on the loopback):** FINISH; the game's own results over the race (Multi Play Results: rank,
riders, time or score, "Quit"), until the player's Quit or 6 s; then the race fades to black (0.2 s); cPreFELoadScreen
(black, the load indicator; the front end loads in about 0.1 s here); cFELoadScreen, the front end's load screen
("data/ui/fl": on game path 2 with the results locked, the Multi Play statistics screen with two CHARPIC portraits)
fades in and out again (0.2 s each: it is up for about 0.4 s, the load screen a play test showed flash by); the
front end fades in from black on the hub's page (the lobby, or the hub).

**Now:** the game's results as before, the race's fade to black, then a pc/ui screen built like the loading screen
in place of both load screens (hooks `fe_preload_2d`, `fe_load_2d`):
- the plate "Results  -  <event>" ("Match results  -  <event>" after heats; after the user's review: the word
  appended to the plate ran into the panel); with no room before the panel, the event goes (the panel's mode line has it);
- the riders down the left in finishing order (a free ride's: the riders'), a card each: the place (orange for you,
  gold / silver / bronze numerals), the portrait, the name with YOU / AI / AUTO, the rider, and the result: a race's
  time (m:ss.cc), a trick event's points, a match's total over its heats, DNF;
- the panel: the course picture, the track, the event (and its heats), YOUR PLACE and YOUR RESULT, "Back to the
  lobby" ("Back to the hub" without a lobby) and the front end's load ("Loading the menus  -  N%", then "Ready").
It fades in over the black in 250 ms and stays at least 2.5 s and until the front end has loaded (hook `fe_load_hold`
in cLoadScreen::loseFocus: "held to 2.5 s"). Then the front-end load screen leaves with no fade to black, the front
end's fade from black is not drawn (hub_return), and the hub's page draws the results on top of its first frames
(`PcHubReturnTop`, from the lobby's and the hub's pc/ui frame) at 1 -> 0 over 700 ms. Without the hub (a
play\ssx3_online.bat race) the screen fades out with the load screen's own fade to black and the menus fade in as
before. The data is the race's own, read where its standings are logged (pc/net/race.h `PcRaceLastResults`: the
game's places and scores, a format's places and DNF, a match's totals, AUTO); nothing new on the wire. A race left
before its standings (a desync, Quit) shows the game's screens as before.

### 35.5 Checked (win32 -O2 on this PC's loopback, D3D11, 1280 x 720; frames and videos in review/ls/)
- **The solo loopback** (the race server and one rendered client, Race at Snow Jam, 60 fps): SYNCING 2.7 s, the
  crossfade done 950 ms after the race's first frame, 466 state hashes 0 bad (as before LS), the results screen
  held to 2.5 s (the front end was loaded after 0.1-0.4 s), no black frame from the loading screen into the intro.
- **hub_check** (the alpha stub, a 3-rider Slopestyle Jam at Style Mile (location 6), two HTTP-only riders on AUTO,
  `SSX3_NET_LOAD_STALL=5000`): PASS at 60 fps and uncapped. Seen: "Online  -  Slopestyle Jam", SERVER "Alpha  -  1
  ms", SYNCING with "2 riders on AUTO (load stalled)", the results screen and its crossfade into the lobby.
- **Gates:** net_selftest (Linux) PASS; the classic race identical at -O0 and -O2 (3000 ticks); the determinism audit
  (Linux -O2) 0 findings; elf_check: the asm-only build's checksum and the hybrid build byte-identical; the Linux
  -O0 / -O2, win32 -O2 and server builds link.

### 35.6 Seen during the round
- **A start-timing race (seen once, not LS's code; fixed by round HD):** one of three hub_check runs of LS desynced at
  race tick 0: the client had simulated ticks 0-1 before the server's tick-0 frame came; in a Jam the AUTO flag
  re-simulates (OM1a), and the rollback to AI tick 0 is before the ring's first point: "a rollback past the ring",
  then the bot took the slot. Round HD fixed the desync at tick 0 with a slot on AUTO, at a race's start and a heat's
  (fork ffb74ffe; LS is rebased onto it).

### 35.7 Black pictures above 60 fps: pc/ui's list one frame early, then none (fixed)
**Seen:** uncapped frame dumps showed 1-4 black pictures where the loading screen hands over to the race, and single
ones during the hold. **The cause** (not LS's screens; every pc/ui screen at fps above 60): with the render thread
(round R1), `take()` releases main as soon as it takes a tick, before the tick's first picture takes pc/ui's list
(`GfxUiFrame`). When a picture is slow (a new world's first pictures, a frame dump), main builds the next frame or two
and their `PcUiEnd` first; uipass.cpp kept only the last submitted list, so a picture showed a later frame's list and
the later frame's pictures found none: no pc/ui, black where it is all of the picture. Measured with the old pick in
a diagnostic build (uncapped, frames dumped across the hand-over): "frame 454's picture took frame 456's list", "frame
455's took 457's", then 456 and 457 had no list: both black; 10 black pictures in the run. At 60 fps (native) main
draws its own pictures: never seen.

**The fix** (host/gfx/uipass.cpp, fork commit 5): each list carries the frame it was built in (cPCGraphicsMan::
DrawFrame calls `GfxUiFrameBuilt`); a picture takes the newest list of its own frame or before, and a later frame's
list waits for its own picture (3 slots: the pacer's fence keeps main at most two frames ahead of a picture). The log
says "pc/ui: frame F's picture kept frame G's list for its own" when it happens (the first 5, then every 600th).
**Checked:** 3 of 3 uncapped loopback runs with the fix, frames dumped from the loading screen's first picture through
the crossfade: 0 black pictures (308-315 each), the held-list path taken each time (the round's review frames and video, kept
private).

## 36. HL: a closed game leaves its lobby; every rider a different character; the results' toggle (round HL, 2026-12-08)

Three of the user's alpha findings (fork issues #6, #9, #18). The PS2 build is unchanged (one host-only `PC_HOOK`
line in src/main/gamemode.cpp); offline, classic and Multi Play are unchanged. The descriptor's format is unchanged
(the AI slots' `char` values change: the determinism gates are re-run, section 36.4).

### 36.1 A closed game leaves its lobby (fork issue #6; tools/online/hub_stub.py, pc/hub/hubhttp.cpp)
**What happened:** a player who closed the game stayed in the lobby (the service never heard they left), and after a
restart could not host: the stub refused Create Lobby, Join and Quick Match with 409 ("Leave the lobby first." / "You
are already in a lobby or a search.").
- **Presence:** an account is present while its event stream (`GET /v1/events`) is open. The stub now sees a closed
  stream within about a second (a peek every second) and a game gone without a close (its PC off, its link down)
  once a keep-alive (every 10 s) goes unacknowledged for 20 s (`TCP_USER_TIMEOUT`, Linux: the alpha VPS), and marks
  the time (`seen`; any call marks it too). `presence_sweep` (every second, `--member-timeout`, default 30 s,
  0: off) removes a lobby member absent that long, counted from its stream's end or from the lobby's last race's end
  if later, and drops a Quick Match search the same way. The stub logs `lobby CODE: NAME removed: not connected for
  N s`; the host's part passes to the next member in join order (`lobby CODE: NAME hosts now`), and an empty lobby
  closes. **Never mid-race:** a lobby whose race is under way keeps every member (a dropped rider has Rejoin Race).
- **A restarted game:** the client's first sign-in of a run (the stored sign-in's renewal, or a dev sign-in) carries
  `"boot": true` (pc/hub/hubhttp.cpp; later renewals do not). The service then drops what the account was in before at
  once (its lobby, the host's part passing on, and its search), except a lobby whose race is under way with it: that
  membership stays for Rejoin Race and the rider leaves at the race's end (`Lobby.after_race`). A device-flow sign-in
  always drops it (a new game). Clients before this build send no `boot`: the time-out covers them.
- **Create, join, Quick Match:** a stale membership is cleared instead of refused (leaving the old lobby as Leave
  would), so a restarted game can always create or join.
- **The monotonic clock (round PT):** `seen`, the lobby's race end, and every other time-out of the stub (Quick
  Match's waits and AI fill, the vote, the race server's start and limit) use `time.monotonic()`. The test PC's wall
  clock stepped 7 s ahead and back every 5.5 s (its VM's time sync). The presence self-test failed 2 runs in 3: its
  waits ended early, and an absence stamped during a step ran 7 s longer. On the alpha VPS the clock is stable, but a
  step there would have cut absences short or stretched them the same way.

### 36.2 Every rider a different character (fork issue #9; hub_stub.py, pc/net/race.cpp, src/main/gamemode.cpp)
**What happened:** an AI rider rode as a human's character. **The cause:** the 2003 network race keeps only its two
players' characters out of the AI riders' shuffle (`cGMMPRaceHandler::init` -> `func_0023B0A8` shuffles 0-9 into
`iCharacters[2..9]`; `cGFEventStartState::gainFocus` gives AI rider i `iCharacters[humans + i]`), so with three or more
humans online a third human's character could come up again for an AI rider. The descriptor's AI slots said `char 4`
(a placeholder the game ignored).
- **The hub picks:** the race's AI riders get characters no human took (`assign_ai`: the free characters shuffled with
  the race's seed); the descriptor's AI slot lines carry them, the match's riders name them (`assigned`), and the
  standings fall back to them. Two humans never share one already: the stub's and the client's assignment
  (`PcHubAssign`) give each human, in ready order, the best-ranked character of theirs no one took; unchanged.
- **The game applies:** hook `race_lineup` (pc/net/race.cpp; one `PC_HOOK` line after the game's line-up in
  `cGMMPRaceHandler::init`) sets each human's entry to the descriptor's character and each AI slot's to the
  descriptor's, unless a rider before it has that one (an older descriptor's placeholder): then the game's next pick no
  rider has. A function of the descriptor and the game's seeded shuffle: the same on every machine. Logged once a race:
  `race N line-up (rider: character): ...` with the game's own picks (marked "(a human's)" where 2003's line-up would
  have repeated one), and at the barrier `race N riders at the barrier (rider: character): ...` (the riders loaded).
  No descriptor (offline, classic): the hook does nothing.

### 36.3 The results' toggle (fork issue #18; pc/hub/hublobby.cpp)
The lobby's last match (and Quick Match's results) shows each rider's own result by default, in white: a race's time
(m:ss.cc), a trick event's or a format's points (DNF as before). **Show gaps** (Circle, the prompt bar's and the
button's glyph, or the button at the card's foot, next to Back to the lobby) switches to the comparison: the leader's
own result in white, every rider behind in red with the gap (`+s.cc`, `-N pts`); the button then reads Show times /
Show scores. The choice holds for that match's results; a new match opens on the riders' own results. In the last
match's view Circle is the toggle (the host's Change track is Circle in the lobby view, as before). Free Ride's
results have no toggle. Logged `ui: lobby: results: ...`; SSX3_HUB_TEST `open:gaps` / `open:times`.

### 36.4 Checks
- **The stub:** `--self-test` OK, its new `presence_self_test` too: a closed stream seen; kept before the time-out,
  removed after it, the host's part passed on; a restarted game (boot) creates a lobby; a join from another lobby
  clears the old one; a boot before the time-out clears at once, a renewal without boot keeps the lobby; mid-race
  nobody removed, a mid-race boot kept for Rejoin Race and gone at the race's end; a search with no stream dropped;
  `assign_ai` six different riders for 1-5 humans over 58 seeds. Each issue's stage passes alone (#6's stub with no
  #9 code).
- **hub_check.sh** (this PC, win32 -O2, profile default): `--lobby --bots 1` PASS: the lobby's race, the results'
  toggle both ways (`open:gaps`, `open:times`), check_lineup (the barrier's riders 4, 0, 3, 6, 9, 1 in the client's
  and the race server's logs, the descriptor's slot lines the same), the race tables the same, no desync.
  `--exit-case`: Partner1 joins your lobby; your game exits; you are removed 21 s later (time-out 20 s), Partner1
  hosts; the game again (its stored sign-in renewed as a new game session, boot) creates a lobby.
- **#9 offline** (Linux, SSX3_RACE descriptors of 3 humans and 3 AI, scratch `lineup.sh`): with the old placeholder
  `char 4` the game's own AI picks repeat a human's (seed 1: "3 6 (a human's) 2"); the hook's riders at the barrier
  are six different characters in every run (5 runs), the hub's picks used as they are when free.
- **#18 frames:** the lobby run with `--frames 300`: the last match's card with each rider's time in white (Show
  gaps), then the gaps in red (+9.55 .. +50.40; Show times), the prompt bar's Circle entry the button's (the
  keyboard's L); crops kept private (the round's review folder).
- **The rest:** elf_check (the PS2 build and the hybrid byte-identical: the one `PC_HOOK` line is `((void)0)` there),
  classic_check identical (3000 race ticks), override_check 0 findings; no nettest or timeline gate was needed (the
  descriptor's format and pc/net's session code are unchanged; the line-up is a function of the descriptor).

## 37. TB: the track browser; one table of modes per track (round TB, 2026-12-09; fork issue #26)

The user's design (approved): the private lobby's **Change track** sheet (section 28's event chips and tiles, HL2's
fixes) becomes a track browser, and what each track offers comes from one table. The PS2 build is unchanged (no src/
line); offline, classic and Quick Match are unchanged; the race descriptor's format is unchanged (the server's own
course check, pc/net/format.cpp `CourseRuns`, too).

### 37.1 The track table (pc/hub/hubtracks.cpp; tools/online/ssx3hub/courses.py `COURSES`)
- **One row per SSX 3 track** a private lobby offers: `{location, type, peak, modes, title}` (`PcHubCourse`;
  `title` 0: the game's location name). The **types** (`PcHubTrackType`, the browser's order): Race, Slopestyle, Big
  Air, Super Pipe, Backcountry, Marathon. The **modes** (`PcHubMode`): Race, Jam, Showoff, Free Ride (a bit each).
  `kTypes` says which event each mode runs on a track of that type (Jam and Showoff are one trick event's two
  formats) and the type's default mode:

  | Type (locations) | Race | Jam | Showoff | Free Ride | Default |
  |---|---|---|---|---|---|
  | Race (0-4) | Race | | | Free Ride (round FC) | Race |
  | Slopestyle (5-7), Big Air (8-10), Super Pipe (11-13) | | its event, Jam | its event, Showoff | Free Ride | Jam |
  | Backcountry (14-16) | Race | Backcountry, Jam | Backcountry, Showoff | Free Ride | Free Ride |
  | Marathon | (round MR) | | | | |

- The peaks from the game's location table (`cBELibrary_locationDB`, segmentID): Snow Jam, Metro-City, R&B, Crow's
  Nest, The Junction, Happiness on Peak 1; Ruthless Ridge, Intimidator, Style Mile, Launch Time, Schizophrenia,
  Ruthless on Peak 2; Gravitude, Kick Doubt, Much-2-Much, Perpendiculous, The Throne on Peak 3. A Marathon run sits
  under the peak it starts on (All Peaks under Peak 3).
- **A row with no modes is not listed** (hidden, not greyed). Track Packs tracks have no rows: their tabs say
  "TAB's tracks can't be played online yet." (they were greyed tiles).
- **Who reads it:** the browser and the Rules' Mode row (pc/hub/hublobby.cpp), the track's event
  (`PcHubTrackEvent`, pc/hub/hubrules.cpp: the event of the track's mode class on its row's type, else the row's first
  mode's), the test presets (`loc=`, `mode=`), and the service's twin (`COURSES`, `TYPE_EVENTS`, `TYPE_DEFAULT`: the
  same rows in the same order; `hub_stub.py --self-test` parses hubtracks.cpp and compares, row by row).
- **Rounds FC (#27) and MR (#24)** add rows and modes without touching the browser. FC landed first: TB's rebase set
  `kFreeRide` on every course's row (both tables), and the client's Free Ride rules follow FC's service on a course
  (start -1, the gate; finish zones on: the rules sheet's Start point and Finish zones rows are fixed there; round FZ,
  fork issue #80: the Finish zones row is the host's on every course, MODES_ONLINE.md 26). MR adds
  the Marathon rows and `kTypes`' Marathon events (plus a new event's `PcHubEventKind`, `EVENT_CODES` and
  `CourseRuns`).
- **On the wire:** a lobby track gains `"type"` (the type's key: race, slopestyle, bigair, superpipe, backcountry,
  marathon): a row is (location, type), so a Marathon row can share a location with a Backcountry one. A track without
  `type` (an older client, a stored hub.txt) takes its location's first row; `lobby_track_type KEY` in hub.txt. The
  track's `mode` keeps its meaning (the game's `PcPackMode`: race 0, free ride 4, a trick event otherwise; the event
  is the type's for that class).

### 37.2 The browser (pc/hub/hublobby.cpp `sheet`; the host's Change track or Circle)
- **Game tabs** on L1 / R1 (the keys U / O; a click): SSX 3, SSX (2000), SSX Tricky, Custom; it opens on the lobby's.
- **One filter row:** `Peak < All >` (All, Peak 1-3; SSX 3 only) and `Mode < All >` (All, Race, Jam, Showoff, Free
  Ride); left / right (or Cross, a click) switch one; both on All each time the browser opens.
- **The grid:** the rows that pass the filters, grouped under headings by type in the table's order (the peaks' order
  inside); a group that fits beside the one before shares its line (at 4:3: Race | Slopestyle, Big Air | Super Pipe,
  Backcountry). Cards 140 x 184: the course's picture (128 x 128 thumbnails made once into the UI atlas's free top rows,
  `PcUiCourseThumb`), the name (shrunk to fit: "Perpendiculous"), the green type label; the lobby's track carries a
  NOW badge and has the focus when the browser opens. Lines that do not fit scroll whole, following the focus ("More
  above" / "More below"; cards out of view take no pointer: `kPcUiNoPointer`). The help line names the track, its
  peak and its modes ("Happiness, Peak 1: Race, Jam, Showoff, Free Ride.").
- **A pick** with the Mode filter on All opens the mode pop-out (37.3). **With the Mode filter set** there is no
  pop-out: the pick plays that mode at once ("Crow's Nest  -  Big Air Jam"); a mode the lobby can't play greys every
  card, its reason on the help line ("Showoff is 1v1: this lobby has 3 riders.").
- **What a pick sends:** the row's track in that mode (`PcHubCourseTrack`); a new event takes its default rules
  (section 25), the same event with another mode keeps the host's rules with the mode's format and contact (Jam off,
  Showoff on). The toast "TRACK  -  MODE" and the log `ui: lobby: track TRACK, EVENT, mode MODE (FROM); rules: ...`.
- **The prompt bar:** Cross "Pick", Circle "Close" (the keyboard's prompts: K, L; the tabs U, O). Circle, Triangle
  and Escape all close it.

- **Round FE3 (tracks/FE.md 7):** the browser's pieces (the grid's layout, scrolling, headings and hints, the card,
  the filter, the tab strip, the pop-out's frame and buttons) moved to pc/ui/uibrowser.h / .cpp, shared with the
  Track Packs event menu. The browser's frames are the same as before (FE.md 7.1: the SSX 3 cards, the tabs, the
  filters and the pop-out; only the rider scene and the snow behind the sheet move between the runs).

### 37.3 The mode pop-out
A panel grows out of the picked card (180 ms) beside it (left when there is no room right, up when it would leave
the sheet): the track's name, "TYPE  -  Peak N", and a button per mode the table offers ("Race", "Backcountry Jam",
"Big Air Showoff", "Free Ride"; as wide as the longest). The focus starts on the lobby's mode when the track has it,
else the first playable one. A mode the lobby can't play is greyed, its reason on the help line; picking it says so
(toast, `ui: lobby: the mode pop-out: MODE refused: ...`). Circle, Escape or Triangle closes it back to the grid
(prompt Circle "Tracks"). Logged `ui: lobby: the mode pop-out: TRACK` / `... closed`.

### 37.4 The Rules' Mode row
The rules sheet's first row is now **Mode** (it was Format: Jam / Showoff): left / right step through the modes the
table offers on the lobby's track, passing a mode the lobby can't play (its reason toasted); fixed when the track has
one mode. A mode of another event (a backcountry's Race to Jam) changes the track's event and takes its defaults, as
the browser's pick does (logged `(the Rules' Mode row)`). Free Ride's **Location** row steps through the table's rows
that offer Free Ride. The race card follows the sheet's track; a refused change (409) puts the sheet back on the
lobby's settings.

### 37.5 The service (tools/online/hub_stub.py)
- `clean_track`: a known `type` or 400; a track without one takes its location's first row's type and mode.
- `track_problem` (strict rows): "TITLE is not a TYPE track online." / "Location N is not an online course."; an event
  the row does not offer: "X doesn't run on TITLE: it is a TYPE course (MODES)."; `mode_problem`: the lobby's mode
  (from the event and the format) must be one of the row's ("Showoff doesn't run on R&B.").
- The settings log line names the track's type and mode and the descriptor's codes: `lobby CODE: Big Air at 8 (bigair
  jam: mode 2, event 3); rules: ...` (hub_check compares them, 37.6).
- Presets and SSX3_HUB_TEST `rules:` take `mode=race|jam|showoff|freeride` (`loc=14/mode=jam`); `loc=` alone takes the
  row's default mode (so `loc=14..16` stays Free Ride); a mode the row does not offer is refused.

### 37.6 Tests
- **SSX3_HUB_TEST** `press:ACTION` (confirm, back, alt, option, tabprev, tabnext, up, down, left, right, view): the
  pad's or the keys' press of a pc/ui action on the screen showing; with `focus:ID` (cards `cROW`, the table's row;
  filters `fpk` / `fmd`; the pop-out's `pmN`, N the mode 0-3; the rules rows `ruN`) the browser runs as a pad would.
- **hub_check.sh** `--browse STEPS` (with `--lobby` or `--humans 3-6`; "/"-separated) runs the host's steps after
  create, before ready. `check_rules` now also checks each race's track and mode: the descriptor's location, mode and
  event are the stub's last settings line's before that start, on every member's race.
- **The stub's `--self-test`:** `tracks_self_test` (the client's table and the stub's agree: rows, types' order,
  events per mode, defaults, names, unique (location, type)); `auth_self_test`'s TB block: every row x mode taken iff
  offered, with its event and lobby mode; a type mismatch 409, an unknown type 400, no type the location's row; a
  Jam-only row refuses Showoff; the presets (`loc=5/mode=showoff`, `loc=14/mode=jam`, `loc=14`, `loc=10`) and the
  refusals (`loc=0/mode=freeride`, `loc=5/mode=race`, an unknown mode).

### 37.7 Checks
- **The stub:** `--self-test` OK (with round FC's checks: its course Free Ride through the table's rows),
  `tracks_self_test` OK (17 rows, 6 types); `hub_fuzz.py --n 3000` OK (no 500, no hang, no traceback).
- **Lobby runs** (Linux -O2, the software renderer; this PC's WSL interop was down, so hub_check.sh, which is
  Windows-only, is queued for main): a private lobby, the host a game client and two HTTP-only members
  (hub_bots.py), the race on this PC's two game processes (the client and the race server). The host's steps, as a
  pad: the browser on All / All, SSX (2000)'s tab and back, Peak 1-3, Mode Race / Jam / Showoff / Free Ride,
  Happiness's pop-out (Race in focus) closed with Triangle, Launch Time's pop-out to Big Air Showoff, the Rules' Mode
  row one step on; then with three riders: the Showoff filter (every card greyed, the reason on the help line), Style
  Mile's pop-out (Showoff greyed; before FC's rows, picking it refused with "Showoff is 1v1: this lobby has 3
  riders."), closed with Circle, the Jam filter and Crow's Nest: Big Air Jam at once; ready, start. Pass in each run:
  the race's descriptor `location 8; path 2; mode 2; event 3; humans 3; format jam` equals the stub's last settings
  line (check_rules: the lobby's track and mode in the descriptor), the client's race took it, the race ran to the
  results and back, no desync. On the tree rebased on round FC the Mode row stepped Showoff to Free Ride (the next
  mode Launch Time offers) and Style Mile's pop-out opened on Free Ride, the lobby's mode. A further run with
  keyboard prompts (`button_prompts = keyboard`: U / O tabs, K Pick, L Close).
- **Frames** (640 x 448 software frames, kept private: the round's review folder): the grid on All / All (pad and
  keyboard prompts), SSX (2000)'s tab, Peak 1 and 3, each Mode filter, the pop-out (pad and keyboard), the Showoff
  filter and the pop-out's greyed Showoff with three riders, the Rules' Mode row (Showoff, then Jam), and after FC's
  rows the Free Ride filter (every track) and the trick courses' pop-outs with Free Ride. The 1920 x 1080 crops
  (D3D11) come with main's Windows hub_check run (`--frames`).
- **Builds:** the Linux host (-O2) and win32 (-O2) link; elf_check (the PS2 build and the hybrid byte-identical: no
  src/ change in TB); fmt_check 0 SHORT.

## 38. PM: no Contact for Jam; the rule AI riders; End Match (round PM, 2026-12-09; fork issues #50, #49, #45)

- **No Contact for a Jam (#50).** A Jam's riders are always ghosts (MODES_ONLINE.md section 13), so its Contact rule
  could only mislead. The Rules sheet (pc/hub/hublobby.cpp) shows the Contact row only where it applies
  (`PcHubRulesHaveContact`: Race, Showoff; not Jam, not Free Ride); the client's rules (`PcHubRulesFit`) and the
  stub's (`rules_fit`) force contact 0 for a Jam; the stub's descriptor rules lines carry no contact line for a Jam;
  the race server refuses a Jam descriptor with contact 1 (pc/net/match.cpp `PcNetMatchCheck`). The rules' text: a
  Jam reads "2-6 riders - ghosts".
- **AI riders (#49).** A race lobby's new rule (`PcHubRules::ai`, on by default; settings JSON `"ai"`): on, AI riders
  fill the open slots at the start (six riders race, as before); off, the open slots stay empty (the descriptor's
  `ai 0`, `riders` = the humans). Only races take AI riders (`PcHubEventTakesAi`); the trick events never had any. The
  Rules sheet's row "AI riders" (On / Off, with its help line), the race card's slot text and the lobby's open-slot
  rows follow it; the hub stub fits it (`rules_fit`: 0 for every event but race; presets and `--rules` take `ai=`),
  logs it ("rules: ...; AI riders on|off") and sets the descriptor's ai count from it (and from the lobby's empty
  slots, as before). hub_check's rules check compares the stub's "AI riders" with the descriptor's `ai` (on: 6 -
  humans; off: 0). SSX3_HUB_TEST's `rules:` takes `ai=0|1`. The lobby settings page's older row "Empty Slots" (AI
  riders / Empty: the lobby's `empty_slots`, which the stub still honours) did the same lobby-wide; it is gone, so the
  rule is the one control (pc/hub/hubpages.cpp; the lobby's "Open slots" line follows the rule). *Round HUI (fork
  issue #83, section 49.1): off by default on the backcountry's Race; the host's choice holds for the lobby.*
- **End Match (#45).** The private lobby host's pause menu row reads "End Match" (the other rows' case: Return,
  Options, Quit), not "END MATCH". Its PDA icon was Quit's hexagon (option 13 shares hexicon with option 5 in
  gMenuItemIcons), so the one hexagon group went to Quit's row and End Match's row had none; option 13 now uses
  Restart's U-turn arrow (rstarticon: back, here to the lobby), which no online pause menu shows. The other unused
  icons, side by side with SSX3_PAUSE_ROWS=1,0,10,11,12,3,5: transporticon (arrows three ways), sessionicon (an S),
  mapicon (peaks), messicon (an envelope); radioicon is Audio's headphones. The row's help line (the game's
  kT_CMNQuitToOnline, the PC's text in pc/text.cpp): "End the match for every rider." Test switches (pc/net/pause.cpp):
  `SSX3_PAUSE_ROWS=a,b,...` gives the pause menu these option ids; `SSX3_PAUSE_DOWN=N` presses DOWN N times after
  `SSX3_PAUSE_AT`'s START.
- **Tests:** hub_stub --self-test (new checks: a Jam's contact is always off and its lines have no contact line; AI
  riders a race's only; a Race with AI riders off: `ai 0`, `riders 2`); the frames of the menus (the software back
  end, a Linux loopback): the unused icons side by side, the host's menu (Return, Options, End Match, Quit) with the
  U-turn on End Match's row, and End Match focused with its help line. The client's Rules sheet with the AI riders row
  and without Jam's Contact row: left to main's Windows hub_check run (`--frames`).

## 39. LB1: the leaderboards' records, the API v1 and the results' badges (round LB1, 2026-12-10; fork issue #20)

The global leaderboards' foundation (LEADERBOARDS.md: the design, the user's decisions in section 8, the API v1 a
website builds against in section 9, the build in section 10). In short:

### 39.1 The hub (tools/online/hub_stub.py)
- **The records file** (`--records`, default `results.db` beside `--state`; in memory without it): SQLite through
  Python's own `sqlite3`, WAL. Every race (`races`), every rider of it, AI and DNF too (`race_riders`), every heat
  (`race_heats`), and every eligible human run (`runs`) on its board (`<event>-<location code>`, 26 of them from the
  track table) and epoch (`--records-epoch`, default `alpha`). Each account's best per board and epoch is the view
  `bests`. Moderation fields on each run (removed_at / _by / _reason) and a `mod_log`.
- **When:** a match's heat at the heat's end (the server's "[match] heat H of N over" line, read each second while the
  race runs; AUTO from the heat's finish crossings), a single heat at the race's end, the race's riders and heats at
  its end; all before race.results goes out.
- **Eligible** (LEADERBOARDS.md section 2): the server's result, a human, finished, the player at the finish (not
  AUTO), the event's default rules (contact, a race's open slots filled with AI), a value above 0; not Showoff, Free
  Ride, Track Packs (A7) or a test race.
- **The reads:** `GET /v1/records`, `GET /v1/records/{board}?epoch=&limit=&offset=|page=&around=me`, `GET
  /v1/me/records` (`Handler.records_call`, outside the hub's LOCK): public without sign-in except around=me and
  /v1/me/records; no account or Discord id in any reply; the current rider name ("Deleted rider" for a deleted
  account); ETag and `Cache-Control: public, max-age=60` (signed in: private, no-store).
- **Ops:** the admin's `records` command (boards, the admin read with removed runs, remove / restore a run or an
  account's runs on a board or all, the log, `backup`); `--records-dump [BOARD]` offline. ssx3-ops backup tars the
  hub's consistent copy (OPS.md (private notes) section 6).

### 39.2 race.results (L2)
On each human's row whose run went on the board: `best`, `rank`, `new_best`; on the results: `board` ({id, kind,
epoch}). The stub logs "race N: records: NAME #R[ NEW BEST], ..." and, per heat, "race N: records: heat H: K run(s)
on BOARD (of M human(s))", or why a race has no board ("records: no board (Showoff ...)").

### 39.3 The game (pc/hub)
`PcHubStanding` gains `boardRank`, `boardBest`, `newBest` (hubhttp.cpp reads them; absent: 0 / -1 / false). The
client logs them on race.results' rider lines ("(board #2, best 116666, NEW BEST)"). The lobby's Last match card
(hublobby.cpp `lastRace`) draws them on the rider's row, in the hub's badge style (`PcHubUiBadge`, as YOU / AI / AUTO)
where AUTO sits, right-aligned before the time: "#N" (the muted blue, gold `#F5C83C` for 1-3) and a lime "New best"
to its left. The fake back end (hubfake.cpp) puts both on your row.

### 39.4 Checks (round LB1)
- **The stub:** `--self-test` OK, with `records_self_test` (LEADERBOARDS.md 10.5). The presence self-test is
  timing-sensitive on a loaded PC: it failed now and then before this round too (the unchanged stub's run, the same
  checks); it passes on a quiet run.
- **A Linux hub race** (-O2, the null back ends; the stub with `--state`, so results.db beside it): one client signs
  in, creates a lobby and starts it alone (5 AI riders) on Snow Jam, rides hub_check's forward ride to the finish
  (4:03.03, sixth); the stub: "records: heat 1: 1 run(s) on race-ara1 (of 1 human(s))", "records: lbtest #1 NEW
  BEST"; the client's race.results line "(board #1, best 243033, NEW BEST)"; `GET /v1/records/race-ara1` read back
  (200, `Cache-Control: public, max-age=60`, an ETag; the row: rank 1, the name, Zoe, 243033, the build, the run key;
  no account id), `GET /v1/records` (26 boards, race-ara1 1 entry, the epoch alpha); results.db: 1 race, 6 riders
  (5 AI), 6 heat rows, 1 run; `--records-dump` after the stub's exit; hub_check's `check_records` on its files: ok.
- **The Windows check:** `hub_check.sh --profile pc --humans 3 --frames 120` (-O2 win32; the lobby of three, 3 AI
  riders, Snow Jam): PASS, every milestone, 3 exits 0, the race tables equal on every machine; the stub: "records:
  heat 1: 3 run(s) on race-ara1 (of 3 human(s))", "Partner1 #1 NEW BEST, hcyou #2 NEW BEST, Partner2 #3 NEW BEST";
  `check_records`: "race-ara1 read back through the API v1: Partner1 #1 new best (now #1), hcyou #2 new best (now
  #2), Partner2 #3 new best (now #3)". The frame of the Last match card (2560x1369, frame 19320): each human's row
  carries a lime "New best" and a gold "#1" / "#2" / "#3" before the time, right-aligned on one edge, the AI rows
  their "AI"; the names and characters clear of them (a 12-character name and the longest character still clear
  a score's width).
- **The fuzz:** hub_fuzz.py now sends the records' paths too (bad paging, epoch and around queries): 3,000 calls,
  seed 20, OK (no 500, no hang, no traceback).
- **The gates:** classic race identical at -O0 and -O2 (3,000 ticks); fmt_check 0 SHORT; override_check 0
  findings; trap_check 0; odr_check 4 (the baseline's 4); pun_check 91 283 55 0 1 (the baseline); net_selftest
  PASSED; elf_check: the retail checksum and the hybrid build byte-identical; the win32 build links.

## 40. LB2: the website's internal API (round LB2, 2026-12-10; fork issue #20; WEB.md 3.5 H2-H6)

The hub's API for the website's server (WEB.md 3.5; the web's constraints, "Agreed for LB2", are built as agreed). JSON
over HTTP on a Unix socket; the website's own container calls it, Caddy never routes it. This section is the contract:
the website writes `web/contracts/internal-api.json` (OpenAPI 3.1) from it, and a change to a shape is a change here
first. The game's `/v1` is unchanged, except that every records row now carries `deleted` (LEADERBOARDS.md 9.1).

The code: tools/online/hub_stub.py, the section "round LB2" (`internal_route`, `internal_reads`, `internal_writes`,
`InternalHandler`, `InternalServer`, `internal_start`, `records_fixture`, `internal_self_test`), the Records methods
under "round LB2", and the shared rules it calls (below, 40.8).

### 40.1 Running it
| Option | What |
|---|---|
| `--internal-sock PATH` | serve the API on the Unix socket PATH. Without it the API is off (the default). On the alpha VPS (start-hub, when hub.env sets `SSX3_INTERNAL_SOCK`): `/web/sock/internal.sock` in the container, `/srv/ssx3/web/sock/internal.sock` on the box. `--exe` may then be left out: a hub that runs no races (tests; a race start is `503 no_server`) |
| `--internal-secret FILE\|-` | the bearer secret: the `SSX3_INTERNAL_SECRET=VALUE` line of NAME=value lines (blank lines and `#` comments skipped; one pair of quotes around VALUE stripped) in FILE, or on the standard input (`-`, the default). The standard input is read once, to its end (10 s at most, 64 KB), and shared with `--discord-env -`: on the alpha VPS both come from `/etc/ssx3/discord.env` (the unit's `StandardInput=file:`). The hub never reads the secret from its environment: an `SSX3_INTERNAL_SECRET` there is removed at start (logged), so no race server inherits it |
| `--internal-writes` | the writes (40.5) run. Without it every write is `403 writes_off` and `/i/v1/status` says `"internal_writes": false`. Round P12: start-hub passes it only when hub.env says `SSX3_INTERNAL_WRITES=1` (off by default; D-WEB9: on when the user and the website decide, the race servers sandboxed: OPS.md (private notes) 14-15) |
| `--internal-uid UID` | round P12b: answer only these peers (repeatable; SO_PEERCRED, checked right after the accept, before a thread or one of the 16 slots: another uid's connection is closed at once, logged at most once a minute with the count). Without it any uid the socket's mode lets in (the CI fixture's form). On the alpha VPS start-hub passes it when hub.env sets `SSX3_WEB_UID` (the website's user, ssx3web): a race server (uid ssx3) can then neither call the API nor hold its connections; the bearer stays the second check |
| `--fixture DIR` | write the website's test data (40.7) and exit |
| `--port 0` | the public API on a free loopback port (the tests'; one `--bind` address) |

- **The socket:** made with umask 0117 and chmod 0660 after the bind, so its group is its folder's (setgid `sock/`,
  group `ssx3web` on the box: OPS.md (private notes) section 14). A socket already at PATH (a hub's before) is removed first; any other
  kind of file there leaves the API off. Removed at the hub's exit.
- **The API stays off**, with one log line ("internal API: off (WHY)"), when: no `--internal-sock`; no secret, or one
  shorter than 32 characters or not printable ASCII (`openssl rand -hex 32` gives 64); a file in the socket's way; the
  bind fails; Windows (Python has no Unix sockets there). Never a default secret. On: "internal API: PATH (0660, group
  G); writes ON|off".
- **Its own server** (`InternalServer`: `socketserver.ThreadingMixIn` + `UnixStreamServer`, daemon threads): a thread
  per connection, at most 16 at once (a 17th is closed at once; with `--internal-uid` another uid's before it takes a
  slot); not the public API's connection cap (`--max-conns`) or
  its rate limits. A request is read to its end (10 s time-out per read) before the hub's lock is taken, and its reply
  is written after the lock is released. Replies are HTTP/1.0 with `Connection: close` (one request per connection).
  `Host` is ignored.

### 40.2 Auth, the writes' headers, the order of checks
Every request, in this order:
1. **`Authorization: Bearer <secret>`** (compared with `hmac.compare_digest`). Missing, another scheme, or wrong: `401
   {"error": "unauthorized", "message": "The internal API needs its bearer secret."}`, the same reply for all.
2. **The body:** `Transfer-Encoding` (chunked): `411 bad_request`; a `Content-Length` that is not a whole number >= 0:
   `400 bad_request`; over 64 KiB (65,536 bytes): `413 too_large`; a short body: the connection is closed. A non-empty
   body must be a JSON object (`400 bad_request`), on a GET too (where it is otherwise ignored).
3. **A write** (any method other than GET):
   - writes off: `403 writes_off`;
   - `X-Actor` or `X-Reason` missing (or empty): `400 actor_required`;
   - `X-Actor` not 1-12 ASCII digits (a hub account id: the website's signed-in admin or owner): `400 bad_request`;
   - `X-Reason` not percent-encoded UTF-8 (the header ASCII, `%XX` decoding to valid UTF-8; `+` is a plus), or once
     decoded not 1-200 characters, all spaces, or with a control character (Unicode category Cc): `400 bad_request`;
   - `X-Request-Id` (optional) present but not 1-64 of `A-Z a-z 0-9 -`: `400 bad_request`.
4. **The call:** no such path and method: `404 not_found` (with writes on and valid headers; with writes off any non-GET
   is step 3's 403). Then the call's own checks (40.5).

The hub checks the caller (the secret) only: whether the actor may do a thing (owner, moderator, admin) is the website's
decision. Each write logs one line: `internal: METHOD PATH: WHAT; actor ACTOR[, request ID], reason 'REASON'` (the
reason decoded, as a Python repr). No log line holds the secret, a token or an invite's code.

### 40.3 Conventions
- LEADERBOARDS.md 9.1's: UTF-8 JSON, `Content-Type: application/json`; times ISO 8601 in UTC to the second
  (`"2026-12-10T15:20:31Z"`) or `null`; every error `{"error": WORD, "message": TEXT}` (TEXT for people), some with more
  fields (40.6).
- **Path segments** are percent-decoded (`/i/v1/invites/friend%201`). **Unknown query parameters** are ignored. **An
  unknown field in a request body** is `400 bad_request`; a field of the wrong JSON type too (a boolean is not a
  number). The website ignores unknown fields in replies, so a field the hub adds needs no new version.
- **Account ids** are integers (JSON numbers); **Discord ids** are strings of digits.
- **Caching:** the records' reads and `GET /i/v1/races/{run_key}` carry `ETag` (strong, quoted: the first 32 hex digits
  of SHA-256 over the reply's JSON with sorted keys, the same as `/v1`'s) and `Cache-Control: no-cache`; `If-None-Match`
  with that tag (a comma-separated list is fine) gives `304` with no body. Every other reply, errors included:
  `Cache-Control: no-store`.
- **Keyset lists** (accounts, races, runs, the moderation log, crash reports): `{"items": [...], "next": STRING|null}`;
  the next page is `after=<next>` with the same filters. `next` is opaque (base64url JSON of the last item's sort key);
  a malformed one is `400 bad_request`. `limit`: 1-100, default 50 (else `400 bad_request`).
- **Idempotent writes:** a write whose result already holds answers `200` with `"changed": false` and the object's state
  (banning a banned account, restoring a restored run, the same name again, ending a race that has ended).

### 40.4 The objects
**Account** (`account_json`):

| Field | Type | Meaning |
|---|---|---|
| `id` | int | the hub account id |
| `name` | string | the rider name (`""`: none chosen yet) |
| `name_set` | bool | a name was chosen |
| `provider` | string | `discord` (the alpha), `email`, `dev` (a test name) |
| `created_at` | time | the account's creation |
| `invite` | string | the note of the invite it used (`""`: none) |
| `banned`, `ban_reason` | bool, string | banned, and why (`""`) |
| `lobby` | string\|null | the lobby code it is in |
| `racing` | bool | in a race under way |
| `signed_in` | bool | its game holds the event stream now (online) |
| `build`, `build_label` | string | the build its game last called with, and as the game shows it (`""`) |
| `name_changed_at` | time\|null | its last rename (null: never renamed since the cooldown began) |
| `name_cooldown_until` | time\|null | when it may rename again (null: now) |
| `families` | list | (one account's read, and the export) its devices' sign-ins: `{id, device, created_at, last_used_at, expires_at}`, oldest first: never a token or a hash |
| `discord_id`, `discord_name` | string | **only** in the account list and the export |

**Track** (a recorded race's): `{pack, location, code, title, type, peak}`: `pack` -1 for SSX 3's own (a Track Pack: its
number, `code` `""`), `location` (SSX 3's 0-16), `code` (`ARA1` .. `EBC3`), `title` ("Snow Jam"), `type` (the course's:
`race`, `slopestyle`, `bigair`, `superpipe`, `backcountry`, `marathon`; `""`), `peak` (1-3, or null).

**Race** (the races table; `race_json`):

| Field | Type | Meaning |
|---|---|---|
| `run_key` | string | the race's id: its run folder `race<N>_<port>_<start YYYYmmdd-HHMMSS>` |
| `started_at`, `ended_at` | time | |
| `outcome` | string | `finished`, `ended` (by the host), `crashed`, `called_off`, `failed`, `lost` (the hub stopped during it) |
| `track` | Track | |
| `event`, `event_name` | string | `race` "Race", `slopestyle` "Slopestyle", `bigair` "Big Air", `superpipe` "Super Pipe", `freeride` "Free Ride", `bcjam` "Backcountry", `peakrace` "Marathon Race", `peakjam` "Marathon" |
| `format` | string | `jam`, `showoff`, `""` |
| `from_lobby` | bool | a lobby's race (else Quick Match) |
| `humans`, `ai`, `heats` | int | riders, AI riders, heats run |
| `build`, `build_label` | string | the race server's build |
| `epoch` | string | the records' epoch it went in |
| `board` | string\|null | its board (null: none; `board_why` says why in one race's read) |
| `riders` | list | **RaceRider**s, slot order, AI and DNF too |
| `rules`, `board_why` | object, string | (one race's read only) the race's rules; why it has no board (`""`) |

**RaceRider:** `slot` (0-5), `ai` (bool), `name` (the account's name now, through the records' one rule: "Deleted rider"
for a deleted account; "AI rider" for AI), `name_at_time` (the name it raced under; "Deleted rider" for a deleted
account), `deleted` (bool), `character` (0-9), `character_name`, `place`, `finished`, `dnf`, `auto` (the bot rode its
finish), `time_ms` (-1: none), `score` (-1: none), `match_total` (a match's total, or null). One race's read adds
`heats` (`{heat, place, value, dnf, auto}`) and `runs` (its runs on the board: `{run_id, heat, value}`, removed ones
left out).

**LiveRace** (`/i/v1/races/live`): `id` (the hub's race number), `run_key`, `port`, `state` (`allocating`, `loading`,
`racing`, `done`), `started_at`, `event`, `event_name`, `format`, `track` (`{pack, location, title, code}`), `riders`
(the humans: `{slot, id, name}`), `ai`, `lobby` (code or null), `board`, `ended_by_host`.

**Run** (the moderation's; `run_admin_json`): LEADERBOARDS.md 9.3's row (`rank` null; round LE: its `format`, section
44), plus `account_id`,
`name_at_time`, `removed` (null, or `{at, by, reason}`), `board`, `board_name`, `kind` (`time_ms`, `score`), `best` (it
is the account's best on its board now) and `rank` (that best's rank; null when not `best`).

**ModEntry:** `id`, `at`, `actor` (the X-Actor, or `ops` for the admin socket), `action` (`remove`, `restore`), `target`
("run 41", "account 7, board race-ara1", "account 7, every board"), `reason`, `runs` (changed), and the target as
fields: `run_id`, `account_id`, `board` (`"all"` for every board), each null when not in the target.

**Crash:** `id` (`YYYYmmdd-HHMMSS_acc<id>_<n>`), `account_id`, `name`, `deleted`, `received_at`, `size` (bytes), `kind`
(`crash`, ...), `build`; one report's read adds `text` (the whole report, UTF-8).

**Invite:** `note`, `created_at`, `used` (bool), `used_at` (null), `used_by` (null, or `{id, name, deleted}`). Never a
code, except once in the reply that makes it.

### 40.5 The calls (all under `/i/v1`)
Reads (GET):

| Call | Query | Reply |
|---|---|---|
| `/status` | | `{status (the /v1/status payload), internal_writes, alpha, builds [{id, label}], builds_any, data [hash], maintenance {on, message}, max_races (0: none), races_live, accounts, signed_in, lobbies, searching, invites_unused, records {on, epoch}, crash_reports (bool), started_at (the API's start), uptime_s}` |
| `/accounts` | `query` (a substring of the rider or Discord name, any case, or an exact account or Discord id; 64 characters), `after`, `limit` | `{items: [Account with discord_id, discord_name], next}`, by id |
| `/accounts/{id}` | | `{account: Account with families}`; `400` not digits, `404` none |
| `/accounts/by-discord/{discord_id}` | | `{status: "ok"\|"banned", id}`, or `{status: "banned"}` (a banned Discord id with no account) or `{status: "none"}`; `banned`: the account is banned or its Discord id is. Always 200 (`400`: not 1-25 digits) |
| `/accounts/by-name/{name}` | | `{status: "ok"\|"banned", id, name}` (`name` the canonical spelling) or `{status: "none"}`. The name-taken check's match (case-insensitive, the whole name); a deleted account is `none`. Always 200 |
| `/names/{name}` | `account` (optional: the account renaming; then the cooldown and the test-name rule apply) | `{name, status, message, suggestions?, until?}`: `status` `free`, `taken` (+`suggestions`: 3 free names), `reserved`, `invalid`, `cooldown` (+`until`), `not_allowed` (a test account). The same check as `/v1/names` and `PUT /v1/me/name` (H3). Always 200 (`404`: no such `account`) |
| `/accounts/{id}/records` | `epoch` | `/v1/me/records`' reply for that account (`bests_json`), ETag. An account with no runs (or none): `"bests": []` |
| `/accounts/{id}/export` | | `{export: {generated_at, account (Account with families, discord_id, discord_name, riders, looks), invite ({note, used_at} or null), runs [{run_id, board, board_name, epoch, value, kind, character, name_at_time, at, run_key, heat, build, removed: null\|{at, reason}}], races [RaceRider + {run_key, started_at, outcome, event, track}], crash_reports [Crash with text]}}` |
| `/invites` | | `{items: [Invite]}`, oldest first (not paged) |
| `/races/live` | | `{items: [LiveRace]}` |
| `/races` | `account`, `track` (a location code, any case), `event`, `outcome` (`results`: finished and ended, the default; `all`: any but under way), `after`, `limit` | `{items: [Race], next}`, newest first (`started_at`, then `run_key`) |
| `/races/{run_key}` | | `{race: Race with rules, board_why, riders' heats and runs}`, ETag; `404` none |
| `/records` | `epoch`, `top` (round WLB: 1-3) | `/v1/records`' reply, the same function, ETag; with `top`, each board's first rows (LEADERBOARDS.md 9.2) |
| `/records/{board}` | `epoch`, `limit` (1-50, 25), `offset` or `page`, `around` (an account id: `around`, the rows around its row), `viewer` (an account id: its rows `you`, and `viewer_row`) | `/v1/records/{board}`'s reply, the same function and paging, ETag |
| `/runs` | `account`, `board`, `epoch`, `removed` (`true`: removed only; `false`: none removed), `after`, `limit` | `{items: [Run], next}`, newest first (by run id) |
| `/runs/log` | `after`, `limit` | `{items: [ModEntry], next}`, newest first |
| `/runs/{run_id}` | | `{run: Run}`; `404` none |
| `/crashes` | `after`, `limit` | `{items: [Crash], next}`, newest first; `404` when the hub keeps no crash reports |
| `/crashes/{id}` | | `{crash: Crash with text}`; `404` none (or a malformed id) |
| `/replays/{code}` | | Round RP2 (61): `{replay: ReplayAdmin}` in any state (`saving`, `ready`, `removed`), its saves' count, `kept`, `plays` on the current release and every release check; `404` unknown or malformed |

Writes (need `--internal-writes`, `X-Actor`, `X-Reason`; each returns the new state and `changed`):

| Call | Body | Reply | Errors |
|---|---|---|---|
| `PUT /accounts/{id}/name` | `{name, force?}` (`force`: an admin's rename, no cooldown check, and it starts none) | `{account, changed}` (the same name: `changed` false) | `400 invalid`; `409 reserved`, `409 taken` (+`suggestions`), `409 cooldown` (+`until`), `409 not_allowed` (a test account); `404` |
| `POST /accounts/{id}/kick` | none | `{account, changed}` (`changed`: it was signed in) | `404` |
| `POST /accounts/{id}/revoke` | none | `{account, changed}`: every device signed out (`changed`: any) | `404` |
| `POST /accounts/{id}/ban` | none | `{account, changed}`: banned (the reason: X-Reason, 80 characters) and signed out; a ban keeps its first reason | `404` |
| `POST /accounts/discord:{discord_id}/ban` | none | a Discord id with no account: `{discord_id, status: "banned", changed}`; with an account: as `{id}/ban` | `400` not digits |
| `POST /accounts/{id}/unban`, `/accounts/discord:{discord_id}/unban` | none | as `ban`: `{account, changed}` or `{discord_id, status: "none", changed}` | |
| `POST /accounts/{id}/delete` | none | `{id, account: null, changed: true}`: the account, its sign-ins and Discord link gone; its runs stay ("Deleted rider") | `404` (also a second time) |
| `DELETE /accounts/{id}/families/{family_id}` | none | `{account, changed}`: that device signed out | `404` (no such sign-in on that account) |
| `POST /invites` | `{note?}` (printable ASCII, 60 characters; default "invite N") | `{invite: {code, note, created_at}, changed: true}`: **the code once**, only here | |
| `DELETE /invites/{note}` | none | `{note, withdrawn, changed}`: the unused invites with that note withdrawn | |
| `POST /accounts/redeem` | `{discord_id (1-20 digits), discord_username? (printable, 40), invite (as typed), name, addr? (the caller's address, for the limit; never stored)}` | Round WR (34.1): `{account, changed: true}`: the account made, the Discord id bound, the invite spent, the name set; a Discord id with an account: `{account, changed: false}`, nothing spent | `400 invite_invalid`, `409 invite_used`; `400 invalid`, `409 reserved`, `409 taken` (+`suggestions`; nothing spent); `403 banned` (the id or its account); `429 too_many_tries` (+`until`), `429 rate_limited` (+`retry_ms`); `400 bad_request` |
| `PUT /maintenance` | `{message}` (1-200 characters) | `{maintenance: {on, message}, changed}`: the kill switch's level 1 | `400` |
| `DELETE /maintenance` | none | `{maintenance: {on: false, message: ""}, changed}` | |
| `POST /races/{id}/end` | none | `{race: LiveRace, changed}`: the host's End match, from the hub | `404` |
| `POST /races/all/end` | none | `{ended: [race ids], changed}` | |
| `POST /runs/{run_id}/remove`, `/restore` | none (the reason: X-Reason) | `{run: Run, changed}`; logged in the moderation log with X-Actor | `404` |
| `POST /accounts/{id}/runs/remove`, `/restore` | `{board}` (a board id, or `"all"`) | `{account_id, board, runs (changed), changed}` | `400` no board; `404` no such board |
| `POST /replays/{code}/remove`, `/restore` | none (the reason: X-Reason) | Round RP2 (61): `{replay: ReplayAdmin, changed}`; logged in the moderation log (`target` `replay CODE`, ModEntry `replay`) | `404` |

A write's reason is always `X-Reason`; no body carries one (WEB.md's table had `{reason}` on the runs' calls).

### 40.6 Errors
| Status | `error` | When |
|---|---|---|
| 400 | `bad_request` | a malformed id, query, cursor, header, body or field (`message` says which) |
| 400 | `actor_required` | a write without `X-Actor` or `X-Reason` |
| 400 | `invalid` | a rename: not 3-12 of letters, digits, `-` and `_`, starting with a letter or digit |
| 401 | `unauthorized` | no bearer, or a wrong one |
| 403 | `writes_off` | a write without `--internal-writes` |
| 404 | `not_found` | no such call, account, race, run, board, epoch, crash report, sign-in |
| 409 | `taken`, `reserved`, `cooldown`, `not_allowed` | a rename (40.5) |
| 400, 409 | `invite_invalid`, `invite_used` | round WR's redeem (40.5): an unknown code, a used one |
| 403 | `banned` | round WR's redeem: the Discord id or its account is banned |
| 429 | `too_many_tries`, `rate_limited` | round WR's redeem: 5 wrong codes for a Discord id (`until`); the per-address invite bucket (`retry_ms`) |
| 411 | `bad_request` | a chunked body |
| 413 | `too_large` | a body over 64 KiB |
| 500 | `server_error` | a bug: logged as "hub: TYPE in METHOD PATH" |
| 503 | `records_off` | the hub keeps no records |

Two replies come from Python's http.server itself, as an HTML page (not JSON): `501` for a method other than GET, POST,
PUT, PATCH and DELETE, and `400` for a request line or headers it cannot parse.

### 40.7 The fixture (`--fixture DIR`; WEB.md 3.5 H6)
`python3 tools/online/hub_stub.py --fixture DIR` writes `DIR/state/hub_state.json`, `DIR/state/results.db` and
`DIR/crash/` and exits (stdlib only, Python 3.11 / 3.12, no game data, no disc; about 0.2 s). It runs the hub's own code
(races from made-up server logs through `Race.records_start` / `record_heats` / `finish`, `Records.moderate`, the admin
verbs) on a fixed clock from 2026-12-01T12:00:00Z with fixed ids, seeds and order: two runs give the same bytes, so
ETags are stable. Old files in DIR are replaced. It holds:
- **Accounts** 1001-1061, Discord ids `100000000000000000 + id` (Discord names `fixture_<id>`):
  - 1001 Zephyr (two devices: sign-ins `fx1001a`, `fx1001b`, expiring 2036-01-01), 1002 Kestrel, 1003 Nimbus;
  - 1004 renamed Glacier -> **Avalanche** (raced as Glacier: race history shows `name_at_time` "Glacier", boards
    "Avalanche"; in its rename cooldown);
  - 1005 Hailstorm, **banned** ("fixture: a ban");
  - 1006 Gone_Rider, **deleted** (its runs read "Deleted rider", `deleted` true; by-name and by-discord `none`);
  - 1007 Twelve_Chars (12 characters, the maximum);
  - 1008-1061 Slope01 .. Slope54.
  - The others never renamed (`name_changed_at` null: free to rename once).
- **Invites:** each account's used one (note "fixture"), one unused ("fixture-unused"); a banned Discord id with no
  account, `100000000000009999`.
- **Epochs:** `preview` ("Preview", ended 2026-12-02T12:00:00Z: race-ara1 and race-bra2, 2 rows each) and `alpha`
  ("Alpha", current).
- **Boards (alpha):** race-ara1 with 58 rows (more than 50; Slope20 and Slope21 tie), race-bra2 with 3 rows (Zephyr and
  Kestrel tie at #1), bigair-aba1 with 3; the other 23 boards empty (e.g. `superpipe-ehp3`).
- **Runs:** run 63 (Slope54, race-ara1) removed by `ops`; run 62 (Slope53) removed and restored by 1001; the moderation
  log's 3 entries.
- **Races** (15): `race1_37401_20261201-130100` .. `race15_37415_20261202-131600`: 2 humans + 4 AI (an AI DNF) and 2 + 4
  in the preview; a 6-human Snow Jam (Twelve_Chars a DNF); 9 six-human Snow Jams (the Slopes); Metro-City of 3 humans
  and 3 AI; a 2-heat Big Air Jam at Crow's Nest (`race14_37414_20261202-130600`: heats, runs, AUTO, a DNF); Snow Jam of
  3 humans (one deleted, one banned) and 3 AI (an AI DNF).
- **A crash report:** `20261202-130000_acc1001_1` (made-up text).

A hub on it for the website's tests (CI; only the secret on the standard input: no Discord values, no disc, no race exe,
no public port; a free loopback port for `/v1`; the cooldown long, so the fixture's cooldown dates never pass):
```sh
python3 tools/online/hub_stub.py --fixture "$FX"
printf 'SSX3_INTERNAL_SECRET=%s\n' "$SECRET" | python3 tools/online/hub_stub.py --port 0 \
    --state "$FX/state/hub_state.json" --crash-dir "$FX/crash" --runs "$FX/runs" \
    --internal-sock "$FX/internal.sock" --internal-writes --name-cooldown 4000000000
```
- `$SECRET`: 32+ printable ASCII characters (`openssl rand -hex 32`). The socket is ready when it exists (the hub logs
  "internal API: ..."); stop the hub with SIGTERM (it removes the socket). Writes change the fixture's files: build a
  fresh one (or copy one) for each test run.
- A Unix socket's path is short (108 bytes on Linux): keep `$FX` short (e.g. `mktemp -d`).
- The ETags depend only on the data (and the hub's code: a new field changes them).
- Round RP2 (61): every race has a replay (`$FX/state/replays/`, seeded codes, expiry 2036): `4CN7SPTU` saved and
  checked, `PZNTJ8ZU` changed on 0.6.1, `J2SNSGUB` (the 2-heat Big Air Jam's) removed.

### 40.8 One implementation of each rule
- **Records reads:** `boards_json`, `board_json`, `bests_json` (both APIs), with `records_epoch` and `records_paging`
  (the API v1's epoch and paging checks, shared); every rider name through `rider_shown`.
- **Names (H3):** `name_verdict` (the form, the reserved list, a test account, another's name, the cooldown) behind `GET
  /v1/names`, `PUT /v1/me/name`, `/i/v1/names` and the rename; `name_take` sets it.
- **Admin verbs:** `account_kick`, `account_revoke`, `account_ban`, `account_unban`, `discord_ban`, `account_delete`,
  `invite_make`, `invite_withdraw`, `maintenance_set`: the admin socket's commands (and ctl's revoke) call them too.
  `revoke_family` (a device's sign-out) is the one `/v1/auth/logout` uses; `Race.end_by_host` the lobby's End match;
  `Records.moderate` the admin's `records remove|restore`.
- One change for the admin socket: banning a banned account answers "already banned" and keeps its first reason (the
  admin's `ban` overwrote the reason before).

### 40.9 Checks (round LB2)
- **The stub:** `--self-test` OK, with `internal_self_test`: the fixture built twice (byte-identical state and
  results.db; also across two processes), a hub on it over a real socket: off without a secret, with a short one, with a
  file in the socket's way; a stale socket replaced; 0660; no bearer and a wrong one the same 401; writes off 403; each
  bad X-Actor / X-Reason / X-Request-Id 400; an unknown body field 400; every call's answer and main errors; the records
  equal to /v1's (bodies and ETags; 304); the fixture's cases (deleted, renamed, banned, 58 rows, ties, an empty board,
  two epochs, a removed and a restored run, AI and DNF riders, the heats event); idempotent writes; no invite code in
  the log; the public API never serves /i/v1. The presence self-test is still timing-sensitive (the unchanged stub
  failed it in 1 of 4 runs on this PC; this round's passed 4 of 4).
- **The fuzz:** hub_fuzz.py, seeds 1-4: 3,000 public calls and 1,000 on the socket each, plus junk, a flood (40 tried,
  18-19 taken, then served again) and 8 slow senders (dropped at 10 s): OK (no 500, no hang, no traceback, no secret in
  the log). It first found tracebacks from a caller that hangs up before its reply (EPIPE comes at once on AF_UNIX): the
  internal server now drops those quietly (`InternalHandler.reply`, `InternalServer.handle_error`).
- **start-hub's form:** hub_vps_test.py OK (stdin: Discord's values and the secret in one read; the socket 0660 with the
  folder's group; writes off), and with `--env` (no standard input: the API off, logged).
- **A Linux hub race** (-O2, null back ends; the stub with `--state` and the internal API on): one client signs in,
  starts a lobby alone (5 AI) on Snow Jam, rides to the finish (4:01.00, sixth; "lbtest #1 NEW BEST"); then
  `/i/v1/records/race-ara1` equals `/v1/records/race-ara1` byte for byte, `/i/v1/races` lists the race and
  `/i/v1/races/{run_key}` gives it (200, an ETag, `no-cache`): 6 riders, 5 AI, the human's run id 1.
- **The Windows check:** `hub_check.sh --profile pc --humans 3 --frames 120` (-O2 win32, the stub of this round
  without the internal API: the game's path unchanged): PASS, every milestone, 3 exits 0, the race tables equal on
  every machine; `check_records`: "race-ara1 read back through the API v1: hcyou #1 new best (now #1), Partner2 #2
  new best (now #2), Partner1 #3 new best (now #3)".
- **Python 3.11:** only 3.12 is on this PC; the three scripts were checked for 3.12-only syntax (f-strings with the same
  quotes inside, backslashes or comments in a replacement field, a single-quoted f-string over two lines): none. Only
  the standard library.
- **The deployment files:** `sh -n start-hub`, `bash -n install.sh`. Not run on the box (nothing changes there until the
  website deploys).
- **Not run:** the C/C++ gates (elf_check, the classic race, fmt / override / trap / odr / pun checks): this round
  changes only Python and the VPS's shell and unit files.

## 41. LB3: the Records tab (round LB3, 2026-12-10; fork issue #20; LEADERBOARDS.md step L3)

The hub's leaderboards page (S15's Records, built on pc/ui), read from the API v1 (LEADERBOARDS.md section 9). The
frames: ~/ssx/review/lb3/ (01 the first board, 02 an empty board, 03 around you at 4:3 with the keyboard, 04 your
bests with the pad's focus, 05 no bests, 06 only your run, 07 the service unreachable; 08 the lobby's board sheet and
09 the Records tab, both on the real stub after a race, from the Windows hub_check below).

### 41.1 What it shows (pc/hub/hubrecords.cpp)
- **The tab:** Play / Riders / **Records** / Profile (L1 / R1, clickable). Back: Play. The docked search stays above
  it (its content starts at y 198, clear of the pill).
- **The picker (left):** Your bests (its count), the peak (left / right), then that peak's tracks as the index lists
  them (boards of one location and type are a track): the thumbnail, the title, the event in lime ("Race",
  "Slopestyle"; a track with two boards shows both, "Race | Backcountry", "Race | Jam", left / right flips), and your
  rank there as the Last match card's badge ("#N", gold in the top 3), else its riders or "No runs". The pad's or the
  keys' focus picks a board once it rests 250 ms (no fetch per step); Confirm or a click picks it at once; the mouse's
  hover alone does not.
- **The board (right):** its name, "Fastest times" / "Top scores" and its riders, the epoch as a small badge (the
  alpha's "Alpha"), the columns RANK / RIDER / TIME or SCORE, the top 10 (rank, gold in the top 3; portrait; name;
  character; m:ss.cc on the game's clock, or "N pts"), your row in the Last match card's orange. Not in the top 10:
  AROUND YOU, the rows the API gives around yours (two above, two below). No row of yours: "You have no run on this
  board yet." Only you: "Only your run so far." No runs: "No runs yet" and what to do.
- **Your bests (right, from the picker's first row):** one row per board you have a row on, in the index's order: the
  rank badge, the board, "of N", your value; Confirm opens that board (its track focused). It scrolls with the focus.
  Fixed columns (the user's review): the value right-aligned at the row's right, as wide as the widest value
  ("999999 pts", "59:59.99"); "of N" right-aligned a clear gap left of it; the board's name after a badge column as
  wide as "#9999". A table's row is not nudged by the focus, so the columns stay put on the focused row too; the
  picker's rank badges and riders stay right-aligned at the row's (un-nudged) right as well.
- **Loading / error:** a spinner until the first answer (then the old data stays, a small spinner while a refresh
  runs); an error before any data: amber "Can't reach SSX 3 Online" (unreachable), "Records are off" (503
  records_off) or the service's words, and Try again (a forced read).
- Rows are shown as the API gives them ("Deleted rider" included); none links anywhere or is acted on.

### 41.2 The data (pc/hub/hub.h, hub.cpp, hubhttp.cpp)
- **Three reads** (PcHubRecordsFetch): the index `GET /v1/records` (no sign-in, so the service's ETag holds: the
  worker keeps the last ETag and sends If-None-Match; a 304 keeps the index and logs "the boards unchanged (304)"),
  a board `GET /v1/records/{id}?limit=10&around=me` and `GET /v1/me/records` (signed in). The view asks each frame for
  what it shows; a read goes out when it was never answered or its last good answer is 60 s old (the API's max-age),
  never twice at once. So: on entering the tab, on a new board, and once a minute while it stays. The client keeps the
  index, your bests and the last 8 boards (least recently used out). Never on the frame: the hub's async requests.
- **The model:** PcHubBoards / PcHubBoardInfo (only SSX 3's own boards: pack -1; Track Packs boards come with A7),
  PcHubBoard (top 10, around 5, your row), PcHubBests; kPcHubRecordsChanged events; the error kPcHubRecordsOff.
- **race.results' board** (`board.id`) is kept on PcHubLastRace; an older hub without it: PcHubBoardIdOf(track,
  format) (the service's board_of: `<event>-<location code>`; none for Showoff, Free Ride, Track Packs). A race's
  results make its board, your bests and the index due again.

### 41.3 The lobby's "#N" (item 4 of the brief)
On the Last match card your "#N" badge is focusable (id lrk): it opens that board as a sheet over the lobby (the board
alone, Back closes it). Not the hub's tab: the hub page bounces back to the lobby on each lobby update while one is
open (hubplay.cpp's onHubEvent), so the lobby keeps its own sheet. SSX3_HUB_TEST open:records in the lobby opens it on
the last match's board.

### 41.4 Tests
- **The Fake** (pc/hub/hubfake.cpp): the boards from the track table (26), made-up riders (never a player's), you
  #3 of 34 on Snow Jam's race (a tie at #5), #27 of 41 on Metro-City's (around you), #1 alone on Crow's Nest's Big
  Air, a "Deleted rider" on two boards. `online_fake` gains `records:full|empty|alone|off|slow`; `error:unreachable`
  fails the records' reads too. Its results carry the board id.
- **SSX3_HUB_TEST:** open:records / open:bests (the hub: the tab, your bests; the lobby: the last match's board).
- **hub_check.sh --after STEPS** (with --lobby or --humans 3-6): the host's steps once race 1 is back; its last step a
  milestone; then `check_records_ui`: every board you's Records views showed with rows ("ui: records: board B: N of
  T rows, K around, you #R") agrees with the board read back through the API v1 (T rows; you at #R, or no row).

### 41.5 The checks (round LB3)
- **Windows hub_check** (`--profile pc --lobby --after ...`, the real stub, Snow Jam with 2 humans and 4 AI): PASS.
  After race 1 the host opened the last match's board as the lobby's sheet, left the lobby, opened the Records tab
  (race-ara1, then a focus move onto Metro-City's empty board and back) and your bests; check_records and
  check_records_ui agree with the API (race-ara1, 2 rows, you #1). Found on the way, not changed: after you leave a
  lobby yourself, the hub page shows a "Lobby closed: The lobby closed." popup (the stub hands the lobby to the other
  rider; the event reaches the leaver's hub page), so the steps dismiss it first.
- **The gates:** the classic race identical at -O0 and -O2 (3,000 ticks); fmt_check 0 SHORT; override_check 0
  findings; trap_check 0; odr_check 4 (-O0, the baseline's 4) and 5 (win32, within its 9); pun_check 91 283 55 0 1
  (the baseline); net_selftest PASSED; elf_check: the retail checksum and the hybrid build byte-identical; the win32
  build links. The hub_check ran against the stub before round LB2's changes (the API v1 it reads is LB1's).

## 42. L4: kept input logs and their re-simulation (round L4, 2026-12-11; fork issue #20; LEADERBOARDS.md step L4)

The format, the keeping rules and the check tool: LEADERBOARDS.md section 12. The hub's part, in hub_stub.py:

### 42.1 Flags and the race server's environment
- `--input-logs DIR`: where kept logs go (default `inputlogs/` beside `--state`; with neither, none is kept and
  that is logged when a run would have kept one). `--input-logs-cap MB` (default 512).
- Each race server gets `SSX3_NET_INPUT_LOG=<its runs folder>/inputs.ssx3il` and `SSX3_NET_EPOCH=<the records'
  epoch>` (`-` with no records). `SSX3_NET_REPLAY` is never passed on (a stub started from a test's environment).
  The race server writes the log inside its own runs folder, which its sandbox (P12, OPS.md (private notes) 15) already allows.
- The alpha VPS's start-hub passes neither flag: the logs go to `/state/inputlogs` (the box's
  `/srv/ssx3/state/inputlogs`), in the nightly backup with the rest of state/.

### 42.2 The flow
1. `add_heat_runs` (each heat's runs, LB1) asks `Records.top10` which of the runs just written are in their board's
   top 10 now, and remembers them on the race (`keep_runs`).
2. When the race server exits (whatever ended it: a finish, End match, a crash after a heat), `Race.keep_inputlog`
   copies its log once for all the race's marked runs (`inputlog_keep`: the header and sum read first, the cap made
   room for, the copy 0600 through a `.tmp`, its sha256 and header recorded in `input_logs`, the runs' `input_log`
   set). A multi-heat match keeps one log for every heat's runs; the server rewrites it at each heat's end, so a
   crash in heat 3 still leaves heats 1-2's.
3. Nothing in it can stop a race or its results: a failure is one log line (`records: the input log: ...`).

### 42.3 The admin socket (hub_admin.py, `ssx3-ops admin`)
- `records board BOARD [EPOCH]`: a run whose log is kept ends with `LOG`.
- `records inputlogs [N]`: the kept logs, newest first: file, size, ticks, heats, epoch, build, its runs; and the
  folder's total against the cap.
- `records inputlog RUN_ID`: a run's kept log (path, size, sha256, when) and the command that checks it.
- `remove` / `restore` are unchanged: a removed run's log stays (LEADERBOARDS.md 12.2).

### 42.4 The API
No JSON field added: /v1's and the internal API's objects (RecordRow, BestRow, Run, ExportRun, RaceRun) name their
fields one by one, and `runs.input_log` is in none of them. The website's contract (web/contracts/internal-api.json)
needs no change.

### 42.5 Tests
- `inputlog_self_test` (in `--self-test`, after the records'): on a temporary state folder, with logs written as the
  race server writes them: a #1 run's log kept and referenced (0600, its row, sha256, ticks, epoch), the log line; an
  account's slower run, a damaged log and a missing one keep none (each logged); an 11th run keeps none and the
  first run's log stays after it drops out; a removed run keeps its log and the admin's `LOG`, `inputlogs` and
  `inputlog` lines show it; the cap drops the log of a run no longer in a top 10 and keeps the removed run's;
  restore leaves the log; a cap full of top-10 and removed runs' logs refuses a new one, logged; the table and the
  folder agree; a schema-1 file gains `runs.input_log`.
- hub_vps_test: the race server's environment has `SSX3_NET_INPUT_LOG` in its runs folder and `SSX3_NET_EPOCH`.

### 42.6 The checks (round L4)
- The hub's part of LEADERBOARDS.md 12.4: in each Linux hub race (the sandbox on), a top-10 run's log kept from the
  race server's runs folder, its reference set, and its re-run MATCH (a race of 1 player + 5 AI, a 2-heat Big Air
  Jam with 2 HTTP-only humans on AUTO, a race of 6 human slots); `--self-test` OK (the presence suite: once flaky
  in the chain, OK alone); hub_vps_test OK with and without `--env`.

## 43. SJ: one line-up rule for the hub and the race server; a private lobby starts alone (round SJ, 2026-12-11)

The report (the live 0.6.0): alone in a private lobby, a Slopestyle Jam started, its race server refused the
descriptor (`format jam takes 2-6 humans and no AI`) and the game said only that the race server did not start. The
hub's start check (Showoff's two riders only) and the race server's descriptor check (a Jam of 2-6) disagreed, and
nothing told the player why. Behind it, once the server took a Jam of one: a race of one rider on path 2 crashed the
race server at load (MODES_ONLINE.md 21.1). The user's decision (2026-12-11, paraphrased): in a private lobby a Race
(AI riders on or off), Free Ride and every Jam start with one human, and their runs count for the records under the
usual rules; Showoff needs two and is refused before the start, with its reason (MODES_ONLINE.md 21,
LEADERBOARDS.md 2).

### 43.1 Every format a private lobby offers, with one human
| Format | 0.6.0 | Now (SJ) |
|---|---|---|
| Race, AI riders on | starts (1 + 5 AI) | the same |
| Race, AI riders off | the hub starts it; the race server crashed at load (a race of one rider on path 2) | rides to the finish; its run counts for the records |
| Free Ride (a course, the backcountry, a Marathon peak's) | starts (path 0) | the same |
| Jam: Slopestyle, Big Air, Super Pipe, the backcountry Jam | the hub starts it, the race server refuses it: "Race did not start" | rides to the finish alone; its run counts |
| Marathon Race | starts (path 0) | the same |
| Marathon Jam | as the Jams: refused by the race server | rides alone |
| Showoff (Slopestyle, Big Air, Super Pipe, the backcountry, a Marathon peak) | refused before the start (the hub's 409 "Showoff is a 1v1: exactly 2 riders."; the host's Start greyed, "Start  (Showoff needs 2 riders)") | the same; the refusal is a toast with its words |
| Quick Match | a Race fills AI, a Jam waits for 2, a Showoff pairs 2 | unchanged (LINEUPS' Quick Match column) |

### 43.2 One rule: two tables, side by side
- **The race server:** pc/net/format.cpp `kLineups`, per format: the humans (fewest, most) and whether AI riders may
  fill the other slots (mission riders count as AI). PcNetFormatCheck checks the descriptor against its format's row
  (`LineupCheck`), and the refusal's words come from the row (`format jam takes 1-6 humans and no AI (humans 7, ...)`,
  `format showoff takes exactly 2 humans and no AI (...)`). Free Ride and a Marathon run (format none) are humans
  only by their own checks (pc/net/race.cpp, marathon.cpp), as before.
- **The hub:** tools/online/ssx3hub/races.py `LINEUPS`, the same rows in the same order, plus Quick Match's own fewest:

| Format | Humans (server and hub) | AI | Quick Match's fewest |
|---|---|---|---|
| none (a Race, Free Ride, a Marathon run) | 1-6 | a Race's open slots (the hub's `ai` rule) | 1 (a Race fills AI) |
| jam | 1-6 | no | 2 |
| showoff | exactly 2 | no | 2 |

- **They are not one file:** the race server is C++ and the hub Python, and the hub runs where no source is (the
  alpha VPS). So the hub's self-test reads format.cpp's `kLineups` when the fork's tree is beside it and fails when
  the two tables differ; elsewhere it says the comparison was skipped.
- **The hub refuses first:** a lobby's start checks `lineup_problem(format, humans)` before the race is made and
  refuses with the player's words (409 `not_allowed`, `message`); `start_race` checks the descriptor with
  `descriptor_problem`, which now also runs the server's line-up check (`descriptor_lineup_problem`, the same rows),
  so no path starts a race server for a line-up it rejects.
- **An older race server:** an exe with the old refusal (`format jam takes 2-6 humans`) takes a Jam of 2-6 only:
  `server_keys()` reads the exe (as for Jam itself, round OM1b) and `lineups()` keeps the Jam row at 2-6 for it ("Jam
  takes 2-6 riders on this race server.").

### 43.3 What the player sees
- **The host's start, refused by the hub:** a toast with the service's words, for any refused start (the lobby's
  `kPcHubReqLobbyStart` replies; before, only the Start button's own request showed one), and the log line `ui: lobby:
  start refused: ...`. A solo Showoff: "Showoff is a 1v1: exactly 2 riders.".
- **The host's Start on a solo Showoff:** the button stays greyed ("Start  (Showoff needs 2 riders)"); pressing it
  says why: "Showoff is a 1v1: it needs 2 riders. Pick Jam to ride alone."
- **A race server's own refusal (the fallback):** the "Race did not start" popup's body is race.results' `reason`
  when the service gives one ("The race server can't run this race: Jam needs 2-6 riders there. No result counts."),
  else the old words.
- **The lobby's Jam reads 1-6:** the race card's "1-6 riders  -  ghosts", the mode help "Jam: 1 to 6 riders, ...".
  Quick Match's texts keep 2-6.
- **A Jam of one's results:** the Jam's screen (a did-not-finish reads "DNF", with no medal), its outcome line "A solo
  run" or "Did not finish" (MODES_ONLINE.md 21.2).

### 43.4 The API: one optional field
- **`race.results`** (the event, and `GET /v1/races/{id}/results`): `results.reason`, a string, only when `outcome` is
  `failed` because the race server refused the race's descriptor: the refusal in the player's words (under 96
  characters; `refusal_words`). Example: `{"race_id": 7, "outcome": "failed", "riders": [], ..., "reason": "The race
  server can't run this race: Showoff is a 1v1, exactly 2 riders."}`. Absent otherwise. An older client ignores it;
  the client keeps it as `PcHubLastRace::reason`.
- No field renamed or removed; the internal API (`/i/v1`) is unchanged and `reason` is in none of its answers (the
  live races' items are `live_race_json`, which never carries the results), so the website's contract
  (web/contracts/internal-api.json) needs no change.

### 43.5 Records
A solo run counts as any run under LEADERBOARDS.md 2 (the user, 2026-12-11): a Jam of one was already a run (a
Jam's default rules; LEADERBOARDS.md 1 called a solo run a Jam of one); a solo Race counts now with the AI riders off
too (`board_of`: one human and no AI is the default rules' equal). A Race of 2-6 humans with the AI riders off still
counts on no board (not the default rules: unchanged, and not part of the decision). Round LE (section 44): it counts
now, as does every online run whatever its rules.

### 43.6 Tests
- `--self-test` (auth suite): every format a private lobby offers with one human, from the presets (Race, Race with
  the AI off, the backcountry Race, three Free Rides, Slopestyle / Big Air / Super Pipe Jam, the backcountry Jam, the
  Marathon's three Races and three Jams, the backcountry's Free Ride: 17 reach the race server; the five Showoffs
  refused in words), and each one's descriptor through `descriptor_problem`; the two tables compared; Quick Match's
  column; an older server's Jam (2-6); the descriptor check's Jam of 1, 6, 7 and with AI, Showoff's 2 and 1; the
  refusal's words. Records suite: a solo race without AI (empty slots; the AI riders off) recorded, a 2-human race
  without AI not, a solo Jam recorded (#1, new best).
- hub_check.sh `--humans 1 --lobby` (a private lobby of one; `--after` for the host's steps after race 1).
- The private lobby of one, end to end (MODES_ONLINE.md 21.3): a solo Jam on each kind of course, a solo Race with
  the AI riders off and a solo Free Ride reach their results; a solo Showoff is refused before any race server
  (`start refused: Showoff is a 1v1: exactly 2 riders. (1 rider(s), format showoff)` in the hub's log, the client's
  `ui: lobby: start refused: ...`); the fallback, a race server's refusal (`--test-force-event bigair` on Snow Jam):
  the popup "Race did not start: The race server can't run this race with these settings. No result counts." (a
  course refusal has no line-up words: the generic sentence).
- The gates: `--self-test` 10 runs of 10; hub_vps_test OK with and without `--env`; `web/build.sh contract` OK (10
  tests: `reason` is in no `/i/v1` answer); the C++ side's (classic -O0 / -O2 identical, net_selftest Linux and
  win32, elf_check byte-identical, fmt / override / trap / ODR, pun_check at its baseline, the win32 link) all
  passed. The Windows `hub_check.sh --profile pc` run (a solo Jam, then a solo Showoff's toast) was not run: the
  user's game was open on the PC (no test game beside it); its steps are in hub_check.sh's round SJ comment.

## 44. LE: every online run counts; a Showoff's runs on the Jam board, tagged "1v1" (round LE, 2026-12-11)

The user's decision (2026-12-11, paraphrased; LEADERBOARDS.md 8): any online run counts on its board whatever the
humans / AI split, contact on or off, a private lobby or Quick Match; Jam and Showoff both count, a Showoff on its
course's Jam board with a small "1v1" tag on its row, in the game and in the API. Free Ride, a did-not-finish, a
0-point run, a test race and a run the bot was riding at the finish stay out; each heat stays its own run.

### 44.1 The hub
- `board_of` keeps only: a test race, a Track Packs track and Free Ride have no board. No Showoff exclusion and no
  default-rules checks (contact, the AI riders). `add_heat_runs`'s per-run rules are unchanged (LEADERBOARDS.md 13.1).
- A run's format is derived from its race's row (`races.format`, kept since LB1): no schema change, the file stays
  schema 2 (LEADERBOARDS.md 13.2 says why).

### 44.2 The API: one field on the records' rows
- **`format`** on every row of the records (`/v1/records/{board}`'s `rows`, `around` and `viewer_row`;
  `/v1/me/records`' `bests`; the internal API's `/i/v1/records/{board}`, `/i/v1/accounts/{id}/records`, and the
  moderation's runs `/i/v1/runs`, `/i/v1/runs/{id}`): a string, `race` (a race's board), `jam` or `showoff` (a trick
  event's board; `showoff`: a Showoff's run, the "1v1" tag). Example: `{"rank": 1, ..., "heat": 1, "format":
  "showoff", "you": false}`. Always present from this hub; an older hub sends none (read a missing one as the board's
  format: `""` or `jam` in the board's own `format`).
- No field renamed or removed; the boards' catalogue (`/v1/records`) is unchanged (26 boards; a trick board's
  `format` stays `jam`). race.results gains nothing new: a Showoff's results now carry the board and the badges
  (LEADERBOARDS.md 9.7) as a Jam's do.
- web/contracts/internal-api.json: `format` added to RecordRow, BestRow and Run (optional; enum race, jam, showoff).
  The fixture (40.7) is unchanged.

### 44.3 The game
The Records tab's rows (a board, Your bests) show a small "1v1" tag after a Showoff run's text (`PcHubRecordRow::
showoff`, from `format`); the columns stay put (LEADERBOARDS.md 13.4). An older hub (no `format`): no tag.

### 44.4 Tests and checks
- The hub's `--self-test` (records suite: section 3's cases rewritten for the new rules, `format` on every read, the
  file still schema 2 with L4's columns and reads, a run with no race row read as `jam`): 10 runs of 10. An older
  hub (fork c39d3cb9) reads the new file. hub_vps_test.py OK with and without `--env`; `web/build.sh contract` 10 of
  10.
- Linux end to end: a 2-human Showoff (both runs on the Slopestyle board, `format` showoff in /v1 and /i/v1) and a
  Race with contact off (both runs on the board, `format` race). Windows `--profile pc` hub_check: PASS, its
  check_records_ui now also compares the view's "1v1" count with the API's showoff rows (hub_check.sh).
- Details and the C/C++ gates: LEADERBOARDS.md 13.6.

## 45. RD: the Riders list on the internal API's account detail (round RD, 2026-12-11; section 40)

The website's rider profiles list a rider's Riders list (the lobby's character priority, section 12.2). The internal
API's account detail (`GET /i/v1/accounts/{id}` and every `AccountChanged` answer: rename, kick, revoke, ban, unban,
a device's sign-out) gains an optional `riders`: `[{"character": 0-9, "name": "Moby"}, ...]`, in rank order with the
first pick first, the names from the hub's character table. The accounts list is unchanged (no `riders`), and so is
the export (its own list of character numbers). The contract gains a `RiderPick` schema (web/contracts, the one file
of web/ this kind of round may change). Checked: the internal self-test (the fixture's account 1001: six different
characters, each with its name, in its order); `web/build.sh contract` 10 of 10. It reaches the box with the next hub
release.

## 46. V6: the rate limits count an IPv6 caller by its /64 (round V6, 2026-12-11; round AH's limits)

The box answers on IPv6 too (Caddy listens on [::]:443), and one host or home network holds a whole /64. Keyed by
the full address, a caller could step through its /64's addresses past round AH's per-address limits (the sign-in
pages, device sign-ins, invites, the calls a second). `rate_addr` keys an IPv6 caller by its /64, the way the website
counts its own limits; an IPv4-mapped address by its IPv4; IPv4 as it is. The per-account limits are unchanged. The
alpha self-test checks that one /64's sixth sign-in in a minute is refused and another /64's is taken (fork ce51fc38).
It reaches the box with the next hub release.

## 47. TO: Track Packs online (round TO, 2026-12-12; alpha A7; release 0.7.0 "Track Packs")

Private lobbies race the SSX Tricky and SSX (2000) courses that round TP's Track Packs convert from a player's own
discs (tracks/PACKAGING.md), with round TN's descriptor `track` line (SESSION.md 38). The box converts its own
discs with the release's converter; the hub offers what it converted; each client says which pack tracks it has.

### 47.1 What a tester sees
- **The track browser** (the host's Change track): the SSX (2000) and SSX Tricky tabs list the hub's pack tracks in
  the Track Packs menu's order. A card shows the pack's name where an SSX 3 card shows its type (no picture yet); a
  track this PC lacks is greyed, its foot says "Not added" or "Needs updating", and picking it is refused with how
  to fix it ("You need SSX Tricky for Garibaldi: add it in Track Packs (main menu).").
- **The modes:** Race where the course has a race world; Slopestyle (Jam or Showoff) where it has a freestyle world
  and a Showoff clock (Tricky's Untracked has none; Trick Tutorial's Big Air is not offered); Free Ride (private
  lobbies only, as SSX 3's). Quick Match stays SSX 3 only.
- **The roster:** a member without the lobby's track shows "Needs SSX Tricky" (or SSX (2000)), one with another
  conversion "Needs updating", in amber in place of their rider. Their own row's help and the race card say how to
  fix it. The host's Start is refused with the names: "Partner1 needs SSX Tricky for Garibaldi; Partner2 needs to
  update SSX Tricky (Track Packs)." (when the names don't fit the client's 95 characters: "4 riders need SSX Tricky
  for Garibaldi (Track Packs): see the roster."). Once they add or update it the marks clear by themselves (the
  client sends its tracks again when its packs change).
- **Records:** past Peak 3 the picker's left / right reaches "SSX (2000)" and "SSX Tricky" (each when it has
  boards): a Race and a Slopestyle board per course, named with the game ("Garibaldi (SSX Tricky) - Race").

### 47.2 The box's packs (OPS.md (private notes) 18)
`ssx3-ops packs-build` runs the release's converter (the zip's converter/tools, copied into the release's VPS folder
with its VERSION by release.sh) in the runtime image (Ubuntu 24.04's CPython 3.12.3; no network, one core, 1.5 GB),
from /srv/ssx3/discs into /srv/ssx3/packs/<the converter version's 16 hex>/{tricky,ssx}/, then checks each pack
(`convert_pack.py --check`: every file's hash, the content hashes, the converter, nothing missing). `release-add`
runs it when the release's converter is new; `release-use` points packs/current at the release's set. The unit mounts
/srv/ssx3/packs read-only at /packs, start-hub passes `--packs /packs/current`. Disc data: root:ssx3 0750 / 0640,
never served, never in a backup (backup takes state/ only), never in a download.

### 47.3 The hub's catalogue (`--packs DIR`; the admin's `packs`, `packs reload`)
At the start (and on `packs reload`) the hub reads DIR/<game>/manifest.json (ssx, then tricky: the client's PcPack
order) and lists each track with its game, engine, title, content hash, its place in the menu (the manifest's
`order`, added by round TO) and its modes from the worlds present and the Showoff clock (the manifest's `clock`,
1/100 s, from the course's IR). A race server before round TN (no "the race's imported track" in its exe) gets no
catalogue. `track_problem` takes a pack track the catalogue lists with a mode it offers; `pack_track_clean` gives a
lobby's track the catalogue's title, location 22 and type `pack`. Each pack race: the descriptor's location 22, path 2
(Free Ride too, `freeride 1`) and the line `track <game> <ENGINE> <race|freestyle|freeride> <64 hex>`; its server gets
SSX3_MOUNTS = the pack's folder and the sandbox's `--ro` on it. Round AK: a track whose manifest entry has `board`
(a conversion that keeps an earlier one's boards) names its boards by that hash (LEADERBOARDS.md 14.5); the admin's
`packs` adds "(boards of <12 hex>)"; everything else keeps the content hash.

### 47.4 What a client has: `PUT /v1/me/tracks`
- Request: `{"tracks": {"TRK_GARI": "4d4d0dcf6222a75d", ...}}`: each installed pack track (pc/tracks' registry) and
  the first 16 hex digits of its content hash, from its pack's manifest.json (a mount without one, the dev flow's:
  hashed by the client, PcNetTrackHash). At most 128 entries; engine `[A-Z0-9_]{1,11}`, hex 8-64 digits. The client
  sends it once signed in and named, and again whenever the list changes (a pack added, converted again, removed).
- Reply: `{"me": {..., "tracks": [{"game": "tricky", "pack": 1, "engine": "TRK_GARI", "title": "Garibaldi",
  "modes": ["race", "jam", "showoff", "freeride"], "hash": "<16 hex>", "order": 1, "needs": ""}, ...]}}`: the hub's
  catalogue with what this account lacks (`needs`: "" / "pack" / "update"). GET /v1/me carries the same `tracks`.
- A lobby's members gain `needs` (the same words, for the lobby's track; "" for SSX 3's and AI riders). The start is
  refused with 409 `track_missing` and the names (pack_need_words). An older client sends no tracks: on a pack
  track it is marked "pack" and the start is refused, which is right (it cannot load the track).

### 47.5 The API (additive; old and new hubs alike)
- Boards: Track Packs boards `<event>-<game>-<the content hash's first 12 hex>` (race-tricky-4d4d0dcf6222), location
  22, code "", type "", peak null, `name` "Garibaldi (SSX Tricky) - Race"; every board gains `engine`, `hash` (12 hex;
  SSX 3's "") and `current` (false: an older conversion's board, kept readable). The catalogue: SSX 3's boards, then
  the current pack boards in the menu's order, then the others. LEADERBOARDS.md 14.
- A recorded race's track and a live race's track gain `game` (ssx3 / tricky / ssx) and `engine`; best rows (/v1/me/
  records and the internal API's) and the moderation's runs gain `game`. GET /i/v1/races takes `board=<id>` (404 for
  no such board). web/contracts/internal-api.json: these fields, all optional (LEADERBOARDS.md 14.2).
- The fixture (40.7) is unchanged; `--fixture DIR --fixture-packs` adds a made-up pack set (DIR/packs: made-up bytes,
  no game data; a hub on it takes `--packs DIR/packs`), a Tricky Race, an SSX (2000) Jam and Showoff, and a second
  conversion of Garibaldi (its first boards then `current` false).

### 47.6 The game (pc/hub)
hubtracks.cpp: the catalogue's rows past the SSX 3 table (type Track Packs: Race, Jam, Showoff, Free Ride), the board
ids, the installed tracks' list; hubhttp.cpp: PUT /v1/me/tracks, `me.tracks`, the members' `needs`, the Track Packs
boards (`current` false left out); hub.cpp: sends the list when it changes, keeps the catalogue across a `me` without
it, logs the lobby's marks ("lobby CODE: Track Packs: NAME needs the pack"); hublobby.cpp: the browser's pack tabs,
the greyed cards, the roster's marks, the fix lines; hubrecords.cpp: the packs' "peaks" (kPcHubRecordsPackPeak 4:
SSX (2000), 5: SSX Tricky). host/plat/overlay: PlatOverlayMountDir (a mount's folder, for its manifest). Test steps:
`packs:N`, rules' `pack=ENGINE`.
**Round TH:** the pack cards show the courses' thumbnails (`PcUiThumbImage`: the pack's THUMBS/<ENGINE>.PNG halved
into 32 atlas slots; tracks/THUMBNAILS.md), an empty box until a course has one; the browser starts the thumbnails'
run as the Track Packs menu does (`PcPackmanThumbs`; round AV2: no longer, the SSX3+ launcher runs it).

### 47.7 Checks (round TO)
- **The hub's `--self-test`:** every suite OK; the new packs suite: the catalogue from a made-up pack set (modes from
  the worlds and the clock: Untracked no Slopestyle), track_problem, PUT /v1/me/tracks' checks, the lobby's marks
  and the refused start (its words, five long names counted), the start once fixed, the settings' refusals, each
  mode's descriptor (location 22, path 2, the track line), the sandbox's `--ro` on the pack, the board ids, names
  and order, the runs (Race and Jam on their boards, Free Ride none), `board=`, a reload (the old boards `current`
  false, last), no packs. `web/build.sh contract`: 10 of 10.
- **Windows hub_check** (the win32 client and race server, the stub with `--packs` on a Windows conversion of both
  packs, HTTP-only partners): a lobby Race on Garibaldi (SSX Tricky): race-tricky-4d4d0dcf6222 read back, the
  server and the client loaded TRK_GARI with the line's hash; 3 riders on Snow Dream (SSX (2000)), Partner1 without
  the pack and Partner2 with another conversion: marked ("Track Packs: Partner1 needs the pack; Partner2 needs
  updating"), the first start refused with the words, the marks cleared 30 s later, the race (race-ssx-043ea2075163
  read back): PASS; a 2-heat Slopestyle Jam on Garibaldi (best heat; both heats, "ended complete", the freestyle
  world's track line, slopestyle-tricky-4d4d0dcf6222 read back): PASS; a Free Ride lobby on SSX (2000)'s Untracked
  (the session's timer ended it for everyone at race tick 36000, back in the lobby, no board): PASS; a retail lobby
  race (Snow Jam, the packs installed: no track line, race-ara1 read back): PASS.
- **The C/C++ gates:** elf_check (the retail checksum, the hybrid byte-identical), fmt 0 SHORT, override 0 findings,
  trap 0, ODR 4 (the baseline's), pun_check 91 283 55 0 1, the win32 client links, net_selftest PASSED on Linux and
  win32; a dry-run 0.7.0 release (its VPS folder with converter/ and VERSION).
- **The box** (staging; OPS.md (private notes) 18.3): the conversion, manifests equal to Windows', sandbox_check PASS, release_race
  on Garibaldi OK.
- **Round TN's open item** (a Windows client in a 2-heat Jam heard nothing for 10 s during heat 1's standings, against
  a server in WSL): the same against the box (a staged dry-run 0.7.0 race server in the runtime image, through the
  sandbox, the staged pack, UDP on the race range with no race running; the release's Windows exe on the main PC over
  the internet, rtt about 28 ms), Snow Dream (SSX (2000)) Jam of 2 heats: both heats and the break between them, 609
  hashes checked, 0 bad, "ended complete" on both, exit 0 each. Not reproduced: WSL's NAT (TODO.md (private notes)).

## 48. LU: the lobby after a heats match, the host's ready, Track Packs pictures, the cards' foot (round LU, 2026-12-14)

Four fixes from the user's 0.7.3 play-test (fork issues #73, #74, #77, #78); fork commits f2738715 .. ef3bb8b7 (on
d2eed93c; renumbered at landing).

### 48.1 A heats match's points in the lobby's last match (fork issue #73; pc/hub/hubhttp.cpp, hublobby.cpp)
**What a play test showed:** after a race over heats ranked by points, the lobby's Last match card read DNF for every rider.
**The cause:** the hub's rows for a match (section 24, round OL1a) carry each rider's place (the match's: the race
server's standings line holds the match's places and totals, MODES_ONLINE.md 10), `match_total` and each heat's
place / value / DNF; for a match not ranked by time `time_ms` is -1 (place points are no time) and a race's row has no
`score`. The card never read `match_total`, so a race's row without a time fell to "DNF". (The results screen on the
way back, section 35.4, was right: it reads the client's own match totals, PcNetMatchSlotTotal.)
**The fix (client only; the hub sends these fields since OL1a):** the client reads each row's `match_total`
(PcHubStanding `matchTotal`, PcHubLastRace `matchTotals`: every row has one) and the match's `scoring` (`matchTime`:
"time"). A match ranked by points (a race's place points; a trick format's best or total score: its `match` object is
the format's outcome, never "time") shows each rider's total over the heats ("18 pts"; Show gaps: "-6 pts" behind the
leader, the toggle reading Show scores), in the hub's order: the match's places, as the heats' standings showed them
(HEATS_UI.md). A match by time keeps its total time (`time_ms`, DNF for a heat missed); a single race, a single-heat
Jam or Showoff and Free Ride are unchanged.

### 48.2 The host does not ready up (fork issue #74; tools/online/hub_stub.py, pc/hub/hublobby.cpp)
The host starts the race, so they are always ready (the user, the issue).
- **The hub:** `Lobby.is_ready` counts the host ready: Start ("Everyone must be ready.") no longer waits for them,
  the members' `ready` says true for them, and their Ready / Unready is a no-op (a 0.7.3 client may send it). The
  line-up's order (section 12.2, fork issue #54: first ready, first served) puts the host first: ready since they
  opened, or took over, the lobby. The made-up hub (hubfake.cpp) does the same.
- **The client:** the host counts as ready wherever the lobby asks (Start, "Start race (waiting for NAME)", the rider
  line without "if ready now"), whatever the hub says; the host's row shows the yellow HOST tag where Ready / Waiting
  was (the tag left the name), the scene's tag says "Zoe  -  Host", and the host has no Ready button, prompt or
  Square action. The test steps `ready` and `start:N` take the host as ready.
- **Versions:** the hub change works alone with a 0.7.3 client (the host's row reads Ready, the button Start at
  once); the client's alone would meet an old hub's refusal at Start. They ship together.
- **To confirm with the user:** the host first in the line-up (they get their first-ranked rider). The other reading,
  the host last (readying by Start), is one line in `lobby_order`.

### 48.3 Track Packs courses' pictures in the lobby, Match found, the loading and results screens (fork issue #77)
Those four screens asked for SSX 3's location pictures only (PcUiCoursePicture, COURSPIC.BIG), so a Track Packs course
(location 22) had the empty box while the track browser showed its thumbnail (round TH). `PcHubUiCoursePicture`
(pc/hub/hubui.h) gives a track's picture: a Track Packs course's thumbnail whole (256 x 256: PcUiThumbImage's large
slot; these screens show one course at a time), else the location's as before. The lobby's race card and Match found
take the hub track's engine, the loading screen (hubload.cpp) and the results on the way back (hubreturn.cpp) the race
descriptor's `track` line. A course with no thumbnail yet keeps the empty box, as the browser's card. The large slot
is also the console's `thumbcam shot` preview (a developer's): a shot taken while one of these screens is up loses
its preview to the course's thumbnail.

### 48.4 The cards' event-type line inside the card (fork issue #78; pc/ui/uibrowser.cpp)
The card's line under the course name ("Race", "3 modes"; green) was drawn 162 units below the card's top: its glyphs
(166-177) crossed the panel's cut bottom-left corner (PcUiPanel's 20-unit chamfer runs from 20 above the bottom at
the left edge), in the Track Packs menu and the online browser at every aspect (the cards are laid out in canvas
units). The name and the line now sit 6 and 10 units higher; the line's first letter and its shadow clear the cut by
about 5 units. The card's size and the grids are unchanged.

### 48.5 Checks (round LU)
- **Gates** (rebased on d2eed93c; elf_check on e6f318ae): elf_check byte-identical; fmt 0 short; pun_check 91 283 55 0
  1; override_check 0 findings (26 overrides, 199 hooks); the determinism audit at -O0 and -O2, both host binaries: 0
  findings; trap 0; ODR 0 outside the baselines (-O0 4 of 4, -O2 5 of 9); the win32 and Linux builds link at -O0 and
  -O2. Nothing the simulation reads changed (the hub, its menus and two pc/ui layouts), so no classic race or sync test.
- **The hub's `--self-test`:** every suite OK; presence's fork issue #54 case redone for a host who never readies
  (the line-up: host, then the others by when they readied), and a new check: a lobby whose partner is ready starts
  with the host never pressing Ready.
- **Linux loopbacks** (the stub on port 48700, an HTTP-only partner, the client on the software back end; Snow Jam
  Race, `heats 2`, points; the base and this round's builds, each with its own stub):
  - before: the Last match card "DNF" for all six; the host's row "Waiting" with a Ready button, Start refused
    until they ready;
  - after: 18 / 18 / 10 / 10 / 4 / 2 pts in the server's match places (its "match:" line: places 1-6, totals 18 18
    10 10 4 2), Show gaps "-0 / -8 / -8 / -14 / -16 pts" in red, the Match results screen the same; the host's row
    the HOST tag, no Ready prompt, Start waits for the partner (the button names them) until they ready, then the race.
- **Windows loopbacks** (hub_check, win32 -O2 D3D11, 1920 x 1080 windowed; a lobby of two on Garibaldi (SSX Tricky),
  `heats 1`, the stub with the packs converted from the user's discs and the course's thumbnail made by the game's
  run): this round's exe and stub PASS (the track hash the same on server and client, the records read back); the
  thumbnail in the lobby's race card, Match found, the loading screen and the Results; the host's row the HOST tag.
  The base's (e6f318ae) the same run: the empty box on those four screens, the host "Waiting" with a Ready button.
  A Linux 2-heat Jam (total) on Schizophrenia: the Last match shows the totals over the heats, and SSX 3's picture
  stays on the lobby, Match found and the loading screen.
- **The cards** (fork issue #78): the Track Packs menu and the online browser at 1920 x 1080, 2560 x 1080 and
  1440 x 1080: the line under the name inside the card, clear of the cut corner, on every card; before (16:9) the
  first letter on the cut (Ruthless Ridge's "Race", SSX (2000)'s "3 modes").

## 49. HUI: the backcountry Race's AI riders, the leaderboards' pack thumbnails, Start event (round HUI, 2026-12-15)

Three fixes from the user's 0.8.0 play test (fork issues #83, #84, #85); fork commits d6618f16 .. 5db84039 (on
3ddf799b; renumbered at landing).

### 49.1 A backcountry Race lobby starts with AI riders off (fork issue #83; pc/hub, tools/online/hub_stub.py)
**How the AI riders rule was kept (round PM, section 38):** per lobby on the hub (`settings.rules.ai`, fitted to the
event: only a race takes AI riders), set by the host's client, which sends the whole rules with every change. The
client reset the rules to the event's defaults when the event changed (a race and a trick event, Free Ride), so the
AI riders came back on whenever a race was picked again, the host's Off lost; the backcountry's Race (Happiness,
Ruthless, The Throne at 14-16) and a course's Race are one event (Race), so the rule carried over between them. The
next lobby started from the last lobby's settings in this session (Create Lobby's remembered choices); the save's
`lobby_rules` line has no `ai` field, so after a restart the rule was read back uninitialized (in practice on).
**Now:**
- **The default follows the track** (`PcHubRulesAiDefault`): on for a race on a course (SSX 3's and Track Packs'),
  off for the backcountry's Race (a 1v1 in the 2003 game; MODES_ONLINE.md 16), none for the other events.
- **The host's choice holds for the lobby** (`PcHubLobbyAi`, `PcHubLobbySetAiChoice`): the Rules sheet's AI riders
  row records it with the lobby's id and code; every later pick in that lobby (the browser, its pop-out, the Rules'
  Mode and Location rows) takes it, whatever the track and across other events (Free Ride, a Jam, then a race
  again: the host's value). Until the host chooses, each pick takes the new track's default. It is not saved and not
  carried into the next lobby: Create Lobby starts at its track's default (`PcHubLobbyCreate`).
- The Rules sheet's Mode row help for the backcountry's Race says "AI riders only if the host turns them on" (a
  Marathon run's: "no AI riders"); the race card's line and the open slots ("Stays empty") follow the rule as before.
- `SSX3_HUB_TEST`'s `rules:` takes the lobby's rule unless it names `ai=` (then that is the host's choice).
- The hub's lines without `ai` (an older service) read the track's default; `Load` starts the save's lobby rules
  from the defaults (the uninitialized `ai`).
- **The hub (hub_stub.py):** `rules_default(event, fmt, location)` gives the same default (the service's own: presets
  such as `bcrace`, a Race object without rules, a client that sends no `ai`); every client sends its `ai`, so the
  hub keeps whatever the host's client sends. **Versions:** the client alone fixes the issue with today's hub; the
  hub's change keeps the service's defaults in step and ships with the next release's hub (with 49.3's texts). A
  0.8.0 client on the new hub still sends its `ai` (on): unchanged for it.
- **Open:** a rider who takes the lobby over as host has made no choice yet: their next pick takes the new track's
  default (carrying the choice in the lobby's rules would need a protocol field).

### 49.2 The leaderboards' Track Packs courses show their thumbnails (fork issue #84; pc/hub/hubrecords.cpp)
**The cause:** the Records tab's picker (the boards' list on the left; the lobby's board sheet has no list) asked
for each row's picture by location (`PcUiCourseThumb`: SSX 3's COURSPIC.BIG, locations 0-16). A Track Packs board is
location 22 and carries its course's `engine` (the API's board, round TO), so SSX Tricky's and SSX (2000)'s rows
kept the empty box.
**The fix:** a board with an engine shows its course's thumbnail (`PcUiThumbImage`, the small slots: the one the
game made on this PC from the player's disc, THUMBNAILS.md, as the track browser's card); a Track Packs "peak"
(SSX Tricky, SSX (2000)) starts the thumbnails' run when one is missing (`PcPackmanThumbs`, as the browser and the
Track Packs menu do; round AV2: no longer, the SSX3+ launcher runs it) and reads them in as they come. A course this PC has no thumbnail for (its pack not added, the
run not done yet) keeps the empty box. The board panel on the right has no picture (unchanged).

### 49.3 The start button says Start event (fork issue #85; pc/hub, tools/online/hub_stub.py)
The host's button read "Start race" for every event. It reads **"Start event"** ("Start event  (waiting for
NAME)"), in the lobby's sentence case (Change track, Leave lobby, End match); the old h1 pages (`online_ui = h1`)
"Start Event" in theirs. The other texts every event shows that named the race (the event may be a Jam, a Showoff,
Free Ride or a trick event):

| Where | Before | After |
|---|---|---|
| lobby: Ready's help | Tell the host you are set to race. | Tell the host you are set to ride. |
| lobby: a guest's prompt bar | The host picks the track and starts the race. | ... starts the event. |
| lobby: the Rules sheet's subtitle | Every rider sees these on the race card. | Every rider sees these in the lobby. |
| lobby and hub: the rejoin button | Rejoin race; "Your race is still on ..."; hub: "Race N is still on ..." | Rejoin event; "Your event is still on ..." (no race number) |
| lobby and hub: a refused rejoin | That race is over. | That event is over. |
| Quick Match's vote (button, prompt) | Race again | Ride again (Quick Match runs the trick events too) |
| Match found's prompt | No accept step: the race loads by itself. | ... the event loads by itself. |
| hub: the online line | N riders - N races | N riders - N events |
| hub: errors | Update the game to race online; "... what SSX 3 Online races with" | ... to play online; "... what SSX 3 Online uses" |
| hub: the Riders rule | Each online race gives you ... | Each online event gives you ... |
| loading screen, a late join | Joining the race...; Caught up - in the race | Joining the event...; Caught up - in the event |
| failure popups | Race called off / did not start / over; ... so the race ended ...; Rejoin Race | Event called off / did not start / over; ... so the event ended ...; Rejoin event |
| h1 pages | Start Race, Rejoin Race, No race to rejoin, "Start the race." | Start Event, Rejoin Event, No event to rejoin, "Start the event." |
| play.sh's restart prompt (ssx3.bat) | Rejoin Race, if your race is still on | Rejoin event, if your event is still on |
| the hub's refusals (hub_stub.py) | That race is over.; That lobby is racing. Try again after the race.; The race is starting.; The race is under way. | That event is over.; That lobby's event is under way. Try again after it.; The event is starting.; The event is under way. |

Kept: "race server" (the server's name for every event), the texts only a race shows (the AI riders help, the
race tips on the loading screen, Quick Match's Race tile, "NEXT RACE" on a race's card), the logs (the tests read
them).

### 49.4 Checks (round HUI)
- **Gates** (rebased on 3ddf799b): elf_check byte-identical; fmt 0 short; pun_check 91 283 55 0 1; override_check 0
  findings (26 overrides, 202 hooks); the determinism audit at -O0 and -O2, both host binaries: 0 findings; trap 0;
  ODR 0 outside the baselines (-O0 4 of 4, -O2 5 of 9); ctor_order OK; the win32 and Linux builds link at -O0 and -O2.
  Nothing the simulation reads changed (the hub's rules, its menus and texts: the race's `ai` is the lobby's rule as
  since round PM), so no classic race or sync test. `hub_stub.py --self-test`: every suite OK, with the new checks
  (the fit over locations 0, 7, 14, 15, 16, 22: AI 1 1 0 0 0 1; the `bcrace` preset off; a host's `ai=1` at 14 kept;
  a backcountry Race with no rules: 2 riders).
- **Linux runs** (the made-up hub, `SSX3_ONLINE_HUB=fake`, software back end; the base's build and this round's):
  - Happiness, the Rules sheet's Mode row to Race: before "AI riders On" (the card "AI riders fill open slots", each
    open slot "AI rider at the start"); after "Off" ("Open slots stay empty", the slots "Stays empty");
  - the host turns the AI riders over, picks Free Ride, then Race again: before the host's Off lost (On again);
    after the host's On held (the log's `the host's AI riders choice: on (held for this lobby)`);
  - Create Lobby with Happiness's Race remembered (a seeded save): before On, after Off;
  - an R&B Slopestyle Jam lobby: the button "Start race (waiting for NAME)" / "Start race" before, "Start event
    (waiting for NAME)" / "Start event" after.
- **Leaderboards** (the stub on loopback with the packs converted from the user's discs and their thumbnails made on
  this PC; 55 boards): the SSX Tricky and SSX (2000) peaks show every course's thumbnail; the base's build the empty
  box on every pack row. SSX 3's peaks unchanged.

## 50. R1: rider levels and profiles in the hub (round R1, 2026-12-16; RANKED.md v2, built as its section 12)

### 50.1 The public API (v1)
- `GET /v1/riders/{name}/profile` (public; the rider's current name, case-blind; 404 "No such rider." for an unknown
  or deleted name): RANKED.md 6.2's profile. Signed out: `Cache-Control: public, max-age=60`, an ETag, 304 on
  `If-None-Match`; with an access token `you` is set and the reply is `private, no-store`. `?season=` picks the ranks'
  season (unknown: 404). Never an account id; another rider's level is `{"level": N}` only (no XP numbers).
- `GET /v1/me/profile` (the access token; 401 signed out): the same, with the level's numbers (`xp`, `into_level`,
  `level_xp`, `next_unlock`), each recent match's `xp`, and `private` {`xp_lines` (the last 20), `cooldowns` (null
  until R2), `owned` {titles, frames, banners}, `prefs`}.
- `PUT /v1/me/profile/prefs` (the access token): any subset of `hidden` (bool), `title` / `frame` (an owned id, null:
  the default), `banner` (an owned number: 0-5 for everyone, 6, 7 ... at levels 15, 25 ...), `featured_run` (one of
  the rider's own runs, not removed; null: none). 400 bad_request for an unknown field, a wrong type or something not
  owned. Answers `{"prefs": ...}`.
- **Hidden:** to everyone but the rider while `prefs_imported_at` is unset in the hub's state (every rider, from the
  first start of a 0.9.0 hub: the review's B1), then by the rider's own `hidden`. A hidden profile's `totals`,
  `courses` and `recent` are null; name, title, frame, banner, level, ranks and the records' top 5 stay.

### 50.2 race.results
Each human's row gains `level` (after the match; public, as in the lobby). The receiving rider's own row (and GET
/v1/races/{id}/results for that rider) gains `xp` {`gained`, `lines` [{why, xp}], `level`, `level_up`, `into_level`,
`level_xp`, `unlocked` [{kind, id, name}]}; no other rider's row ever carries XP. The award is logged per race
(`records: XP NAME +N (level L, up)`).

### 50.3 The internal API (the website)
- `GET /i/v1/accounts/{id}/profile?viewer=ID&season=` (`getAccountProfile`, ETag as the other reads): the profile as
  VIEWER (an account id, or none: a visitor) sees it; viewer = the account gives the private part, as /v1/me/profile.
- `PUT /i/v1/accounts/{id}/profile-prefs` (`putAccountProfilePrefs`, with --internal-writes; X-Actor, X-Reason): the
  website's /account choices, the same body and checks as the game's PUT; answers {prefs, changed}; logged.
- The export (`GET .../export`) gains `level` {level, xp}, `xp_events` (every event: at, run_key, heat, reason, xp,
  rules, source, voided), `unlocks` and `prefs`. The deletion removes the account's XP events, level, unlocks,
  ratings and penalties; its races and runs stay ("Deleted rider").
- The contract (web/contracts/internal-api.json) lists both operations and the schemas (`Profile*`, `ExportXpEvent`,
  `ExportUnlock`); ContractTests.cs tests each.

### 50.4 The offline commands (the hub stopped)
- `--import-profile-prefs WEB_DB --state FILE`: reads web.db's `profile_prefs` read-only (races_public 0: private on
  the website), sets `hidden` on those accounts (any hide wins: a rider hidden in the game stays hidden), sets
  `prefs_imported_at` and saves the state. R4's deployment runs it once, before the 0.9.0 hub starts.
- `--xp-rebuild [--dry-run] --state FILE` (results.db beside it, or --records): every XP event again from the tables
  (RANKED.md 7.2), voids applied; prints each account's change first (with --state: its name), then replaces the
  events and derives the levels and unlocks again. For a fix to the backfill or a rule's code; a new XP table
  applies forward only.

### 50.5 The fixture (40.7)
The races' XP comes from the live award (421 events); the state has `prefs_imported_at` set (the fixed clock) and
Nimbus (1003) hidden, so a visitor's read of 1003 has null stats and 1001's has them. Two runs stay byte-identical.

### 50.6 Checks (round R1)
RANKED.md 12.5.

## 51. R2: ranked in the hub (round R2, 2026-12-16; RANKED.md v2, built as its section 13)

### 51.1 The public API (v1)
- `POST /v1/queue {"ranked": "race" | "showoff"}` (the access token): a ranked search (leaving any other search).
  400 an unknown ladder; 403 `locked` {`level`} below the open season's gate (5 in the alpha) or banned; 409
  `cooldown` {`until`} after a leave or a no-show (5 / 15 / 60 min by the count in 24 h; both ladders); 503
  `no_ranked` with the records off or a race server before R2. With `--test-duos`, `"duo": NAME` searches as a duo
  with that signed-in rider (RANKED.md 13.2; parties will call the same group entry, `ranked_search_group`): 400
  `solo_only` for Showoff; 409 `busy`, `partner_busy`, `partner_locked`, `partner_cooldown`, `partner_build` (nothing
  of the partner's own) or `too_far` {`limit`}; 426 `old_build` (a client before 0.9.0).
- `queue.status` while searching ranked: `ranked` (the ladder), `found` / `needed` (counts, never names: `members`
  stays empty), `elapsed_ms`, `window` (in RP; null: unlimited from 60 s), `rank` (the rider's own), `ai_fill_in_ms`
  (Race; -1 when the group can't start), `early_start_in_ms`, `unranked_offer`, `duo`. A duo whose partner left
  the search: `state` idle, `reason` duo_left, `message`.
- `POST /v1/queue/unranked`: the searcher takes "Race unranked with them?" (two riders after 3 min); when both have,
  a Quick Match race of the two starts (AI filling, unranked).
- A ranked match starts with `match.found` as Quick Match's; no Race Again vote after it (each rider goes back to
  the hub); after a call-off the riders present are back at the front of the queue with their search time (a duo as
  a duo).
- `GET /v1/ranked/{ladder}?season=&page=&limit=&around=me` (public; ETag, 304; with the access token the viewer's
  row is `you`): {`ladder`, `season` {id, label, current, riders}, `total`, `page`, `limit`, `rows` [{place, name,
  deleted, label (Champion #N, Diamond I ...), rp, matches, wins, you}], `few` (under 10 placed riders), `around`}.
  Banned and deleted riders are left out; never an account id. 404 for an unknown ladder or season.
- The profile (50.1): each ladder's `state` (locked, unranked, placement, ranked), `placement` {played, of}, `rp`,
  `label`, `tier`, `division`, `in_division`, `champion_place`, `champion_gate` {opponents, of, matches,
  matches_of}, `peak` {label, rp, at}; `recent[]` gains the RP change split into place and catch-up; the rider's own
  `private.cooldowns` {until, reason}.

### 51.2 race.results
A ranked match's results carry `ranked` {`ladder`, `season`, `rated`, `why` when not rated (called off, crashed,
failed, too few riders, a records error)}; each rated human's row `ladder` {label, rp, change, place, catch_up,
before, promoted, demoted, placement {played, of}, placed_now}; a no-show's row (when the race ran) {no_show, change,
rp}. The hub logs `race N: ranked LADDER (SEASON): rated: NAME LABEL +N, ...` and each no-show.

### 51.3 The internal API (the website)
- `GET /i/v1/ranked/{ladder}?season=&page=&limit=&viewer=ID&around=me` (`getRankedLadder`, ETag): the public
  ladder as VIEWER sees it.
- `POST /i/v1/races/{run_key}/void` (`voidRace`, with --internal-writes; X-Actor, X-Reason; body optional
  {`account`: N (that rider's XP only), `undo`: true}): {`void` {run_key, account, kind match | xp, at, actor,
  reason, undone_at}, `changed`, `replayed` (the ladder season replayed, for a ranked match)}; logged in mod_log.
- The export gains `ratings` and `rating_events` (no account ids); the deletion removes them too. The contract and
  ContractTests.cs cover both operations and the new shapes.

### 51.4 The admin console and the offline commands
- `ranked void RUN_KEY REASON [--account N]`, `ranked unvoid RUN_KEY [--account N] REASON`, `ranked void-account
  WHO SEASON REASON`, `ranked replay SEASON [--dry-run]`, `ranked repeats [N]` (default 8 in a row), `ranked show
  WHO`.
- `--ranked-replay SEASON [--dry-run] [--model bt|pl] [--include-failed] --state FILE` (the hub stopped): the
  season again from its stored inputs, each rider's before / after printed, then the numbers rewritten.
- Options: `--ranked-season new|carry` (with a new --records-epoch: a new season with the soft reset, or keep the
  open one), `--ranked-level N` (the gate, stored with the open season), `--ranked-duo-rp RP` (300), `--test-duos`.

### 51.5 Checks (round R2)
RANKED.md 13.3.

## 52. S1: friends and presence in the hub (round S1, 2026-12-16; SOCIAL.md v2, built as its section 12)

### 52.1 The public API (v1)
Every call takes the access token and needs a rider name (403 `name_required`); with `--social off` each answers 503
`social_off`. Riders are named by their current rider name (case-blind, percent-encoded); **no account id in any
reply**. Errors are 409 `not_allowed` with the player's words unless named.
- `GET /v1/friends`: the social snapshot {`social`: {`friends` [{name, level, since, in_party, invited, presence}],
  `requests_in` [{name, level, at, quiet}], `requests_out` [{name, at}], `invites` [] (S2), `blocked` [{name, at}],
  `prefs` {requests, appear_offline, party_open}, `limits` {friends 100, requests_out 10}}}. `presence`: {`state`
  offline} or {state hub | searching | lobby | racing, event, format, course, riders, of, ranked, party, joinable,
  why}, joinable and why the viewer's own. Every social call below replies with the snapshot and a `result`
  (`sent`, `accepted`, `declined`, `cancelled`, `removed`, `blocked`, `unblocked`).
- `POST /v1/friends/requests {name}`: send, or accept theirs (crossing requests: `result` `accepted`). 404
  "No such rider."; "That's you.", "You're already friends.", "Unblock NAME first.", "Already sent.", "You have 100
  friends. Remove one first.", "You have 10 requests waiting. Cancel one first."; 429 `rate_limited` "Try again
  tomorrow." (20 a day); the receiver's choice or 50 waiting: "That rider isn't taking friend requests." (one body).
- `POST /v1/friends/requests/{name}/accept` | `.../decline`, `DELETE /v1/friends/requests/{name}` (cancel): 404 "No
  such request."; accept can meet the 100 friends.
- `DELETE /v1/friends/{name}`: remove (404 "No such friend.").
- `POST /v1/friends/{name}/join`: join their lobby (S2 adds the party): {`lobby`} as a code join; 404 "No such
  friend."; "They're offline." (Appear offline too), "They're not in a lobby.", "They're searching.", "Their event
  is under way."; the lobby's own refusals (full, Showoff's two, under way); "You can't join that lobby." for a block
  either way with any member, a removal or Code only (also on `POST /v1/lobbies/{code}/join` for a block or a
  removal). 503 `maintenance` and 426 `old_build` as a code join.
- `GET /v1/riders/recent`: {`riders` [{name, level, last_raced, course, friend, sent, wants_you, blocked}]}: the
  rider's lobby's members first (last_raced null), then the riders of its races in the last 30 days (newest first;
  not failed or called-off races; deleted and banned riders left out; 20 at most). A pre-route dispatch (results.db
  read outside the hub's lock). Records off: 503 `records_off` with the lobby's members in `riders`.
- `POST /v1/blocks {name}` / `DELETE /v1/blocks/{name}`: block ("You have 100 blocks."), unblock (404 "No such
  block.").
- `PUT /v1/me/social {requests: anyone | friends_of_friends | nobody, appear_offline, party_open}` (any subset): 400
  `bad_request` for an unknown key or value.
- `GET /v1/status` gains `features` (["social"] when on) and `instance` (16 hex digits, new at each start); its
  `online.riders` leaves Appear offline riders out. `POST /v1/lobbies` defaults to visibility 1 (friends can join).
- Reserved rider names gain `requests` and `recent`. A released name is held 30 days for its old owner: 404 on every
  call naming it, 409 `name_taken` to anyone else (`GET /v1/names`, `PUT /v1/me/name`, the internal rename), a dev
  sign-in refused.

### 52.2 The event stream
`friends.updated {social}` (the snapshot): coalesced to one a second per rider, only when its hash changes (a reply's
snapshot counts as sent; an invite's `expires_in_ms` out of the hash); nothing to a racer (a race not done), one right
after its `race.results`; a stream's open forgets the hash (a snapshot at the next sweep).

### 52.3 Files, options and the admin console
- `hub_state.social.json` beside `--state` (0600, fsync, retried on failure; SOCIAL.md 12); `hub_state.json` gains
  `names_held`.
- `--social on|off` (default on): off answers 503 `social_off`, pushes nothing and reports `features` []; the file is
  kept and loaded; blocks still refuse lobby joins.
- The admin socket: `social WHO` (counts only: friends, requests in and out, blocks made, blocked by, appear offline)
  and `social clear-requests WHO` (the rider's outgoing requests dropped). The log: social actions by account id, a
  block with no target.
- The export gains `social` (friends, delivered requests_in, requests_out, blocks, the declines made, prefs); a
  deletion drops every social row; a ban drops the rider's requests and hides it until the unban.
- The internal status's `signed_in` leaves Appear offline riders out (the website's "riders online").
- Tests: `hub_bots.py --friends [--block A:B]` (SOCIAL.md 12's loopback check); `hub_fuzz.py` includes the routes.

### 52.4 Checks (round S1)
SOCIAL.md 12.

## 53. R3: ranked, levels and profiles in the game (round R3, 2026-12-16; RANKED.md v2, built as its section 14)

### 53.1 What the client reads and sends
- `GET /v1/me/profile` (yours: shown on the Profile tab, the Ranked tile's state, the XP bar's frame) and
  `GET /v1/riders/{name}/profile` (another rider's sheet), each kept a minute (`PcHubProfileFetch(name, force)`;
  three slots: yours and the last two others). `PUT /v1/me/profile/prefs` with only what changed (`hidden`, `title`,
  `frame`; "" clears to null), then yours again.
- `POST /v1/queue {"ranked": "race" | "showoff"[, "duo": NAME], "region", "riders"}` (`PcHubRankedStart`); `POST
  /v1/queue/unranked` (the offer taken). The errors' words: `locked` -> kPcHubRankedLocked, `cooldown` ->
  kPcHubRankedCooldown (your profile read again for the cooldown's end), `no_ranked` -> kPcHubRankedOff, the
  partner's (`partner_*`, `busy`, `too_far`, `solo_only`) -> kPcHubDuoRefused.
- `queue.status`'s ranked fields into `PcHubQueue` (`ranked`, `ladder`, `found` / `needed`, `windowRp` (-1: any),
  `earlyStartInMs`, `unrankedOffer`, `duo`, `rankLabel`, `reason` / `message` for duo_left); match.found's `ranked`
  and each rider's `rank`; race.results' rows' `level` and `ladder`, your `xp`, the `ranked` block
  (`PcHubLastRace.ranked / ladder / rated / why / xp`, `PcHubStanding.level / ladder`).

### 53.2 The toast queue (shared with S3)
`PcHubToast(text, kind, tone, ttlMs, key)` and `PcHubToastsWaiting()` (hub.h): RANKED.md 14.1. Pumped once a frame
in `PcHubUpdate`; pc/ui's `PcUiToastShowing()` says when its toast has gone. Log lines: `ui: toast: TEXT` (shown),
`ui: toast expired unshown: ...`, `ui: toast folded (N more): ...`, `ui: toast dropped (the queue is full): ...`.

### 53.3 The screens (RANKED.md 14.1)
The Play column's rows and their numbers (y 186; Rejoin 127.2; Quick Match + Ranked 172.8; Match options 52; Create
+ Join 127.2; gaps 14), logged as `ui: play: the column ends at y N (the toasts' foot: 948)`; the Ranked tile
(`ui: play: ranked tile: STATE, LADDER[, N of M]  (small line; second line)`), the ladder choice (`rl0`, `rl1`),
the unranked offer's dialog; the Profile view (`ui: profile: NAME|you: SECTION, level L, race X, showoff Y, stats
shown | keeps their stats private[, a match's detail]`), its items `psec0..5` (sections), `pc0..` (courses), `pm0..9`
(matches), `t0..` / `f0..` (titles, frames), `pn`, `pa`, `pr`, `ph`, `ps` (Account); the roster's action sheet
(`ui: lobby: the action sheet of NAME (Profile[, Remove])`); the Last match card's rows `lr0..5` (a human's profile);
a Records board's rows `rr0..9`, `ra0..` (the rider's profile); after a ranked match `ui: lobby: search ranked
LADDER again`.

### 53.4 Buttons (SOCIAL.md 6.5)
Play tab: Confirm the tile (Ranked: the ladder choice, or its search's cancel), Square Quick Match or any search's
cancel, Circle Match options. Lobby: Confirm a rider (the action sheet), Square Ready / Ride again (after a ranked
match: Search again). Profile: Confirm the row, Square the courses' order (Courses), Back a match's detail, then
Play. A profile sheet: Back or Circle closes it. Spatial navigation and the mouse as on every pc/ui screen.

### 53.5 Test steps and checks
SSX3_HUB_TEST gains `ranked:race|showoff[:DUO]` (waits for the reply; logs the search or the refusal), `unranked`,
`profile:NAME|me` (reads and waits; logs hidden / shown), `hide:1|0`, `toasts` (waits until the queue is empty and
nothing shows), `open:rider:NAME|me`, `open:ranked`, `open:profile`. hub_check.sh `--ranked LADDER --bots N
--humans N+1`: RANKED.md 14.3. Round R3b: `open:banner` (a stand-in for S3's invite banner on the Play tab, for the
column's worst case in frames) and the Fake's `rejoin` (the Rejoin tile); the frames and fixes: RANKED.md 14.4. New
log line: `ui: match found: race N called off: back to the ranked search`.

## 54. S2: parties, invites and ranked duos in the hub (round S2, 2026-12-16; SOCIAL.md v2, built as its section 13)

### 53.1 The public API (v1)
Every call takes the access token and needs a rider name; with `--social off` each answers 503 `social_off`. Riders
are named by their current rider name; **no account id in any reply**. Errors are 409 `not_allowed` with the player's
words unless named. The party's JSON: {`leader` (name), `open` (the leader's party_open), `state` hub | searching |
lobby | racing (the leader's), `members` [{name, level, riders, looks, leader, you, away, busy}]}, or null.
- `GET /v1/party`: {`party`, `reason` ""}. `GET /v1/me` gains `party` (null with `--social off`).
- `POST /v1/party/invite {name}`: a party invite to a friend (no party: a party of one, you leading, while it is
  pending); the social snapshot, `party` and `result` `invited`. 404 "No such friend."; "They're offline." (Appear
  offline too), "Invite after their event.", "They're already in your party.", "Your party is searching.", "Not during
  an event.", "Your lobby is full.", "Your party is full.", "Already invited."; 429 `rate_limited` "Too many invites.
  Try again in a minute." (10 a minute). Undelivered invites answer the same (SOCIAL.md 13).
- `POST /v1/lobbies/{id}/invite {name}`: a lobby invite from any member (as good as the code): the snapshot, `result`
  `invited`. "You are not in that lobby.", "They're already in your lobby.", "The event is under way.", "Your lobby is
  full.", "Already invited." and the friend's refusals above.
- `POST /v1/invites/{id}/accept`: a party invite: the snapshot, `party`, `result` `joined` (and `lobby` when the party
  is in one); a lobby invite: the snapshot, `lobby`, `result` `joined` (a leader's party comes along, or the call is
  refused as a join). 410 `gone` "That invite has expired." (expired, used, never delivered, the place gone, full or
  under way, a block since: one body); "X's party is searching.", "Try again after your event.", "Leave your lobby
  first.", "Cancel your search first."; a party leader's lobby accept meets the party checks of `POST /v1/queue`
  below.
- `POST /v1/invites/{id}/decline`: the snapshot, `result` `declined` (the inviter's next invites to you kept
  undelivered for 10 minutes; a party of one ends with its last invite).
- `POST /v1/party/leave`: {`party` null, `reason` ""} (you stay in your lobby, if any). `POST /v1/party/kick {name}`
  (the leader; also out of the party's lobby; the removed list): {`party`}; "Only the party leader can do that.", 404
  "No such member.", "Not during an event.". `POST /v1/party/promote {name}`: {`party`}; the same, and "Not during a
  search.".
- `PUT /v1/me/busy {busy: "customizing" | ""}`: {`busy`, `party`}; 400 `bad_request` for another value. Lasts 10
  minutes.
- `POST /v1/friends/{name}/join`: the friend's party first (a party of 2 or more you aren't in, when it admits you:
  {`party`, `result` `joined`, `lobby` if it is in one}; refusals: "Their event is under way.", "Their party is
  searching.", "Their party is full.", "Their lobby is full.", "You can't join that party."), else S1's lobby join
  (a friend in the hub with no party: "They're not in a lobby.").
- `GET /v1/friends`: `invites` [{id, kind party | lobby, from (name), expires_in_ms, party {riders} | lobby {event,
  format, course, riders}}] (delivered, still good, newest first); friends rows' `in_party` and `invited` are real;
  presence's `party` is the friend's party size (2 or more) and `joinable` / `why` count the party.
- `POST /v1/queue` from a party: the leader's search is the party's one entry (Quick Match), or with `{ranked: race}`
  the duo's (a party of 2); 409 `party`: a member's call "Your party leader starts the search.", "Leave the lobby
  first.", "Waiting for X (customizing).", "X is in an event. Try again after it.", "X needs the update.", "X's game
  data differs from the service's.", "Showoff Quick Match is 1v1: make a Showoff lobby for your party.", "Ranked Race
  takes duos.", "Ranked Showoff is solo."; a duo's R2 refusals in words (`partner_locked`, `partner_cooldown`,
  `partner_build`, `partner_busy`, `too_far` with `limit`). `DELETE /v1/queue` by any member ends the entry.
- `POST /v1/lobbies` from a party: the leader only (a member's 409 `party` "Your party leader makes the lobby."), the
  party in it with the leader hosting; "Your party is N: a lobby holds M."; a party of 3 or more with a saved Showoff
  gets Jam and `notice`. `POST /v1/lobbies/{code}/join` from a party: the leader's whole party, or 409 `full` "That
  lobby has N open spots: your party is M.", "You can't join that lobby." (a member's: 409 `party` "Leave your party
  to join another lobby."). `POST /v1/lobbies/{id}/leave` by the leader takes the party out.
- `POST /v1/races/{id}/vote` from a party member: 409 `party` "Your party leader decides."; the leader's counts for
  each present member.
- A rider may take back its own held name at once (no rename cooldown, none started).

### 53.2 The event stream
- `party.updated {party, reason}`: to each member on any change (reason: "X joined the party", "X left the party", "X
  lost connection", "You lead the party now", "X removed you from the party", "Your party went on to the next race
  without you", "You left the party: your game restarted", a duo's "X missed the start: you're back in the search
  alone" / "You missed the start: you left the party", ...); `party` null when you're out. Held while racing, sent
  right after `race.results`.
- `lobby.left {reason}` (a toast): a time-out, the leave after a restart, the party's moves, a party removal.
  `lobby.kicked` (the host's kick) is unchanged.
- `queue.status` idle with `reason` "party" and `message` ("X cancelled the search", "The search stopped: X left the
  party", ...): a party's search stopped.
- `friends.updated` carries the invites (an invite's `expires_in_ms` out of the hash).

### 53.3 Options, files, tests
- No new option or file: parties and invites live in memory (a restart ends them). `--member-timeout` is the party's
  time-out too.
- The log: party actions by account id.
- Tests: `hub_bots.py --social --lead-party N [--solo-gap S]` (with `--ranked race`: a duo; `--matches N`);
  `hub_fuzz.py` includes the party routes and a party warm-up.

### 53.4 Checks (round S2)
SOCIAL.md 13.

## 55. S3: friends, parties and invites in the game (round S3, 2026-12-16; SOCIAL.md v2, built as its section 14)

### 55.1 What the client reads and sends
- At every event stream open: `GET /v1/friends` and `GET /v1/party`; `GET /v1/riders/recent` when the Recent riders
  sheet opens. `friends.updated` {social} and `party.updated` {party, reason} replace the model; `lobby.left`
  {reason} takes you to the hub with the reason as a toast. `GET /v1/me`'s `party` and the status's `features`
  (`social`) and `instance` are read too.
- The calls (each reply's `social` / `party` applied as an event would be): `POST /v1/friends/requests {name}`,
  `.../requests/{name}/accept | decline`, `DELETE /v1/friends/requests/{name}`, `DELETE /v1/friends/{name}`, `POST
  /v1/friends/{name}/join` (with the riders and the data hash, as a lobby join), `POST /v1/blocks {name}`, `DELETE
  /v1/blocks/{name}`, `PUT /v1/me/social` (only what changed: requests, appear_offline, party_open), `POST
  /v1/party/invite | leave | kick | promote`, `POST /v1/lobbies/{id}/invite {name}`, `POST /v1/invites/{id}/accept |
  decline` (accept: with the riders and the data hash), `PUT /v1/me/busy {busy}`.
- The errors' words: `gone` (410) -> kPcHubGone, `social_off` (503) -> kPcHubSocialOff, `rate_limited` (429) ->
  kPcHubRateLimited, `party` (the queue's 409) -> kPcHubPartyRefused; the hub's message is shown as it comes.
- Names are validated before they go into a path (R3's rule); invite ids letters and digits only.

### 55.2 The model and the event ring
`PcHubGetSocial()`, `PcHubGetParty()`, `PcHubGetRecent()` (pc/hub/hub.h), `PcHubSocialOn()`; the events
kPcHubSocialChanged, kPcHubPartyChanged, kPcHubRecentChanged and kPcHubLobbyLeft. The HTTP back end's latest-wins
slots (SOCIAL.md 14): one social and one party snapshot under its lock, one marker each in the ring of 32 at most, the
drop path clearing the marker's flag, the drain handing over a slot whose marker was dropped.

### 55.3 The screens
SOCIAL.md 14: the Friends tab and its sheets (`pc/hub/hubsocial.cpp`), the party card and the banner on the Play tab,
the tiles by party size, the lobby's action sheet, open slots and visibility button, the profile sheet's buttons.
`pc/hub.txt`'s lobby line: `lobby MODE FORMAT VIS 1` (the 4th field its version; a 3-field line reads VIS 1).

### 55.4 Tests
- hubfake: `SSX3_ONLINE_FAKE=...,social[:empty|full|lead|member|six|invite]` (made-up riders only).
- SSX3_HUB_TEST: friend:NAME, accept:NAME, invite:NAME, acceptinvite, joinfriend:NAME, block:NAME, unblock:NAME,
  leaveparty, friends:N, party:N, busy:1 / busy:0; open:friends, open:social:recent | sent | blocked | settings |
  invite | actions:NAME | block:NAME | leave (frame dumps).
- `tools/online/social_check.sh --exe EXE --out DIR` (Linux loopback; its header lists the scenario) and
  `hub_bots.py --you NAME`.

### 55.5 Checks (round S3)
SOCIAL.md 14.

## 56. R5A: our own rank, frame and banner art; 0.9.0's polish (round R5A, 2026-12-16; RANKED.md 16)

- **The art in the game:** `pc/ui/uiart.inc`, generated by `tools/pc/brand/make_ranks.py` (never edited by hand),
  holds the rank badges, level frames and the star as one packed RGBA page (a base64 PNG) with each sprite's place;
  pc/ui/uiassets.cpp decodes it (pc/tracks/thumbs.cpp's PNG reader, now `PcThumbDecodePng`) into the UI atlas's rows
  2048 and up while the atlas is built (host/gfx/uipass.h: kGfxUiAtlasHeight 2560). pc/ui/ui.h: `PcUiArt(id, size,
  uv)` ("frame-ice", "badge-gold-2", "badge-champion", "badge-unranked", "star": the smallest copy at least `size`
  wide, else the largest), `PcUiArtFrame(id, &fill, &line)` (its name and fallback colours; unknown: plain),
  `PcUiArtBanner(n, &left, &right)` (0-9). Host-only (pc/): the PS2 build is untouched.
- **Where:** pc/hub/hubprofile.cpp (PcHubUiLevelFrame: the frame's sprite, else R3's hexagon; the rank rows' and
  chips' badges, BadgeOf; the header's banner stripe; Titles & frames), hublobby.cpp (levels: plain), hubplay.cpp
  (the 16:9 you-chip shows your frame; the name tags below the tab row at every aspect: tagTop 140).
- **hubfake:** your own profile owns every frame up to your level (`level:100`: all) and a banner by level; the
  made-up riders show banners 0-5.
- **The party loopback** (hub_stub.py's party self-test, step 13): its Race Again flaked about one run in six under
  load: the leader's yes counts for its two members, and with any solo's yes it carried the vote (4 of 6) before a
  member's own vote reached the hub, which then answered 409 not_allowed ("The vote is closed.") instead of 409 party.
  hub_bots.py's leader now waits (a condition variable, an event, 20 s at most) until each of its members in the race
  has tried its own vote; the vote can't carry without the leader (3 solo yes < 4). 0 of 60 runs failed after the
  change (7 of 40 before), with builds and the website's tests running beside it.
- **A party of one** tells its leader once (`party.updated`), not again on each of its invites (S2's leftover).


## 57. MM: the Play tab and Matchmaking (round MM, 2026-12-16; the user's mockup)

The user's mockup had Casual and Ranked tabs; mid-round the user merged casual and ranked (RANKED.md 19: every match
of 2+ humans is rated, two ratings, Race and Trick), so the sheet is one list and the ranked queue is behind the
hub's `--ranked-queue`.

- **The Play tab** (pc/hub/hubplay.cpp): one big **Play** tile in the place of the Quick Match tile, the Ranked tile
  and Match options. It shows the last picks as chips, each with your rank in its rating ("Race", "Gold I"; "Jam",
  "Placement 3 / 5"; a second row when they don't fit); Confirm opens **Matchmaking**; **Square** anywhere on the tab
  searches the last picks again (Race the first time: the old one-press Quick Match). Create lobby and Join lobby are
  two smaller tiles (112 high), then alone the party line ("Party", "Invite >": the Friends tab; a party's card stays
  at the top of the right column). Rejoin and the invite banner keep their places. Help "Find a match."; the prompt
  bar Play, Search again, Main menu. The column's worst case (Rejoin, two rows of chips, the banner, the lobbies, the
  party line) ends at 865 of 948.
- **Matchmaking** (a sheet over the tab, one list): tick any of **Race** (6 riders), **Jam** (2-6 riders), **Showoff**
  (1v1), each with your rank chip in its rating: Race's for Race, the Trick rating's for Jam and Showoff ("Gold I" and
  the division's "72 / 100", or "Placement N / 5" before it places; none with Show ranks off). Options: **Trick
  events** (Slopestyle, Big Air, Super Pipe: which events Jam and Showoff may draw; one stays on) and the party
  ("Solo", or "Party of N", "leader picks"). No Courses row (the hub has no casual course pool). A party: Showoff
  "Solo only" (the hub's rule: a party plays Showoff in a lobby). Members read the party's search, tick nothing. The
  foot: "First match found wins." and **Search** (", N at once"; "Tick at least one" disabled). The picks are
  remembered. Prompts: Tick, Search, Back. No level gate, duo or cooldown lines: the hub reports none for a Quick
  Match search (a refusal shows as its toast).
- **Searching:** the Play tile becomes the search: "SEARCHING" and the time, a row per pick ("Searching"; "Found" for
  the pick that matched; a ranked search, the separate queue's, "2 of 6 found", "Starts in 0:12"), **Cancel**
  (Square) and **Change picks** (Matchmaking again; other picks search anew, the same picks keep their place). Other
  tabs show a slim strip under the tab row, "Searching: Race + Jam  1:24" (a click goes to Play), in the place of the
  docked pill. Help "Searching."; prompts Change picks, Cancel search, Main menu. Match found names the matched pick
  ("RACE", "JAM", "SHOWOFF"; an old hub's match "QUICK MATCH"); the plates read "Matchmaking".
- **What moved or went:** Match options' Mode and Format became the picks and the trick events; its **Track pool**
  went (the client sent `pool`, the hub never read it: Quick Match's Race takes the hub's pool, a trick event its first
  location) and so did **Region** (Auto only). The ladder sheet, the Ranked tile and Match options are gone; Circle
  does nothing on the Play tab now. "Quick Match" left the player's words (the plates, two social lines, the data
  mismatch popup); the news' default line now says Track Packs race in lobbies.
- **Hooks for round UR:** `PcHubShowRanks()` (pc/hub/hub.cpp; a stub returning 1) is the "Show ranks" setting's
  place: it hides the sheet's and the tile's chips. `RatingOf()` (pc/hub/hubplay.cpp) picks each row's rank: the Race
  ladder for Race, the Showoff ladder standing in for the Trick rating until UR's profile has the `trick` key.

### 57.1 The API (tools/online/hub_stub.py)
- `POST /v1/queue {"picks": [...], "region", "riders"}`: Quick Match picks (`{"mode": 0-3, "format": "" | "jam" |
  "showoff"}`), 1-8; or, with `--ranked-queue`, ranked ones (`{"ranked": "race" | "showoff"}`). Mixed is 400
  ("Casual and ranked searches can't run together."), and so is an empty list, more than 8, an unknown ladder or a
  mode outside 0-3. Duplicates are dropped. A body without `picks` (0.8.3's) runs as before, unchanged.
- **One row per account:** S.queue keeps one row per account (or party entry) with a list of keys (`queue_keys`;
  `queue_key` is the first). The account waits in every listed queue; a match removes its group's rows, so it leaves
  every other queue in the same step: no second Match found, no double booking. One match per tick, a multi-pick's
  keys shuffled (a fair draw). Cancel leaves all. Changed picks while searching are a new search; the same picks keep
  the place. A party's picks are one entry (a Showoff pick 409 party, as before).
- `queue.status`: the old fields from the first pick, plus `picks` [{the pick, found, needed, ai_fill_in_ms; ranked:
  window, early_start_in_ms, unranked_offer}]; the found status adds `pick` (the one that matched). Presence adds
  `picks` for a casual search.
- The log: `; picks ...` after a multi-pick's `queue: NAME (N searching)` line.
- **`--ranked-queue`** (off by default; RANKED.md 19.4): the ranked queue (4.1, 4.2: windows, early start, unranked
  offer, duos) answers only with it; without it a ranked search is 503 `no_ranked` ("Ranked search is off on this
  service."). Its multi-pick form works too (Race and Showoff at once, ranked Race first in a tick, a call-off back
  in all picks, the unranked offer only with Race among them); `hub_check.sh --ranked` and `ranked_check.sh` pass the
  option. The coordinator's early-start / 60 s fill rule for it waits in TODO.md (private notes).

### 57.2 The client
- pc/hub/hub.h: `PcHubPickBits` (Race 1, Jam 2, Showoff 4), `PcHubQueueRequest`'s `picks`, `events` and `ranked`
  (the separate queue's: Race 1, Showoff 2; a test step's); `PcHubQueuePick`; `PcHubQueue`'s `pickCount`, `picks[8]`,
  `matchedKnown`, `matched`; `PcHubMatch.pick` (the pick that matched, latched at match.found: PcHubSearchOver clears
  the queue at the hand-off); `PcHubRequest.search` (1 casual, 2 ranked); `PcHubSearch(q, ranked)`,
  `PcHubSearchLast()`, `PcHubPicksOf()` (a Jam or Showoff is one pick per trick event ticked), `PcHubShowRanks()`.
- `pc/hub.txt`: `matchmaking PICKS EVENTS RANKED` (an older file's `quick_match` mode and format migrate: a race to
  Race, a trick event to Jam or Showoff with that event).
- Logs for the frame checks: `ui: play: play tile: idle: Race Gold I, Jam Placement 3 / 5` (or `searching, race
  Searching, jam Searching`, `found, race Found, ...`), `ui: matchmaking: picks 3, events 7, solo, Race Gold I, ...`,
  `queue: search casual: picks N (...)`.
- hubfake: a search of several picks runs its first pick as the one search it knows (its counts and match); the
  others show beside it; the party's refusals as the hub's.

### 57.3 Tests
- SSX3_HUB_TEST: `picks:C.E.R`, `search` / `search:casual` / `search:ranked` (the separate queue's), and
  `open:matchmaking` (R3's `open:ranked` opens it too).
- hub_stub `--self-test`: matchmaking_self_test (24 checks: two ranked picks with one matching, both due in one tick,
  Cancel, a call-off back in all picks, changed and kept picks, refusals, Quick Match picks against an old client's
  Showoff, presence, a party of 2, the ranked queue off without `--ranked-queue`); the suites run with it on.
- `tools/online/hub_check.sh --picks` (the default Quick Match flow): you tick Race, Jam and Showoff, the partner's
  Quick Match is Race; check_picks: the three searched at once, one match found before race 1, the tile's found row
  Race's. `--ranked LADDER --both`: the separate queue with both ladders ticked (one match found); check_ranked reads
  the Play tile's rows in the place of the Ranked tile's line.

### 57.4 Checks (round MM)
- hub_stub `--self-test`: every suite OK (matchmaking 24 checks; ranked with `--ranked-queue` on).
- social_check.sh on Linux: 17 / 17 ok. Gates on the win32 -O2 build: determinism audit OK (linux, win32), traps 0,
  ODR 0 outside the baseline, fmt 0 SHORT, override 0 findings, pun at the baseline; win32 and Linux links OK.
  elf_check: the plain build's checksum OK and the hybrid build byte-identical (pc/ and tools/ only: no PS2 code).
- Frames: every state of the sheet, the tile, the search and the strip on Linux (4:3) and in Windows D3D11 (16:9 and
  4:3).
- `hub_check.sh --picks` on Windows (3 runs): check_picks ok each time (7 picks at once, one match found, on Race).
  Race 2 (the Race Again vote) passed in the first run; in the next two neither client voted in time (each got the
  15 s vote's open and close together, back from race 1 after it closed; the partner's flow is unchanged by MM).
  Windows interop was lost after that, so it wasn't run again; worth a rerun. `--ranked race --both` passed before the
  merge (one match found; the Play tile's counts).

## 58. UR: every match of 2+ humans rated in the hub (round UR, 2026-12-16; RANKED.md v3, built as its section 20)

- **Rated:** Quick Match, private lobbies, each heat of a heats series, a Marathon and Track Packs courses on the
  `race` or `trick` ladder (`race.ladder`, `rated_ladder`); Free Ride, solo, test races, a host's End match and a
  call-off unrated. The gap rule (+5 at most for a 95 % favourite) and the private lobby guard (5 results a pair a
  day) in `ranked_apply` / `ranked_guard_load`. RANKED.md 20.
- **Leaving:** rated last; Quick Match's cooldown from the second leave or no-show in 24 h (409 `cooldown`, a
  party's 409 `party_cooldown`); no-shows unrated, no RP lost; lobbies no penalty.
- **API:** ladders `race` / `trick` (`showoff` an alias for one release); the profile's `ranked.trick`, no
  `ranked_level`, no `locked`; recent rows' `ranked` and RP for every rated match. results.db: `rating_events.heat`,
  `race_heats.bot_end`, showoff renamed trick (migrated on open); the backfill rates the past once.
- **Round MM's ranked queue** (`--ranked-queue`, section 57) reads `showoff` as `trick` in its searches and picks;
  the profile's next unlock offers Ranked at level 5 only with it. `hub_bots.py --ranked` takes `trick`.

## 59. URC: the client under ranked v3 (round URC, 2026-12-16; RANKED.md 19, built as its 20.7)

- **Show ranks** (Profile > Account, under Hide my stats; Left / Right): default on, local (pc/hub.txt `show_ranks`;
  the hub has no key, RANKED.md 20.6). Off hides every rank and RP, yours and others': the Play tile's and
  Matchmaking's chips, Match found's line-up, the results' chips and "Not rated", the Placed / Promoted / Demoted
  toasts, the profile's header ranks, "Ranks this season", the matches' RP chips and the detail's RP line, other
  riders' sheets. Levels, XP, titles and records stay. Toast "Ranks hidden" / "Ranks shown". `PcHubShowRanks()`
  replaces MM's stub; test step `ranks:0|1`.
- **Race and Trick:** `kPcHubLadderTrick` (was Showoff); `PcHubLadderOf()` reads `trick` (and `showoff`, an older
  hub's), `PcHubLadderKey()` sends `trick`, `PcHubLadderName()` names it. Toasts name the rating: "Promoted: Platinum
  III (Race)", "Placed: Gold II (Trick)". Jam and Showoff picks show the Trick rating (`RatingOf()`).
- **Rated results everywhere:** race.results' `ranked` block for any rated match gives the rank lines (Quick Match,
  private lobby, each heat); match.found's `ladder` gives Match found's chips (`PcHubMatch::rated`, `ratedLadder`).
  `PcHubLastRace::ranked` now means "counts toward a ladder"; the separate queue's vote-less path, Search ranked again
  and its call-off reroute use the new `rankedQueue`. The Last match header says "Not rated" (": the day's limit" when
  it fits beside the course at that width) for a match that counts but was not rated. The profile's recent rows read
  `ranked` as the ladder string (the old flag read was always false on a string).
- **Texts:** profile: no "Locked: level 5" (a v2 `locked` block reads "Unranked this season"), no RANKED badge,
  "Ranks this season", "rated: Race" in a match's detail, "Place +2, catch-up +5: where you finished, and how far
  your RP is from your skill." Quick Match's 409 `cooldown` / `party_cooldown`: "Matchmaking cooldown", "You left
  matches today: matchmaking opens again soon." The no-show toast outside the ranked queue: "You missed the start: it
  counts as a leave." The ranked queue's texts stay behind `--ranked-queue`.
- **The Play tab's lobby tiles** (the user's trimmed mockup): Create lobby and Join lobby are titles only (84 high,
  was 112), the help line names them ("Host a private lobby.", "Join with a 6-character code.").
- **Results card:** the AUTO / AI badge moves left of a long score ("DNF  18600 pts") instead of over it.
- **hubfake:** Quick Match results rated (Race; a Jam or Showoff first pick rides a Slopestyle course on Trick, a
  Showoff with 2 riders), lobby matches of 2+ humans rated, each human's rank in match.found, no x1.25 XP, no Ranked
  unlock, no level gate; `ranked:guard` leaves a match unrated ("the day's limit").
- **hub_check.sh:** its ranked step and log patterns use `trick` for `--ranked showoff` (or `--ranked trick`).
- **Checks:** the gates (determinism 0 findings at -O0 / -O2, traps 0, ODR in baseline, fmt, override, pun at its
  baseline), elf_check (checksum OK, hybrid byte-identical). Linux 4:3 dumps with Show ranks on and off of every
  changed screen (Play tab, Matchmaking, Match found, Quick Match / Jam / Showoff / lobby results, the toasts, the
  profile's Overview, Matches, a match's detail and Account, another rider's sheet). The Linux loopback against round
  UR's hub (its ranked_check.sh, cases qm and jam with 2 humans for the 2-process limit, one with Show ranks off): a
  rated Quick Match race (`race.results: ranked race: rated`, match.found "rated race") and a 2-heat Big Air Jam on the
  Trick ladder (`ranked trick: rated`), ranked_audit.py OK. Windows D3D11 dumps and `hub_check.sh` wait for interop.
- **Round URC2 (the Windows checks, 2026-12-16):** D3D11 dumps at 1920 x 1080 and 1440 x 1080 of the Play tab (solo,
  a party's leader and member, the worst-case column: ends at 837 of 948), Matchmaking (ranks on and off, a party,
  none ticked), searching and the strip on another tab, Match found, the results (Race, a Jam on Trick), the
  profile's header, sections and Account with Show ranks on and off. The header's "TRICK" is whole at full size (its
  I, a 2-pixel stroke, was lost in the 640 x 448 Linux dumps only). Fixed: the Play tab's tiles showed through the
  Matchmaking sheet's rows ("Join lobby" inside the Jam row): the whole tab now fades under the sheet, as MM's side
  panel did, and the rider tags hide under it; the Show ranks help is shorter.
- **The Race Again vote (Quick Match) closed before anyone was back** (round URC2): since round PO (the podium,
  2026-12-14) a client comes back to the hub about 24 s after the race's end (the podium about 11 s, the results'
  time-out (10 s in the tests, 30 s for players), the 2.5 s hold), past the vote's 15 s (hub_check.sh, release_race.sh)
  or 20 s (the alpha's default): both clients got its open and close together on their return, and no Race Again
  could carry (hub_check.sh's race 2 failed; MM blamed the machine's load). Not MM's or URC's code. **Fix**
  (hub_stub.py): the vote stays open until a human of the race is back (its first GET /v1/me since the end), and each
  return gives it `--vote` s from then (`vote_returned`, `vote_due`), never past 75 s after the end
  (`VOTE_BACK_CAP`: the podium's 40 s cap, the results' 30 s, the return); the clients hear the new end
  (vote.updated). The self-test's party suite checks it (open until a return, `--vote` s from a return, once per
  human, the cap). With it, `hub_check.sh --picks` passed 3 runs of 3 and the default flow 2 of 2 on Windows (race 2
  from the vote each time). `hub_check.sh --ranked race --both` (the stub's `--ranked-queue`) failed only its own
  pattern: the stub logs "searches ranked race + trick" since UR, the check looked for "+ showoff" (fixed).

## 60. LM: the Last match panel, Freestyle, divisions upward (round LM, 2026-12-17; RANKED.md 21)

- **hub_stub.py:** the ladder key `freestyle` (`LADDERS`, `LADDER_NAMES`, `RANKED_MIN_HUMANS`, `RANKED_SIZE`,
  `rated_ladder()`); `LADDER_ALIAS` reads `trick` and `showoff` for one release; `Records.migrate_lm()` on open (one
  transaction, idempotent; RANKED.md 21.2); `rank_label()` upward (`Bronze I` 0-99 .. `Diamond III`, the gate's
  label `Diamond III`), the profile's `division` 1 (I) .. 3 (III); race.results rows' `best_heat`; a Showoff's or
  Jam's `match` keeps `scoring` / `heats` / `played`. Self-test: labels, the gate, `trick` and `showoff` read as
  freestyle, UR's migration ending at `freestyle`, records test 4c (a 2-heat Jam's `best_heat` and `match.scoring`,
  a 3-heat race's), test 12 (a schema-3 copy with `trick` rows in every table and a season's parameters: migrated
  on open, one log line, a second open changes nothing). ranked_sim.py's labels upward; ranked_check.sh,
  hub_check.sh (`--ranked race|freestyle`, `trick` / `showoff` still taken) and hub_bots.py say `freestyle`.
- **Client (pc/hub):** `kPcHubLadderFreestyle`; `PcHubLadderOf()` reads `freestyle`, `trick`, `showoff`;
  `PcHubLadderKey()` sends `freestyle`; "Freestyle" for the rating everywhere (the profile's FREESTYLE caption and
  rows, the toasts "Placed: Gold II (Freestyle)", Matchmaking's "Freestyle events", the separate queue's "Ranked
  Freestyle"); the profile reads `ranked.freestyle` (else `trick`, `showoff`). `BadgeOf()`: a label without a
  division is I. Parsed: rows' `best_heat` (`PcHubStanding::bestHeat`, -1 none), `match.scoring`
  (`PcHubLastRace::scoring`, `PcHubMatchScoring`) and `match.played` (`heatsPlayed`).
- **The Last match card** (hublobby.cpp `lastRace()`, RANKED.md 21.3): `LastCols` / `lastCols()` (the columns'
  headers: TIME, SCORE; TOTAL TIME, POINTS, TOTAL, BEST HEAT), `lastValue()`, `lastStamp()` (the stamp: a pale rim,
  a yellow face, both slanted 0.18, dark ink, 13 px bold; "#N Record" when it fits the column, else "#N"; its top 10
  px above the row over the best heat's column, 13 over a first column's bolder value (LM2), clear of the digits;
  its right edge 8 px past the column; the headers leave 30 px above the first row), `PcHubUiRankMark()`
  (hubprofile.cpp: the badge at 32 px and the RP change, or the placement's count), `xpBar()` (the gain in lime from
  where you were, "+N XP" after the bar, the level's XP right). The header's dot is a drawn 6 px circle (the font has
  no middle dot). The card is 40 px wider (16:9; the Riders panel 40 narrower), 64 wider at 4:3, 24 taller.
- **Art:** `tools/pc/brand/make_ranks.py` fills the pips with the division (I one, III three) and keeps the files'
  names: `badge-gold-3` / `gold-3.svg` is now Gold III with three pips (the pictures of 1 and 3 swapped);
  `pc/ui/uiart.inc` and the website's SVGs regenerated (only those changed).
- **hubfake:** `heats:N[:time|points|best|total]` (a match over 2-3 heats: each row's heats, total and best heat; a
  human on AUTO, the last DNF in the last heat, two board places: the first other human #1, yours #2);
  `level:N[:XP]` (XP into the level: the bar without a level up); `fill_ai:S[:H]` (H riders, you included, before the
  AI fill: 3-5, default 3). The made-up ranks upward (yours Gold III; Champion's gate on Diamond III).
- **Checks:** the gates on the final code at -O0 and -O2 (determinism 0 findings, traps 0, ODR in its baseline, fmt,
  override, pun at its baseline), elf_check (checksum OK, hybrid byte-identical), hub_stub's self-test (15 suites;
  once of four runs its ranked suite's "the loopback season: a replay equals the live ratings" failed and passed on
  the rerun; its failure path then crashes on `out.getvalue()`, `out` being a list: older than LM), `web/build.sh
  ci` after the rebase on WR. Linux 4:3 dumps, each frame looked at: a 3-heat Quick Match race of 6 (AI, AUTO, the
  last DNF, a placement rider, two stamps, XP without a level up), a 2-heat Jam (TOTAL / BEST HEAT), a Showoff, a race
  with Show ranks off and a level up, the profile's header (Race Gold III, Freestyle placement). **Windows D3D11
  dumps** (round LM2, after the interop came back) at 1920 x 1080 and 1440 x 1080 of the same five: the stamp's
  lower edge lay on the top of a single column's value (TIME, SCORE: bold 23 px); fixed (fork LM2: 3 px higher
  there, 2 px more under the headers), clear at both sizes. The scratch check for the user's game (`usergame.sh`,
  from URC) reported "none" without interop: it now fails closed.

## 61. RP2: replays in the hub (round RP2, 2026-12-17; REPLAYS.md 8, 13)

The code: tools/online/hub_stub.py, the section "round RP2" (before round R1's), `Race.keep_replay`, the schema's
`SCHEMA_4`, `Handler.replays_call`; tools/online/replays_check.py; `inputlog_check.py --any-build`.

**Flags:** `--replays DIR|off` (default `replays/` beside `--state`; the box: `/replays`, the unit's mount of
/srv/ssx3/replays; `off`, or no `--state`: no replays, race.results' `replay` null, /v1/replays 503 `replays_off`);
`--replays-cap MB` (2,048). Files: `<run_key>.ssx3il` (0600) in DIR; the saved ones' copies in
`replays-saved/` beside `--state`.

**The game's API** (signed in; the X-SSX3-Build header gives `plays`):

| Call | Reply | Errors |
|---|---|---|
| `GET /v1/replays/{code}` | `{replay: {code, run_key, track (as race.results'), track_hash (a Track Packs course's content hash, else null), event, event_name, format, heats, at, ended_at, kind, riders [{slot, name, deleted, ai, character, character_name, place, value, finished, dnf, auto, you}], build, build_label, plays (true / false / null), changed_in, changed_tick, ready, bytes, sha256, ticks, expires_at, kept, saved, can_save}}` | 404 `not_found`; 429 `rate_limited` (`retry_ms`) |
| `GET /v1/replays/{code}/log` | the file: `application/octet-stream`, `ETag` (the sha256's first 32 hex digits; 304 to a matching If-None-Match), `X-SSX3-Sha256`, `Cache-Control: private, max-age=86400` | 404; 409 `not_ready` (`retry_ms` 2000: the race server hasn't exited yet); 429 |
| `PUT` / `DELETE /v1/replays/{code}/save` | `{replay, changed}` (idempotent) | 403 `not_a_rider`; 409 `save_limit` (`max` 20); 404; 429 |
| `GET /v1/me/replays` | `{recent: [summary] (the rider's last 20 matches with a replay, newest first), saved: [summary] (newest save first), saved_max: 20}`; a summary: `{code, run_key, track, event, event_name, format, heats, at, place, value, kind, plays, changed_in, ready, saved, expires_at, kept}` | |

Every call: 401 signed out, 503 `replays_off`. `race.results` gains `replay` (the code, or null). The by-code calls
count against `ReplayLookups` (30 a minute per account and per address, then 10 minutes locked).

**The internal API** (40.5): `replay` on Race, RaceDetail (and `replay_info`: ReplayAdmin or null), RecordRow, BestRow
and ProfileRecent; ModEntry `replay`; the export's `replay_saves`; `GET /i/v1/replays/{code}`, `POST
/i/v1/replays/{code}/remove` and `/restore`. The fixture (40.7): every race has a replay (seeded codes, expiry
2036); Zephyr saved the alpha's first Snow Jam's (`4CN7SPTU`, checked `plays` on `0.6.1-alpha+f1x7u4e1`), the Metro-City
tie's is `changed` there at race tick 1234 (`PZNTJ8ZU`), the 2-heat Big Air Jam's is removed by ops (`J2SNSGUB`).

**The admin socket:** `replays [N]` (the folder against the cap, the newest N), `replays CODE`, `replays remove CODE
REASON`, `replays restore CODE REASON` (mod_log, actor ops), `replays checked BUILD CODE plays|changed [TICK|-]
[DETAIL]` (ssx3-ops replays-check's verdicts), `replays sweep`, `replays help`.

**Rules kept:** the records' lock (`RECORDS.mu`) is never held while taking LOCK; names via `rider_shown` under LOCK
after the records are read. A replay never stops a race or its results (`keep_replay` and `replay_reserve` log and
go on).

**Self-test** (`replays_self_test`, in `--self-test` after the input logs'): schema 3 -> 4 on a schema-3 copy with
round LM's migration done (the tables, one log line, the rows kept; a second open changes nothing); codes at a match's
end, none for Free Ride, a failed start, a called-off race or a crash with no log; the log at the exit (0600, its
facts; a damaged one or none drops its code; a Track Packs course's hash; a version 2 log); the API (the names from the
results and today's name, plays per build, the log, its sum and its 304, 409 while saving, 404 alike, 401); saves
(not a rider 403, the 21st 409, unsave); /v1/me/replays; the lookups' limit (the 31st 429, the address's other
account too, open again after); retention (30 days, a saved one kept until the current release no longer plays it)
and the cap (the oldest unsaved first; all saved: not kept); remove / restore (the admin socket, the internal API,
mod_log); the start's repairs; the release check (replays_check.py -> inputlog_check.py --any-build -> a fake race
server: MATCH, a version 1 hash-only difference, a changed race at its tick, a data refusal, a server that refuses
another build, one made on the build; the verdicts recorded through the admin socket; a second run checks only the
unknown one); an account's deletion. The fixture is deterministic (the internal self-test's check) and the
contract tests (`web/build.sh contract`) cover the new calls.

## 62. SF: the self-test's flakes and hang (round SF, 2026-12-17)

Three causes, each found by evidence (loops of the suites, then the cause injected on purpose):

- **This PC's clock steps.** In the WSL2 distro the wall clock goes back about 7 s and forward 6.5 s every 5.5 s
  (`time.time() - time.monotonic()` jumps; dmesg logs systemd-journald's "Time jumped backwards"; the distro's
  systemd-timesyncd and WSL's own time sync both set it). The suites' races last under a second, so a step reorders
  their `started_at` / `ended_at`: the ranked loopback season's replay walked one race last (its `ended_at` 7 s after
  the next ones'), `/v1/me/replays` listed older replays first, and once the cap dropped the wrong replay. No failure
  was a tie. **`--self-test` runs on its own clock** (`steady_clock`: the wall time at the start plus
  `time.monotonic`'s progress; main installs it as `time.time` for the suites). The hub keeps the system clock: a
  match lasts minutes, so only a step back of minutes could reorder two matches of one rider.
- **Timers across suites (the hang).** A Race Again vote's `vote_due` timer from one suite could fire inside a later
  suite that fakes `time.monotonic` (5000 s, 9000 s). It then re-armed itself for about 43 hours (`vote_ends` on the
  real clock less the fake now), and the process never exited. The internal suite's 16 votes fall due 20 s after it
  ends, 2 s after the matchmaking suite on a quiet PC, so a slower run puts them inside it. `--self-test` now runs
  the suites one by one and **cancels and joins every timer between suites** (`timers_stop`).
- **Vote timers held the exit.** The vote's timers were ordinary threads, so a process waited up to `VOTE_BACK_CAP`
  (75 s) for open votes at its end: `--fixture` took 75 s (the website's tests start it), `--self-test` 92 s for 37 s
  of suites, and the hub's own exit waited the same way. **They are daemon threads now** (`daemon_timer`):
  `--fixture` takes under a second and its 27 files are unchanged.

Also: the ranked suite's failure path crashed (the duo check had rebound `out`, the captured output, to a list); it
prints its evidence now (the races by `ended_at`, the riders the replay changed), as the replays check does (the
first race listed against the newest).
## 63. TV1: matchmaking's track vote and the match lobby (round TV1, 2026-12-17; TRACKVOTE.md v2, built as its 11)

The code: tools/online/hub_stub.py, the section "round TV1" (before the HTTP API: `Pending`, `mm_*`, `pending_*`),
`queue_step`, `Race.match_json` / `finish`, `start_race(vote=)`, the lobby verbs in `route`; hub_bots.py
`--trackvote`; tools/online/trackvote_check.sh (the Linux loopback). This section is the game's API for round TV2.

### 63.1 The capability: `X-SSX3-Features: trackvote`

A client with the vote's screens sends the header **`X-SSX3-Features: trackvote`** on every call, beside
X-SSX3-Build and X-SSX3-Data (tokens comma- or space-separated, any case, 256 bytes at most; later features add
tokens). The hub keeps each account's set from its newest call (`Account.features`; a call without the header clears
it). A match holds a vote, and ends in a match lobby, only when **every** human in it sent `trackvote`; otherwise it
is a **mixed match** (63.6). Party members count by their own calls. `--test-trackvote` (tests only) counts every
client as capable, so today's game rides in a vote, and keeps hub_bots.py's HTTP-only riders (AUTO at each race's end,
which otherwise reads as having left the match) for the match lobby (trackvote_check.sh).

### 63.2 The queue

The Matchmaking sheet's requests are unchanged (round MM's `picks`, HUB.md 57): one pick per ticked event, `format`
"" (Race), "jam" or "showoff". The hub now groups **per format**: a Jam or Showoff group needs one event all its
riders ticked (the overlap), and the vote's ballot draws from the overlap. queue.status keeps one row per pick (the
client merges by format already). A group forms as before (Quick Match's fewest humans: a Race 1, a Jam or Showoff
2; `--ai-fill`'s wait for a Race); when every human is capable, `queue.status` turns `found` (its `pick` the overlap's
first event) and `match.found` opens the vote.

**The pools** (TRACKVOTE.md 3.1): every track all the match's humans can ride.

| Format, tick | Tracks |
|---|---|
| Race | the 5 races, the backcountry's 3 (as races), the 3 Marathons (Peak 1, Peak 2, All Peak), each Track Packs race |
| Jam / Showoff, Slopestyle | the 3 slopestyle courses, the backcountry's 3, the 3 Marathons (Jam only), each pack's |
| Jam / Showoff, Big Air / Super Pipe | the 3 courses of that event (and a pack's, when one has the event) |

A Track Packs course is in the pool only when every human has the same conversion (`PUT /v1/me/tracks`' hash).
A matchmade Race fills with AI riders on every race track (the backcountry's too); a Marathon and the trick events
have none (the lobby's rule).

**The ballot** (3.2, 3.3): two tracks and Random. Left out while 2 or more tracks remain: each human's last 2
matchmaking tracks and, in a match lobby, its last track. At most one Marathon card, on about one ballot in 6
(`--marathon-share`, 0.15; never in a Showoff). Random draws a track that is neither on the ballot nor a Marathon
(the repeat rule applied, while 2+ remain).

### 63.3 The vote

**`match.found`** (to each human as the vote opens, and to a joiner as it joins):

```
{"match": {"id": 41, "from_lobby": false, "matchmade": true, "format": "race",  // "race" | "jam" | "showoff"
  "track": null,                       // null until decided
  "server": "...", "ping_ms": 1,
  "starts_in_ms": 17000,               // the vote's time left + the reveal (2 s; TV2p: or the server's timed
                                       // start): Loading's countdown
  "riders": [{"id", "name", "level", "progress", "riders", "looks", "order", "assigned", "rank"?}, ...],
  "vote": {
    "id": 41,                          // = match.id = the race's id later
    "state": "voting",                 // voting | decided
    "format": "race", "events": ["race"],    // the overlap (QUEUE_EVENTS order)
    "options": [
      {"option": 0, "random": false, "marathon": false, "event": "race", "count": 1, "voters": [1001],
       "track": {"pack": -1, "location": 16, "engine": "", "title": "The Throne", "mode": 0,
                 "type": "backcountry", "format": ""}},
      {"option": 1, ..., "marathon": true, "track": {"location": 14, "type": "marathon", "title": "Peak 1", ...}},
      {"option": 2, "random": true, "marathon": false, "track": null, "event": "", "count": 0, "voters": []}],
    "ends_in_ms": 15000, "seconds": 15.0,
    "votes": [{"id": 1001, "option": 0}],    // every vote so far (the voters' chips)
    "mine": -1,                        // this rider's option, -1 none
    "open_slots": 4,                   // joiners can still come (63.5); 0 when full
    "full": false}}}
```

A track is the lobby's track object (HUB.md 14.4; `type` from the tracks table: race, slopestyle, bigair, superpipe,
backcountry, marathon, pack). `event` is the race's event code word for that card (race, slopestyle, bigair,
superpipe, peakrace, peakjam, bcjam, ...): the event line under the card. Options are numbered 0..2; Random is the
last.

| Call | Reply | Errors |
|---|---|---|
| `POST /v1/matches/{id}/vote {option}` | `{match}` (as match.found's, `mine` set) | 400 `bad_request` (not an option); 409 `not_allowed` "The vote is closed." (decided, closed, or not in it) |
| `POST /v1/matches/{id}/leave` | `{queue}` (idle) | 409 `not_allowed` "You are not in that match's vote." |
| `GET /v1/matches/{id}` | `{match}`: the vote's while it votes, the race's after | 404 `not_found` |
| `DELETE /v1/queue` | `{queue}` | (also leaves the vote: an older client's Back on Match found) |

A vote may change until the end (the latest counts). `POST /v1/queue` from the vote leaves it first; so do a sign-out,
a game restart (`drop_stale`) and a lobby join.

**Events** (each carries `match`, as match.found's, for that rider):

- `match.vote`: a vote cast or changed, a joiner in, a leaver out (the riders, `votes`, `count`s, `open_slots`).
- `match.decided {match_id, option, track, random, match}`: the winner; `track` the drawn one when Random won.
  `match.vote.state` "decided" with `winner`, `track` and `drawn` ("" a majority, "tie" a tie drawn, "none" no
  votes). The race server starts now.
- then the race's own **`match.found`** (`track` set, `starts_in_ms` 2000: the reveal, `matchmade`, `format`, the
  decided `vote`), and **`race.ready`** 2 s later, as today (HUB.md 25). The race's id is the vote's. (Round TV2p:
  the countdown is the longer of the 2 s and the hub's estimate of its race server's start, and race.ready waits
  for its end: TRACKVOTE.md 15.)
- `match.cancelled {match_id, reason}`: the vote closed without a race. Reasons: "{name} left the match." (to the
  leaver's party mates: they are out too, idle), "Too few riders left: searching again." (to the others: back in
  the queue at their place, a `queue.status` searching follows), or the start's refusal in the player's words (idle).

**The rules:** the vote ends at `--track-vote` (15 s), or early when it is **full** (6 humans; a Showoff 2) and every
human voted. The most votes win; a tie draws fairly among the tied cards; no votes draw among all three (Random
included). The race server's slot is held from the vote's start (`--max-races` counts open votes), so a decided vote
never waits for a server.

### 63.4 The match lobby

After a voted match its riders go to a **match lobby**: the private lobby's object with `matchmade: true`, made at
the first match's end and kept for each next one. It has no host (`host` false on every row) and no settings; it never
shows in Friends (not joinable) and refuses joins by code (409 "That's a match lobby: it fills from matchmaking.").
`race.results` comes first (with `matchmade: true`), then `lobby.updated`. A rider who left the race (AUTO at its end,
as a party's Race Again reads it: SOCIAL.md 4.7), or who searched again meanwhile, is listed `left`:

```
{"lobby": {"id": 7, "code": "...", "state": "open",     // open | starting (its next vote and race) | closing
  "matchmade": true,
  "settings": {"track": ..., "rules": ..., "event": ...},  // the last match's (read only)
  "format": "jam", "events": ["bigair", "superpipe"],     // the format stays; the events: the riders' overlap
  "last_race": 41,
  "next_in_ms": 45000,                 // -1 until the first rider is back; then the time to the next vote at the latest
  "members": [{..., "host": false, "where": "results"},   // results | back | again | watching (round ML)
              {..., "where": "left"}]}}                   // left: the riders who left the match (listed until the next)
```

| Call | What | Reply / errors |
|---|---|---|
| `POST /v1/lobbies/{id}/back` | the client's lobby screen opened after the race (send it once, as the screen shows): `where` results -> back; the first one starts the `--again-wait` count. Round ML (70): `{watching: true}` when a watch of the match's replay starts from the lobby (`where` watching, from results, back or again: a Go again is cleared); `{watching: false}` (or no body) after it: watching -> back | `{lobby}` |
| `POST /v1/lobbies/{id}/again {yes: true}` | Go again (`where` again; counts as back) | `{lobby}`; 409 "Your group's next match has started." |
| `POST /v1/lobbies/{id}/again {yes: false}` or `/leave` | Leave: out, to the Play tab, no penalty | `{lobby: {state: "none"}}` |
| `GET /v1/lobbies/{id}/look` | as today | |
| `start`, `ready`, `settings`, `kick`, `end` | | 409 "A match lobby has no host: Go again or Leave." |

(`back` and `again` on a private lobby: 409 "Only a match lobby has that.")

**The next vote** starts when every rider picked Go again, or `--again-wait` (45 s) after the first rider got back,
whichever comes first (with nobody back, 75 s of results first). The lobby turns `starting`; its riders back in it
get `match.found` (a vote with `from_lobby` true), Go again or not (round ML, section 70: TV1 took only the Go again
riders); its free slots are open to matchmaking's searchers in the format (63.5), and a Race's AI fills the rest.
Riders still on the results (or watching the replay: round ML, 70) are **left out**: `lobby.left {reason: "Your
group started the next event."}` (the Play tab; they can search again), or `"Your match lobby closed."` when no next
vote starts (too few riders back, below); their later `back` is 409.
A joiner becomes a member when the vote is decided. After that race, `lobby.updated` again (`where` results for all).

**Too few riders:** a Jam or Showoff (round MF: a Race too) with one rider who wants to go again (the other left)
puts that rider back in the queue for the same format and its own events at once (`lobby.left` "Too few riders to go
again: searching again.", `queue.status` searching); so does the timer with one rider back (round ML), the riders on
the results told the lobby closed; a lobby left empty closes. The match lobby's riders leaving its vote leave the
lobby too.

**Ratings:** every match is rated as today; a match lobby's next races are recorded with `from_lobby` 1, so the
private lobby pair guard (RANKED.md 20: 5 rated results a pair a day) counts them. The first match counts as Quick
Match. **Race Again** never opens for these matches.

### 63.5 Joining and leaving during the vote

An open vote (`open_slots` > 0) takes searchers in its format each queue tick (1 s): a capable client, its party
whole and fitting, whose ticks cover each card's event and who has each card's Track Packs course. It gets
`queue.status` found and `match.found` (with the time left); the others get `match.vote`. Its joining time does not
extend the vote. A leaver's party leaves whole; a Race goes on with one human; a Jam or Showoff below 2 closes and its
other riders go back to the queue at their old place (`match.cancelled`, `queue.status`). Leaving a vote is a cancelled
search: no cooldown.

### 63.6 Mixed matches and older clients

A match with any human whose client lacks `trackvote` (0.9.2) starts at once as today: no vote, a random track from the
pool (never a Marathon), `match.found` without `vote`, Race Again after. An older client never sees the new events.
`--track` (tests) pins the course and skips the vote for everyone. hub_bots.py, release_race.sh's headless clients and
the checks keep working (they pin `--track` or run mixed).

### 63.7 Flags, logs, admin, tests

**Flags:** `--track-vote S` (15), `--marathon-share F` (0.15), `--again-wait S` (45), `--test-trackvote`.
**The hub log:** `match N: Jam (bigair): A, B; the vote: X | Y | Random; 15 s, 4 open`, `match N: B joined the vote
(3 of 6 ...)`, `match N: the vote ended[ early]: X 2, Y 0, Random 1; the winner: X[ (a tie: drawn)][, drawn: Z]
[type:loc]`, `match N: A left the vote`, `match N: closed (...)`; `lobby C: the match lobby of race N`, `lobby C: A is
back first`, `... goes again`, `... left out (results): the next event started` (or `: the lobby closed`), `match N:
lobby C goes again (Jam): A, B[ (back without a pick: B)]; ...`.
**The admin socket:** `races` lists the open votes (time left, the ballot, the votes) and the match lobbies (each
rider's `where`).
**Clocks and timers:** the votes and the match lobbies run on `time.monotonic` (this PC's wall clock steps: 62); a
vote's end is a `daemon_timer` (62), with `queue_step` deciding any vote past its end as the back-up.
**Tests:** `trackvote_self_test` (its own fake wall and monotonic clocks; no timers: votes end through `queue_step`;
37 checks: the pools and the race server's descriptor check for each track; one queue per format; the ballot, the
marathon share, Random, the repeat rule; votes, ties, no votes, the early end; the slot held, two formats on one
slot; joiners (events, packs, an older client, a party that doesn't fit); leavers; a party; a mixed match; the match
lobby, its timer and late rider, a joiner, the pair guard's input; too few riders; the header).
`trackvote_check.sh --exe EXE --server SRV --out DIR`: the Linux loopback (a real game client in a Jam vote with two
`hub_bots.py --trackvote` bots: Random wins and the race runs; the match lobby goes again, the game joins the next vote
from the queue, the Marathon card wins and the Marathon Jam starts).

### 63.8 Worked examples (TV2's screens)

**A Race vote** (two capable riders, then a joiner; hub times from the vote's start):

```
 0.0  queue.status {state: found, pick: {mode: 0, event: race, format: ""}}
 0.0  match.found  {match: {id: 41, track: null, starts_in_ms: 17000, vote: {state: voting, options: [The Throne,
                    Ruthless, Random], ends_in_ms: 15000, votes: [], mine: -1, open_slots: 4}}}
 1.2  (POST /v1/matches/41/vote {option: 0} -> {match: {vote: {mine: 0, votes: [{id: me, option: 0}]}}})
 1.2  match.vote   {match: {vote: {votes: [{me, 0}], options[0].count 1}}}
 4.0  match.vote   {match: {riders: 3, vote: {open_slots: 3, ends_in_ms: 11000}}}   // a joiner (it gets match.found)
15.0  match.decided {match_id: 41, option: 0, track: The Throne, random: false, match: {vote: {state: decided,
                    winner: 0, drawn: ""}}}
15.0  match.found  {match: {id: 41, track: The Throne, starts_in_ms: 2000, matchmade: true, vote: {...decided}}}
17.0  race.ready   {race: {race_id: 41, ...}}
```

**A match lobby** (after race 41; one rider slow on the results):

```
race end  race.results {results: {race_id: 41, matchmade: true, ...}}
          lobby.updated {lobby: {state: open, matchmade: true, next_in_ms: -1, members: [A results, B results,
                         C results, D left]}}
+8 s      (A: POST /v1/lobbies/7/back)  lobby.updated {next_in_ms: 45000, members: [A back, ...]}
+10 s     (A: POST /v1/lobbies/7/again {yes: true})  lobby.updated {members: [A again, B results, C results]}
+12 s     (B: back)  lobby.updated {members: [A again, B back, C results]}
+53 s     lobby.updated {state: starting, members: [A again, B back]}
          lobby.left {reason: "Your group started the next event."}         // to C
          match.found {match: {id: 42, from_lobby: true, vote: {state: voting, open_slots: 4, ...}}}   // to A, B
                                                                  // (round ML: B votes too, back without a pick)
          ... as above; a searcher may join; the next race's results bring lobby.updated again
```

## 64. RP3: replays in the game (round RP3, 2026-12-17; REPLAYS.md 5, 14)

The page and the flow: REPLAYS.md 14. The code: pc/hub/hubreplays.cpp (the tab, the band, the watch, the course
check, the cache); the rest:
- **Model and calls** (hub.h): `PcHubReplay` (the info: track, `trackHash`, event, format, heats, date, riders with
  names / AI / deleted / you / AUTO / place / value, build, `plays` (`kPcHubPlaysYes / No / Unknown`), `changedIn`,
  `ready`, `bytes`, `sha256`, `saved`, `canSave`, `kept`), `PcHubReplayRow`, `PcHubReplays` (recent, saved,
  `savedMax`); `PcHubLastRace::replay`. `PcHubReplaysFetch(force)` / `PcHubGetReplays()` / `PcHubReplaysState()`,
  `PcHubReplayFetch(code, maxAgeMs)` / `PcHubGetReplay(code)` / `PcHubReplayState(code)` (8 slots, least recently
  used), `PcHubReplaySave(code, on)`, `PcHubReplayDownload(code, file)`, `PcHubReplayAnswer(req, text, size)` (a
  download's or a save's answer: -1 while it runs), `PcHubReplayCodeFrom()` (any case, dashes and spaces dropped, the
  code alphabet), `PcHubReplayCodeShown()` (ABCD-EFGH). Events `kPcHubReplayChanged` (text: the code),
  `kPcHubReplaysChanged`; requests `kPcHubReqReplay`, `kPcHubReqReplayLog`, `kPcHubReqReplaySave` (flag 1 PUT, 0
  DELETE), `kPcHubReqReplays`; the errors of REPLAYS.md 14. Sign-out clears them.
- **Http** (hubhttp.cpp): `GET /v1/replays/{code}`, `GET .../log` (200: the body written with `SaveFsWriteAtomic`
  by the worker; 409 `not_ready`), `PUT` / `DELETE .../save` (403 `not_a_rider`, 409 `save_limit`), `GET
  /v1/me/replays`; race.results' `replay`; 404 `not_found` and 503 `replays_off` mapped to the errors above.
- **The Fake** (hubfake.cpp `replays:KIND`, repeatable): eight made-up replays (codes of the code alphabet; six of
  them yours, two saved; Tricky's Garibaldi with a made-up course hash; Metro-City changed in 0.9.3; Z9Y8XC7W a
  stranger's); race.results' `replay` K7QM2XPA, its log 4 s later. KIND: empty, full (20 saved: Save refused),
  preparing (the log never comes), changed (K7QM2XPA changed in 0.9.3 too), gone (every code 404), off (503), slow
  (3 s answers). A download copies SSX3_HUB_FAKE_LOG (a real input log). SSX3_HUB_FAKE_ARMED=1 (tests) arms a Fake
  process (`PcNetHubWanted`), so its watches run in the process; the Fake's race.ready has no connect token, so no
  race hand-off.
- **The view in this process** (pc/net nethub.h): `PcNetHubReplayOpen(log, names, slot)` (armed, no session: the
  viewer's state as `Boot` sets it for `--replay`), `PcNetHubReplayPoll()` (the frame hook's work with no game: the
  data hash, the log's open; then `kPcNetHubLoad`), `PcNetHubReplayAgain()` (Watch again: the race loads again),
  `PcNetHubReplayDesc()`, `PcNetHubReplaySlot()`, `PcNetHubReplayEnd()` (the session freed: the log, the viewer's
  state, rollback off, input back, the vblank rate 1; returns the outcome: 0 left, 7 the race changed). `ViewerOpen`'s
  refusal ends the session with its reason (`PcNetHubFailText`) instead of exit 6. pc/net/replayview.cpp:
  `PcReplayViewBegin / End / Outcome`; in the hub a leave asks the race's leave (`PcRaceLeave`) and race.cpp's
  race_hold leaves to the front end instead of `exit(0)`.
- **The pages:** hubplay.cpp's tab (`kTabReplays`; `PcHubNewHub(ui, kPcHubFocusReplays)` opens on it; the H1 home
  ignores that focus), its keyboard (`PcHubReplayKeyboard`, hubpage.cpp), its prompts (Select; Square: Remove on a
  Saved row; Triangle: Play); hublobby.cpp's `lastRace()` draws `PcHubReplayBand()` at the card's foot (the rows and
  foot above it, `PcHubReplayBandHeight()`), `PcHubLobbyOpenLast()` (back from a watch: the Last match view);
  hubrace.cpp's hook hub_return asks `PcHubWatchReturn()` first, `PcHubRaceReturning()` includes a watch,
  `PcHubStartGameModule()`; hub.cpp's `PcHubUpdate()` runs `PcHubWatchFrame()`; hubreturn.cpp's replay flavour;
  hubload.cpp's (plate "Replay", REPLAY and the code, every slot's load this PC's).
- **SSX3_HUB_TEST:** open:replays (the tab), then on it open:replay:CODE (as typed), open:saved, open:codekb (Enter
  code's keyboard), open:watch (Watch the replay shown). Item ids: `rc` (Enter code), `rr` / `rs` (the lists), `r0`
  .. `r19` (rows), `rw` / `rv` / `ry` (Watch, Save, Copy code), `rt` (Try again); the band's `lrc` / `lrs` / `lrw`.
  Log lines: `ui: replays: ...` (open, the list's state, the replay's state: `K7QM-2XPA: Snow Jam, watchable` or the
  reason), `replays: watch ...`, `replays: ... the game module loads the replay`, `back from replay CODE: left|watch
  again|the race changed; the Replays tab|lobby`, `ui: lobby: last match's replay CODE: preparing|watchable|...`.

## 65. TV2: the game's track vote and match lobby (round TV2, 2026-12-17; TRACKVOTE.md 12)

The screens and their choices: TRACKVOTE.md 12. The code: pc/hub/hubvote.cpp (the cards, the ring, the rider chips,
the late note) and pc/hub/hublobby.cpp (Match found's vote, the match lobby); the rest:
- **Model and calls** (hub.h): `PcHubBallot` (match.found's `vote`: id, decided, format, the cards
  `PcHubBallotOption` (option, random, marathon, track, event, count, voters), `endsInMs` / `endsAt` (the client's
  clock), seconds, mine, `openSlots`, full; decided: winner, `drawnTrack`, drawn 0 / 1 tie / 2 no votes) on
  `PcHubMatch::ballot`, with `matchmade`, `format`, `startsAt`; `PcHubLobby` gains matchmade, format, `lastRace`,
  `nextInMs` / `nextAt`; `PcHubMember::where` (`PcHubWhere`: Results, Back, Again, Left); `PcHubLastRace::matchmade`.
  Events `kPcHubMatchVoted` (match.vote, a vote call's answer), `kPcHubMatchDecided`, `kPcHubMatchCancelled` (text:
  the reason); requests `kPcHubReqMatchVote`, `kPcHubReqMatchLeave`, `kPcHubReqLobbyBack`, `kPcHubReqLobbyAgain`;
  sink `matchVote(m, kind)`, `matchCancelled(id, why)`. Calls `PcHubMatchVote(option)`, `PcHubMatchLeave()` (a match
  lobby's vote: the lobby too; no event comes, so the client clears it), `PcHubLobbyBack()` (once per event),
  `PcHubLobbyAgain(yes)` (Leave: out at once; the hub's silent close is expected), `PcHubInMatchLobby()`,
  `PcHubTakeLateNote()`.
- **Http** (hubhttp.cpp): `X-SSX3-Features: trackvote` on every call; match.found / match.vote / match.decided's
  `vote`, `matchmade`, `format`; match.cancelled; lobby.updated's matchmade, format, `last_race`, `next_in_ms`,
  members' `where`; race.results' `matchmade`; `POST /v1/matches/{id}/vote {option}` (its `{match}` answer applied as
  match.vote), `.../leave`, `POST /v1/lobbies/{id}/back`, `.../again {yes}`.
- **The client** (hub.cpp): a match.vote for a match not shown is dropped; lobby.left from a match lobby while you
  were on the results or back without a pick ("next" in the reason, or none) sets the late note instead of a toast;
  your own Leave's close is silent. hubrace.cpp's hook hub_return: a voted match's end opens the lobby screen (the
  match lobby), not the quick view. hubplay.cpp: the late note's dialog (`PcHubLateNote`; Search again searches the
  picks again). hubscene.cpp: `PcHubScene(..., places)` keeps each side's places (3, a Showoff's 1) during the vote.
- **The Fake** (hubfake.cpp `trackvote:KIND`, repeatable; with race:S for the match lobby): on (two riders vote the
  first card), jam / showoff (the format), join (a rider joins 4 s in and votes), tie (a tie, drawn), random (Random
  wins: its drawn track), marathon (a Marathon card wins), lobby (a rider who left in the match lobby), late (the
  group goes on without you 6 s after the lobby opens: the note), partner (a Showoff's partner leaves: Go again
  searches again), short (an 8 s vote, a 20 s lobby timer). Its riders vote at 1.5 s and 3 s; in the match lobby the
  first goes back at 2.5 s and again at 4 s; your Go again starts the next vote 3 s later (the timer's stand-in).
- **SSX3_HUB_TEST:** voting (waits until a vote is open), matchlobby (waits until in an open match lobby); item ids:
  the cards `v0` .. `v2` (focus:v1,press:confirm votes the second), the lobby's `ga` (Go again) and `lm` (Leave);
  press:alt is Go again, press:back Leave (or the vote's Leave). Log lines: `match.found N: (the vote), 4 riders,
  from matchmaking`, `match.vote: vote N: Jam (the match lobby's), 9000 ms left, 3 humans, 3 open: X 1 (yours) |
  ...`, `match.decided: vote N decided: ...; the winner 2 (a tie drawn), Random: Z`, `ui: vote opens|update: ...;
  yours 0; 3 riders`, `ui: vote: card 1 (X)`, `ui: vote: A joined (4 riders)`, `ui: vote decided: card 2 (Random): Z
  (a tie, drawn)`, `ui: vote: leave`, `lobby C: the match lobby (Race, after event N, open): A results; B back; D
  left; the next vote timed|not timed yet`, `lobby C: back from event N (the lobby screen)`, `ui: match lobby: Go
  again|leave (its key)`, `lobby left: ... (the late rider's note)`, `ui: the late rider's note`.
- **Checks:** Fake dumps of every state (Linux 640x448; Windows D3D11 at 16:9, 21:9, 4:3) and
  tools/online/trackvote_check.sh, now with the game's screens: its phase 0 runs a hub without `--test-trackvote`
  (the header alone makes the vote; TvRider1 votes on Match found, then leaves the vote with Back), then TvRider1
  votes, says back and goes again on its own screens, and leaves the last match lobby with Leave. hub_bots.py's match
  lobby answers once per event (a second update while still on the results made a bot go again, then leave).

## 66. GE: "event", not "race", in the game's own text (round GE, 2026-12-17)

The user's rule (2026-12-17): "event" is the word for a match of any kind; "race" is only the Race mode (Race and
Freestyle the modes, Jam and Showoff the formats). Round WE swept the website (WEB.md 6.19); round GE the port's player
text: pc/hub, pc/net's reasons the hub's popups and the overlay show, pc/graphicsoptions.cpp, the hub's messages
(tools/online/hub_stub.py), the launcher's online line and the release's READMEs. SSX 3's own text (src/, the disc's
strings, the retail menus' RACE AGAIN) stays.
- **The words:** "event" for a match of any kind (the profile's Events tile, each course's "N events", the order "Most
  events", the titles "100 finished events" / "1,000 finished events" / "Played in the alpha season", "Can't watch
  now: an event is under way.", "Matchmaking can still put you in the same event.", the hub's "Your group started the
  next event.", "Your party went on to the next event without you", "No such event."); "ride" / "play" for the verb
  ("Ride unranked?" with Ride unranked and "Play them now", "Keep riding", "riders you've ridden with", "Play online:
  your matches show here."); "game server" for "race server" ("No game server is free. Still waiting.", "Lost the
  game server", "Could not reach the game server", "Game server crashed", "Every game server is busy.", "The game
  server can't run this event: ...", "Ready: the game server takes it from here."); the mixed match's fallback says
  the match lobby's "Go again" (its button "Go again  (1 of 2, ...)", the prompt) and "Votes to go again". The
  options: "A wide 3D view while riding", "The frame rate while riding", the overlay rows' "Online events: ...". The
  session's refusals in the popup's "(...)" line: "the online session failed", "the event is full", "the event has
  started", "the connect token is for another event", "the event's imported track (...) is not installed ...".
- **Kept** (the Race mode): the Race loading tips ("Lose the connection mid-race": Race and Marathon Race only),
  NEXT RACE, RACE, RANKED RACE, Ranked Race, the records' "Race this track online to set its first time." (time
  boards: Race events), the rules' "Race: up to six riders ...". Log lines keep their words (tests read them), except
  the dialogs' (`ui: dialog: TITLE: BODY` names the new title).
- **Unchanged:** every JSON field, id, route and save (`races` in /v1/status and the profile's totals, `race.ready`,
  `/v1/races/...`); the titles' names and earn texts are the game's own table (hubprofile.cpp kTitles), so nothing
  stored changes. The exe strings the hub reads (TRACK_MARK "the race's imported track", UBERS_MARK, the drop-in
  marks) stay: the server's own descriptor checks and log lines keep them; only the client's refusals say "the event's
  imported track" (the replays' RefusalWords still finds "imported track").
- **Tests that read the text:** hub_check.sh's crash popup (`ui: dialog: Game server crashed`), track_check.sh's
  refusal (`refused: the event.s imported track`), the hub self-test's expectations (lineup_problem, refusal_words,
  lobby.left, the party's toast), the launcher's StatusTests chip ("SSX 3 Online: 7 riders, 1 event") and its goldens
  (every screen with the Open chip changed: launcher/build.sh goldens).
- **The release's README:** "online events for up to six people", "If the game server crashes during an event, ...",
  "event results"; the bug report asks for "the replay code from Last match" (the results screen never showed a race
  id; ALPHA.md (private notes) 6's template too).
- **Checks:** the hub self-test; the gates (determinism audit, traps, ODR at -O0 and -O2, fmt, override, pun at the
  baseline); elf_check byte-identical; both hosts link; launcher/build.sh test (175 + 2); Fake dumps on Linux (640x448:
  the profile's Overview / Courses / Titles / Account, the unranked dialog, Friends and Blocked, the lobby's rules,
  the mixed match's results): no overflow (the 4:3 help line under Account wraps to two lines, as before).

## 67. P94: the loopback scripts before 0.9.4 (round P94, 2026-12-17)

Every tools/online/*_check.sh after TV1 / TV2 (the vote, the match lobby), RP3 / RW (replays) and GE (the text), one
at a time, on fork 87dcf6f1 ("base") and with this round's two commits ("fix"): win32 -O2, its Linux ssx3_host, the
server; Windows runs after the user's-game check; Track Packs from a Tricky set converted into scratch.

| Script | Result | What changed |
|---|---|---|
| hub_check.sh default, pc (Windows, fix) | PASS, PASS | the vote and the match lobby's Go again; any course |
| hub_check.sh --lobby (Windows, fix) | PASS | the band's Watch (20 state hashes, 0 differ), back to the lobby |
| trackvote_check.sh (fix) | PASSED | - |
| social_check.sh (fix) | PASS (17 / 17) | exports SSX3_ISO (its race server did not start) |
| ranked_check.sh (fix) | PASS, 8 cases and the audit (calloff after the fix) | executable; calloff's cooldown text |
| track_check.sh, Tricky Garibaldi (base) | PASS (539 hashes, 0 bad) | - |
| freeride_check.sh (base) | PASS | - |
| heat_start_check.sh (base) | PASS (283 hashes, 0 bad) | - |
| pause_check.sh (base) | PASS | the DC2 goodbye at the race's end |
| stop_check.sh (base) | PASS | - |

- **hub_check.sh's Quick Match:** since TV2 both clients send the vote's header, so Match found is the vote and the
  match lobby replaces Race Again. Each client votes the first card and says Go again; `check_vote_band` reads the
  stub (both in the vote, the first card 2-0, race 1 at the voted location, the lobby going again with both).
  check_panel takes a match lobby's Go again for ready; check_picks counts match ids. Any course of the pool now:
  the riders by the input bot (`SSX3_TRACK_AUTOPILOT=1`, no `SSX3_NET_PAD`), race 1 waits `--race-wait`, the stub
  `--marathon-share 0`, race 2's start any entry into game state 4 (a backcountry start has no countdown).
- **The private lobby's band** (TODO, before 0.9.4): the stub keeps replays; `--lobby` presses the band's Watch,
  leaves at tick 600 and comes back to the lobby; the code is race 1's at the stub, every state hash equal.
- **pause_check.sh** failed on every run since DC2 (SESSION.md 42): the client's own goodbye during the server's
  repeated end is not the bot taking slot 0. **social_check.sh** exports SSX3_ISO for the stub's race servers.
  **ranked_check.sh**'s calloff grepped the cooldown's old text; the client's own since URC is "You left matches
  today: matchmaking opens again soon." (the refusal itself worked). `--keep` needs the earlier run's `--port`.
- **A fix** (pc/hub/hubreturn.cpp): after a voted match the return screen said "Back to the hub", then opened the
  match lobby (its lobby.updated comes after the screen has left); the race's decided vote now says "Back to the
  lobby". Gates: the determinism audit (-O0, -O2, both hosts) 0 findings, traps, ODR, fmt, override, pun at the
  baseline, elf_check byte-identical, three links.
- **Seen, not changed:** a vote card's count chip sits over the course picture's own title; a vote's answer is
  applied twice (two identical `ui: vote update` lines); a race ends only when every human is across, so a fixed
  ride on a drawn course must finish it (Intimidator took it about 5 minutes).

## 68. SP: a party's search refused for a pick it can't change (round SP, 2026-12-18)

The play-test report on 0.9.4 (fork issue #103): a rider ticks Showoff alone; someone joins their party; Search is refused,
"Search stopped: Showoff Quick Match is 1v1: make a Showoff lobby for your party.", and the Showoff row is greyed out in
a party, so it can't be unticked: the rider had to leave the party, untick and regroup.
- **The cause:** the Matchmaking sheet (section 57) shows Showoff greyed and unticked for a party of 2 or more and
  leaves it out of its count, but PcHubSearch sent the remembered picks (`picks` with the Showoff bit), and the hub's
  party search refused the whole search when any pick was Showoff (party_queue). Every search path had it (the sheet's
  Search, Square on the Play tab, the late dialog's Search again). Ranked had the same trap on the hub: a party of 2
  with both ladders was refused as Freestyle ("Ranked Showoff is solo.") although Race, a duo, was playable.
- **The game** (pc/hub): `PcHubPartyPicks(q)`: a party of 2 or more leaves out Showoff and the ladders it can't play
  (Freestyle is solo; Race takes a duo, none for 3 or more). PcHubSearch remembers the rider's own picks (Showoff is
  ticked again once alone) and sends the party's; its log line ends ", the party's" when it left something out.
  Nothing playable left sends nothing: the sheet's "Tick at least one" (as before); Square on the Play tab toasts "A
  party plays Showoff in a lobby." (the row's hint) and opens the sheet. The Play tile's chips show the party's picks
  ("Nothing picked" for Showoff alone). The Fake hub mirrors the hub's rule.
- **The hub** (0.9.4 games keep sending the pick): `party_picks`: Quick Match leaves Showoff out and searches the
  rest (`queue: party N: Showoff left out (K of M picks searched)`); ranked, a party of 2 keeps Race beside
  Freestyle (`queue: party N: ranked freestyle left out (a duo)`). 409 `party` only when nothing is left: "A party
  plays Showoff in a lobby." (no "1v1": the game's font draws it like "lvl"), "Ranked Race takes duos." (3 or more,
  Race among the picks), "Ranked Showoff is solo.". The old single search (`mode` / `format`, `ranked`) by the same
  rule. A refusal leaves a running search as it was.
- **Unchanged:** a member's search (409 "Your party leader starts the search."); lobbies (a party of 3 or more with a
  saved Showoff gets Jam); the other "1v1" texts (TODO).
- **Checks:** the hub's self-test (matchmaking's party cases: Race + Showoff searches Race, Showoff alone refused in the
  new words by both request shapes, ranked Race + Showoff a duo on Race, Freestyle alone refused, a party of 3's ranked
  refusals and Race + Jam + Showoff searching Race and Jam; every suite OK); social_check.sh with a step 5b (you tick
  Race and Showoff alone, lead a party with Partner6 and search: the game sends Race only, the hub's party entry
  searches): PASS (21 / 21, the fix's Linux -O2 host); the same script with fork 54d84bab's host (the 0.9.4 client)
  against the new hub: every check but the game's "Race only" line (it sends Race and Showoff), the hub logging
  `Showoff left out (1 of 4 picks searched)` and the party's search running; Fake dumps on Linux (640x448), fork
  54d84bab and the fix: social:lead with Race + Showoff (the Play tile's chips; the sheet; Search: the refusal, now the
  search and Match found), Showoff alone (the tile; Square: the refusal, now the toast and the sheet's "Tick at least
  one"), the party left (Showoff ticked again), social:six with all three (the refusal, now Race and Jam searching).
  Windows (D3D11, 1440x1080) of the fix: the same tile, sheet, search, toast and "Tick at least one". The gates: the
  determinism audit (-O0, -O2, both hosts) 0 findings, traps 0, ODR in its baseline, fmt, override 0, pun at the
  baseline; elf_check byte-identical; the win32 and Linux hosts link at -O0 and -O2.

## 69. MF: two humans for every Quick Match, a fair format, the mode on the labels (round MF, 2026-12-18)

The play-test reports on 0.9.4 (fork issue #104) and what each rider sees now: TRACKVOTE.md 13. The code:
- **The hub** (tools/online/hub_stub.py): `queue_step`'s casual matches come from `mm_draw` (the oldest searcher's
  group per format it ticked, `mm_groups` with the events' overlap; the formats seating everyone drawn evenly with
  VOTE_RNG; else the most, the oldest riders first) and start at once through `mm_start` (the vote; an older client's
  match at once). LINEUPS' Quick Match fewest is 2 for every format, so the vote's and the match lobby's "too few"
  rules (TV1's) now hold a Race too. `queue_step` no longer waits `--ai-fill` for a casual format (`--ai-fill`: the
  ranked Race queue's); `qm_queue_json`'s `ai_fill_in_ms` is -1. The hub log: `match N: FORMAT (EVENTS; drawn of
  A, B, C): ...`. `presence_json`: a friend in a vote (`pending`, no race yet) raised AttributeError, which ended the
  social sweep's thread (presence, parties, invites, expiries: no more pushes until a restart) and failed GET
  /v1/friends for that friend's friends while the vote ran; it now reads as racing with the vote's event, format and
  riders.
- **The game** (pc/hub): `PcHubEventLabel(event, format, backcountry)` and `PcHubTrackLabel(track, format)`
  (hubrules.cpp; "  -  " between the parts). Their users: the vote's card line (`PcHubVoteLine`), Match found's kicker
  once decided and the classic Match found's track line, the lobby's race card, "Next:" line, mode toast and Rules
  sheet (hublobby.cpp); the Last match card's short line names the backcountry's race "Backcountry"; the loading
  screen's `EventLabel` (hubload.cpp; the return screen and the replay viewer use it too); the profile's matches
  (hubprofile.cpp `MatchLabel`); a friend's presence in a trick event (hub.cpp: "Backcountry Jam: Happiness").
- **The website:** `AdminText.Event(race)` for a recorded or live race (the backcountry's race, location 14-16 with no
  pack: "Backcountry · Race"; a Marathon's: "Marathon · Race"; the others as `Event(name, format)`), on the race page,
  the home page, the profile's race list (RaceResult), the admin's race list and race page.
- **The test tools:** hub_bots.py: a bot also searches once another bot's search was taken (two humans make a match at
  once, so the second bot saw nobody searching), a party's solos once the party's search was taken, and the trackvote
  bots' votes 0.6 s apart (two votes in one event poll logged the game's same "ui: vote update" line twice, which
  trackvote_check.sh's "shown once" read as one vote shown twice); with `--you` the solo searches first and waits
  alone. social_check.sh: Partner3 searches before the party (the bots' match has no vote, so no joining window);
  step 5b's party of 2 rides its own race 2 (a new check), then leaves the party; it waits 840 s for the last step.
- **Checks:** the hub's self-test (every suite OK). trackvote's new cases: two riders ticking everything, 300 seeded
  draws (Race 99, Jam 104, Showoff 97); three riders, 100 draws (Race 48, Jam 52, never Showoff); a lone searcher never
  matched; the fallback (A all three, B Race, C Showoff: a Race of A and B, C searching); the oldest's formats only;
  no events overlap, no match; the draw in the hub log; a Race left with one closes (the rider back at its place); a
  Race lobby's lone Go again, and its 45 s with one, back to searching; a party of two's own match; a friend's
  presence in a vote. Cases updated because they relied on a Race of one or the 60 s wait: the lineups check (Quick
  Match fewest 2); two formats due in one slot (the oldest's Race votes); the joiners (a searcher may now make its
  own match instead of joining); "a Race of one votes" (now: a lone searcher waits, a second makes the vote); "a Race
  carries on with 1" (now 2); a party of 2 beside a vote with 1 slot (its own match); party_self_test's parties of 4
  and 3 (each starts at once, on consecutive ticks), the anchor case and the solo behind a party of 5 (no 60 s);
  the party loopback (a party of 3 alone: an older client's match at once, Race Again; a party of 2 with 4 solos
  joining its vote, `--track-vote 5`); matchmaking's section 7 (C searches after B, so the format of the riders who
  searched first is the one). trackvote_check.sh PASSED (26 checks; the fix's Linux -O0 host and server).
  hub_check.sh default PASS (Windows, D3D11, the -O0 exe; 22 checks: the vote and the match lobby's Go again).
  social_check.sh PASS (22 checks; step 3's Partner3 now searches first and waits alone, step 5b's party of 2 rides
  its own race 2). web/build.sh ci PASS (396 unit, 14 contract, 164 e2e). Fake dumps on Linux (640x448), fork
  54d84bab against the fix: the Race and Showoff ballots (the backcountry cards' "Backcountry  -  Race" and
  "Backcountry  -  Showoff", "Super Pipe  -  Showoff"), each decided (the kicker "BACKCOUNTRY  -  RACE" /
  "BACKCOUNTRY  -  SHOWOFF"), the match lobby's Last match (Race or Showoff, then "Backcountry"), the profile's matches;
  Windows (D3D11, 1920x1080) of the fix: the Showoff ballot. Not dumped: the loading screen (a race's load; its label
  comes from the same function as the cards') and a friend's presence (the Fake has no friend in a trick event). The
  gates: the determinism audit (-O0, -O2, both hosts) 0 findings, traps 0, ODR in its baseline, fmt, override 0, pun
  at the baseline; elf_check byte-identical; the win32 and Linux hosts link at -O0 and -O2. Not run: freeride_check.sh
  and track_check.sh (no hub queue: offline, a descriptor); release_race.sh (the box's image): its 2 clients search
  Race (the default pick), so their Race now forms when the second searches (2 humans + 4 AI, no 60 s); ranked_check.sh
  (its qm and jam cases start 3 clients 2 s apart: the third joins the first two's vote).

## 70. ML: the match lobby's timer takes the riders back in it (round ML, 2026-12-18)

What the live 0.9.4 hub did and the rule now: TRACKVOTE.md 14. The code:
- **The hub** (tools/online/ssx3hub/trackvote.py `mm_lobby_next`): the riders whose `where` is `again` or `back` vote (TV1
  took only `again`). The ones still on `results` are removed with `MM_LATE_NEXT` ("Your group started the next
  event.") when the vote starts, or with `MM_LATE_CLOSED` ("Your match lobby closed.") when fewer than LINEUPS'
  fewest (2) are back: then the one back goes through `mm_requeue` ("Too few riders to go again: searching again.",
  `queue.status` searching), or with nobody back the lobby closes. The log: `lobby C: A left out (results): the next
  event started` (or `: the lobby closed`); `match N: lobby C goes again (Jam): A, B (back without a pick: B); the
  timer, 45 s after the first rider back; the vote: ...`, or `everyone picked` (the seconds by the monotonic clock:
  the log's wall times step, 62). `mm_lobby_check` (every rider picked: the vote at once) is unchanged.
- **The game** (pc/hub): a rider back in the match lobby takes the vote's `match.found` the same way as a Go again
  rider (hublobby.cpp's lobby screen opens Match found on any `kPcHubMatchFound`), so that needed no change. The late
  rider's note shows the hub's reason: hub.cpp's `lobbyGone` keeps it (a `lobby.left` from a match lobby whose
  reason says "next" or "lobby closed", or none, for a rider on the results or back: an older hub's back riders),
  `PcHubTakeLateNote(text, size)` hands it to the Play tab, `PcHubLateNote(text, ...)` shows it with OK and Search
  again.
- **The Fake** (hubfake.cpp): `tvTimer` arms the match lobby's timer at its first rider back (45 s; `trackvote:short`
  20 s); `tvNext` takes the riders back and going again (fewer than two at the timer: back to searching);
  `trackvote:closed` sends the closed reason; a lone Go again in a Race goes back to searching too (round MF's two
  humans, which the Fake hadn't followed).
- **A replay watch from the lobby** (TRACKVOTE.md 14): the hub's `mm_back(lb, acc, watching)` takes `back
  {watching: true}` from a rider on `results`, `back` or `again` (`where` `watching`; a Go again cleared; log `lobby
  C: A watches the replay (again: its Go again cleared)`) and `{watching: false}` (or no body) from `watching` (`back`;
  `A is back from the replay`). `mm_lobby_check` counts only `again` riders as picked and `mm_lobby_next` takes only
  `again` and `back`, so a watching rider holds no vote and is left out at the timer as a rider on the results (log
  `left out (watching)`). The game: hubreplays.cpp's `PcHubWatchStart` from the Last match band calls
  `PcHubLobbyWatch(true)` (hub.cpp: the back request with `watching` true, `where` set at once; hubhttp.cpp sends the
  body, parses `watching` as `kPcHubWhereWatching`); hublobby.cpp's lobby screen calls `PcHubLobbyWatch(false)` when
  it is up with you watching and no watch under way (the watch ended, or its download or opening failed), and its Go
  again waits until then. `PcHubWatchReturn` opens the Play tab instead of the lobby screen when a match lobby's
  watch ends with the lobby gone (`back from replay C: left; the Play tab (the match lobby is gone)`), where the late
  rider's note shows the hub's words (`lobbyGone` counts a watching rider as late). The roster's line and the chip say
  "Watching". The Fake: back's flag sets watching or back; at its timer you, on the results or watching, are left
  out with the hub's words.
- **Checks:** the hub's self-test (every suite OK). trackvote's new cases (66 checks, 14 new and 1 changed; the old
  `mm_lobby_next` fails the timer's 10, a hub that ignores back's body the watch's 5): at 45 s a Jam's rider back
  without a pick votes with the Go again rider and rides the next event, the one still on the results is left out with
  the next event's words, the log names both; a Race lobby at 45 s with one going again and one back: both vote; nobody
  back by the 75 + 45 s: the lobby closes, each told "Your match lobby closed."; the one back leaves, the others on the
  results told the same at 45 s; a Showoff with one back and one on the results: the one back searches again, the other
  told the lobby closed; every rider picked: the log says `everyone picked`; a rider watching (back `{watching: true}`)
  at 45 s is left out with the next event's words while the other two vote, and its later back is 409; Go again, then
  Watch: the Go again is cleared, so the other's Go again starts nothing, and back from the watch then Go again starts
  the vote at once; a Showoff's rider watching at 45 s is told the lobby closed while the one going again searches.
  Updated: MF's case of a Race lobby at its 45 s with one rider going again (its other rider was back, so now it votes;
  the case keeps one going again and one on the results). trackvote_check.sh PASSED (44 checks; its new phase 3: after
  race 2 TvRider1, a real Linux game client, stays on the match lobby's screen without Go again while the bots go again;
  at the timer (`the timer, 45 s after the first rider back`) its screen opens the vote, it votes, rides race 3 with the
  bots and nobody is left out; phase 4: after race 3 the bots leave and TvRider1 watches race 3's replay from the Last
  match band, the hub logs `TvRider1 watches the replay (back)`, 25 s later the timer `TvRider1 left out (watching): the
  lobby closed`, and the watch ends on the Play tab with "Your match lobby closed." and no back sent). Fake dumps on
  Linux (640x448): the match lobby with you Back (no pick) and "Next vote 0:04", then the timer's vote open with you in
  it (`trackvote:short`); the late rider's note with each text (`trackvote:late`, `trackvote:closed`); the roster with a
  rider Watching (`trackvote:watching`). The gates on fork 58e8447c + ML: the determinism audit (-O0, -O2, both hosts) 0
  findings, traps 0, ODR in its baseline, fmt, override 0, pun at the baseline; elf_check byte-identical; the win32 and
  Linux hosts link at -O0 and -O2.

## 71. SV2: lobby spectators (round SV2, 2026-12-18; SPECTATORS.md 9)

The rules and the words: SPECTATORS.md 9 (the user's decisions: 8). The code:
- **The hub** (tools/online/hub_stub.py): a lobby row is `[acc, joined, ready, ready_order, spectator]`;
  `lobby_riders` / `lobby_spectators` split it, `lobby_cap` stays the rider places and `spectator_cap` (the CLI's
  `--lobby-spectators`, default `SPECTATORS_MAX` 4; 0 for a match lobby) the spectator places. `has_spectate(acc)` is
  the `spectate` feature (X-SSX3-Features, read on every call as `trackvote` is). `lobby_place(lb, acc)` decides where
  a newcomer goes ("rider", "spectator" or None, with `lobby_full_words` for None) for `lobby_join`, `lobby_enter`,
  invites (`invite_problem`, `party_admits`, `lobby_invite`) and presence (`lobby_why`); `party_places(p, lb)` splits
  a party (members without the feature ride first). `lobby_spectate(lb, acc, body)` is the route's `spectate` verb.
  `Lobby.json` sends `members` (riders), `spectators` and `spectator_places`; `lobby_order` and `lobby_picks` run over
  the riders. Start (`route`'s `start`): every rider ready, the Showoff and pack checks over riders (packs over
  spectators too), `start_race(..., spectators=)`. `Race` keeps `spectators` and `spect_tokens`;
  `issue_token(..., flags=TOKEN_SPECTATE)` with `SPECTATOR_SLOT` 0xFF; `spectator_json(acc)` is a spectator's
  race.ready; `ready_all()` sends both kinds, `found_all()` the match.found (`match_json(viewer)` adds `spectate`,
  `spectators`); `watch_late(acc)` takes a join during allocating, loading or racing; `rejoin` gives a spectator its
  token again; `finish()` sends spectators `race.results` with `spectate: true` and runs no XP, rating, record or
  history for them. `me_json`'s `active_spectate`, `presence_json`'s `spectating` / `spectators` (only when set),
  `spectate_join_why` (a friend's running private event), `social_join` of a racing friend through `lobby_join`.
  `/v1/status` features add `spectate`. Logs: `lobby C: A spectates (2 riding, 1 spectating)`, `... rides (the host,
  B)`, `started by A: B, C; spectating: D`, `race N: race.ready to B, C; spectating: D`, `A stops spectating (left the
  lobby)`, `joined (N, via, spectating)`.
- **The game** (pc/hub): hub.h's `PcHubMember::spectator`, `PcHubLobby::spectators[4]` / `spectatorCount` /
  `spectatorPlaces`, `PcHubRace::spectate` / `spectators`, `PcHubMatch::spectate` / `spectators`,
  `PcHubMe::activeSpectate`, `PcHubStatus::spectate`, `PcHubPresence::spectating` / `spectators`; the request
  `kPcHubReqLobbySpectate` (`PcHubLobbySpectate(member, on)`; member 0: yourself), `PcHubSpectateOn()` (the hub has
  the feature and this lobby takes spectators), `PcHubSpectateAsked()` (your own switch, for the toasts),
  `PcHubSpectating()` (the hand-off is a spectator's), `PcHubRaceFailSpectating()`. `PcHubLobbyYou()` finds you among
  the spectators too. hubhttp.cpp sends `X-SSX3-Features: trackvote, spectate` and parses the new keys. hubrace.cpp
  passes slot 0xFF (`kSpectatorSlot`, pc/net's kNetSpectator) to `PcNetHubConnect` for race.ready's `spectate`.
  hublobby.cpp: `spectateToggle`, `strip()`, `spectatorItem`, `memberSheet` (Make spectator / Make rider:
  hubui.h's `kPcHubActMakeSpectator`, `kPcHubActMakeRider`, taken through `PcHubSocialTaken`), `spectateNotes` (the
  toasts), Watch again in the rejoin branch; hubplay.cpp's Watch again tile; hubload.cpp's "N SPECTATING" and no local
  slot for a spectator; hubsocial.cpp counts a lobby's spectators as in it (no Invite to the lobby for them).
- **The Fake** (hubfake.cpp): `online_fake=spectators[:full|moved|showoff|watch]` (the header's list); test steps
  `spectate` / `ride` (hub.cpp).
- **Compatibility:** a 0.9.5 client sends no `spectate`: it ignores the new keys, sees the riders as before, is never
  made a spectator, and a join into full places or a running event is refused with the old words. A 0.9.6 client on a
  0.9.5 hub sees no `spectate` feature: no toggle, no strip.
- **Checks:** SPECTATORS.md 9.

## 72. SV1: a lobby spectator end to end (round SV1, 2026-12-18; SPECTATORS.md 10)

- **The hand-off works:** race.ready's slot 0xFF reaches `PcNetHubConnect`, which takes it (or -1) as a spectator;
  the race server's accept makes the session a spectator's (pc/net, SPECTATORS.md 10.1). Checked through the stub
  with real race servers (SPECTATORS.md 10.6.1): a spectator from the lobby and one joining while the event loads,
  Stop Watching back to the lobby (Watch again shown), Watch again to the end, the loading screen's "1 SPECTATING".
- **Match found** (hublobby.cpp, both panels) read "Ready - slot 256" for a spectator (slot 0xFF shown 1-based); it
  reads "Ready - spectating".

## 73. K4: online Conquer the Mountain's career store and segments (round K4, 2026-12-21; CTM3_TECH.md 11)

Behind `--ctm` (off by default: no career calls, no career tables, career_rec.py not loaded; nothing a 0.9.x client
sees). release.sh copies tools/online/career_rec.py beside the hub (the hub loads it by its path only with `--ctm`).

- **Tables** (results.db with `--records`, else in memory; created with `--ctm`, meta `career_schema` 1 (2 since
  round K18: section 92), the file's schema_version stays 4): `careers` (account_id, created_at, epoch, format, records, ext, seq, hash, summary JSON,
  updated_at), `career_commits` (account_id, seq, run_key, kind new / interim / segment, character, hash_before,
  hash_after, delta JSON, at; unique (account_id, seq)), `career_blobs` (hash, zlib bytes, kept_at). meta
  `career_totals` (the new career job's totals: the completion's denominators, disc data, never git) and
  `career_new` (the template's hash and the exe's size and time).
- **Calls** (signed in, a rider name set): `GET /v1/me/career` (hash, seq, epoch, summary; null before the first
  session), `POST /v1/career/sessions {character}` (a solo session: 409 when one runs, or from a lobby or event; 503
  in maintenance), `GET /v1/career/session` (state waiting / starting / running / ending / parked; its segment with
  server, slot, token and career hash while it runs; `next` and `why` when parked), `POST
  /v1/career/session/continue {location?, start?}` (a parked session's next segment, a world), `DELETE
  /v1/career/session` (the hub's end: `end` to the segment's server, its end commit, then the session ends), `GET
  /v1/career/file?hash=H` (bytes: a career of the caller's own chain only; 404 otherwise). Quick Match, lobbies and
  invites answer 409 `in_session` while a session runs.
- **Events:** `career.segment {session}` when a segment's server listens (the client connects with its token),
  `career.session {session}` when the session parks or ends.
- **Pool:** `--ctm-ports A-B` (default 37600-37611; never the race ports), `--max-ctm N` sessions holding a port at
  once (12; CTM3_TECH 4.2's estimate); a session waits for a port (state waiting), keeps it across its segments, and
  gives it back when it parks or ends. `--ctm-commit TICKS` (18000), `--ctm-event-exit START` (-2: the course's
  bottom), `--ctm-server-env KIND:K=V` (tests: world, event or all segments' servers).
- **The hub's stop** ends every running segment with its end commit first (the players resume from it).

## 74. K5: online Conquer the Mountain in the client (round K5, 2026-12-21; CTM3_TECH.md 11)

The client's side of section 73: nothing of it shows unless the hub says so.

- **The gate:** `/v1/status`'s `features` names `ctm` only on a hub started with `--ctm` (PcHubStatus.ctm,
  PcHubCtmOffered). Only then does the Play tab show a third row, a Conquer the Mountain tile (below Create / Join
  lobby; "In progress" / "Paused" while a session is on), which opens the career page. A 0.9.x hub shows the hub as
  before.
- **The career page** (pc/hub/hubctm.cpp, on pc/ui): the rider card on the left (the portrait, the rider, money,
  collectibles, the 7 attributes as levels of 11, each peak's Race and Freestyle medals, Locked for a locked peak; the
  completion from `GET /v1/me/career`), read from the career's own file (`GET /v1/career/file`, cached under the save
  folder's pc/ctm/HASH.ssx3car, its hash checked); on the right what comes next: Rider (Left / Right; the Riders list's
  first rider to start) and Ride (`POST /v1/career/sessions`) with no session; Continue (`POST
  /v1/career/session/continue`) and End session (`DELETE`) when parked; the loading card (the next place, its picture,
  Waiting for a server / Loading) between segments. Back: the hub. The session is asked for again every 3 s while
  the page waits on it (a dropped event stream does not leave it waiting).
- **The hand-off:** `career.segment` with a connect token (or the same session from a poll) brings the career file
  the segment starts from (downloaded when not cached), gives it to pc/ctm (PcCtmProvide: the segment pins it, its
  hash checked against the descriptor's) and hands the segment to the race hand-off (hubrace.cpp: PcHubRaceReady, the
  race id the segment's `wire_id`, new in the segment JSON); only a running session's segment, and only once
  pc/net's session of the last one is off. At the segment's end (the server's goodbye) a world segment goes back to
  the menus with no results (pc/net/race.cpp, once pc/net has ended its session), an event after its results;
  `hub_return` opens the career page while a session is on, where the next `career.segment` starts the next segment.
  A hand-off that ends before its game module (refused, no reply) shows "Can't reach your session" there and asks
  for the session again.
- **The loading screen** (hubload.cpp) of a career segment: "Conquer the Mountain - Free Roam" or "... - Race - Heat 1
  of 3"; one card, the rider card above with the player's name, read from the pinned record; the panel as an online
  race's (the place, its picture, riders, the server, the load and READY) with career hints.
- **The career menus on the online record:** in a world segment the records are pinned into profile 0, so the game's
  own screens read the online career. The online pause menu there: Return, Transport, Options, Quit (Quit's help: Save
  and end the session). Transport opens the game's map (MAP style 2: peaks, goals, events, locks from the record); its
  Yes is a career command (hook `ctm_transport` in host/drafts/cUITemplate_MAP_onWidgetEvent.cpp, both Yes answers;
  pc/ctm/world.cpp) in place of the offline travel: to the location's game start, or for a Race event its event
  segment (start 254 in the Transport's argument: the hub's `ctm_transport_next` starts a Race course's event at once,
  as its gate would; elsewhere the world from the game's start). The map closes as the offline Yes closes it. The
  pause menu's world freeze holds under the map (the pause menu stays on the UI stack beneath it); the server's world
  runs again at the Transport or a Quit (pc/ctm/world.cpp Unfreeze: a frozen world never reaches the boundary's tick
  end). Quit ends the session at once (the segment's end commit; the hub's Quit rule, section 73).
- **The offline profiles:** the race layer puts the player's own tables back after every segment (UnpinProfiles,
  RestorePlayers, RestoreHighScores), so the offline career's save is unchanged by a session (the test below).
- **Test steps** (SSX3_HUB_TEST): `ctm:open` (the Play tab's tile), `ctm:start[:C]`, `ctm:continue[:LOC]`, `ctm:end`
  (it also runs while a segment's hand-off is under way; the hub is not pumped during a segment itself, so the
  steps wait for its end), `ctm:wait:STATE` (none, waiting, starting, running, ending, parked,
  ended), `ctm:segments:N` (N segments came back), `ctm:save`. Knobs: `SSX3_CTM_SAVE_TEST=DIR` (the game's own
  profile and options saves, as Save game builds them, into DIR/save_N_*.bin with their hashes and the race tables'
  hash logged: at ctm:save and after each segment; the options save's 23 free bits per player are the game's
  uninitialized stack and are zeroed), `SSX3_CTM_MENU_TEST=TICK:FRAMES:KEYS[;...]` (pad presses in each world segment:
  the pause menu and the map driven as a player would).

## 75. K6: online Conquer the Mountain's lodge (round K6, 2026-12-21; CTM3_TECH.md 5.5, 11)

The lodge between segments: the client shops on a scratch copy, the hub's shop job re-applies the order on the
stored career behind the store's own rules. The client never uploads a record.

- **The station menu** (the career page, pc/hub/hubctm.cpp): a session parked at a station shows it (the session's
  `station`: `{location, arg}`, the world scripts' UserSelect; 4 a lodge's door, 3 a station's DJ). At a lodge's
  door: LODGE, the place, then Enter the lodge, Continue, End session; at another station Continue and End session as
  before. Continue at the station's own place rides on past it: the next world's descriptor names it
  (`career_skip_station CMD LOCATION`, pc/ctm/ctm.cpp), and that segment's first such station command before race
  tick 1800 passes without a boundary (the rider rode on from the menu). K5's open item (a new career parked at
  once on its first station and Continue met it again) is closed by this.
- **The lodge** (pc/hub/hublodge.cpp): Enter the lodge puts player 1's offline profile aside byte for byte (profile
  0's ten records, the working attributes, player 1's rider, controller, cheat character and pad mask, gInLodge),
  pins the session's career file into profile 0 (PcCtmPinRecords, as a segment pins it; a career that does not fit
  this game's records is refused), makes player 1 the session's rider and pushes the game's own lodge
  (cFEStateLodge, "28lodge"). Equip Gear, Buy Gear and Buy Attributes are the game's screens with the game's rules
  (the store by the record's last hub, the price, the polygon budget). Rider Details, Music and Save Game are hidden
  (hook `ctm_lodge_item`; Rider Details and its uber tricks come with K7, a save must never write the online record to
  the card). Hook `ctm_lodge` (cFEStateLodge::onWidgetEvent, first): Return to Game sends the order, Quit leaves
  without one; both put the offline profile back (logged "byte for byte") and return to the career page.
- **The order** (`POST /v1/career/orders`): `{character, base, attributes: [7 counts], buy: [item ids], worn?: [the
  whole worn set]}`, the scratch record's gains over the career as pinned: attribute points, items newly owned
  (leaving out the ones a bought item brings along: a negative price names the item they come with), the worn set
  when it changed. Nothing changed: nothing sent. The hub answers 409 `not_at_lodge` unless the session is parked at a
  lodge's door (arg 4, location 17-21), 409 `stale` when base is not the session's career, 409 `order_running` while
  one is checked (Continue waits too), 400 for a bad shape (another rider, ids twice, negative counts, nothing).
- **The shop job** (tools/online/hub_stub.py ctm_shop, pc/ctm/shop.cpp): the release's server binary with
  `SSX3_CTM_SHOP=ORDER` (SSX3_CAREER_DIR, SSX3_CAREER_OUT), run as the new career job is (one-shot, sandboxed as a race
  server, no course). It boots to the back end's tables (the bolt database and the prices, from the disc), pins the
  base career into profile 0 as a segment does and applies the order through the game's own calls, all or nothing:
  the lodge must be the record's last hub (17-21, the order's `station` line, from the session) and its store not
  behind a locked peak; attributes through cBEEconInterface::buyAttribute a point at a time (it checks the money and
  the cap); each item through the store screen's checks re-applied (this rider's named item, not a category, sold in
  this lodge's store, not owned, a price, the money) before cBEBoltInterface::buyBolt, which checks nothing itself;
  the worn set through cBEBoltInterface::trySetBoltVisible and storeVisibleFlags (owned items only, the game's equip
  rules must give exactly that set, the polygon budget). It logs `[ctm] shop ok base B hash H file F ...` (exit 0) or
  `[ctm] shop refused: WHY` (exit 4). The result is a career file of kind 3 (shop) on the base; the hub stores it as
  a commit of kind `shop` when the career is still at the base, and the session's career moves to it. The session's
  `order`: `{id, state: running | done | refused, why?, hash?, delta?}`, pushed as `career.session`; the career page
  shows Checking your order, Order complete, or a popup with the refusal.
- **Test steps and knobs:** `ctm:lodge` (Enter the lodge), `ctm:order:STATE` (none, running, done, refused);
  `SSX3_CTM_LODGE_TEST=attr:A:N,buy:ID,wear:ID[,quit]` (the lodge's purchases through the same checks as the job;
  wear as the equip screen toggles an item, so what it replaces comes off; then Return to Game or Quit; ticked from
  host/plat/cheats.cpp's frame, since no hub page pumps while the lodge is up), `SSX3_CTM_LODGE_FORGE=fbuy:ID,fattr:A:N` (lines added to the order unapplied: a forged
  order through the real client), `SSX3_CTM_SHOP_LIST=1` (the job logs this rider's items and categories: local logs
  only, they name the disc's items).
- **Copies of a record are bytes.** The lodge's put-aside profile, its "before" record and the job's refusal copy are
  `unsigned char` arrays, never cBECharProfileDB objects: their bolt map pointer is the live record's, and a static
  cBECharProfileDB's destructor at exit freed the game's map (the first runs aborted at SSX3_CTL exit after a lodge:
  the baton check (EE thread 0's host thread in the kernel without the baton), from ~cBECharProfileDB -> cMemMan_free).
- **Evidence (Linux, a local hub_stub --ctm):** a new career parks at the lodge door at location 17 (race tick 374);
  the lodge buys 1 point of attribute 0 and a store-1 jacket and wears it (money $100000 -> $97750); the offline
  profile comes back byte for byte; the shop job takes 4.9 s; the next segment rides the shop result past the door
  (`career_skip_station 4 17`), 41 hashes checked, 0 bad, the same end commit hash on client and server; the offline
  saves unchanged at all 6 save points. Buying 5 points rides segment 2 at speed level 2/11. The job's refusals: another
  rider's item, too little money, another store's item, a locked store, another lodge, a stale base, a worn item not
  owned, an attribute without the money, bad text, an owned item, an item twice; Windows gives the same hashes and
  refusals.

## 76. K7: online looks, uber tricks and cheat characters from the online career (round K7, 2026-12-21; CTM3_DESIGN.md 10.4, CTM3_TECH.md 11)

Online gear comes only from the online career, behind the hub's CTM switch (`hub_stub.py --ctm`). Without it the
looks, Customize and lobbies are today's (section 12.4, H4: the offline profile's gear, nothing checked).

- **Owned online** (tools/online/career_rec.py, the summary): per character, the record's flag-2 items (bought,
  won, and the free ones a new career owns: applyStartingBolts gives price-0 and built-in items flag 2; the cheat
  characters owned are the account's since round K18, section 92), the worn set
  (flag 4), the uber tricks (`ubers`: each uber grab's chosen second-tier variant, `chosen`, and the variants offered
  and no longer for sale, `owned`; grabs L2, L1, R1, R2, L2+L1, R1+R2), the cheat characters the record unlocked
  (`cheats`, mRewards' bCheatChars) and the chosen one (`cheat`: the career ext's `cheats`, ten ids, written by the
  shop job; one no longer owned reads 0). A new career's chosen uber tricks are owned (checked on every character).
- **The hub checks** (ssx3hub/gear.py `ctm_owned`): an account with no career is checked against a new career's summary
  (the new career job's template). `PUT /v1/me/look` and a lobby's `look` verb with an item not owned: 403
  `not_owned`; `PUT /v1/me/riders`: its looks not taken (403 `not_owned`), its uber tricks not owned: that rank's
  defaults. Every look the hub forwards (lobby members, parties, `/v1/me`, a race's `look` lines) passes
  `looks_forward`: a stored look with an item the career no longer owns goes out as the default (logged). The race's
  slot lines carry the career's chosen cheat character for that rider (`cheat N`; `CTM_CHEATS_ONLINE` turns it off);
  without `--ctm` they stay 0 as before.
- **The client** (pc/hub): with a hub that offers CTM and a signed-in player, `PcHubLookOf` reads your rider's look
  from the online career's record (cached by hash, its file fetched when new), never the offline save; no career yet:
  the default look. `PcHubUbersFill` likewise (all defaults unless the six variants are valid). The Riders list goes
  to the hub again whenever the career's hash changes (a Customize, a lodge, a segment), never during a race or a
  segment (`career: the online looks follow career H`).
- **Customize on the online record** (pc/hub/hublodge.cpp, the lodge's code with a mode): the Riders tab's Customize
  puts player 1's offline profile aside byte for byte (the K6 set plus the staged uber tricks, the player name and
  the game path), pins the online career into profile 0, stages its uber tricks and opens Setup Character on it (Equip
  Gear, Rider Details: uber tricks and cheat characters, the name). The game path is single event while it is up, so
  the uber-trick screen equips owned variants and sells none (its buy plays the error sound off game path 0); the
  store and the attributes are the lodge's. Its back (or Continue) sends an equip order when something changed and puts everything
  back (logged "byte for byte"); the offline save is never written. With no career yet the first Customize asks the
  hub to make one (`POST /v1/me/career`, the new career job in a thread, `making`) and says so in a toast; the hub's
  `career.order` event brings the career, and the next Customize opens on it. While the lodge or Customize is up,
  profile 0 holds the scratch copy: a profile save then (Rider Details' Options can offer one) writes the player's own
  profile 0 as put aside (pc/ctm/ctm.cpp's `career_save` hook, logged), never the online career. The cheat character
  is read from player 1's player row (Rider Details' select writes it there) and put back with the row.
- **The equip order** (`POST /v1/career/orders` with `worn`, `ubers` (six variants) and `cheat` alone): any rider, no
  lodge, refused while a segment runs (409 `in_session`) or another order is checked (409 `order_running`); session
  starts and Continue wait for it. The shop job applies it as K6's orders (`uber G V`: an offered variant no longer for
  sale, or the record's own; `cheat C`: one the record unlocked, 0 none, into the ext's `cheats`; `worn`: the equip
  rules), with no lodge checks; a stale base, a malformed order: 409 / 400. The state is in `GET /v1/me/career`'s
  `order` (`{id, state, hash or why}`) and pushed as `career.order`; the client toasts "Customize saved." or "Customize
  not saved.". The lodge (K6) now shows Rider Details: its uber tricks bought (`buy_ubers: [[grab, variant]]`, the
  job's `buyuber G V`: offered, for sale, the money; reduceMoney, the sale bit cleared), the chosen ones and the cheat
  character go in its order too; outside a lodge `buy_ubers` is 409 `not_at_lodge`.
- **The looks' migration** (`hub_stub.py --ctm-migrate-looks --state S [--records R] [--exe SERVER] [--dry-run]
  [--force]`): the operator's job when online CTM ships, the hub stopped, never at a hub's start. Every non-dev
  account's six looks keep only what its online career owns (no career: a new career's, so the free items; the
  template made with `--exe` if missing); every account gets the Alpha Tester title (`unlocks`, RANKED.md 5.5: it
  stays once earned); an account whose looks changed gets a one-time notice ("Your online looks were reset: ...",
  `/v1/me`'s `notice`, shown as a toast, cleared by `DELETE /v1/me/notice`), one only marked gets "Alpha Tester title
  unlocked.". Logged per account by id; meta `ctm_looks_migrated` {at, accounts, items_reset, marked}; a second run
  needs `--force` (the meta then holds the last run's numbers). `--dry-run` prints what a run would reset and mark.
- **Test steps and knobs:** `open:customize` (your first rider's Customize, from the hub's Play tab or the lobby
  screen); `SSX3_CTM_CUSTOM_TEST=wear:ID,uber:G:V,cheat:C,save` (applied on the scratch record at Setup Character's
  back, as the screens set them; `save` makes the game's profile save and checks it holds the own profile; the back
  itself is the pad's).
- **Evidence (Linux, a local hub_stub --ctm with the -O2 server):** forged looks through the hub (a jacket the career
  doesn't own) refused on `PUT /v1/me/look`, `PUT /v1/me/riders` and a lobby's `look` (403), an owned one taken; the
  first Customize made the career (the job 4.9 s), the next one's equip order was done in 5.0 s, the offline profile
  came back byte for byte, and the next client run and a hub restart showed the stored look (the hub's stored look
  for that rider = the career's worn set); a cheat character chosen in Customize, then a gear change that kept it; a
  lobby race: the descriptor's slot line `cheat 12`, its `look` and `ubers` lines from the career, the same look hash
  in the hub's scene and the client's race, the same worn line on the client and the server, 460 hashes checked, 0
  bad; a profile save during Customize
  held the own profile. The shop job's 11 orders (a lodge buying an uber trick, equip orders, 8 refusals) gave the
  same results and hashes with the Linux -O0 / -O2 servers and the Windows -O0 / -O2 exes. The migration on a
  scratch copy of a test hub's files (6 accounts, 2 with an unowned item injected): the dry run changed nothing, the
  run reset the 2 items and marked 6, a second run was refused, `--force` ran with nothing to do. A hub without
  `--ctm`: forged looks taken (today's behaviour), a client's offline looks sent as before.

## 77. K8: career boards and progress (round K8, 2026-12-21; CTM3_TECH.md 7, 11; CTM3.md (private notes) answers 6, 22)

Online Conquer the Mountain on the boards, behind the hub's CTM switch (`hub_stub.py --ctm`). Without it the records,
the boards, the API and the website are today's: no `career` field, no progress calls (an unknown path's reply), the
same fixture.

- **A career event in the records** (`ctm_record_event`, at the event segment's server exit, outside LOCK): a race
  row (`run_key` the segment's folder, `ctm1_02_event0_PORT_TIME`; the course's track; event race; 1 human, 5 AI;
  outcome finished when the event was decided, ended for a quit or the hub's end, crashed without the segment's end
  commit) with `kind` 'ctm'; its riders (the player's `career` JSON: the career it started from and ended at, the
  attribute levels of 77, the medal); each segment heat as a heat (`[ctm] event heat H (segment heat N) over ...`:
  places and times, a rider still riding at the player's finish a DNF; a repeated heat is another heat). The player's
  finished heats whose finish the player drove go on the course's open board (`race-ara1` .. `race-era5`) as runs;
  a run in the top 10 keeps the event's input log (version 3, the careers inside). XP by xp_award; never rated (no
  ladder). The segment JSON carries `records` ({best, rank, new_best, board, epoch}) and `xp`. No replay code.
- **The columns:** `races.kind` (TEXT, 'ctm' or NULL) and `race_riders.career` (TEXT), added by a --ctm hub when it
  opens the records file (logged once); RECORDS_SCHEMA stays 4 (its bump comes when CTM ships, TODO). An older hub
  reads the file as before (its named columns ignore them).
- **The tag:** with --ctm every read that gives a row's `format` also gives `career` (RUN_FORMAT_SQL + RUN_CAREER_SQL):
  "solo" for a career event's run (one human: Career), "coop" for a co-op career's (two humans: Co-op, K11), null
  otherwise; on `/v1/records`'s `top`, `/v1/records/{board}`, bests, the moderation's runs and the race (`career`).
- **The progress boards** (`career_progress (account_id, board, value, character, reached_at)` in the career store,
  written in the transaction of every career write: create, segment commit, shop job; a K4-K7 file gains its rows
  when the store opens; round K18: `character` is NULL, the value is the account's one career's: section 92): `medals` (Medal points: platinum 4, gold 3, silver 2, bronze 1 over the 26 score types, of
  104), `completion` (the stats screen's percent, of 100), `collectibles` and `big-challenges` (of the new career
  job's totals over the peaks' locations; `of` null before that job ran). Each account's value is its one career's
  (round K18; until then its best character's, that character shown); one value one rank, the earlier to reach it first; no epoch (the careers as
  they are). `GET /v1/progress[?top=1-3]` and `GET /v1/progress/{board}` (paging, `around=me` signed in, the viewer's
  row as `you` and `viewer_row`), and the internal API's `/i/v1/progress[/{board}]` (`viewer`, `around` account ids);
  never an account id in a reply. Only with --ctm: otherwise both are unknown paths.
- **The alpha's wipe** (`hub_stub.py --ctm-wipe EPOCH --state S [--records R] [--dry-run] [--force]`, CTM3.md (private notes) answer
  6): the operator's job at the first public season, the hub stopped, never at a hub's start. The careers made in
  EPOCH go with their commits, progress rows and the blobs nothing else needs (the new career template kept); EPOCH's
  career runs go (runs whose race is of kind 'ctm'), with the kept input logs no other run needs; the races, riders,
  heats and XP stay. Each wiped account's stored looks keep a new career's items and it gets a one-time notice ("Your
  online career was reset for the new season: ..."). Logged per account by id and in the moderation log (actor ops,
  action wipe); meta `ctm_wiped` {EPOCH: {at, careers, commits, blobs, runs, input_logs, look_items}}; a second run
  for EPOCH needs `--force`; `--dry-run` prints the counts.
- **inputlog_check on a career event:** a version-3 log runs with an empty career folder (the re-run takes the
  careers from the log); its heats are the `[ctm] event heat` lines (each segment heat), compared with race_heats and
  the runs as a match's; the re-run's end commit (`[ctm] commit N kind end ... hash H`) is compared with the store's
  (career_commits, kind segment, of the race).
- **The website** (web/): the tag after a run's name reads "Career" / "Co-op" (`BoardText.Tag(format, career)`; the
  Showoff's "1v1" otherwise) on the board's rows, podium and header, the leaderboards' tiles, a profile's bests and
  the admin's runs; `/leaderboards/career` (the four boards, each with its first three) and
  `/leaderboards/career/{board}` (25 a page, "Around you"), linked from the leaderboards beside the ladders only
  while the hub answers `/i/v1/progress` (404: not found). The contract lists `career` and the two progress calls;
  its tests run a third hub with `--ctm` on `--fixture DIR --ctm` (made-up careers and one career event; an
  internal-only hub may run --ctm without --exe: the store and the boards, no sessions).
- **Evidence (Linux, the -O2 server and a headless -O2 client, a local `hub_stub.py --ctm`):** a session (a new
  career, the station at 17, Continue to Snow Jam, the gate by the server's `SSX3_CTM_GATE_TEST`, the event ridden by
  the client's autopilot for two heats, then the hub's end): the race `ctm1_03_event0_...` of kind ctm, outcome
  ended, 2 heats x 6 riders; runs 4:04.30 and 3:53.71 on race-ara1 (the second the account's best: #1, NEW BEST, its
  v3 log kept, 45,072 bytes); `/v1/records/race-ara1` with --ctm tags the row solo, without it has no `career`;
  `inputlog_check.py --run 2`: 1,074 state hashes, 0 differ, both crossings, 12 rider-heats and both runs equal,
  MATCH (the end commit not compared: the hub's end). The same records and state read by fork main's hub and by
  this hub without --ctm: `/v1/records`, three boards and `/v1/progress` (401, an unknown path) byte-identical.
  The wipe on scratch copies: the dry run changed nothing; the run removed the career, its 4 commits, 3 of 4 blobs
  (the template kept), its progress, both career runs and the kept log, kept the race, reset 1 look item and set the
  notice; a second run refused (exit 1); `--force` ran with nothing left. The hub's self-tests (with
  `ctm_boards_self_test`), the website's component tests (402) and contract tests (15, a --ctm hub among them) pass;
  `--fixture DIR` without --ctm gives the same data as fork main's.
- **Open:** a career event's replay; the game client's Records tab shows no tag; the cheat character on the boards.
  The tampered copies of that log (a stick held for 2,000 ticks in slot 0, the re-run identical) were the test's
  doing, not the event's: round K3c, next.
- **K3c: a career event's inputs (round K3c, 2026-12-21).** The career event's rider takes slot 0's pad on the server,
  the client and the re-run, as a race's rider does, in every heat. K8's tampered copies re-ran identically because of
  two things in the test:
  1. **The development autopilot (`SSX3_TRACK_AUTOPILOT`) sends nothing online.** The client samples its pad at the
     frame's start (pc/net/netgame.cpp: the device pad as cSSXApp::preUpdate left it). The autopilot writes the device
     pad later, at tick_input, and the next preUpdate samples the device again. So an autopilot client sends neutral
     pads, and its rider rides hands off on slot 0's neutral pad. It is not a computer rider, and it still finishes (a
     race in 6th, 4:10.48; the event's heats in 6th and 5th). Its log's frames code to 16 bytes, with no pressed tick
     (`--info` counts 0 pressed ticks for the slot). This is the online autopilot's frame of lag in K3's notes.
  2. **The right stick (pad values 16-19) is read by no race.** Held for 2,000 ticks, even at 255, it re-runs equal, in
     a race and in an event. The left stick at 16 of 255 already changes the re-run. K8's report doesn't record its
     command; its "stick value 16" fits pad value 16.

  Measured (Linux -O2 server and headless -O2 client on loopback, a new career, Snow Jam: the event `career 1` on
  path 0, seed 0x5101, and a plain race on path 2; slot 0's value held over race ticks 2,000-3,999; `inputlog_check.py
  --log`, state hashes every 30 ticks):

  | Log (how ridden) | untampered | left stick 255 (20) | left stick 16 (20) | forward (22) | a jump held (10) | right stick (16) |
  |---|---|---|---|---|---|---|
  | race, autopilot (15,650 ticks) | MATCH | 455 of 521 differ | differ | 255: differ | - | 16: equal |
  | event, autopilot (2 heats, 29,463 ticks) | MATCH | 916 of 982 differ | differ | 255: differ | - | 16 and 255: equal |
  | event, scripted (2 heats, 31,589 ticks) | MATCH | 986 of 1,052 differ | differ | released: differ | differ | 255: equal |

  In the scripted event the second heat (after the career's restart) takes the pad too: left stick 255 or forward
  released over race ticks 20,000-21,999, the hashes differ from tick 20,010 or 20,070 on. The scripted event's client
  checked 1,052 hashes with 0 bad. Its ride was release_race.sh's: forward held, a jump every 5 s (`SSX3_NET_PAD`).
  Every differing re-run differs at the tampered range's first check, 10 or 40 ticks in. Again on fork d0870ceb
  (K9 landed) with K3c's tool: the scripted event rode the same two heats (1,041 hashes on the client, 0 bad);
  untampered MATCH; left stick 255 or forward released in heat 1 and left stick 255 in heat 2: MISMATCH; the
  right stick: equal.
- **inputlog_check (K3c):** without `--records`, a career log re-ran to "MISMATCH: the re-run wrote no end commit"
  whenever it ended at an undecided heat, as every log a server writes at a heat's end does (fork main's tool on the
  scripted log above). Now the re-run's last event heat decides: an end commit is wanted only after a heat that decided
  the event or ran out of heats. With `--records`, as K8 made it (the race's outcome). Also new: `--tamper ... --hold
  N` holds the value for N ticks, and `--info` gives each slot's pressed ticks.
- **K14b: a log ridden with a test knob says so (round K14b, 2026-12-22).** Round K14's MISMATCH on a Freestyle event's
  log was the score knob: `SSX3_CTM_TEST_SCORES` was set on the live server and client, and inputlog_check's re-run
  drops every `SSX3_*` setting of the caller. Nothing is wrong with the event or with the re-run (CTM3_TECH.md 11,
  K14b's notes). The race server now writes the knobs into the log (`test NAME=value ...`); inputlog_check refuses such
  a log, or re-runs it with them set under `--test-knobs`. The hub reads the header as before (an unknown line).
- **Tests:** a log for inputlog_check, a tamper test or a replay test must be ridden with scripted input (the client's
  `SSX3_NET_PAD`), never the autopilot. release_race.sh already rides scripted input (`ride.txt`). K8's end-to-end
  session should do the same when it is run again. The online autopilot itself rides hands off wherever the tests
  lean on it (track_check.sh `--autopilot`, hub_check.sh's vote profile): TODO. *(Round AP1, below: it steers now,
  and its logs hold its input.)*
- **AP1: the online autopilot steers (round AP1, 2026-12-21).** K3c's point 1 is fixed: an online client sends the
  development autopilot's pad, its rider steers as offline, and its input log holds that input.
  - **The fix** (pc/net/netgame.cpp `AutopilotPad`, pc/tracks/race.cpp `PcTracksAutopilotPad`): the client asks the
    autopilot for its pad at the frame's top, where it samples the device pad (a pad script, `SSX3_NET_PAD`, still
    comes first). It asks once a tick: the bot's counters count ticks, and a frame that ran no tick gets the same
    pad. The input bot reads the state as the frame finds it, the newest tick (predicted while a correction waits),
    as a player reads the picture. That pad is the tick's sample: quantised, sent, ridden by the client's tick,
    logged by the server and replayed by the re-run, as any pad. With a net session (a client, a server, a replay
    viewer) the autopilot writes nothing at tick_input. Offline it drives the device pad there as before, and its
    ring replays re-simulated ticks (the sync test). No protocol change.
  - **Never on the boards:** a release build (`SSX3_RELEASE_BUILD`: host_build.py `--clean` or `--build-id`, so the
    testers' exe and the release's servers) ignores `SSX3_TRACK_AUTOPILOT` and logs "SSX3_TRACK_AUTOPILOT: ignored".
    A player's exe never runs it, so the hub needs no refusal of its own. A development build has its own build id,
    which the release's race servers refuse. hub_check.sh's vote profile therefore needs a development build: since
    tools/pc/VERSION passed 0.9.0, its old `--build-id` advice is not needed (a `--build-id` exe fails the check,
    naming the cause). Not this round's: a release exe still reads the scripted pad (`SSX3_NET_PAD`: release_race.sh
    rides it), a scripted ride a player could set (TODO).
  - **Tests updated:** track_check.sh `--autopilot` passes a race only when the client's autopilot held the pad and
    the client's rider crossed the line (the server's "at the finish" line). hub_check.sh's vote profile wants both
    clients' autopilot and race 1's two humans across. inputlog_check.py's note: an autopilot log holds the ride's
    input now; a scripted ride stays the one that is the same on every run.
  - **Measured** (-O2 development builds; the dedicated server and a headless client on one machine):
    - **A career event, online as offline** (K3's Snow Jam career descriptor: 1 human, 5 AI, three heats): offline,
      the autopilot places 1 / 1 / 1 (heat times 11182 / 10981 / 11309 ticks); online it places 1 / 1 / 1 (11182 /
      10956 / 11309), the event's gold. Before AP1 the hands-off rider placed 6th and 5th. Heats 1 and 3 give every
      rider the same place and time as offline; heat 1's state equals offline's in all but its first tick and the
      clock of its last. Heat 2 starts from a slightly different state (online, the results gate's lockstep ends heat
      1 32 race ticks later, and the leftovers carry over), so its ride differs by 25 ticks. inputlog_check re-runs
      the server's log to a MATCH (1,136 state hashes, 0 differ, 34,092 ticks); slot 0 pressed in 24,006 ticks (before
      AP1: none).
    - **track_check.sh `--autopilot`** on Snowdream (round TK's course; 2 humans, slot 1 the server's bot, lat 40 ms,
      jitter 10): PASS, the client's rider across at 9529 ticks (TK's hands-off rider circled beside the finish until
      race tick 14,842: TRICKY.md 47). 338 hashes, 0 bad; 721 rollbacks (3,813 frames re-simulated): mispredictions of
      the bot's slot, 0 desyncs. Its log re-runs to a MATCH.
    - **Windows = Linux** (Snowdream, 1 human: no other human to mispredict): the Windows exe as server and client on
      Windows, and the Linux exes on Linux, both cross at 9458, all 10,078 ticks' state hashes equal; the Windows
      server's log re-runs to a MATCH on the Linux server, its slot 0 pressed in 6,523 ticks as Linux's. A Linux
      server with a Windows client through WSL also passes (across at 9532 and 9739 in two runs), on another ride:
      that client started late (3,830 of its inputs late, 4,776 catch-up ticks), so the server rode some of its ticks
      on predicted input and the bot saw another race. The autopilot reads the state a client shows, as a player does.
    - **Rollback with forced mispredictions** (offline, `SSX3_SYNCTEST=8 SSX3_SYNCTEST_WRONG=2` with the autopilot):
      0 failures over 11,181 rollbacks (3,727 on wrong inputs), the rider across at 10,976 as without the test.
    - **hub_check.sh's vote profile** (Windows exe, both clients on the autopilot): PASS, race 1's two humans across
      at 12,619 and 11,750 ticks.
    - **The release build** (`--build-id`): logs "SSX3_TRACK_AUTOPILOT: ignored", and its rider rides hands off.
    - **The gates:** the PS2 build byte-identical (elf_check); pun, offset, abi, fmt and override at their baselines;
      the determinism audit 0 findings; classic_check identical at -O0 and -O2; traps 0, odr and ctor_order in their
      baselines; net_selftest passed.

## 78. K9: online Conquer the Mountain in co-op, the world (round K9, 2026-12-21; CTM3.md (private notes) answer 14, CTM3_TECH.md 11)

A co-op career session: two players, each on their own online career, ride one world segment (`career 2`).
Behind the hub's CTM switch (`hub_stub.py --ctm`) like the rest of CTM; solo sessions are unchanged.

- **The start (a stand-in):** `POST /v1/career/sessions {character, coop: <the partner's account id>}`. The first
  request waits (`{"session": null, "pairing": {...}}`; `GET /v1/career/session` shows it, `DELETE` withdraws it, 10
  minutes old: forgotten); the partner's request naming the first player makes one session for both, the first
  player the host (slot 0, its mountain: the next location is its last hub). Refused: oneself (400), an unknown
  account (404), a partner in a session, lobby or event (409 `partner_busy`). The party's invite replaces this at K12.
- **The segment:** both careers made first if missing (the new career job), both files beside the server, the
  descriptor `humans 2`, `riders 2`, `career 2`, `career_rec 0` (the host's) and `career_rec 1` (the partner's),
  slot 1 `ctrl 1 ... flags 0x03`. `career.segment` goes to both players with their own slot and connect token and
  `careers` (the two start hashes by slot; the client downloads and loads both). The partner may read the host's
  career file that the segment rides, nobody else's (`GET /v1/career/file`).
- **The commits:** the server writes one file per slot and commit (`career-NNN-s0`, `-s1`); the hub stores a commit
  when both slots' lines are in, in one transaction (`CareerStore.commit_pair`): both careers move or neither (a
  refusal of either refuses both, logged). The exit's sweep takes both slots' files; a commit with one file only is
  not stored.
- **The flow:** a Transport goes to the world at its target (no event segment), an event's gate parks the session
  ("co-op events come with a later round": K11), a station parks it as before and either player continues; the
  lodge in co-op is refused (409 `coop_lodge`), an equip order of a parked partner moves the partner's career.
  Either player's DELETE or Quit ends the session for both.
- **Functions touched** (tools/online/hub_stub.py): `CareerStore.commit` (split into `commit_check` and
  `commit_apply`; behaviour unchanged) and the new `commit_pair`; the new `CtmPart`; `CtmSegment.__init__`,
  `descriptor`, `launch`, `take`, `sweep`, `ready`, `json` and the new `read_out`, `store_pairs`; `CtmSession.__init__`,
  `json`, `first`, `park`, `end`, `after` and the new `members`; `CtmHub.__init__` (`pairs`); `ctm_route` (sessions,
  session, orders, DELETE); the new `ctm_pair`; `ctm_file_call`; `ctm_stop_all`; the equip order's parked session in
  `ctm_shop`; `career_self_test` and its stand-in server (`CTM_FAKE_SERVER`).
- **Tests:** the career self-test's co-op part (the stand-in server's co-op world: a pair, a pair with one file
  outside out/ refused whole, a station, the next segment from both stored careers, the Quit for both; the partner's
  file; the co-op lodge refused).

## 79. SR1: a solo event's restart in the records (round SR1, 2026-12-21; MODES_ONLINE.md 28)

- **The run after the last restart.** A solo event may restart from its pause menu (MODES_ONLINE.md 28). The race
  server logs `[match] restart N at race tick R:` where an attempt is abandoned; the run starts again at R + 2.
  `run_text` (tools/online/hub_stub.py) gives the log from the last such line on. `heat_results` (the heat lines,
  the crossings from R + 2), `ride_lines` (XP's ride time) and `standings`' AUTO read only that. An abandoned attempt
  enters no board, no race_heats row and no ride time; the race's row and outcome are the run's.
- **A solo race's heats at the race's end.** `record_heats` (live, each second) skips a race with one human, and
  `record_results` takes its heats at the end, so a finished heat of an attempt that is then restarted never reaches a
  board.
- **The time limit** starts again at each restart (`--race-minutes` per heat, as at the start), up to
  `RESTART_MINUTES_CAP` (180 min) from the race's start.
- **The self-test:** records_self_test 4d: a solo 2-heat Big Air restarted in its heat 2. The abandoned heat 1
  (50,000) is on no board; the run's heats (6,000, 6,500) are on the board and in race_heats; a crossing at R + 1 is
  not the run's; `run_text` and `ride_lines` give the run's.
- **inputlog_check.py** starts its re-run's crossings and heats again at each restart line. The log's header already
  holds only the run's heats and finish lines (MODES_ONLINE.md 28.4).

## 80. K11: online Conquer the Mountain in co-op, the events (round K11, 2026-12-21; CTM3_DESIGN.md 5, CTM3_TECH.md 11)

A co-op career session's event: both players ride the career's Race at a Race course (locations 0-4) together,
two humans and 4 AI, each on their own career. Behind the hub's CTM switch like the rest of CTM; solo sessions and
their events are unchanged.

- **The flow:** in a co-op world either rider's event gate opens the partner's card in the game (Join / Not now, 10
  s; HUB.md 78's park at a gate is gone). Join ends the world segment at the gate (`[ctm] boundary event`), and the
  session's next segment is the event for both; Not now or no answer and the world rides on. After the event the
  session goes on as a solo one does (the world at the course's bottom); either player's Quit ends it for both.
  Freestyle events, rivals and peak runs are refused in co-op as in solo (their segments come later).
- **The segment:** the descriptor `mode 0`, `event 0`, `humans 2`, `ai 4`, `riders 6`, `intro 1`, `career 2`,
  `career_rec 0` (the host's) and `career_rec 1` (the partner's), no `freeride`; slots 0-1 the humans (slot 1
  `ctrl 1`), slots 2-5 the AI riders (`assign_ai`, none a human's character). Each player gets its own slot's token;
  both commits are stored as a pair at the event's end (`commit_pair`, HUB.md 78).
- **The records** (`ctm_record_event`): the race has both humans (slot 0 the host, slot 1 the partner) and 4 AI, kind
  `ctm`, so it reads Co-op; each human's heats are runs on the course's open board (one per heat, the crossing the
  player's own); each rider row's career JSON has its own base, end and medal (the server's `partner medal` for slot
  1); XP for both (xp_award with two humans); the badges and XP go on the segment per account (`records_by`,
  `xp_by`), and the session JSON gives each player its own.
- **inputlog_check.py:** a co-op event's log re-runs as a solo one's; each human slot's end commit is compared with
  its own rider's stored commit (race_riders' account for the slot), slot 0's as before.
- **Functions touched** (tools/online/hub_stub.py): `CtmSegment.__init__` (the AI for an event: 6 minus the humans),
  `descriptor`, `json`; `CtmSession.after` (no park at a co-op gate); the Transport kinds in co-op; the new
  `CTM_PARTNER_MEDAL_RE`; `ctm_record_event`; `CTM_FAKE_SERVER` (a co-op gate, the event's three heats and the duo's
  gold, the world after it); `career_self_test` (K11's part) and `ctm_boards_self_test` (the co-op event's race).
- **Tests:** the career self-test's K11 part (a co-op session: the gate, the event's descriptor with both careers and
  4 AI, both end commits each paid its own, the gold in both summaries, the world after it and the Quit); the boards
  self-test's co-op event (a race with two humans and 4 AI read Co-op, both humans' runs per heat, slot 1's career
  JSON with its own medal, XP for both); the wipe's counts with it.

## 81. K3d: online Conquer the Mountain's Freestyle events (round K3d, 2026-12-21; CTM3_TECH.md 11)

A solo career session's Freestyle event: the career's Slopestyle (R&B, Style Mile, Kick Doubt: locations 5-7), Big
Air (8-10) or Super Pipe (11-13) at its gate, the rider alone against the five simulated scores of the game's own
Freestyle handler, as offline. Behind the hub's CTM switch like the rest of CTM; Races, co-op and the world are
unchanged.

- **The flow:** in a solo world a Freestyle course's gate (`[ctm] boundary event`) or the map's Transport to its event
  (start 254) starts the event segment, as a Race course's does; after the event the session goes on at the course's
  bottom. In co-op both still go to the world: the gate parks as before ("the event at location L comes with a later
  round") and a Transport to a Freestyle event is the world at its location (K11b).
- **The segment:** the descriptor `mode` and `event` from the course's type (`EVENT_CODES`: Slopestyle 1 / 1, Big
  Air 2 / 3, Super Pipe 3 / 2), `humans 1`, `ai 0`, `riders 1`, `intro 1`, `stats_max 0`, `career 1`, `career_rec 0`,
  slot 0 only (no AI riders: the handler's simulated scores are not riders).
- **The heat lines:** `[ctm] event heat H (segment heat N) over at race tick T: place P, score S; next heat X; ...;
  riders 0: cC pP sS; 1: ...` (slots 1-5 the simulated scores; the human's -1 when the time ran out).
  `CTM_EVENT_HEAT_RE` and `CTM_EVENT_RIDER_RE` read `time` / `t` and `score` / `s`; `ctm_event_heats` gives the
  points as the value (-1 and dnf for a time-out).
- **The records** (`ctm_record_event`): the race's event is the course's (`slopestyle`, `bigair`, `superpipe`), its
  board `{event}-{code}` (the course's open score board, better higher: `slopestyle-ass1` ...), `ai` 5 (the
  simulated scores), rider rows with `score` (no time). The player's finished heats (its own crossing, points above
  0) are runs on that board; a time-out is none. XP as a solo event's.
- **inputlog_check.py:** reads the score lines too (a Freestyle event's log re-runs as a Race's).
- **Functions touched** (tools/online/hub_stub.py): new `CTM_TRICK_COURSES`, `ctm_trick_event`,
  `ctm_event_course(loc, coop)`; `CtmSegment.__init__` (no AI characters at a Freestyle course) and `descriptor`;
  `CtmSession.after`; `ctm_transport_next`; `CTM_EVENT_HEAT_RE`, `CTM_EVENT_RIDER_RE`, `ctm_event_heats`,
  `ctm_record_event`; `CTM_FAKE_SERVER` (a `trick_gate` marker: R&B's gate, its three heats with scores and gold,
  the world after it); `career_self_test` and `ctm_boards_self_test` (K3d's parts).
- **Tests:** the career self-test's K3d part (a solo session: world, R&B's gate, the event's descriptor with no AI,
  the end commit and R&B's gold in the summary, the world after it, the Quit; a Transport to Crow's Nest's Big Air is
  its event); the boards self-test's Freestyle event (the score lines read, a time-out a DNF, the race on
  `slopestyle-ass1` with one human and 5 simulated, the heats' points as runs, the board's best first, no co-op
  Freestyle board yet); the wipe's counts with it.

## 82. K3e: online Conquer the Mountain, the rival events and peak runs (round K3e, 2026-12-21; CTM3_TECH.md 11)

A solo career session's backcountry events: the rival events (rival time and rival points at Happiness, Ruthless
and The Throne) and the peak runs (time and points: Peak 1 from Happiness, Peak 2 from Ruthless, All Peaks from The
Throne). Behind the hub's CTM switch like the rest of CTM. Races, the world and co-op sessions are unchanged.

- **The flow:** the offline game starts these events only from the map. So does the online career: the pause menu's
  Transport to one of them ends the world segment with a Transport whose start is 240 + the event (244 rival time
  ... 251 All Peaks' points run). The server checks the record's locks first (the map's own rules; a locked event's
  Transport is refused and the world rides on). `ctm_transport_next` turns it into that event's segment at its
  backcountry (a run only from its own peak's). After the event the world goes on where the event left the rider
  (a rival event: its backcountry; a run: where it finished, e.g. Metro-City after Peak 1), from start -2. A run
  that misses its goal (over the clock, under the target) ends its segment with no medal; the session starts it
  again from the top (as the offline Retry), up to 8 in a row; Quit from the pause menu goes to the world. In a
  co-op session these Transports go to the world there (co-op rivals and runs: K11b).
- **The segment:** `career 1`, no `freeride`. A rival event: `mode 5` (rival time) or `mode 6` (rival points),
  `event 4` / `5`, `humans 1`, `ai 1`, `riders 2`, slot 1 the peak's rival (Mac, Nate, Psymon; Griff, Zoe, Elise
  when the player rides that rival: the server refuses any other). A run: `mode 5` (time) or `6` (points),
  `event 6`-`11`, `ai 0`, `riders 1`, the location its peak's backcountry (14-16).
- **The records** (`ctm_record_event`): the race of kind `ctm` as a Race's. Rival time runs go on the backcountry's
  Race board (`race-abc1`, ...). Rival points scores go on its Backcountry board (`bcjam-*`). Time runs go on the
  Marathon Race boards (`peakrace-*`) and points runs on the Marathon boards (`peakjam-*`). Each is the same course
  and measure as online play's. A run out of its clock has no time (not a run on the board).
- **Functions touched** (tools/online/hub_stub.py): `ctm_transport_next`; `CtmSession.go` and `after` (the event
  kind in `next`, the world where the run left the rider, a missed run's retries, co-op); `CtmSegment.__init__` (the
  rival) and `descriptor`; `ctm_event_heats` (a points event's score; a run out of its clock); `ctm_record_event`
  (the board by the event); the new `CTM_START_EVENT_KIND`, `CTM_BACKCOUNTRIES`, `CTM_RIVALS`, `CTM_PEAK_EVENTS`,
  `CTM_DNF_TICKS`, `CTM_RUN_TRIES`, `CTM_RUN_MISSED_RE`; `ctm_peak_self_test`.
- **Tests:** `ctm_peak_self_test` (the Transport's starts, each kind's descriptor and the server's descriptor check,
  the routing in solo and co-op, a missed run's 7 retries then the world, the scores, the boards); the other suites
  unchanged.

## 83. K12: online Conquer the Mountain in co-op, the flow (round K12, 2026-12-21; CTM3_DESIGN.md 2.3, CTM3_TECH.md 11)

How two players start, leave, drop, shop and come back in a co-op career session. Behind the hub's CTM switch like
the rest of CTM; solo sessions, their events and parties for other modes are unchanged.

- **Ride together:** `POST /v1/career/sessions {character, party: true}` in a party of exactly two (409 `no_party`
  otherwise). The other member riding a solo session: a **drop-in** (the session gains the partner, `away: joining`
  until its career is in, then the hub's regroup: the world segment ends, the next one is co-op at the host's
  place; during an event, after it). Else a pair as K9's (the first request waits; the other gets `career.invite`
  `{from, character}`; its request makes the session, the first requester the host). K9's `{coop: account}` pairing
  stays for tests. The client: the career page's second button "Ride with NAME" ("Join NAME" after the invite's
  toast), "Waiting for NAME" while the pair waits.
- **The session's members:** `away` per account: `dropped` (the game parked its rider after the drop's grace),
  `lodge` (its rider at a lodge's door), `joining`. Each segment rides the members who are not away: two, a co-op
  segment; one, a solo segment of that player's career and character in slot 0 (a token for each rider only). An
  away player's own `GET /v1/career/session` shows the session parked (no segment): `coop.away`, the place, a lodge's
  `station` and its own `order`; the partner's shows `coop.partner_away`. The client: AWAY over the parked card,
  "Rejoin" for Continue, "WITH NAME (AWAY)".
- **Rejoin:** `POST /v1/career/session/continue` (or `.../regroup`) by an away player: the hub writes `regroup` to the
  running world segment's control file; the server ends it (`[ctm] boundary regroup ... location L`, L the staying
  rider's) once the staying rider's Big Challenge is over (60 s at most), both commits stored, and the next segment
  is co-op at L, start -1. A dropped rider whose client comes back in the same process rides on in the same segment
  (round CTMDROP1, section 95).
- **Done with an event's results:** `POST /v1/career/session/ready {segment}` (round COSCREEN): the partner's session
  then shows `coop.partner_ready` for that segment. The results stay until both are done, 30 s at most (the client's
  clock). An older hub refuses the call: a press then leaves at once, as before.
- **Park lines:** `[ctm] park slot S kind drop|lodge location L race_tick T commit C`: commit C is that career's last
  in the segment; the hub stores later commits for the riding career alone (`store_one`), and the segment's end
  commit too.
- **The lodge:** the parked rider's client leaves for its lodge; `POST /v1/career/orders` takes its own career
  (`base`: its hash), its own order state (`order_by`), the shop job with its lodge's location; its Continue rejoins.
  Both away (the partner drops while one shops): the session parks with the lodge's station. K9's 409 `coop_lodge` is
  gone.
- **Quit and End session:** a co-op world's Quit carries the quitter's slot (`boundary quit arg S`): that player
  leaves, the session becomes the other's solo session (its host) and rides on from the boundary's place; End
  session (`DELETE`) by a co-op player is its leaving too (the running segment rides on). Nobody left riding: parked.
- **Tests:** the career self-test's K12 part (ride together and the invite, a drop's park and the riding career's
  commits alone, the dropped player's Continue regrouping, a lodge order in co-op on the player's own career and its
  Continue, the next segment from the shop's career, a co-op Quit leaving the other solo, a friend's drop-in on a
  solo session); K9's and K11's parts follow the new Quit (the quitter leaves, the other's End session ends it).

## 84. K13: online Conquer the Mountain in co-op, the presentation (round K13, 2026-12-21; CTM3_TECH.md 11)

What the two players see of each other in a co-op career session. Drawing only on the clients: no hub, protocol,
hash or commit change; solo sessions and other modes look as before.

- **The partner's marker:** its nametag when near and in view; farther (past 140 m) its name and distance over the
  rider; off the screen, under the timer at the top, `< NAME  320 FT` towards its side (m / km with the metric
  option). A parked partner shows `Lodge` or `Away`, dimmed.
- **Notices:** short lines in the HUD message box's style at the left under the collectibles, two at a time, 3 s
  each: `NAME: Collectible 3/44`, `NAME is on this Big Challenge`, `NAME: Big Challenge complete`, `Big Challenge
  ended`, `NAME: Gold medal` (the partner's medal), `Riding with NAME`, `NAME joined`, `NAME left`, `NAME is back`,
  `NAME dropped`, `NAME is in the lodge`. Online each shows only once its tick is confirmed (never one a rollback
  undid).
- **Cards** (the same column, with the pad's Cross and Triangle): the gate's ask (`NAME: EVENT`, Join / Not
  now), the Transport vote (`NAME: Transport to Snow Jam`, Accept / Decline; the proposer sees `Waiting for NAME`,
  then `NAME declined` or `NAME did not answer`), a Big Challenge's offer (Start / Decline) and retry (Retry / Give
  up).
- **The loading screen:** a card per rider (name, character, load bar or READY), under each its money, collectibles,
  medals, outfit items and the 7 attributes as pips of 11; the place and `1 of 2 ready` beside them. Round K13b: the
  place by its own name (`Green Base Station`) with its course picture, or no picture box at a station; the HUD is not
  drawn under the screen's dissolve into the ride; no tip on where the career is saved, and none of the solo tips that
  do not hold for two (the solo screen keeps its own).
- **Results for two:** after each heat a card in the middle (`Heat 1   Duo 2nd   14 pts`, both riders' places,
  `Next: Heat 2` / `Heat 1 again`), into the next heat's countdown; at the event's end `Final   Duo: Gold` and per
  rider its place, medal and cash, and the same under your result on the results screen after the race (THE DUO).
  Any event kind that fills K11's result (K11b's Freestyle, rivals and peak runs).
- **Code:** fork pc/ctm/coophud.cpp (new), pc/net/spectate.cpp (the marker), pc/hub/hubload.cpp and hubctm.cpp (the
  loading screen), hubreturn.cpp (the results screen's duo); the texts in pc/ctm/coop.cpp, coopmission.cpp and
  world.cpp.
## 85. K12b: the snapshot join (round K12b, 2026-12-21; CTM3_TECH.md 5.6, 11)

A co-op rider whose game process died mid-free-roam rejoins the running world segment from its partner's snapshot,
relayed by the race server; the partner never reloads. K12's regroup stays its fallback. Only `career 2` world
segments; an event segment's drop is K12's park and regroup; solo, races, Free Ride and other online play unchanged.

- **The hub:** a dropped member's Continue (or Rejoin) while the partner rides the world on (the session running,
  the current segment a running two-rider world) no longer writes `regroup`: the member's away state becomes
  `snapjoin`, its own view shows the running segment with its same token and slot (`career.segment`: its new game
  connects to it), the partner's view `partner_away: joining`. The server's line `[ctm] unpark slot S race_tick T`
  (its rider rides again) clears it; the segment's commits are stored in pairs again from there (the park's
  `parked` entry goes). A join not done in `CTM_SNAPJOIN_S` (150 s) falls back to the regroup (the control word,
  once); the server regroups by itself when the join cannot run or fails (`[ctm] boundary regroup ...`), and the hub's
  K12 handling takes it from there. Off by default since fork f8a4c25b (the user's call,
  2026-12-22: K12's regroup for every Continue); `SSX3_HUB_SNAPJOIN=1` with the server's `SSX3_NET_SNAPJOIN=1` turns it on.
- **The server** (fork pc/net/snapjoin.cpp, pc/ctm/ctm.cpp's co-op drop): takes the join when the slot's rider is
  drop-parked, the partner rides and is connected, and the connecting client is a fresh process (SESSION.md 44);
  relays the exchange between the two clients only; once the joiner's DONE comes, schedules the unpark 15 ticks ahead
  (`kPcCtmCmdUnparkAt`, the park's way) and logs `the snapshot join is complete`. Without `SSX3_NET_SNAPJOIN=1` it is off
  (the rejoin regroups as in K12).
- **The clients:** the joiner loads the segment's start, replays the server's section commit list from its own disc,
  sends its blocks' hashes (HELLO), gets the partner's snapshot hashes (DIFF), sends the 64-bit hashes of the 16-byte
  chunks of the blocks that differ, gets the chunks as bytes, zeros or copies of its own chunks (DATA), checks each
  rebuilt block's hash and restores the whole at once; then the catch-up from the server's frames. The partner serves
  from a hash-confirmed snapshot at or after the park (its ring keeps eight); its game is not held.
- **Measured** (loopback, -O2, the drop 40-70 s in, the new process 10-15 s later): Linux, no section commit yet:
  348-448 blocks differ, 0.61-0.65 MB down and 0.78-0.92 MB up for the joiner (1.4-1.8 MB relayed in all), restored
  1.1 s after its start, riding again 0.8 s after the restore; Linux with two section commits before the drop
  (`SSX3_FREEROAM_PLACE`, the joiner replaying both from its disc in 0.1 s): 699 blocks, 0.77 MB down, 1.5 MB up,
  2.3 MB relayed, restored 1.7 s after its start. 0 bad state hashes after on both clients, no desync, the partner
  never reloads, both careers' end commits stored. Windows (the server and both clients the Windows exe): 364-369
  blocks, 0.67-0.68 MB down, 0.84 MB up, 1.5 MB relayed, the same results.
- **Fallback forced:** `SSX3_NET_SNAPJOIN_FAIL=hello|data|partner` (a test: the joiner before its HELLO or after the
  DATA, the partner's refusal) and `SSX3_NET_SNAPJOIN=0`: each time the server's `boundary regroup` (both reload at
  the staying rider's place), the partner 0 bad hashes. A real failure took the same path while testing (an early
  build refused section bytes after a commit replay: the regroup).
- **Trust:** see the round's notes in CTM3_TECH.md 11 (K12b): the joiner writes bytes its partner sent into its own
  game memory, bounded to its own rollback set; the career record and boards stay the server's (CTM3_TECH.md 3).
  Round K12c: the server takes the restore only when the joiner's state hash of the restored tick is its own, and
  the joiner refuses received words of two pointer shapes (CTM3_TECH.md 11, K12c's notes: what remains).
- **Round COLODGE: the lodge both share** (it replaces round LODGE1's way back into the running segment, `CTM_LODGEJOIN`):
  a co-op world that ends with `boundary station arg 4` parks the session as the lodge. `POST /v1/career/session/lodge
  {"menu": lodge|equip|buy|attributes|details|riders, "ready": bool, "alone": bool?}` says where one is, at
  each change: 400 `bad_request`, 409 `not_together` (no shared lodge), `not_ready`, `busy`. The
  session's JSON has `coop.lodge` = `{"you": {menu, ready, from}, "partner": {menu, ready, here, from, career}}` (`from`:
  the career hash one came in with; `here` false once its game's event stream has been closed for 4 s).
  Both ready and no order running: the next world segment at the lodge. `alone`: that member rides on, the other's
  lodge stays (`away` `lodge`, its Continue regroups; its `station` says `from` too). Continue meanwhile: 409
  `together`. Nobody there for 10 minutes: the waiting server is let go, the session stays parked. A hub's restart
  keeps the lodge open.
- **Tests:** the career self-test's K12b part (the drop's park, the Continue's same token and no regroup, the unpark
  line, the commits in pairs again, the chain whole); K12's regroup part runs with the join off.

## 86. K11b: online Conquer the Mountain in co-op, Freestyle, rivals and peak runs (round K11b, 2026-12-21; CTM3_DESIGN.md 3, 4, 8, CTM3_TECH.md 11)

A co-op career session's other events: the Freestyle events (Slopestyle, Big Air, Super Pipe), the rival events and
the peak runs, for both riders at once, each career paid by its own record. Behind the hub's CTM switch like the
rest of CTM; solo sessions, co-op Races (K11) and the world are unchanged.

- **The flow:** a co-op world's gate at a Freestyle course, and the vote's Transport to a Freestyle event, now start
  that course's event segment for both (they went to the world there). The vote's Transport to a backcountry event
  (start 244-251, K3e) starts that event's segment for both: the server refused it first when the host's record has
  it locked ("Event locked" on the proposer's screen, the world rides on); the partner's record locked is carried
  (the host's mountain). After the event both go on as in solo (a rival event: its backcountry; a run: where it left
  the host, from start -2; a missed run again from the top, up to 8 in a row).
- **The segments:** `career 2`, no `freeride`, both careers (`career_rec 0`, `career_rec 1`), slot 1 the partner
  (`ctrl 1`, `flags 0x03`). A Freestyle event: its mode and event, `humans 2`, `ai 0`, `riders 2` (the handler's five
  simulated scores, doubled by the game). A rival event: `mode 5` / `6`, `event 4` / `5`, `humans 2`, slots 2-3 the
  peak's rival pair's members neither player rides (pair order), a stand-in for a partner who is one of the pair
  (`ctm_coop_rivals`: a character neither player's nor the pair's, drawn from the segment's seed): `ai 2`, `riders 4`;
  both players the pair (Mac and Griff, Nate and Zoe, Psymon and Elise): the duel, `ai 0`, `riders 2`. A run: `mode
  5` / `6`, `event 6`-`11`, `humans 2`, `ai 0`, `riders 2`, from its peak's backcountry. The server checks each
  (pc/ctm/event_trick.cpp and event_peak.cpp's descriptor checks).
- **The lines:** a co-op Freestyle heat's line names slots 0-1 as the players (each its own score, the duo's place)
  and slots 2-6 as the doubled simulated scores; the head's `score` is the host's own. A rival event's and a run's as
  K3e's, both players in slots 0-1. The end line carries `medal X` (the host's) and `partner medal Y`.
- **The records** (`ctm_record_event`): the race of kind `ctm` with both players (read Co-op); each player's heats
  ridden (its own score or time) as runs on the course's board, as solo; the AI rows the line's (a Freestyle event's
  five simulated scores, a rival event's two, none in the duel or a run); each career its own medal.
- **Functions touched** (tools/online/hub_stub.py): `ctm_event_course` (co-op Freestyle has its segment),
  `ctm_coop_rivals` (new), `CtmSegment.__init__` and `descriptor` (the co-op event's kind), `CtmSession.after` (the
  co-op Transport to a backcountry event), `ctm_record_event` (the AI count); the fake server's co-op rival event and
  world Transport; the self-tests.
- **Tests:** `ctm_peak_self_test` (the co-op routing: a Transport to a rival event, a gate and a Transport at a
  Freestyle course, a run from the wrong backcountry; each co-op descriptor: Big Air, the pair, the stand-in, the duel
  at two peaks, a points run; the co-op Race's descriptor as K11's; a co-op Freestyle heat's line), the career
  self-test's K11b part (a co-op session's Transport to Peak 1's rival time: its 2v2 descriptor with Griff and a
  stand-in, both end commits, each career paid its own), the boards self-test's co-op Freestyle event (its race,
  two humans and five AI, both players' runs on the course's board, each career's medal); the other suites unchanged.

## 87. K14: online Conquer the Mountain's polish: a first ride at Happiness, the lost final (round K14, 2026-12-21; CTM3_TECH.md 11)

Behind the hub's CTM switch like the rest of CTM. The game side of K14 (the partner's messages in its own record,
every location's paths in a world segment, Session points per rider, a lost final ending the event, the first-time
flag) is in CTM3_TECH.md 11, K14's notes; two of its parts reach the hub:

- **A career's first ride:** a session's first segment starts at the career summary's `last_hub` (17 when it has
  none), now at Happiness (location 14) when the summary says the character's first time (`first_time`, the
  record's `bFirstTimeWorldCircuit`), as the offline career's start (fereal.cpp: location 14 for a first-time
  character, else the last hub); start -1 keeps the game's drop-off there. The game clears the flag at the first
  location change, Transport or event's end, so the next session starts at the last hub.
- **The lost final:** the event segment ends after a lost final (Races and Freestyle, solo and the duo's: "the event's
  end: the final lost ... no medal, back to the mountain"); the hub needs no change: the end commit and the boundary
  are an event's end, routed to the course's bottom (the world, start -2) and recorded with no medal. Lost heats
  before the final are still retried in place. The peak runs' missed-run retry (K3e, up to `CTM_RUN_TRIES`) stays:
  offline a missed run's results offer Retry, where a lost final's standings go back to the mountain.
- **Functions touched** (tools/online/hub_stub.py): `CtmSession.first` (`CTM_FIRST_RIDE`); the career self-test's
  stand-in server and its chain (the first world at 14).
- **Tests:** the career self-test (a new career's first world at 14, then the chain as before), the boards and
  backcountry suites, the other suites unchanged.

## 88. BC1: pack courses that are backcountry or Big Air courses (round BC1, 2026-12-22; MODES_ONLINE.md 29; 0.9.11)

### 88.1 What the hub offers

- **`PACK_KINDS`** (tools/online/hub_stub.py): `TRK_UNTRACK` and `OG_UNTRACK` "backcountry", `TRK_TRICK` "bigair"; any
  other pack course "pack". `pack_type(engine)` names the type whose events a course runs (`TYPE_EVENTS`): everything
  that read `TYPE_EVENTS["pack"]` asks it (`track_event`, `pack_problem`, the boards, the vote's pool, Collector). The
  game's twin is pc/tracks/packs.cpp `kCourseKinds`; the self-test compares them.
- **The catalogue** (`pack_modes`): a backcountry course offers Race (its manifest's `rival` and a race world), Jam and
  Showoff (its `freestyle`; no Showoff clock needed) and Free Ride; a Big Air course Jam, Showoff (its `bigair`) and
  Free Ride. A race server without round BC1's mark (`PACK_KINDS_MARK`), or a pack set from before it (SSX (2000)'s
  Untracked has only its Free Ride world there), leaves Free Ride alone.
- **The descriptor:** location 22, path 2, the event's codes (Race 0 / 0, `bcjam` 6 / 5, `bigair` 2 / 3), the track line
  with the race or freestyle world. No `dropin`.
- **The rules** follow the event as on SSX 3's courses; the Race's AI riders start off (`is_backcountry`: 14-16 and both
  Untracked). Every 2+ human match is rated and pays XP by its event, as before; replays and kept logs as any course's.
- **Boards:** `race-<game>-<hash>` and `bcjam-<game>-<hash>` for each Untracked, `bigair-tricky-<hash>` for the
  Tutorial. Their `type` is the kind ("backcountry", "bigair"), so the website groups them as SSX 3's; other pack boards
  keep "". Recorded races' tracks carry it too (`track_json`), and the race page reads "Backcountry · Race" (the
  website's one change: `AdminText.Event`).
- **Matchmaking's vote:** both Untracked are in the pools SSX 3's backcountry is in (Race, and the Slopestyle tick), for
  riders who all have the course, as every pack course. Trick Tutorial is in Jam's and Showoff's under the Big Air tick,
  as SSX 3's three (round BC1b; BC1 had left it out).
- **Collector** (RANKED.md 5.5) stays once earned: new boards no longer take it from a rider who has it (round BC1b;
  BC1's five would have). A rider who has not earned it needs a run on every board of the packs they have, the new ones
  too.

### 88.2 Older clients (0.9.8 - 0.9.10)

- A client with these events says so: `packkinds` in `X-SSX3-Features` (63.1's header).
- Without it, `GET /v1/me`'s `tracks` shows the three courses with Free Ride only, as before.
- In a lobby whose host picks one of the new events, the older member's row is marked `needs: "update"` (the word it
  knows: it asks for the launcher's update, which updates the game), and the start is refused: 409, "NAME needs the
  game's update for Untracked (Track Packs)." (`pack_need` "game", `need_wire`). Riders and spectators alike; the vote's
  pool leaves the courses out for a match with one.
- SSX (2000)'s Untracked has a new content hash (tracks/OG.md 37), so an older client reads "needs updating" on its Free
  Ride too, until the launcher has updated the game and converted the pack again.

### 88.3 Tests

`packs_kinds_self_test` (in the packs' self-test; the made-up pack set now has both Untracked and the Tutorial as the
converter writes them): the twin table, the mark and the feature in the game's sources; each mode's event; what runs and
what is refused; the defaults; an older client's catalogue, mark, refusals and its Free Ride start; the descriptors; the
boards; the vote's pools (the Tutorial's match too); an older race server's catalogue. Collector's rule: the packs'
self-test. The races through the hub: MODES_ONLINE.md 29.6.

## 89. K15: whole co-op sessions through a hub (round K15, 2026-12-22; CTM3_TECH.md 11)

Online Conquer the Mountain ridden as two players would: a hub with `--ctm`, its race servers and two real clients that
sign in, make a party and ride from the game's own menus. Behind the CTM switch like the rest of CTM, except 89.3.

### 89.1 What the hub does now

- **A session outlives the hub.** Each change of a session (who rides which character, where) goes into the store (meta
  `career_sessions`); at the hub's next start the sessions of the last day are back, parked at their place with "The
  service restarted": either player's Continue rides on together. Before, both players came back to a career page with
  no session, no party and no word. Parties and lobbies stay in memory (section 5.2); the party of two comes back with
  the next segment (below).
- **Two who ride a co-op segment are a party again** (`ctm_party_again`, at each co-op segment's start): a player gone for
  more than 30 s had left the party, and after a hub restart there was none, so once one of them quit, neither found
  "Ride with ..." or "Join ..." again. Nothing for a player who is in a party or a lobby.
- **Session ids are never used again** (meta `career_next_id`): a client that ran through a hub restart took the new
  session 1's segments for the ones it had ridden, and waited at "Loading" for good.
- **Nothing a server committed is lost with the hub** (`ctm_recover`): each segment under way has a meta key
  (`career_open:RUN`: its accounts, slots, characters and start careers); at the start, the segments the last hub left
  behind (killed, crashed) are read as a running one's (their log, their `out/` folder) and their commits stored through
  the same checks: a career never moves back, no commit counts twice. The key goes with the segment's end.
- **A drop in a co-op event** (the drop's grace in an event is 11 s, a world's stays 5 s: an event's drop costs both
  players the event): `boundary drop arg MASK` names the absent slots; the player who is left rides on alone in the
  world at the course, the other's page offers Rejoin. Before, the session parked for both, and Continue then waited
  a minute at the loading screen for the player who was gone.
- **Why a session is parked** (`note` in the session JSON, for the player): "Connection lost", "The server stopped",
  "Paused for 10 minutes", "Your partner left", "The service stopped", "The service restarted".
- **The segment JSON's `event`** (4-11, a backcountry's event), `GET /v1/me/career`'s `rider` (the character it last
  rode), a co-op Continue's reply as that player sees it, and Continue waits for either player's lodge or Customize
  order.
- **An invite taken back:** a player who stops waiting for the partner (Back on the career page) withdraws the request;
  the partner gets `career.invite {from: ""}`.
- **A paused session is no obstacle:** Quick Match, a lobby or an invite taken while the player's session is parked takes
  the player out of it (the career is stored; a partner keeps the session, solo). It answered 409 `in_session` until
  End session. A running one still does. Continue answers 409 `busy` while either player is in a lobby or an event.
- **Connect tokens of a segment live 12 hours** (one hour before: a free ride goes on for longer, and a player whose link
  was lost comes back with the same token).
- **The hub's end of a segment that still loads** is an `exit` (nothing to commit): a hub's stop waited 60 s for it.
- The lodge's "Order complete" goes with the next segment (it stood on every later page of the session).
- The leavers' rule (MODES_ONLINE.md 30) never acts here: a career descriptor has no `leavers` (the session script checks
  every segment's log for it).
- Tests: `--keep-runs` (the race folders of the last run stay, as with `--alpha`), the control line `ctm-env KIND:K=V`
  (the next segments' server variables; `ctm-env clear`; never with `--alpha`).

### 89.2 The client's career pages

Found broken with the real client (the rounds before drove the hub's calls from a script), fixed:

- **No segment could be ridden from the career page:** the hand-off took the career's file as missing when it
  was there (`SaveFsStat` gives 1 for a file that exists), fetched it four times and gave up: "Can't reach your session".
- **A party's member could not open Conquer the Mountain** (the tile followed Create lobby's "the leader picks"), so an
  invited partner had no way to join. The tile is open to both now and says "NAME is waiting" while an invite waits,
  "NAME rides on" when the player is away from a co-op session.
- **Back, Enter the lodge and the lodge's Return left the page standing** with no input: a front-end state goes only once
  its screen's "TransitionOut" has played, and these pages did not play it.
- The tile's line arrays were read one entry past their end ("Paused" with whatever followed; a crash with a third line).
- The page starts on the rider the career last rode (it showed the Riders list's first rider, $0 and no collectibles,
  after a session with another), shows a new career's level 1 attributes and locked peaks, names each event ("Rival
  Race", "Slopestyle"; every event read "Race") and the stations, says why a session is parked, and "Can't reach SSX 3
  Online" while the service does not answer (it stood at the loading text).
- The lodge has no Quit (it left without the order, so what was bought in that visit was gone).
- **The hub's results screen after a co-op event** (K13's "THE DUO": the duo's medal, each career's place, medal and cash)
  never came: a career segment ends with the server's goodbye, and that path kept no standings for it. It comes now
  (PcRaceSessionOver, PcCtmCoopHudEnd), stays 6 s (2.5 s elsewhere: those numbers are only there), names the career's
  place, says "Back to the mountain", and lists the two players with their own points after co-op Freestyle.
- **After an event the career page comes back** (the hub's Play tab came up in between: the next segment was announced
  while the results still showed, and the return passed for an online race's).
- **The partner's FINISH number in co-op Freestyle** was a simulated rider's score (the handler's column 1); it is the
  duo's now, as on the host's screen (hook `career_coop_total`, src/fe/all_in_one_fe.cpp, drawing only).
- **The partner's finish overlays** ("1st place 03:03 New Record!") showed the host's place and time; they show its own
  now, the duo's medal beside them (hook `career_coop_rider`, src/fe/fepopupmisc.cpp, drawing only).
- **The results list after a co-op event** listed two of a rival event's four riders and read "Sorry, you didn't win."
  under the duo's gold (the game goes by rider 0's place). It lists the four, its line follows the career's medal, and no
  row wears a medal icon (the medal is the duo's; a duel and Freestyle keep the game's own). In co-op Freestyle it named
  the second player on a simulated rider's row, gold icon and all; the duo's row reads "Duo" now and is the marked one on
  both screens, the rest are the simulated riders: pc/ctm/coophud.cpp `PcCtmCoopResultsScreen`, `PcCtmCoopResultsDuo`.
- The results screen named the career events' cheat characters (Marty, Luther) by the character they are built on ("Zoe",
  with the portrait); it gives the game's names now, without a portrait.
- In the world: the partner's tag and marker are not drawn over the pause menu and the map; the Transport vote names the
  event ("Transport to Happiness (Rival Race)").
- **The Records tab** tags an online career's runs "Career" and a co-op career's "Co-op" as the website does (77), on
  a board's rows and in your bests; "1v1" as before.

### 89.3 Not only Conquer the Mountain

- **An empty lobby could open by itself:** the event stream's own `GET /v1/me` (request 0) passed for a "lobby made" reply
  when it came while a status call was on its way (as the game starts, or as the stream reconnects). Builds up to
  0.9.11 have it.

### 89.4 The session script

`tools/online/ctm_session.py --server SRV --exe EXE --out DIR --scenario NAME[,NAME...] [--frames] [--windows]` (`--list`
names the scenarios): one hub, its servers, two clients, a PASS or FAIL line a step, exit 0 when all passed. With
`--windows` the clients sign in by a test name (`SSX3_ONLINE_NAME`: nothing goes into Windows Credential Manager; such an
account does not outlive the hub, so the hub restarts are Linux's). The riding
is the development autopilot's, the menus are the pad's. A step that a test switch forces says so in its line (a
Freestyle heat's points, a Big Challenge's offer and pass, the second player's way into the lodge's door, the ride into a
gate's box). After each part it compares the store with every server's commit files: each chain whole, every file in it
once, the head the newest. `usage.csv` has the memory, handles and disk of each process a minute.

It drives the clients through **`SSX3_TEST_CTL=FILE`** (fork pc/testctl.cpp, a development build's; a release build ignores
it and says so): commands written into FILE while the game runs (`hub STEPS`, `press KEYS`, `pad K=V`, `auto 0|1`,
`transport L [E]`, `session P`, `env NAME=VALUE`, `shot NAME`, `where`, `states`). Nothing of it is simulation state: a press
reaches the game as the pad's own.

## 90. K17: Conquer the Mountain on the box (round K17, 2026-12-22; OPS.md (private notes) 20)

What 0.10.0's deployment needed of the hub; the box's part (start-hub, the unit, install.sh, ssx3-ops, the check of a
release) is OPS.md (private notes) 20. No change for a player who is not kicked, banned or deleted.

- **`admin ctm`** (hub_admin.py; `ssx3-ops ctm`): each career session (its players, riding / waiting / paused, the place, the
  segment, its minutes and commits, the server's port and pid, who is away) and the store's size (careers, commits, stored
  versions, their MB). `admin status` has a line of it with `--ctm`: `Conquer the Mountain: 1 of 6 riding, 0 waiting, 0
  paused`.
- **`admin ctm end WHO|all`**: a session ended as its player's End session does, after the segment's last commit.
- **A player kicked, banned, revoked or deleted leaves the mountain** (`ctm_admin_out`, from `revoke_account`): its segment ends
  with its last commit. Before, its server rode on until the game went. A co-op partner keeps the session, paused.
- **A deleted account's career goes** (`ctm_forget`, from `account_delete`): its row, commits, progress and the stored versions
  no other career has, once no server still writes it; the new career template stays; its event runs stay on the boards
  under the deleted riders' name, as its others. It works with the mode off too (the tables are there). Before, all of it stayed.
- **Functions touched** (tools/online/hub_stub.py): `adm_help`, `adm_status`, `revoke_account`, `account_delete` (a line each);
  new, before `route`: `ctm_place`, `ctm_admin_line`, `adm_ctm`, `ctm_admin_out`, `ctm_forget`; the stand-in server's stage 60.
- **Tests:** the career self-test's K17 part (`ctm` and `status` name a riding pair; a ban in the middle of a co-op segment: both
  end commits stored, the partner's session paused; `ctm end all`; a deleted account's career gone, a shared version and
  the template kept); hub_vps_test.py starts the hub with start-hub's career flags; tools/online/vps/release_ctm.py rides a
  whole session through a release (OPS.md (private notes) 20.2, step 10).

## 91. K16: the rest of the mountain, for two (round K16, 2026-12-22; CTM3_TECH.md 11)

What K15 could not ride (Peaks 2 and 3, the duel, lost and finished careers), and its list of things that looked wrong.
Behind the CTM switch, except 91.3.

### 91.1 The careers

- **What an event gave is shown again.** The game lists it after an event ("You've been awarded": the cash, a jacket, a
  trophy, the Peak 2 pass, a cheat character). Online the list came only when no record was set: the records screen is
  left out online (MODES_ONLINE.md 15) and the list went with it, so a first medal's gear and passes came without a word.
  It comes first now, as offline, then the results; in co-op each screen lists its own career's (the partner's list held
  both careers' awards and the host's gear): hooks `career_rewards` (src/fe/ovtemplatedialog.cpp) and
  `career_rewards_list` (host/drafts), pc/ctm/coophud.cpp, the partner's log in pc/ctm/coop.cpp.
- **The partner's explore trophy, peaks and mountain are its own.** The game counts a peak's Big Challenges, and the
  highlights the mountain asks for, in rider 0's record whoever is asked about. So the partner's explore trophy (which
  opens a peak) followed the host's challenges, and a partner who finished the mountain never got it. Hooks
  `career_missions_done` and `career_highlights` (src/be/beintreward.cpp), pc/ctm/event.cpp.
- **Two new careers' first ride** began 280 m apart: Happiness opens with 15 s of helicopter that hold one rider, the
  host; the partner slid off meanwhile. It is put beside the host as the scripts let the host go (pc/ctm/world.cpp
  `PcCtmPartnerPlace`).
- **Two players on the same rider** (each their own career's): a rival event with both on Mac was refused by its server and
  the session parked. It runs now, against the pair's other half and a stand-in; everything else did already.
- **A finished career:** with the last medal both see the list "Mountain conquered!" (the cheat characters Far East Myth and
  Gutless, each peak's), and ride on; the career page says 100 %. Nothing else: the offline game does the same.

### 91.2 The screens

- **A dead server is known at once.** While a client's link to its server is lost it reads the hub's news (it did not
  during a race): when the service says that the segment or the event is over, the client leaves for its page, about 2 s
  after a career's server died, 1 s after an event's (10 s before). A drop of the player's own waits as before.
  pc/net/netgame.cpp `Hold`, nethub.h `PcHubRaceGone`.
- The development line in the corner ("CONNECTION LOST - WAITING FOR THE SERVER") is gone from every hub session; the
  performance overlay still has it.
- **Both paused:** the menu says "Both paused" beside its rows. The notices no longer lie over the pause menu; a partner's
  ask (a Transport, a gate) shows there without its buttons, which work after the Return.
- **A peak run's results** are the career's: the list had no places (whoever rode first stood on top, no row marked) and the
  medals by place; each row wears its career's medal now, under the run's name ("Peak 1 Race"), with the line for it.
  After a missed run the hub's page showed a place of 151587082 (the 9s the game clears its places to), and the records stored
  that: the page has the order by time or points now, the records no place (no win, podium or XP bonus for a missed run).
  The page says "The run again" after a missed run, since that is what comes ("Back to the mountain" before).
- **The game's cleared times** (a table filled with 9s, 0x09090909 ticks: 701:47:31 as a banner, 42107:31 in a list) no
  longer reach a screen: the results of a peak run ridden alone list the rider alone (a second row stood there without a
  name), and the finish banner keeps its time on the last frame before the next heat (third patch: coophud.cpp
  `PcCtmCoopResultsRows`, event.cpp `PcHook_career_coop_total`; the spectated rider's was round CF's).
- **A Freestyle event ridden alone** ranks six, of whom three are there (the others are simulated): the hub's page lists
  all six with their points, as the game's list does ("2 of 6"; it said `2 of 3`). In co-op the duo's place is of six
  too (a lost final said `6 of 2`). At 4:3 a long course name no longer leaves the panel, here and on the loading screen
  (`PcHubUiFitWord`).
- **No podium without a medal** in a career, as offline: a missed run and a lost final celebrated.
- **The duel's finish banner** wore the partner's medal on both screens (the winner's a silver).
- **Two riders start side by side:** on a course's gate the second one stands 3 m from the first (1.5 m: the gate's own
  spots; they fell over each other at once).
- The results: the cheat characters have the faces of the game's own cheat character menu; in the game's list of a Race, a
  rival event and a duel both players' rows wear their career's medal; long points no longer run into the name at 4:3.
- A career's loading screens name the event alone ("Race", "Rival Race"): the longer form fitted some of them only.
- The Play tab's party of two stands in the free space between the panels (16:9; at 4:3 there is room for one).
- **A party of three or more:** the career page shows "Ride together", greyed, "For a party of two." (nothing before).

### 91.3 Not only Conquer the Mountain

- The corner's development line and the dead server above concern every online event.

### 91.4 The session script

tools/online/ctm_session.py (89.4) gained the scenarios for all this (`--list`) and:

- **`--career-a` / `--career-b`** (a test switch): a start career from a career file or a preset: `peaks` (all open, no
  medal, attributes 40), `last` (all done but one event). They go in through the hub's control line `ctm-career RIDER FILE`
  (never with `--alpha`).
- The same scenarios ride solo after `solo_start`; `solofree` is the events of points alone.
- **Memory** (`usage`): a ride's rollback points hold every page it wrote (67 MB at the start, 149 after the All Peak run's
  half hour), and a game keeps the size of its longest ride: 53 MB between the segments at first, 120 after that run,
  flat after (a second run and eight worlds added nothing). The check wants the last third flat; over 3 h it sees a leak
  of 40 MB an hour, not one of 20.
- **Hub restarts with Windows clients:** with `--keep-runs` (tests) the hub keeps the test names' accounts too, so a
  Windows client that signs in by a name plays on after the restart and nothing goes into Credential Manager.

## 92. K18: one online career per account (round K18, 2026-12-22; CTM3_DESIGN.md 2.2 B, CTM3_TECH.md 6.1)

The user's answer 2 (one wallet and one progress for the account, only the attributes and gear per rider) as built:
K1-K17 had kept a career per character, as offline. What is whose, and how the ten records of a career stay one:
CTM3_TECH.md 6.1. The hub's side:

- **The store refuses a career that is not one:** a segment's commit, a shop result and a new career whose ten records
  differ in the account's part (its reason in the log). Nothing is repaired on the way in: the server and
  the shop job write it right, and the hash in their file stays the store's.
- **The conversion** (`CareerStore.one_career`, meta `career_schema` 1 -> 2, at the store's open): each career from
  before joined once (the money added up, else the best of its riders), a commit of kind `migrate` on the old hash, one
  log line per account (`career: account N: ...`, the old and new hash, the money). It runs before
  `ctm_recover`: a commit that a K4-K17 server wrote and no hub stored is refused afterwards (tests only).
- **The summary** (`careers.summary`, `GET /v1/me/career`, the data export): `{format, ext, account: {money, earned,
  cheats, medals, scores, collectibles, collectibles_total, big_challenges, peak2, peak3, last_hub, visited,
  highlights, first_time, completion}, characters: {moby .. viggo: {attributes, owned, worn, ubers, cheat, items_won}}}`.
- **Gear won per rider** (round K18b, CTM3_TECH.md 6.1): `items_won` lists the medals (score types) that gave that rider
  its item: its own first gold or platinum there, whether the account had the medal or not. The masks are the ext's
  (`items_won M M M M M M M M M M`, hex); the hub never writes them but in the conversion (each rider's golds from
  before). A career without the key: nobody has won one yet.
- **The progress boards** rank the accounts' careers: a row is `{rank, name, deleted, value, at, you}`; `character` and
  `character_name` are gone (both APIs, the contract, the website's table), and `character` from the export's `progress`.
- **Another rider at the lodge:** `POST /v1/career/session/rider {character}`: at a lodge's door (the parked session's,
  or a co-op member's own while the partner rides on) the caller rides on as another character from the next segment.
  409 `not_at_lodge` elsewhere, 409 `order_running` while an order is checked. The career does not change. The career
  page's lodge view has the rider row ("<  Zoe  >", as the start view's); the card shows that rider's attributes, and
  Enter the lodge shops for it from the one wallet. Elsewhere: End session, another rider, Ride (it starts at the
  account's last station).
- **A gate beside its own event's end** (found on the way, K18b): the world after an event starts at the course's last
  Session point (`start -2`), which at Crow's Nest stands in the course's own event gate: alone, the next Big Air began
  48 ticks later, again and again (in co-op the gate asks first). A solo world after an event now lets a gate pass in its
  first 10 s (pc/ctm/world.cpp PcCtmGateAsk). A Transport to Crow's Nest still leads into its event, as a ride there does.
- **Tests:** the hub's self-test (the two tables compared, the refusals, the conversion with a second open, another
  rider at the lodge); `ctm_session.py --scenario solo_start,onecareer --career-a eve` and `start,onecareer --career-a
  eve --career-b eve` (the start career `eve`: Peak 1's Freestyle trophy but for R&B's medal, Peak 2 locked); `start,riders`
  (each player changes at the lodge while the other rides on); `solo_start,wononly --career-a peaks` and `start,woncoop
  --career-a peaks --career-b peaks` (K18b: a medal's item for each rider who wins it); `offline` (the player's own save, the same bytes before,
  between and after a session).

## 93. K19: the medals each rider has won (round K19, 2026-12-22; CTM3_TECH.md 7.4)

A running count per account and rider: how many platinum, gold, silver and bronze medals that rider has won in the
online career, repeats included, in four kinds: Race, Freestyle, rivals, peak runs. The career's own medals stay what
they are: one per event, the account's best.

- **Where it comes from:** the records alone (`ctm_medals_of`): each career event's rider (`race_riders.character`)
  and its medal (`race_riders.career`, round K8). One medal per event and player, the final's; in co-op each player's
  own, for the rider it rode (a duel: a gold and a silver). A lost final, a missed run, a quit or drop before the end
  and a crash have none. Nothing is stored beside the records, so there is nothing to rebuild.
- **What doesn't count:** a voided event, or that rider's own void (`ranked void`, `--account`), and an event of which a
  moderator removed a run of that player. Undoing either brings the medal back.
- **It goes with the career:** only events since the career was made count. After `ctm wipe EPOCH` a new career starts
  from none, although the old races stay in the records; a deleted account has no career, so no count.
- **The reads:** `medals_won`, a row per rider with a medal, most medals first: `{character, character_name, race,
  freestyle, rivals, peak_runs}`, each `{platinum, gold, silver, bronze}`. It is on `GET /v1/me/career`'s `career`, on
  the profile (both APIs, a --ctm hub's only; null while the stats are hidden, as the totals) and in the data export's
  `career`. No new call. `ctm_medals_won(account, character, least="gold")` is the achievement One Trick's number.
- **Speed:** the query runs at each read. On a made-up file of 1.2 million rider rows: 3 ms for an account with 735
  medals, 50 ms for one with 16,000 (20,000 career events, about three years at two hours a day). No table needed.
- **The game:** the career page's rider card has the table under the peaks' medals, for the rider picked, on the start
  view and at a lodge's door (pc/hub/hubctm.cpp `MedalsWon`; the loading screen's card is as before). A hub without the
  field: the card as before. The client logs each change (`career: medals won by ...`).
- **The website:** the profile's panel Career medals, a small table per rider (`ProfileMedals.razor`), hidden with the
  stats. The contract has `MedalsWon`; the --ctm fixture has five such events.
- **Known gap:** an event that ends while no hub runs (killed, its server riding on) is not in the records (as its run
  and XP): the career has that medal, the count doesn't.
- **Tests:** the hub's self-test (`ctm_medals_self_test`); `ctm_session.py --scenario solo_start,medals --career-a
  peaks` and `start,medals --career-a peaks --career-b peaks`: the page's table against the servers' own files.

## 94. The hub's files (round hubsplit, 2026-12-23)

`tools/online/hub_stub.py` was one file of 27,248 lines. It is now the entry point only (the same options, exit codes
and log lines); the code is the package `tools/online/ssx3hub/` beside it, one file a topic, and its tests are in
`ssx3hub/tests/`. **Whoever copies hub_stub.py copies the folder too** (release.sh, play.sh, hub_check.sh do; web.yml
runs on its changes). Older sections and notes that say "hub_stub.py" mean the hub; a name they cite is found with
`grep -rn "def NAME\|^NAME" tools/online/ssx3hub`.

| topic | file |
|---|---|
| sign-in: the device flow and tokens; Discord and the invites | signin.py; discord_signin.py |
| accounts, rider names, bans, deletion, the state file | accounts.py |
| riders gone silent, a restarted game | presence.py |
| looks, uber tricks, cheat characters | gear.py |
| profiles; XP, levels, titles and frames | profiles.py; levels.py |
| achievements: the list; the rules; stored, paid and served (section 96) | achievements.json, achievement_list.py; achievements.py; achievement_store.py |
| friends, blocks, presence, Recent riders; parties and invites | social.py; parties.py |
| the course table, events, formats, rules; the Track Packs | courses.py; trackpacks.py |
| private lobbies and their spectators | lobbies.py |
| Quick Match; the track vote and the match lobby | matchmaking.py; trackvote.py |
| the ranked queue, ladder, moderation; the rating and seasons | ranked_queue.py; ranked_rating.py |
| a race: descriptor, server process, standings, results | races.py |
| what the race server's exe can do; the connect tokens | server_exe.py; tokens.py |
| results.db and the leaderboards; the replays | records.py; replays.py |
| online Conquer the Mountain: calls and shop; sessions; the stored careers; boards, medals, wipe | career.py; career_sessions.py; career_store.py; career_boards.py |
| the `/v1` calls; the HTTP server under them, limits, event streams | api.py; http_server.py |
| the website's internal API; the operator's commands and socket | internal_api.py; admin.py |
| options, start, stop, offline jobs; what every file uses (options, state, lock, log) | main.py; core.py |
| `--fixture`'s made-up data | fixture.py |

**Two rules for a change** (ssx3hub/__init__.py says why):
- A name of another file is written with its file: `races.start_race(...)`, `core.S`, `records.RECORDS`. Never
  `from .core import S`: ARGS, S, RECORDS, CTM, CONNS and a few more are set again at run time, and the tests replace
  functions; a copied name keeps the old one.
- The files need each other in circles, so what a file reads **while it loads** (a base class, a table built from
  COURSES) may only come from core, courses, trackpacks, server_exe or tokens (and http_server's Handler, for
  internal_api). `python3 -c "import ssx3hub.NAME"` in tools/online must work for each file alone.

A new suite is a file in `ssx3hub/tests/` and a line in `suites.py`'s SUITES (what suites share: `helpers.py`).
`core.LOCK` and the records' own lock are as they were: LOCK is never taken inside the records' lock.

## 95. Dropped connections in co-op Conquer the Mountain (round CTMDROP1, 2026-12-29)

How the game rides on: CTM3_TECH.md 5.6. What the hub adds:

- **`coop.runs`** in the session JSON, for a player who is away: the segment that runs now (0: none). A client that has
  lost its server compares it with the segment it rode: another number means the partner rode on, so it leaves for the
  career page at once instead of waiting out its 30 s.
- **`[ctm] gone at the end: slots MASK`** (an event server's line): the players silent for 3 s and more as the event
  ended. The hub marks a single one away ("dropped"): the next world starts with the partner alone, the page offers
  Rejoin.
- **An event cut short** (the partner's Quit, the service's end) has no results: the client goes straight on, and the
  career page and the next loading screen say why ("The event was stopped: NAME quit.").
- **A client that lost its server** (30 s of silence) in an event that still runs is handed the same segment again by
  itself, catches up from the log and has its rider back. In a world the player is away by then: Rejoin, the regroup.
- **After a Quit** the page offers "Rejoin NAME" first while the party of two lasts, then "Ride alone".
- **A refused lodge order** is in the hub's log (`ctm: NAME's order refused (WORD): ...`) and in a box on the career
  page.

## 96. Achievements (round ACHUB, 2027-01-01)

The design and the formats shared with the game: ACHIEVEMENTS.md (private notes) (section 14: what was added, what can't be earned yet).

**How it works.** An event adds facts to each of its riders ("one more podium", "this board", "3 s in the air"); a rider's
facts summed up are its counters (`ach_state`), and each rule in achievements.py reads those, or the career. After an
event only its own facts are worked out, and only the rules reading a counter that changed are asked. The same facts
from every recorded event in turn give the same counters: that is the history at the first start, a void, its undo, a
removed run and `--xp-rebuild`, one way for all.

- **The server's lines** are read at the event's end, in the career's free roam at the segment's end.
- **An event counts** with the hands on for a third of it: `hands_ms` when the server writes it. Without it, the riding
  time (RANKED.md 12.2): a rider nobody touches is idle there since round R2 and counts for nothing; a stick held down
  all the way still counts until the new line is live.
- **A Free Ride counts until the rider leaves** (round ACCHECK): Quit is how it ends, so the time up to it counts, and what the
  bot rides after it doesn't. One that everybody left is ended after a minute (`GONE_S`, races.py).
- **The level** in lobby rows and the queue is set with the profile's (`levels.level_write`), by a save or a void too.
- **The career's** are read when it is saved, and kept: a new season's wipe takes none. `sudo ssx3-ops admin achievements
  set-back WHO UNIX` is for after a career was put back to an older save: what came since and is no longer in it goes.
  `achievements WHO` shows a rider's.
- **XP** is one line `achievement` in race.results, for all steps of that event together, and a line each in the profile
  (`achievement: {id, step}`, no run_key).
- **News** (`achievements.new`) waits while an event runs and comes after race.results (but for what was earned in the
  ride: section 98); again on each new event stream until
  the game has called `seen`. The history is one message with `history: true`. An undone void is no news.
- **What the lodges sell** (Walk-in Closet) comes from the box's own disc: at the first start the release's server lists
  each rider's shop, ten jobs of about 5 s in the background; kept in results.db (`career_sold`), never in git. Until then that
  achievement stands at 0.
- **Old titles** stay with who has them while their own old rule still holds (Collector always): `ach_legacy`.
- **The website:** the profile has `achievements` and `look`, the export has the steps and counters; web/contracts lists them.

**The way back.** A hub of 0.10.6 starts on the new file, reads every profile and records events. What it writes drops
the new rewards of the riders it touches; the next start of this hub puts them back and counts the events ridden in
between (without their `[feat]` lines: 0.10.6 doesn't read those).

**Cost,** measured on a busy PC (the box: about twice as long, a guess), 100 accounts:

| History | First start, once | Later starts | After an event of four, achievements | All of its XP work, before / now |
|---|---|---|---|---|
| 1,000 events in all | 2.2 s | 0.1 s | 4 ms | 347 / 43 ms |
| 1,000 events each (25,000; 98 MB) | 70 s | 1.4 s | 53 ms | over 9 s / 2.7 s |

The hub answers after its start's work is done. The XP work is faster because Record Holder's check no longer sorts whole boards.

**Changing a rule or a number** of the list: raise `RULES_VERSION`; the next start works every rider out again.

**Tests:** `test_achievements.py`: every step just missed and just earned (those without a number too, with one set), what counts
for nothing, then the whole way through the hub.

**Every reward for one account, to try them out (round TRAILTONE, 2027-01-02):** `ssx3-ops admin cosmetics WHO on|off`; `cosmetics` says
who has it. The account ids are in `meta` (`cosmetics_lent`). It is laid over what the account owns where a look is chosen and shown
(`achievement_store.look_json`, `profiles.owned_unlocks`); `unlocks`, the achievements, the XP and the level know nothing of it. Off: a chosen
reward that isn't owned is not shown any more, the choice itself stays. A hub before 0.10.8 ignores the entry.

## 97. Achievements in the game (round ACGAME, 2027-01-01)

The pages and why: ACHIEVEMENTS.md (private notes) 9. Here where things are and what to know before changing them.

- **The tables** (`pc/hub/achievements.inc`) are generated: `python3 tools/online/gen_achievements.py` after any change of
  achievements.json or levels.py; `--check`, and the hub's self-test, fail when they differ. The game never gets names or texts
  from the hub. An id it doesn't know: an achievement is left out, a reward shows its id's words ("Gold Racer").
- **The pages:** `pc/hub/hubachpage.cpp`, two sections of the profile (`hubprofile.cpp`). Coming back from a list with the pad goes to
  the entry that is open, not the one beside the row.
- **What riders wear** (`pc/hub/hubach.cpp`): every `look` the hub sends is kept by rider name (160 names, the oldest goes),
  because results, loading cards and the names over the riders know names only. Used by the rosters, Last match, Friends, the
  party card, the loading cards, the results behind the hub, the scene's tags, and over the riders (`pc/net/spectate.cpp`:
  the mark there is drawn with the game's renderer, as pc/ui's pictures don't move with a rider between two ticks).
- **The message** (`pc/hub/achnews.cpp`): drawn last by the hub's pages, the lobby, the career's page and the loading
  screens. In a ride it is another, much smaller one (section 98). `seen` goes out after 1.5 s on the screen; a shorter showing
  counts as none. Rewards an achievement gives have no "unlocked" toast of their own.
- **Older hub:** no `achievements` in the profile: the page says so, Rewards still list what is owned.
- **Tests:** `SSX3_HUB_TEST` step `wear:KIND:ID` (no ID: off); `hide:1|0` as before.

## 98. Achievements in the ride (round ACLIVE, 2027-01-02)

Which achievements, and why those: ACHIEVEMENTS.md (private notes) 17.

**The way of a step.**
1. The race server writes the rider's `[feat]` line within a second of anything a step may hang on (SESSION.md 45).
2. The ride's thread in the hub reads its server's log every 0.25 s as before; `achievement_live.Live` takes the new lines and
   holds them against the rider's counters and steps, kept in memory from the ride's first line. The file is not touched
   and no lock held until a step is reached. Only the riders of a new line are looked at.
3. **Stored first** (`achievement_store.live_bank`, one transaction): a row in `ach_live` with everything the ride has given by then,
   the counters, the steps, their XP and rewards.
4. **Then told**: `achievements.new` with `"ride": true`, now instead of after the results. Only to a game that names
   `achlive` in X-SSX3-Features; an older one gets the step after the event, as always.

**Counted once.** `ach_live` holds the facts of the ride so far, `live_facts`; the event's end adds only what its own facts have beyond
them (`beyond`), and a second step in the same ride likewise. A working-out again (void, undo, rebuild, `RULES_VERSION`) goes the same
way: the rows at their own time, then the rest at the event's end. A void or a removed run takes the event's rows too.
A ride whose end is never recorded (the game closed, the server dead, the hub stopped) keeps its rows, nothing else.

**The signature** of an account (`ach_state.sig`) gets `|L`, its rows, only once it has one: the accounts of before are not worked out
again, and RULES_VERSION stays 1, as what an event gives at its end is the same.

**A career's world** has no events; its achievements read the saved career, which is stored every five minutes. The server
writes the career as it is now beside the commits (`[feat] career slot S file PATH`, out/now-sS.ssx3car) when a collectible, a challenge, a
place, a feat or a trophy has changed (looked at twice a second). The hub checks it as a commit and reads the rules from it; it
never stores it. Those steps stay even if the server dies before the next commit and the career goes back: the career's steps
always stay. More commits instead would have changed the ride: their count is simulation state.

**The results** leave out the steps told in the ride (their XP is paid), but a level or a reward they brought is in
`level_up` and `unlocked` as before (`live_xp`).

**The game:** ride news goes past the ring of hub events, which nothing empties during a ride (`PcHubBackend::achRide`), and
`pc/net/spectate.cpp` asks for it only on a frame that draws the rider's own HUD. `seen` after 1.5 s on the screen, as in the
menus; what was not seen joins the menus' message.

**The way back.** A hub of 0.10.7 starts on the new file and leaves `ach_live` alone. It knows an event only by its end: a
step of a ride that was quit can go there when it works an account out again, and comes back, unsaid, with the next start of
this hub. The career's stay.

**Tests:** `test_achievement_live.py`: each kind one short, then reached; quit, hub stopped, rebuilt, worked out again; counted once;
told once; voids. `tools/online/ach_ride_check.py`: the same through real servers and two games (a Race, a Slopestyle, a Free Ride, the
co-op career), with pictures on Windows.
