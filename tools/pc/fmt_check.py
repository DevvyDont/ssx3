"""fmt_check: printf-family calls that pass fewer arguments than their format string reads.

    python3 tools/pc/fmt_check.py [--root FORK] [--elf ELF] [--syms SYMBOL_ADDRS] [--locale DIR] [-v] [--tsv FILE]
                                    [--baseline FILE]

Background (docs/port/QUIRKS.md): a call such as `sprintf2(line, "%s - %s", title)` built byte-identical because
the PS2 fed the missing argument from a register the call left set ($a3: the PS2 vararg save area holds every
argument register). On the host that argument is stack garbage. For each call of a formatter (sprintf / sprintf1 /
sprintf2 / usprintf / USTR_sprintf / cBXString_printf / cFont_*textf / bxLogPrint / printf / sscanf ..., and every
C name an asm label binds to one of them) in src/, host/drafts/ and pc/, the format argument is resolved: a string
literal, a `str_*` (or other) data symbol read from the retail ELF through config/symbol_addrs.txt, or a local
assigned once from one of those. Its conversions (`*` widths included, `%%` not) are counted and compared with the
arguments the call passes. Classes: SHORT (fewer arguments: a site), OK, MORE (extra arguments: harmless),
HOOKED (a SHORT call guarded by `if (!PC_HOOK_HANDLED(quirk_..., the missing value))`: the host's hook passes
it), MAYBE (the closest assignment of a local format is fine, an earlier one needs more: review), UNRESOLVED (the
format is computed: a parameter, a wrapper's argument; listed with -v for review). --locale DIR resolves game text
(`kT_` ids through cFELocale's hash) from the disc's DATA/LOCALE files extracted to scratch; without it those count
as UNRESOLVED.
FORK defaults to the workspace's ssx3/, ELF to FORK/disc/SLUS_207.72 (the user's disc: read, never copied into git).
Read-only. Prints counts; -v lists SHORT, MAYBE and UNRESOLVED sites. Exit 1 when SHORT is not empty and not baselined
(--baseline FILE: one `file:line` per line, a reason after `#`).
"""
import argparse, os, re, struct, sys

# symbol -> (format argument index, format width 1 narrow / 2 wide / 0 either, scanf)
FORMATTERS = {
    'sprintf': (1, 1, False), 'printf': (0, 1, False), 'fprintf': (1, 1, False), 'snprintf': (2, 1, False),
    'sprintf1': (1, 2, False), 'sprintf2': (1, 1, False), 'usprintf': (1, 1, False), 'USTR_sprintf': (1, 2, False),
    'cBXString_printf': (1, 1, False), 'bxLogPrint': (0, 1, False), 'kprintf': (0, 1, False),
    'textf__5cFontffPCce': (3, 1, False), 'centertextf__5cFontffPCce': (3, 1, False), 'righttextf__5cFontffPCce': (3, 1, False),
    'error__15cInputMapParserPCce': (1, 1, False), 'DEBUG_trace': (0, 1, False), 'BuddyApi_debugPrintf': (1, 1, False),
    'sscanf': (1, 1, True),
}
# the same formatters called as methods (`font->textf(x, y, fmt, ..)`): no object among the arguments
METHODS = {'textf': 'textf__5cFontffPCce', 'centertextf': 'centertextf__5cFontffPCce', 'righttextf': 'righttextf__5cFontffPCce',
           'printf': 'cBXString_printf', 'error': 'error__15cInputMapParserPCce'}
METHOD_CALL = re.compile(r'(->|\.|(?<![\w.>:~]))\s*(' + '|'.join(METHODS) + r')\s*\(')
METHOD_HOME = re.compile(r'^\w[^\n;]*\b(cFont\w*|cBXString|cInputMapParser)::~?\w+\s*\([^;{]*\)[^;{]*\{|^\w[^\n;=]*\)\s*\{',
                         re.M)
DECL_PREV = re.compile(r'(?:\b(?:void|int|char|short|long|unsigned|signed|const|float|double|size_t|extern|static|'
                       r'inline|wchar_t|u16|u8|s32|u32)\s*\**|\*)\s*$')

def strip_comments(src):
    out, i, n = [], 0, len(src)
    while i < n:
        c = src[i]
        if src.startswith('//', i):
            j = src.find('\n', i)
            j = n if j < 0 else j
            i = j
        elif src.startswith('/*', i):
            j = src.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r'[^\n]', ' ', src[i:j]))
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and src[j] != c:
                j += 2 if src[j] == '\\' else 1
            out.append(src[i:j + 1])
            i = j + 1
        else:
            out.append(c)
            i += 1
    return ''.join(out)

