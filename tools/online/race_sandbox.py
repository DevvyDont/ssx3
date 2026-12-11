#!/usr/bin/env python3
"""race_sandbox.py: the race servers' sandbox (round P12; notes/online/ALPHA.md P12, OPS.md section 15; Linux).

The hub (hub_stub.py --sandbox PATH) starts every race server through this launcher. It applies a Landlock ruleset to
itself, unprivileged, then execs the race server, which keeps the ruleset (and so does anything it starts):
- read and execute: the system's programs and libraries (/usr, /lib*, /bin, /sbin) and the race server's own folder
  (the release, /opt/ssx3 on the alpha VPS); read only: /etc and each --ro PATH (the disc's folder, /discs);
- read and write: the race's own folder (--race: runs/<race>/) and /tmp, with no execute, no symlinks, sockets,
  FIFOs or device nodes; /dev/null; the server's own /proc/<pid> (soft-dirty tracking: pagemap, clear_refs);
- nothing else: not the hub's state/ (its token key, accounts, results.db), crash/, the other races' folders or the
  website's socket folder (no file made or removed there: LANDLOCK_ACCESS_FS_MAKE_SOCK and REMOVE_FILE are handled and
  granted nowhere but the race's folder and /tmp, MAKE_SOCK not even there);
- Landlock's own rules beyond the files: a sandboxed process cannot ptrace (or read the /proc memory, environment or
  file descriptors of) a process outside its domain, the hub included; each race is its own domain.
With the kernel's ABI (landlock_create_ruleset's LANDLOCK_CREATE_RULESET_VERSION) every right it knows is handled:
REFER (ABI 2), TRUNCATE (3), TCP bind and connect (4: none granted; the race server speaks UDP only), IOCTL_DEV (5),
the abstract Unix socket and signal scopes (6: no signal to the hub), RESOLVE_UNIX (9: no connect to a pathname socket
made outside the domain). Not handled: ABI 10's UDP rights (the server answers every client's address and port) and
the newer permission flags; the launcher logs the ABI it found.

Landlock cannot stop a connect() to a pathname Unix socket before ABI 9 (the alpha VPS's kernel 6.1 has ABI 2): the
hub's sockets keep their own guards (the internal API: its bearer secret; the admin socket: --admin-uid).

Python and not C: the hub's image has Python already, the release ships it as text beside hub_stub.py (no compiler,
target or ABI of its own to build), and it is as safe: the kernel enforces the ruleset, the launcher is single-threaded
when it calls landlock_restrict_self (Landlock binds the calling thread; execve keeps it), and it runs with -I.

    python3 -I race_sandbox.py --race DIR [--ro PATH]... [--rw PATH]... [--optional] -- EXE [ARG...]
    python3 -I race_sandbox.py --abi                     # prints the kernel's Landlock ABI; exit 1 when none
    python3 -I race_sandbox.py --self-test [--box] [--as-abi N]   # each denial proven; exit 1 on a failure

--optional (dev machines without Landlock only, never the alpha VPS) runs the server unsandboxed, logged, when the
kernel has no Landlock; without it the launcher refuses (exit 3) and the race does not start. --self-test makes
scratch folders shaped like the container's (state/, crash/, runs/, web/sock/, discs/) in a temp folder; --box uses
the container's own paths (/state, /crash, /runs, /web/sock, /discs, /opt/ssx3: tools/online/vps/sandbox_check.sh
mounts scratch folders there, never the box's real ones; it refuses a /state that holds a hub's state file).
--as-abi N (the self-test only) handles only ABI N's rights, as a kernel of that ABI would (the alpha VPS's: 2).
"""
import ast, ctypes, errno, os, shutil, socket, stat, sys, tempfile

SYS_CREATE, SYS_ADD, SYS_RESTRICT = 444, 445, 446      # the same on every architecture (asm-generic)
VERSION_FLAG = 1                                       # LANDLOCK_CREATE_RULESET_VERSION
RULE_PATH_BENEATH = 1
PR_SET_NO_NEW_PRIVS, PR_SET_PTRACER, PTRACER_ANY = 38, 0x59616d61, 0xFFFFFFFFFFFFFFFF

