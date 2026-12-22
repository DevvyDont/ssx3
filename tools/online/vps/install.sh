#!/bin/bash
# install.sh: sets up (or brings up to date) the alpha VPS's runtime from this folder (notes/online/OPS.md, round DP).
# Run as root on the box, from a copy of tools/online/vps:   sudo ./install.sh
# Idempotent. It never touches /srv/ssx3/discs' files or a release; it keeps an existing /etc/ssx3/hub.env and Caddy's
# alpha.caddy (the testers); /etc/ssx3/discord.env only gains the internal API's secret once (round LB2). SSH: it
# installs the keys-only drop-in, checks `sshd -t` and reloads sshd (existing sessions stay). ufw: 22/tcp stays open at
# every step.
set -euo pipefail
umask 022
cd "$(dirname "$0")"
[ "$(id -u)" = 0 ] || { echo "run as root (sudo)"; exit 1; }
id ssx3 >/dev/null 2>&1 || { echo "no ssx3 user (it owns the discs; see OPS.md)"; exit 1; }
command -v docker >/dev/null && command -v caddy >/dev/null && command -v ufw >/dev/null \
    || { echo "docker, caddy and ufw are needed"; exit 1; }
UID3=$(id -u ssx3) GID3=$(id -g ssx3)

# 1. Folders (OPS.md "Layout"). Caddy's user can't enter /srv/ssx3 at all; its only files are in /srv/www.
install -d -o root -g ssx3 -m 0750 /srv/ssx3 /srv/ssx3/releases
install -d -o ssx3 -g ssx3 -m 0700 /srv/ssx3/state /srv/ssx3/crash
install -d -o ssx3 -g ssx3 -m 0700 /srv/ssx3/replays    # round RP2: the replays (the hub's --replays /replays)
install -d -o ssx3 -g ssx3 -m 0750 /srv/ssx3/runs
install -d -o root -g root -m 0700 /srv/ssx3/backup
[ -d /srv/ssx3/discs ] || install -d -o ssx3 -g ssx3 -m 0750 /srv/ssx3/discs
# round TO: the Track Packs converted from the discs (ssx3-ops packs-build; the unit mounts it read only)
install -d -o root -g ssx3 -m 0750 /srv/ssx3/packs
install -d -o root -g root -m 0755 /srv/www
install -d -o root -g caddy -m 0750 /srv/www/alpha
install -d -o root -g root -m 0700 /etc/ssx3
install -d -o root -g root -m 0755 /usr/local/share/ssx3 /usr/local/share/ssx3/image
# Round LB2 (fork issue #20; WEB.md 3.5, 3.8): the website's internal API's socket folder. The group ssx3web only (its
# user, container and unit come with the website's deploy); sock/ setgid, so the socket the hub makes there (as ssx3)
# is group ssx3web; the website can search it but not write in it. /srv/ssx3/web's other folders are the website's.
getent group ssx3web >/dev/null || groupadd --system ssx3web
[ -d /srv/ssx3/web ] || install -d -o root -g root -m 0755 /srv/ssx3/web
install -d -o ssx3 -g ssx3web -m 2750 /srv/ssx3/web/sock
chown ssx3:ssx3web /srv/ssx3/web/sock
chmod 2750 /srv/ssx3/web/sock

# 2. The hub's settings (kept if present). The race address is the box's public IPv4 (never written in git).
if [ ! -f /etc/ssx3/hub.env ]; then
    addr=$(ip -4 -o addr show scope global | awk '{split($4, a, "/"); print a[1]; exit}')
    cat > /etc/ssx3/hub.env <<EOF
# /etc/ssx3/hub.env (round DP): the hub container's settings (ssx3-hub.service). No secrets: Discord's are in
# discord.env. Changing a value: edit, then \`ssx3-ops restart\` between races.
SSX3_IMAGE=ssx3-alpha:current
SSX3_UID=$UID3
SSX3_GID=$GID3
SSX3_HUB_HTTP=127.0.0.1:47800
SSX3_RACE_ADDR=$addr
SSX3_RACE_PORTS=37400-37403
SSX3_MAX_RACES=4
# Round LB2: the website's internal API (OPS.md "The website's internal API"): set when the website deploys, then
# \`ssx3-ops restart\` between races. Its secret is discord.env's SSX3_INTERNAL_SECRET.
# SSX3_INTERNAL_SOCK=/web/sock/internal.sock
EOF
    chmod 0600 /etc/ssx3/hub.env
