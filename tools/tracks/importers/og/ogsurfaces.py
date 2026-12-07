"""SSX (2000) patch surfaces -> the IR surface enum (SSX 3's eSurfaceType, notes/tracks/IR.md 2.1).

Total over 0-19, like importers/tricky/surfaces.py, whose ids OG's line up with (notes/tracks/OG.md section 7):
the survey of all 9 tracks' 33,740 patches finds values 0-13, 16 and 17, and the single-track values sit where
Tricky's do (12 yellow metal on Pipe Dream only, 13 dark metal on Megaplex only, 16 sand on Aloha only with the same
10 patches, 7 dark teal on Aloha). Evidence per row: the mean colour of the patches' textures and the tracks.

Status: `verified` = read in SLUS_200.95; `provisional` = texture evidence and Tricky's row, for review; `unseen` = no
patch on the disc uses the value. Surface 0 is Tricky's "Reset", but OG's reset was not found in the executable yet,
so it imports as plain snow with no reset (listed in `unsupported`; OG.md section 7).

The same values name an instance's ride surface (its u16 +0xFE, ogobjects.NO_SURFACE = none; OG.md 23.1). The rider's
sound reads its surface through a switch (0x1f8ac0, table 0x2bc9c0) into OG's sound groups (PACK, POWDER, LOOSE, ICE,
METAL, WOOD, RAIL, ROCK, GLASS: 0x1f9d8c): 12 plays WOOD, 13 METAL, 14 GLASS, which settles those three rows (OG.md
23.2). The other rows' groups are coarser than SSX 3's surfaces (0 and 3 POWDER, 1, 4, 7 and 8 PACK, 9-11 ROCK).
"""
SNOW_PACKED, SNOW_LOOSE, SNOW_POWDER, SNOW_DEEP_POWDER, ICE, WATER = 0, 1, 2, 3, 4, 5
ROCK, WOOD, METAL, GLASS, SAND, IMPASSABLE = 7, 9, 10, 11, 12, 13
# OG value: (IR surface, collidable, status, note)
TABLE = {
    0: (SNOW_PACKED, True, "provisional", "grey-white snow, 9 tracks (3,496); Tricky's 'Reset' (OG reset unread)"),
    1: (SNOW_PACKED, True, "provisional", "snow, 9 tracks (6,843): Tricky's 'StandardSnow'"),
    2: (SNOW_LOOSE, True, "provisional", "snow, 5 tracks"),
    3: (SNOW_POWDER, True, "provisional", "snow, 6 tracks (8,008): Tricky's 'PowderedSnow'"),
    4: (SNOW_DEEP_POWDER, True, "provisional", "snow, 7 tracks: Tricky's 'SlowPowderedSnow'"),
    5: (ICE, True, "provisional", "blue-grey, 7 tracks: Tricky's 'Ice'"),
    6: (ICE, True, "provisional", "dark grey, Aloha and Snow Dream (41)"),
    7: (WATER, True, "provisional", "dark teal, Aloha (36) and Mesa (1)"),
    8: (SNOW_LOOSE, True, "provisional", "snow, Aloha, Megaplex, Mesa"),
    9: (ROCK, True, "provisional", "dark grey, Untracked and Elysium (59): Tricky's 'Rock'"),
    10: (IMPASSABLE, True, "provisional", "brown, 6 tracks (4,803): Tricky's 'Wall'"),
    11: (ROCK, True, "provisional", "brown, Elysium, Merquery, Mesa (919); Tricky's 11 is grey snow on Mesa"),
    12: (WOOD, True, "verified", "OG's WOOD sound (0x1f8ac0), the rails' wood: Pipe Dream's yellow patches (22), "
                                 "kickers, Mesa's bridge"),
    13: (METAL, True, "verified", "OG's METAL sound (0x1f8ac0): Megaplex's patches (213), pipes, screens"),
    14: (GLASS, True, "verified", "OG's GLASS sound (0x1f8ac0); no patch: Merquery's glass ramps and windows"),
    15: (SNOW_PACKED, True, "unseen", "no patch on the disc uses 15"),
    16: (SAND, True, "provisional", "sand / dirt, Aloha only (10)"),
    17: (SNOW_PACKED, False, "verified", "no collision: the patch walk skips 17 (SLUS_200.95 0x21e3d8)"),
    18: (METAL, True, "unseen", "no patch on the disc uses 18 (Tricky: 'ShowOffRampMetal')"),
    19: (METAL, True, "unseen", "no patch on the disc uses 19"),
}
assert sorted(TABLE) == list(range(20))


class SurfaceError(ValueError):
    pass


def lookup(value, source):
    """(IR surface, collidable) for an OG surface value; an unknown value is an error naming the source."""
    row = TABLE.get(value)
    if row is None:
        raise SurfaceError("%s: OG surface %r is outside 0-19" % (source, value))
    return row[0], row[1]