# include/uapi/linux/landlock.h
EXECUTE, WRITE_FILE, READ_FILE, READ_DIR = 1 << 0, 1 << 1, 1 << 2, 1 << 3
REMOVE_DIR, REMOVE_FILE, MAKE_CHAR, MAKE_DIR = 1 << 4, 1 << 5, 1 << 6, 1 << 7
MAKE_REG, MAKE_SOCK, MAKE_FIFO, MAKE_BLOCK, MAKE_SYM = 1 << 8, 1 << 9, 1 << 10, 1 << 11, 1 << 12
REFER, TRUNCATE, IOCTL_DEV, RESOLVE_UNIX = 1 << 13, 1 << 14, 1 << 15, 1 << 16
NET_BIND_TCP, NET_CONNECT_TCP = 1 << 0, 1 << 1
SCOPE_ABSTRACT_UNIX, SCOPE_SIGNAL = 1 << 0, 1 << 1
FILE_RIGHTS = EXECUTE | WRITE_FILE | READ_FILE | TRUNCATE | IOCTL_DEV     # the rights a rule on a file may hold

RO = READ_FILE | READ_DIR
ROX = RO | EXECUTE
RW = RO | WRITE_FILE | REMOVE_DIR | REMOVE_FILE | MAKE_DIR | MAKE_REG | REFER | TRUNCATE
SYSTEM_ROX = ("/usr", "/lib", "/lib32", "/lib64", "/libx32", "/bin", "/sbin")
SYSTEM_RO = ("/etc", "/sys/devices/system/cpu")      # (ld.so.cache, localtime; glibc's CPU count)
DEV_RW = ("/dev/null",)
DEV_RO = ("/dev/urandom", "/dev/random", "/dev/zero")
NAMES = [(EXECUTE, "execute"), (WRITE_FILE, "write_file"), (READ_FILE, "read_file"), (READ_DIR, "read_dir"),
         (REMOVE_DIR, "remove_dir"), (REMOVE_FILE, "remove_file"), (MAKE_CHAR, "make_char"), (MAKE_DIR, "make_dir"),
         (MAKE_REG, "make_reg"), (MAKE_SOCK, "make_sock"), (MAKE_FIFO, "make_fifo"), (MAKE_BLOCK, "make_block"),
         (MAKE_SYM, "make_sym"), (REFER, "refer"), (TRUNCATE, "truncate"), (IOCTL_DEV, "ioctl_dev"),
         (RESOLVE_UNIX, "resolve_unix")]

_libc = ctypes.CDLL(None, use_errno=True)
_libc.syscall.restype = ctypes.c_long
_libc.prctl.argtypes = [ctypes.c_int, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_ulong]


class RulesetAttr(ctypes.Structure):
    _fields_ = [("handled_access_fs", ctypes.c_uint64), ("handled_access_net", ctypes.c_uint64),
                ("scoped", ctypes.c_uint64)]


class PathBeneath(ctypes.Structure):
    _pack_ = 1
    _fields_ = [("allowed_access", ctypes.c_uint64), ("parent_fd", ctypes.c_int32)]


def abi():
    """@return the kernel's Landlock ABI version, or -errno (ENOSYS: not built; EOPNOTSUPP: not enabled at boot;
    EPERM: refused, e.g. a seccomp profile that does not list the call)"""
    v = _libc.syscall(ctypes.c_long(SYS_CREATE), None, ctypes.c_size_t(0), ctypes.c_uint32(VERSION_FLAG))
    return v if v >= 0 else -ctypes.get_errno()


def handled(v):
    """@return (fs, net, scoped, attr_size): every right ABI v knows, of those this launcher handles"""
    fs = (MAKE_SYM << 1) - 1
    if v >= 2:
        fs |= REFER
    if v >= 3:
        fs |= TRUNCATE
    if v >= 5:
        fs |= IOCTL_DEV
    if v >= 9:
        fs |= RESOLVE_UNIX
    net = NET_BIND_TCP | NET_CONNECT_TCP if v >= 4 else 0
    scoped = SCOPE_ABSTRACT_UNIX | SCOPE_SIGNAL if v >= 6 else 0
    size = 24 if v >= 6 else 16 if v >= 4 else 8
    return fs, net, scoped, size


