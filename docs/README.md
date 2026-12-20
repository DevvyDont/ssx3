# Design notes: the PC port, online play and track import

These are the design and reference notes behind this fork's PC port (`host/`, `pc/`, `tools/pc/`), its online
play (`pc/net/`, `pc/hub/`, `tools/online/`) and its track import (`pc/tracks/`, `tools/tracks/`). The code cites
them as `docs/<area>/<NOTE>.md`.

They are published copies of the maintainers' working notes, with private material taken out (test machines,
play-test material, server details). A reference marked "(private notes)" points at a note that is not
published. The notes are working records written round by round: the status says whether a note is today's
reference or the record of a past round. Section numbers, round names (N3A, S7, T5B, ...) and dates are the
notes' own. When a note and the code disagree, trust the code.

`docs/notes/` is a different set: function-by-function notes on `SLUS_207.72` ([docs/notes/README.md](notes/README.md)).

## port/: the PC port

- [PORT_LAYER.md](port/PORT_LAYER.md), current: the port layer's decisions, milestones P1-P8, the pc/ layer's rules.
- [PLATFORM.md](port/PLATFORM.md), current; PORT_LAYER.md's decisions win: the platform layer's module design
  (2026-11-30 draft).
- [INVENTORY.md](port/INVENTORY.md), history (2026-11-30): the port inventory: SDK calls, inline asm, PORT markers, no-C
  code.
- [HOST_PARSE.md](port/HOST_PARSE.md), history (2026-11-30): step 0: the fork's C under clang for i386.
- [HOST_LINK.md](port/HOST_LINK.md), superseded by HOST_BUILD.md: the first link measurement (2026-12-01).
- [HOST_LINK_STEP1.md](port/HOST_LINK_STEP1.md), superseded by HOST_BUILD.md: the first linked build (2026-12-01).
- [HOST_BUILD.md](port/HOST_BUILD.md), current: the host build: plan, status, decisions in force.
- [HOSTDATA.md](port/HOSTDATA.md), current: gen_hostdata: the host's data labels; the clean build's recipe.
- [VTABLES_HOST.md](port/VTABLES_HOST.md), history (2026-12-01): the retail vtables on the host: inventory and plan.
- [BOOT.md](port/BOOT.md), history (2026-12-02): the host's boot, crash by crash.
- [RACE.md](port/RACE.md), history (2026-12-03): the host's first races, crash by crash (not online/RACE.md).
- [WIN32.md](port/WIN32.md), current: the Windows build (llvm-mingw, SDL3).
- [ANTIVIRUS.md](port/ANTIVIRUS.md), current: what antivirus heuristics can see in the Windows files, and what changed
  (round AV).
