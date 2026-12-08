# env.sh: the folders every PC-port and online shell tool shares (sourced; paths.py is the Python copy, with the
# details). Sets:
#   FORK     this checkout (from this file's location)
#   WS       SSX3_WS: a workspace beside the checkout (default: the checkout's parent); only the development checks
#            and the play folder use it
#   DEPS     SSX3_DEPS: the pinned toolchain (tools/pc/fetch_deps.sh): the workspace's refs/toolchains when it exists,
#            else deps/ in the checkout (gitignored)
#   HARNESS  WS/tools/.harness (the disc path in iso_path, check baselines, pad scripts)
#   PLAY     SSX3_PLAY: tools/pc/play.sh's folder (default WS/play/dev; never inside the checkout: it holds disc
#            data). WS/play/release holds the alpha release the server runs, unpacked (RUNBOOK; not a tool's).
# and iso_path, the user's SSX 3 (USA) image: SSX3_ISO, else the first line of HARNESS/iso_path.
# Settings come from the environment, else from the checkout's untracked tools/.local.env (KEY=value lines for
# SSX3_* / XPC_* names; # comments; quotes stripped, a leading ~ expanded), else the defaults.

FORK=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
if [ -f "$FORK/tools/.local.env" ]; then
    while IFS= read -r _l || [ -n "$_l" ]; do
        [[ "$_l" =~ ^[[:space:]]*((SSX3|XPC)_[A-Z0-9_]+)[[:space:]]*=[[:space:]]*(.*)$ ]] || continue
        _k=${BASH_REMATCH[1]}; _v=${BASH_REMATCH[3]}
        _v=${_v%"${_v##*[![:space:]]}"}
        if [ ${#_v} -ge 2 ] && { [[ "$_v" == \"*\" ]] || [[ "$_v" == \'*\' ]]; }; then _v=${_v:1:${#_v}-2}; fi
        [[ "$_v" == "~/"* ]] && _v=$HOME/${_v:2}
        [ -n "${!_k:-}" ] || export "$_k=$_v"
    done < "$FORK/tools/.local.env"
    unset _l _k _v
fi
WS=$(cd "${SSX3_WS:-$FORK/..}" && pwd)
if [ -n "${SSX3_DEPS:-}" ]; then DEPS=$SSX3_DEPS
elif [ -d "$WS/refs/toolchains" ]; then DEPS=$WS/refs/toolchains
else DEPS=$FORK/deps
fi
HARNESS=$WS/tools/.harness
PLAY=${SSX3_PLAY:-$WS/play/dev}

iso_path() {
    if [ -n "${SSX3_ISO:-}" ]; then echo "$SSX3_ISO"
    elif [ -f "$HARNESS/iso_path" ]; then head -1 "$HARNESS/iso_path" | tr -d '\r'
    fi
}
