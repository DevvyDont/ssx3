<!-- Published copy of the working note port/QUIRKS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Register leftovers: retail calls that relied on a value a register still held (round QK1)

Round QK1 (2026-12-07). The decomp reproduces retail's code exactly, and retail sometimes called a function with an
argument missing. On the PS2 that still worked, because the missing argument was whatever its register held at the
call, and the compiler happened to have the right value there. On the PC the missing argument is stack garbage.

## Why it works on the PS2 and not on the PC

- **The PS2 (EE) passes arguments in registers:** `$a0`-`$a3`, then `$t0`-`$t3`. A call written with three
  arguments sets three registers, and the callee still reads the fourth from `$a3`. A variadic callee spills all
  eight registers to its argument area, and `va_arg` reads from there. If the caller had just loaded the right value
  into that register (an earlier expression, its own incoming argument passed straight through), the PS2 got it.
  The decomp's C has to keep the call as retail wrote it: passing the value would change nothing in the code (the
  register already holds it), but the C must also produce the same object, and it does either way. So the site
  carries a comment and stays as it is.
- **The i386 host (cdecl) passes every argument on the stack.** The callee reads the missing argument from the
  caller's frame: garbage. A `%s` of it reads a wild pointer.
- **A void function's "result" is the same.** On the PS2 `$v0` keeps the value of the last call in the body; on the
  host `eax` holds whatever the body left there.

## The rule

At each such site the host gets exactly the value the PS2 got, never a new behaviour. The site keeps retail's call
for the PS2 and guards it with a hook that makes the call with every argument:

```c
else if (!PC_HOOK_HANDLED(quirk_preevent_title, line, lineFmt, title, str))
    sprintf2(line, lineFmt, title);         /* the PS2: str reached the second %s in $a3 */
```

`PC_HOOK_HANDLED` is the literal 0 in the PS2 build (the arguments are dropped unevaluated), so the PS2 objects are
unchanged (elf_check: plain checksum OK, hybrid byte-identical). On the host the hook (pc/quirks.cpp) makes the full
call and returns 1. The quirk hooks are always on, classic included: they are the PS2's behaviour, not a PC feature
(include/pc_hook.h, pc/hooks.tsv). When the missing value is not in scope at all (a function's own argument that the
C does not declare), the definition gains the parameter; an unused parameter changes nothing in the PS2 code.

## The sites

Fixed (host-compiled code):

- **src/fe/ovstatepause.cpp ~1888, `cOVState_MULTI_PREEVENT::onCreateScreen` ("title2").** The PS2:
  `sprintf2(line, "%s - %s", title)`; the event's name (`str`: the switch's kT_cmnBigAirCaps / kT_cmnPipeCaps /
  kT_cmnSlopeCaps / kT_cmnRaceCaps_b text) was in `$a3`, so the title read "<location> - <event>". The host before
  QK1: the second `%s` read a stack word; round OL1b saw Windows crash there at online trick events (the server and
  both clients: HUB.md section 25.5), depending on the stack's leftovers. Fix: `quirk_preevent_title` passes `str`
  and logs the title. A mode with no event name leaves `str` 0, which prints "(null)" on both (USTR_vsprintf's `%s`
  of a null pointer).
- **src/bx/bxstring.cpp, `cBXString_findOneOf`.** The PS2: `strpbrk(text)`; the set was the function's own second
  argument, still in `$a1`. The host read a stack word as the set. Fix: the C gains the `set` parameter (an unused
  parameter changes no PS2 code) and `quirk_bx_find_one_of` passes it. No caller in the C: dead on the host today.
- **src/bx/bxstring.cpp, `cBXString::find1`.** The PS2: `strstr(Str + start)`; the substring (the function's
  `subString`) still in `$a1`. The host read a stack word as the needle. Fix: `quirk_bx_find` passes `subString`.
  No caller in the C.

Not on the host (units the host build drops: tools/port/host_link.py DROPPED; the host links its own libc and movie
player):

- src/seg/seg_2FE810.c `libmpeg_reportErrorf`: `sprintf(buf, fmt)`; the callers' third argument (an address, a
  start code) was still in `$a2`.
- src/seg/seg_316FB8.c `fopen`, `sprintf`, `strtoul`, `setlocale`, `localeconv`: declared void, `$v0` still holds
  the result; the host's libc returns it properly.
- src/seg/seg_313800_exception.cpp `malloc_a(void)`, `free_a(void)`: called with their argument in `$a0`.

Checked and harmless (the C already passes the value, or no caller reads it):

- `cOVState_TOPTIMES::onWidgetEvent` (src/fe/ovstateenterlodge.cpp): the comment says retail passes only `this` to
  `handleNext`; the C passes `pWidget` (the same code on the PS2, the value is already in `$a1`). Likewise
  `cOVState_TOPTIMES::onCreateScreen`'s `getPeakChallengeEventName(ev)`.
- `FileParser::SkipSectionNames` (src/sound/soundsys.cpp ~12358): declared void, IsEOF's result left in `$v0`; both
  callers (bankmonitor.cpp, ssxAudio.cpp) ignore it.