- [RENDERER3D.md](port/RENDERER3D.md), current: the native 3D renderer: design and the S-round results.
- [VISUAL_GAPS.md](port/VISUAL_GAPS.md), current: one list of what the PC still draws differently from the PS2.
- [MODELS.md](port/MODELS.md), current: model packets and their conversion.
- [TERRAIN.md](port/TERRAIN.md), current: Bezier terrain and its conversion.
- [TEXTURES.md](port/TEXTURES.md), current: textures and their conversion.
- [VU1.md](port/VU1.md), current: the VU1 programs.
- [VU0_MICRO.md](port/VU0_MICRO.md), current: the VU0 microprograms.
- [AUDIO.md](port/AUDIO.md), current: the audio port (SNDPLATFORM seam, the software SPU2).
- [MOVIES.md](port/MOVIES.md), current: movies (libmpeg2, the game's AV player).
- [CONTROLS.md](port/CONTROLS.md), current: the controls revamp: bindings, menus, the keyboard Spin layer, the punch
  guard, controllers.
- [INPUT.md](port/INPUT.md), current: pads, keyboard and scripted input.
- [SAVE.md](port/SAVE.md), current: saves: libmc over a folder memory card.
- [CAREER.md](port/CAREER.md), current: Conquer the Mountain on the host.
- [MODES.md](port/MODES.md), current: split screen, the trick events, peaks 2 and 3 on the host.
- [RIDER.md](port/RIDER.md), current: rider pose and physics on the PC.
- [FRAMERATE.md](port/FRAMERATE.md), current: the logic tick and pictures between ticks (uncapped fps).
- [RENDERTHREAD.md](port/RENDERTHREAD.md), current: the render thread.
- [O2.md](port/O2.md), current: the -O2 host build.
- [OPTIONS.md](port/OPTIONS.md), current: the Graphics Options menu.
- [SETTINGS.md](port/SETTINGS.md), current: the PC settings.
- [TELEMETRY.md](port/TELEMETRY.md), current: the performance overlay; the version label.
- [AA.md](port/AA.md), current: FXAA, TAA, DLSS / DLAA inputs.
- [TEXT.md](port/TEXT.md), current: the PC wording.
- [CONSOLE.md](port/CONSOLE.md), current: the developer console.
- [LIMITS.md](port/LIMITS.md), current: PS2-era limits raised or bounded on the host.
- [QUIRKS.md](port/QUIRKS.md), current: retail calls that relied on a leftover register value.
- [STALLS.md](port/STALLS.md), current: hitches on device changes, display modes, window drags and UI loads.

## online/: online play

- [DESIGN.md](online/DESIGN.md), current: the design v3 (dedicated servers, prediction + whole-state rollback);
  milestones section 10.
- [SESSION.md](online/SESSION.md), current: the net session: transport, protocol, client and server.
- [RACE.md](online/RACE.md), current: a race from a descriptor: server boot, seeds, slots (not port/RACE.md).
- [ROLLBACK.md](online/ROLLBACK.md), current: whole-state rollback: snapshots, re-simulation, the sync test.
- [ROLLBACK_HOST.md](online/ROLLBACK_HOST.md), current: host hygiene for rollback.
- [DETERMINISM.md](online/DETERMINISM.md), current: the determinism gate.
- [RESIDENCY.md](online/RESIDENCY.md), current: world residency for online races.
- [COVERAGE.md](online/COVERAGE.md), current: rollback coverage: the finish, every event, two humans, the boot path.
- [INPUT_STATS.md](online/INPUT_STATS.md), history (2026-12-05): input statistics: how often rollback mispredicts.
- [TOKENS.md](online/TOKENS.md), current: connect tokens, sealed packets, build and data hashes.
- [HUB.md](online/HUB.md), current: the online hub: flows, screens, backend calls.
- [UX1.md](online/UX1.md), current: the online menus' redesign and the pc/ui layer.
- [MODES_ONLINE.md](online/MODES_ONLINE.md), current: Free Ride, Slopestyle, Big Air and Super Pipe online; Jam and
  Showoff.
- [CTM.md](online/CTM.md), superseded (by CTM3; its measurements current): 2-player online Conquer the Mountain: design
  v2, the mechanics measured.
- [CTM3_TECH.md](online/CTM3_TECH.md), current (technical design; K0-K1 built): online Conquer the Mountain, solo and
  co-op: the technical design, the career file, the round plan K0-K13.
- [CTM3_DESIGN.md](online/CTM3_DESIGN.md), current (game design): online Conquer the Mountain: the rules of solo and
  co-op play, events, rewards and boards.
- [HEATS_UI.md](online/HEATS_UI.md), current: the career's heat standings between an online match's heats.
- [WEB.md](online/WEB.md), current (design v1; WB0 landed): the website: architecture, the hub's internal API, pages,
  the design system, security.
- [LEADERBOARDS.md](online/LEADERBOARDS.md), current: the global leaderboards: design, decisions, the hub's API v1 (the
  website's contract).
- [RANKED.md](online/RANKED.md), current (design v2; R1-R3 built): 0.9.0: ranked ladders, rider levels and profiles:
  design, simulation, as built.
- [RANKED_REVIEW.md](online/RANKED_REVIEW.md), history (2026-12-15): the independent review of RANKED.md v1.
- [SOCIAL.md](online/SOCIAL.md), current (design v2; S1-S2 built): 0.9.0: friends, blocks, presence and parties: design,
  as built.
- [SOCIAL_REVIEW.md](online/SOCIAL_REVIEW.md), history (2026-12-16): the independent review of SOCIAL.md v1.
- [REPLAYS.md](online/REPLAYS.md), current (design v1; RP1, RP2, RP4 built): replays of online matches: the input log
  re-simulated, codes, the viewer, the hub's storage, the website.
- [TRACKVOTE.md](online/TRACKVOTE.md), current (design v2): matchmaking's track vote (2 tracks and Random) and the match
  lobby after each match.
- [SPECTATORS.md](online/SPECTATORS.md), current (design decided; SV2 built): spectators in private lobbies: outside the
  6 rider places, near-live, self and host toggles, the eye count on the HUD.

## tracks/: track import

- [MUSIC.md](tracks/MUSIC.md), current (MI, MO, MI2 built): SSX Tricky's and SSX (2000)'s interactive songs from the
  player's discs: the map formats, the mapping onto SSX 3's music, the hooks, the 128-song bank, the song packs.
- [PLAN.md](tracks/PLAN.md), current: the import plan v2: decisions, architecture, milestones T0-T9 (section 9).
- [REFERENCE_REVIEW.md](tracks/REFERENCE_REVIEW.md), current: npiriou/ssx3-decomp-more as a reference; what we may use
  and must credit.
- [T0.md](tracks/T0.md), current: the file overlay and the dev selector.
- [LOCATION22.md](tracks/LOCATION22.md), current: location 22: the imported tracks' slot.
- [FORMAT.md](tracks/FORMAT.md), current: SSX 3's world files (.sdb, .ssb).
- [IR.md](tracks/IR.md), current: the Track IR.
- [COMPILER.md](tracks/COMPILER.md), current: the native track compiler.
- [TRICKY.md](tracks/TRICKY.md), current: SSX Tricky's world files and the Tricky importer.
- [OG.md](tracks/OG.md), current: SSX (2000)'s track files and the OG importer.
- [WSCRIPT.md](tracks/WSCRIPT.md), current: SSX 3's world scripts (Luno bytecode).
- [FE.md](tracks/FE.md), current: the Track Packs menu.
- [FREERIDE.md](tracks/FREERIDE.md), current: Free Ride as a standalone event on imported tracks.
- [FREESTYLE.md](tracks/FREESTYLE.md), current: Slopestyle (Tricky's Showoff) on imported tracks (the file keeps its old
  name).
- [PACKAGING.md](tracks/PACKAGING.md), current: Track Packs for players: the converter in the release; the game finds,
  converts and updates the packs.
- [THUMBNAILS.md](tracks/THUMBNAILS.md), current: the courses' thumbnails: the standard (custom tracks too), the
  cameras, the run.
- [SUN.md](tracks/SUN.md), current: the sun and lens flares on imported courses: none at night and indoors, the day
  suns, the JSON's sun.

## subsystems/: the retail game's subsystems

- [online-network.md](subsystems/online-network.md), current: the retail online code: DirtySock, lobby, in-race comm,
  front end.
- [riders-cap.md](subsystems/riders-cap.md), current: where 6 riders (2 humans + 4 AI) is baked in; the change points
  for 6 humans.
- [streaming.md](subsystems/streaming.md), current: the world-streaming system.
- [rust-recomp-reference.md](subsystems/rust-recomp-reference.md), current: andersfischernielsen/ssx3-decomp (Rust
  recomp): what to use, with credit.
