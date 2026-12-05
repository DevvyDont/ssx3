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


# ---- T2: the object tables (TRICKY.md section 9.1) ----------------------------------------------------------------

# The instance record, 0x100 bytes: the world matrix (row vectors, translation in row 3, rotation rows unit length),
# the light direction matrix (columns = up to 3 unit directions towards the lights, in the model's space), the light
# colour matrix (rows 0-2 = the lights' RGB, row 3 = the ambient RGB and 128), the model, the next / previous instance
# of a linked chain (-1 = none), the world bounding box, the model again, zero words.
INSTANCE = struct.Struct("<16f16f16f3i6f3I i3I")
assert INSTANCE.size == 0x100


def decode_instance(rec):
    v = INSTANCE.unpack(rec)
    return {"matrix": v[0:16], "light_dirs": v[16:32], "light_colours": v[32:48], "model": v[48], "next": v[49],
            "prev": v[50], "box": v[51:57], "zero_e4": v[57:60], "model2": v[60], "zero_f4": v[61:64]}


def encode_instance(d):
    return INSTANCE.pack(*d["matrix"], *d["light_dirs"], *d["light_colours"], d["model"], d["next"], d["prev"],
                         *d["box"], *d["zero_e4"], d["model2"], *d["zero_f4"])


# The light record, 0x5C bytes: type (0 directional, 1 point, 3 ambient [I]), two flag words, colour, direction,
# position, the box it lights, a falloff word, two ints, a zero.
LIGHT = struct.Struct("<4i3f3f3f6ffiii")
assert LIGHT.size == 0x5C


def decode_light(rec):
    v = LIGHT.unpack(rec)
    return {"type": v[0], "w1": v[1], "w2": v[2], "w3": v[3], "colour": v[4:7], "dir": v[7:10], "pos": v[10:13],
            "box": v[13:19], "f_4c": v[19], "w_50": v[20], "w_54": v[21], "w_58": v[22]}


def encode_light(d):
    return LIGHT.pack(d["type"], d["w1"], d["w2"], d["w3"], *d["colour"], *d["dir"], *d["pos"], *d["box"],
                      d["f_4c"], d["w_50"], d["w_54"], d["w_58"])


# The spline record, 0x28 bytes: box, a zero word, the segment count, the first segment, -1.
SPLINE = struct.Struct("<6f4i")
# The segment record, 0x80 bytes: the power basis P(u) = r0 u^3 + r1 u^2 + r2 u + r3 (rows (x, y, z, w), cm; w = 0, 0,
# 0, 1), the inverse arc-length cubic u(d) = ((i0 d + i1) d + i2) d + i3 with d in METRES (E1), the previous and next
# segment (-1 = none), the spline, the box, the length (cm), the distance along the spline at its start (cm), a
# constant.
SEGMENT = struct.Struct("<16f4f3i6f2fI")
assert SPLINE.size == 0x28 and SEGMENT.size == 0x80


def decode_spline(rec):
    v = SPLINE.unpack(rec)
    return {"box": v[0:6], "w_18": v[6], "count": v[7], "first": v[8], "w_24": v[9]}


def encode_spline(d):
    return SPLINE.pack(*d["box"], d["w_18"], d["count"], d["first"], d["w_24"])


def decode_segment(rec):
    v = SEGMENT.unpack(rec)
    return {"rows": [v[4 * r:4 * r + 4] for r in range(4)], "inv_m": v[16:20], "prev": v[20], "next": v[21],
            "spline": v[22], "box": v[23:29], "length": v[29], "start": v[30], "w_7c": v[31]}


def encode_segment(d):
    return SEGMENT.pack(*[x for r in d["rows"] for x in r], *d["inv_m"], d["prev"], d["next"], d["spline"], *d["box"],
                        d["length"], d["start"], d["w_7c"])


def table(data, name, dec, size, h=None):
    h = h or header(data)
    o, n = h["offsets"][name], h["counts"][name]
    return [dec(data[o + i * size:o + (i + 1) * size]) for i in range(n)]


def counted_lists(data, o, n):
    """n lists, each a u32 count then that many u32 (material blocks, texture flipbooks); (lists, bytes used)."""
    out, p = [], o
    for _ in range(n):
        c = struct.unpack_from("<I", data, p)[0]
        out.append(list(struct.unpack_from("<%dI" % c, data, p + 4)))
        p += 4 + 4 * c
    return out, p - o


def encode_counted_lists(lists):
    return b"".join(struct.pack("<%dI" % (len(x) + 1), len(x), *x) for x in lists)


# ---- models (prefabs) ---------------------------------------------------------------------------------------------
# A model: a 0x38-byte header, a table of objects (0x18 bytes each: parent (-1 = root), three LOD offsets counted
# from the entry (0 = no geometry), a word, the offset of a local 4x4 matrix counted from the entry or -1), the
# matrices, then each LOD: size, box, a zero, the mesh count, a word, 44 (the offset of the mesh offset table), the
# self-relative mesh offsets, the 28-byte mesh records (28, the material's index in the model's material block, the
# packet's length, its offset in the mesh data, and the offsets in the packet of three shared quadwords), a zero.
MODEL_HEAD = struct.Struct("<IIII2I3fIIIII")
OBJECT = struct.Struct("<i3Iii")
LOD_HEAD = struct.Struct("<I6fIIII")
MESH_REC = struct.Struct("<7I")


