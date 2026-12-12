#!/bin/bash
# sandbox_check.sh (round P12; notes/online/ALPHA.md P12, OPS.md section 15): the race servers' sandbox on the alpha
# VPS, in the hub's own container shape (ssx3-hub.service's flags: uid ssx3, read-only, no capabilities,
# no-new-privileges, Docker's default seccomp profile, the 256 MB /tmp). Run as root on the box, from a copy of
# tools/online/vps:
#
#   sudo ./sandbox_check.sh [RELEASE_DIR] [PACK_SET]   # default /srv/ssx3/current, /srv/ssx3/packs/current
#
# 1. The box: the kernel, its LSMs (landlock among them), Yama's ptrace_scope, Docker's version.
# 2. In the container: the kernel's Landlock ABI as the race servers see it (Docker's seccomp could refuse the calls).
# 3. In the container: race_sandbox.py --self-test --box on scratch folders mounted where the hub's are (/state,
#    /crash, /runs, /web/sock: /srv/ssx3/loadtest/p12, never the real ones), the disc (/discs, read-only: one byte
#    read) and the release (/opt/ssx3): a sandboxed child is refused state/'s and crash/'s files, a file made or removed
#    in web/sock/ (the socket included), writes outside its runs/ folder and /tmp, ptrace and /proc of the "hub" (its
#    parent); it reads the disc and works in its own runs/ folder. What Landlock decides only from a later ABI
#    (connect() to a pathname socket: 9; signals: 6; TCP: 4) is printed as "info".
# 4. In the container: the release's ssx3_server through the launcher, as the hub starts it, with no race descriptor:
#    it must load (its libraries, the disc's sha1 OK, its runs/ folder written) and stop at "SSX3_RACE: cannot read".
# 5. Round TO (OPS.md 18): the Track Packs (PACK_SET, default /srv/ssx3/packs/current; skipped when there is none),
#    mounted read only as the unit mounts /srv/ssx3/packs: a sandboxed child given a pack as --ro (as the hub gives a
#    pack race's server) reads its manifest and a world file and is refused a write there; and a copy of the manifest
#    in a scratch folder the container may write is still refused to it (Landlock's own --ro, not only the mount's).
# Prints PASS or FAIL; the scratch folder is removed. A full race through the launcher: release_race.sh (OPS.md 12).
set -uo pipefail
[ "$(id -u)" = 0 ] || { echo "run as root (sudo)"; exit 1; }
R=${1:-/srv/ssx3/current}
R=$(readlink -f "$R")
PS=$(readlink -f "${2:-/srv/ssx3/packs/current}" 2>/dev/null || true)
[ -f "$R/race_sandbox.py" ] \
    || { echo "sandbox_check: $R has no race_sandbox.py (a release of round P12 or later)"; exit 1; }
# shellcheck disable=SC1091
. /etc/ssx3/hub.env
IMG=${SSX3_IMAGE:-ssx3-alpha:current} U=${SSX3_UID:?hub.env: SSX3_UID} G=${SSX3_GID:?hub.env: SSX3_GID}
T=/srv/ssx3/loadtest/p12
rm -rf -- "${T:?}"
install -d -o root -g ssx3 -m 0750 /srv/ssx3/loadtest
install -d -o "$U" -g "$G" -m 0700 $T/state $T/crash
install -d -o "$U" -g "$G" -m 0750 $T/runs
install -d -o root -g root -m 0755 $T/web
WG=$(getent group ssx3web | cut -d: -f3); WG=${WG:-$G}       # (as install.sh's /srv/ssx3/web/sock)
install -d -o "$U" -g "$WG" -m 2750 $T/web/sock
run() {     # the unit's container, the scratch folders in the hub's places
    docker run --rm --pull never --init --network host --user "$U:$G" --read-only \
        --tmpfs /tmp:rw,nosuid,nodev,size=256m --memory 2500m --memory-swap 2500m --pids-limit 512 --cap-drop ALL \
        --security-opt no-new-privileges --log-driver none -e SSX3_ISO=/discs/ssx3_usa.iso \
        -v /srv/ssx3/discs:/discs:ro -v "$R":/opt/ssx3:ro -v $T/state:/state -v $T/runs:/runs -v $T/crash:/crash \
        -v $T/web/sock:/web/sock "$IMG" "$@"
}
bad=0
echo "== the box"
echo "kernel $(uname -r); LSMs: $(cat /sys/kernel/security/lsm 2>/dev/null || echo '?'); ptrace_scope" \
     "$(cat /proc/sys/kernel/yama/ptrace_scope 2>/dev/null || echo -); $(docker --version)"
