<!-- Published copy of the working note port/HOST_PARSE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Step 0 triage: the fork's C under clang for a 32-bit x86 host (2026-11-30)

**Update after the host layout rule** (fork ca096a14; vtable option (a): under -DHOST, `CHECK_OFFSET` / `CHECK_SIZE` accept
a polymorphic class, since clang lays it out its own way; the host target now also passes `-malign-double`):

| kind | mips | host |
|---|---:|---:|
| inline asm | 28 | 668 |
| layout assert | 958 | 55 |
| other | 45 | 45 |
| undeclared | 44 | 44 |
| g++ 2.95 extension | 35 | 32 |
| redeclaration / conflict | 23 | 23 |
| cast / conversion | 18 | 18 |
| **total** | **1151** | **885** |

mips +24 layout: vcall2 made cAppMan and cCommChannel polymorphic (clang's vptr placement; the PS2 build is
unaffected). The 55 host layout failures are 13 non-polymorphic types: cAnimSequence 13, sAnimModelPart 7,
frame_state 6, cAnimObjectNodeState 6, tActiveAvalancheNode 5, cRiderState 4, tTexInfo 3, tRewardBits 2,
tEventFlags 2, cBECharProfileDB 2, RCMP_AV_MS_TIMER 2, cBEProfileLib 1, cAnimModel 1.

**Update after round hd1** (fork 8f082348; the table below is the first run, at 6c616d98):

| kind | mips | host |
|---|---:|---:|
| layout assert | 934 | 935 |
| inline asm | 28 | 668 |
| other (parse, argument counts, temporaries) | 45 | 45 |
| undeclared | 44 | 44 |
| g++ 2.95 extension | 35 | 32 |
| redeclaration / conflict | 23 | 23 |
| cast / conversion | 18 | 18 |
| **total** | **1127** | **1765** |

hd1 replaced `<?` / `>?` with MinOf / MaxOf (include/minmax.h), gave the 58 lvalue casts real types, and fixed
about half of the declaration conflicts. The rest of the dialect gap is listed in tools/.harness/flat/STATE_hd1.txt.
What remains is the layout (the vtable decision) and the inline asm (host fallbacks).

Tool: `tools/.venv-clang/bin/python tools/port/host_parse.py` (libclang 18, syntax and semantic checks, no codegen).
It parses all 429 src files twice, with the readability scorer's flags (-DSKIP_ASM, gnu++98 / gnu89):
- for `mipsel-unknown-linux-gnu` (the scorer's baseline);
- for `i386-pc-linux-gnu -DHOST`.

Per-error rows (each header error counted once): host_errors.tsv (private notes). Fork at 6c616d98.

| kind | mips | host |
|---|---:|---:|
| layout assert (CHECK_OFFSET / CHECK_SIZE) | 934 | 935 |
| inline asm | 28 | 668 |
| parse ("expected ...": mostly `<?` / `>?`) | 528 | 528 |
| lvalue casts `(T)x = ...` | 58 | 58 |
| undeclared / no member / no matching | 76 | 76 |
| redeclaration / conflicting types | 40 | 40 |
| g++ 2.95 builtins and extensions | 35 | 32 |
| cast / conversion | 18 | 18 |
| other (argument counts, temporaries bound to references, typeid) | ~23 | ~23 |

## What it means
**Only inline asm is specific to x86.** Its 640 errors appear only on the host:
- 438 are MIPS output constraints;
- 207 are MIPS register names.

These are the `// PORT:` sites (VU0 math, FPU helpers, 128-bit moves). Each needs a C fallback under `#ifdef HOST`.
INVENTORY.md §2 counts 2,039 asm statements with instructions; clang stops at the first errors in a body, so 640 is
a floor.

Everything else is clang against g++ 2.95, and errs the same way for both targets.

1. **Layout: 934 failing checks in 119 classes.**
   - About 101 classes are polymorphic: clang puts the vptr at offset 0, g++ 2.95 after the first polymorphic class's
     data, so every member offset shifts. This is PLATFORM.md risk 1, now measured. The worst: cSSXAudio 165,
     cPS2GraphicsMan 98, cMCOverlayManager 96, cAI 35.
   - About 18 are not polymorphic: tEventFlags, tRewardBits, tTexInfo, cRiderState, cAnimModel, the RCMP decoder
     structs, and others. Bit-field allocation and the other ABI differences matter more here: some of these structs
     are read from disc files.
2. **g++'s min / max operators `a <? b`, `a >? b`:** 272 lines in 41 files, behind most of the "expected" errors.
   - A macro spelled with the same tokens on the PS2 (`#define MIN_OP(a, b) ((a) <? (b))`, and `min` on the host)
     keeps the matching build identical.
   - It needs a name that reads well. The scorer and the user's readability rules apply.
3. **Lvalue casts:** 58, a g++ extension. They need real types; a pun would lose readability.
4. **Smaller groups:** undeclared names and conflicting declarations. Most are views and externs that disagree between
   units. The readability rounds' "unify declarations" work (PLATFORM.md item 7) fixes them.

## Order this suggests
1. Settle the vtable approach (PLATFORM.md risk 1), because it decides what happens to 934 layout checks.
2. Make the mechanical fixes that keep the PS2 build identical (min / max macro, lvalue casts, conflicting
   declarations). They are full_check-gated readability rounds like the others.
3. Write the inline-asm host fallbacks (`plat/core`), one helper per asm idiom rather than per site.