fi
# Round P12: the internal API's writes, a switch of their own (commented out: off until the user and the website turn
# them on, with a release of 0.6.0 or later, whose race servers are sandboxed; OPS.md 14). Added once to an older
# hub.env too.
if ! grep -q 'SSX3_INTERNAL_WRITES' /etc/ssx3/hub.env; then
    cat >> /etc/ssx3/hub.env <<'EOF'
# Round P12: the internal API's writes (the website's admin and account actions). Off: every write is 403 writes_off.
# On only when the user and the website decide, then `ssx3-ops restart` between races (OPS.md 14).
# SSX3_INTERNAL_WRITES=1
EOF
fi
# Round P12b: the internal API answers only the website's user (--internal-uid): its uid, added once (commented out
# until the website's user exists; OPS.md 14).
if ! grep -q 'SSX3_WEB_UID' /etc/ssx3/hub.env; then
    cat >> /etc/ssx3/hub.env <<'EOF'
# Round P12b: the internal API answers only this uid (the website's user: `id -u ssx3web`); set it with the internal
# socket, then `ssx3-ops restart` between races (OPS.md 14).
# SSX3_WEB_UID=
EOF
fi
# Round K17 (OPS.md 20): online Conquer the Mountain, added once, on (the user, 2026-12-22). A release before 0.10.0
# ignores the lines.
if ! grep -q 'SSX3_CTM=' /etc/ssx3/hub.env; then
    [ -z "$(tail -c1 /etc/ssx3/hub.env)" ] || echo >> /etc/ssx3/hub.env
    cat >> /etc/ssx3/hub.env <<'EOF'
# Round K17: online Conquer the Mountain (OPS.md 20): 1 on, 0 off (`ssx3-ops ctm off` and `ctm on` set it and restart
# the hub; the careers stay). Its servers' ports (the firewall allows these twelve), the sessions riding at once, the
# ticks between two commits (60 a second).
SSX3_CTM=1
SSX3_CTM_PORTS=37600-37611
SSX3_MAX_CTM=6
SSX3_CTM_COMMIT=3600
EOF
fi
[ -f /etc/ssx3/discord.env ] || echo "note: /etc/ssx3/discord.env is missing (the user's Discord values; OPS.md)"
# Round LB2: the internal API's bearer secret, one line of discord.env (the hub's and the website's standard input:
# one copy, one rotation point). Made once, 64 hex characters; never printed. An older hub ignores the line.
if [ -f /etc/ssx3/discord.env ] && ! grep -q '^SSX3_INTERNAL_SECRET=' /etc/ssx3/discord.env; then
    [ -z "$(tail -c1 /etc/ssx3/discord.env)" ] || echo >> /etc/ssx3/discord.env
    printf 'SSX3_INTERNAL_SECRET=%s\n' "$(od -An -N32 -tx1 /dev/urandom | tr -d ' \n')" >> /etc/ssx3/discord.env
    chmod 0600 /etc/ssx3/discord.env
    echo "note: SSX3_INTERNAL_SECRET added to /etc/ssx3/discord.env (the internal API's secret; not shown)"
fi

# 3. The box's drop-ins: journald's cap, no LLMNR, SSH keys only.
install -d /etc/systemd/journald.conf.d /etc/systemd/resolved.conf.d
install -m 0644 journald-ssx3.conf /etc/systemd/journald.conf.d/ssx3.conf
install -m 0644 resolved-ssx3.conf /etc/systemd/resolved.conf.d/00-ssx3.conf
systemctl restart systemd-journald systemd-resolved
if ! cmp -s sshd-ssx3.conf /etc/ssh/sshd_config.d/00-ssx3-hardening.conf; then
    install -m 0644 sshd-ssx3.conf /etc/ssh/sshd_config.d/00-ssx3-hardening.conf.new
    mv /etc/ssh/sshd_config.d/00-ssx3-hardening.conf.new /etc/ssh/sshd_config.d/00-ssx3-hardening.conf
    sshd -t && systemctl reload ssh