echo "release: $R"
echo "== the Landlock ABI in the container"
abi=$(run python3 -I /opt/ssx3/race_sandbox.py --abi 2>&1); rc=$?
echo "Landlock ABI: $abi"
[ $rc = 0 ] || { echo "FAIL: no Landlock in the container: start-hub's race servers would all be refused"; bad=1; }
echo "== the self-test (scratch folders at /state, /crash, /runs, /web/sock)"
run python3 -I /opt/ssx3/race_sandbox.py --self-test --box 2>&1 | tee $T/self_test.txt
grep -q 'self-test: PASSED' $T/self_test.txt || bad=1
echo "== the race server through the launcher (no race descriptor: it must load, then stop at SSX3_RACE)"
install -d -o "$U" -g "$G" -m 0750 $T/runs/p12_start
run sh -c 'cd /opt/ssx3 && exec env SSX3_SERVER=127.0.0.1:37499 SSX3_RACE=/runs/p12_start/race.txt SSX3_DEDICATED=1 \
    SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=null SSX3_MOVIES=0 SSX3_INTRO_MOVIES=0 SSX3_CTL=/runs/p12_start/server.ctl \
    SSX3_SAVE_DIR=/runs/p12_start/server SSX3_SETTINGS=/runs/p12_start/server/settings.ini \
    SSX3_CRASH_DIR=/runs/p12_start timeout 120 python3 -I /opt/ssx3/race_sandbox.py --race /runs/p12_start \
    --ro /discs -- /opt/ssx3/ssx3_server 2> /runs/p12_start/server.log'
L=$T/runs/p12_start/server.log
grep -a -m1 '^\[sandbox\]' $L | cut -c1-400
for want in '^\[sandbox\] Landlock ABI' '\[disc\] SLUS_207.72 from /discs/[^:]*: sha1 OK' \
            'SSX3_RACE: cannot read /runs/p12_start/race.txt'; do
    if grep -aq "$want" $L; then echo "ok: server.log has /$want/"
    else echo "FAIL: server.log lacks /$want/"; bad=1; fi
done
[ -d $T/runs/p12_start/server/mc0 ] && echo "ok: it made its memory card folder in its runs/ folder" \
    || { echo "FAIL: no server/mc0 in its runs/ folder"; bad=1; }
grep -a 'FATAL\|denied\|Permission' $L | grep -v 'SSX3_RACE: cannot read\|^\[sandbox\]' | head -5
echo "== Track Packs (round TO): a race server reads its pack, never writes it"
if [ -n "$PS" ] && { [ -f "$PS/tricky/manifest.json" ] || [ -f "$PS/ssx/manifest.json" ]; }; then
    g=tricky; [ -f "$PS/$g/manifest.json" ] || g=ssx
    w=$(cd "$PS/$g/DATA/WORLDS" && ls | head -1)
    install -d -o "$U" -g "$G" -m 0750 $T/runs/to_pack $T/packrw
    cp "$PS/$g/manifest.json" $T/packrw/
    cat > $T/runs/to_pack/probe.py <<'PY'
import errno
import sys
d, world, rw = sys.argv[1], sys.argv[2], sys.argv[3]
def t(f):
    try:
        f()
        return "ok"
    except OSError as e:
        return errno.errorcode.get(e.errno, str(e.errno))
