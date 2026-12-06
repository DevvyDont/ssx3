"""SSX Tricky's crowds (CrowdBox, node 17) -> the Track IR's crowds chunk (IR schema 1.12; notes/tracks/IR.md 23,
TRICKY.md 22.6).

Sources, all on the user's disc, read only, at convert time: DATA/TEXTURES/CROWD.SSH (the 16 crowd images), the PBD
(the crowd models: model word +0x10 bit 0; their 16 materials), the SSF (each crowd instance's start effect makes a
CrowdBox node), and SLUS_203.26 (the tables and constants below). Nothing of them is in the source.

What Tricky does (SLUS_203.26, read only; described, not transcribed):
- **The images** (0x1458e0, at a world's load): the 16 images of crowd.ssh become 16 materials (72-byte records at
  0x31d4b8: the image's texture, flags 0x20001); every material of a model whose word +0x10 has bit 0 takes one of
  them at random. Every such model on the disc has 16 materials, and all its instances have a CrowdBox.
- **The node** (ctor 0x145b28): the start effect's node record (0, rows, columns) at +12; rows x columns cells
  (4 x 4 or 2 x 8 on the disc), cell k drawn with material k of the model.
- **Set-up** (0x145c00): per cell a frame (rand & 15) and a variant (rand & 3).
- **Update** (0x145c88, every 5th frame of the race clock): the excitement is 0, or (the crowd system's reaction
  to the rider + 4) & 7 for each human rider within 200 m (the last one wins), or 7 in one race state.
- **Apply** (0x145e08): with excitement 0 nothing moves; else each cell's frame advances by one, and at every
  multiple of 16 the cell takes a new variant and, below excitement 7, pauses with the probability pause[e] / 256
  (its frame becomes -(rand & 63)). A cell shows image frames[variant][(frame + k) & 15] (frames[variant][0] while
  paused).
- **Draw** (vtable slot 7, 0x145fc0): the model with the node's 16 materials in place of its own.
"""

import struct

import ssh
import worldconf

SSH_PATH = "DATA/TEXTURES/CROWD.SSH"
NODE_RECORD, NODE_CROWD = 0, 17
MODEL_CROWD_BIT = 1                                 # the PBD model's word +0x10 (pbd.py "w_10"), 0x1458e0's test
CELLS = 16
# SLUS_203.26 sites (worldconf.ELF_SHA256's revision)
FRAMES = 0x31d378                                   # 4 variants x 16 frames, s32 image indices (0x145e08)
PAUSE = 0x31d478                                    # 7 excitements, s32 thresholds over rand & 0xFF (0x145e08)
VTABLE, UPDATE, APPLY, DRAW = 0x36ca18, 0x145c88, 0x145e08, 0x145fc0
PERIOD_AT = 0x145c8c                                # li a1, 5: the update's frame divisor
RANGE_HI, RANGE_LO = 0x145d00, 0x145d04             # lui / ori $1: the excitement range (cm)
OFFSET_AT, MASK_AT = 0x145dac, 0x145db0             # addiu v0, v0, 4; andi v0, v0, 7
EXCITED_AT = 0x145cdc                               # li v0, 7: the excitement of the race state
MATERIAL_FLAGS = 0x20001                            # 0x1458e0's crowd material flags (bit 0x20000: alpha)
SITES = {"images": "elf:0x1458e0", "ctor": "elf:0x145b28", "setup": "elf:0x145c00", "update": "elf:0x145c88",
         "apply": "elf:0x145e08", "draw": "elf:0x145fc0"}


class CrowdsError(Exception):
    pass


def _expect(elf, va, word, what):
    if elf.word(va) != word:
        raise CrowdsError("%s: 0x%x is not %s (0x%08x)" % (worldconf.ELF_PATH, va, what, elf.word(va)))


def rules(elf):
    """{frames, pause, period, range, offset, mask, excited} from SLUS_203.26 (@p elf: worldconf.Elf)."""
    for slot, fn in ((5, UPDATE), (7, DRAW)):
        _expect(elf, VTABLE + 4 * slot, fn, "CrowdBox's vtable entry %d" % slot)
    _expect(elf, PERIOD_AT, 0x24050005, "li a1, 5")
    _expect(elf, OFFSET_AT, 0x24420004, "addiu v0, v0, 4")
    _expect(elf, MASK_AT, 0x30420007, "andi v0, v0, 7")
    _expect(elf, EXCITED_AT, 0x24020007, "li v0, 7")
    hi, lo = elf.word(RANGE_HI), elf.word(RANGE_LO)
    if hi >> 16 != 0x3C01 or lo >> 16 != 0x3421:
        raise CrowdsError("%s: 0x%x is not the range's lui / ori" % (worldconf.ELF_PATH, RANGE_HI))
    rng = struct.unpack("<f", struct.pack("<I", (hi & 0xFFFF) << 16 | lo & 0xFFFF))[0]
    frames = [[elf.word(FRAMES + 64 * v + 4 * k) for k in range(CELLS)] for v in range(4)]
    pause = [elf.word(PAUSE + 4 * e) for e in range(7)]
    if not all(0 <= x < CELLS for row in frames for x in row) or not all(0 <= x <= 256 for x in pause) or \
            sorted(frames[0]) != list(range(CELLS)):        # the binding (build) shows every image once
        raise CrowdsError("%s: the crowd tables at 0x%x do not decode" % (worldconf.ELF_PATH, FRAMES))
    return {"frames": frames, "pause": pause, "period": 5, "range": rng, "offset": 4, "mask": 7, "excited": 7}


