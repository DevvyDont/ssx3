<!-- Published copy of the working note port/HOSTDATA.md (privacy-scrubbed and regenerated): do not edit it here. -->

# gen_hostdata: the host build's data labels (step 1.4)

*2026-12-01, fork 6b976b23. Tool: `tools/port/gen_hostdata.py`. Plan: HOST_LINK.md step 4; design: PLATFORM.md.*

```
python3 tools/port/host_link.py --out <scratch>/link ...                  # compiles the host objects (OUT/hc/obj)
python3 tools/port/gen_hostdata.py --objs <scratch>/link/hc/obj --out <scratch>/hostdata [--probe <scratch>/link] [--check 20]
```

The output is the user's game data (hard rule 1). It goes to `--out`, which must be a scratch or gitignored
directory, and it is never committed. It is rebuilt from the user's disc, never shipped.

## What it emits
`OUT/hostdata.s` (i386 GNU as) and `OUT/hostdata.o` (`clang -m32 -c`). Also `hostdata.tsv` (one row per label)
and `hostdata_report.txt` (counts and lists). Neither of those two holds data contents.

- **Which labels:** every name that lld leaves undefined when it links the host objects, and that splat's output
  defines: a `dlabel` in asm/data, or an absolute `.sbss` / `.bss` name in config/undefined_syms*.txt. Then
  everything their pointer words reach. The list comes from lld, not nm: nm also lists the 432 `_vt$X = X_vtbl`
  names that only an asm equate mentions.
- **Bytes:** taken from the retail ELF. Every splat byte comment is checked against the ELF first, and any
  mismatch stops the run.
  - splat's `.sdata` segment runs past the real `.sdata` (which ends at 0x4A4BF4) into `.sbss` and early `.bss`.
    It does so up to 0x4B4E60, using file bytes that are not the game's.
  - Labels at NOBITS addresses (600 `.sbss`, 143 `.bss`) therefore become zeros in `.bss`, and their `.word`s are
    ignored.
- **Size:** `.size` runs to the next label, so retail padding is included.
  - For `.bss`, a label runs to the next known address: a dlabel, an absolute name, or a symbol_addrs.txt or
    gap_symbol_addrs.txt address.
  - Where a C-defined `.bss` variable sits in between, that is an upper bound. On the host it only costs space.
- **Alignment:**
  - Labels that are adjacent in the retail image stay adjacent (one run).
  - Each run starts at its retail address modulo 16 (`.p2align 4` + `.zero`).
  - So every label keeps its retail alignment up to 16 bytes.
