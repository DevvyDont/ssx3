#!/bin/bash
# social_check.sh: round S3's social path on this PC's Linux loopback (SOCIAL.md 9's S3 row; HUB.md section 55): the
# hub's stub (tools/online/hub_stub.py, records in memory, --social on), its race server the Linux host EXE, three HTTP
# riders (tools/online/hub_bots.py --social --lead-party 2 --you hcyou: Partner1 leads a party with
# Partner2, Partner3 searches alone), three riders of this script's own (Partner4, Partner5, Partner6: dev sign-ins,
# an event stream each), and the game client "you" (hidden, the software back end, SSX3_HUB_TEST: the steps below):
#
#   1. requests: Partner1, Partner5 and Partner6 ask you (you accept), you ask Partner2 (it accepts): four friends
#   2. blocks: you block Partner3 and Partner4
#   3. join from Friends: Partner1's party (Partner1, Partner2) takes you; it searches Quick Match as one entry,
#      Partner3 already searching alone (round MF: a lone searcher waits; the bots' match, with no vote, starts at
#      once): one race (the block covers the social features, never a Quick Match)
#   4. the ring: while you race, Partner5 flips Appear offline every 0.3 s (a friends.updated each time to you); your
#      race.results still arrive (the social updates are latest-wins slots: they never push an event out)
#   5. back in the hub with the party intact (a party.updated after race.results); you leave the party, Partner1
#      invites you back (the invite banner), you accept it (a party of 3 again); Partner2 leaves it (a toast)
#   5b. round SP (HUB.md 68): you tick Race and Showoff alone, then lead a party with Partner6 (it accepts your
#      invite) and search: the game sends Race only (a party plays Showoff in a lobby), the hub's party entry
#      searches (round MF: a party of 2 is two humans: its match, race 2, starts at once; Partner6 never connects);
#      after race 2 you leave the party
#   6. join a friend's lobby from Friends: you leave the party; Partner5 (back from watching your race) makes a lobby
#      (friends can join) and you join it from Friends
#   7. a block keeps a rider out of your lobby: Partner4's join of that lobby by its code is refused (you are in it)
#
#   tools/online/social_check.sh --exe EXE --out DIR [--port P] [--keep-frames]
#
# EXE: a host_build.py Linux ssx3_host (the client and the race server). DIR: the results, outside the repos (logs,
# frames with --keep-frames: game pictures, never commit them). The disc: SSX3_ISO, else the path in
# tools/.harness/iso_path (tools/pc/env.sh). Linux only (the Windows path is hub_check.sh). Only this script's own
# processes, stopped by PID; exits 1 when a milestone is missed. About ten minutes (round MF: two races; each rides
# forward with a jump every 5 s: hub_check.sh's ride).
set -u
. "$(dirname "$0")/../pc/env.sh"   # FORK, WS, HARNESS, iso_path (tools/pc/env.sh)
F="$FORK/tools/online"
EXE= OUT= PORT= KEEP=0
while [ $# -gt 0 ]; do
    case $1 in
        --exe) EXE=$2; shift 2;;
        --out) OUT=$2; shift 2;;
        --port) PORT=$2; shift 2;;
        --keep-frames) KEEP=1; shift;;
        *) echo "social_check.sh: unknown option $1" >&2; exit 2;;
    esac
done
[ -x "$EXE" ] && [ -n "$OUT" ] || { echo "usage: social_check.sh --exe EXE --out DIR [--port P]" >&2; exit 2; }
ISO=$(iso_path)
[ -f "$ISO" ] || { echo "social_check.sh: no disc (SSX3_ISO or tools/.harness/iso_path)" >&2; exit 2; }
export SSX3_ISO="$ISO"              # (the hub's race servers read it too; round P94: without it the race failed)
rm -rf -- "${OUT:?}"; mkdir -p "$OUT/runs" "$OUT/you"; : > "$OUT/you/settings.ini"; : > "$OUT/stub.ctl"
[ $KEEP = 0 ] || mkdir -p "$OUT/frames"
{   # the race: forward with a jump every 5 s (hub_check.sh's ride; every slot, the client's own read)
    for s in 0 1 2 3 4 5; do printf '0 %d 22=1\n' $s
        for ((t = 270; t <= 20100; t += 300)); do printf '%d %d 10=1\n%d %d 10=0\n' $t $s $((t + 30)) $s; done
    done | sort -s -n -k1,1; } > "$OUT/ride.txt"
