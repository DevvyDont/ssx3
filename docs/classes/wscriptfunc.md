# wscript/wscriptfunc: the world script's functions

`src/wscript/wscriptfunc.cpp` has the functions a track's script calls (`gLunoCFunctions`), and
`include/wscript/wscriptinterface.h` the small functions between them and the game.

## The shape

SSX On Tour's debug data ([O]: the July 2005 PSP build, the same code two years on) lists each function with its parameters
and locals, and its unoptimised code shows the statements. `SignalFunc`:

| [O] | here |
|---|---|
| `cLunoVar SignalFunc(int numArgs, cLunoCArg* params)` | the same |
| `static tSignalData init(-1, -1, 0.0f)`, a guarded static | the same |
| `static eLunoVarType types[3]` | the same |
| `tSignalData tmp; tSignalData* data; int* v; cLunoCArg* dp; int i` | `READ_SCRIPT_ARGS(tSignalData)` (tmp and v are `block` and `fields` there) |
| `dp->Arg.getData((char*)&v[dp->Index], types[dp->Index])` | `setArgField`: as a member of `Arg`, retail's loop comes out differently |
| `inst = data->InstId == tResourceID::Invalid() ? getCurrentInst() : getInstance(data->InstId)` | the same |

The macro is ours; that EA had one is likely (the 100 functions read alike to the assert's keyword count).

- **`tResourceID()` is the invalid id (-1).** Retail stores -1 into every id of a fresh block before `MEM_copy`
  overwrites it; the same constructor explains `cWorldCache::purgePage`'s first store, the rail nodes' `new[]` loops and
  the replay frame's saved ids.
- **`WScriptNullType` is an empty struct** ([O] 1 byte). Copying it copies that byte (`lbu`, `sb`, `sb 0(sp)`).
- **`cLunoVar`'s constructors** ([O] int, float, unsigned int, tResourceID) set the type, then the cast's word: a function
  that answers a value returns it.

## The small functions

[O] has them as functions of `wscriptinterface.h`, with these names and parameters. Differences here:

- `getCurrentRider()` is ours: EA writes `static_cast<cRider*>(getBeing(man->getBeing()))` out each time.
- `setGameMode` and `sectionCommand` stand in wscriptfunc.cpp, for their PC hooks (tools/pc/override_check.py reads src/);
  `sectionCommand` takes the being too, for its hook.
- `eScriptRiderQuery`, `eSectionCmd`, `eRailCmd`, `eScriptIconType` are ours; [O] passes ints.

## Not EA's spelling yet

- `IsGamePathFunc`, `IsGameModeFunc`, `IsGameEventFunc`: with the macro, two saved registers change places. They match with
  the reading and the return each in a `do ... while (0)`.
- `IsIconEnabledFunc` has [O] `isIconEnabled`'s switch written out: called as a function, retail's compiler gives other code.
- `DetachAudioFunc`, `Crowd2dFunc`, `Crowd3dFunc` call through labels: the headers' parameters differ from what retail passes.
- `MovieFunc` looks its instance up and hands it to `movie`, which is empty in retail (and in [O]).

## The compiler's names for the statics

`init` and `types` are statics of each function, which g++ calls `init.123`; splat names retail's copies like globals
(`SignalFunc_types`, `D_004FBB48`). `tools/jtbl_cc.py` (`repoint_statics`) gives a function's statics retail's names when
every data reference of the function pairs with retail's one to one and the constant bytes are equal.

## World cache lookups

The same debug data gives `cWorld`'s and `cWorldCache`'s accessors (`getInstanceResource(tResourceID)`,
`getSplineResource`, `getPatchResource`, `getModelResource`, `getMaterialResource`, ...). They stand for the private tables
and lookups that some 17 files had.
