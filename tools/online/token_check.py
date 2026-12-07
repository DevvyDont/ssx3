#!/usr/bin/env python3
"""token_check.py: SSX 3 connect tokens with standard libraries (online round N3A; notes/online/TOKENS.md).

The cross-check of the token format: the game seals a token's private part with Monocypher's crypto_aead_lock
(XChaCha20-Poly1305); this tool opens and makes them with the Python `cryptography` package's ChaCha20Poly1305 (the
IETF AEAD of RFC 8439) and HChaCha20 written out below (draft-irtf-cfrg-xchacha section 2.2), as a backend's API
would. It is a test tool: the shared key it reads stays in scratch or %TEMP%, never in git.

    token_check.py --key KEY TOKEN            # reads TOKEN (a file "ssx3-token 1 <hex>"): its public part, its
                                              # private part opened with KEY, and whether the two agree
    token_check.py --key KEY --issue SPEC     # a token from SPEC "race=N,server=IP:PORT[,server=..],slot=N|spectate,
                                              # player=N,expire=SECONDS,out=FILE" (the exe's SSX3_NET_ISSUE fields)

KEY: a key file as the exe's SSX3_NET_GENKEY writes it (64 hex digits). Exit 0: the token opened and agrees.
"""
import argparse
import os
import struct
import sys
import time

try:
    from cryptography.exceptions import InvalidTag
    from cryptography.hazmat.primitives.ciphers.aead import ChaCha20Poly1305
except ImportError:
    sys.exit("token_check.py needs the Python 'cryptography' package")

MAGIC = b"SSX3TOK1"
PROTOCOL_ID = 0x0000000133585353          # pc/net/secure.h kSecProtocolId
VERSION = 1                               # kSecTokenVersion
TOKEN_BYTES = 308                         # kSecTokenBytes
PRIV_PLAIN = 128                          # kSecPrivPlain
MAX_ADDRS = 4                             # kSecMaxAddrs
SPECTATE = 1                              # kSecTokenSpectate


def rotl(v, n):
    return ((v << n) & 0xFFFFFFFF) | (v >> (32 - n))


def hchacha20(key, nonce16):
    """HChaCha20 (draft-irtf-cfrg-xchacha 2.2): the subkey for a 24-byte nonce's first 16 bytes."""
    s = list(struct.unpack("<4I", b"expand 32-byte k")) + list(struct.unpack("<8I", key)) \
        + list(struct.unpack("<4I", nonce16))

    def qr(a, b, c, d):
        s[a] = (s[a] + s[b]) & 0xFFFFFFFF
        s[d] = rotl(s[d] ^ s[a], 16)
        s[c] = (s[c] + s[d]) & 0xFFFFFFFF
        s[b] = rotl(s[b] ^ s[c], 12)
        s[a] = (s[a] + s[b]) & 0xFFFFFFFF
        s[d] = rotl(s[d] ^ s[a], 8)
        s[c] = (s[c] + s[d]) & 0xFFFFFFFF
        s[b] = rotl(s[b] ^ s[c], 7)

    for _ in range(10):
        qr(0, 4, 8, 12), qr(1, 5, 9, 13), qr(2, 6, 10, 14), qr(3, 7, 11, 15)
        qr(0, 5, 10, 15), qr(1, 6, 11, 12), qr(2, 7, 8, 13), qr(3, 4, 9, 14)
    return struct.pack("<8I", *(s[0:4] + s[12:16]))


def xchacha_parts(key, nonce24):
    return ChaCha20Poly1305(hchacha20(key, nonce24[:16])), b"\0\0\0\0" + nonce24[16:]


def read_key(path):
    with open(path) as f:
        k = bytes.fromhex(f.read().split()[0])
    if len(k) != 32:
        sys.exit(f"{path}: not a key (64 hex digits)")
    return k


def addr_text(b):
    ip, port = struct.unpack("<IH", b)
    return f"{ip >> 24}.{(ip >> 16) & 255}.{(ip >> 8) & 255}.{ip & 255}:{port}"


def addr_bytes(text):
    host, port = text.rsplit(":", 1)
    a = [int(x) for x in host.split(".")]
    return struct.pack("<IH", (a[0] << 24) | (a[1] << 16) | (a[2] << 8) | a[3], int(port))


def ad_of(expiry):
    return MAGIC + struct.pack("<QQ", PROTOCOL_ID, expiry)


