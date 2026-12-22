# SSX 3 (2003)

This is a work-in-progress decompilation of SSX 3 (2003) for the PlayStation 2. This project builds the NTSC-U version of the game (`SLUS_207.72`, sha1 `77114dfd1205eaccf1ccc18c5f9650097fa78bd8`). Other regions and versions may be considered once NTSC-U has been completed and matched.

The main goal of this project is to decompile the game code to matching source code. This project doesn't contain any game assets or original code from the game's executable. It requires your own copy of the game to build and run this project.

## Roadmap

- [x] **1. Matching decompilation.** All game code as C that compiles back into a byte-identical `SLUS_207.72`.
  *Status (2026-12-09): the full executable rebuilds byte-identical; 15,025 of 15,107 functions are matching C (99.5 %,
  92.7 % of the code bytes); the last 82 are still assembly ([progress](#progress)).*
- [x] **2. Readability pass.** Real types and classes instead of `void*` access and pointer arithmetic, meaningful
  function names, an object-oriented structure.
  *Status: a mean of 4.77 of 5 points per function ([readability](#readability)).*
- [x] **3. Native PC port.** A Direct3D 11 renderer, keyboard and controller support, modern graphics settings, the
  whole game playable on Windows.
  *Status: menus, races, the trick events and Conquer the Mountain, with sound, movies, saves and a Graphics Options
  menu ([PC port](#pc-port)).*
- [x] **4. Online rework.** Dedicated servers and online events of up to 6 players.
  *Status (2026-12-18): races, trick events (Jam and Showoff), Free Ride, heats and the Marathon runs (Peak 1,
  Peak 2, All Peaks) for up to 6 players on a dedicated server, on every course, with rollback netcode, an online
  hub, matchmaking with a track vote and a match lobby to go again, private lobbies, spectating, replays, podiums and
  drop-in starts on the backcountry. A private alpha of the PC version, **SSX3+**, is running with testers, updated
  through its own launcher.*
- [ ] **5. Track packs.** Tracks from SSX (2000), SSX Tricky and SSX On Tour, imported from your own discs.
  - [x] SSX Tricky: all 11 courses (Race, Slopestyle, Free Ride; Untracked as a backcountry course and Trick Tutorial
    as Big Air since 0.9.11)
  - [x] SSX (2000): all 9 courses
  - [x] Track packs online: the game converts your own discs; lobbies race all 20 imported courses, with their own
    leaderboards
  - [x] SSX Tricky's and SSX (2000)'s event songs in your playlist, from your own discs (0.9.6)
  - [ ] SSX On Tour
- [x] **6. Online global leaderboards.** All-time boards per track and event, from the server's own results.
  *Status: live since the alpha's 0.6.0; replays since 0.9.3.*
  - [x] Recorded bests, with your rank and new bests in the lobby's results
  - [x] A Records page in the online hub
  - [x] Kept input logs of the top runs, re-simulated by the server to verify them
  - [x] A replay viewer, to watch them: every online event gets a replay code, watched in the game
  - [x] The boards on a website, with our own in-game pictures of every course
- [x] **7. Ranked mode, reimagined.** Competitive play built for 6-rider events.
  *Status: live since the alpha's 0.9.0.*
  - [x] A skill rating made for free-for-all events of up to 6: Race, and Freestyle for the trick events
  - [x] Ranked play in Quick Match: every match of two or more players is rated (a separate ranked queue is built and
    switched off)
  - [x] Seasons and visible ranks
  - [x] A rider level that shows how much someone has played
  - [x] Rider profiles in the game and on the website: ranks, level, course records, time on each course
- [ ] **8. Social.** Friends, parties, invites and chat in the online hub.
  *Status: friends, parties and invites since the alpha's 0.9.0; spectators since 0.9.6.*
  - [x] Friends, with requests and blocks
  - [x] Parties that search and join lobbies together
  - [x] Invites to a party or a lobby
  - [ ] Chat
  - [x] Spectators in private lobbies: up to 4 beyond the 6 riders, near-live, with no rating change or match history
    (0.9.6)
- [ ] **9. Online Conquer the Mountain.** The career mode online, solo or with a friend.
  *Status: in progress, planned for the alpha's 0.10.0. A tick means built and passing our own tests; none of it is
  in a release yet.*
  - [x] An online career kept on the server: money, attributes, gear, medals and progress, apart from your offline
    saves
  - [x] The mountain online: free ride, collectibles, Big Challenges, Transport and the lodge's shop
  - [x] Every career event: Races, Slopestyle, Big Air, Super Pipe, rival challenges and peak runs, with the game's
    own heats, medals and rewards
  - [x] Co-op for two, each on their own career: ride together or apart, with collectibles, Big Challenges and
    medals counting for both
  - [x] Co-op events as a duo: 2v2v2 Races, one combined Freestyle score, 2v2 against the peak's rivals, and peak
    runs together
  - [x] Join and leave as you go: start from a party or drop in on a friend's session with a short load; if one
    leaves, the other rides on
  - [x] Your partner on screen: a marker with the distance, notices of what they do, and loading and results screens
    for two
  - [x] Career and co-op runs marked on the website's leaderboards, with boards there for career progress
  - [x] Gear, uber tricks and cheat characters in online matches earned in the online career
  - [x] Each player's own career messages, and Session points for each rider
  - [x] Career runs marked on the game's own Records page
  - [ ] A load test on the alpha's server
  - [ ] Play-testing by real players, then the 0.10.0 release
- [ ] **10. Readability pass 2.** Stricter rules, still byte-identical.
  *Status: planned for the 0.11.0 updates, after 9.*
  - [ ] The original C++ (mangled) symbol names, so the code links as plain C++ with no glue
  - [ ] Real class declarations with inline accessors in the headers
  - [ ] Plain code instead of matching workarounds
  - [ ] Short comments that explain why, not what
  - [ ] One class per source file
  - [ ] Each file's data compiled from C
- [ ] **11. Modding.** Built-in mod support and tools.
  - [ ] Documented hook points into the game code
  - [ ] A mod manager (online-safe and offline-only mods)
  - [ ] Custom tracks
  - [ ] A wiki on making mods
  - [ ] A launcher: disc setup, updates, mods *(the SSX3+ launcher signs in and keeps the game and itself up to
    date; mods to come)*
- [ ] **12. PC extras.** A 64-bit build; a Vulkan renderer (native Linux and Steam Deck) or Direct3D 12; frame
  generation and low-latency modes.

## PC port

The same source also builds SSX 3 as a native 32-bit Windows program, **SSX3+**, and as a Linux program that runs
headless as the online race server. The PS2 build is unaffected and stays byte-identical: PC code lives in its own
folders and is compiled only into the PC build.

- `host/`: the platform layer in place of the PS2 hardware: a Direct3D 11 renderer, SDL3 input and audio (a
  software sound chip behind the game's own sound driver), movies, saves in a folder memory card, settings.
- `pc/`: PC-only features, each behind a setting or a mode, with the PS2's behaviour ("Classic") always available:
  uncapped frame rates, graphics options, anti-aliasing, widescreen layouts, online play (`pc/net`, `pc/hub`) and
  imported tracks (`pc/tracks`). [pc/README.md](pc/README.md) has the rules.
- `tools/tracks/`: the track importers for SSX Tricky and SSX (2000).
- `tools/pc/`: the PC build and its checks; `tools/online/`: the hub, the online tests and the server setup.
- `docs/`: the design notes the code cites (port, online, tracks); [docs/README.md](docs/README.md) is the index.

Like the PS2 build, the PC build needs your own disc: the game's data comes from your copy, and nothing from the game
is in this repository.

### Building the PC version

The build runs on Linux or WSL2 (Ubuntu 24.04 here) and cross-compiles the Windows program.

1. Set up and build the PS2 version first ([Setup](#setup), [Building](#building)): the PC build reads the split
   that `./configure.py` makes (`asm/`) and your `disc/SLUS_207.72`.
2. Install clang, lld and the 32-bit libraries: `sudo apt install clang lld gcc-multilib g++-multilib`.
3. Fetch the pinned toolchain and libraries (llvm-mingw, SDL3, libmpeg2, Monocypher, FSR 1, the DLSS SDK), each
   checked against its sha256, into `deps/` (gitignored): `tools/pc/fetch_deps.sh`.
4. Build the Windows program, outside the checkout (the output holds data from your disc):

   ```bash
   python3 tools/pc/host_build.py --out ../ssx3-pc --target win32 --opt 2 --clean
   ```

   `../ssx3-pc/ssx3_host.exe` runs with `SDL3.dll` beside it. `--clean` leaves every byte from your disc out of
   the program, which reads them from your disc image when it starts: the first start asks for your SSX 3 (USA)
   `.iso`. `python3 tools/pc/clean_check.py --build ../ssx3-pc` proves the result holds no disc bytes. Without
   `--clean`, set `SSX3_ISO` to the image's path before starting it. `--opt 0` builds without optimisation (for
   debugging), and `--jobs N` sets how many files compile at once (default 16; fewer on a small machine). The PC
   button pictures are optional: `tools/pc/prompt_atlas.py` makes them from a free CC0 icon pack into
   `pc/assets/prompts` (gitignored), and the build copies them beside the program.
5. The online race server, a Linux program, into its own folder (one `--out` folder holds one target's build):

   ```bash
   python3 tools/pc/host_build.py --out ../ssx3-server --target server --opt 2 --clean
   ```

   That builds `../ssx3-server/ssx3_server`, which reads your disc image at `SSX3_ISO`. The hub is
   `tools/online/hub_stub.py` (Python 3; `--self-test` checks it).

`tools/pc/release.sh` makes a release (the launcher's update zips and the server's folder); `tools/online/vps/` sets
up a server machine. [tools/pc/README.md](tools/pc/README.md) lists the tools and their settings.

The tools take their settings from the environment, else from `tools/.local.env` (gitignored; `KEY=value` lines):
`SSX3_ISO` (your disc image), `SSX3_DEPS` (the toolchain folder; default `deps/`), `SSX3_PLAY` and `SSX3_WS`.
Two defaults suit the maintainers' layout, a workspace folder that holds this checkout: when the checkout's parent
folder has `refs/toolchains`, that is the toolchain folder in place of `deps/`, and when it has
`tools/.harness/iso_path`, that file's first line is the disc image when `SSX3_ISO` is unset. In a plain clone
neither exists, and the build needs none of the workspace. Python with libclang (`tools/.venv-clang`) is optional:
only the source checks use it (abi_check.py, pun_check.py, offset_check.py and the like), never the build.

The track import used two projects as references, read only, with no code copied:
[GlitcherOG/SSX-Library](https://github.com/GlitcherOG/SSX-Library) (GPL-3.0) for where to look in the SSX (2000)
and SSX Tricky file formats, and [npiriou/ssx3-decomp-more](https://github.com/npiriou/ssx3-decomp-more) (MIT).

## Setup

You will need:

- a Linux system that can run 32-bit programs (Ubuntu 24.04, natively or in WSL2, is what we test);
- a copy of binutils for the `mips-linux-gnu` target;
- an NTSC-U disc image (obtained legally).

### Debian/Ubuntu

The compilers are 32-bit programs: SN's run under Wine (`wine32`), Sony's ee-gcc 2.9 runs natively. `cpp`
(build-essential) preprocesses the assembly, and 7-Zip reads the disc image.

```bash
sudo dpkg --add-architecture i386
sudo apt update
sudo apt install -y binutils-mips-linux-gnu ninja-build wine wine32:i386 python3-venv build-essential p7zip-full
```

Optional: create Wine's prefix (`~/.wine`) once without its Mono and Gecko installer prompts, which the build needs
neither of: `WINEDLLOVERRIDES="mscoree,mshtml=" wineboot -u`.

Download the compilers into `tools/cc/` (each checked against its sha1; [tools/cc/README.md](tools/cc/README.md)
says where they come from):

```bash
./scripts/setup.sh
```

Copy the game's executable from your disc image into `disc/` (the build needs only `SLUS_207.72`) and check it:

```bash
mkdir -p disc
7z e -odisc "/path/to/SSX 3 (USA).iso" SLUS_207.72
sha1sum disc/SLUS_207.72    # 77114dfd1205eaccf1ccc18c5f9650097fa78bd8
```

Set up a venv for splat (`configure.py` runs it):

```bash
python3 -m venv venv
. venv/bin/activate
pip install -r requirements.txt
```

## Building

In the venv:

```bash
./configure.py -c
ninja
```

`configure.py` splits the executable into `asm/` (splat) and writes `build.ninja`; `-c` first removes the last
split and build. `ninja` compiles and links `out/SLUS_207.72` and ends with `out/SLUS_207.72: OK` when it is
byte-identical to your disc's. Always configure with `-c`: without it, a configure over an existing split writes
an empty `config/undefined_syms_auto.txt`, and the link fails with undefined references.

## Progress

![Decompilation progress: functions and code bytes matched](docs/progress.svg)

Every function is in one of four states: **green** matches the original byte-for-byte (objdiff scores it 100%), **yellow** has an attempt at 90-99%, **red** has an attempt below 90%, and **gray** hasn't been attempted yet. The top bar counts functions; the bottom bar weighs them by code size, so large functions count for more. The image is regenerated as functions are matched.

### Readability

![Readability: every function scored 0 to 5](docs/readability.svg)

Matching proves the C is *correct*; this bar tracks whether a person can *read* it. Every function earns one point per criterion it meets:

1. **Documented:** a doc comment that says what the function does, describes each parameter and says what it returns.
2. **Named variables:** parameters, locals, struct fields and globals have real names (not `arg0`, `tmp`, `unk_1C` or `D_004A28A8`).
3. **Named function:** a name that says what it does, not `func_0011D660`.
4. **Real types:** fields are reached through real structs and classes, not pointer arithmetic like `*(int*)((char*)self + 0x86C)` or one-off struct views.
5. **Natural constants:** numbers are written the way a person would: `30`, not `0x1E`; `1.0f`, not `0x3F800000`. Masks, flags and addresses stay in hex.

Darker blue is more readable (brighter in dark mode); gray is 0, which includes every function that doesn't match yet. Like the progress bars, the image is regenerated as the code improves.

Non-matching functions live under `asm/nonmatchings/`; anything not in that
directory has already been decompiled and matches the original binary
byte-for-byte. Progress is tracked with [objdiff](tools/objdiff), which
compares the real game bytes (`obj/target`) against what our source
currently compiles to (`obj/current`) function-by-function — this is the
same tool used interactively while matching (see
[CONTRIBUTING.md](CONTRIBUTING.md)).

To check current progress locally (in the venv):

```bash
./configure.py -c -o && ninja   # -o builds obj/target and obj/current
python3 scripts/progress.py
```

The first step is a full dual build (everything compiles twice, once as
reference bytes and once from our current source) so it's slower than a
normal `ninja` build; only rerun it when you want a fresh number. It
doesn't link: `./configure.py -c && ninja` goes back to the linked build.

The bars above are the current snapshot (regenerated as matches land).

"Partial" functions have a real C implementation (not a raw `INCLUDE_ASM`
stub) that compiles but doesn't yet byte-match — see the `//XX%` comment
above each one for its objdiff score. A full per-function breakdown,
including every partial and matching function by file, is in
[MATCHING.md](MATCHING.md).

The function/code counts include every function that's been split into its
own file, named or not (via `config/gap_symbol_addrs.txt` — see that file's
header for why some splits don't have a recovered name yet). It does not
include code still sitting in the large, not-yet-split `asm/` catch-all
files, so the true total will grow as more of those get split out and
identified.

## Contributing

Contributions are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) for how to
pick a function to match, the matching workflow, and PR expectations.

## AI use

Use of AI tools (Claude, ChatGPT, Copilot, decomp.me's assistants, etc.) to
help write or reverse-engineer matches is welcome, including for whole PRs.
This project's correctness standard doesn't depend on who or what wrote a
match: [objdiff](tools/objdiff) either reports a byte-perfect match against
the real game binary or it doesn't. AI-assisted PRs are held to the same bar
as any other — a green objdiff diff, not a claim of one — and normal review
still applies (does the struct layout make sense, is naming reasonable,
etc.). There's no need to disclose AI involvement, but please don't submit
unverified output you haven't actually built and diffed yourself.

## License

Original code, build scripts, and tooling in this repository are released
under [CC0](LICENSE) (public domain). This does not extend to the decompiled
game code being reconstructed, or to any game assets, which remain the
property of Electronic Arts and are never included in this repository.

**Third-party library code.** The executable statically links runtime
libraries whose source is public, and the files that reconstruct them keep
the original notices and stay under the original licenses (CC0 does not
apply to them):

- GCC's runtime, `libgcc` and `libstdc++` (GPL v2 or later, with the GCC
  runtime linking exception): `src/seg/seg_3113A0_eh.c`,
  `src/seg/seg_312310.c`, `src/seg/seg_313F58.c`,
  `src/seg/seg_313800_exception.cpp`, `src/seg/seg_315B68_tinfo.cpp`, and
  individual functions marked with a GPL notice in other units.
- newlib's C library and fdlibm's math (BSD-style and Sun notices, kept on
  each function in `src/seg/seg_316FB8.c` and `src/seg/seg_2FE810.c`).
- EA library functions that EA also published under GPL v3 in its Command &
  Conquer Generals source release are marked with that notice where their C
  follows the published source.