- **Pointer words:**
  - `.word SYM [+ off]` becomes `.long SYM+off`.
  - Functions take the host name. If the name differs, the host name comes from `host_link.clang_name_for` (the
    probe's binding map).
  - Absolute hardware / VU / low addresses stay numbers.
  - `func_00100000` is a number: 1 << 20 in a hash range and a flag-bit table.
- **Sections:** retail `.data` / `.sdata` go to `.data`, `.rodata` to `.rodata` (read only; a static scan found no
  writes), and `.sbss` / `.bss` to `.bss`.
- **Names splat gives by address** inside a data label (3) become `.set name, label+off`.

## Counts (fork 6b976b23, 413 host objects)
| | Labels | Bytes |
|---|---:|---:|
| `.data` (retail .data + .sdata) | 2,346 | 86,322 |
| `.rodata` | 4,525 | 115,392 |
| `.bss` (retail .sbss + .bss) | 2,808 | 497,829 |
| **total** | **9,679** | **699,543** |

- **Where the labels come from:** 8,521 names are referenced by the host objects (the probe's category (a)). 8,273
  of them are emitted; the other 248 are dropped. 1,406 more labels are reached through pointers.
- **Pointer words:** 1,783 relocations.
  - 1,573 point to hostdata labels.
  - 210 point to host functions under the same name. None needed the clang map, and **none is unbound**.
  - 43 words stay absolute numbers (`D_20000`, `D_70`, `D_80`, `func_00100000`).
- **Possible missed pointers:** 229 numeric `.word`s fall in the retail address range, but none equals a known
  label or function address. So there is no sign of a pointer that splat left as a number.
  - **Corrected (round boot, 2026-12-02):** there were such pointers. splat leaves a pointer as a number when its
    target has no label of its own, e.g. `cSSXApp_modelBigFileName: .word 0x0047A8A0`, a string inside a rodata
    blob; the host got the PS2 address and the archive name was garbage (BOOT.md crash 21). A numeric word whose
    value lies inside a data label (in a section hostdata keeps) now becomes `label + offset` and pulls the label
    in: 123 words, 102 in emitted labels. The numbers left in the retail range all point into .text (bitfield
    tables such as gMonsterComboTable, the vutext words): integers, kept.
  - **Pointers written as strings (round M1, 2026-12-03):** splat also writes a pointer as `.asciz` when its four
    bytes read as three printable characters and a NUL. `D_0048247C[29]`, the ABC1ws.mpc record of the NIS video
    table (0x004827A8), holds 0x00482760 as `.asciz "`'H"`. The host passed that PS2 address to `STREAM_queuefile`, so
    the career's TrackStart video never read a byte and the game waited in `RCMP_AV_PLAYER::getVideoChunk` forever,
    with movies on or off (MOVIES.md). A 4-aligned three-character string now becomes a pointer under the strict test
    of the `.short` pairs: its value is exactly the start of a .data / .rodata label. That matches this one word in
    all of splat's data (3,984 four-byte strings sit at 4-aligned addresses); a looser test would catch real text
    such as "BAM".
- **Struct tails (round boot, 2026-12-02):** splat cuts a struct at any field another unit names, so a label's size
  ran only to the next label and its unreferenced tail was dropped (`gFileSysOpts`, 0x24 bytes, came out 4: BOOT.md
  crash 9). An emitted label now pulls in the adjacent `D_XXXXXXXX` labels after it (a named label ends the run).
  The static destructor list reached that way ends in crt0's `crt_deregisterFrameInfo`, zeroed as dropped crt0
  code. With both rules: 11,146 labels, 827,304 bytes.

**Dropped (the host has its own).** Each kind below lists the labels the host objects still reference:
- retail vtables: 243
- g++ 2.95 typeinfo nodes: 4 (`__tiQ24RCMP*`, `__ti23PS2_SONY_CODEC_INTERNAL`, in `.sbss` / `.bss`)
- `crt_ehFrameTable`: 1 (only `seg/ctor_1218`, which HOST_LINK proposes to drop)
- `.lit4`, jump tables, `.gcc_except_table`: none needed

No kept label holds a pointer to a dropped one (0 words zeroed). Without the vtables, nothing reaches the 2.95
typeinfo or the EH tables.

## Link probe: before and after
The probe runs host_link.py with two additions: an `--extra-obj` option and `-no-pie`. The objects compile with
`-fno-pic` since workspace 0f890b3, and `.rodata` relocations need a non-PIE link. Both are a scratch-copy patch,
proposed for tools/port/host_link.py.

| | Undefined | (a) | (b) | (c) | (d) | (e) | (f) | (g) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| before | 9,760 | 8,521 | 48 | 156 | 64 | 289 | 6 | 676 |
| + hostdata.o | **1,487** | **248** | 48 | 156 | 64 | 289 | 6 | 676 |

What is left of (a) is exactly the dropped set: 243 retail vtables, 4 typeinfo nodes and `crt_ehFrameTable`. They
are referenced by the `VPTR_OF` / `VPTR_AT` sites (195 objects) and by `seg/ctor_1218`. The data object adds no
new undefined names and no duplicates.

## Objects whose host layout differs (22)
These are detected in three ways:
- data holding a retail vptr word (none: no static instance has a link-time vptr);
- the `extern` declaration's type, `__asm__("label")` aliases included: a polymorphic class or a `HOST_OWN_LAYOUT`
  type;
- run-time construction of the label as a polymorphic object: a one-argument placement new, a `C_C` / `__<n>C`
  constructor call with the label as `this`, `VPTR_OF` / `VPTR_AT`, or a statement that stores an `X_vtbl` into it.
  Pointer-typed declarations are excluded.

All 22 are `.bss` / `.sbss` (zero in retail), so none needs retail field values. They stay in hostdata.o for now,
so that the link closes.

| Kind | Labels | Proposed fix |
|---|---|---|
| C++ class (clang layout) | `gUISoundNull` (cUISoundInterface, 8 B) | Host-side storage of `sizeof(cUISoundInterface)`, dropped from hostdata. `__sti__all_in_one_ui_cpp` constructs it. |
| HOST_OWN_LAYOUT | `cAvalanche_m_activeNodes` (tActiveAvalancheNode[], 48,128 B) | Host-side array of the host type, dropped from hostdata. |
| Retail vptr stored at run time | 18 debug menus `__AvalancheMenu` .. `__VisualEffectsTestMenu` (456 to 9,544 B) | Host storage of `sizeof(T)`. Their `cXMenu_cXMenu` constructors, called from `__sti__visualeffectsmenu_cpp` / `__sti__aivisualeffectsmenu_cpp`, become real C++ constructors (the VPTR_OF conversion). |
| Retail vptr stored at run time | `D_004C9428` (cSSXApp, 288 B) | The same, for `cSSXApp::cSSXApp` (streampause.cpp). |
| Retail vptr stored at run time | `RCMP_rcmp_sys` (RCMP_RCMP_SYSTEM, 4 B: a vptr only) | Host storage. `__sti__rcmpbase_cpp` stores `RCMP_RCMP_SYSTEM_vtbl`, which becomes a real constructor. |

**Limits of the scan:**
- It is regex-based.
- A label constructed through a helper that takes it as a non-first argument, or through pointer arithmetic, is
  missed.
- Polymorphism is detected by a `virtual` in a class body or base, a by-value member, or a retail `X_vtbl`.

## Check
- **Spot check** (`--check 20`): 20 / 20 labels match the retail ELF: bytes, `.size`, alignment, and each
  relocation's symbol and REL addend (retail word = target address + addend). 5 of them have pointers, 2 of those
  function pointers.
- **Full check:** `--check 20000` checks every label, and all 9,679 match.
- **Negative test:** a corrupted object fails 16 / 20.

## Clean builds (round CL, 2026-12-07)
The alpha's exe holds no disc bytes (notes/online/ALPHA.md (private notes) section 2). `host_build.py --clean` (both targets, both
modes, any `--opt`):
- **gen_hostdata.py `--clean`:** the same labels, sizes, alignment and pointer words, but every byte run is
  `.zero N`. `OUT/hostdata/recipe.tsv` lists the runs (label, offset, retail address, size), one per run of bytes
  between pointer words; runs that touch in both images (adjacent labels) are one, and runs whose retail bytes are all
  zero are left out. The 66 words kept as numbers are bytes of the runs. `rodata_range.txt` names hostdata's first and
  last .rodata labels. The full check (`--check 20000`) then expects zeros but the pointer words: 11,160 / 11,160.
- **The VU chains:** `vutext_object` emits `.zero N` per chain and adds it to the recipe.
- **`OUT/discdata_recipe.s` / `.o`:** `HostDiscRecipe` (per run: `.long LABEL+OFF`, the retail address, the size;
  12 bytes on i386), its count and byte total, `HostDiscRecipeHash` (BLAKE2b-256 of the runs' retail bytes, taken
  through the ELF's program headers as the filler takes them) and `HostDiscRodata` (hostdata's .rodata range).
  `OUT/discdata_recipe.tsv` indexes the runs (clean_check's equivalence). At fork 1afb93bd: 465 runs, 289,848 bytes
  (-O0 Linux; 467 / 288,924 at -O2: the label sets differ a little).
- **host/clean/discdata.c** (compiled only by `--clean`; win32 adds -lcomdlg32 -lole32): its constructor (priority
  103) finds the image, checks it and copies the runs (ALPHA.md (private notes) 2.1). The .rodata labels stay in .rodata: their
  pages are made writable for the copy and read-only again, so a clean image has the default one's layout, and the
  rollback ranges (GameMarkC / D: hostdata's .data) are the same.
- **Proofs** (`tools/port/clean_check.py`):
  - `--build OUT`: hostdata.s and vutext.s hold no data directive; each executable read back label by label is zero
    but its pointer words, each the address of its target + addend (nm / llvm-nm); and a scan of each executable for
    32-byte windows (8 distinct byte values at least) of the retail .vutext, .data, .vudata, .rodata,
    .gcc_except_table, .lit4 and .sdata. Each hit is traced to the build object holding the same bytes (src_*: a game
    unit's own C, e.g. fe/fepopupmisc.cpp's text tables; host_*, pc_*, the drafts; libmpeg2's tables, which the
    PS2's MPEG code shares), to a win32 build's static runtime (llvm-mingw's libmingwex, libucrt, libc++, libunwind:
    libmingwex's gdtoa powers of ten, which EA's libc shares, are 3 hits in the -O2 exe) or to a fork source's text.
    At 1afb93bd the clean -O0 Linux exe has 93 hits, the -O2 one 96 and its exe 201, all traced; a default exe given
    as the clean one: 822 unexplained runs and 7,371 bad labels.
  - `--hashes FILE --default EXE`: the filled exe's per-run hashes (SSX3_DISC_HASHES) against the default build's
    bytes at the same label + offset. Clean -O2 Linux against the default -O2: 467 / 467 equal.
- **`tools/port/ctor_order.py OUT`** (full_check): from .preinit_array and every constructor of priority <= 103 but
  the fill (hwmap 101, mem 102, eekernel 102, fptrap 103), every reachable function (relocations and direct calls
  through objdump; an address-taken static function reaches its whole object) must not reference a hostdata .data /
  .rodata or vutext label. At 1afb93bd: 5 roots, 202 functions, OK; a planted constructor reading
  cSSXApp_modelBigFileName through a static helper fails.