FREE='import socket; s = socket.socket(); s.bind(("127.0.0.1", 0)); print(s.getsockname()[1])'
[ -n "$PORT" ] || PORT=$(python3 -c "$FREE")
HUB_URL="http://127.0.0.1:$PORT"
STEPS="signin,name:hcyou,accept:Partner1,accept:Partner5,accept:Partner6,friend:Partner2,friends:4,block:Partner3"
STEPS="$STEPS,block:Partner4"
STEPS="$STEPS,joinfriend:Partner1,party:3,raced:1,sleep:4,leaveparty,acceptinvite,party:3,party:2,sleep:3,leaveparty"
STEPS="$STEPS,picks:5.7.0,invite:Partner6,party:2,search,raced:2,sleep:4,leaveparty"  # round SP: 5b (MF: race 2)
STEPS="$STEPS,joinfriend:Partner5,sleep:8,mark"
HUB= BOTS= OWN= YOU=
cleanup() {
    for p in $YOU $OWN $BOTS $HUB; do kill "$p" 2>/dev/null; done
    wait 2>/dev/null
}
trap cleanup EXIT
python3 "$F/hub_stub.py" --port "$PORT" --exe "$EXE" --runs "$OUT/runs" --ai-fill 40 --vote 15 --device-interval 1 \
    --ctl "$OUT/stub.ctl" --member-timeout 20 --race-ports $((PORT + 100)) --auto-approve 2 --load-wait 30000 \
    > "$OUT/stub.log" 2>&1 &
HUB=$!
sleep 2
python3 "$F/hub_bots.py" --hub "$HUB_URL" --roles partner1,partner2,partner3 --social --lead-party 2 --you hcyou \
    --delay 25 --stop "$OUT/bots.stop" > "$OUT/bots.log" 2>&1 &
BOTS=$!
# Partner4 (blocked: its join by code refused), Partner5 (a friend: the presence churn while you race) and Partner6
# (a friend: it accepts your party invite, round SP)
python3 - "$HUB_URL" "$OUT" > "$OUT/own.log" 2>&1 <<'PY' &
import http.client, json, os, re, sys, threading, time, urllib.error, urllib.request
hub, out = sys.argv[1], sys.argv[2]
stop = os.path.join(out, "bots.stop")
def call(method, path, body=None, token=""):
    h = {"Content-Type": "application/json", "X-SSX3-Build": "bot"}
    if token:
        h["Authorization"] = "Bearer " + token
    req = urllib.request.Request(hub + path, data=json.dumps(body).encode() if body is not None else None,
                                 method=method, headers=h)
    try:
        with urllib.request.urlopen(req, timeout=10) as r:
            return r.status, json.loads(r.read() or b"{}")
    except urllib.error.HTTPError as e:
        return e.code, json.loads(e.read() or b"{}")
    except OSError:
        return -1, {}
def say(msg):
    print(f"{time.strftime('%H:%M:%S')} {msg}", flush=True)
def hold(token):
    host, port = hub.split("//")[1].split(":")
    while not os.path.exists(stop):
        try:
            c = http.client.HTTPConnection(host, int(port), timeout=30)
            c.request("GET", "/v1/events", headers={"Authorization": "Bearer " + token})
            r = c.getresponse()
            while not os.path.exists(stop) and r.readline():
                pass
        except (OSError, http.client.HTTPException):
            time.sleep(1)
time.sleep(25)
tok = {}
for n in ("Partner4", "Partner5", "Partner6"):
    st, t = call("POST", "/v1/auth/dev", {"name": n})
    tok[n] = t.get("access", "")
    say(f"{n}: signed in ({st})")
    threading.Thread(target=hold, args=(tok[n],), daemon=True).start()
time.sleep(1)
st, d = call("POST", "/v1/friends/requests", {"name": "hcyou"}, tok["Partner5"])
say(f"Partner5: request to hcyou: {st} {d.get('result', d.get('message', ''))}")
st, d = call("POST", "/v1/friends/requests", {"name": "hcyou"}, tok["Partner6"])
say(f"Partner6: request to hcyou: {st} {d.get('result', d.get('message', ''))}")
racing, flips, code, tried, raced = False, 0, "", False, False
while not os.path.exists(stop):
    st, d = call("GET", "/v1/friends", None, tok["Partner6"])     # round SP: Partner6 takes your party invites
    for inv in d.get("social", {}).get("invites", []):
        if inv.get("kind") == "party" and inv.get("from") == "hcyou":
            st, a = call("POST", f"/v1/invites/{inv['id']}/accept", {}, tok["Partner6"])
            say(f"Partner6: accepted hcyou's party invite: {st} {a.get('message', '')}")
    st, d = call("GET", "/v1/friends", None, tok["Partner5"])
    you = next((f for f in d.get("social", {}).get("friends", []) if f.get("name") == "hcyou"), None)
    now = bool(you) and you.get("presence", {}).get("state") == "racing"
    if now != racing:
        say(f"Partner5: hcyou {'races' if now else 'no longer races'} ({flips} flips so far)")
        racing, raced = now, raced or now
    if racing:                                  # the churn: Appear offline flipped every 0.3 s while you race
        flips += 1
        call("PUT", "/v1/me/social", {"appear_offline": flips % 2 == 1}, tok["Partner5"])
        time.sleep(0.3)
        continue
    if flips % 2:
        flips += 1
        call("PUT", "/v1/me/social", {"appear_offline": False}, tok["Partner5"])
    if raced and not code:                      # after your race: Partner5's lobby (friends can join: the default)
        st, d = call("POST", "/v1/lobbies", {}, tok["Partner5"])
        code = d.get("lobby", {}).get("code") or d.get("lobby", {}).get("id", "")
        say(f"Partner5: made a lobby ({st}; visibility {d.get('lobby', {}).get('settings', {}).get('visibility')})")
    if code and not tried and re.search(rf"lobby {code}: hcyou joined", open(os.path.join(out, "stub.log")).read()):
        st, d = call("POST", f"/v1/lobbies/{code}/join", {}, tok["Partner4"])     # you are in it: refused
        say(f"Partner4: join of hcyou's lobby: {st} {d.get('error', '')} {d.get('message', '')}")
        tried = True
    time.sleep(0.5)
