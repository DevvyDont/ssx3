"""paths.py: the folders every PC-port and online tool shares (tools/pc/README.md; env.sh is the shell's copy).

FORK is this checkout, found from this file's own location. The rest come from the environment, else from the
checkout's untracked tools/.local.env (KEY=value lines; # comments), else the defaults:
  SSX3_WS    a workspace beside the checkout (default: the checkout's parent folder). Only the development checks
             read it: its tools/.harness (the disc path in iso_path, the check baselines, the pad scripts in flat/),
             notes/renames and tools/.venv-clang. Building the game needs none of it.
  SSX3_DEPS  the pinned toolchain and libraries (tools/pc/fetch_deps.sh): the workspace's refs/toolchains when that
             folder exists, else deps/ in the checkout (gitignored).
  SSX3_PLAY  tools/pc/play.sh's folder (default: the workspace's play/dev/; never inside the checkout).
  SSX3_CLANG_PY  a Python with libclang for the source checks: the workspace's tools/.venv-clang when it exists,
             else tools/.venv-clang in the checkout (gitignored).
"""
import os
import re
from pathlib import Path

HERE = Path(os.path.abspath(__file__)).parent   # tools/pc (not resolved: a checkout reached through a symlink keeps
                                                # its parent as the workspace, as env.sh's does)
FORK = HERE.parents[1]
LOCAL_ENV = FORK / "tools/.local.env"
_NAME = re.compile(r"(SSX3|XPC)_[A-Z0-9_]+")


def local_env(path: Path = LOCAL_ENV) -> dict:
    """tools/.local.env's settings: KEY=value lines, KEY an SSX3_* / XPC_* name; quotes stripped, a leading ~
    expanded."""
    out = {}
    if path.is_file():
        for line in path.read_text().splitlines():
            key, eq, val = line.strip().partition("=")
            if line.lstrip().startswith("#") or not eq or not _NAME.fullmatch(key.strip()):
                continue
            val = val.strip()
            if len(val) >= 2 and val[0] == val[-1] and val[0] in "'\"":
                val = val[1:-1]
            out[key.strip()] = os.path.expanduser(val) if val.startswith("~/") else val
    return out


_LOCAL = local_env()


def setting(name: str, default: str = "") -> str:
    """NAME from the environment, else from tools/.local.env, else DEFAULT."""
    return os.environ.get(name) or _LOCAL.get(name) or default


WS = Path(os.path.abspath(setting("SSX3_WS", str(FORK.parent))))
DEPS = Path(setting("SSX3_DEPS") or (WS / "refs/toolchains" if (WS / "refs/toolchains").is_dir() else FORK / "deps"))
HARNESS = WS / "tools/.harness"
PLAY = Path(setting("SSX3_PLAY") or WS / "play" / "dev")  # tools/pc/play.sh's folder (env.sh)
DATA = HERE / "data"                            # no_c_functions.tsv, sdk_calls.tsv: the host build's inputs
CLANG_PY = Path(setting("SSX3_CLANG_PY") or next(
    (v / "bin/python" for v in (WS / "tools/.venv-clang", FORK / "tools/.venv-clang") if (v / "bin/python").exists()),
    FORK / "tools/.venv-clang/bin/python"))
CLANG_HINT = ("needs libclang: python3 -m venv tools/.venv-clang && tools/.venv-clang/bin/pip install libclang==18.1.1"
              " (in the checkout; or SSX3_CLANG_PY=python)")


def iso_path() -> str:
    """The user's SSX 3 (USA) disc image: SSX3_ISO, else the first line of the workspace's tools/.harness/iso_path."""
    iso = setting("SSX3_ISO")
    if not iso and (HARNESS / "iso_path").is_file():
        iso = (HARNESS / "iso_path").read_text().splitlines()[0].strip()
    return iso


def site_regex(unit: str, sym: str) -> re.Pattern:
    """A function's INCLUDE_ASM site in its unit's source: the //N% marker, the INCLUDE_ASM line, the SKIP_ASM body
    (the workspace's tools/ssxcommon.py has the same pattern)."""
    return re.compile(
        r"(?P<marker>^//[ \t]*[0-9.]+[ \t]*%[^\n]*\n)?"
        r"(?P<inc>^INCLUDE_ASM\(\"" + re.escape(unit) + r"\",[ \t]*" + re.escape(sym) + r"\);[ \t]*\n)"
        r"(?P<body>#ifdef SKIP_ASM\n.*?^#endif[ \t]*\n)?",
        re.M | re.S,
    )


def renamed(name: str) -> str:
    """An old func_XXXXXXXX name -> its current name, by address, from the workspace's notes/renames/*.tsv (address,
    old, new); NAME itself without a workspace."""
    m = re.match(r"func_([0-9A-F]{8})", name)
    if not m:
        return name
    maps = WS / "notes" / "renames"
    for f in sorted(maps.glob("*.tsv")):
        for line in f.read_text().splitlines()[1:]:
            a, _old, new = line.split("\t")[:3]
            if a == m.group(1):
                name = new
                break
        else:
            continue
        break
    for line in (maps / "sym.tsv").read_text().splitlines()[1:] if (maps / "sym.tsv").exists() else ():
        _a, old, new = line.split("\t")[:3]        # the members' own g++ names came last (cAI::update -> update__3cAI)
        if old == name:
            return new
    return name