fi

# 4. The firewall: only SSH, the web and the race ports (ALPHA.md 3.7). Allows first, then deletes.
ufw allow OpenSSH >/dev/null
ufw allow 80/tcp >/dev/null
ufw allow 443/tcp >/dev/null
ufw allow 443/udp comment "HTTP/3 (Caddy)" >/dev/null
ufw allow 37400:37403/udp comment "ssx3 race servers" >/dev/null
ufw allow 37600:37611/udp comment "ssx3 career servers" >/dev/null     # round K17 (Conquer the Mountain's segments)
ufw delete allow 7777/udp >/dev/null 2>&1 || true
ufw status | grep -q "^Status: active" || ufw --force enable >/dev/null

# 5. The operations script, the runbook, the image's Dockerfile, the units.
install -m 0750 ssx3-ops /usr/local/sbin/ssx3-ops
[ -f OPS.md ] && install -m 0644 OPS.md /usr/local/share/ssx3/OPS.md
install -m 0644 Dockerfile /usr/local/share/ssx3/image/Dockerfile
for u in ssx3-hub.service ssx3-backup.service ssx3-backup.timer ssx3-cleanup.service ssx3-cleanup.timer; do
    install -m 0644 "$u" /etc/systemd/system/"$u"
done
systemctl daemon-reload
systemctl enable --now ssx3-backup.timer ssx3-cleanup.timer >/dev/null
systemctl enable ssx3-hub.service >/dev/null 2>&1
docker image inspect ssx3-alpha:current >/dev/null 2>&1 || /usr/local/sbin/ssx3-ops image

# 6. Caddy: the site block on the box's current domain, its modes; the placeholder until a hub runs.
install -d -o root -g caddy -m 0750 /etc/caddy/ssx3 /etc/caddy/ssx3/modes
for m in placeholder hub; do
    install -o root -g caddy -m 0640 caddy/$m.caddy /etc/caddy/ssx3/modes/$m.caddy
done
[ -f /etc/caddy/ssx3/alpha.caddy ] || install -o root -g caddy -m 0640 caddy/alpha.caddy /etc/caddy/ssx3/alpha.caddy
[ -L /etc/caddy/ssx3/site.caddy ] || ln -s modes/placeholder.caddy /etc/caddy/ssx3/site.caddy
# The site's addresses: every name before the block's "{" (a move to a new domain lists both, the new one first:
# `new.example, old.example {`; OPS.md 1), kept as they are.
# Only a top-level block names the site: Caddy's global options block ({ ... }, e.g. a temporary `log NAME {`) and
# snippets ((name) {) are skipped (2026-12-15: a global `log tlsdebug {` was read as the site line).
site_awk='/^[[:space:]]*#/ { next }
    depth == 0 && NF >= 2 && $NF == "{" && $1 !~ /^[({]/ { sub(/[[:space:]]*\{[[:space:]]*$/, ""); print; exit }
    { line = $0; sub(/#.*/, "", line); depth += gsub(/\{/, "{", line) - gsub(/\}/, "}", line) }'
domain=$(awk "$site_awk" /etc/caddy/Caddyfile)
[ -n "$domain" ] || { echo "no site address in /etc/caddy/Caddyfile"; exit 1; }
[ -f /etc/caddy/Caddyfile.before-ssx3 ] || cp -a /etc/caddy/Caddyfile /etc/caddy/Caddyfile.before-ssx3
sed "s/^ALPHA_DOMAIN {/$domain {/" caddy/Caddyfile.in > /etc/caddy/Caddyfile.new
runuser -u caddy -- caddy validate --adapter caddyfile --config /etc/caddy/Caddyfile.new >/dev/null 2>&1 \
    || { echo "caddy validate failed: /etc/caddy/Caddyfile.new"; exit 1; }
mv /etc/caddy/Caddyfile.new /etc/caddy/Caddyfile
systemctl reload caddy

echo "installed; $(/usr/local/sbin/ssx3-ops status | head -4 | tr '\n' ';')"
