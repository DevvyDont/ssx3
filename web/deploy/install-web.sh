#!/bin/bash
# install-web.sh: sets up (or brings up to date) the website on the alpha VPS (docs/online/WEB.md 3.8, round WB1;
# web/deploy/README.md). Run as root on the box, from a copy of web/deploy:   sudo ./install-web.sh
# Idempotent. It needs the hub's install (tools/online/vps/install.sh: /srv/ssx3, Caddy's site and modes) and never
# touches the hub, its files or the site mode in use; `ssx3-ops site web` switches Caddy over when the site is up.
# It doesn't start the website: that needs a release (ssx3-ops web release-add, release-use).
set -euo pipefail
umask 022
cd "$(dirname "$0")"
[ "$(id -u)" = 0 ] || { echo "run as root (sudo)"; exit 1; }
[ -d /srv/ssx3 ] && [ -d /etc/caddy/ssx3/modes ] || { echo "the hub's install comes first (tools/online/vps)"; exit 1; }
command -v docker >/dev/null && command -v caddy >/dev/null && command -v curl >/dev/null \
    || { echo "docker, caddy and curl are needed"; exit 1; }

# 1. The website's user: its own (not ssx3), no login, no home. The group may exist already: the hub's install.sh
#    makes it for the internal API's socket folder (either install may come first).
getent group ssx3web >/dev/null || groupadd --system ssx3web
id ssx3web >/dev/null 2>&1 \
    || useradd --system -g ssx3web --no-create-home --home-dir /nonexistent --shell /usr/sbin/nologin ssx3web
WUID=$(id -u ssx3web) WGID=$(getent group ssx3web | cut -d: -f3)

# 2. Folders: releases/ (root, readable by the site), data/ (the site's only writable folder: the Data Protection
#    keys and web.db), backup/ (root only: `ssx3-ops web backup`'s copies of web.db), downloads/ (round WB6b: the
#    client zips /get serves, read-only to the site), shots/ (round WLB: the leaderboards' track pictures,
#    `ssx3-ops web shots-add`, read-only to the site). sock/ is the hub's install's.
[ -d /srv/ssx3/web ] || install -d -o root -g root -m 0755 /srv/ssx3/web
install -d -o root -g ssx3web -m 0750 /srv/ssx3/web/releases
install -d -o ssx3web -g ssx3web -m 0700 /srv/ssx3/web/data
install -d -o root -g root -m 0700 /srv/ssx3/web/backup
install -d -o root -g ssx3web -m 0750 /srv/ssx3/web/downloads   # round WB6b: /get's zips (`ssx3-ops web downloads-add`)
install -d -o root -g ssx3web -m 0750 /srv/ssx3/web/shots       # round WLB: track pictures (`ssx3-ops web shots-add`)

