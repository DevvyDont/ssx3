// pc/hooks.cpp: the PC_HOOK dispatcher (include/pc_hook.h, pc/README.md). Host build only; never compiled by the PS2
// build.
//
// One function per registered hook: PcHook_<name>, with the signature of its PC_HOOK_DECL. Each one runs the pc/
// features that use the hook and are enabled (their setting, the game mode); with none enabled it returns at once and
// the game goes on as on the PS2 ("classic"). Adding a hook:
//   1. a row in pc/hooks.tsv: name, src site (file:function), purpose, setting;
//   2. PC_HOOK_DECL(name, (params)); in include/pc_hook.h's registry;
//   3. its definition here (extern "C" through the declaration);
//   4. PC_HOOK(name, args); at the site in src/. The PS2 objects stay identical (tools/full_check.sh).
// tools/port/override_check.py checks that the four agree.
#define HOST 1
#include "pc_hook.h"

// (no hooks yet)
