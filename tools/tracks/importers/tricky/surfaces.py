"""SSX Tricky patch surfaces (0-19) -> the IR surface enum (SSX 3's eSurfaceType, notes/tracks/IR.md 2.1).

Total over Tricky's 20 values (PLAN 3.7 rule 2). Every row has a status: `verified` (the meaning is checked on the
disc and the target is the obvious SSX 3 surface), `provisional` (a reasoned proposal, flagged for review), or
`unseen` (no patch on the user's disc uses the value: mapped so the table is total; its meaning is unknown). The
evidence per row is in notes/tracks/TRICKY.md section 4. Tricky's names in quotes are second-hand (the community's
enum), not checked against the game's code; the "disc" column is what our survey of all 12 PBDs shows.
"""

# IR codes (IR.md 2.1)
SNOW_PACKED, SNOW_LOOSE, SNOW_POWDER, SNOW_DEEP_POWDER, ICE, WATER = 0, 1, 2, 3, 4, 5
ROCK, METAL, SAND, IMPASSABLE = 7, 10, 12, 13

# tricky value: (IR surface, collidable, reset on contact, status, note)
TABLE = {
    0: (SNOW_PACKED, True, True, "provisional", "'Reset': snow-textured; IR flag reset, surface = row 1's snow"),
    1: (SNOW_PACKED, True, False, "provisional", "'StandardSnow': the groomed course"),
    2: (SNOW_LOOSE, True, False, "provisional", "snow textures; 4 worlds, not Garibaldi"),
    3: (SNOW_POWDER, True, False, "provisional", "'PowderedSnow'"),
    4: (SNOW_DEEP_POWDER, True, False, "provisional", "'SlowPowderedSnow'"),
    5: (ICE, True, False, "provisional", "'Ice'"),
    6: (ICE, True, False, "provisional", "streaky ice textures; Aloha, Snow, Untracked"),
    7: (WATER, True, False, "provisional", "dark water / ice textures; Aloha only"),
    8: (SNOW_LOOSE, True, False, "provisional", "snow textures; Mesa only"),
    9: (ROCK, True, False, "provisional", "'Rock'"),
    10: (IMPASSABLE, True, False, "provisional", "'Wall': cliff / rock-face textures"),
    11: (SNOW_PACKED, True, False, "provisional", "grey snow textures; Mesa only (11 patches)"),
    12: (METAL, True, False, "provisional", "yellow / checker metal textures; Pipedream only"),
    13: (METAL, True, False, "provisional", "dark metal textures; Megaplex, Snow, Untracked"),
    14: (SNOW_PACKED, True, False, "unseen", "no patch on the disc uses 14"),
    15: (SNOW_PACKED, True, False, "unseen", "no patch on the disc uses 15"),
    16: (SAND, True, False, "provisional", "sand / dirt textures; Aloha only (10 patches)"),
    17: (SNOW_PACKED, False, False, "provisional", "'NoCollision': IR flag no_collision, collide off"),
    18: (METAL, True, False, "provisional", "'ShowOffRampMetal': metal grating; patch flag bit 31 on exactly these"),
    19: (METAL, True, False, "provisional", "yellow metal grating textures; Elysium only"),
}
assert sorted(TABLE) == list(range(20))


class SurfaceError(ValueError):
    pass


def lookup(value, source):
    """(IR surface, collidable, reset) for a Tricky surface value; an unknown value is an error naming the source."""
    row = TABLE.get(value)
    if row is None:
        raise SurfaceError("%s: Tricky surface %r is outside 0-19" % (source, value))
    return row[0], row[1], row[2]