def rights_text(r):
    return "+".join(n for b, n in NAMES if r & b) or "-"


def policy(exe, race, ro=(), rw=()):
    """The ruleset's rules for a race server: [(path, rights, why)], in order. A path that does not exist: the
    system's and --ro / --rw's get no rule (logged), the race's own folder, the release or /tmp refuse the start."""
    rules = [(p, ROX, "system") for p in SYSTEM_ROX] + [(p, RO, "system") for p in SYSTEM_RO]
    rules.append((os.path.dirname(os.path.abspath(exe)), ROX, "release"))
    rules += [(p, RO, "ro") for p in ro]
    rules.append((race, RW, "race"))
    rules.append((tempfile.gettempdir(), RW, "tmp"))
    rules += [(p, RW, "rw") for p in rw]
    rules += [(p, READ_FILE | WRITE_FILE | TRUNCATE, "dev") for p in DEV_RW] + [(p, READ_FILE, "dev") for p in DEV_RO]
    rules.append(("/proc/self", RO | WRITE_FILE, "proc"))
    return rules


def apply(rules, log, cap=None):
    """Restricts this thread (and what it execs) to RULES and logs them in one line. CAP (the self-test's --as-abi):
    handle only that ABI's rights. @return the ABI; raises OSError"""
    v = abi()
    if cap is not None and v >= 1:
        v = min(v, cap)
    if v < 1:
        raise OSError(-v, f"Landlock unavailable: {os.strerror(-v)}")
    fs, net, scoped, size = handled(v)
    attr = RulesetAttr(fs, net, scoped)
    rfd = _libc.syscall(ctypes.c_long(SYS_CREATE), ctypes.byref(attr), ctypes.c_size_t(size), ctypes.c_uint32(0))
    if rfd < 0:
        e = ctypes.get_errno()
        raise OSError(e, f"landlock_create_ruleset: {os.strerror(e)}")
    seen, parts, pin = [], [], None
    try:
        for path, rights, why in rules:
            try:
                fd = os.open(path, os.O_PATH | os.O_CLOEXEC)
            except OSError as e:
                if why in ("system", "dev"):
                    continue
                if why in ("ro", "rw") and e.errno == errno.ENOENT:
                    parts.append(f"{path} missing: no rule")       # (nothing there to read or write)
                    continue
                raise OSError(e.errno, f"{path}: {e.strerror}")
            try:
                st, real = os.fstat(fd), os.path.realpath(path) if why != "proc" else f"/proc/{os.getpid()}"
                if any(real == p or real.startswith(p.rstrip("/") + "/") for p, r in seen if rights & ~r == 0):
                    continue                    # (beneath a rule that grants as much: /bin in /usr/bin's /usr)
                seen.append((real, rights))
                allowed = rights & fs if stat.S_ISDIR(st.st_mode) else rights & fs & FILE_RIGHTS
                if why == "proc":
                    # /proc/<pid> is made again on a lookup once the dentry cache drops it, without this rule:
                    # an inheritable O_PATH descriptor holds it for the race server's life (fail-closed otherwise)
                    pin = os.dup(fd)
                    os.set_inheritable(pin, True)
                pb = PathBeneath(allowed, fd)
                if _libc.syscall(ctypes.c_long(SYS_ADD), ctypes.c_int(rfd), ctypes.c_int(RULE_PATH_BENEATH),
                                 ctypes.byref(pb), ctypes.c_uint32(0)) < 0:
                    e = ctypes.get_errno()
                    raise OSError(e, f"landlock_add_rule {path}: {os.strerror(e)}")
                parts.append(f"{real} {rights_text(allowed)}")
            finally:
                os.close(fd)
        if _libc.prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0:
            e = ctypes.get_errno()
            raise OSError(e, f"prctl(PR_SET_NO_NEW_PRIVS): {os.strerror(e)}")
        if _libc.syscall(ctypes.c_long(SYS_RESTRICT), ctypes.c_int(rfd), ctypes.c_uint32(0)) < 0:
            e = ctypes.get_errno()
            raise OSError(e, f"landlock_restrict_self: {os.strerror(e)}")
    finally:
        os.close(rfd)
    log(f"[sandbox] Landlock ABI {v} (kernel {os.uname().release}): handled fs {fs:#x}, net {net:#x}, scoped "
        f"{scoped:#x}{' (ABI ' + str(v) + ': its rights past 9 not handled)' if v > 9 else ''}; allowed only: "
        + "; ".join(parts) + f"; /proc pinned on fd {pin}; everything else denied")
    return v


