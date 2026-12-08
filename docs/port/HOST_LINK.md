<!-- Published copy of the working note port/HOST_LINK.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Host build step 1 ("it links"): first measurement

*Superseded by HOST_BUILD.md (the host build's current state). History: the first link measurement.*

*2026-12-01, fork ac4794d6. Tool: `tools/port/host_link.py`. Plan: HOST_BUILD.md step 1; design: PLATFORM.md.*

```
python3 tools/port/host_link.py --rev ac4794d6 --out <scratch>/link --jobs 32     # about 10 s
```

It compiles the snapshot with host_compile.py, then links all 413 objects with ld.lld
(`clang -m32 -fuse-ld=lld -nostdlib -nostartfiles -Wl,-e,0 -Wl,--no-demangle -Wl,--error-limit=0`), once bare and once
with `-lstdc++ -lm` (plus clang's `-lc -lgcc`). Then it classifies every undefined symbol by where the PS2 build
defines it. The tables (undefined.tsv, multidef.tsv, vtables.tsv, data_closure.tsv) stay in the scratch directory.

- **Sources.** asm/data labels with their VRAM gaps and `.word` relocations; `config/undefined_syms*.txt` and
  `symbol_addrs.txt` (from the revision); the INCLUDE_ASM index of src/ (name to unit); no_c_functions.tsv;
  sdk_calls.tsv; the retail ELF's section table. The retail ELF has no symbol table.
- **Mangled names.** clang mangles a C++ prototype `void f(void*);` as `_Z1fPv`, but ee-gcc 2.95 mangles it as
  `f__FPv`, which is the retail name. The tool demangles each clang name, maps it to its retail candidates
  (`Class_method`, `_$_<n>Class`, `__<n>Class`, `Q2` forms, `f__F...`), and does the same in reverse for the
  host's own `_Z` definitions.

## Result

**Totals:**
- lld lists **9,760 undefined** symbols and **0 duplicates**. The host libraries resolve 48 of the undefined.
- nm shows 473 more names that only an `__asm__("a = b")` equate mentions (432 of them `_vt$X = X_vtbl`). No
  relocation uses them, so the link doesn't need them.
- No game definition shadows a host libc / libm / libstdc++ / libgcc export, so nothing interposes libc.

| | Category | Symbols |
|---|---|---:|
| a | Data that exists only as splat asm | 8,521 |
| b | The 81 functions with no C | 48 |
| c | SDK / IOP / hardware | 156 |
| d | C / C++ runtime | 64 |
| e | Defined in the 6 VU0-blocked units | 289 |
| f | Plat* (eesystem.h) | 6 |
| g | Other | 676 |

- **(a):** 6,299 data labels (257 KB), 2,220 `.bss` / `.sbss` labels (437 KB), and 2 `.sdata` names given by
  address. Detail below.
- **(b):** all 48 have a harness draft. 4 more of the 81 sit in dropped units and are counted in (c) / (d).
- **(c):** kernel 41, sif 21, cdvd 14, mc 13, usbkb 13, pad 12, VU micro-memory addresses 9, fileio 7, the VU1
  chains in `.vutext` 6, mpeg 6, scf 6, dnas 2, graph 1, `_gp` 1, and 4 unnamed SDK `func_`.
- **(d):** the host libraries provide 48; 16 need shims (listed below).
- **(e):** rider 159 (76 of them thunks), particle 44, lightman 35, riderspheretree 26, ssxapp 18,
  objectinterface 7.
- **(f):** all six.

The 16 runtime shims in (d):
- the fp-bit soft-double helpers that C calls by name: `dpadd`, `dpsub`, `dpmul`, `dpcmp`, `dptofp`, `dptoli`, `dptoul`,
  `litodp`, `fptodp`, `fptoui`
- `__rtti_si`, `__rtti_user`, `__errno`, `__main`
- newlib's `func_0041605C` / `func_0041610C`, two of the 81

**(a) in detail:**

| Group | Labels | Bytes | Pointer words |
|---|---:|---:|---:|
| `.rodata` strings | 3,185 | 67,508 | |
| `.sdata` data | 1,423 | 52,035 | 61 |
| `.sdata` strings | 895 | 7,508 | |
| `.data` data | 327 | 69,215 | 840 |
| `.rodata` retail vtables | 241 | 34,800 | 3,802 |
| `.rodata` data | 209 | 25,004 | 878 |
| other | 19 | 909 | 64 |

- 409 labels hold pointers, 5,651 words in all. The 243 retail vtables hold 3,811 of those words.
- **195 of the 413 objects still reference a retail vtable.** src/ has about 600 `VPTR_OF` and 90 `VPTR_AT` uses,
  and 152 source files name a `_vtbl`. Under HOST these still store a g++ 2.95 vtable pointer at the retail vptr
  offset, or dispatch through one.
- **The data's own closure** (what `gen_hostdata` must also resolve):
  - The 6,299 labels reach 1,413 more labels by `.word` (36 KB), plus 365 names the host lacks.
  - 221 of those 365 come from the retail vtables (the slots name methods). Another 115 are the old g++ runtime,
    all reached through `crt_ehFrameTable`.
  - Without the 2.95 vtables, typeinfo and `crt_ehFrameTable`, only **21 external names** are left (17 `.bss`
    labels, 4 SDK / hardware).

**(g) by cause:**

1. **Binding mismatches: 433 names (373 distinct retail functions, used by 204 objects).** The code is already on
   the host, but under a different name. Stubs would hide these, so they are not stub material.
   - 228 C++ prototypes (`void cList_clear(void*);`) that reach the retail name only through ee-gcc's mangling.
   - 84 member declarations without an asm label, whose definition is a free function under the retail label.
   - 95 definitions without an asm label (`cGraphicsMan::~cGraphicsMan`, `GetHashValue32(char*)`) whose callers use
     the retail name.
   - 26 others: 4 PORT `__asm__` aliases whose target is a 2.95 name clang never emits
     (`cDangerMan_cDangerMan = __13cTable_101310Pv`) and 18 calls and thunks that go through such aliases; 2 calls
     whose signature differs from the definition's; 2 thunks to members defined under the retail label.
   - 142 of the 433 are a free function bound to a member function, in one direction or the other.
2. **Prototype-class scaffolding: 175 names, 24 classes.** These are the `*_classes.h` classes (`cVbDtor<addr>`,
   `cRiderVb*_agf`, `cScriptEngine_1018`, ...) whose placeholder virtuals make ee-gcc emit the retail virtual-base
   destructors. Clang references their members, thunks and typeinfo, and none of these exist.
3. **clang vtables / typeinfo: 49 symbols, 41 classes.** See "Vtables and typeinfo".
4. **Declared virtual, but no retail function: 19 names, 9 classes.**
   - `cCameraTarget` (8 getters) and `cBxReplayFrame` (4 replay hooks): interfaces with no retail table or
     functions of their own (only the derived classes' tables exist).
   - Destructors of `cLunoTab`, `cLunoVar`, the `*_DD0C8` menu classes and `sEmitterE4A8`.
   - `cGraphicsMan::RenderMultipleBoardTrails`.

## Multiply defined

- **No symbol is defined strongly in two objects**, and none is strong in one and weak in another.
- **484 names are weak in several objects.** This is normal vague linkage:
  - 396 inline functions / thunks
  - 84 typeinfo objects
  - 2 vtables of classes with no out-of-line key function: `cDebugScreen` (debugfe, loadscreens) and `cBEState`
    (3 be units)
  - 2 clang EH helpers
- **11 inline copies differ in size**, for example `cList::~cList` (0xC5 against 0xC8) and `cOVState::cOVState`. The
  cause is PIC addressing (`GOTOFF` for a symbol local to the unit, `GOT32X` for an external one), so they are
  benign.
- That shows **the objects are PIE**, Ubuntu clang's default. A fixed-layout 32-bit port should compile with
  `-fno-pic` and link with `-no-pie`.
- **Look-ahead.** Compiled to LLVM IR (inline asm only fails at code generation), four of the six VU0-blocked units
  define nothing the link already has: rider 231, riderspheretree 89, particle 239, objectinterface 25. They would
  resolve 231 of the undefined names and need 136 new ones. ssxapp and lightman already fail in the front end, on
  asm syntax.

## Vtables and typeinfo

Clang emits a class's vtable and typeinfo only in the unit that defines its key function (the first virtual that is
neither pure nor inline) **as a member**. For each of the 41 classes, the tool takes the key function from libclang
(vtables.tsv):

- **Defined on the host as a free function under the retail label, so no member definition exists (15):**
  `cFEMemCard`, `cFEStateNet`, `cFEStateNetAccountMem`, `cLookAtChaseAlgorithm`, `cScriptRelativeAlgorithm`,
  `cPDATemplate`, `cRailLink`, `cUIState`, `cCommChannel`, `tWPInGameData`, and
  `online::{AcctLocked,Chat,FindPlayer,News,Ping}Event` (destructors under 2.95's `Q2` names, such as
  `_$_Q26online9ChatEvent`).
- **The same, through a PORT alias or a different signature (3):** `cAngerFX`, `cDynamicSprayFX`,
  `cWorldIntersectType`.
- **Prototype-class scaffolding (15):** 10 `cVbDtor<addr>`, `cRiderVb_{agf,bwf,hpc}`, `cAngerFX_ang`,
  `cScriptEngine_1018`.
- **In a VU0-blocked unit (4):** `cRider`, `cPlayer`, `cBezierMan`, `cBaseClass_DynamicEmitter`.
- **Asm-only, one of the 81 (1):** `cMCOverlayManager` (`SetState`).
- **Interfaces with no retail table of their own, declared non-pure (3):** `cSoundManager` (`Init`),
  `cCameraTarget` (getters), `cBxReplayFrame` (`write`).

## Proposed order of work for step 1

1. **Build flags and the dropped set:**
   - Compile with `-fno-pic`; link with `-no-pie`.
   - Also drop `seg/ctor_1218`: its one function, `crt_deregisterFrameInfo`, is crtbegin's EH-frame teardown, and it
     references `crt_ehFrameTable`.
2. **Bindings (g1)** with asm labels on the prototypes, member declarations and definitions. This is a mechanical
   pass driven by undefined.tsv: column 8 holds the clang or retail name on the other side. Where the definition is
   a free function, turning it into the member's definition (label on the declaration) also makes clang emit the
   vtable and typeinfo for the 18 classes in the first two groups of the list above.
3. **Classes:**
   - Under HOST, replace the prototype scaffolding (24 classes) with the real hierarchies or host-only definitions.
   - Make the interface virtuals pure (`cSoundManager`, `cCameraTarget`, `cBxReplayFrame`), and settle the
     other (g4) names (the `*_DD0C8` menus, `cLuno*`, `sEmitterE4A8`, `RenderMultipleBoardTrails`).
4. **gen_hostdata** for the 6,299 labels and the `.bss` blob:
   - Drop `.lit4`, jump tables, 2.95 typeinfo and `crt_ehFrameTable`. Once the vtables go too, the closure needs
     only 21 external names.
   - Until the `VPTR_OF` / `VPTR_AT` sites are converted, the retail vtables can stay in as data so the link
     closes (their slots then need the (g1) fixes too). Each object that C constructs through `VPTR_OF` would still
     carry a 2.95 vptr at the retail offset, so converting those sites is a step 2 prerequisite.
5. **(b): the 48 functions with no C.** Compile their harness drafts for the host (as tools/gen/allc.py does for
   the PS2), or give named-abort stubs to the backend-only ones (particle, lensfx).
6. **Runtime shims (16)** for the names in (d). `__main` becomes a no-op: the host walks `__CTOR_LIST__` itself.
7. **Generated weak named-abort stubs**, for (c) (156) and (f) (6) only. The real implementations follow
   PLATFORM.md's stub order.
8. **The VU0 units (e)**, when the microprogram ports land: 289 names now, plus about 136 they need.

## Changes to HOST_BUILD.md and PLATFORM.md

- **Stubs.** "Weak named-abort stubs for the remaining undefined symbols" should exclude (g). 433 of those names are
  code the host already has under another name, so a stub would turn a link error into a wrong-function abort.
- **Dropped set.** Add `seg/ctor_1218` to the dropped units (crt).
- **gen_hostdata** must also drop 2.95 typeinfo and `crt_ehFrameTable`, not only `.lit4` and jump tables. Otherwise
  it pulls in 115 g++ 2.95 runtime names.
- **Vtable option (a) is not complete.** 195 objects still use the retail vtables through `VPTR_OF` / `VPTR_AT`, and
  the link misses clang's vtable or typeinfo for 41 classes. This is now the main code-side blocker after the bindings.
- **Windows needs the bindings unified first.** On i686 Windows, member functions use `thiscall` (`this` in ECX)
  under both `i686-w64-mingw32` and `i686-pc-windows-msvc`. On Linux i386, `this` is an ordinary stack argument. So
  the 142 free-function to member bindings found here, and any hand dispatch through free-function-typed slots, work
  on Linux i386 only. This adds to PLATFORM.md risk 7 ("Target triple"): unify the bindings into real member calls
  (or mark the members cdecl) before the Windows move.
- **The 81 functions.** PLATFORM.md step 1 gives them named-abort stubs; HOST_BUILD.md compiles their harness
  attempts. 52 are referenced: 48 in game units (all with drafts) and 4 in dropped SDK / newlib units.