def build(world, up, out, sd, data, pbd_mod, scripts_mod, unsupported):
    """Adds CROWD.SSH's images to @p out's textures and binds the crowd models' materials to them; -> the crowds
    chunk (crowds.json's object) or None (no crowd on the course)."""
    h = pbd_mod.header(data)
    models, _ = pbd_mod.models(data, h)
    blocks, _ = pbd_mod.counted_lists(data, h["offsets"]["material_blocks"], h["counts"]["material_blocks"])
    pinst = pbd_mod.table(data, "instances", pbd_mod.decode_instance, pbd_mod.INSTANCE.size, h)
    crowd_models = {i for i, m in enumerate(models) if m["w_10"] & MODEL_CROWD_BIT}
    boxes = {}
    for n in range(len(sd["instances"])):
        e = scripts_mod.slot_effect(sd, n, scripts_mod.SLOT_START)
        if e < 0:
            continue
        for r in sd["effects"][e]:
            if len(r) >= 24 and struct.unpack_from("<2i", r) [0] == NODE_RECORD and \
                    struct.unpack_from("<i", r, 8)[0] == NODE_CROWD:
                boxes[n] = struct.unpack_from("<2i", r, 16)
    if not crowd_models and not boxes:
        return None
    elf_data = world.disc.read(worldconf.ELF_PATH)
    import hashlib
    if hashlib.sha256(elf_data).hexdigest() != worldconf.ELF_SHA256:
        unsupported.append({"source": "tricky:%s" % worldconf.ELF_PATH,
                            "what": "crowds: an unknown executable revision (the CrowdBox tables unread)"})
        return None
    rl = rules(worldconf.Elf(elf_data))
    shapes = ssh.read(world.disc.read(SSH_PATH))["shapes"]
    if len(shapes) != CELLS:
        raise CrowdsError("%s: %d images, CrowdBox's materials are %d" % (SSH_PATH, len(shapes), CELLS))
    import importer as imp
    prov = out.provenance
    tex = []
    for k, shape in enumerate(shapes):
        e = imp._texture_entry(shape, "image")
        e["name"] = "crowd.ssh:%s" % shape["name"]
        tex.append(len(out.textures))
        out.textures.append(e)
        prov["textures"].append({"id": "tricky:%s:shape:%d" % (SSH_PATH, k),
                                 "src": {"id": shape["name"], "format": ssh.image(shape)["type"]}})
    mat_ir = {p["id"]: k for k, p in enumerate(prov["materials"])}
    bound = {}
    for i in sorted(crowd_models):
        if len(blocks[i]) != CELLS:
            unsupported.append({"source": "tricky:%s.PBD:model:%d" % (up, i), "what": "crowds: a crowd model with "
                                "%d materials (CrowdBox draws 16): left as it is" % len(blocks[i])})
            continue
        for k, m in enumerate(blocks[i]):
            mi = mat_ir.get("tricky:%s.PBD:material:%d" % (up, m))
            if mi is None or bound.get(mi, k) != k:
                raise CrowdsError("%s: model %d's material %d is not one crowd cell" % (up, i, m))
            bound[mi] = k
    for mi, k in bound.items():         # 0x1458e0 gives each a random image; the port image k (frame 0, variant 0)
        mat = out.materials[mi]
        mat.update({"texture": tex[rl["frames"][0][k]], "texture2": -1, "blend": "cutout"})
        mat.pop("flip", None)
    ir_of = {p["id"]: k for k, p in enumerate(prov.get("instances", []))}
    insts, lost = [], 0
    for n, (rows, cols) in sorted(boxes.items()):
        iid = "tricky:%s.PBD:instance:%d" % (up, n)
        if rows * cols != CELLS or pinst[n]["model"] not in crowd_models or iid not in ir_of:
            lost += 1
            continue
        insts.append({"instance": iid, "rows": rows, "cols": cols})
    if lost:
        unsupported.append({"source": "tricky:%s.SSF" % up, "what": "crowds: %d CrowdBox nodes on an instance the "
                            "IR leaves out or not on a 16-material crowd model" % lost})
    unsupported.append({"source": "tricky:%s" % worldconf.ELF_PATH, "what": "crowds: the excitement's reaction "
                        "term (the crowd system's cheer level for the rider, CROWD.INF) and its race state 7 are not "
                        "ported: a human rider within range gives the reaction 0"})
    prov.setdefault("crowds", []).append({"id": "tricky:%s" % SSH_PATH, "src": {"instances": len(insts),
                                                                                "sites": SITES}})
    f32 = lambda x: "%08x" % struct.unpack("<I", struct.pack("<f", x))[0]
    return {"textures": tex, "frames": rl["frames"], "pause": rl["pause"], "period": rl["period"],
            "range": f32(rl["range"]), "offset": rl["offset"], "mask": rl["mask"],
            "materials": sorted(bound), "instances": insts}