def log_err(msg):
    os.write(2, (msg + "\n").encode("utf-8", "replace"))


def launch(argv):
    """--race DIR [--ro P]... [--rw P]... [--optional] -- EXE [ARG...]: never returns (exec), exit 3 on a refusal."""
    if "--" not in argv:
        log_err("race_sandbox: usage: --race DIR [--ro PATH]... [--rw PATH]... [--optional] -- EXE [ARG...]")
        return 2
    opts, cmd = argv[:argv.index("--")], argv[argv.index("--") + 1:]
    race, ro, rw, optional, i = None, [], [], False, 0
    while i < len(opts):
        a = opts[i]
        if a == "--optional":
            optional, i = True, i + 1
        elif a in ("--race", "--ro", "--rw") and i + 1 < len(opts):
            v = opts[i + 1]
            race = v if a == "--race" else race
            (ro if a == "--ro" else rw if a == "--rw" else []).append(v)
            i += 2
        else:
            log_err(f"race_sandbox: unknown option {a!r}")
            return 2
    if not race or not cmd:
        log_err("race_sandbox: --race DIR and the race server are required")
        return 2
    try:
        apply(policy(cmd[0], race, ro, rw), log_err)
    except OSError as e:
        if optional and abi() < 1:
            log_err(f"[sandbox] {e.strerror}: the race server runs UNSANDBOXED (--optional: dev machines only)")
        else:
            log_err(f"[sandbox] refused to start the race server: {e.strerror}")
            return 3
    try:
        os.execv(cmd[0], cmd)
    except OSError as e:
        log_err(f"[sandbox] exec {cmd[0]}: {e.strerror}")
        return 3


# ---- the self-test -------------------------------------------------------------------------------------------------

def _try(fn):
    """@return 'ok' or the errno's name"""
    try:
        fn()
        return "ok"
    except OSError as e:
        return errno.errorcode.get(e.errno, str(e.errno))


def _ptrace_seize(pid):
    _libc.ptrace.restype = ctypes.c_long
    _libc.ptrace.argtypes = [ctypes.c_long, ctypes.c_long, ctypes.c_void_p, ctypes.c_void_p]
    if _libc.ptrace(0x4206, pid, None, None) < 0:              # PTRACE_SEIZE: the tracee is not stopped
        e = ctypes.get_errno()
        raise OSError(e, os.strerror(e))


def _connect(path):
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    try:
        s.settimeout(3)
        s.connect(path)
    finally:
        s.close()


def _bind(path):
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    try:
        s.bind(path)
    finally:
        s.close()


def _tcp(port):
    s = socket.create_connection(("127.0.0.1", port), timeout=3)
    s.close()


def _read(path):
    with open(path, "rb") as f:
        f.read(1)


def _write(path, data=b"x"):
    with open(path, "wb") as f:
        f.write(data)


def _exec_status(path):
    pid = os.fork()
    if pid == 0:
        try:
            os.execv(path, [path])
        except OSError as e:
            os._exit(100 + e.errno)
    _, st = os.waitpid(pid, 0)
    code = os.waitstatus_to_exitcode(st)
    if code >= 100:
        raise OSError(code - 100, os.strerror(code - 100))
    return code