def split_args(text, start):
    """text[start] == '(': returns (args list, end index) splitting on top-level commas."""
    depth, i, args, cur = 0, start, [], []
    n = len(text)
    while i < n:
        c = text[i]
        if c in '"\'':
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == '\\' else 1
            cur.append(text[i:j + 1])
            i = j + 1
            continue
        if c in '([{':
            depth += 1
            if depth == 1:
                i += 1
                continue
        elif c in ')]}':
            depth -= 1
            if depth == 0:
                a = ''.join(cur).strip()
                if a or args:
                    args.append(a)
                return args, i
        elif c == ',' and depth == 1:
            args.append(''.join(cur).strip())
            cur = []
            i += 1
            continue
        cur.append(c)
        i += 1
    return None, n

def count_conversions(fmt, scanf):
    n, i, L = 0, 0, len(fmt)
    while i < L:
        if fmt[i] != '%':
            i += 1
            continue
        i += 1
        if i < L and fmt[i] == '%':
            i += 1
            continue
        suppress = False
        while i < L and fmt[i] in '-+ #0*.0123456789hlLqjzt':
            if fmt[i] == '*':
                if scanf:
                    suppress = True
                else:
                    n += 1
            i += 1
        if scanf and i < L and fmt[i] == '[':
            j = fmt.find(']', i + 2)
            i = j if j > 0 else L
        if i < L:
            if not suppress:
                n += 1
            i += 1
    return n

class Elf:
    def __init__(self, path):
        self.data = open(path, 'rb').read()
        d = self.data
        phoff, = struct.unpack_from('<I', d, 0x1C)
        phentsize, phnum = struct.unpack_from('<HH', d, 0x2A)
        self.segs = []
        for k in range(phnum):
            p_type, off, vaddr, _, filesz, _, _, _ = struct.unpack_from('<8I', d, phoff + k * phentsize)
            if p_type == 1:
                self.segs.append((vaddr, off, filesz))

    def word(self, addr):
        for vaddr, off, size in self.segs:
            if vaddr <= addr < vaddr + size - 3:
                return struct.unpack_from('<I', self.data, off + addr - vaddr)[0]
        return None

    def mapped(self, addr):
        return any(v <= addr < v + n for v, _, n in self.segs)

    def string(self, addr, deref=True):
        """The NUL-terminated (narrow or UTF-16) string at @p addr; a pointer variable is followed once."""
        if deref:
            s, w = self.string(addr, False)
            ptr = self.word(addr)
            if (s is None or any(ord(c) < 0x20 and c not in '\n\t\r' for c in s) or s == '') and ptr and \
                    self.mapped(ptr):
                return self.string(ptr, False)
            return s, w
        for vaddr, off, size in self.segs:
            if vaddr <= addr < vaddr + size:
                o = off + addr - vaddr
                if self.data[o + 1:o + 2] == b'\0' and self.data[o:o + 1] != b'\0':
                    w = []
                    while o + 1 < len(self.data):
                        ch, = struct.unpack_from('<H', self.data, o)
                        if ch == 0:
                            break
                        w.append(chr(ch))
                        o += 2
                    return ''.join(w), 2
                e = self.data.find(b'\0', o)
                return self.data[o:e].decode('latin-1'), 1
        return None, 0

def hash32(s):
    h = 0
    for ch in s.encode('latin-1'):
        h = ((h << 4) + ch) & 0xFFFFFFFF
        top = h & 0xF0000000
        if top:
            h = (h ^ (top >> 23)) ^ top
    return h

def load_locale(d):
    """{hash: text} from the disc's DATA/LOCALE/*.LOC (LOCT: {hash, index} pairs; LOCL: offsets to UTF-16)."""
    out = {}
    for fn in sorted(os.listdir(d)) if d and os.path.isdir(d) else []:
        b = open(os.path.join(d, fn), 'rb').read()
        if b[:4] != b'LOCH':
            continue
        locl, = struct.unpack_from('<I', b, 0x10)
        count, = struct.unpack_from('<I', b, locl + 12)
        offs = struct.unpack_from('<%dI' % count, b, locl + 16)
        for k in range(count):
            h, idx = struct.unpack_from('<II', b, 0x24 + 8 * k)
            o = locl + offs[idx]
            e = o
            while b[e:e + 2] != b'\0\0':
                e += 2
            out.setdefault(h, b[o:e].decode('utf-16-le'))
    return out

def c_literal(s):
    s = s.strip()
    parts = re.findall(r'L?"((?:[^"\\]|\\.)*)"', s)
    if not parts or re.sub(r'L?"(?:[^"\\]|\\.)*"', '', s).strip():
        return None
    return bytes(''.join(parts), 'latin-1').decode('unicode_escape')