def decode_model(data, o):
    v = MODEL_HEAD.unpack_from(data, o)
    m = {"size": v[0], "objects": [], "table": v[2], "index": v[3], "w_10": v[4], "w_14": v[5], "scale": v[6:9],
         "meshes": v[9], "w_28": v[10:14], "matrices": {}, "lods": {},
         "anims": {}}
    for k in range(v[1]):
        e = o + v[2] + OBJECT.size * k
        parent, l0, l1, l2, w4, mat = OBJECT.unpack_from(data, e)
        m["objects"].append({"parent": parent, "lods": (l0, l1, l2), "w_10": w4, "matrix": mat})
        if mat != -1:
            m["matrices"][e - o + mat] = struct.unpack_from("<16f", data, e + mat)
        if w4:
            m["anims"][e - o + w4] = None
        for lod in (l0, l1, l2):
            if lod and e - o + lod not in m["lods"]:
                m["lods"][e - o + lod] = decode_lod(data, e + lod)
    # an animation block (object word +0x10, counted from the entry) is kept raw up to the next known part [T5]
    starts = sorted(set(m["matrices"]) | set(m["lods"]) | set(m["anims"]) | {v[0]})
    for at in m["anims"]:
        m["anims"][at] = data[o + at:o + starts[starts.index(at) + 1]]
    return m


def decode_lod(data, o):
    v = LOD_HEAD.unpack_from(data, o)
    lod = {"size": v[0], "box": v[1:7], "w_1c": v[7], "w_24": v[9], "tab": v[10], "meshes": []}
    for k in range(v[8]):
        p = o + v[10] + 4 * k
        rec = MESH_REC.unpack_from(data, p + struct.unpack_from("<I", data, p)[0])
        lod["meshes"].append({"material": rec[1], "length": rec[2], "offset": rec[3], "shared": rec[4:7],
                              "at": struct.unpack_from("<I", data, p)[0], "rsize": rec[0]})
    return lod


def encode_model(m):
    buf = bytearray(m["size"])
    MODEL_HEAD.pack_into(buf, 0, m["size"], len(m["objects"]), m["table"], m["index"], m["w_10"], m["w_14"],
                         *m["scale"], m["meshes"], *m["w_28"])
    for k, ob in enumerate(m["objects"]):
        OBJECT.pack_into(buf, m["table"] + OBJECT.size * k, ob["parent"], *ob["lods"], ob["w_10"], ob["matrix"])
    for at, mat in m["matrices"].items():
        struct.pack_into("<16f", buf, at, *mat)
    for at, raw in m["anims"].items():
        buf[at:at + len(raw)] = raw
    for at, lod in m["lods"].items():
        LOD_HEAD.pack_into(buf, at, lod["size"], *lod["box"], lod["w_1c"], len(lod["meshes"]), lod["w_24"],
                           lod["tab"])
        for k, me in enumerate(lod["meshes"]):
            p = at + lod["tab"] + 4 * k
            struct.pack_into("<I", buf, p, me["at"])
            MESH_REC.pack_into(buf, p + me["at"], me["rsize"], me["material"], me["length"], me["offset"],
                               *me["shared"])
    return bytes(buf)


def models(data, h=None):
    h = h or header(data)
    n, base = h["counts"]["models"], h["offsets"]["models"]
    ptrs = struct.unpack_from("<%dI" % n, data, h["offsets"]["model_pointers"])
    return [decode_model(data, base + p) for p in ptrs], ptrs


def object_roundtrip(data):
    """{table: ok} for the T2 tables: every record re-encoded from its decoded fields (raw float bits compared)."""
    h = header(data)
    out = {}
    for name, size, dec, enc in (("instances", INSTANCE.size, decode_instance, encode_instance),
                                 ("lights", LIGHT.size, decode_light, encode_light),
                                 ("splines", SPLINE.size, decode_spline, encode_spline),
                                 ("segments", SEGMENT.size, decode_segment, encode_segment)):
        o, n = h["offsets"][name], h["counts"][name]
        if not n:
            continue
        src = data[o:o + n * size]
        out[name] = b"".join(enc(dec(src[i * size:(i + 1) * size])) for i in range(n)) == src
    for name, count in (("material_blocks", "material_blocks"), ("texture_flipbooks", "texture_flipbooks")):
        o, n = h["offsets"][name], h["counts"][count]
        if n:
            lists, used = counted_lists(data, o, n)
            out[name] = encode_counted_lists(lists) == data[o:o + used]
    if h["counts"]["models"]:
        ms, ptrs = models(data, h)
        base = h["offsets"]["models"]
        out["models"] = all(encode_model(m) == data[base + p:base + p + m["size"]] for m, p in zip(ms, ptrs))
    return out
