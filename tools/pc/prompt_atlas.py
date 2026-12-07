#!/usr/bin/env python3
"""Button prompt atlases for the PC port (round K1): one PNG per controller family from the user's icon pack.

    python3 tools/pc/prompt_atlas.py PACK_DIR -o ssx3/pc/assets/prompts [--cell 128]

PACK_DIR is the "FREE Input Prompts Pack" by juliocacko (https://juliocacko.gumroad.com/l/free-input-pack, CC0 1.0
Universal), unzipped: XGamepad/, P4Gamepad/, P5Gamepad/, SGamepad/, Keyboard_Mouse/. The pack is read in place and
only the icons the game uses are written, scaled into cells of --cell pixels (box filter, premultiplied):

  prompts_xbox.png, prompts_ps4.png, prompts_ps5.png, prompts_switch.png: 4 x 4 cells in the order of kPadCells
      (the face buttons by label in SDL_GamepadButtonLabel order, then Select, Start, the sticks, the d-pad and the
      shoulders), each family's Default theme, the coloured face buttons;
  prompts_keyboard.png + prompts_keyboard.txt: the Dark theme's keys, 16 cells a row; the .txt lists
      "<SDL scancode> <cell>" for every key a cell shows (SDL scancodes are USB HID usages).

Each atlas is padded to power-of-two sides (the host back ends' textures are), the cells row-major from the top left;
the host takes the cell size from the width and the column count (4 for the pads, 16 for the keyboard).

The host (host/gfx/prompts.cpp) maps the game's PS2 button pictures onto these cells; notes/port/INPUT.md
("Button prompts") has the design. The output is the pack's own CC0 art, so it may be committed to the fork.
"""
import argparse
import os
import struct
import sys
import zlib

# The gamepad cells: (role, {family: file in <family dir>/Default}).
PAD_DIRS = {"xbox": "XGamepad", "ps4": "P4Gamepad", "ps5": "P5Gamepad", "switch": "SGamepad"}
kPadCells = [
    ("label A / Cross", {"xbox": "T_X_A_Color", "ps4": "T_P4_Cross_Color", "ps5": "T_P5_Cross_Color",
                         "switch": "T_S_A"}),
    ("label B / Circle", {"xbox": "T_X_B_Color", "ps4": "T_P4_Circle_Color", "ps5": "T_P5_Circle_Color",
                          "switch": "T_S_B"}),
    ("label X / Square", {"xbox": "T_X_X_Color", "ps4": "T_P4_Square_Color", "ps5": "T_P5_Square_Color",
                          "switch": "T_S_X"}),
    ("label Y / Triangle", {"xbox": "T_X_Y_Color", "ps4": "T_P4_Triangle_Color", "ps5": "T_P5_Triangle_Color",
                            "switch": "T_S_Y"}),
    ("Select (Back)", {"xbox": "T_X_Share", "ps4": "T_P4_Share", "ps5": "T_P5_Share", "switch": "T_S_Minus"}),
    ("Start", {"xbox": "T_X_X", "ps4": "T_P4_Options", "ps5": "T_P5_Options", "switch": "T_S_Plus"}),
    ("left stick", {"xbox": "T_X_L", "ps4": "T_P4_L", "ps5": "T_P5_L", "switch": "T_S_L"}),
    ("right stick", {"xbox": "T_X_R", "ps4": "T_P4_R", "ps5": "T_P5_R", "switch": "T_S_R"}),
    ("d-pad", {"xbox": "T_X_Dpad", "ps4": "T_P4_Dpad", "ps5": "T_P5_Dpad", "switch": "T_S_Dpad"}),
    ("L1", {"xbox": "T_X_LB", "ps4": "T_P4_L1", "ps5": "T_P5_L1", "switch": "T_S_LB"}),
    ("R1", {"xbox": "T_X_RB", "ps4": "T_P4_R1", "ps5": "T_P5_R1", "switch": "T_S_RB"}),
    ("L2", {"xbox": "T_X_LT", "ps4": "T_P4_L2", "ps5": "T_P5_L2", "switch": "T_S_LT"}),
    ("R2", {"xbox": "T_X_RT", "ps4": "T_P4_R2", "ps5": "T_P5_R2", "switch": "T_S_RT"}),
]