def main():
    here = os.path.dirname(os.path.abspath(__file__))
    ap = argparse.ArgumentParser()
    ap.add_argument('--root', default=os.path.join(here, '..', '..'))
    ap.add_argument('--elf')
    ap.add_argument('--syms')
    ap.add_argument('--baseline')
    ap.add_argument('--locale', help="the disc's DATA/LOCALE folder (extracted to scratch): game-text formats")
    ap.add_argument('--tsv')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    root = os.path.abspath(a.root)
    elf = Elf(a.elf or os.path.join(root, 'disc', 'SLUS_207.72'))
    syms = {}
    for line in open(a.syms or os.path.join(root, 'config', 'symbol_addrs.txt')):
        m = re.match(r'\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]+)', line)
        if m:
            syms[m.group(1)] = int(m.group(2), 16)
    def addr_of(sym):
        if sym in syms:
            return syms[sym]
        m = re.fullmatch(r'D_([0-9A-Fa-f]{8})(?:_\w+)?', sym)
        return int(m.group(1), 16) if m else None
    loc = load_locale(a.locale)
    files = []
    for top in ('src', 'host/drafts', 'pc'):
        for dp, _, fns in os.walk(os.path.join(root, top)):
            files += [os.path.join(dp, f) for f in fns if f.endswith(('.c', '.cpp', '.h', '.inc'))]
    files.sort()
    texts = {}
    names = dict(FORMATTERS)
    label = re.compile(r'\b([A-Za-z_]\w*)\s*\([^;{]*?\)\s*__asm__\s*\(\s*"([A-Za-z_]\w*)"\s*\)')
    dlabel = re.compile(r'\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*__asm__\s*\(\s*"([A-Za-z_]\w*)"\s*\)')
    for f in files:
        t = strip_comments(open(f, encoding='latin-1').read())
        texts[f] = t
        for m in dlabel.finditer(t):
            if m.group(1) not in syms and m.group(2) in syms:
                syms[m.group(1)] = syms[m.group(2)]
        for m in label.finditer(t):
            if m.group(2) in FORMATTERS and m.group(1) not in names:
                names[m.group(1)] = FORMATTERS[m.group(2)]
    maybe = [0]

    def resolve1(expr):
        """A format expression with no locals: a literal, a ternary of literals, a data symbol, game text."""
        fmt = c_literal(expr)
        if fmt is not None:
            return fmt, 'literal'
        tm = re.fullmatch(r'[^?]*\?\s*(L?"(?:[^"\\]|\\.)*")\s*:\s*(L?"(?:[^"\\]|\\.)*")\s*', expr, re.S)
        if tm:
            f1, f2 = c_literal(tm.group(1)), c_literal(tm.group(2))
            return max((f1, f2), key=lambda x: count_conversions(x, False)), 'ternary literal (the larger)'
        e = re.sub(r'^\(\s*(?:const\s+)?(?:unsigned\s+)?\w+\s*\**\s*\)\s*', '', expr).strip()
        e = re.sub(r'^&\s*(\w+)\s*(?:\[\s*0\s*\])?$', r'\1', e)
        if re.fullmatch(r'[A-Za-z_]\w*', e) and addr_of(e) is not None:
            txt, _ = elf.string(addr_of(e))
            if txt is not None and (not txt.startswith('kT_') or '%' in txt):
                return txt, e
        for sym in re.findall(r'\b[A-Za-z_]\w*\b', expr):
            if addr_of(sym) is not None and loc:
                key, _ = elf.string(addr_of(sym))
                if key and key.startswith('kT_') and hash32(key) in loc:
                    return loc[hash32(key)], 'text ' + key
        return None, None

    def resolve(expr, t, pos, depth):
        fmt, how = resolve1(expr)
        e = re.sub(r'^\(\s*(?:const\s+)?(?:unsigned\s+)?\w+\s*\**\s*\)\s*', '', expr).strip()
        if fmt is not None or depth > 1 or not re.fullmatch(r'[A-Za-z_]\w*', e):
            return fmt, how
        # a local: every assignment (or strcpy into it) between the function's start and the call; all must resolve
        fs = max(t.rfind('\n}', 0, pos), 0)
        body = t[fs:pos]
        vals = re.findall(r'(?<![\w.>])' + re.escape(e) + r'\s*=\s*([^;=][^;]*);', body)
        for cm in re.finditer(r'\bstrcpy\w*\s*\(', body):
            args, _ = split_args(body, cm.end() - 1)
            if args and len(args) == 2 and re.sub(r'^\(.*?\)\s*', '', args[0]).strip() == e:
                vals.append(args[1])
        if not vals:
            return None, None
        # the closest assignment before the call decides; a larger need from an earlier one is listed as MAYBE
        last_pos, last = -1, None
        for v in vals:
            p2 = body.rfind(v)
            if p2 > last_pos:
                last_pos, last = p2, v
        f, h = resolve(last.strip(), t, pos, depth + 1)
        if f is None:
            return None, None
        most = count_conversions(f, False)
        for v in vals:
            f2, _ = resolve(v.strip(), t, pos, depth + 1)
            if f2 is not None:
                most = max(most, count_conversions(f2, False))
        maybe[0] = most
        return f, 'local %s (the closest of %d assignments) %s' % (e, len(vals), h)

    call = re.compile(r'\b(' + '|'.join(sorted(names, key=len, reverse=True)) + r')\s*\(')
    base = set()
    if a.baseline and os.path.exists(a.baseline):
        base = {l.split('#')[0].strip() for l in open(a.baseline) if l.split('#')[0].strip()}
    counts = {'HOOKED': 0, 'MAYBE': 0, 'SHORT': 0, 'OK': 0, 'MORE': 0, 'UNRESOLVED': 0}
    rows = []
    for f in files:
        t = texts[f]
        rel = os.path.relpath(f, root)
        sites = [(m, m.group(1), names[m.group(1)]) for m in call.finditer(t)]
        for m in METHOD_CALL.finditer(t):
            c = METHODS[m.group(2)]
            if not m.group(1):          # a call on `this`: only inside the class itself
                home = [h.group(1) for h in METHOD_HOME.finditer(t, max(0, t.rfind('\n}', 0, m.start())), m.start())]
                g = re.search(r'__C?(\d+)(\w+)', c)     # textf__5cFontffPCce: the class's length, its name
                if not home or not home[-1] or not home[-1].startswith(g[2][:int(g[1])] if g else c.split('_')[0]):
                    continue
            idx, width, scanf = FORMATTERS[c]
            sites.append((m, m.group(2), (idx - 1, width, scanf)))
        for m, callee, spec in sorted(sites, key=lambda s: s[0].start()):
            ls = t.rfind('\n', 0, m.start()) + 1
            if t[ls:m.start()].lstrip().startswith('#'):
                continue
            if DECL_PREV.search(t[max(0, m.start() - 40):m.start()]):
                continue
            args, end = split_args(t, m.end() - 1)
            if args is None:
                continue
            after = t[end + 1:end + 40].lstrip()
            if after.startswith('{') or after.startswith('__asm__'):
                continue
            idx, width, scanf = spec
            line = t.count('\n', 0, m.start()) + 1
            if len(args) <= idx:
                continue
            fexpr = args[idx]
            maybe[0] = 0
            fmt, how = resolve(fexpr, t, m.start(), 0)
            if fmt is None:
                counts['UNRESOLVED'] += 1
                rows.append(('UNRESOLVED', rel, line, callee, fexpr, '', len(args) - idx - 1, ''))
                continue
            need = count_conversions(fmt, scanf)
            have = len(args) - idx - 1
            cls = 'SHORT' if have < need else 'MORE' if have > need else 'OK'
            if cls != 'SHORT' and have < maybe[0]:
                cls = 'MAYBE'
            back = t[max(0, m.start() - 300):m.start()]
            hk = back.rfind('PC_HOOK_HANDLED(')
            if cls == 'SHORT' and hk >= 0 and ';' not in back[hk:] and '}' not in back[hk:]:
                cls = 'HOOKED'      # the PS2's call, guarded: the host's hook passes the value (QUIRKS.md)
            counts[cls] += 1
            rows.append((cls, rel, line, callee, how, fmt, have, need))
    newshort = [r for r in rows if r[0] == 'SHORT' and '%s:%d' % (r[1], r[2]) not in base]
    if a.tsv:
        with open(a.tsv, 'w') as o:
            o.write('class\tfile\tline\tcall\tformat_from\tformat\tpassed\tneeds\n')
            for r in rows:
                o.write('\t'.join(str(x).replace('\t', ' ').replace('\n', '\\n') for x in r) + '\n')
    if a.v or newshort:
        for r in rows:
            if r[0] == 'SHORT' or (a.v and r[0] in ('UNRESOLVED', 'MAYBE')):
                fm = r[5].replace('\n', '\\n')
                print('%-10s %s:%d  %s  fmt %s %r: passes %s, needs %s' % (r[0], r[1], r[2], r[3], r[4], fm, r[6],
                                                                            r[7]))
    print('fmt_check: %d calls: %d SHORT (%d not baselined), %d HOOKED, %d OK, %d MORE, %d MAYBE, %d UNRESOLVED' % (
        len(rows), counts['SHORT'], len(newshort), counts['HOOKED'], counts['OK'], counts['MORE'], counts['MAYBE'],
        counts['UNRESOLVED']))
    return 1 if newshort else 0

if __name__ == '__main__':
    sys.exit(main())
