<!-- Published copy of the working note port/VTABLES_HOST.md (privacy-scrubbed and regenerated): do not edit it here. -->

# The retail vtables on the host: inventory and plan (2026-12-01)

Recon and design only: nothing in the fork changed. Fork HEAD 7cf36bce (bind_b). Scope: every hand access to a
g++ 2.95 vtable that is left after the vcall1 / vcall2 / flat / poly / ebase rounds, and what the host build
(clang, i386, vtable option (a) of PLATFORM.md) does with each one, while the PS2 build stays byte-identical.

Tools (scratch, not committed): `$S/vtab/`
- `scan.py OUT` parses every unit that uses a token with libclang (the scorer's view: mipsel, `-DSKIP_ASM`) and
  writes `occ.jsonl` (every `VPTR_OF` / `VPTR_AT` / `sVEntry` / `vthis` token and every `X_vtbl` reference,
  asm-label aliases included, classified) and `calls.jsonl` (every hand virtual call, with slot, class, method and
  trap flags). About 60 s for 472 files.
- `report.py all` prints the tables below and writes `all/calls.tsv`, `all/stores.tsv`, `all/units.tsv`,
  `all/vtbl_refs.tsv`, `all/unit_table.txt`; `stages.py all` computes the link effect of the round plan.
- `undef_a.txt`: the 248 retail vtable names that the latest host link misses (drafts10/b3 undefined.tsv, group a).

## 0. Summary

- The four tokens appear 1,422 times in code (comments excluded) in 129 files. They form **405 hand virtual calls**
  (category i), **366 vptr stores** in 184 functions (ii), **no vptr comparisons** (iii), 6 other reads (iv) and
  31 other uses (v). Another **174 raw references** to retail vtables bypass the macros (flat `mVtbl` members,
  `*(void***)p = X_vtbl`, vtables passed to helpers or copied and patched).
- **Link:** hand calls never name a vtable: they read the object's vptr. The 248 undefined names come only from
  stores, raw references and 721 `_vt$X = X_vtbl` equates (9 names are equate-only).
- **Calls:** 30 of the 405 match no trap pattern (10 with no risk flag either). The rest are traps: 208 have an
  argument holding a call (127 are locale `getStringByHash(GetHashValue32(..))`), 67 go through 9 unit macros,
  97 have no fixed slot, and 39 have an untyped object.
- **Recommendation:** add a compiler-keyed switch `RETAIL_VTABLES` in vtable.h (1 under g++ 2.95, 0 under clang,
  like `EE_INLINE_ASM`). Keep each trap's hand form under `#if RETAIL_VTABLES`, and put the real C++ (a virtual
  call, a member ctor / dtor, `new (p) T`, a `static_cast`) under `#else`. Close every such `#if` with
  `#endif /* RETAIL_VTABLES */`. The PS2 compiler sees today's text, so the PS2 build is identical by
  construction. The scorer and the host see the real C++.

**Status 2026-12-02 (end of vh4):** vh0-vh4 landed (fork 6da7fd61 .. 17fbb258; STATE:
tools/.harness/flat/STATE_vh.txt). 962 dual-form sites; the host references no retail vtable label (248 -> 0);
ctor_ret_check 0 used / 0 args; hand virtual calls 405 -> 4; host calls through unit view classes (vslot_check
--views) 320 -> 0; vslot_check 910 PASS, 0 FAIL, 19 UNRESOLVED, 33 declaration-only; class mode 1 mismatch
(cRiderVbB0_hpc scaffolding), 0 undeclared overrides, 0 host-visible virtual-base ctor labels.
- The 4 hand calls left: debugfe's DTOR_ARR x3 (cDebugLobbyScreen's menus are char* sub-objects in the class
  model: type them, then `~cDebugLobbyScreen()` in the #else) and particle's list_deleteAll (the node class is
  unknown; its callers are still asm).
- The 19 UNRESOLVED: declaration dual forms whose call is shared (feasyncfile x5; tool: check the shared call
  against both sides' types), dual forms with no virtual call (cameratriggerfactory x3, cameratriggerman,
  worldsphtree), constructor / class-model cases (loadscreens.h cLoadScreen, the festateloadhint and ssxappdtor C
  ctor wrappers, ssxappdtor onWidgetEvent, all_in_one_main cFECustom1's asm-label vtable alias, uivector
  gUISoundNull), and class-model gaps (railmodifier x2 cRigidBody, festatecharsetup cFEStateRiderDetail).
- The 33 declaration-only: 30 virtual-base ctor labels kept PS2-only (by design) and 3 member-type dual forms.
Left: vh5 (§5).

## 1. Inventory

### Tokens by category (code only; libclang tokens, so comments are excluded)

| Token | (i) call | (ii) store | (iii) compare | (iv) other read | (v) other | Code | Raw grep |
|---|---:|---:|---:|---:|---:|---:|---:|
| `VPTR_OF` | 266 | 320 | 0 | 6 | 10 | 602 | 608 |
| `VPTR_AT` | 29 | 46 | 0 | 0 | 16 | 91 | 97 |
| `sVEntry` | 391 | 0 | 0 | 3 | 33 | 427 | 587 |
| `vthis` | 297 | 0 | 0 | 0 | 5 | 302 | 304 |

- **`sVEntry` (v):** type declarations outside functions (slot structs, typedefs, vtable.h). 160 `sVEntry` mentions
  are in comments.
