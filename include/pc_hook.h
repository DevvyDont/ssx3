/**
 * @file pc_hook.h
 * @brief PC_HOOK: named hook points in the decomp (src/) for the PC port's pc/ layer (pc/README.md).
 *
 * `PC_HOOK(name, args...);` marks a place where a PC-only feature may act.
 *  - The PS2 build (HOST not defined): `((void)0)`. The arguments are dropped unevaluated, so the unit compiles to the
 *    same object as without the hook (tools/full_check.sh: objdiff, elf_check byte-identical).
 *  - The host build (-DHOST): a call `PcHook_<name>(args...)` into pc/hooks.cpp, the dispatcher, which runs the
 *    features enabled for that hook (a setting, a game mode) and otherwise nothing: "classic", the PS2's behaviour.
 *
 * The contract (tools/port/override_check.py checks 2 and 3):
 *  1. A statement: `PC_HOOK(name, a, b);`. It has no value; a hook that needs to change a value takes its address.
 *  2. No side effects in the arguments (`++`, `--`, assignments, calls that change state): the PS2 never evaluates
 *     them, so they would make the two builds behave differently. Pass variables, addresses, constants, `this`.
 *  3. Every hook is registered: one PC_HOOK_DECL line below (its C signature), its PcHook_<name> definition in
 *     pc/hooks.cpp, and a row in pc/hooks.tsv (name, src site, purpose, setting).
 *  4. With nothing enabled, a hook leaves the game's state as it found it: the classic determinism gate
 *     (tools/port/classic_check.sh) compares a scripted race tick by tick.
 * Arguments are spelled for both builds (the PS2 preprocessor drops them, but they must still mean the same thing);
 * pointer parameters use incomplete `struct` types declared here, so the header needs no game header.
 */
#ifndef PC_HOOK_H
#define PC_HOOK_H

#ifdef HOST

#ifdef __cplusplus
#define PC_HOOK_DECL(name, params) extern "C" void PcHook_##name params
#else
#define PC_HOOK_DECL(name, params) extern void PcHook_##name params
#endif
#define PC_HOOK(name, ...) PcHook_##name(__VA_ARGS__)

/* ---- the registry: one PC_HOOK_DECL per row of pc/hooks.tsv, e.g. ----------------------------------------------
 * struct cRider;
 * PC_HOOK_DECL(race_tick, (struct cRider* rider, int tick));
 * (none yet) */

#else /* the PS2 build */

#define PC_HOOK(name, ...) ((void)0)

#endif /* HOST */

#endif /* PC_HOOK_H */