def check(key, path):
    with open(path) as f:
        w = f.read().split()
    if len(w) != 3 or w[0] != "ssx3-token" or w[1] != "1":
        sys.exit(f"{path}: not an 'ssx3-token 1' file")
    t = bytes.fromhex(w[2])
    if len(t) != TOKEN_BYTES or t[:8] != MAGIC:
        sys.exit(f"{path}: {len(t)} bytes, not a token")
    proto, created, expiry = struct.unpack_from("<QQQ", t, 8)
    nonce, sealed = t[32:56], t[56:200]
    n, slot, flags, ver = t[200], t[201], t[202], t[203]
    addrs = [addr_text(t[204 + 6 * i:210 + 6 * i]) for i in range(min(n, MAX_ADDRS))]
    race, player = struct.unpack_from("<QQ", t, 292)
    now = int(time.time())
    print(f"public: version {ver}, protocol {proto:#x}, created {created}, expiry {expiry} "
          f"({expiry - now:+d} s from now), race {race}, player {player}, slot "
          f"{'spectator' if flags & SPECTATE else slot}, servers {', '.join(addrs)}")
    aead, n12 = xchacha_parts(key, nonce)
    try:
        p = aead.decrypt(n12, sealed, ad_of(expiry))
    except InvalidTag:
        print("private: does not open with this key (another key, or the token was changed)")
        return 1
    tid, pplayer, prace = struct.unpack_from("<QQQ", p, 0)
    pn = p[26]
    paddrs = [addr_text(p[28 + 6 * i:34 + 6 * i]) for i in range(min(pn, MAX_ADDRS))]
    print(f"private: opened (XChaCha20-Poly1305, Python cryptography + HChaCha20): token id {tid:016x}, race {prace}, "
          f"player {pplayer}, slot {'spectator' if p[25] & SPECTATE else p[24]}, servers {', '.join(paddrs)}")
    agree = (proto == PROTOCOL_ID and ver == VERSION and prace == race and pplayer == player and p[24] == slot
             and p[25] == flags and pn == n and paddrs == addrs and p[52:116] == t[228:292])
    print(f"public and private parts {'agree' if agree else 'DIFFER'}; the session keys "
          f"{'match' if p[52:116] == t[228:292] else 'DIFFER'}")
    return 0 if agree else 1


def issue(key, spec):
    f = dict(race="0", player="0", slot="0", expire="3600", out="")
    servers = []
    for kv in spec.split(","):
        k, _, v = kv.partition("=")
        if k == "server":
            servers.append(v)
        elif k in f:
            f[k] = v
        else:
            sys.exit(f"unknown field {k!r} (race, server, slot, player, expire, out)")
    if not 1 <= len(servers) <= MAX_ADDRS or not f["out"]:
        sys.exit("--issue needs 1-4 server= fields and out=")
    spect = f["slot"] == "spectate"
    slot = 0xFF if spect else int(f["slot"])
    now = int(time.time())
    expiry = now + int(f["expire"])
    keys, nonce, tid = os.urandom(64), os.urandom(24), os.urandom(8)
    addrs = b"".join(addr_bytes(s) for s in servers).ljust(6 * MAX_ADDRS, b"\0")
    race, player = int(f["race"], 0), int(f["player"], 0)
    plain = (tid + struct.pack("<QQ", player, race) + bytes([slot, SPECTATE if spect else 0, len(servers), 0])
             + addrs + keys).ljust(PRIV_PLAIN, b"\0")
    aead, n12 = xchacha_parts(key, nonce)
    sealed = aead.encrypt(n12, plain, ad_of(expiry))
    t = (MAGIC + struct.pack("<QQQ", PROTOCOL_ID, now, expiry) + nonce + sealed
         + bytes([len(servers), slot, SPECTATE if spect else 0, VERSION]) + addrs + keys
         + struct.pack("<QQ", race, player))
    assert len(t) == TOKEN_BYTES
    with open(f["out"], "w") as o:
        o.write(f"ssx3-token 1 {t.hex()}\n")
    print(f"issued (Python): race {race}, slot {f['slot']}, player {player}, {len(servers)} server(s), "
          f"valid {f['expire']} s -> {f['out']}")
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--key", required=True, help="the shared key file (64 hex digits)")
    ap.add_argument("--issue", metavar="SPEC", help="make a token instead of reading one")
    ap.add_argument("token", nargs="?", help="the token file to read")
    a = ap.parse_args()
    key = read_key(a.key)
    if a.issue:
        return issue(key, a.issue)
    if not a.token:
        ap.error("a token file, or --issue SPEC")
    return check(key, a.token)


if __name__ == "__main__":
    sys.exit(main())
