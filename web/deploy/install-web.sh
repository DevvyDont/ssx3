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
#    keys; later web.db). sock/ is the hub's install's.
[ -d /srv/ssx3/web ] || install -d -o root -g root -m 0755 /srv/ssx3/web
install -d -o root -g ssx3web -m 0750 /srv/ssx3/web/releases
install -d -o ssx3web -g ssx3web -m 0700 /srv/ssx3/web/data

# 3. /etc/ssx3/web.env: the uid, the gid and the names the site answers (the alpha's domain, from Caddy's site
#    block, and loopback for /healthz). Rewritten each time from the box itself; nothing secret (WEB.md 3.6).
domain=$(awk '!/^[[:space:]]*#/ && NF >= 2 && $NF == "{" && $1 !~ /^[({]/ {print $1; exit}' /etc/caddy/Caddyfile)
[ -n "$domain" ] || { echo "no site address in /etc/caddy/Caddyfile"; exit 1; }
cat > /etc/ssx3/web.env.new <<EOT
# /etc/ssx3/web.env (web/deploy/install-web.sh rewrites it): the website's settings. Nothing secret: the internal
# API's secret comes on standard input (/etc/ssx3/discord.env).
WEB_UID=$WUID
WEB_GID=$WGID
WEB_ALLOWED_HOSTS=$domain;localhost;127.0.0.1
EOT
chmod 0600 /etc/ssx3/web.env.new
mv -f /etc/ssx3/web.env.new /etc/ssx3/web.env

# 4. The unit, the operations script, the runtime image (by digest, from the unit).
install -m 0644 ssx3-web.service /etc/systemd/system/ssx3-web.service
install -m 0750 ssx3-web-ops /usr/local/sbin/ssx3-web-ops
install -d -m 0755 /usr/local/share/ssx3
[ -f README.md ] && install -m 0644 README.md /usr/local/share/ssx3/WEB-DEPLOY.md
systemctl daemon-reload
systemctl enable ssx3-web.service >/dev/null 2>&1
image=$(sed -n 's/^Environment=WEB_IMAGE=//p' ssx3-web.service)
image=$image@$(sed -n 's/^Environment=WEB_IMAGE_DIGEST=//p' ssx3-web.service)
docker image inspect "$image" >/dev/null 2>&1 || docker pull -q "$image" >/dev/null
echo "image: $image"

# 5. Caddy's web mode (not switched to: ssx3-ops site web).
install -o root -g caddy -m 0640 web.caddy /etc/caddy/ssx3/modes/web.caddy

echo "website installed: user ssx3web (uid $WUID). The hub's /etc/ssx3/hub.env: SSX3_WEB_UID=$WUID."
echo "next: ssx3-ops web release-add DIR ID; ssx3-ops web release-use ID; ssx3-ops web status; ssx3-ops site web"
