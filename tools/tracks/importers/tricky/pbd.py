"""SSX Tricky's world file, <world>.pbd (and <world>_sky.pbd): the header, its tables, and the patch and material
records in full (notes/tracks/TRICKY.md section 3). Little-endian throughout; standard library only.

Header (0x88 bytes): u32 magic 0x011B1500, 15 u32 counts, 18 u32 offsets from the file start (0 = absent). The
patch table follows the header (16-aligned). Tables T1 decodes fully: patches (0x1C0 each) and materials (0x48 each);
the rest are listed with their offsets, counts and the bytes up to the next table (table_spans()).
"""
import struct

MAGIC = 0x011B1500
HEADER = struct.Struct("<I15I18I")
COUNTS = ("player_starts", "patches", "instances", "particle_instances", "materials", "material_blocks", "lights",
          "splines", "segments", "texture_flipbooks", "models", "particle_models", "textures", "cameras", "count_3c")
OFFSETS = ("player_starts", "patches", "instances", "particle_instances", "materials", "material_blocks", "lights",
           "splines", "segments", "texture_flipbooks", "model_pointers", "models", "particle_model_pointers",
           "particle_models", "camera_pointers", "cameras", "hash_table", "mesh_data")
# fixed record sizes where the table spans prove them (TRICKY.md 3.1); None = variable or not checked
RECORD = {"patches": 0x1C0, "instances": 0x100, "particle_instances": 0x70, "materials": 0x48, "lights": 0x5C,
          "splines": 0x28, "segments": 0x80, "model_pointers": 4, "particle_model_pointers": 4, "camera_pointers": 4}
COUNT_OF = {"model_pointers": "models", "particle_model_pointers": "particle_models", "camera_pointers": "cameras"}

# The patch record, 0x1C0 bytes
PATCH = struct.Struct("<4f16f64f6f16fiIHHiII")
assert PATCH.size == 0x1C0
FLAG_SHOWOFF_METAL = 0x80000000     # set on exactly the surface-18 patches on Garibaldi

# The material record, 0x48 bytes
MATERIAL = struct.Struct("<HHi3f f i f 3f 5i I i")
assert MATERIAL.size == 0x48


class PbdError(ValueError):
    pass


def header(data):
    v = HEADER.unpack_from(data, 0)
    if v[0] != MAGIC:
        raise PbdError("not a PBD (magic 0x%08x)" % v[0])
    return {"counts": dict(zip(COUNTS, v[1:16])), "offsets": dict(zip(OFFSETS, v[16:34]))}


def encode_header(h):
    return HEADER.pack(MAGIC, *[h["counts"][k] for k in COUNTS], *[h["offsets"][k] for k in OFFSETS])


def table_spans(data, h=None):
    """[(table, offset, count, bytes to the next table or the file end, record size or None)] in file order."""
    h = h or header(data)
    offs = sorted((o, k) for k, o in h["offsets"].items() if o)
    out = []
    for i, (o, k) in enumerate(offs):
        end = offs[i + 1][0] if i + 1 < len(offs) else len(data)
        out.append((k, o, h["counts"].get(COUNT_OF.get(k, k)), end - o, RECORD.get(k)))
    return out


def decode_patch(rec):
    v = PATCH.unpack(rec)
    return {
        "lm": v[0:4],                                   # lightmap rectangle: origin u, v; size u, v (page units)
        "uv": [v[4 + 4 * c:8 + 4 * c] for c in range(4)],   # per corner (u, v, 1, 1)
        "coef": [v[20 + 4 * n:24 + 4 * n] for n in range(16)],     # C[a][k] = coef[4a + k], (x, y, z, 1)
        "box": v[84:90],                                # min xyz, max xyz
        "corners": [v[90 + 4 * c:94 + 4 * c] for c in range(4)],   # P(0,0), P(0,1), P(1,0), P(1,1), (x, y, z, 1)
        "surface": v[106], "flags": v[107], "texture": v[108], "lightmap": v[109],
        "word_1b4": v[110], "word_1b8": v[111], "word_1bc": v[112],
    }


def encode_patch(p):
    vals = list(p["lm"])
    for c in p["uv"]:
        vals += c
    for c in p["coef"]:
        vals += c
    vals += p["box"]
    for c in p["corners"]:
        vals += c
    vals += [p["surface"], p["flags"], p["texture"], p["lightmap"], p["word_1b4"], p["word_1b8"], p["word_1bc"]]
    return PATCH.pack(*vals)


def patches(data, h=None):
    h = h or header(data)
    o, n = h["offsets"]["patches"], h["counts"]["patches"]
    return [decode_patch(data[o + i * PATCH.size:o + (i + 1) * PATCH.size]) for i in range(n)]


def decode_material(rec):
    v = MATERIAL.unpack(rec)
    return {"texture": v[0], "texture_hi": v[1], "word_04": v[2], "f_08": v[3:6], "f_14": v[6], "word_18": v[7],
            "f_1c": v[8], "colour": v[9:12], "zero_2c": v[12:17], "flags": v[17], "flipbook": v[18]}


def encode_material(m):
    return MATERIAL.pack(m["texture"], m["texture_hi"], m["word_04"], *m["f_08"], m["f_14"], m["word_18"], m["f_1c"],
                         *m["colour"], *m["zero_2c"], m["flags"], m["flipbook"])


def materials(data, h=None):
    h = h or header(data)
    o, n = h["offsets"]["materials"], h["counts"]["materials"]
    return [decode_material(data[o + i * MATERIAL.size:o + (i + 1) * MATERIAL.size]) for i in range(n)]


def roundtrip(data):
    """{part: ok} for the parts T1 claims to understand: the header, every patch, every material (raw bit equality,
    so NaN payloads and -0.0 survive: floats are compared through their packed bytes)."""
    h = header(data)
    out = {"header": encode_header(h) == data[:HEADER.size]}
    for name, size, dec, enc in (("patches", PATCH.size, decode_patch, encode_patch),
                                 ("materials", MATERIAL.size, decode_material, encode_material)):
        o, n = h["offsets"][name], h["counts"][name]
        src = data[o:o + n * size]
        out[name] = b"".join(enc(dec(src[i * size:(i + 1) * size])) for i in range(n)) == src
    return out
