#!/bin/bash
# release_race.sh (round DP2): a scripted Quick Match race through a release, in the alpha VPS's runtime image
# (notes/online/OPS.md 12). The deployed hub signs in only through the real Discord, so this runs a second hub of the
# same release beside it, on loopback: the release's hub_stub.py in alpha mode (start-hub's flags, Discord's values on
# its standard input, the release's build id and data hash required), its clean ssx3_server, N headless Linux clients
# of the same build (the release's fixed online settings; SSX3_ONLINE_SERVICE points them at this hub) and
# tools/online/fake_discord.py as Discord and the riders' browser (an invite per rider through the admin socket).
# HTTP on 127.0.0.1:47811, races on 37410-37413: the deployed hub keeps its own.
#
#   (in the container) /opt/test/release_race.sh [SECONDS] [CLIENTS] [RULES]   # default 1200 s, 2 clients
#   /opt/ssx3 = the release (ro); /opt/test = this, ssx3_host (release.sh's build_win/ssx3_host), fake_discord.py,
#   hub_bots.py unused; /out = results (hub.log, fake.log, cN/client.log, runs/raceN_*/server.log)
# Round K17 (OPS.md 20): RULES ctm=1 rides a co-op Conquer the Mountain session instead (release_ctm.py beside this:
# its own steps and checks; the career servers on 37620-37621).
# Round TO (OPS.md 18): RULES (e.g. pack=TRK_GARI, pack=OG_SNOW/mode=jam/heats=2;
# a backcountry course needs its mode: pack=OG_UNTRACK/mode=race, else it is Free Ride) races a Track Packs track instead
# of Quick Match: a pack set mounted at /packs (read only; ssx3-ops packs-build's, or a staging conversion) is the
# hub's --packs and every client's installed packs (SSX3_PACKS_DIR); client 1 makes a lobby (code K7M2QA) on RULES,
# the others join it, all ready, client 1 starts. The race server reads the pack through its sandbox (--ro).
# Prints each client's desync count, the race server's last net line per slot and the hub's standings; exit 0 when
# the race ended with every client in it and no desync.
set -u
R=/opt/ssx3 T=/opt/test O=/out H=47811 F=47815 N=${2:-2} RULES=${3:-}
if [ "$RULES" = ctm=1 ]; then export HOME=/tmp; exec python3 -I $T/release_ctm.py "${1:-1200}"; fi
PK=() LOBBY=()
if [ -n "$RULES" ]; then                # round TO: a lobby on a Track Packs track
    [ -f /packs/tricky/manifest.json ] || [ -f /packs/ssx/manifest.json ] \
        || { echo "release_race: RULES $RULES needs a pack set at /packs"; exit 2; }
    PK=(--packs /packs) LOBBY=(--code K7M2QA)
fi
export HOME=/tmp
mkdir -p $O/state $O/runs $O/crash
: > $O/state/hub.ctl
. $R/release.env
SANDBOX=                                # round P12: through the release's race server launcher, as start-hub
[ ! -f $R/race_sandbox.py ] || SANDBOX="--sandbox $R/race_sandbox.py"
{ for s in 0 1 2 3 4 5; do sh=$((s * 7)); printf '%d %d 22=1\n' $sh $s
    for ((t = 270 + sh; t <= 20100; t += 300)); do printf '%d %d 10=1\n%d %d 10=0\n' $t $s $((t + 30)) $s; done
  done | sort -s -n -k1,1; } > $O/ride.txt
red=http://127.0.0.1:$H/auth/discord/callback
python3 $T/fake_discord.py --port $F --client-id 100000000000000001 --secret fake-test-secret --redirect $red \
    --hub http://127.0.0.1:$H --watch $O --invites $O/invites.txt > $O/fake.log 2>&1 &
FAKE=$!
printf 'DISCORD_CLIENT_ID=100000000000000001\nDISCORD_CLIENT_SECRET=fake-test-secret\nDISCORD_REDIRECT_URI=%s\n' $red \
| python3 $R/hub/hub_stub.py --alpha --http 127.0.0.1:$H --discord-env - --race-addr 127.0.0.1 --race-bind 0.0.0.0 \
    --race-ports 37410-37413 --max-races 4 --exe $R/ssx3_server --runs $O/runs --state $O/state/hub_state.json \
    --ctl $O/state/hub.ctl --admin-sock $O/state/admin.sock --crash-dir $O/crash \
    --builds "$SSX3_BUILDS" --data "$SSX3_DATA" --discord-base http://127.0.0.1:$F $SANDBOX \
    --device-rate 60 --rate 50/100 --ai-fill 60 --vote 15 --device-interval 1 "${PK[@]}" "${LOBBY[@]}" \
    > $O/hub.log 2>&1 &
