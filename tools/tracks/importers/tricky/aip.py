"""SSX Tricky's path file, <world>.aip (and the Showoff variant .sop): enough for the start lanes (TRICKY.md section 5).

Little-endian. Header (0x10): u32 0x0A0A0A0A, u32 group count (2), u32 offset of group A, u32 offset of group B,
both counted from 0x10. Group A (the AI paths):
  u32 path count, u32 start count, start count x u32 path index (the paths the race lanes start on, lane order)
  then per path: 7 u32 parameters (raw), u32 point count, u32 event count; f32[3] the start position;
  f32[6] the box (min xyz, max xyz); points x f32[4] (unit direction xyz, length): the path walks from the start
  along each direction for its length; events x (i32 type, i32 value, f32 start distance, f32 end distance).
Group B (the race lines) is kept raw here (T3 decodes it). decode() + encode() reproduce the file byte for byte.
"""
import struct

MAGIC = 0x0A0A0A0A


class AipError(ValueError):
    pass


def decode(data):
    magic, ngroups, off_a, off_b = struct.unpack_from("<4I", data, 0)
    if magic != MAGIC or ngroups != 2 or off_a != 0:
        raise AipError("unexpected AIP header %08x %d %d" % (magic, ngroups, off_a))
    o = 0x10
    npath, nstart = struct.unpack_from("<2I", data, o)
    starts = list(struct.unpack_from("<%dI" % nstart, data, o + 8))
    o += 8 + 4 * nstart
    paths = []
    for _ in range(npath):
        hdr = struct.unpack_from("<9i", data, o)
        npts, nev = hdr[7], hdr[8]
        o += 36
        start = struct.unpack_from("<3f", data, o)
        box = struct.unpack_from("<6f", data, o + 12)
        o += 36
        pts = [struct.unpack_from("<4f", data, o + 16 * k) for k in range(npts)]
        o += 16 * npts
        evs = [struct.unpack_from("<2i2f", data, o + 16 * k) for k in range(nev)]
        o += 16 * nev
        paths.append({"params": hdr[:7], "start": start, "box": box, "points": pts, "events": evs})
    if o != 0x10 + off_b:
        raise AipError("group A ends at 0x%x, the header says group B is at 0x%x" % (o, 0x10 + off_b))
    for i in starts:
        if i >= npath:
            raise AipError("start path %d of %d" % (i, npath))
    return {"starts": starts, "paths": paths, "group_b": data[o:]}


def encode(a):
    body = bytearray(struct.pack("<2I", len(a["paths"]), len(a["starts"])))
    body += struct.pack("<%dI" % len(a["starts"]), *a["starts"])
    for p in a["paths"]:
        body += struct.pack("<9i", *p["params"], len(p["points"]), len(p["events"]))
        body += struct.pack("<3f", *p["start"]) + struct.pack("<6f", *p["box"])
        for pt in p["points"]:
            body += struct.pack("<4f", *pt)
        for ev in p["events"]:
            body += struct.pack("<2i2f", *ev)
    return struct.pack("<4I", MAGIC, 2, 0, len(body)) + bytes(body) + a["group_b"]


def lanes(a):
    """[(lane, path index, start xyz, first direction xyz)] in lane order."""
    out = []
    for lane, i in enumerate(a["starts"]):
        p = a["paths"][i]
        if not p["points"]:
            raise AipError("start path %d has no points" % i)
        out.append((lane, i, p["start"], p["points"][0][:3]))
    return out