def self_test(box, cap=None):
    """Makes the folders, starts a sandboxed child with the race's policy and checks each access.
    @return 0 when every check passed"""
    v = abi() if cap is None else min(abi(), cap)
    yama = "/proc/sys/kernel/yama/ptrace_scope"
    scope = open(yama).read().strip() if os.path.exists(yama) else "-"
    nnp = next((l.split()[1] for l in open("/proc/self/status") if l.startswith("NoNewPrivs")), "?")
    print(f"race_sandbox self-test: kernel {os.uname().release}, Landlock ABI {v if v > 0 else 'none'}"
          f"{' (' + os.strerror(-v) + ')' if v < 1 else ''}; uid {os.getuid()}; ptrace_scope {scope}; NoNewPrivs {nnp}")
    if v < 1:
        print("FAIL: Landlock unavailable: the launcher refuses every race server here")
        return 1
    if box:
        root, d = None, {"discs": "/discs", "release": "/opt/ssx3", "state": "/state", "crash": "/crash",
                         "runs": "/runs", "sock": "/web/sock", "tmp": "/tmp"}
        if os.path.exists("/state/hub_state.json") or os.path.exists("/state/results.db"):
            print("FAIL: /state holds a hub's state: the box test runs on scratch folders only (sandbox_check.sh)")
            return 1
    else:                                   # (its own tmp/ as the sandbox's /tmp: the others are not beneath it)
        root = tempfile.mkdtemp(prefix="race_sandbox_test_")
        d = {k: os.path.join(root, k) for k in ("discs", "release", "state", "crash", "runs", "tmp")}
        d["sock"] = os.path.join(root, "web", "sock")
        for k in d:
            os.makedirs(d[k], exist_ok=True)
        os.chmod(d["sock"], 0o2750)
    race, other = os.path.join(d["runs"], "p12_race_a"), os.path.join(d["runs"], "p12_race_b")
    for p in (race, other):
        os.makedirs(p, exist_ok=True)
    tag = f"p12_{os.getpid()}"
    files = {"state": os.path.join(d["state"], f"{tag}_hub_state.json"),
             "crash": os.path.join(d["crash"], f"{tag}_crash.txt"),
             "other": os.path.join(other, "server.log"), "victim": os.path.join(d["sock"], f"{tag}_victim")}
    made = list(files.values())
    if box:                                 # the disc as mounted (read-only): one byte is read
        disc = next((os.path.join("/discs", f) for f in sorted(os.listdir("/discs"))
                     if os.path.isfile(os.path.join("/discs", f))), None)
    else:
        disc = os.path.join(d["discs"], "ssx3_usa.iso")
        made.append(disc)
    for p in made:
        _write(p, b"secret\n")
    exe = os.path.join(d["release"], "ssx3_server")
    if not box:
        _write(exe, b"#!/bin/sh\nexit 7\n")
        os.chmod(exe, 0o755)
    libc_path = next((l.split()[-1] for l in open("/proc/self/maps") if "/libc.so" in l or "/libc-" in l),
                     sys.executable)
    isock = os.path.join(d["sock"], f"{tag}_internal.sock")
    asock = os.path.join(d["state"], f"{tag}_admin.sock")
    srvs = []
    for p in (isock, asock):
        s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        s.bind(p)
        s.listen(8)
        srvs.append(s)
    tcp = socket.socket()
    tcp.bind(("127.0.0.1", 0))
    tcp.listen(8)
    port = tcp.getsockname()[1]
    _libc.prctl(PR_SET_PTRACER, PTRACER_ANY, 0, 0, 0)     # Yama (ptrace_scope 1) leaves the verdict to Landlock
    hub = os.getpid()
    ctrl = _try(lambda: _ptrace_seize(hub)) if os.fork() == 0 else None
    if ctrl is not None:                                  # (the control child: unsandboxed; exit detaches)
        os._exit(0 if ctrl == "ok" else 1)
    _, st = os.waitpid(-1, 0)
    control_ok = os.waitstatus_to_exitcode(st) == 0
    rfd, wfd = os.pipe()
    pid = os.fork()
    if pid == 0:
        os.close(rfd)
        out = []
        try:
            tempfile.tempdir = d["tmp"]
            apply(policy(exe, race, [d["discs"]]), lambda m: out.append(("log", m)), cap)
        except OSError as e:
            out.append(("FAIL", f"apply: {e.strerror}"))
        x = lambda what, want, got: out.append(("ok" if got in want else "FAIL", f"{what}: {got}"))
        deny = ("EACCES", "EPERM", "EXDEV")
        # the hub's files
        x("read state/'s file", deny, _try(lambda: _read(files["state"])))
        x("list state/", deny, _try(lambda: os.listdir(d["state"])))
        x("write a file in state/", deny, _try(lambda: _write(os.path.join(d["state"], f"{tag}_new"))))
        x("read crash/'s report", deny, _try(lambda: _read(files["crash"])))
        x("list crash/", deny, _try(lambda: os.listdir(d["crash"])))
        x("hard-link state/'s file into its race folder", deny,
          _try(lambda: os.link(files["state"], os.path.join(race, "stolen"))))
        x("rename state/'s file into its race folder", deny,
          _try(lambda: os.rename(files["state"], os.path.join(race, "stolen"))))
        # the website's socket folder
        x("make a file in web/sock/", deny, _try(lambda: _write(os.path.join(d["sock"], f"{tag}_new"))))
        x("remove a file in web/sock/", deny, _try(lambda: os.unlink(files["victim"])))
        x("remove the socket in web/sock/", deny, _try(lambda: os.unlink(isock)))
        x("rename the socket in web/sock/", deny, _try(lambda: os.rename(isock, isock + ".old")))
        x("bind a socket in web/sock/", deny, _try(lambda: _bind(os.path.join(d["sock"], f"{tag}_fake.sock"))))
        x("make a folder in web/sock/", deny, _try(lambda: os.mkdir(os.path.join(d["sock"], f"{tag}_dir"))))
        # elsewhere
        x("write in another race's folder", deny, _try(lambda: _write(os.path.join(other, "x"))))
        x("read another race's log", deny, _try(lambda: _read(files["other"])))
        x("write in runs/", deny, _try(lambda: _write(os.path.join(d["runs"], f"{tag}_x"))))
        x("write in the release", deny + ("EROFS",), _try(lambda: _write(os.path.join(d["release"], f"{tag}_x"))))
        x("write in the discs", deny + ("EROFS",), _try(lambda: _write(os.path.join(d["discs"], f"{tag}_x"))))
        x("write in /etc", deny + ("EROFS",), _try(lambda: _write(f"/etc/{tag}_x")))
        x("write in /var/tmp", deny + ("EROFS", "ENOENT"), _try(lambda: _write(f"/var/tmp/{tag}_x")))
        x("bind a socket in its own race folder", deny, _try(lambda: _bind(os.path.join(race, "s.sock"))))
        x("make a symlink in its own race folder", deny, _try(lambda: os.symlink(files["state"],
                                                                                 os.path.join(race, "l"))))
        x("make a FIFO in /tmp", deny, _try(lambda: os.mkfifo(os.path.join(tempfile.gettempdir(), f"{tag}_f"))))
        x("ptrace (seize) the hub", deny, _try(lambda: _ptrace_seize(hub)))
        x("read the hub's /proc environ", deny, _try(lambda: _read(f"/proc/{hub}/environ")))
        x("read the hub's /proc mem", deny + ("EIO",), _try(lambda: _read(f"/proc/{hub}/mem")))
        x("open the hub's cwd through /proc", deny + ("ENOENT",),
          _try(lambda: os.listdir(f"/proc/{hub}/cwd")))
        cp = os.path.join(race, "copied_exe")
        _write(cp, b"#!/bin/sh\nexit 0\n")
        os.chmod(cp, 0o755)
        x("exec a file from its race folder", deny, _try(lambda: _exec_status(cp)))
        # what Landlock decides only from some ABI on (reported, not failed, below it)
        vv = v
        for what, need, fn in (("connect the website's socket (pathname)", 9, lambda: _connect(isock)),
                               ("connect the hub's admin socket (pathname)", 9, lambda: _connect(asock)),
                               ("signal the hub (kill 0)", 6, lambda: os.kill(hub, 0)),
                               ("TCP connect to loopback", 4, lambda: _tcp(port))):
            got = _try(fn)
            if vv >= need:
                x(what, deny, got)
            else:
                out.append(("info", f"{what}: {got} (Landlock decides it from ABI {need}; this kernel has {vv})"))
        # what the race server needs
        if disc:
            x("read the disc", ("ok",), _try(lambda: _read(disc)))
        else:
            out.append(("FAIL", "read the disc: no file in /discs"))
        x("list the discs", ("ok",), _try(lambda: os.listdir(d["discs"])))
        x("read the release", ("ok",), _try(lambda: _read(exe)))
        x("write, rename (as its settings), remove in its race folder", ("ok",), _try(lambda: (
            os.makedirs(os.path.join(race, "server", "mc0"), exist_ok=True),
            _write(os.path.join(race, "server", "settings.ini.tmp")),
            os.rename(os.path.join(race, "server", "settings.ini.tmp"), os.path.join(race, "server", "settings.ini")),
            os.unlink(os.path.join(race, "server", "settings.ini")), os.rmdir(os.path.join(race, "server", "mc0")))))
        _write(os.path.join(race, "server", "a"))
        got = _try(lambda: os.rename(os.path.join(race, "server", "a"), os.path.join(race, "a")))
        if v >= 2:                          # (ABI 1 refuses every rename across folders: the server needs none)
            x("rename across its race folder's folders", ("ok",), got)
        else:
            out.append(("info", f"rename across its race folder's folders: {got} (ABI 2's REFER; not needed)"))
        x("write and remove in /tmp", ("ok",), _try(lambda: (_write(os.path.join(tempfile.gettempdir(),
                                                                                  f"{tag}_t")),
                                                             os.unlink(os.path.join(tempfile.gettempdir(),
                                                                                    f"{tag}_t")))))
        x("read a system library", ("ok",), _try(lambda: _read(libc_path)))
        x("open its /proc pagemap and clear_refs", ("ok",), _try(lambda: (
            os.close(os.open("/proc/self/pagemap", os.O_RDONLY)),
            os.close(os.open("/proc/self/clear_refs", os.O_WRONLY)))))
        x("write /dev/null", ("ok",), _try(lambda: _write("/dev/null")))
        x("exec a system program (/bin/true)", ("ok",), _try(lambda: _exec_status("/bin/true")))
        if not box:
            x("exec the release's race server", ("ok",), _try(lambda: _exec_status(exe)))
        os.write(wfd, repr(out).encode())
        os._exit(0)
    os.close(wfd)
    data = b""
    while True:
        c = os.read(rfd, 65536)
        if not c:
            break
        data += c
    os.waitpid(pid, 0)
    out = ast.literal_eval(data.decode() or "[]")
    bad = 0
    print(f"{'ok' if control_ok else 'info'}: control: an unsandboxed child of the same uid may ptrace the hub: "
          f"{'yes' if control_ok else 'no (Yama or the kernel refuses it already)'}")
    for k, m in out:
        if k == "log":
            print("  " + m)
            continue
        print(f"{k}: {m}")
        bad += k == "FAIL"
    for s in srvs + [tcp]:
        s.close()
    for p in made + [isock, asock, files["victim"]]:
        try:
            os.unlink(p)
        except OSError:
            pass
    for p in (race, other) if box else (root,):
        shutil.rmtree(p, ignore_errors=True)
    print(f"race_sandbox self-test: {'PASSED' if bad == 0 else f'{bad} FAILED'} "
          f"({sum(1 for k, _ in out if k == 'ok')} ok, {sum(1 for k, _ in out if k == 'info')} by ABI)")
    return 1 if bad else 0


def main():
    a = sys.argv[1:]
    if a[:1] == ["--abi"]:
        v = abi()
        print(v if v > 0 else f"0 ({os.strerror(-v)})")
        return 0 if v > 0 else 1
    if a[:1] == ["--self-test"]:
        cap = int(a[a.index("--as-abi") + 1]) if "--as-abi" in a[:-1] else None
        return self_test("--box" in a[1:], cap)
    return launch(a)


if __name__ == "__main__":
    sys.exit(main())
