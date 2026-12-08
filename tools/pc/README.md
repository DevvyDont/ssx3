# tools/pc: the PC build and its checks

The tools that build the PC port (a 32-bit Windows program, and the Linux race server) from this checkout, and the
checks that keep it in step with the PS2 build. The main README's "Building the PC version" has the steps. Every
tool's header has its options and details; all run from the checkout's root.

## Entry points

- **`fetch_deps.sh`:** downloads the pinned toolchain and libraries (llvm-mingw, SDL3, libmpeg2, Monocypher, FSR 1,
  the DLSS SDK files), each checked against its sha256, into `deps/`. `--check` verifies without downloading.
- **`host_build.py`:** the build. `--out DIR` (outside the checkout: the output holds data from your disc),
  `--target win32` (the Windows program, `DIR/ssx3_host.exe`) or `server` (`DIR/ssx3_server`) or `linux` (a Linux
  build of the game, for the checks), `--opt 0|2`, `--clean` (no disc bytes in the program: it reads them from your
  disc image at start), `--jobs N` (default 16). `--help` lists the rest.
- **`clean_check.py`:** proves a `--clean` build (and a release zip) holds no bytes from the disc.
- **`play.sh`:** builds the Windows program into the play folder and writes its launchers (a maintainer tool for
  WSL2: it starts the game on the Windows desktop).
- **`release.sh`:** a release: the clean Windows zip and the race server's folder.
- **`prompt_atlas.py`:** the button prompt pictures, from a CC0 icon pack, into `pc/assets/prompts` (gitignored).
- **`net_selftest.sh`:** the online session's self-test.

## The checks

Run by the maintainers' full check after every change; each also runs alone. `classic_check.sh` also needs the
maintainers' workspace (`SSX3_WS`): its scripted controller input and its reference run are in `tools/.harness`.

- **Determinism:** `classic_check.sh` (a scripted race must put every rider where the reference run has them, at
  every logged tick), `determinism_audit.py` (no instruction or library call whose result differs between CPUs or
  between Linux and Windows).
- **The binaries:** `trap_check.py`, `odr_check.py`, `ctor_order.py`, `layout_check.py`, `arena_scan.py`, and
  `cc_check.py`, `ret_check.py` (from the Windows build's LLVM IR).
- **The source:** `override_check.py` (the pc/ layer's rules, pc/README.md), `fmt_check.py`, and the checks that
  need Python with libclang (below): `abi_check.py`, `pun_check.py`, `offset_check.py`, `vslot_check.py`,
  `ctor_ret_check.py`, `vu0_equiv.py`.

## Helpers and reference tools

- The build's parts: `host_compile.py`, `host_link.py`, `gen_hostdata.py`, `host_win32.py`, and its inputs in
  `data/` (`no_c_functions.tsv`, `sdk_calls.tsv`).
- Generators and probes used while writing the port: `host_parse.py`, `gen_stubs.py`, `sndseam_gen.py`,
  `vendor_drafts.py`.
- Format readers used while writing the renderer and the track import: `model_convert.py`, `terrain_convert.py`,
  `tex_convert.py`, `vudis.py`, `track_fe.py`.

## Settings

`env.sh` (shell) and `paths.py` (Python) find the folders. Each setting comes from the environment, else from
`tools/.local.env` (gitignored; `KEY=value` lines), else its default:

- `SSX3_ISO`: your SSX 3 (USA) disc image, for the programs built without `--clean` and the checks that race.
- `SSX3_DEPS`: the toolchain folder (default `deps/` in the checkout).
- `SSX3_WS`: a maintainers' workspace beside the checkout (default: the checkout's parent folder). Only the
  development checks read it (their baselines in `tools/.harness`); the build needs none of it.
- `SSX3_PLAY`: `play.sh`'s folder (default: the workspace's `play/`).
- `SSX3_CLANG_PY`: a Python with libclang, for the source checks (default: the workspace's `tools/.venv-clang`
  when it exists, else the checkout's). Make one in the checkout with
  `python3 -m venv tools/.venv-clang && tools/.venv-clang/bin/pip install libclang==18.1.1`.

Two defaults suit the maintainers' layout and do nothing in a plain clone: when the workspace (the checkout's parent
folder) has `refs/toolchains`, that is the toolchain folder in place of `deps/`, and when it has
`tools/.harness/iso_path`, that file's first line is the disc image when `SSX3_ISO` is unset.