# The keyboard cells: (file in Keyboard_Mouse/Dark without "_Key_Dark.png", [SDL scancodes]). The scancodes are
# SDL3's SDL_Scancode values (SDL_scancode.h). Keys with no icon of their own share the nearest one (keypad digits
# the digits, right Shift / Ctrl / Alt the left ones, "," / "." the pack's "<" / ">" keys).
kKeyCells = [("%s" % c, [4 + i]) for i, c in enumerate("ABCDEFGHIJKLMNOPQRSTUVWXYZ")]
kKeyCells += [("1", [30, 89]), ("2", [31, 90]), ("3", [32, 91]), ("3_Key_Dark-1", [33, 92]),   # the pack's "4"
              ("5", [34, 93]), ("6", [35, 94]), ("7", [36, 95]), ("8", [37, 96]), ("9", [38, 97]),
              ("0", [39, 98])]
kKeyCells += [("Enter", [40, 88]), ("Esc", [41]), ("BackSpace", [42]), ("Tab", [43]), ("Space", [44]),
              ("Minus", [45, 86]), ("Plus", [46, 87]), ("Brackets_L", [47]), ("Brackets_R", [48]),
              ("Slash", [56, 84]), ("Semicolon", [51]), ("Quotation", [52]), ("Tilde", [53]),
              ("Keyboard_R_Key_Dark-1", [54]), ("Keyboard_R", [55, 99]), ("CapsLock", [57])]
kKeyCells += [("F%d" % (i + 1), [58 + i]) for i in range(12)]
kKeyCells += [("PrtScrn", [70]), ("Ins", [73]), ("Home", [74]), ("PageUp", [75]), ("Del", [76]), ("End", [77]),
              ("PageDown", [78]), ("Right", [79]), ("Left", [80]), ("Down", [81]), ("Up", [82]),
              ("NumLock", [83]), ("Asterisk", [85]), ("Crtl", [224, 228]), ("Shift", [225, 229]),
              ("Alt", [226, 230]), ("../Blanks/T_Blank_Black_Normal.png", [0])]   # 0: any other key


