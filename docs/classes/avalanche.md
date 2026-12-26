# cAvalanche and its structs (include/visualfx/avalanche.h): where the names and the layouts come from

**Tags.** *[O]* SSX On Tour's debug data; *[R]* retail's allocations and constructors; *[U]* how retail code uses a field.

| Type | Size | Evidence |
|---|---|---|
| `cAvalanche` | 0x4 | *[R]* `cMemMan_alloc(4, "Avalanche")`; a `cVisualEffect` with nothing but static members |
| `tAvalanche` | 0x210 | *[R]* `cMemMan_alloc(0x210, "Avalanche")` in `addAvalancheNode` |
| `tAvalancheNode` | 0x120 | *[R]* `cMemMan_alloc(0x120, "AvalancheNode")` |
| `tActiveAvalanche` | 0x1C | *[U]* the array of 16 is walked in steps of 0x1C |
| `tActiveAvalancheNode` | 0x2F0 | *[R]* `~cAvalanche` purges the 64 emitters 0x2F0 apart |
| `tAvalanchePackedFrameData` | 0xA | *[U]* `resolveDataPointers` goes on by `m_life * 10` for each node |

*[O]* has all six with the same sizes, members and offsets, and the static members. Our own names: the enums
`eBaseType`, `kScriptType_*`, `kNotTriggered`, `kMaxActiveNodes`, `kMaxActiveAvalanches`, `kKeyFrameHertz`,
`kAvalancheResolutionUnits` and `kMaxTurnInFrame`. `RELEASE_ASSERT` is the one form of the file that has no proof (its
FAKEMATCH comment).

## The data file

`SaveData` writes it and `resolveDataPointers` reads it: a cookie (0x2BEEF00) and the size of the rest; then for each
avalanche its nodes (0xBEEF, the size of what follows, the start, ten bytes for each frame of its life), the two counts of
hits, the hits on objects (time, resource id) and on the ground (node, time).

## What EA's code does that looks wrong

- `resolveDataPointers` sets the count of the hits on objects back to 0, so in a race an avalanche never starts an object's
  animation.
- `getAvalancheDataByPosition` compares a distance with 15000 squared: every node on its way counts as near.
- `LoadData` reads eight bytes more than the block it allocates. Only what the debug menu starts
  calls it.