- The `// PORT:` bindings that pass the register's value explicitly (ai.cpp's `cRider_setControlState` mode,
  tagsunk.cpp's BuddyMan, beintsavefile.cpp, fereal.cpp, ssxAudio.cpp, memblockman.cpp, uiscreen.cpp's record, ...):
  abi_check (below) finds no call passing fewer arguments than the definition reads.
- The functions whose retail body returns no value (`return 0; // retail returns no value here`: 12 sites, e.g.
  `cPS2MemCard::enterState`, `cAppMan_timerFunction`): their results only flow into wrappers that return them, and no
  C caller tests them.
- clang's uninitialised-local warnings (`-Wuninitialized -Wsometimes-uninitialized -Wconditional-uninitialized` over
  the 418 host units): 4, all path-dependent and not register leftovers (memstd.cpp's search loop, tags.cpp's quote
  character, seg_2DCAE8.c's calendar search when the range is empty, online only). The many "uninitialised stack"
  comments (feasyncfile.cpp, tagsunk.cpp, festateoptions.cpp ...) describe memory the PS2 left as garbage too, not a
  register: nothing to reproduce.

## How to spot new ones

1. **Formats:** `python3 tools/port/fmt_check.py --locale DIR` (DIR: the disc's DATA/LOCALE files, extracted to
   scratch with `7z e "<iso>" 'DATA/LOCALE/*'`; never in git). Every call of a printf-family function in src/,
   host/drafts/ and pc/ (and every C name an asm label binds to one) has its format resolved: a literal, a data
   symbol read from the retail ELF (config/symbol_addrs.txt, a pointer variable followed once), a `kT_` text id
   looked up in the game's text, or a local's closest assignment. SHORT is a call passing fewer arguments than its
   format reads: a site. HOOKED is one guarded as above. UNRESOLVED ones (a wrapper's parameter) are read by hand: at
   QK1 the 28 left were read by hand (wrappers whose callers pass matching formats, a debug print of a finished
   text, our pc/ code). Exit 1 on a SHORT; tools/full_check.sh runs it.
2. **Arity:** `tools/port/abi_check.py --drafts --fnptr` (full_check runs it): ARGS-FEWER (a call passes fewer
   arguments than the definition reads) and RET-USED (a void definition's result used) must stay 0. It does not see
   C library names (`libc`, `dropped`): a unit's own `extern "C" char* strstr(char* str);` passes one argument to the
   host's two-argument strstr. Look for local declarations of C library functions with fewer parameters than the
   host's (QK1 found the two cBXString ones this way).
3. **Comments:** the decomp records these as it matches them. `grep -rnE 'in \$a[0-3]|\$v0 (still )?holds|left in
   \$|untouched in (its|the) register|returns no value' src include`, then check that the C passes the value or that
   nothing reads it.
4. **Symptoms:** a host crash or garbage text where the PS2 is fine, in a function whose C looks complete: check the
   calls just before the fault against their callees' definitions.

## Verification (QK1)

Fork 94acd3e7 plus QK1:

- **PS2:** elf_check: the asm build's checksum OK, the hybrid build (every matched function from our C, the hook
  lines included) byte-identical to retail.
- **Windows, online trick events** (tools/online/hub_check.sh `--showoff L`: you, a hidden partner and the race's
  server; races 1 and 2): the hook logs the title in every process that builds the screen, and it is the game text's
  "<location> - <event>": `--showoff 8` "Crow's Nest - Big Air" (profile default), `--showoff 11` "The Junction -
  Super Pipe" and `--showoff 5` "R&B - Slopestyle" (profile pc). The event names are the disc text's kT_cmnBigAirCaps,
  kT_cmnPipeCaps and kT_cmnSlopeCaps, which the PS2's `$a3` held. Race 2 (Race Again) shows no pre-event screen.
- **The crash itself was not reproduced here:** the base exe (94acd3e7) ran `--showoff 5` and `8` (default) and `11`
  (pc) without a fault; what the second `%s` read depends on the stack's leftovers, which round OL1b's runs had
  differently. hub_check's two FAILs on these runs (the countdown's points line, "no local row") are the same on the
  base: its Showoff expectations, not this fix.
- One `--showoff 11` (pc) run of the QK1 exe ended with a heap-corruption report (0xC0000374) in
  `cGfxPaceBackend::copyTick`'s array growth (host/gfx, the uncapped-fps pacer), after race 2 was under way. The hook
  writes only the title's stack buffer; the base's one pc run did not show it; reported, not investigated here.
- **Offline:** the descriptor (lockstep) races do not open the pre-event screen (Big Air, Super Pipe at 2 humans):
  their state hashes are identical to the base's, tick by tick (2,585 ticks).
- **Gates:** classic -O0 and -O2 (pinned LLVM) identical to the reference (3,000 race ticks); trap_check 0;
  odr_check 4 (the baseline's 4); override_check 0 findings; abi_check (`--drafts`), pun_check and cc_check counts
  the base's; layout_check OK; fmt_check: the base 1 SHORT (this site), QK1 0 SHORT and 1 HOOKED.