HUB=$!
for ((w = 0; w < 50; w++)); do [ -S $O/state/admin.sock ] && break; sleep 0.2; done
CLI=()
for ((c = 1; c <= N; c++)); do
    mkdir -p $O/c$c
    code=$(python3 $R/hub/hub_admin.py --sock $O/state/admin.sock invite "race test c$c" \
        | grep -oE '[A-Z0-9]{5}-[A-Z0-9]{5}' | head -1)
    echo "c$c $code" >> $O/invites.txt
    steps="signin,name:racetest$c,quick"
    if [ -n "$RULES" ]; then            # round TO: client 1 hosts the pack lobby, the others join it
        steps="signin,name:racetest$c,sleep:20,join:K7M2QA,ready"
        [ $c = 1 ] && steps="signin,name:racetest1,packs:1,create,rules:$RULES,ready,start:$N"
    fi
    (cd $O/c$c && exec env ${RULES:+SSX3_PACKS_DIR=/packs} SSX3_ISO=${SSX3_ISO:-/discs/ssx3_usa.iso} SSX3_HIDDEN=1 \
        SSX3_AUDIO=null SSX3_GFX=null \
        SSX3_MOVIES=0 SSX3_INTRO_MOVIES=0 SSX3_RACE_RESULTS=10 SSX3_NET_PAD=$O/ride.txt SSX3_CTL=$O/c$c/ctl \
        SSX3_SAVE_DIR=$O/c$c SSX3_SETTINGS=$O/c$c/settings.ini SSX3_CRASH_DIR=$O/c$c \
        SSX3_ONLINE_SERVICE=127.0.0.1:$H SSX3_HUB_TEST="$steps" \
        SSX3_PAD_SCRIPT="900-+6:start,+300-+6:up,+60-+6:cross" $T/ssx3_host 2> $O/c$c/client.log) &
    CLI+=($!)
done
echo "release_race: $SSX3_BUILDS, $N client(s), $(wc -l < $O/invites.txt) invite(s)"
end=$((SECONDS + ${1:-1200}))
while [ $SECONDS -lt $end ] && ! grep -q 'the race is over' $O/hub.log 2> /dev/null; do sleep 5; done
sleep 20
rc=0
grep -q 'the race is over' $O/hub.log || { echo "release_race: no race ended in time"; rc=1; }
# 0.9.11's deploy (OPS.md 12.17): a race the hub's time limit ended is "over (failed)" with no standings, and is no pass.
# The scripted riders never steer: on a course with a hollow (Untracked) one may not get home, so look before you ship.
if grep -q 'race 1: the race is over' $O/hub.log && ! grep -q 'race 1: the race is over (finished)' $O/hub.log; then
    echo "release_race: the race ended without a result (a rider not home at the time limit, or a failure)"; rc=1
fi
# Round DR2: a race the limit or a crash stopped keeps the results of the riders home ("finished" too): no pass either.
# (A scripted rider the race's own finish clock timed out is a result.)
if grep -q 'race 1: no standings' $O/hub.log; then
    grep 'race 1: no standings' $O/hub.log | cut -c1-160; echo "release_race: the race server did not end the race"; rc=1
fi
grep -aE 'quick match|packs: |race 1: (server pid|race.ready|the race is over)' $O/hub.log | sed 's/, seed [^,]*//' \
    | cut -c1-200
for ((c = 1; c <= N; c++)); do
    d=$(grep -aci 'desync at tick' $O/c$c/client.log)
    fixed=$(grep -acE 'settings\] release: the online service is' $O/c$c/client.log)
    echo "c$c: desyncs $d; the release's online settings logged: $fixed"
    [ "$d" = 0 ] || rc=1
done
srv=$(ls -d $O/runs/race1_* 2> /dev/null | head -1)
[ -n "$srv" ] && grep -a '^\[net\] tick' "$srv/server.log" | tail -n "$N" | sed 's/; secure.*//' | cut -c1-200
if [ -n "$RULES" ]; then                # round TO: the track line, and the server loaded that track from /packs
    tl=$(grep -a '^track ' "$srv/race.txt" 2> /dev/null)
    ld=$(grep -aoE "the race.s imported track: .* loads [A-Z0-9_]+ at location 22" "$srv/server.log" 2> /dev/null)
    echo "release_race: ${tl:-no track line}; the server: ${ld:-did not load the track}"
    { [ -n "$tl" ] && [ -n "$ld" ]; } || rc=1
    grep -a '^\[sandbox\]' "$srv/server.log" | tr ';' '\n' | grep -a '/packs' | head -2 | sed 's/^ */sandbox: /'
fi
humans=$(grep -aoE 'race 1: server pid [0-9]+ on [^,]+, [0-9]+ human' $O/hub.log | grep -oE '[0-9]+ human' \
    | cut -d' ' -f1)
[ "${humans:-0}" = "$N" ] || { echo "release_race: the race had ${humans:-0} human(s), not $N"; rc=1; }
for p in "${CLI[@]}"; do kill "$p" 2> /dev/null; done
sleep 2; kill $FAKE 2> /dev/null; kill -TERM $HUB; wait $HUB 2> /dev/null
echo "release_race: $([ $rc = 0 ] && echo OK || echo FAIL)"
exit $rc