print("manifest read:", t(lambda: open(d + "/manifest.json", "rb").read(1)))
print("world read:", t(lambda: open(d + "/DATA/WORLDS/" + world, "rb").read(1)))
print("pack write:", t(lambda: open(d + "/sandbox_probe", "w")))
print("pack manifest write:", t(lambda: open(d + "/manifest.json", "r+b")))
print("rw copy write:", t(lambda: open(rw + "/manifest.json", "r+b")))
print("rw new file:", t(lambda: open(rw + "/sandbox_probe", "w")))
print("race folder write:", t(lambda: open("/runs/to_pack/probe.txt", "w").write("x")))
PY
    chown -R "$U:$G" $T/packrw $T/runs/to_pack
    out=$(docker run --rm --pull never --init --network none --user "$U:$G" --read-only \
        --tmpfs /tmp:rw,nosuid,nodev,size=64m --cap-drop ALL --security-opt no-new-privileges --log-driver none \
        -v "$R":/opt/ssx3:ro -v "$PS":/packs/set:ro -v $T/packrw:/packs/rw -v $T/runs:/runs "$IMG" sh -c '
        python3 -I -c "open(\"/packs/rw/outside\", \"w\").write(\"x\")" && echo "outside the sandbox: rw writable"
        exec python3 -I /opt/ssx3/race_sandbox.py --race /runs/to_pack --ro "/packs/set/$1" --ro /packs/rw \
            -- /usr/bin/python3 -I /runs/to_pack/probe.py "/packs/set/$1" "$2" /packs/rw' sh "$g" "$w" 2>&1)
    printf '%s\n' "$out" | grep -v '^\[sandbox\]' | sed 's/^/  /'
    for want in 'outside the sandbox: rw writable' 'manifest read: ok' 'world read: ok' 'race folder write: ok'; do
        printf '%s\n' "$out" | grep -q "^$want" && echo "ok: $want" || { echo "FAIL: no '$want'"; bad=1; }
    done
    for no in 'pack write' 'pack manifest write' 'rw copy write' 'rw new file'; do
        r=$(printf '%s\n' "$out" | sed -n "s/^$no: //p")
        if [ "$r" = EACCES ] || [ "$r" = EROFS ] || [ "$r" = EPERM ]; then echo "ok: $no refused ($r)"
        else echo "FAIL: $no: ${r:-no answer}"; bad=1; fi
    done
    [ ! -e "$PS/$g/sandbox_probe" ] || { echo "FAIL: a file appeared in the pack"; bad=1; }
else
    echo "info: no pack set at ${2:-/srv/ssx3/packs/current}: skipped"
fi
rm -rf -- "${T:?}"
echo "== the running hub's admin socket (--admin-uid 0): root answered, the race servers' uid refused"
if [ "$(docker inspect -f '{{.State.Running}}' ssx3-hub 2>/dev/null)" = true ]; then
    a=$(python3 /srv/ssx3/current/hub/hub_admin.py --sock /srv/ssx3/state/admin.sock help 2>&1 | wc -c)
    b=$(docker exec --user "$U:$G" ssx3-hub python3 /opt/ssx3/hub/hub_admin.py --sock /state/admin.sock help 2>&1)
    if [ "$a" -gt 0 ] && printf '%s' "$b" | grep -q 'without an answer\|Broken pipe\|reset'; then
        echo "ok: root's help answered ($a bytes); uid $U's: no answer"
    elif grep -q -- '--admin-uid' /srv/ssx3/current/start-hub; then
        echo "FAIL: root's help $a bytes; uid $U's: ${b:0:120}"; bad=1
    else
        echo "info: the running release's start-hub has no --admin-uid (before round P12): uid $U's: ${b:0:80}"
    fi
else
    echo "info: ssx3-hub is not running: skipped"
fi
rmdir /srv/ssx3/loadtest 2>/dev/null || true
if [ $bad = 0 ]; then echo "sandbox_check: PASS"; else echo "sandbox_check: FAIL"; fi
exit $bad