def read_png(path):
    """A non-interlaced 8-bit RGBA / RGB PNG -> (width, height, rows of RGBA bytes)."""
    with open(path, "rb") as f:
        d = f.read()
    if d[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("%s: not a PNG" % path)
    p, idat, w = 8, b"", 0
    while p < len(d):
        n, t = struct.unpack_from(">I4s", d, p)
        body = d[p + 8:p + 8 + n]
        if t == b"IHDR":
            w, h, depth, ctype, _, _, inter = struct.unpack(">IIBBBBB", body)
            if depth != 8 or ctype not in (2, 6) or inter:
                raise ValueError("%s: unsupported PNG (depth %d, colour type %d)" % (path, depth, ctype))
            bpp = 4 if ctype == 6 else 3
        elif t == b"IDAT":
            idat += body
        p += 12 + n
    raw = zlib.decompress(idat)
    stride = w * bpp
    rows, prev = [], bytearray(stride)
    for y in range(h):
        ft = raw[y * (stride + 1)]
        cur = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = cur[i - bpp] if i >= bpp else 0
            b = prev[i]
            c = prev[i - bpp] if i >= bpp else 0
            if ft == 1:
                cur[i] = (cur[i] + a) & 255
            elif ft == 2:
                cur[i] = (cur[i] + b) & 255
            elif ft == 3:
                cur[i] = (cur[i] + ((a + b) >> 1)) & 255
            elif ft == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                cur[i] = (cur[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(bytes(cur) if bpp == 4 else bytes(v for x in range(w) for v in (*cur[x * 3:x * 3 + 3], 255)))
        prev = cur
    return w, h, rows


def write_png(path, w, h, rgba):
    raw = b"".join(b"\0" + bytes(rgba[y * w * 4:(y + 1) * w * 4]) for y in range(h))

    def chunk(t, b):
        return struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b) & 0xFFFFFFFF)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def scaled(path, cell):
    """The icon box-filtered (alpha-premultiplied) to fit cell x cell, centred: cell * cell * 4 RGBA bytes."""
    w, h, rows = read_png(path)
    s = max(w, h) / cell
    tw, th = max(1, round(w / s)), max(1, round(h / s))
    ox, oy = (cell - tw) // 2, (cell - th) // 2
    out = bytearray(cell * cell * 4)
    for ty in range(th):
        y0, y1 = ty * s, (ty + 1) * s
        for tx in range(tw):
            x0, x1 = tx * s, (tx + 1) * s
            acc = [0.0, 0.0, 0.0, 0.0]
            area = 0.0
            yy = int(y0)
            while yy < y1 and yy < h:
                wy = min(y1, yy + 1) - max(y0, yy)
                r = rows[yy]
                xx = int(x0)
                while xx < x1 and xx < w:
                    wt = wy * (min(x1, xx + 1) - max(x0, xx))
                    a = r[xx * 4 + 3] * wt
                    acc[0] += r[xx * 4] * a
                    acc[1] += r[xx * 4 + 1] * a
                    acc[2] += r[xx * 4 + 2] * a
                    acc[3] += a
                    area += wt
                    xx += 1
                yy += 1
            o = ((oy + ty) * cell + ox + tx) * 4
            if acc[3] > 0:
                out[o:o + 4] = bytes((round(acc[0] / acc[3]), round(acc[1] / acc[3]), round(acc[2] / acc[3]),
                                      round(acc[3] / area)))
    return out


def atlas(files, cell, cols, path):
    nrows = (len(files) + cols - 1) // cols
    w, h = cols * cell, 1
    while h < nrows * cell:     # power-of-two sides
        h *= 2
    img = bytearray(w * h * 4)
    for i, f in enumerate(files):
        icon = scaled(f, cell)
        cx, cy = (i % cols) * cell, (i // cols) * cell
        for y in range(cell):
            o = ((cy + y) * w + cx) * 4
            img[o:o + cell * 4] = icon[y * cell * 4:(y + 1) * cell * 4]
    write_png(path, w, h, img)
    return w, h


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("pack", help="the unzipped icon pack (XGamepad/, P4Gamepad/, ... Keyboard_Mouse/)")
    ap.add_argument("-o", "--out", required=True, help="output directory (the fork's pc/assets/prompts)")
    ap.add_argument("--cell", type=int, default=128, help="cell size in pixels (default 128)")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    for fam, d in PAD_DIRS.items():
        files = [os.path.join(a.pack, d, "Default", c[1][fam] + ".png") for c in kPadCells]
        w, h = atlas(files, a.cell, 4, os.path.join(a.out, "prompts_%s.png" % fam))
        print("prompts_%s.png %dx%d, %d cells" % (fam, w, h, len(files)))
    kdir = os.path.join(a.pack, "Keyboard_Mouse", "Dark")
    files = [os.path.join(kdir, n if n.endswith(".png") else "T_%s%s" % (n, ".png" if n.endswith("-1") else
                                                                        "_Key_Dark.png")) for n, _ in kKeyCells]
    w, h = atlas(files, a.cell, 16, os.path.join(a.out, "prompts_keyboard.png"))
    with open(os.path.join(a.out, "prompts_keyboard.txt"), "w") as f:
        f.write("# SDL scancode, cell (row-major, 16 a row) of prompts_keyboard.png (scancode 0: a key with no "
                "icon); tools/pc/prompt_atlas.py\n")
        for i, (n, codes) in enumerate(kKeyCells):
            for c in codes:
                f.write("%d %d\n" % (c, i))
    print("prompts_keyboard.png %dx%d, %d cells" % (w, h, len(files)))


if __name__ == "__main__":
    sys.exit(main())