# 3. /etc/ssx3/web.env: the uid, the gid, the root admin and the names the site answers (every name on Caddy's site
#    line, and loopback for /healthz). A move to a new domain lists both, the new one first
#    (`new.example, old.example {`; the hub's install.sh, OPS.md 1): the first is the site's own name (web.caddy sends
#    browsers there), and all of them are allowed hosts. Rewritten each time from the box itself; nothing secret
#    (WEB.md 3.6). The root admin's Discord id (WEB.md 3.6, Q-WEB6) is set by hand on the box, never in git: a rewrite
#    keeps the line as it was.
# Only a top-level block names the site: Caddy's global options block ({ ... }, e.g. a temporary `log NAME {`) and
# snippets ((name) {) are skipped (2026-12-15: a global `log tlsdebug {` was read as the site line).
site_awk='/^[[:space:]]*#/ { next }
    depth == 0 && NF >= 2 && $NF == "{" && $1 !~ /^[({]/ { sub(/[[:space:]]*\{[[:space:]]*$/, ""); gsub(/,/, " "); print; exit }
    { line = $0; sub(/#.*/, "", line); depth += gsub(/\{/, "{", line) - gsub(/\}/, "}", line) }'
names=$(awk "$site_awk" /etc/caddy/Caddyfile)
hosts=
for name in $names; do
    name=${name#*://}; name=${name%%/*}; name=${name%:*}
    [[ $name =~ ^[A-Za-z0-9]([A-Za-z0-9.-]*[A-Za-z0-9])?$ ]] || { echo "unexpected site address: $name"; exit 1; }
    hosts=$hosts${hosts:+;}$name
done
[ -n "$hosts" ] || { echo "no site address in /etc/caddy/Caddyfile"; exit 1; }
canonical=${hosts%%;*}
root_admin=
[ -f /etc/ssx3/web.env ] && root_admin=$(sed -n 's/^WEB_ROOT_ADMIN_DISCORD_ID=//p' /etc/ssx3/web.env | tail -1)
[[ $root_admin =~ ^[0-9]{0,20}$ ]] \
    || { echo "WEB_ROOT_ADMIN_DISCORD_ID in /etc/ssx3/web.env isn't a Discord id"; exit 1; }
downloads=true
[ -f /etc/ssx3/web.env ] && grep -q '^WEB_DOWNLOADS=false$' /etc/ssx3/web.env && downloads=false
site_public=false
[ -f /etc/ssx3/web.env ] && grep -q '^WEB_PUBLIC=true$' /etc/ssx3/web.env && site_public=true
site_indexing=false
[ -f /etc/ssx3/web.env ] && grep -q '^WEB_INDEXING=true$' /etc/ssx3/web.env && site_indexing=true
# Round WB9 (Q-WEB14): the legal pages' operator and contact, set by hand like the root admin and kept by a rewrite;
# letters, digits, spaces and @ . _ ( ) / : + - only (they go through systemd into the container's environment).
operator=
contact=
[ -f /etc/ssx3/web.env ] && operator=$(sed -n 's/^WEB_OPERATOR=//p' /etc/ssx3/web.env | tail -1)
[ -f /etc/ssx3/web.env ] && contact=$(sed -n 's/^WEB_CONTACT=//p' /etc/ssx3/web.env | tail -1)
legal_re='^[A-Za-z0-9@._ ()/:+-]{0,80}$'
[[ $operator =~ $legal_re ]] || { echo "WEB_OPERATOR in /etc/ssx3/web.env has characters it can't have"; exit 1; }
[[ $contact =~ $legal_re ]] || { echo "WEB_CONTACT in /etc/ssx3/web.env has characters it can't have"; exit 1; }
cat > /etc/ssx3/web.env.new <<EOT
# /etc/ssx3/web.env (web/deploy/install-web.sh rewrites it): the website's settings. Nothing secret: the internal
# API's secret comes on standard input (/etc/ssx3/discord.env).
WEB_UID=$WUID
WEB_GID=$WGID
WEB_ALLOWED_HOSTS=$hosts;localhost;127.0.0.1
# The root admin's Discord id (set by hand; kept by a rewrite; empty: none).
WEB_ROOT_ADMIN_DISCORD_ID=$root_admin
# Round WB6b: /get serves the client zip to signed-in riders (true), or says it isn't available (false; kept by a
# rewrite). Then: systemctl restart ssx3-web.
WEB_DOWNLOADS=$downloads
# Round WB7b: the public pages without a sign-in (true), and search engines may index them (true; only while
# WEB_PUBLIC is true). Both false until the user says so; kept by a rewrite. Then: systemctl restart ssx3-web.
WEB_PUBLIC=$site_public
WEB_INDEXING=$site_indexing
# Round WB9: who runs the site and how to reach them, on the legal pages (set by hand; kept by a rewrite; empty: "the
# alpha's team"). Then: systemctl restart ssx3-web.
WEB_OPERATOR=$operator
WEB_CONTACT=$contact
EOT
chmod 0600 /etc/ssx3/web.env.new
mv -f /etc/ssx3/web.env.new /etc/ssx3/web.env

# 4. The unit, the operations script, the runtime image (by digest, from the unit).
install -m 0644 ssx3-web.service /etc/systemd/system/ssx3-web.service
install -m 0750 ssx3-web-ops /usr/local/sbin/ssx3-web-ops
install -d -m 0755 /usr/local/share/ssx3
[ -f README.md ] && install -m 0644 README.md /usr/local/share/ssx3/WEB-DEPLOY.md
# Round LW (the launcher's DESIGN.md 2.8): downloads-add checks a release's signed envelope with the fork's
# tools/pc/release_manifest.py and the release's public keys (launcher/keys/release.pub.pem, backup.pub.pem), copied
# beside this script (web/deploy/README.md). Both are public; no private key ever comes to the box. Kept when absent
# from the copy (an update of the website alone).
[ -f release_manifest.py ] && install -m 0644 release_manifest.py /usr/local/share/ssx3/release_manifest.py
install -d -m 0755 /usr/local/share/ssx3/launcher-keys
for key in release.pub.pem backup.pub.pem; do
    [ -f "$key" ] || continue
    openssl pkey -pubin -in "$key" -noout 2>/dev/null || { echo "$key: not a public key"; exit 1; }
    install -m 0644 "$key" /usr/local/share/ssx3/launcher-keys/$key
done
command -v openssl >/dev/null && command -v python3 >/dev/null \
    || echo "note: downloads-add needs python3 and openssl (apt-get install python3 openssl)"
systemctl daemon-reload
systemctl enable ssx3-web.service >/dev/null 2>&1
image=$(sed -n 's/^Environment=WEB_IMAGE=//p' ssx3-web.service)
image=$image@$(sed -n 's/^Environment=WEB_IMAGE_DIGEST=//p' ssx3-web.service)
docker image inspect "$image" >/dev/null 2>&1 || docker pull -q "$image" >/dev/null
echo "image: $image"

# 5. Caddy's web mode, with the site's own name in place of WEB_CANONICAL (not switched to: ssx3-ops site web, which
#    validates first). When the web mode is already the site's, Caddy reads the new file at its next reload.
sed "s/WEB_CANONICAL/$canonical/g" web.caddy > /etc/caddy/ssx3/modes/web.caddy.new
chown root:caddy /etc/caddy/ssx3/modes/web.caddy.new
chmod 0640 /etc/caddy/ssx3/modes/web.caddy.new
mv -f /etc/caddy/ssx3/modes/web.caddy.new /etc/caddy/ssx3/modes/web.caddy

echo "website installed: user ssx3web (uid $WUID), answering $hosts (its own name first)."
echo "The hub's /etc/ssx3/hub.env: SSX3_WEB_UID=$WUID."
echo "next: ssx3-ops web release-add DIR ID; ssx3-ops web release-use ID; ssx3-ops web status; ssx3-ops site web"
