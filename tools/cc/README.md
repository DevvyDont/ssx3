# tools/cc: the PS2 compilers

The PS2 build uses three compilers. None of them is in this repository: `scripts/setup.sh` downloads each one,
checks its sha1 and unpacks it here (every folder is gitignored). It can run again at any time: it skips the
compilers that are already there.

- **`eegcc-2.95.3-V1.36`:** SN Systems' ee-gcc 2.95.3 (SN BUILD v1.36), Windows programs that run under Wine (wibo
  on macOS). It builds the game and EA's libraries.
- **`eegcc-2.95.3-114`:** an older SN Systems build of ee-gcc 2.95.3 (decomp.me's label: 114), Windows programs. It
  builds one EA library unit, `ealib/seg_2D7498`.
- **`ee-gcc2.9-991111-01`:** Sony's ee-gcc 2.9-ee-991111-01, Linux i386 programs. It builds the Sony SDK and runtime
  library units.

## Where they come from

- `eegcc_2.95.3_sn_v1.36.tar.gz`, sha1 `c83e5ae344d2b2abc1348056dfb1b944e4257233`:
  https://github.com/AngheloAlf/SN-Systems-ProDG_for_PS2_3.01/releases/download/1/eegcc_2.95.3_sn_v1.36.tar.gz
- `ee-gcc2.95.3-114.tar.gz`, sha1 `f6b8dde1aa3280950b13bb0e7611d91323af6718`:
  https://github.com/decompme/compilers/releases/download/compilers/ee-gcc2.95.3-114.tar.gz
- `ee-gcc2.9-991111-01.tar.xz`, sha1 `9d18c4bdf501c4ce0162591bf7a2dec8ef15b4e9`:
  https://github.com/decompme/compilers/releases/download/compilers/ee-gcc2.9-991111-01.tar.xz

Notes:
- **V1.36** is the toolchain folder (`usr/local/sce/ee/gcc`) of SN Systems' ProDG for PlayStation 2 3.0 package, as
  AngheloAlf/SN-Systems-ProDG_for_PS2_3.01 publishes it (one release, tagged `1`). The original setup script took the
  repository's `latest` release; setup.sh pins tag `1` and the sha1.
- **114** and **991111-01** come from decomp.me's compiler bundle (decompme/compilers, release `compilers`): the
  compilers behind decomp.me's PS2 presets. That release's files can be replaced in place, so setup.sh stops on a
  sha1 mismatch rather than install a different build.
- **The 114 archive** names its driver `bin/ee-gcc.exe`; setup.sh adds `bin/ee-gcc2953.exe` beside it (a symlink),
  the name configure.py runs.

## What configure.py does with them

- **The game's compiler** is a copy of V1.36, `eegcc-2.95.3-V1.36-vecmark`, which configure.py makes on its first
  run with `tools/patch_vecmark.py`. It switches on SN's dormant `vec_mark` insn, which the retail code shows EA's
  compiler emitted (that file's header has the evidence).
- **A second change** goes on top: `eegcc-2.95.3-V1.36-vcall`, made with `tools/patch_vcall.py`, is the compiler the
  units use. In a virtual call it puts the address of the function's word in the vtable in a register before the
  arguments, as retail does (section "The virtual calls" below).
- **The assemblers** of all three get a larger obstack chunk (`tools/patch_as_chunk.py`, on every configure;
  idempotent), so the R5900 short-loop padding doesn't depend on where a function sits in its unit.
- **Ps2EeAs**, SN's own assembler from the V1.36 package (`ee/bin/Ps2EeAs.exe`), assembles the newlib unit
  `seg/seg_316FB8` in the objdiff build (`tools/ps2eeas_cc.py`).
- **ee-gcc 2.9** runs natively through `tools/cc_native.py`, which also emulates the original assembler's
  delay-slot filling. It is a 32-bit Linux program: it needs the i386 C library, which `wine32` brings too.
- **Per-unit choices** are in configure.py: `UNIT_CC` (114), `UNIT_CC_NATIVE` (ee-gcc 2.9), `UNIT_PS2EEAS` and
  `UNIT_CFLAGS`, each with its evidence in a comment.
- **Overrides:** `EE_GCC29_DIR` (another ee-gcc 2.9 folder), `PS2EEAS` (another Ps2EeAs.exe), `SSX3_NO_PS2EEAS=1`
  (GNU as for the newlib unit).
- **A missing compiler:** configure.py warns and builds its units with V1.36. The linked build still matches (those
  functions assemble from their asm), but the objdiff build (`./configure.py -c -o`) can't match them, and some of
  those units fail to compile there. Run `scripts/setup.sh`.

## The virtual calls

A virtual call whose argument calls or branches came out of V1.36 differently from the game's code. Of the 262 calls
that were written by hand for that (`#if RETAIL_VTABLES`), 5 match as plain C++ with V1.36 and 221 with the two changes
here.

`-fforce-addr`, which puts every address in a register first, is what showed the way, but it is not what EA's compiler
did. Measured on the 15,040 matched functions (2026-12-23):

| Build | Matched functions that stop matching |
|---|---|
| `-fforce-addr` on every unit | 149, among them ordinary code in the same source files as the calls that need it (`cRider::updateSplit4` against `cRider::transport`) |
| the flag's effect on vtable pointers and on a slot's function word only (`tools/patch_vcall.py`) | 7 |

`ai/dangerman` and `ai/all_in_one_ai`, plain C++ first written for the flag, match with the second build without it.
With the second build all seven match again, in plainer code.

`sound/` has the whole flag, and there it is what EA used: with it the inlined `cBankSys::SFX_Begin` (some 50 places),
the constructors with virtual bases and the destructors of cController and cSSXAudio are plain C++, and none of the
folder's functions is lost (2026-12-24; `sound/icepick/worldtrigger` is left out, a library's file).
`scripter/scriptobjevent` has it for the same inlined call.
Three units of `main/` have it too: `main/game`, `main/gamemodehandler` and `main/all_in_one_main` (functions that keep an
address they use twice in a register).

No other option of gcc 2.95 has the effect, and none of the SN compilers at hand does it unpatched (2.95.2 builds 273a
and 274, 2.95.3 builds 107, 114 and V1.36). Like `vec_mark`, it says EA used a build we don't have, and the patch
describes what that build does, not how.

## Flags

Everything compiles with `-O2`, and C++ adds `-fno-exceptions` (the game's constructors have no exception cleanup
code). A few units add their own flags (`UNIT_CFLAGS`: `-G0`, `-fno-rtti`, `-fexceptions`, `-O0`, `-fforce-addr`); configure.py's
comment on each says what in the retail code shows it. The proof for all of them is the same: every matched
function compiles to the retail bytes with them.

## Licences

- **The GCC and GNU binutils programs** in all three (the gcc drivers, `cpp`, `cc1`, `cc1plus`, `as`) are GPL
  software, built by SN Systems, Sony and Cygnus from GCC 2.95.3 and ee-gcc 2.9 with their own changes. The archives
  hold the programs only, without their sources.
- **SN Systems' own programs** in the V1.36 package (such as Ps2EeAs and Ps2DvpAs) were commercial software, part of
  ProDG. Neither AngheloAlf's repository nor decomp.me's bundle states a licence for them.
- That is why this repository holds only the download script and these hashes, never the compilers.
