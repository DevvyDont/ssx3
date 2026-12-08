<!-- Published copy of the working note port/HOST_LINK_STEP1.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Host build step 1.5-1.8: the first linked build (round hl)

*Superseded by HOST_BUILD.md (the host build's current state). History: the first linked build.*

*2026-12-01, fork ea3f39f5 (after round bind's first commit). Plan: HOST_BUILD.md step 1; design: PLATFORM.md.*

```
python3 tools/port/host_build.py --out <scratch>/build [--draft-dir <host-fixed drafts>] [--run]   # about 90 s
python3 tools/port/gen_stubs.py --probe <scratch>/build/probe      # regenerates ssx3/host/stubs/ (no game data)
```

`--out` must be scratch or gitignored: it holds hostdata (the user's game data) and the binary built from it.

## What host_build.py does
1. host_compile.py on a `git archive` snapshot; leaves out the dropped units plus `seg/ctor_1218`.
2. Compiles the fork's `host/` (working tree): `plat/eesystem.c`, `runtime/shims.c`, the generated `stubs/`.
3. **Drafts.** Each referenced no-C function's draft is spliced into its own unit at its INCLUDE_ASM site, so it
   shares the unit's statics (allc.py compiles them apart; on the host one object per unit avoids duplicate
   definitions). Each draft is first compiled alone in its unit (drafts.tsv), then the unit with all working drafts
   replaces the unit's object. It repeats while drafts reference more no-C functions. Draft lookup: `--draft-dir`,
   then `tools/.harness/allc`, then `tools/.harness/results`.
4. **Stale names.** Drafts older than a rename still say `func_X` / `D_X[_sti]` (89 names in 9 objects). As allc.py's
   PROVIDE does, they are resolved by address: `objcopy --redefine-sym` to the host's name (84), or
   `PROVIDE(D_X = label + off)` in `aliases.ld` for a name inside a data label (5).
5. gen_hostdata.py over every object but the stubs; plus `vutext.o`: the 8 `.vutext` chains the code references,
   bytes from the ELF (vu0prog.h reads `vu0_programChainB` on the host).
6. A probe (host_link.py --no-compile) of everything but the stubs: its (c) is gen_stubs.py's input.
7. The real link: `clang -m32 -fuse-ld=lld -no-pie ... -lstdc++ -lm` (crt1, libc), `main` from bx/ps2main. No
   definition shadows a host library export.

## host/ (fork, new, untracked)
- `plat/eesystem.c`: the 6 Plat* functions. `PlatSyncMemory` is a seq-cst fence; `PlatCycleCount` is
  CLOCK_MONOTONIC scaled to 294.912 MHz, wrapping at 32 bits; `PlatFlushDataCache` is a compiler fence;
  `PlatBreak` prints, raises SIGTRAP, aborts. `PlatEnable/DisableInterrupts` are no-ops, with a TODO for the virtual
  INTC of PLATFORM.md risk 3.
- `runtime/shims.c`: the 16 (d) shims. fp-bit's GOFAST helpers keep fp-bit's NaN and saturation rules (dpcmp NaN = 1;
  dptoli / dptoul / fptoui saturate). `__rtti_user` / `__rtti_si` fill the 4 g++ 2.95 typeinfo nodes, which the file
  also defines (weak; gen_hostdata drops them). `__errno` is the host errno. `func_0041605C` (memcpy) and
  `func_0041610C` (memmove) both use memmove. `__main` walks the retail `__CTOR_LIST__` from hostdata, last entry to
  first, once, as libgcc2 does.
- `stubs/` (generated): 186 names. Functions: thread 35, mem 5, iop 26, fs 21, save 13, input 26, movie 6, misc 6,
  gfx 3. Each is a weak `void f(void)` that prints its module and name and aborts. Not code: `addresses.c` has 42 VU
  micro-memory addresses and `_gp` (weak absolute symbols with the retail values), and `net.c` has the DNAS import
  table (empty). The `.vutext` chains are not stubbed.

## Link result (fork ea3f39f5, 6 drafts host-fixed)
The link does not close yet. 882 names are still undefined (`OUT/undefined.tsv`, by the probe's categories):

| | Undefined | Owner |
|---|---:|---|
| (g) bindings, prototype classes, clang vtables / typeinfo | 616 | round bind |
| (e) per host_link.py, but these are bindings too (`__10SphereTree`, `_$_11cWorldRider`, ...) | 8 | round bind |
| (a) retail vtables (`VPTR_OF` / `VPTR_AT` reads) | 248 | the vtable work |
| (b) drafts that don't compile for the host yet | 10 | below |

(c), (d) and (f) are all resolved. The 22 layout-differing objects link (from hostdata, as before).

## The 54 drafts
- **54 referenced** (not 48): the 6 VU0 units compile since vu0p and add 5, and 1 more is reached through a draft.
- **38 compiled for the host as they were.** With the host-fixed copies, 44 compile. The copies are in the scratch
  `hl/drafts_host/` (with `.orig` beside each). Each change:
  - `func_0031C128`, `func_0031C228`: the `sqrt.s` asm gets `#if EE_INLINE_ASM` / `#else r = SqrtF(v);` (eefpu.h).
  - `func_003BC0B0`: the `cvt.w.s` asm gets `#else i = (int)f;`.
  - `func_003C38E0`: the unit calls it before declaring it (an implicit `int` in C), so the definition is
    `func_003C38E0_def` with `__asm__("func_003C38E0")`.
  - `cRenderStateMan_update`, `cPS2LensFxMan_sampleZBuffer`: `<?` / `>?` become MinOf / MaxOf (include/minmax.h,
    the same code on the PS2), plus `#include "minmax.h"`.
  - `func_0036A428` and `func_002E02B8` got the same MinOf fix, but still fail on their VU0 asm.
- **10 still fail:**
  - VU0 helper asm. Every statement is instruction-for-instruction one of include/vu0.h's helpers, so its host
    branch is a call to that helper (scratch `hl/vumatch.py` prints the pairing):
    - `cAnimModel_compile`: Mat4CopyVolatile, Mat4MulVolatile, QuatPosToMat4Volatile, Vec4Scale, Mat4MulVec.
    - `cRider_loadRider`: QuatMul, Vec4Sub, Vec4Add, QuatRotate, Vec4Scale.
    - `func_0035D908`: Vec4Scale, Vec4Add, Vec3Cross.
    - `func_0036A428`: Mat4MulVec, Vec4Scale, plus one more parse error.
    - `func_002E02B8`: AbsF, Vec4Scale x2, Vec4Add x2, Vec3Cross, Vec4Length, Vec4Dot.
    - `tAvalancheNode_calculate`: Vec4Length, Vec4Normalize, Vec4Scale, Vec4Dot, Vec4Add / Sub in place,
      Vec4ScaleNoReorder, Vec3Cross, SqrtF, AbsF, plus one parse error.
  - Asm with no helper yet:
    - `func_0030ECD8`, `func_0030F2B0` (animmodel): a VU0 + MMI quaternion pack / unpack (`vftoi0`, `pceqw`,
      `psraw`, `$2`-`$5` clobbers). `func_0030F2B0` also has 2 blend helpers.
    - `func_00374D00` (particle): a 4x4 transpose with `pextlw` / `pcpyld`, plus `sqrt.s`, Mat4Copy and Mat4Mul.
  - `func_003CB540` (seg_2B4578, 1,508 bytes): the draft is the retail asm itself. It is SFILTER's resampler
    process function (`SFILTER_rsfinit` stores it), so it needs a C port with the audio work.

## Caller declarations the shims can't satisfy on i386
A double comes back in x87 `st(0)`; an int or int64_t comes back in eax / edx:eax. These callers read the wrong
register, and they also leave st(0) on the x87 stack (8 such calls overflow it):
- `fptodp` declared to return `int`: util/menu.cpp, 6 declarations.
- `fptodp` declared to return `char*`: fe/festatebuyattrib.cpp.
- `fptodp` declared to return `int64_t`: ealib/seg_2B4578.c (`fptodp_B110`).
- `litodp` declared to return `int64_t`: ealib/seg_2DCAE8.c (`func_00412550_C450`).

These are fixes in src/ (declare them `double`). The `void*` / `void` / `int` declarations of `fptoui` are fine,
and so are the `int64_t` argument pairs of `dpcmp`.

## Proposed changes to the existing tools (not made: copies only)
- **host_link.py:**
  - Add `seg/ctor_1218` to DROPPED.
  - Empty VU0_UNITS: all six compile since vu0p, so its (e) now mislabels 8 binding names.
- **gen_hostdata.py:**
  - Could take over host_build's `.vutext` chains and its by-address resolution of stale draft names.
  - Could keep the 4 typeinfo nodes as zero `.bss`. shims.c defines them weak, so either works.
- **host_compile.py:** no change.

## Plan changes (HOST_BUILD.md / PLATFORM.md)
- **The (c) stub set is 186 names, not 156,** and not all of them are callees:
  - 42 VU micro-memory addresses and `_gp` are numbers placed in VIF packets or ThreadParams. They become weak
    absolute symbols, not abort stubs.
  - The DNAS import table is an empty table.
  - The 8 `.vutext` chains are user data, not stubs.
- **The VU0 microprograms' host C reads `vu0_programChainB`,** so the generated host data must include `.vutext`.
- **The "host `__CTOR_LIST__` walker"** (PLATFORM.md plat/core) is `__main` itself, over the hostdata copy of the
  retail table.
- **Stale draft names:** the link resolves them by address (as allc.py does), so the drafts don't need edits for
  them.
