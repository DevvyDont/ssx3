# The Luno script language (include/luno/): where the names come from

Retail's code is at 0x222448-0x226828: src/luno/lunovm.cpp, lunotable.cpp and what EA's one unit put at its end
(all_in_one_luno.cpp). The scripts' bytecode is described in docs/tracks/WSCRIPT.md.

**Sources.** *On Tour*: the debug data and the unoptimised code of SSX On Tour (PSP): the classes, their members, the
functions' signatures and locals, which small function each one calls. *Preview*: the July 2003 preview's symbol names
(`castInt__CQ24luno8cLunoVar`, `__pl__CQ24luno8cLunoVarRCQ24luno8cLunoVar`) and asserts (`Type == eLunoVar_Int`,
`chunk->Signature == kLunoChunkSignature`). *Retail*: what the PS2 code does.

| Name | Evidence |
|---|---|
| the classes, their members and methods, `eLunoVarType`, `tFunctionRecord`, `tChunkHeader`, `tOpCode`, `gLunoCFuncHooks`, `lunoMessages` | On Tour |
| `cLunoVar::Data` | ours: an anonymous union in On Tour |
| `tChunkHeader::getFunctions`, `eLunoOpCode` and its values | ours, from what `cLunoVM::execute` does |
| `LiteralOffset`, `ChunkSize` | On Tour; retail reads neither |

**Which functions exist on their own.** `init`, the three `cast...` functions and `operator+` are inline functions that
something calls before their definition (the constructors; `operator+=`), so g++ 2.95 made calls of those and put a copy
at the end of the unit. The order in the headers and in lunovar.inl is what makes that happen; it is On Tour's.

**Compiler.** `-fforce-addr` for the three units (configure.py). Without it `run` (both), `constructTable`, `emptyTable`
and `readFromReplayFrame` don't match as plain C++; with it all 34 functions do.

**What EA's code does that looks wrong**
- `cLunoVM::run` takes the register count of the chunk's first function, whichever function it runs.
- `cLunoTable::set` with nil on the first key of a slot leaves the entry with a nil value; `get` takes the slot for
  empty then, and the keys chained behind it can't be found until something is set in that slot again.
- `operator^` gives nil for every pair of types.
