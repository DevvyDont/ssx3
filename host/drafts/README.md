# host/drafts: the C of the functions src/ still keeps as asm (host build only)

One `<sym>.cpp` per function of notes/port/no_c_functions.tsv (workspace) whose unit the host keeps. The host build
(tools/port/host_build.py) splices each draft into its unit at the function's INCLUDE_ASM site, so it shares the
unit's statics. It is never compiled alone, and the PS2 build never reads this folder. abi_check, offset_check and
pun_check `--drafts` splice the same files.

- These are drafts: they behave like the retail code as far as play-testing showed, but they are not matched. When a
  function is matched in src/, its draft goes.
- Host-only C. The PS2 branches of `#if EE_INLINE_ASM` blocks (inline asm) are not vendored, and one comment line
  marks each one. The full drafts stay in the workspace harness.
- To fix a draft, edit it here. To re-vendor one from the harness, use `tools/port/vendor_drafts.py --only SYM`.
  `vendor_drafts.py --audit` (a full_check step) keeps game data out: no INCLUDE_ASM, no asm statements (asm labels
  are fine), no splat markers, no data tables.