- **`VPTR_*` (v):**
  - vtable.h's own definitions (5);
  - 3 unit macro definitions in festateoptions;
  - **23 address-of uses** `&VPTR_..(..)`:
    - 14 compute the cBeing base of a cRider (`&VPTR_AT(rider, sizeof(cRiderState))`);
    - 7 are the BE `getThis` singletons (`*(void**)&VPTR_OF(cBEInterface, mem) = vt`, part of an inline
      construction);
    - 2 are graphics-manager slot addresses in debugfe / fereal gainFocus.

### (i) Hand virtual calls: 405 sites

Detection: every call whose callee reads a slot's `fn` (directly, through a saved `&vt[k].fn`, through a raw byte
offset off a vt local), or whose first argument is `vthis(..)` / `obj + vt[k].delta` (directly or through a local).
The method at slot k is resolved from the object's static class, or from the `VPTR_OF` root class when the object is
untyped (hcscan.py's slot rule: declaration order, overrides in place).

| First blocking reason | Sites | Trap (NOTES_POLY / STATE_vcall1-2) |
|---|---:|---|
| argument holds a call | 175 | `vt + 8k` kept live across the call; retail reloads vt (vcall1, flat2c) |
| unit macro | 67 | `Loc_5098` 22, `VCALL_K1D8700` 17, `VCALLV_ECB0` 8, `CALL1_AE68` 8, 5 more |
| no class / method | 32 | object typed by a unit view or a flat class (cSSXScriptEngine `mVtbl`) |
| variable / unknown slot | 28 | generic helpers `vt[slot]`, entry pointers `e->fn(vthis(s, *e))` |
| saved entry / pre-read delta | 21 | `&vt[k].fn` or `vthis(obj, delta)` read early (ssxapp setLanguage) |
| known kept | 18 | tried and kept: ClipBoundBox, GetNetMatrix, AddTexture, cAnimNode base calls |
| return kind differs | 14 | int hand slot over a void / bool virtual: $2 / $3 swap, `xori` (submit) |
| FAKEMATCH block | 11 | frozen (7 functions: cGame_load, cRider_checkTrackPathEvents, ...) |
| named slot | 4 | `->dtor.fn` view structs (all_in_one_main menu deletes) |
| sub-object / MI | 3 | base sub-object or MI class: devirtualized or `$2/$3` swap (vcall2) |
| conditional argument | 2 | `?:` in an argument (menu drawBox, setStatic) |
| **none (convertible)** | **30** | 10 risk-free; 18 pre-compute `this`, 2 by-value returns, 1 loop |

Counted by any reason (a site can have several): argument call 208, no fixed slot 97, macro 67, saved 54, kept 52,
no class 39, return 21, sub-object 19, FAKEMATCH 11. Top methods: cFELocale::getStringByHash 127,
cPS2GraphicsMan::ClipBoundBox 14, cFEPopupConfirm::setButtonText 9, cMusicSys async hooks 8,
cBEInterface::submit 5.

### (ii) Vptr stores: 366 macro stores in 184 functions, plus 114 raw stores

Enclosing function: stores / functions.
- **Free-function dtor** (`cX__cX`): 136 / 67. Mostly retail's out-of-line copies of inline dtors (poly trap 2) and
  the trap-1 dtors.
- **Free-function ctor** (`cX_cX`): 78 / 53. Out-of-line copies of inline ctors, and ctors whose real form changed
  the code.
- **Member written as a ctor** (`cX::cX1()` methods): 38 / 32. They build `this` by hand
  (cFEStateRewardGallery*, AccountDetailsMenu1, ...).
- **Other member function:** 23 / 13. Inline construction of another object (cCamera::init, LobbyMan events,
  cRealFE::load).
- **Other free function:** 85 / 16. Factories: cOVStateManager_triggerOverlay / addPDATemplate / triggerPopup
  (71 stores in ovtemplatedialog), BE getThis, festateloadscreen newScreen*.
- **Member ctor** (`cX::cX`): 6 / 3. A real ctor that stores a member's or a base's vptr by hand.

- **FAKEMATCH:** 3 stores sit in FAKEMATCH blocks (BuddyMan_onrosterupdate, cAnimComboNode_cAnimComboNode1).
- **Raw references** (named `X_vtbl` or an `__asm__("X_vtbl")` alias, not through the macros): 174 in 79 functions
  and 33 units:
  - 114 stores through flat views (`self->mVtbl =`, `*(void***)(p + 4) =`, `n->vtbl =`);
  - 41 vtables passed as arguments (gamemode `sGMMode_*(cGM*Handler_vtbl)` 19, cameratriggerfactory 14,
    gamerender `Init_22E968(.., cGFPreEventState_vtbl, ..)`);
  - 19 vtables copied by value and patched: the construction vtables of the virtual-base sound classes
    (cMusicSys, cSpeechSys, cSSXAudio, cController, cMonitor: `sSndVtbl7 v = X_cBankManager_vtbl_v;
    v.e[1].delta += d`).
  - 18 of the 174 are in FAKEMATCH blocks: cGame_load, LobbyMan_onauthentication, cDynamicSprayFX ctor,
    cMonitor ctor.

### (iii) Comparisons and type tests: none

No vptr is compared with `==` / `!=` anywhere, through the macros or raw. The game's type tests use its own type
fields (`mOVID`, `getType()` virtuals). Nothing to port.

### (iv) Other reads: 6

4 dead `vt` locals left by earlier conversions (fememcardcallbacks: callbackConfirmSaveFailed / FileCorrupt /
SaveTooBig / NoFreeBlocks), aifwddiff `bxSphereTree::drawLeaves` (a vtable local feeding a `vt->fn(thisp, ..)` call),
asyncsys `OnCurAsyncMainMemAlloc` (indexed slot read for a later call). The last two belong to (i).

### Per unit (top 30 of 133; all in `all/unit_table.txt`)

Columns: tokens (4 kinds) | hand calls | convertible | macro stores | raw refs | address-of / other.

| Unit | Tok | Calls | Conv | Stores | Raw | Other |
|---|---:|---:|---:|---:|---:|---:|
| fe/fememcardcallbacks.cpp | 220 | 69 | 8 | 0 | 0 | 4 |
| fe/feasyncfile.cpp | 147 | 44 | 2 | 3 | 0 | 0 |
| fe/ovtemplatedialog.cpp | 71 | 0 | 0 | 71 | 0 | 0 |
| fe/fepopupmisc.cpp | 42 | 8 | 0 | 10 | 1 | 0 |
| sound/asyncsys.cpp | 40 | 10 | 0 | 0 | 0 | 1 |
| ui/uivector.cpp | 34 | 0 | 0 | 34 | 5 | 0 |
| sound/ssxAudio.cpp | 10 | 1 | 0 | 7 | 28 | 1 |
| fe/festateoptions.cpp | 30 | 15 | 0 | 1 | 6 | 0 |
| camera/trigger/cameratriggerfactory.cpp | 18 | 4 | 0 | 2 | 14 | 0 |
| ui/uiscreen.cpp | 32 | 3 | 0 | 24 | 0 | 0 |
| fe/fememcard.cpp | 30 | 13 | 0 | 0 | 0 | 0 |
| sound/bankmonitor.cpp | 15 | 0 | 0 | 15 | 14 | 0 |
| main/all_in_one_main.cpp | 24 | 4 | 0 | 12 | 2 | 0 |
| intersect/worldsphtree.cpp | 25 | 9 | 0 | 0 | 0 | 0 |
| ai/rider.cpp | 24 | 7 | 1 | 6 | 0 | 1 |
| dirtysock/tagsunk.cpp | 16 | 1 | 0 | 14 | 8 | 0 |
| fe/debugfe.cpp | 21 | 9 | 4 | 2 | 3 | 1 |
| main/gamemode.cpp | 5 | 1 | 0 | 0 | 19 | 2 |
| movie/movieplayer.cpp | 23 | 7 | 0 | 0 | 1 | 0 |
| object/railmodifier.cpp | 20 | 2 | 2 | 12 | 4 | 0 |
| fe/ovstatepause.cpp | 23 | 9 | 0 | 0 | 0 | 0 |
| fe/messagecenter.cpp | 20 | 5 | 0 | 0 | 0 | 0 |
| main/streampause.cpp | 18 | 0 | 0 | 18 | 1 | 0 |
| main/ssxapp.cpp | 18 | 6 | 0 | 1 | 0 | 0 |
| scripter/datamanager.cpp | 9 | 2 | 0 | 4 | 8 | 0 |
| fe/all_in_one_fe.cpp | 16 | 0 | 0 | 14 | 0 | 2 |
| fe/festatelodge.cpp | 16 | 4 | 0 | 0 | 0 | 0 |
| main/ssxappdtor.cpp | 12 | 3 | 0 | 7 | 4 | 0 |
| sound/bankmanager.cpp | 16 | 8 | 0 | 0 | 0 | 0 |
| sound/streamsys.cpp | 9 | 0 | 0 | 9 | 7 | 0 |

### The 248 undefined names by what references them

155 only through macro stores, 31 only raw stores, 26 only raw arguments, 27 by a mix, 9 only through `_vt$` equates
(cFECustom, online_AcctLockedEvent and the 7 sound secondary tables `cMusicSys_cBankManager_vtbl` ...).

## 2. Hand calls: convertible or trap

Classification by pattern only, no builds. The previous rounds already swept most units with hctry.py, and these
leftovers failed there or were never tried, so expect a low hit rate.

**Convertible by pattern (30):**
- **No risk flag (10):**
  - rider RenderShadow SetShadowCharMatrices;
  - debugfe render SetViewportOrthographic / SetView1 / DrawFrame;
  - festatecharequipdetail setVisible;
  - memstd AddTexture1;
  - deadfadenode RenderModel;
  - avalanche RenderLineStrip;
  - lensfx SunType;
  - railmodifier cAnimNode_getAnimMat updateRootTransform (it may be a cAnimNode base-subobject call, which vcall1
    kept).
- **Risk flags (20):**
  - 18 pass a pre-computed `this` local, which is the call-order trap when the argument was computed after it:
    fememcardcallbacks setButtonText x8, feasyncfile setColour x2, flagset / flexbridgenode ClipBoundBox x3,
    ovstatehud getStringByHash x2, beintoption getStringByHash, debugfe SetScreenClearColour,
    railmodifier makeAnimMats;
  - 2 by-value returns used as arguments (deadfadenode GetNetMatrix, lensfx GetTexel).

**Traps (375):** the table in section 1.

- **NOTES_POLY trap → scanner rule:**
  - argument call / conditional (vcall1, flat2c, menu) → `argcall` / `argcond`;
  - int-vs-void / bool slot (flat2c, vcall2 ClipBoundBox) → `ret`;
  - `&pfn` saved (vcall1 ssxapp) → `saved`;
  - base sub-object, embedded member, MI (vcall1 / vcall2, poly14) → `subobj/mi`;
  - FAKEMATCH (vcall1) → `fakematch`;
  - by-value into an existing variable (vcall1 / 2) → `byvalue`.
- **Not detectable by pattern:** loop rotation (cAppMan_mainLoop), frame-slot reordering (wscriptmission getSize),
  float-argument order (checkTrackPathEvents). These show up only in a gate, so the convertible set is an upper
  bound.

## 3. Host strategy

### The switch

- **The macro:** `#define RETAIL_VTABLES` in include/vtable.h, keyed on the compiler like `EE_INLINE_ASM`:
  ```cpp
  #if defined(__GNUC__) && __GNUC__ < 3 && !defined(__clang__)
  #define RETAIL_VTABLES 1
  #else
  #define RETAIL_VTABLES 0
  #endif
  ```
  It reads "the build uses g++ 2.95's own vtables".
- **Why not `#ifdef HOST`:**
  - The scorer parses with `-DSKIP_ASM` and no `-DHOST` (readability.py CLANG_ARGS), so it would score the hand form
    and never parse the real C++.
  - Keyed on the compiler, the scorer reads the `#else` branch, as it already does for `EE_INLINE_ASM`.
  - host_compile.py also compiles the `#else` branch.
- **Why not `EE_INLINE_ASM` itself:**
  - tools/port/vu0_equiv.py treats every `#if EE_INLINE_ASM` site as asm to emulate.
  - The hand forms are C, not asm, and they need their own audit trail.
- **Tool changes (workspace, one small round):**
  - readability.py `EE_IF` / `blank_ps2_asm_side` must also blank `#if RETAIL_VTABLES` PS2 sides. The hex scan
    reads inactive text, and hand forms carry offsets: `VPTR_AT(x, 0x90)`, `(char*)vtbl + 0x9C`.
  - block_check.py already demands the labelled `#endif /* RETAIL_VTABLES */`.
  - full_check's vtable-symbol step is unchanged, because the PS2 objects do not change.
  - **New `tools/port/vslot_check.py`:** for each `#else` real call, assert that the method's g++ 2.95 slot equals
    the hand slot k. Use the scanner's declaration-order resolution, cross-checked against the retail vtable's
    function at slot k (asm data / slot_names.py). This is the only check of the host side's meaning: byte
    identity cannot see it.

### (i) Hand calls

- **Convertible (30):** a vcall round with hctry.py, one site at a time. Real calls on both builds (no `#if`).
- **Traps (375): statement-level host branch:**
  ```cpp
  #if RETAIL_VTABLES
      sVEntry<void*(void*, int)>* vt = (sVEntry<void*(void*, int)>*)VPTR_OF(cUILocaleInterface, loc);
      text = vt[4].fn(vthis(loc, vt[4]), GetHashValue32(key));
  #else
      text = loc->getStringByHash(GetHashValue32(key));
  #endif /* RETAIL_VTABLES */
  ```
- **Unit macros (67 sites, 9 definitions):**
  - Branch the macro definition, not the uses: `Loc_5098(k)` → `#else` `locale->getStringByHash(GetHashValue32(k))`.
    That is 9 edits.
  - The scorer does not look inside macro bodies, so readability is unchanged.
- **Locale lookups (127):** one shared helper would be the readable choice, but a helper call moves the slot load
  (the argument-call trap). So keep per-site branches, or the unit macros where they exist.
- **No fixed slot (97):**
  - The generic `vt[slot]` helpers (appman, fepopup, fereal, gamemode, movenode, debugfe dtor arrays) get `#else`
    bodies that switch on the slot to real calls, or take a pointer to member at their callers.
  - Entry-pointer walkers (animsequencer, modifierblock, instanceman `ownerSlot`) become real calls on the object's
    real class.
- **No class (39):** retype the object first (retire the view: a flat round), then branch. Calls on flat classes
  that still use an `mVtbl` member (cSSXScriptEngine, the scripter) wait for those classes to become real.
- **FAKEMATCH (11):** the branch is a pure insertion around the device. This is like the 2026-12-01 standing rule
  for `EE_INLINE_ASM` wraps, but that rule names asm. **Ask the user** to extend it to `RETAIL_VTABLES` wraps
  (`--allow-fm SYM`, 0 PS2 lines removed, the device verbatim under `#if`).
- **Readability:** the scorer then reads real calls. The "types" criterion gains where the hand form had per-site
  slot views (`sVE_C830`, `sLocVEntry_241710`) or `(char*)obj + vt[k].delta`. Expect no loss, but gate it: an
  `#else` that adds a cast or a view loses points.
- **Gates:**
  - full_check PASS with identical objects, by construction;
  - block_check (labelled `#endif`);
  - fm_audit (`--allow-fm` for the 7 FAKEMATCH functions);
  - long lines;
  - vslot_check;
  - host_compile on the touched units.

### (ii) Vptr stores and the constructors around them

On the host a retail vptr store is wrong twice: the name is undefined, and `VPTR_OF(Root, p)` writes at the retail
offset, which on the host is a data member (clang's vptr is at 0). Every store needs a host form. The strategy
depends on the kind of function.

By kind of function, the host `#else`:
- **Out-of-line copy of an inline ctor / dtor** (poly trap 2: cPadDevice__cPadDevice, cStreamPause__cStreamPause,
  ...).
  - Host `#else`: `new (self) cX(args); return self;` for a ctor; `self->cX::~cX();` then, if `flags & 1`,
    `::operator delete(self)` for a dtor.
  - The real inline member already exists, so this is a one-line whole-body branch.
- **A class whose ctor / dtor exists only as C** (trap 1: the cUIState / cUIGroup / cUIMenu / cUITextScroll /
  cUIScreen / cList dtors; free ctors whose real form changed the code).
  - Host `#else`: the member definition (`cUIState::~cUIState() { same teardown, no vptr stores }`), plus a
    by-name wrapper for C callers.
  - That gives clang the key function, so it emits the vtable. These are HOST_LINK's "defined as a free function"
    classes among its 41, so coordinate with the bind rounds, which own the labels.
- **A member method written as a ctor** (`cX::cX1()`, 32 functions).
  - Host: a real ctor under `#if !RETAIL_VTABLES`; the method's `#else` is `new (this) cX(...)`.
- **Inline construction in a factory or another function** (29 functions, 108 stores: ovtemplatedialog 71,
  LobbyMan events, BE getThis, newScreen*, cCamera::init, cRealFE::load).
  - Host `#else`: `new (mem) cX(args)` in place of the alloc + base-ctor call + vptr store sequence.
  - Each class needs a real ctor first: the previous kind's host-only ctor where there is none. ovtemplatedialog
    alone builds 22 overlay types.
- **Dtor-side stores** (a base's vtable stored before running that base's dtor body).
  - Host: dropped. C++ resets the vptr itself when the real dtor chain runs.
- **Raw flat-view stores (114) and vtables passed as arguments (41).**
  - The same treatment, once the class is real: `self->mVtbl = X_vtbl` needs `X` to be polymorphic.
  - gamemode's `sGMMode_*(vtbl)` and cameratriggerfactory pass a vtable to pick the type; their `#else` is
    `new (p) cX`.
- **Construction vtables copied and patched:** the 19 raw copies, plus the `sVTable` users in vtable.h (the
  cGroundMotion, cHandplantMotion, cWipeoutControl, cWipeoutMotion and cPlayer ctors) and the 5 sound classes.
  - Host: a whole-body branch with the real ctor; clang builds the construction vtables and VTTs for virtual bases
    itself. This is the most effort.
- **C units** (seg_32F020.c: RCMP_CODEC__CODEC, RCMP_RCMP_SYSTEM__RCMP_SYSTEM; 2 `.c` files).
  - Host `#else`: a call to an `extern "C"` host helper defined in a .cpp, which does the `new` / delete. C cannot
    construct a C++ class.

- **Why not a vptr-only tag ctor** (`new (p) cX(HostVptrTag())` replacing just the store, with the body kept):
  - It needs a tag ctor on every class in the chain.
  - It re-runs the default ctors of every member that has one (cList, cBXString members), which clobbers what the
    hand body stored before it.
  - It is correct only for classes with trivially constructible members, so it is not a general rule.
- **Why not writing clang's vtable address directly** (`_ZTV2cX + 8`): this is Itanium-ABI hackery, needs every
  secondary vptr of the MI classes, and breaks on an MSVC target.
- **Readability:**
  - Whole-body branches put a real member ctor / dtor or a `new` expression in front of the scorer. The "function"
    criterion gains (a member definition instead of `extern "C" f(cX* self)`) and so does "types".
  - The doc comment stays above the INCLUDE_ASM block, unchanged.
  - Cost: the logic is duplicated (the PS2 C body and the host C++ body).
  - Mitigation: in the out-of-line-copy cases the host side is one line.
  - Keep both sides in the same order, so a later fix lands in both.
- **Gates:**
  - Same as (i). defs_check lists the host-only member definitions as new names, which is fine.
  - The PS2 vt.txt (vtable / typeinfo symbols per object) does not change.
  - Host-side meaning: host_compile, plus a host smoke test per class once the link closes (step 2 of PLATFORM.md).

### (iii) Comparisons

None exist. If one is added later, use a virtual `getType()` or `dynamic_cast` (the host builds with RTTI; g++ 2.95's
`__tf` / `__ti` nodes are dropped).

### (iv) Other reads

- The 4 dead `vt` locals: delete them on both builds (a dead load; gate it).
- The other 2 are part of their units' (i) branches.

### (v) Address-of and declarations

- **cRider's cBeing base (14 sites, 2 in FAKEMATCH cDangerMan_Update):** one inline helper in ai/rider.h:
  ```cpp
  inline cBeing* BeingOf(cRider* r)
  {
  #if RETAIL_VTABLES
      return (cBeing*)&VPTR_AT(r, sizeof(cRiderState));
  #else
      return static_cast<cBeing*>(r);
  #endif /* RETAIL_VTABLES */
  }
  ```
  - A bare `static_cast` on the PS2 adds a null test (poly14: a non-`this` pointer converted to a base at a nonzero
    offset tests for 0). The helper keeps the PS2 expression.
  - The helper must be gated: vtable.h notes that an inline accessor can move a load. Fall back to per-site
    branches where it does.
- **BE getThis (7):** factory rows (`new (mem) cBEXInterface`).
- **Declarations** (`extern void* X_vtbl[]`, `__asm__("X_vtbl")` aliases): harmless on the host once nothing uses them.
  Delete them with their last use.
- **The 721 equates** `__asm__("_vt$X = X_vtbl")`:
  - Under clang they still create the undefined `X_vtbl` (9 names have no other reference).
  - Wrap them in one macro, `RETAIL_VTABLE_ALIAS("_vt$7cSSXApp", "cSSXApp_vtbl")`, that expands to nothing under
    clang. It is a mechanical header round, and the PS2 assembler sees the same text.

### Options compared

- **`#ifdef HOST` branches:** PS2 identity by construction, but the scorer sees the hand form and the real C++ is
  never scored. **No.**
- **`#if RETAIL_VTABLES` branches** (compiler-keyed): PS2 identity by construction; the scorer and the host both
  see the real C++. **Recommended.**
- **A `VCALL(obj, cls, method, k, args)` macro:** identity has to be gated per site, and a macro cannot express a
  saved `&fn`, a pre-read delta or the `thisp` order. The scorer sees a macro. Use it only inside the existing
  unit macros.
- **Host shim tables** (g++-layout tables of thunks per root class): no edits, but the scorer sees the hand form,
  dispatch is wrong for slots that only a derived class declares, and the 2.95 layout lives on. **No.**
- **Real calls everywhere** (option (a) finished for real): identical only for the 30 convertible sites. It is the
  target wherever the gate allows.

## 4. The 22 layout-differing data objects (HOSTDATA.md)

- **The 18 debug menus** (`__AvalancheMenu` ..). Stage vh5.
  - **Today:** their ctors are **already real members**: `cAvalancheMenu::cAvalancheMenu()` carries the
    `cAvalancheMenu_cAvalancheMenu` label. `__sti__visualeffectsmenu_cpp` / `__sti__aivisualeffectsmenu_cpp` call
    them as `extern "C"` on a `char[]`.
  - **Host:** storage of `sizeof(T)`, aligned. `#else` `new (__AvalancheMenu) cAvalancheMenu` (safe under thiscall
    on Windows); the dtor becomes `->~cX()`.
  - No vptr work is needed: HOSTDATA's "retail vptr stored at run time" is stale for these 18.
- **`D_004C9428`** (cSSXApp, 288 B). Stage vh1.
  - **Today:** `cSSXApp_cSSXApp` is a free ctor (`VPTR_OF(cAppMan, ..) = cSSXApp_vtbl`). streampause destroys it
    through the `sSSXApp_2EB8` view.
  - **Host:** storage of the host size, and a real cSSXApp ctor on the host (the "C-only class" kind in section 3).
    Then `new (D_004C9428) cSSXApp`.
- **`RCMP_rcmp_sys`** (4 B: only a vptr). Stage vh3.
  - **Today:** `__sti__rcmpbase_cpp` raw-stores `RCMP_RCMP_SYSTEM_vtbl`, and RCMP_SYSTEM is still flat (an `mVtbl`
    member; ebase2 lists it as not done).
  - **Host:** make `RCMP::RCMP_SYSTEM` real (namespace + typedef, as was done for CODEC / DECODER). Then host
    `new (&RCMP_rcmp_sys) RCMP_SYSTEM`.
- **`gUISoundNull`** (cUISoundInterface, 8 B). Stage vh1.
  - **Today:** uivector's static init calls the ctor and raw-stores `cUISoundInterface_vtbl` through a `void*`
    declaration.
  - **Host:** storage of the host size; `#else` `new (&gUISoundNull) cUISoundInterface`.
- **`cAvalanche_m_activeNodes`** (HOST_OWN_LAYOUT; no vptr). Stage vh5.
  - **Host:** an array of the host type. This is not vtable work.

All 22 are `.bss`, so dropping them from hostdata.o and defining them on the host side needs no retail values.

## 5. Round plan

Each stage is a fork round: header / unit edits, full_check PASS, a rename map only where a label moves. Link effect
= the 248 names that lose their last code reference (scratch `stages.py`). Counts assume every site in the stage's
units is done.

- **vh0: infrastructure.** Headers only; -9 names (the equate-only ones).
  - Add `RETAIL_VTABLES` and `RETAIL_VTABLE_ALIAS` to vtable.h, and route the 721 equates (279 headers, 4 units)
    through the macro.
  - Extend readability.py's `EE_IF` regex; write vslot_check.py; ask the user about the FAKEMATCH-wrap rule.
  - Risk: the equate edits touch about 280 headers. They are mechanical and header-only, but gate all units.
- **vh1: free ctors / dtors and member-written ctors.** 43 units; -86 names.
  - Units: ui/, util/, object/, render/, visualfx/, ai/, camera, bx, the fe ctor-only units, and in main/
    streampause, ssxappdtor, all_in_one_main and ssxapp. Also cSSXApp and gUISoundNull.
  - Risks:
    - duplicated bodies;
    - the host ctors must be complete, and they cannot be tested until the link closes;
    - the bind rounds edit the same functions and labels, so coordinate with them.
- **vh2: factories and events.** +31 units (74); -108 names.
  - Units: ovtemplatedialog (71 stores, 22 overlay classes), festateloadscreen newScreen*, tagsunk (LobbyMan /
    online events), BE getThis (7 units), fepopupmisc, the festateoptions popups, the gamemode handlers.
  - Risks: many classes need a host ctor first (the vh1 pattern), and the online event classes are partly flat.
- **vh3: flat views and virtual bases.** +9 units (83); -45 names, 0 left.
  - Units: sound (ssxAudio, bankmonitor, streamsys, bankmanager); RCMP (ealib/seg_2AEDC0, plus the
    seg_32F020.c helper); scripter (the cSSXScriptEngine `mVtbl` views); cameratriggerfactory; the motion ctors
    (`sVTable` copies).
  - Risks: the virtual-base classes must become real C++ first (flat rounds), and 18 raw references in FAKEMATCH
    blocks need `--allow-fm`.
- **vh4: hand calls.** About 100 units; no link effect (calls name no vtable).
  - Scope:
    - the 30 convertible sites, through hctry;
    - the 9 unit macros (67 sites);
    - the 127 locale lookups;
    - the remaining branches, by unit: fememcardcallbacks 69, feasyncfile 44, festateoptions 15, fememcard 13,
      asyncsys 10, ...
  - These are needed for correct dispatch at run time, not for the link.
  - Risk: a wrong slot is silent, so vslot_check is mandatory.
- **vh5: the rest.** About 15 units; no link effect.
  - Scope: the cRider `BeingOf` helper (14 sites); the dead `vt` locals; host storage for the 18 debug menus and
    cAvalanche; the gen_hostdata drop list for the 22 objects.
  - Risk: the inline helper may move a load; fall back to per-site branches there.

- **Order:**
  - vh0 first.
  - vh1-vh3 close the link (248 → 0) and remove every retail vptr write, which corrupts host memory.
  - vh4 can run in parallel with vh1-vh3, since it only touches different statements of the same units.
  - vh5 any time.
  - Until vh4 is done, a host run reaches hand calls that index clang's vtable with g++ slot numbers: the first
    host boot needs vh4 for every unit on the boot path (main loop, FE state machine: ssxapp, appman, gameload,
    the fe units).
- **Overall risks:**
  - **The host side is unverified by the PS2 gate.** vslot_check, host_compile and (after the link) per-class
    smoke tests are the only checks.
  - **Duplication drift** between the two sides.
  - **Readability:** each round must keep "no loss" with the new scorer regex in place before the first branch
    lands.
  - The FAKEMATCH extension needs the user's ruling.
  - The C++ classes still flat (cSSXScriptEngine, RCMP_SYSTEM, the online events, the sound virtual-base family)
    gate vh3.

## vslot_check (tools/port/vslot_check.py, 2026-12-01)

The only check of a dual form's host side: the PS2 build compiles the `#if` side, so a wrong `#else` method is a
silent host bug. Runs under tools/.venv-clang (re-executes itself); read-only on the fork; `--help` has the details.

- **Site mode** (default: every `#if RETAIL_VTABLES` site in src/ and include/; `--files F ...`; `--root DIR` for a
  scratch tree). Each unit is parsed twice with libclang, the sites forced on (hand view) and off (host view).
  - Hand side: each slot call's class (the object's static class, else the `VPTR_OF` root) and slot k (`vt[k]`, an
    enum, a saved `&vt[k].fn`, `(char*)obj + vt[k].delta`); `X_vtbl` stores. Unit macros: checked at every
    expansion (the slot from the macro body: a literal, or the argument passed for a parameter). Slot-switch
    helpers (`vt[slot]`): each `case k:` of the `#else` switch is checked as slot k.
  - PASS when retail's function at slot k of the class (`_vt$` equates, asm/data `X_vtbl`) is the fork's final
    overrider of the called method; for an abstract class or a pure slot, the nearest derived class with a retail
    vtable (named in the line). FAIL: another method, an unrelated class, a qualified call (no dispatch), another
    argument count, no call in `#else`, a store whose `#else` does not construct / destroy / delete that class (or
    one derived from it), no `#else`; also a correct method whose override the fork's class does not declare
    (the host would run the base's function). One line per site, `vslot: N PASS, N FAIL, N UNRESOLVED`, exit 1
    on any FAIL.
- **`--classes`**: every polymorphic fork class with a retail vtable, slot by slot (g++ 2.95 rules: primary = the
  first non-virtual polymorphic base; new virtuals appended in declaration order; an override of a secondary base's
  virtual gets no primary slot; secondary vtables where an `_vt$D$B` equate names them).
  - Fork a008c218: 615 classes, 1,099 vtables (517 secondary), 15,112 slots: 14,590 exact, 254 by name, 268 differ.
  - Of those: 260 slots (215 functions) are **undeclared overrides**: retail holds a derived class's function the
    fork class does not declare (cFEStateNet_onInputBegin in 25 FE states, cOVTemplate_* in the overlay states,
    tWPInGameData_*, cBE*Interface submit / discard, cPS2GraphicsMan DrawFrame / GetNetMatrix / RenderModel /
    GetTexel, ...). A real call on the host reaches the base's function there: declare them before vh4.
  - 4 other methods: cGraphicsMan 89 (RenderMultipleBoardTrails is retail's RenderBoardTrail1), cRollerModifier 10
    (collide vs collide1 labels), cLookAtChaseAlgorithm 5 (pure in retail), cRiderVbB0_hpc (a view). 2 unnamed
    func_ overrides; fork shorter than retail: cBXScriptEngine's cInSeqComm table, cDetailSystem, cRiderVbB0_hpc.
- **`--from-calls calls.jsonl`** (the inventory above): 405 hand calls, 252 agree with retail, 14 differ (2 are the
  inventory's own cRider slot 18 / 19 resolution, which ignored the cScriptObjRider overrides; 12 undeclared
  overrides), 139 unresolved (101 no fixed slot, 36 no class).
- **Tested** on scratch copies of 5 units (ai, debugfe, festateoptions, inputparse, graphicsman) with 10 sites
  (a unit macro, a slot switch, a store, an MI cRider call): 9 PASS, 1 FAIL (DrawFrame, an undeclared override).
  Planted bugs all FAIL: adjacent slot (switch case, macro), base-class qualified call, cScriptObject's method on
  cRider, unrelated class, missing call, argument count, wrong class destroyed, no `#else`.
- **Limits:**
  - `VPTR_AT` on an MI or virtual-base class: the vtable (primary or secondary) is chosen by the called method, not
    by the offset.
  - Hand forms through untyped views (`mVtbl`, unit view structs, raw byte offsets) resolve no class: UNRESOLVED.
  - Calls pair by source order; a real call made on both sides is discounted. Stores check the class only (not the
    ctor's arguments or the rest of the body). A slot switch is not checked for missing cases.
  - Unlabelled methods compare by the splat name pattern ("by name"). Header sites go through the first yaml unit
    that includes the header directly. About 10 s plus two parses per unit with sites.

## ctor_ret_check (tools/port/ctor_ret_check.py, 2026-12-02)

The bug: a member constructor carries the retail symbol as an asm label (`cList() __asm__("cList_cList");`) while
other units still call that symbol through a free declaration (`extern "C" void* cList_cList(void*)`). A g++ 2.95
constructor returns `this` in $2; a clang (Itanium) one returns void, so a host caller that uses the result reads
garbage from eax (and thiscall on Windows breaks the call outright). The byte gate cannot see this.

- **How:** every src/ and host/ unit the host links (host_build.DROPPED left out) is parsed with the host flags
  (host_compile.FLAGS: i386, `-DSKIP_ASM -DHOST`, system clang's resource dir), so only the `#else` sides are seen.
  - It joins each free-function call's host symbol with every ctor / dtor symbol: the asm label, else clang's
    mangled name.
  - It also joins an unlabelled C++ declaration named N with a ctor labelled `N__F..` (the g++ 2.95 name).
  - Any free-function definition with the call's host symbol, in src/ or host/, is a by-name wrapper.
- **Kinds** (`--help` has the details): `ARGS` (parameters differ from `this` + the ctor's by count or rough kind),
  `USED` (anything but a discarded expression statement), `DISCARDED`, and, not counted, `WRAPPED` (binds to a
  wrapper) and `UNBOUND` (host symbol defined nowhere). Summary `ctor_ret: N used, N args, N discarded (...)`;
  exit 1 when used + args > 0; `--count` prints the three numbers. `--root` / `--files` / `--subst REL=PATH`
  (planted text). About 3 s (16 jobs).
- **Fork 94927840 (= vh1b 13bbdf6f + bar):** 355 used, 49 args, 236 discarded. That is 640 sites in 82 units, plus
  10 wrapped (luno_cLunoVM_cLunoVM, cSSXAudio, cFXLoader, cPS2BezierMan: C functions or free wrappers carry the
  label) and 0 unbound.
  - Used + args by unit: feasyncfile 95, fereal 94, cameraalgorithms 28, gameload 28, ovtemplatedialog 12 (plus 71
    discarded base-ctor calls), boardwakefx 12, modifierblock 12, movenode 9, festatelodge 8, bankmonitor 6.
  - ARGS (49): 23 by count, e.g. `cUIState_cUIState(p)` against `cUIState(cUIEngine*)`, which relies on $a1
    passing through on the PS2, and cBankManager / cStreamSys / cController called with one extra int. The other
    26 are by kind, mostly ptr vs int, which is harmless on a 32-bit host, plus one struct-by-value. 16 of the 49
    also use the result.
  - No .c unit calls a labelled ctor today, and no destructor carries a label.
  - Every regex hit of a ctor label name that is not a site is PS2-only (`#if RETAIL_VTABLES`) or a comment.
- **Tested:**
  - Hand-checked 13 USED sites (assignments, `return`, arguments of pushState / setNextModule / PushBack) and 6
    DISCARDED sites (statements, a for body).
  - Hand-checked one WRAPPED site: bezierman.cpp's `return cPS2BezierMan_cPS2BezierMan(mem)` binds to
    ps2bezierman.cpp's free function, which returns self.
  - Planted in scratch copies of util/list.cpp, seg_2EEF50.c and host shims_cpp.cpp, all caught:
    - USED: `return`, `!= 0`, `?:` in an argument, and a C `p = ..`.
    - DISCARDED: for init, `(void)`, comma left side (statement and value), and a C statement.
    - ARGS: float for a pointer, and K&R `()` called with an extra int.
    - WRAPPED: a host wrapper, reached from C++ and from a C implicit declaration; the duplicate label is noted.
- **Limits:**
  - Calls only. A ctor label taken by address (`&cX_cX` as a callback) or reached through a function pointer is
    not seen.
  - A free declaration with C++ linkage, no label and a ctor name binds by clang's mangling. It matches the
    ctor only by name (`N__F..`), and the signature is checked by the ARGS rule, not by a g++ 2.95 mangler.
  - GNU statement expressions: the last statement's value counts as discarded. A `?:` in statement position
    passes the discard to both arms.
  - The kind check ignores sizes (an int64 counts as int, a double as float) and treats ptr vs int as a mismatch.
    That mismatch is benign on i386, so the gate counts it, but it can be read off the line.
  - Same-line header sites are deduplicated by file:line:column. Each worker walks a header's definitions once.
  - Labelled non-ctor methods that return void but are called through a value-returning free declaration are the
    same bug in another form, and are not covered.
- **full_check proposal (not applied):** a step after vslot. Run `ctor_ret_check.py --count` into
  `$B/ctor_ret_last_check.txt`, and fail when used + args exceeds `$B/ctor_ret.txt`. The `--accept` block moves the
  last check into the baseline, as it does for `vslot.txt`. Baseline today: `355 49 236`.