say(f"done: {flips} flips")
PY
OWN=$!
( cd "$OUT/you" && exec env SSX3_ISO="$ISO" SSX3_SAVE_DIR="$OUT/you" SSX3_SETTINGS="$OUT/you/settings.ini" \
    SSX3_HIDDEN=1 SSX3_AUDIO=null SSX3_GFX=software SSX3_MOVIES=0 SSX3_INTRO_MOVIES=0 SSX3_CTL="$OUT/you/ctl" \
    SSX3_ONLINE=1 SSX3_ONLINE_HUB=http SSX3_ONLINE_SERVICE="127.0.0.1:$PORT" SSX3_RACE_RESULTS=10 \
    SSX3_PAD_SCRIPT="900-+6:start,+300-+6:up,+60-+6:cross" SSX3_NET_PAD="$OUT/ride.txt" \
    SSX3_HUB_TEST="$STEPS" \
    $([ $KEEP = 1 ] && echo "SSX3_FRAME_DIR=$OUT/frames SSX3_FRAME_EVERY=60") \
    timeout -s KILL 900 "$EXE" > /dev/null 2> "$OUT/you/client.log" ) &
YOU=$!
for ((i = 0; i < 840; i++)); do      # (round MF: 5b's race 2 too)
    grep -aq 'SSX3_HUB_TEST: mark$' "$OUT/you/client.log" 2>/dev/null && break
    kill -0 $YOU 2>/dev/null || break
    sleep 1
done
sleep 4; echo exit > "$OUT/you/ctl"
for ((j = 0; j < 30; j++)); do kill -0 $YOU 2>/dev/null || break; sleep 1; done
touch "$OUT/bots.stop"; printf 'exit\n' > "$OUT/stub.ctl"; sleep 3
echo "social_check: the client's steps ran for ${i} s"
FAIL=0
check() {   # check WHAT FILE PATTERN [AFTER]: a line of FILE matches PATTERN (grep -E), after one matching AFTER
    if sed -n "/${4:-^}/,\$p" "$OUT/$2" | grep -aqE "$3"; then echo "ok: $1"
    else echo "FAIL: $1 ($2: no /$3/${4:+ after /$4/})"; FAIL=1; fi
}
check "Partner1's request accepted" you/client.log 'SSX3_HUB_TEST: accept:Partner1: done'
check "your request accepted by Partner2" bots.log 'partner2.*accepted hcyou'
check "four friends" you/client.log 'SSX3_HUB_TEST: friends:4$'
check "Partner3 blocked" you/client.log 'SSX3_HUB_TEST: block:Partner3: done'
check "joined Partner1's party from Friends" you/client.log 'party: Partner1 \(leads\).*hcyou'
check "the party searches as one entry" bots.log 'party searches Quick Match as one entry'
check "Partner3 (blocked) in the same Quick Match" stub.log 'race 1: race.ready to .*(hcyou.*Partner3|Partner3.*hcyou)'
check "the churn while racing" own.log 'no longer races \([1-9][0-9]+ flips'
check "your race.results (the ring)" you/client.log 'race.results: race [0-9]+, [0-9]+ riders'
check "the party intact after the race" you/client.log 'party: Partner1 \(leads\).*hcyou' 'race.results: race'
check "you left the party" you/client.log 'SSX3_HUB_TEST: leaveparty: done' 'race.results: race'
check "Partner1's invite back" bots.log 'invited hcyou back after the race: 200'
check "the invite accepted" you/client.log 'SSX3_HUB_TEST: acceptinvite: done'
check "a party move as a toast" you/client.log 'ui: toast: Partner2 left the party' 'race.results: race'
check "Partner6 in your party (round SP)" own.log 'Partner6: accepted hcyou.s party invite: 200'
check "your party's search sends Race only (Showoff ticked alone)" you/client.log \
    'queue: search casual: picks 1 \(casual 1, events [0-9]+, ranked 0\), the party.s'
check "your party's search started" you/client.log 'SSX3_HUB_TEST: search: searching'
check "the hub: your party of 2 as one entry" stub.log 'queue: party [0-9]+ \(2 riders\) searches'
check "your party of 2's own match at once (round MF: two humans)" stub.log 'race 2: race.ready to .*hcyou'
check "Partner5's lobby joined from Friends" stub.log 'hcyou joined \([0-9], from Friends\)'
check "Partner4's join of your lobby refused" own.log 'Partner4: join of hcyou.s lobby: 4[0-9][0-9]'
check "no crash" you/client.log 'SSX3_HUB_TEST: mark$'
exit $FAIL
