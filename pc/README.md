# pc/: PC-only features

Online play, more in-depth options and other features the PS2 game never had live here. Every one is reachable only
behind a setting or a game mode. **Classic**, the PS2's behaviour, is always available, and it is what you get with
every pc/ feature off.

## The layers of the fork

- `src/`, `include/`: the matching decomp. The PS2 build stays byte-identical forever. PC concessions are
  portability only (layout dual forms, `#ifdef HOST` fixes), never behaviour.
- `host/`: the platform layer (renderer, input, audio, saves, settings, pacer): it does what the PS2 hardware and
  SDK did, the way the game expects. `host/drafts/` holds the C of the functions src/ still keeps as asm (host build
  only; its README).
- `pc/`: PC-only features and behaviour changes. Each is behind a setting or a game mode; off = classic.

The PS2 build never compiles `host/` or `pc/`. The host build (tools/port/host_build.py, both targets) compiles
`pc/*.c` / `*.cpp` with host/'s flags, as platform objects (`pc_<path>.o`).

## How pc/ changes behaviour, in order of preference

1. **The game's own seams.** New code at the game's factories, state tables and script hooks, as host/ does for
   the platform (a factory that builds a PC class, a new state in a state table, a script command). No change to
   src/.
2. **Named hook points in src/.** `PC_HOOK(name, args...);` (include/pc_hook.h). On the PS2 it is `((void)0)`, and
   the objects stay byte-identical (tools/full_check.sh proves it). On the PC it calls `PcHook_<name>(args...)` in
   pc/hooks.cpp, the dispatcher. The arguments must have no side effects, since the PS2 never evaluates them. Every
   hook is listed in one registry, pc/hooks.tsv (name, src site, purpose, setting). Its `PC_HOOK_DECL` goes in
   include/pc_hook.h and its definition in pc/hooks.cpp. pc/hooks.cpp's header has the steps. Where a PC feature
   may take over from the PS2 code, the expression form `if (PC_HOOK_HANDLED(name, args...)) ...` is the literal 0
   on the PS2 (the branch folds away) and `PcHook_<name>(args...) != 0` on the PC; its hook is declared with
   `PC_HOOK_DECL_INT` and returns int (round P1: Game Options' entry "7", pc/options.cpp). The same form fixes the
   retail calls that relied on a register the call left set (round QK1, pc/quirks.cpp, notes/port/QUIRKS.md): the
   `quirk_` hooks make the call with the value the PS2 passed, always, classic included.
3. **Whole-function overrides.** host/replaced_functions.txt lists the function, and a pc/ (or host/) definition
   replaces the game's at link time (host_build weakens the game's). Each row carries a hash of the decomp's
   original (tools/port/override_check.py; its docstring says what is hashed). When the original changes (a better
   draft, a match, a readability round), the gate fails until the override is re-reviewed against the new original
   and `override_check.py --update` accepts it.

## Settings and save data

- **Settings:** keys in the PC port's `settings.ini` (host/plat/settings.c, `PlatSetting` / `PlatSettingInt`,
  `SSX3_<KEY>` environment overrides), one prefix per feature (`online_...`), documented in
  notes/port/SETTINGS.md. A feature's default is off (classic) unless the user decides otherwise (round M2's
  `ps2_30fps_lock` defaults to off, the lock lifted, at the user's request).
- **Classic, the master switch** (round M2): `classic = 1` (`SSX3_CLASSIC=1`) puts every pc/ feature at its classic
  value, whatever its own key says. **Every pc/ feature that changes the game must honour it:** read its setting
  through `PcSettingOr(key, classicValue)` (pc/classic.h), never `PlatSetting` directly. The classic gate sets it, so
  a feature whose default is not classic needs no change to the gate. Exempt: display-only features with no effect
  on the game, which stay as set (the performance overlay and the other display rows of Graphics Options,
  pc/graphicsoptions.cpp: the menu only sets them; the features read them as they decide).
- **Save data:** PC-only data goes in its own file in the save folder (`%APPDATA%\SSX3` on Windows, `SSX3_SAVE_DIR`
  when set): `pc/<feature>.*`. The game's own saves (the `mc0` folder memory card, notes/port/SAVE.md) keep the
  PS2 format and never hold pc/ data.

## Gates (tools/full_check.sh)

- `override_check`: the overrides' originals are unchanged, and the hook registry agrees with include/pc_hook.h,
  pc/hooks.cpp and the `PC_HOOK` uses in src/.
- `classic_check`: classic determinism. A scripted race on the Linux host, with the clock fixed and `SSX3_CLASSIC=1`,
  must log the same rider positions at every tick as the reference. It runs in lockstep time (`SSX3_LOCKSTEP`,
  host/plat/eekernel.c), so the race is the same under any CPU load.
- The PS2 checks (objdiff, elf_check): a hook placed in src/ changes no object.
