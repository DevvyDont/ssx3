#!/bin/bash
# sign_release.sh: the user signs a release's manifest, in their own terminal (round L1c1; notes/launcher/RELEASE.md 3;
# DESIGN.md 2.9, R-7, Q-L20). One command and one passphrase prompt; everything else is prepared by release.sh.
#
#   tools/pc/sign_release.sh ID [--out DIR] [--key FILE] [--keys DIR]
#
# ID         the release (DIR/<id>, from tools/pc/release.sh --launcher, or --reissue for a rollback)
# --out DIR  the releases' folder (release.sh's; default WS/releases)
# --key FILE the private key, a passphrase-protected PEM (default ~/.ssx3-release-key/release.pem; the backup key,
#            for a recovery launcher only, from its offline copy)
# --keys DIR the public keys the signature must verify with (default launcher/keys: release.pub.pem, backup.pub.pem)
#
# Only the user runs it (an agent's shell keeps a transcript): it refuses to run without a terminal, and the
# passphrase is read by openssl from the terminal, never from a command line, the environment or a file. It checks
# that the release folder still matches the newest unsigned manifest (DIR/<id>/seq-<N>/manifest.json: its zips' sizes
# and hashes, their members), shows what is signed, signs it (openssl dgst -sha256 -sign: the one prompt), verifies
# the signature with the public keys and writes DIR/<id>/seq-<N>/manifest.sig. Next, anyone: release.sh --finish ID.
set -euo pipefail
. "$(dirname "$0")/env.sh"      # FORK, WS, DEPS
OUTROOT=$WS/releases KEY=$HOME/.ssx3-release-key/release.pem KEYS=$FORK/launcher/keys ID=
usage() { echo "usage: $0 ID [--out DIR] [--key FILE] [--keys DIR]" >&2; exit 2; }
while [ $# -gt 0 ]; do
    case "$1" in
        --out) OUTROOT=$2; shift 2;;
        --key) KEY=$2; shift 2;;
        --keys) KEYS=$2; shift 2;;
        -*) usage;;
        *) [ -z "$ID" ] || usage; ID=$1; shift;;
    esac
done
[ -n "$ID" ] || usage
die() { echo "sign_release: $*" >&2; exit 1; }
RM=$FORK/tools/pc/release_manifest.py
[ -t 0 ] && [ -t 1 ] || die "run it yourself, in your own terminal: the passphrase is read from the terminal only"
R=$OUTROOT/$ID
[ -d "$R" ] || die "no release folder $R"
Q= n=0
for q in "$R"/seq-*; do
    [ -f "$q/manifest.json" ] && [ ! -f "$q/manifest.sig" ] && [ "${q##*/seq-}" -gt "$n" ] && { n=${q##*/seq-}; Q=$q; }
done
[ -n "$Q" ] || die "no unsigned manifest in $R/seq-*/ (tools/pc/release.sh --launcher, or --reissue, first)"
[ -f "$KEY" ] || die "no private key at $KEY (--key FILE)"
head -n1 "$KEY" | grep -qx -- '-----BEGIN ENCRYPTED PRIVATE KEY-----' \
    || die "$KEY is not a passphrase-protected key (RELEASE.md 6)"
[ -f "$KEYS/release.pub.pem" ] || [ -f "$KEYS/backup.pub.pem" ] \
    || die "no public keys in $KEYS (release.pub.pem, backup.pub.pem): the key sitting first (RELEASE.md 6)"
python3 -I "$RM" check "$Q/manifest.json" --zips "$R" > /dev/null \
    || die "the release folder no longer matches $Q/manifest.json: run release.sh again"
# round L1f: a launcher that trusts test keys (a dry run's, SSX3PLUS_TEST_KEYS) is never signed for the fork's keys
LZ=$(python3 -I -c 'import json, sys; print(json.load(open(sys.argv[1]))["launcher"]["zip"]["name"])' "$Q/manifest.json")
LKIND=$(python3 -I "$RM" exe-metadata "$R/$LZ" | sed -n 's/^keys=//p') || die "$LZ: no launcher exe metadata"
[ "$LKIND" = release ] || [ "$KEYS" != "$FORK/launcher/keys" ] \
    || die "$LZ's launcher trusts TEST keys (a dry run's release): not signed for the fork's keys"
echo "Signing the SSX3+ release manifest $Q/manifest.json:"
python3 -I "$RM" summary "$Q/manifest.json"
rm -f -- "$Q/manifest.sig.part"
if ! openssl dgst -sha256 -sign "$KEY" -out "$Q/manifest.sig.part" "$Q/manifest.json"; then
    rm -f -- "$Q/manifest.sig.part"
    die "not signed (a wrong passphrase?)"
fi
if ! who=$(python3 -I "$RM" verify "$Q/manifest.json" "$Q/manifest.sig.part" --keys "$KEYS"); then
    rm -f -- "$Q/manifest.sig.part"
    die "the signature does not verify with $KEYS's public keys: the wrong private key?"
fi
mv -- "$Q/manifest.sig.part" "$Q/manifest.sig"
echo "Signed with the $who key: $Q/manifest.sig"
[ "$who" = release ] || echo "(the backup key: launchers use this manifest's launcher part only)"
echo "Next (anyone, an agent too): tools/pc/release.sh --finish $ID" \
    "$([ "$OUTROOT" = "$WS/releases" ] || echo "--out $OUTROOT")"
